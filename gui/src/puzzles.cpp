#include "puzzles.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <utility>

#include <json.hpp>

#include <study/fsrs_json.hpp>
#include <tour/files.hpp>

#include "console.hpp"
#include "i18n.hpp"
#include "profile_entries.hpp"
#include "puzzle_stats.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

std::optional<nlohmann::json> readJsonFile(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return std::nullopt;
    auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return std::nullopt;
    return j;
}

// The database's text given to the builder as it comes, a line at a time.
class StoreConsumer final : public ZstdConsumer {
   public:
    StoreConsumer(fs::path folder, OfflinePuzzles::Progress& progress)
        : folder_(std::move(folder)), builder_(folder_ / "build"), progress_(progress) {}

    bool text(std::string_view piece) override {
        for (std::size_t from = 0;;) {
            const auto end = piece.find('\n', from);
            if (end == std::string_view::npos) {
                pending_.append(piece.substr(from));
                break;
            }
            if (pending_.empty()) {
                builder_.line(piece.substr(from, end - from));
            } else {
                pending_.append(piece.substr(from, end - from));
                builder_.line(pending_);
                pending_.clear();
            }
            from = end + 1;
        }
        counts();
        return builder_.error().empty();
    }
    nlohmann::json mark() override {
        auto j    = builder_.mark();
        j["text"] = pending_;  // a line begun in the frame, ended in the next
        return j;
    }
    void commit() override { builder_.commit(); }
    void restore(const nlohmann::json& state) override {
        builder_.restore(state);
        pending_ = state.value("text", "");
        counts();
    }
    void startAgain() override {
        builder_.startAgain();
        pending_.clear();
        counts();
    }
    std::string finish(const std::string& date) override {
        if (!pending_.empty()) builder_.line(pending_);
        pending_.clear();
        counts();
        if (!builder_.error().empty()) return builder_.error();
        progress_.writing = true;
        auto why = builder_.finish(study::nextPuzzleStore(folder_), date, &progress_.written, &progress_.total);
        progress_.writing = false;
        return why;
    }
    [[nodiscard]] std::string error() const override { return builder_.error(); }

   private:
    void counts() {
        progress_.lines = builder_.lines();
        progress_.kept  = builder_.kept();
    }

    fs::path folder_;
    study::PuzzleBuilder builder_;
    OfflinePuzzles::Progress& progress_;
    std::string pending_;
};

nlohmann::json puzzleJson(const study::Puzzle& p) {
    return {{"id", p.id},         {"fen", p.fen},           {"moves", p.moves},
            {"rating", p.rating}, {"rd", p.deviation},      {"popularity", p.popularity},
            {"themes", p.themes}, {"openings", p.openings}, {"game", p.game}};
}

study::Puzzle puzzleOf(const nlohmann::json& j) {
    study::Puzzle p;
    p.id         = j.value("id", "");
    p.fen        = j.value("fen", "");
    p.rating     = j.value("rating", 1500);
    p.deviation  = j.value("rd", 75);
    p.popularity = j.value("popularity", 0);
    p.game       = j.value("game", "");
    if (const auto it = j.find("moves"); it != j.end() && it->is_array())
        for (const auto& m : *it)
            if (m.is_string()) p.moves.push_back(m.get<std::string>());
    if (const auto it = j.find("themes"); it != j.end() && it->is_array())
        for (const auto& t : *it)
            if (t.is_string()) p.themes.push_back(t.get<std::string>());
    if (const auto it = j.find("openings"); it != j.end() && it->is_array())
        for (const auto& o : *it)
            if (o.is_string()) p.openings.push_back(o.get<std::string>());
    return p;
}

}  // namespace

// ---------------------------------------------------------------------------
// The store

OfflinePuzzles::OfflinePuzzles(JobGroup& jobs, fs::path folder) : folder_(std::move(folder)), job_(jobs) {
    study::tidyPuzzleFolder(folder_);  // a store being written when the program stopped, older ones
    reload();
}

std::shared_ptr<const study::PuzzleStore> OfflinePuzzles::store() const {
    std::lock_guard lock(mutex_);
    return store_;
}

OfflinePuzzles::State OfflinePuzzles::state() const {
    std::lock_guard lock(mutex_);
    return state_;
}

