#include "game_difficulty.hpp"

#include <algorithm>
#include <chrono>
#include <sstream>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "engine_client.hpp"
#include "i18n.hpp"
#include "practical.hpp"
#include "review_stats.hpp"
#include "storage.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

// Waits for a line that begins with `word`, at most `within`, giving the lines before it to `seen`; false on the
// deadline, the engine's end or `stop`.
template <typename Seen>
bool waitFor(EngineProcess& p, std::string_view word, std::chrono::milliseconds within, const std::atomic<bool>& stop,
             Seen&& seen) {
    const auto end = Clock::now() + within;
    while (Clock::now() < end && !stop) {
        if (!p.running()) return false;
        (void)p.wait(std::chrono::milliseconds(50));
        for (const auto& line : p.take()) {
            if (line.kind != EngineProcess::Line::Kind::Out) continue;
            seen(line.text);
            if (line.text.rfind(word, 0) == 0) return true;
        }
    }
    return false;
}

std::filesystem::path fileOf(const std::filesystem::path& dir, const ReplayGame& game) {
    return dir / (reviewKey(game) + ".json");
}

}  // namespace

std::vector<std::optional<commentary::Difficulty>> difficulties(const GameDifficulty& d) {
    std::vector<std::optional<commentary::Difficulty>> out;
    for (const auto& p : d.positions) {
        if (!p || p->scores.empty()) {
            out.emplace_back();
            continue;
        }
        commentary::DifficultyInput in;
        in.scores = p->scores;
        in.depths = p->depths;
        in.legal  = p->legal;
        in.every  = static_cast<int>(p->scores.size()) >= p->legal;
        out.push_back(commentary::difficulty(in));
    }
    return out;
}

std::array<SideDifficulty, 2> sideDifficulty(const ReplayGame& game, bool chess960, const GameDifficulty& d,
                                             const GameReview& review) {
    std::array<SideDifficulty, 2> out{};
    const auto levels = difficulties(d);
    std::array<std::vector<double>, 2> acc;
    std::array<int, 2> run{};
    std::array<int, 2> run_from{-1, -1};
    for (std::size_t i = 0; i < game.moves.size() && i < levels.size(); ++i) {
        if (!levels[i] || !d.positions[i]) continue;
        const int side = game.moves[i].mover == chess::Color::WHITE ? 0 : 1;
        auto& st       = out[static_cast<std::size_t>(side)];
        st.positions++;
        const auto level = levels[i]->level;
        const bool sharp = level == commentary::Sharpness::Sharp || level == commentary::Sharpness::VerySharp;
        auto& r          = run[static_cast<std::size_t>(side)];
        auto& from       = run_from[static_cast<std::size_t>(side)];
        if (!sharp) {
            r = 0;
            continue;
        }
        st.sharp++;
        if (r++ == 0) from = static_cast<int>(i);
        if (r > st.stretch) {
            st.stretch      = r;
            st.stretch_from = from;
            st.stretch_to   = static_cast<int>(i);
        }
        // Its move held: among the lines that hold, or not searched but no worse than the last that holds.
        const auto& lines = *d.positions[i];
        const auto played = chess::uci::moveToUci(game.moves[i].move, chess960);
        const auto it     = std::find(lines.moves.begin(), lines.moves.end(), played);
        if (it != lines.moves.end() &&
            commentary::holds(lines.scores.front(), lines.scores[static_cast<std::size_t>(it - lines.moves.begin())]))
            st.found++;
        // Its accuracy there, from the analysis's chances before and after the move.
        if (i + 1 < review.positions.size() && review.positions[i].score && review.positions[i + 1].score) {
            const double was = winChance(*review.positions[i].score);
            const double is  = 100.0 - winChance(*review.positions[i + 1].score);
            acc[static_cast<std::size_t>(side)].push_back(moveAccuracy(was, is));
        }
    }
    for (std::size_t side = 0; side < 2; ++side) {
        if (acc[side].empty()) continue;
        double sum = 0;
        for (const double a : acc[side]) sum += a;
        out[side].accuracy = sum / static_cast<double>(acc[side].size());
    }
    return out;
}

