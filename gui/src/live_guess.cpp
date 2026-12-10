#include "live_guess.hpp"

#include <algorithm>
#include <cstdlib>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <study/game_tree.hpp>

#include "board_text.hpp"
#include "game_analysis.hpp"
#include "mistakes.hpp"
#include "profile_entries.hpp"
#include "storage.hpp"

namespace fcg {

namespace {

// "12.Ng3", "12…Nf6": the move numbered, in the interface's piece letters.
std::string numberedText(const chess::Board& before, chess::Move move) {
    return fmt::format("{}{}{}", before.fullMoveNumber(), before.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(chess::uci::moveToSan(before, move)));
}

bool legal(const chess::Board& board, chess::Move move) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}

}  // namespace

// ---------------------------------------------------------------------------
// The counts kept

void LiveCounts::load() const {
    if (loaded_) return;
    loaded_         = true;
    const auto json = readProfileJson(file_);
    if (!json) return;
    ProfileEntries entries(file_);
    if (const auto rounds = json->find("rounds"); rounds != json->end() && rounds->is_object())
        for (const auto& [round, games] : rounds->items()) {
            if (!games.is_object()) continue;
            for (const auto& [game, c] : games.items())
                entries.entry(fmt::format("rounds/{}/{}", round, game), [&] {
                    LiveCount count;
                    count.guesses        = c.at("guesses").get<int>();
                    count.same           = c.value("same", 0);
                    count.points         = c.value("points", 0);
                    rounds_[round][game] = count;
                });
        }
    entries.sayUnread();
}

LiveCount LiveCounts::game(const std::string& round, const std::string& game) const {
    load();
    const auto r = rounds_.find(round);
    if (r == rounds_.end()) return {};
    const auto g = r->second.find(game);
    return g == r->second.end() ? LiveCount{} : g->second;
}

LiveCount LiveCounts::round(const std::string& round) const {
    load();
    LiveCount out;
    const auto r = rounds_.find(round);
    if (r == rounds_.end()) return out;
    for (const auto& [game, c] : r->second) {
        out.guesses += c.guesses;
        out.same += c.same;
        out.points += c.points;
    }
    return out;
}

void LiveCounts::add(const std::string& round, const std::string& game, int points, bool same) {
    load();
    auto& c = rounds_[round][game];
    ++c.guesses;
    c.same += same ? 1 : 0;
    c.points += points;
    if (scripted_) return;
    nlohmann::json rounds = nlohmann::json::object();
    for (const auto& [r, games] : rounds_) {
        auto& out = rounds[r];
        for (const auto& [g, count] : games)
            out[g] = {{"guesses", count.guesses}, {"same", count.same}, {"points", count.points}};
    }
    std::error_code ec;
    std::filesystem::create_directories(file_.parent_path(), ec);
    (void)writeJson(file_, nlohmann::json{{"rounds", rounds}});
}

// ---------------------------------------------------------------------------
// The guesses

LiveGuesser::LiveGuesser() = default;

LiveGuesser::~LiveGuesser() = default;

void LiveGuesser::setOn(bool on) {
    if (on == on_) return;
    on_ = on;
    if (on) return;
    dropGuess();
    queue_.clear();
    engine_.reset();  // the engine ends
}

void LiveGuesser::follow(const std::string& round, const std::string& game, const ReplayGame& moves, bool chess960) {
    const auto size = moves.moves.size();
    if (round != round_ || game != game_ || chess960 != chess960_) {
        round_    = round;
        game_     = game;
        chess960_ = chess960;
        seen_     = size;
        live_     = boardAt(moves, chess960, static_cast<int>(size));
        dropGuess();
        last_.reset();
        return;
    }
    if (size == seen_) return;
    if (size > seen_ && guess_ && guess_ply_ == static_cast<int>(seen_)) {
        // The move that came after the guess: scored, behind those waiting; the oldest left out beyond four.
        Item item;
        item.round             = round;
        item.game              = game;
        item.ply               = guess_ply_;
        item.before            = boardAt(moves, chess960, guess_ply_);
        item.played            = moves.moves[seen_].move;
        item.guess             = *guess_;
        item.chess960          = chess960;
        item.position.fen      = moves.start_fen.empty() ? std::string(chess::constants::STARTPOS) : moves.start_fen;
        item.position.chess960 = chess960;
        for (std::size_t i = 0; i < seen_; ++i)
            item.position.moves.push_back(chess::uci::moveToUci(moves.moves[i].move, chess960));
        queue_.push_back(std::move(item));
        while (queue_.size() > MOST_QUEUED) {
            // The oldest not under way yet.
            auto it = std::find_if(queue_.begin(), queue_.end(), [](const Item& i) { return !i.played_asked; });
            if (it == queue_.end()) it = queue_.begin();
            queue_.erase(it);
            ++skipped_;
        }
    }
    dropGuess();
    seen_ = size;
    live_ = boardAt(moves, chess960, static_cast<int>(size));
}