void OfflinePuzzles::reload() {
    State st;
    std::shared_ptr<const study::PuzzleStore> store;
    if (const auto newest = study::newestPuzzleStore(folder_); !newest.empty()) {
        try {
            store = std::make_shared<const study::PuzzleStore>(newest);
        } catch (const std::exception&) {
            store.reset();  // not a store (a disk's fault): as if none
        }
    }
    if (store) {
        st.ready   = true;
        st.puzzles = store->size();
        st.bytes   = store->bytes();
        st.date    = store->date();
    }
    std::error_code ec;
    if (const auto j = readJsonFile(build() / "reading.json")) {
        st.stopped       = true;
        st.stopped_at    = j->value("offset", uint64_t{0});
        st.size          = j->value("size", uint64_t{0});
        st.source        = j->value("source", "");
        const auto state = j->value("state", nlohmann::json::object());
        st.kept          = state.value("kept", uint64_t{0});
    } else if (!busy() && fs::exists(build(), ec)) {
        fs::remove_all(build(), ec);  // a preparation stopped before its first place was kept: nothing to go on from
    }
    std::lock_guard lock(mutex_);
    state_ = std::move(st);
    store_ = std::move(store);
    ++generation_;
}

void OfflinePuzzles::start(std::string source) {
    if (job_.ready() && remove_when_ended_) (void)finished();  // the removal asked for during the last one, first
    if (busy()) return;
    if (const auto st = state(); st.stopped && st.source != source) forgetStopped();
    ZstdReadingOptions o;
    o.checkpoint_every = checkpoint_every_;
    o.retry_wait       = retry_wait_;
    o.on_saved         = on_saved_;
    // The task holds what it reads and what it tells: it may outlive this object, parked.
    job_.start([source = std::move(source), folder = folder_, o](TaskState<Progress>& job) -> TaskEnd {
        try {
            const auto build = folder / "build";
            std::error_code ec;
            fs::create_directories(build, ec);
            StoreConsumer consumer(folder, job);
            auto end = readZstd(source, build / "reading.json", consumer, job, job.cancel, o);
            if (end.done()) fs::remove_all(build, ec);  // the store made: its files and its state are gone
            return end;
        } catch (const std::exception& e) {
            const std::string why = e.what();
            return TaskEnd::of(why.empty() ? std::string("stopped") : why);
        }
    });
}

std::optional<TaskEnd> OfflinePuzzles::finished() {
    if (!job_.ready()) return std::nullopt;
    auto out = job_.take();
    if (std::exchange(remove_when_ended_, false)) {
        removeNow();
        return std::nullopt;  // cancelled by the removal
    }
    {
        std::lock_guard lock(mutex_);
        if (out.done()) store_.reset();  // the store it replaced, closed before it is removed
    }
    if (out.done()) study::tidyPuzzleFolder(folder_);
    reload();
    return out;
}

void OfflinePuzzles::remove() {
    {
        std::lock_guard lock(mutex_);
        store_.reset();
        ++generation_;
    }
    if (busy()) {
        job_.cancel();
        remove_when_ended_ = true;
        std::lock_guard lock(mutex_);
        state_ = {};
        return;
    }
    job_.drop();  // a result not taken: forgotten
    remove_when_ended_ = false;
    removeNow();
}

void OfflinePuzzles::removeNow() {
    std::error_code ec;
    fs::remove_all(folder_, ec);
    reload();
}

void OfflinePuzzles::forgetStopped() {
    if (busy()) return;
    std::error_code ec;
    fs::remove_all(build(), ec);
    reload();
}

// ---------------------------------------------------------------------------
// The user's puzzles

PuzzleRating startingRating(std::optional<int> lichess_rating, std::optional<int> lichess_deviation) {
    PuzzleRating out;
    if (lichess_rating && *lichess_rating > 0) {
        out.glicko.rating    = *lichess_rating;
        out.glicko.deviation = std::clamp(lichess_deviation && *lichess_deviation > 0 ? *lichess_deviation : 100,
                                          static_cast<int>(study::glicko2::MIN_DEVIATION),
                                          static_cast<int>(study::glicko2::MAX_DEVIATION));
        out.from             = "lichess";
    }
    return out;
}