std::string difficultySentence(const ReplayGame& game, bool chess960, const std::array<SideDifficulty, 2>& sides) {
    if (sides[0].sharp == 0 && sides[1].sharp == 0) return {};
    const std::size_t harder = sides[1].sharp > sides[0].sharp ? 1 : 0;
    const auto& st           = sides[harder];
    const auto board_at      = [&](int ply) {
        chess::Board board;
        board.set960(chess960);
        board.setFen(game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen);
        for (int i = 0; i < ply && i < static_cast<int>(game.moves.size()); ++i)
            board.makeMove<true>(game.moves[static_cast<std::size_t>(i)].move);
        return board;
    };
    std::string out = harder == 0 ? trn("White had the harder game to play: {} sharp position",
                                        "White had the harder game to play: {} sharp positions", st.sharp, st.sharp)
                                  : trn("Black had the harder game to play: {} sharp position",
                                        "Black had the harder game to play: {} sharp positions", st.sharp, st.sharp);
    if (st.stretch >= 2 && st.stretch_from >= 0) {
        const auto board = board_at(st.stretch_from);
        out += ", " + trf("{} in a row from {}", st.stretch,
                          ui::numbered(board, game.moves[static_cast<std::size_t>(st.stretch_from)].move));
    }
    out +=
        "; " + trn("a move that held was found {} time.", "a move that held was found {} times.", st.found, st.found);
    return out;
}

std::optional<GameDifficulty> loadDifficulty(const std::filesystem::path& dir, const ReplayGame& game) {
    const auto j = readJson<nlohmann::json>(fileOf(dir, game));
    if (!j || !j->is_object()) return std::nullopt;
    try {
        if (j->value("key", "") != reviewKey(game)) return std::nullopt;
        GameDifficulty d;
        d.engine = j->value("engine", "");
        d.nodes  = j->value("nodes", uint64_t{0});
        d.first  = j->value("first", 0);
        for (const auto& p : j->at("positions")) {
            if (p.is_null()) {
                d.positions.emplace_back();
                continue;
            }
            PositionLines l;
            l.moves  = p.at("moves").get<std::vector<std::string>>();
            l.scores = p.at("scores").get<std::vector<int>>();
            l.depths = p.at("depths").get<std::vector<std::pair<int, int>>>();
            l.legal  = p.value("legal", 0);
            if (l.moves.size() != l.scores.size()) return std::nullopt;
            d.positions.push_back(std::move(l));
        }
        if (d.positions.size() > game.moves.size() + 1) return std::nullopt;
        return d;
    } catch (...) {
        return std::nullopt;
    }
}

bool saveDifficulty(const std::filesystem::path& dir, const ReplayGame& game, const GameDifficulty& d) {
    nlohmann::json j;
    j["key"]       = reviewKey(game);
    j["engine"]    = d.engine;
    j["nodes"]     = d.nodes;
    j["first"]     = d.first;
    j["positions"] = nlohmann::json::array();
    for (const auto& p : d.positions) {
        if (!p) {
            j["positions"].push_back(nullptr);
            continue;
        }
        j["positions"].push_back(
            {{"moves", p->moves}, {"scores", p->scores}, {"depths", p->depths}, {"legal", p->legal}});
    }
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return writeJson(fileOf(dir, game), j);
}

void DifficultyRunner::start(Setup setup) {
    stop();
    stop_ = false;
    key_  = reviewKey(setup.game);
    {
        std::lock_guard lock(mutex_);
        state_         = {};
        state_.running = true;
        state_.total   = std::max(0, static_cast<int>(setup.game.moves.size()) - setup.first);
    }
    thread_ = std::thread([this, setup = std::move(setup)]() mutable { run(std::move(setup)); });
}

void DifficultyRunner::stop() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
}

DifficultyRunner::State DifficultyRunner::state() const {
    std::lock_guard lock(mutex_);
    return state_;
}