bool LiveGuesser::guess(int ply, chess::Move move) {
    if (!on_ || ply != static_cast<int>(seen_) || !legal(live_, move)) return false;
    guess_      = move;
    guess_ply_  = ply;
    guess_text_ = numberedText(live_, move);
    return true;
}

void LiveGuesser::dropGuess() {
    guess_.reset();
    guess_ply_ = -1;
    guess_text_.clear();
}

void LiveGuesser::finish(Item& item, LiveCounts& counts, bool scored) {
    LiveResult r;
    r.round       = item.round;
    r.game        = item.game;
    r.ply         = item.ply;
    r.played      = chess::uci::moveToUci(item.played, item.chess960);
    r.guess       = chess::uci::moveToUci(item.guess, item.chess960);
    r.played_text = numberedText(item.before, item.played);
    r.guess_text  = numberedText(item.before, item.guess);
    r.mover       = item.before.sideToMove();
    r.same        = item.played == item.guess;
    r.scored      = scored;
    if (r.same) {
        r.points = 3;
        if (item.played_score) r.played_pawns = r.guess_pawns = -scorePawns(*item.played_score);
    } else if (scored) {
        // The scores are the opponent's, to move after each.
        r.played_pawns = -scorePawns(*item.played_score);
        r.guess_pawns  = -scorePawns(*item.guess_score);
        r.points       = guessPoints(false, r.played_pawns, r.guess_pawns);
    }
    if (r.scored) counts.add(r.round, r.game, r.points, r.same);
    if (r.round == round_ && r.game == game_) last_ = std::move(r);
}

void LiveGuesser::poll(const EngineEntry* engine, int hash, LiveCounts& counts) {
    if (engine_) engine_->poll();
    while (!queue_.empty()) {
        auto& item = queue_.front();
        if (item.played == item.guess) {  // as played: 3 points, no engine needed
            finish(item, counts, true);
            queue_.pop_front();
            continue;
        }
        if (!engine || (engine_ && engine_->state() == Analyser::State::Failed)) {
            // Nothing to score with: said, not counted.
            finish(item, counts, false);
            queue_.pop_front();
            engine_.reset();
            continue;
        }
        if (!engine_ || engine_->engine() != engine->name) {
            engine_ = std::make_unique<Analyser>();
            AnalysisSettings settings;
            settings.engine  = engine->name;
            settings.threads = 1;
            settings.hash    = hash;
            settings.multipv = 1;
            engine_->start(*engine, settings);
        }
        auto after_played = item.position;
        after_played.moves.push_back(chess::uci::moveToUci(item.played, item.chess960));
        auto after_guess = item.position;
        after_guess.moves.push_back(chess::uci::moveToUci(item.guess, item.chess960));
        // A move that ends the game needs no engine.
        if (!item.played_score && !item.played_asked) {
            auto board = item.before;
            board.makeMove(item.played);
            if (const auto end = endScore(board)) item.played_score = end;
        }
        if (!item.guess_score && !item.guess_asked) {
            auto board = item.before;
            board.makeMove(item.guess);
            if (const auto end = endScore(board)) item.guess_score = end;
        }
        // What the search found, once it ended; a search that ended without a score leaves the guess unscored.
        if (engine_->finished()) {
            const bool scored    = !engine_->lines().empty() && engine_->lines().front().score;
            const bool on_played = item.played_asked && !item.played_score && engine_->position() == after_played;
            const bool on_guess  = item.guess_asked && !item.guess_score && engine_->position() == after_guess;
            if ((on_played || on_guess) && !scored) {
                finish(item, counts, false);
                queue_.pop_front();
                continue;
            }
            if (on_played) item.played_score = engine_->lines().front().score;
            if (on_guess) item.guess_score = engine_->lines().front().score;
        }
        if (item.played_score && item.guess_score) {
            finish(item, counts, true);
            queue_.pop_front();
            continue;
        }
        SearchLimit limit;
        limit.movetime_ms = SEARCH_MS;
        if (!item.played_score && !item.played_asked) {
            item.played_asked = true;
            engine_->analyse(after_played, limit, false);
        } else if (item.played_score && !item.guess_score && !item.guess_asked) {
            item.guess_asked = true;
            engine_->analyse(after_guess, limit, false);
        }
        break;  // one search at a time
    }
}

}  // namespace fcg