PuzzleRating ratedAfter(const PuzzleRating& before, int puzzle_rating, int puzzle_deviation, bool win, int64_t now) {
    PuzzleRating out = before;
    auto glicko      = before.glicko;
    if (before.last > 0 && now > before.last)
        glicko = study::glicko2::idle(
            glicko, static_cast<double>(now - before.last) / 86400.0 * study::glicko2::PERIODS_PER_DAY);
    const study::glicko2::Game game{static_cast<double>(puzzle_rating),
                                    static_cast<double>(std::max(puzzle_deviation, 45)), win ? 1.0 : 0.0};
    out.glicko = study::glicko2::rate(glicko, std::span(&game, 1));
    ++out.games;
    out.last = now;
    return out;
}

void PuzzleRecord::add(const PuzzleResult& result) {
    results.push_back(result);
    seen.insert(result.id);
    if (result.review) return;  // asked again: its first answer counted already
    for (const auto& t : result.themes) {
        auto& r = themes[t];
        ++r.tried;
        r.won += result.win ? 1 : 0;
    }
}

PuzzleRecord readPuzzleRecord(const fs::path& folder) {
    PuzzleRecord out;
    // Each file read with its types checked (#136): a value of another type than the one written (another version, a
    // hand edit) is set aside, the readable ones kept, said in the console with the file as it was kept beside it; a
    // file cut short is kept aside and said rather than replaced in silence by the next save.
    if (const auto j = readProfileJson(folder / "rating.json")) {
        ProfileEntries entries(folder / "rating.json");
        PuzzleRating r;  // what does not read keeps a new player's value
        entries.entry("rating", [&] { r.glicko.rating = j->value("rating", 1500.0); });
        entries.entry("deviation", [&] { r.glicko.deviation = j->value("deviation", 350.0); });
        entries.entry("volatility", [&] { r.glicko.volatility = j->value("volatility", 0.06); });
        entries.entry("games", [&] { r.games = j->value("games", 0); });
        entries.entry("from", [&] { r.from = j->value("from", "default"); });
        entries.entry("last", [&] { r.last = j->value("last", int64_t{0}); });
        out.rating = r;
        entries.sayUnread();
    }
    {
        // A line of another type, or cut short by a crash, is left out and said; the file, only added to, keeps it.
        const auto file   = folder / "results.jsonl";
        std::size_t wrong = 0;
        const auto cut    = forEachJsonLine(file, [&](const nlohmann::json& j) {
            try {
                PuzzleResult r;
                r.id     = j.value("id", "");
                r.at     = j.value("at", int64_t{0});
                r.win    = j.value("win", false);
                r.rating = j.value("rating", 0);
                r.before = j.value("before", 0.0);
                r.after  = j.value("after", 0.0);
                r.ms     = j.value("ms", int64_t{0});
                r.online = j.value("online", false);
                r.review = j.value("review", false);
                const auto strings = [&](const char* key, std::vector<std::string>& into) {
                    if (const auto it = j.find(key); it != j.end() && it->is_array())
                        for (const auto& t : *it)
                            if (t.is_string()) into.push_back(t.get<std::string>());
                };
                strings("themes", r.themes);
                // The puzzle itself, kept since #155; none in the lines written before.
                strings("openings", r.openings);
                strings("moves", r.moves);
                r.fen    = j.value("fen", "");
                r.game   = j.value("game", "");
                r.played = j.value("played", "");
                r.hints  = j.value("hints", 0);
                if (!r.id.empty()) out.add(r);
            } catch (const std::exception&) {
                ++wrong;
            }
        });
        if (const auto unread = wrong + cut; unread > 0)
            Console::instance().add(
                trn("{}: {} line could not be read and was left out",
                    "{}: {} lines could not be read and were left out", unread, file.string(), unread),
                true);
    }
    if (const auto j = readProfileJson(folder / "review.json")) {
        ProfileEntries entries(folder / "review.json");
        if (const auto cards = j->find("cards"); cards != j->end() && cards->is_object()) {
            for (const auto& [id, c] : cards->items()) {
                if (!c.is_object()) continue;
                entries.entry("cards/" + id, [&] {
                    PuzzleCard card;
                    card.puzzle = puzzleOf(c.value("puzzle", nlohmann::json::object()));
                    if (card.puzzle.id.empty()) card.puzzle.id = id;
                    card.since = c.value("since", int64_t{0});
                    card.card  = c.get<study::fsrs::Card>();  // its fields among the puzzle's
                    if (card.puzzle.moves.size() >= 2) out.cards[id] = std::move(card);  // read whole first
                });
            }
        }
        entries.sayUnread();
    }
    return out;
}