void DifficultyRunner::run(Setup setup) {
    const auto fail = [&](std::string error) {
        std::lock_guard lock(mutex_);
        state_.error   = std::move(error);
        state_.running = false;
    };
    EngineProcess process;
    std::string error;
    if (!process.start(engineLaunch(setup.engine), error)) {
        fail(trf("{} cannot be started: {}", setup.engine.name, error));
        return;
    }
    const auto ready = [&]() {
        (void)process.send("isready");
        return waitFor(process, "readyok", std::chrono::seconds(20), stop_, [](const std::string&) {});
    };
    bool multipv = false;
    (void)process.send("uci");
    if (!waitFor(process, "uciok", std::chrono::seconds(20), stop_, [&](const std::string& line) {
            if (line.rfind("option name MultiPV ", 0) == 0) multipv = true;
        })) {
        if (!stop_) fail(trf("{} does not answer uci: is it a UCI engine?", setup.engine.name));
        process.stop(std::chrono::milliseconds(300));
        return;
    }
    // One thread, a hash of a fixed size, five lines: the same answer from one machine to the next.
    (void)process.send("setoption name Threads value 1");
    (void)process.send("setoption name Hash value 64");
    if (multipv) (void)process.send("setoption name MultiPV value " + std::to_string(setup.lines));
    (void)process.send(std::string("setoption name UCI_Chess960 value ") + (setup.chess960 ? "true" : "false"));
    if (!ready()) {
        if (!stop_) fail(trf("{} does not answer isready.", setup.engine.name));
        process.stop(std::chrono::milliseconds(300));
        return;
    }
    CoreClaim claim(1);

    GameDifficulty result;
    result.engine = setup.engine.name;
    result.nodes  = setup.nodes;
    result.first  = setup.first;
    result.positions.resize(setup.game.moves.size() + 1);
    chess::Board board;
    board.set960(setup.chess960);
    board.setFen(setup.game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : setup.game.start_fen);
    const auto start_fen = board.getFen();
    std::vector<std::string> moves;
    for (std::size_t ply = 0; ply < setup.game.moves.size() && !stop_; ++ply) {
        if (static_cast<int>(ply) >= setup.first) {
            while (paused_ && !stop_) std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (stop_) break;
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (legal.size() > 0) {
                (void)process.send("ucinewgame");
                if (!ready()) {
                    if (!stop_) fail(trf("{} does not answer isready.", setup.engine.name));
                    process.stop(std::chrono::milliseconds(300));
                    return;
                }
                std::string position = "position fen " + start_fen;
                if (!moves.empty()) {
                    position += " moves";
                    for (const auto& m : moves) position += " " + m;
                }
                (void)process.send(position);
                (void)process.send("go nodes " + std::to_string(setup.nodes));
                std::vector<AnalysisLine> lines;
                std::vector<std::pair<int, int>> depths;
                const bool ended = waitFor(
                    process, "bestmove",
                    std::chrono::seconds(30) + std::chrono::milliseconds(static_cast<int64_t>(setup.nodes / 20)), stop_,
                    [&](const std::string& line) {
                        if (!takeInfoLine(lines, line, setup.lines)) return;
                        const auto& best = lines.front();
                        if (!best.score || best.lowerbound || best.upperbound || best.depth <= 0) return;
                        const int depth = static_cast<int>(best.depth);
                        const int cp    = scoreCp(*best.score);
                        if (!depths.empty() && depths.back().first == depth)
                            depths.back().second = cp;
                        else if (depths.empty() || depths.back().first < depth)
                            depths.emplace_back(depth, cp);
                    });
                if (!ended) {
                    if (!stop_) fail(trf("{} did not end its search.", setup.engine.name));
                    process.stop(std::chrono::milliseconds(300));
                    return;
                }
                PositionLines p;
                p.legal  = static_cast<int>(legal.size());
                p.depths = std::move(depths);
                for (const auto& l : lines) {
                    if (!l.score || l.pv.empty()) continue;
                    p.moves.push_back(l.pv.front());
                    p.scores.push_back(scoreCp(*l.score));
                }
                if (!p.scores.empty()) result.positions[ply] = std::move(p);
            }
            std::lock_guard lock(mutex_);
            state_.done++;
        }
        const auto& m = setup.game.moves[ply].move;
        moves.push_back(chess::uci::moveToUci(m, setup.chess960));
        board.makeMove<true>(m);
    }
    (void)process.send("quit");
    process.stop(std::chrono::milliseconds(500));
    std::lock_guard lock(mutex_);
    if (!stop_) state_.result = std::move(result);
    state_.running = false;
}

}  // namespace fcg