void appendPuzzleResult(const fs::path& folder, const PuzzleResult& r) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    nlohmann::json line = {{"id", r.id},         {"at", r.at},        {"win", r.win},       {"rating", r.rating},
                           {"before", r.before}, {"after", r.after},  {"themes", r.themes}, {"ms", r.ms},
                           {"online", r.online}, {"review", r.review}};
    // The puzzle itself, for "Your puzzles" (#155): what it has.
    if (!r.openings.empty()) line["openings"] = r.openings;
    if (!r.fen.empty()) line["fen"] = r.fen;
    if (!r.moves.empty()) line["moves"] = r.moves;
    if (!r.game.empty()) line["game"] = r.game;
    if (!r.played.empty()) line["played"] = r.played;
    if (r.hints > 0) line["hints"] = r.hints;
    (void)appendJsonLine(folder / "results.jsonl", line);
}

bool writePuzzleRating(const fs::path& folder, const PuzzleRating& r) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / "rating.json", {{"rating", r.glicko.rating},
                                              {"deviation", r.glicko.deviation},
                                              {"volatility", r.glicko.volatility},
                                              {"games", r.games},
                                              {"from", r.from},
                                              {"last", r.last}});
}

bool writePuzzleCards(const fs::path& folder, const std::map<std::string, PuzzleCard>& cards) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    nlohmann::json out = nlohmann::json::object();
    for (const auto& [id, c] : cards) {
        nlohmann::json one = c.card;  // its fields among the puzzle's
        one["puzzle"]      = puzzleJson(c.puzzle);
        one["since"]       = c.since;
        out[id]            = std::move(one);
    }
    return writeJson(folder / "review.json", {{"version", 1}, {"cards", std::move(out)}});
}

PuzzleCard missedCard(const study::Puzzle& puzzle, int64_t now, int64_t day_end,
                      const study::fsrs::Scheduler& scheduler) {
    PuzzleCard out;
    out.puzzle   = puzzle;
    out.since    = now;
    out.card     = scheduler.review(study::fsrs::Card{}, study::fsrs::Rating::Again, now);
    out.card.due = std::max(out.card.due, day_end + 1);  // not again in the series: the next training day
    return out;
}

std::size_t cardsDue(const std::map<std::string, PuzzleCard>& cards, int64_t limit) {
    return static_cast<std::size_t>(
        std::count_if(cards.begin(), cards.end(), [&](const auto& c) { return c.second.card.due <= limit; }));
}

// ---------------------------------------------------------------------------
// Solving

std::optional<PuzzlePlay> puzzlePlay(const study::Puzzle& puzzle) {
    if (puzzle.moves.size() < 2) return std::nullopt;
    try {
        PuzzlePlay out;
        out.before.setFen(puzzle.fen);
        auto board = out.before;
        for (std::size_t i = 0; i < puzzle.moves.size(); ++i) {
            const auto m = chess::uci::uciToMove(board, puzzle.moves[i]);
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (m == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), m) == legal.end())
                return std::nullopt;
            (i == 0 ? out.opponent : out.solution.emplace_back()) = m;
            board.makeMove<true>(m);
        }
        return out;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<PuzzlePlay> exercisePlay(const Exercise& exercise) {
    try {
        PuzzlePlay out;
        out.before.setFen(exercise.fen);
        out.opponent = chess::Move::NO_MOVE;
        out.judge    = exercise.judge();
        // Moves of the position, one after the other for a line, each from the position for bm and am.
        const auto moves = [&](const std::vector<std::string>& ucis,
                               bool line) -> std::optional<std::vector<chess::Move>> {
            std::vector<chess::Move> made;
            auto board = out.before;
            for (const auto& uci : ucis) {
                const auto m = chess::uci::uciToMove(board, uci);
                chess::Movelist legal;
                chess::movegen::legalmoves(legal, board);
                if (m == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), m) == legal.end())
                    return std::nullopt;
                made.push_back(m);
                if (line) board.makeMove<true>(m);
            }
            return made;
        };
        for (const auto& line : exercise.lines) {
            auto made = moves(line, true);
            if (!made || made->empty()) return std::nullopt;
            out.lines.push_back(std::move(*made));
        }
        auto best  = moves(exercise.best, false);
        auto avoid = moves(exercise.avoid, false);
        if (!best || !avoid) return std::nullopt;
        out.best  = std::move(*best);
        out.avoid = std::move(*avoid);
        // The solution the arrow shows: the first line, or a single move to find.
        if (!out.lines.empty())
            out.solution = out.lines.front();
        else if (!out.best.empty())
            out.solution = {out.best.front()};
        return out;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<std::size_t> followedLine(const PuzzlePlay& play, std::size_t step, chess::Move move) {
    for (std::size_t k = 0; k < play.lines.size(); ++k) {
        const auto& line = play.lines[k];
        if (line.size() <= step || line[step] != move || play.solution.size() < step) continue;
        if (std::equal(play.solution.begin(), play.solution.begin() + static_cast<std::ptrdiff_t>(step), line.begin()))
            return k;
    }
    return std::nullopt;
}

PuzzleAnswer judgeMove(const PuzzlePlay& play, std::size_t step, const chess::Board& board, chess::Move move) {
    // Another move that mates: Lichess takes it, and so does an exercise.
    const auto mates = [&] {
        auto after = board;
        after.makeMove<true>(move);
        chess::Movelist replies;
        chess::movegen::legalmoves(replies, after);
        return replies.empty() && after.inCheck();
    };
    if (play.exercise()) {
        switch (play.judge) {
            case Exercise::Judge::Lines:
                if (const auto k = followedLine(play, step, move))
                    return step + 1 >= play.lines[*k].size() ? PuzzleAnswer::Solved : PuzzleAnswer::Right;
                return mates() ? PuzzleAnswer::Solved : PuzzleAnswer::Wrong;
            case Exercise::Judge::Best:
                return std::find(play.best.begin(), play.best.end(), move) != play.best.end() || mates()
                           ? PuzzleAnswer::Solved
                           : PuzzleAnswer::Wrong;
            case Exercise::Judge::Avoid:
                if (std::find(play.avoid.begin(), play.avoid.end(), move) != play.avoid.end())
                    return PuzzleAnswer::Wrong;
                return mates() ? PuzzleAnswer::Solved : PuzzleAnswer::Check;
            case Exercise::Judge::Engine:
                return mates() ? PuzzleAnswer::Solved : PuzzleAnswer::Check;
        }
    }
    if (step >= play.solution.size()) return PuzzleAnswer::Wrong;
    if (move == play.solution[step])
        return step + 1 >= play.solution.size() ? PuzzleAnswer::Solved : PuzzleAnswer::Right;
    return mates() ? PuzzleAnswer::Solved : PuzzleAnswer::Wrong;
}

namespace {

struct ThemeName {
    std::string_view key;
    const char* name;
};
// Lichess's themes (its puzzleTheme words), as the interface names them.
constexpr ThemeName THEME_NAMES[] = {
    {"fork", N_("Fork")},
    {"pin", N_("Pin")},
    {"skewer", N_("Skewer")},
    {"discoveredAttack", N_("Discovered attack")},
    {"discoveredCheck", N_("Discovered check")},
    {"doubleCheck", N_("Double check")},
    {"hangingPiece", N_("Hanging piece")},
    {"trappedPiece", N_("Trapped piece")},
    {"sacrifice", N_("Sacrifice")},
    {"deflection", N_("Deflection")},
    {"attraction", N_("Attraction")},
    {"clearance", N_("Clearance")},
    {"interference", N_("Interference")},
    {"intermezzo", N_("Intermezzo")},
    {"capturingDefender", N_("Capture the defender")},
    {"xRayAttack", N_("X-ray attack")},
    {"quietMove", N_("Quiet move")},
    {"defensiveMove", N_("Defensive move")},
    {"zugzwang", N_("Zugzwang")},
    {"advancedPawn", N_("Advanced pawn")},
    {"promotion", N_("Promotion")},
    {"underPromotion", N_("Underpromotion")},
    {"enPassant", N_("En passant")},
    {"castling", N_("Castling")},
    {"exposedKing", N_("Exposed king")},
    {"kingsideAttack", N_("Kingside attack")},
    {"queensideAttack", N_("Queenside attack")},
    {"attackingF2F7", N_("Attacking f2 or f7")},
    {"collinearMove", N_("Collinear move")},
    {"mate", N_("Checkmate")},
    {"mateIn1", N_("Mate in 1")},
    {"mateIn2", N_("Mate in 2")},
    {"mateIn3", N_("Mate in 3")},
    {"mateIn4", N_("Mate in 4")},
    {"mateIn5", N_("Mate in 5 or more")},
    {"backRankMate", N_("Back rank mate")},
    {"smotheredMate", N_("Smothered mate")},
    {"anastasiaMate", N_("Anastasia's mate")},
    {"arabianMate", N_("Arabian mate")},
    {"bodenMate", N_("Boden's mate")},
    {"doubleBishopMate", N_("Double bishop mate")},
    {"dovetailMate", N_("Dovetail mate")},
    {"epauletteMate", N_("Epaulette mate")},
    {"hookMate", N_("Hook mate")},
    {"cornerMate", N_("Corner mate")},
    {"killBoxMate", N_("Kill box mate")},
    {"morphysMate", N_("Morphy's mate")},
    {"operaMate", N_("Opera mate")},
    {"pillsburysMate", N_("Pillsbury's mate")},
    {"balestraMate", N_("Balestra mate")},
    {"blindSwineMate", N_("Blind swine mate")},
    {"swallowstailMate", N_("Swallow's tail mate")},
    {"triangleMate", N_("Triangle mate")},
    {"vukovicMate", N_("Vukovic mate")},
    {"opening", N_("Opening")},
    {"middlegame", N_("Middlegame")},
    {"endgame", N_("Endgame")},
    {"pawnEndgame", N_("Pawn endgame")},
    {"knightEndgame", N_("Knight endgame")},
    {"bishopEndgame", N_("Bishop endgame")},
    {"rookEndgame", N_("Rook endgame")},
    {"queenEndgame", N_("Queen endgame")},
    {"queenRookEndgame", N_("Queen and rook endgame")},
    {"advantage", N_("Advantage")},
    {"crushing", N_("Crushing")},
    {"equality", N_("Equality")},
    {"oneMove", N_("One-move puzzle")},
    {"short", N_("Short puzzle")},
    {"long", N_("Long puzzle")},
    {"veryLong", N_("Very long puzzle")},
    {"master", N_("Master games")},
    {"masterVsMaster", N_("Master vs master games")},
    {"superGM", N_("Super GM games")},
};

}  // namespace

std::string puzzleThemeName(std::string_view key) {
    for (const auto& t : THEME_NAMES)
        if (t.key == key) return TR(t.name);
    return std::string(key);
}

const std::vector<std::string_view>& puzzleThemesShown() {
    static const std::vector<std::string_view> order = [] {
        std::vector<std::string_view> out;
        for (const auto& t : THEME_NAMES) out.push_back(t.key);
        return out;
    }();
    return order;
}

std::string puzzleOpeningName(std::string_view key) {
    std::string out(key);
    std::replace(out.begin(), out.end(), '_', ' ');
    return out;
}

int difficultyOffset(PuzzleDifficulty difficulty) {
    switch (difficulty) {
        case PuzzleDifficulty::Easiest:
            return -600;
        case PuzzleDifficulty::Easier:
            return -300;
        case PuzzleDifficulty::Harder:
            return 300;
        case PuzzleDifficulty::Hardest:
            return 600;
        case PuzzleDifficulty::Normal:
        case PuzzleDifficulty::Range:
            break;
    }
    return 0;
}

const char* difficultyKey(PuzzleDifficulty difficulty) {
    switch (difficulty) {
        case PuzzleDifficulty::Easiest:
            return "easiest";
        case PuzzleDifficulty::Easier:
            return "easier";
        case PuzzleDifficulty::Harder:
            return "harder";
        case PuzzleDifficulty::Hardest:
            return "hardest";
        case PuzzleDifficulty::Normal:
        case PuzzleDifficulty::Range:
            break;
    }
    return "normal";
}

std::pair<int, int> puzzleRangeRatings(int low, int high) {
    return {low <= PUZZLE_RANGE_MIN ? 0 : low, high >= PUZZLE_RANGE_MAX ? 4095 : high};
}

std::string puzzleRangeText(int low, int high) {
    const auto from = low <= PUZZLE_RANGE_MIN ? fmt::format("≤ {}", PUZZLE_RANGE_MIN) : std::to_string(low);
    const auto to   = high >= PUZZLE_RANGE_MAX ? fmt::format("{}+", PUZZLE_RANGE_MAX) : std::to_string(high);
    return from + "–" + to;
}

std::optional<std::pair<int, int>> puzzleRangeIn(std::string_view text) {
    // Two numbers of three or four digits with a dash (or an en dash) between them, spaces allowed around it.
    const auto digits = [&](std::size_t& at) -> std::optional<int> {
        const auto from = at;
        int v           = 0;
        while (at < text.size() && text[at] >= '0' && text[at] <= '9' && at - from < 5) v = v * 10 + (text[at++] - '0');
        const auto n = at - from;
        if (n < 3 || n > 4 || (at < text.size() && text[at] >= '0' && text[at] <= '9')) return std::nullopt;
        return v;
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9' || (i > 0 && text[i - 1] >= '0' && text[i - 1] <= '9')) continue;
        std::size_t at = i;
        const auto a   = digits(at);
        if (!a) continue;
        while (at < text.size() && text[at] == ' ') ++at;
        if (text.substr(at, 1) == "-") {
            at += 1;
        } else if (text.substr(at, 3) == "–") {
            at += 3;
        } else {
            continue;
        }
        while (at < text.size() && text[at] == ' ') ++at;
        const auto b = digits(at);
        if (!b) continue;
        auto low  = std::clamp(std::min(*a, *b), PUZZLE_RANGE_MIN, PUZZLE_RANGE_MAX - PUZZLE_RANGE_STEP);
        auto high = std::clamp(std::max(*a, *b), low + PUZZLE_RANGE_STEP, PUZZLE_RANGE_MAX);
        return std::pair{low, high};
    }
    return std::nullopt;
}

PuzzleChoice readPuzzleChoice(const fs::path& folder) {
    PuzzleChoice out;
    const auto file = folder / "choice.json";
    if (const auto j = readProfileJson(file)) {
        ProfileEntries entries(file);
        entries.entry("theme", [&] { out.theme = j->value("theme", ""); });
        entries.entry("difficulty", [&] {
            const auto key = j->value("difficulty", "normal");
            for (const auto d : {PuzzleDifficulty::Easiest, PuzzleDifficulty::Easier, PuzzleDifficulty::Harder,
                                 PuzzleDifficulty::Hardest})
                if (key == difficultyKey(d)) out.difficulty = d;
            if (key == "range") out.difficulty = PuzzleDifficulty::Range;
        });
        entries.entry("low", [&] { out.low = j->value("low", out.low); });
        entries.entry("high", [&] { out.high = j->value("high", out.high); });
        entries.entry("how", [&] { out.how = j->value("how", out.how); });
        entries.entry("timed_seconds", [&] { out.timed_seconds = j->value("timed_seconds", out.timed_seconds); });
        entries.entry("three_seconds", [&] { out.three_seconds = j->value("three_seconds", out.three_seconds); });
        entries.entry("from", [&] { out.from = j->value("from", out.from); });
        entries.entry("collection", [&] { out.collection = j->value("collection", out.collection); });
        entries.entry("period", [&] { out.period = j->value("period", out.period); });
        entries.entry("by", [&] { out.by_opening = j->value("by", std::string("themes")) == "openings"; });
        entries.sayUnread();
    }
    if (!statsPeriodOf(out.period)) out.period = "30";
    // A way or a clock it does not know (a hand edit, a later version): the default's.
    if (out.how != "series" && out.how != "woodpecker" && !raceKindOf(out.how)) out.how = "series";
    if (out.timed_seconds != 180 && out.timed_seconds != 300) out.timed_seconds = 180;
    if (out.three_seconds != 0 && out.three_seconds != 180 && out.three_seconds != 300) out.three_seconds = 0;
    if (out.from != "offline" && out.from != "collection") out.from = "offline";
    // Kept within the scale, the low bound under the high one (a hand edit).
    out.low  = std::clamp(out.low, PUZZLE_RANGE_MIN, PUZZLE_RANGE_MAX - PUZZLE_RANGE_STEP);
    out.high = std::clamp(out.high, out.low + PUZZLE_RANGE_STEP, PUZZLE_RANGE_MAX);
    return out;
}

bool writePuzzleChoice(const fs::path& folder, const PuzzleChoice& choice) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(
        folder / "choice.json",
        {{"theme", choice.theme},
         {"difficulty", choice.difficulty == PuzzleDifficulty::Range ? "range" : difficultyKey(choice.difficulty)},
         {"low", choice.low},
         {"high", choice.high},
         {"how", choice.how},
         {"timed_seconds", choice.timed_seconds},
         {"three_seconds", choice.three_seconds},
         {"from", choice.from},
         {"collection", choice.collection},
         {"period", choice.period},
         {"by", choice.by_opening ? "openings" : "themes"}});
}

}  // namespace fcg
