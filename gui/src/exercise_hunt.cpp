#include "exercise_hunt.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <type_traits>
#include <utility>

#include <fmt/include/fmt/format.h>
#include <commentary/facts.hpp>
#include <commentary/line.hpp>
#include <commentary/position.hpp>
#include <study/scan_board.hpp>
#include <tour/engine_text.hpp>

#include "engine_client.hpp"
#include "engines.hpp"
#include "i18n.hpp"
#include "mistakes.hpp"
#include "puzzles.hpp"
#include "review_runner.hpp"

namespace fcg {

namespace {

namespace cf = commentary::fact;
using Clock  = std::chrono::steady_clock;

std::optional<chess::Move> legalMove(const chess::Board& board, const std::string& uci) {
    try {
        const auto move = chess::uci::uciToMove(board, uci);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), move) == legal.end()) return std::nullopt;
        return move;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool givesCheck(chess::Board board, chess::Move move) {
    board.makeMove(move);
    return board.inCheck();
}

commentary::Color colourOf(chess::Color c) {
    return c == chess::Color::WHITE ? commentary::Color::White : commentary::Color::Black;
}

// A fact's theme, its key; none for a fact no chip says.
const char* themeOf(const commentary::Fact& fact) {
    return std::visit(
        [](const auto& f) -> const char* {
            using T = std::decay_t<decltype(f)>;
            if constexpr (std::is_same_v<T, cf::Mate>) {
                if (f.pattern == commentary::MatePattern::BackRank) return "backRankMate";
                if (f.pattern == commentary::MatePattern::Smothered) return "smotheredMate";
                if (f.pattern == commentary::MatePattern::Ladder) return "ladderMate";
                switch (f.moves) {
                    case 1:
                        return "mateIn1";
                    case 2:
                        return "mateIn2";
                    case 3:
                        return "mateIn3";
                    case 4:
                        return "mateIn4";
                    default:
                        return f.moves >= 5 ? "mateIn5" : "mate";
                }
            }
            if constexpr (std::is_same_v<T, cf::Fork>) return "fork";
            if constexpr (std::is_same_v<T, cf::Pin>) return "pin";
            if constexpr (std::is_same_v<T, cf::Skewer>) return "skewer";
            if constexpr (std::is_same_v<T, cf::DiscoveredAttack>)
                return f.target.role == commentary::Role::King ? "discoveredCheck" : "discoveredAttack";
            if constexpr (std::is_same_v<T, cf::DoubleCheck>) return "doubleCheck";
            if constexpr (std::is_same_v<T, cf::Hanging>) return "hangingPiece";
            if constexpr (std::is_same_v<T, cf::Trapped>) return "trappedPiece";
            if constexpr (std::is_same_v<T, cf::Sacrifice>) return "sacrifice";
            if constexpr (std::is_same_v<T, cf::Deflection>) return "deflection";
            if constexpr (std::is_same_v<T, cf::Attraction>) return "attraction";
            if constexpr (std::is_same_v<T, cf::Clearance>) return "clearance";
            if constexpr (std::is_same_v<T, cf::Intermezzo>) return "intermezzo";
            if constexpr (std::is_same_v<T, cf::RemovesDefender>) return "capturingDefender";
            if constexpr (std::is_same_v<T, cf::Overloaded>) return "overloaded";
            if constexpr (std::is_same_v<T, cf::Interference>) return "interference";
            if constexpr (std::is_same_v<T, cf::XRay>) return "xRayAttack";
            if constexpr (std::is_same_v<T, cf::Desperado>) return "desperado";
            if constexpr (std::is_same_v<T, cf::TearsShield>) return "shieldSacrifice";
            if constexpr (std::is_same_v<T, cf::GreekGift>) return "classicBishopSacrifice";
            if constexpr (std::is_same_v<T, cf::Promotes>)
                return f.role == commentary::Role::Queen ? "promotion" : "underPromotion";
            if constexpr (std::is_same_v<T, cf::Zugzwang>) return "zugzwang";
            if constexpr (std::is_same_v<T, cf::ExposedKing>) return "exposedKing";
            if constexpr (std::is_same_v<T, cf::KingAttack>) return "kingAttack";
            if constexpr (std::is_same_v<T, cf::ThreatensMate>) return "mateThreat";
            if constexpr (std::is_same_v<T, cf::ThreatensCapture>)
                return f.target.role == commentary::Role::Queen ? "queenAttacked" : nullptr;
            if constexpr (std::is_same_v<T, cf::WinsMaterial>) {
                if (f.taken && f.taken->role == commentary::Role::Queen) return "queenWon";
                if (f.taken && f.taken->role == commentary::Role::Rook) return "rookWon";
                if (f.taken && (f.taken->role == commentary::Role::Bishop || f.taken->role == commentary::Role::Knight))
                    return "pieceWon";
                return "materialWon";
            }
            if constexpr (std::is_same_v<T, cf::PerpetualCheck>) return "perpetualCheck";
            if constexpr (std::is_same_v<T, cf::Stalemate>) return "stalemate";
            if constexpr (std::is_same_v<T, cf::Breakthrough>) return "breakthrough";
            if constexpr (std::is_same_v<T, cf::Race>) return "pawnRace";
            return nullptr;
        },
        fact);
}

// What one move does at once that a theme says even when its line does not cash it in: a threat, a check of two
// pieces, a promotion.
bool immediate(const commentary::Fact& fact) {
    return std::holds_alternative<cf::ThreatensMate>(fact) || std::holds_alternative<cf::ThreatensCapture>(fact) ||
           std::holds_alternative<cf::DoubleCheck>(fact) || std::holds_alternative<cf::Promotes>(fact);
}

struct ThemeName {
    std::string_view key;
    const char* name;
};
// The themes Lichess's puzzles do not have.
constexpr ThemeName OWN_THEMES[] = {
    {"check", N_("Check given")},
    {"mateThreat", N_("Mate threat")},
    {"queenWon", N_("Queen won")},
    {"rookWon", N_("Rook won")},
    {"pieceWon", N_("Piece won")},
    {"materialWon", N_("Material won")},
    {"queenAttacked", N_("Queen attacked")},
    {"kingAttack", N_("King attack")},
    {"ladderMate", N_("Ladder mate")},
    {"desperado", N_("Desperado")},
    {"shieldSacrifice", N_("Sacrifice against the king's pawns")},
    {"classicBishopSacrifice", N_("Classic bishop sacrifice")},
    {"overloaded", N_("Overloaded piece")},
    {"perpetualCheck", N_("Perpetual check")},
    {"stalemate", N_("Stalemate")},
    {"breakthrough", N_("Breakthrough")},
    {"pawnRace", N_("Pawn race")},
};

std::string dateOf(uint32_t date) {
    if (date == 0) return {};
    const auto year = date >> 9, month = (date >> 5) & 15, day = date & 31;
    const auto part = [](uint32_t v, int width) {
        return v == 0 ? std::string(static_cast<std::size_t>(width), '?') : fmt::format("{:0{}}", v, width);
    };
    return part(year, 4) + "." + part(month, 2) + "." + part(day, 2);
}

std::string resultOf(char result) {
    switch (result) {
        case '1':
            return "1-0";
        case '0':
            return "0-1";
        case '=':
            return "1/2-1/2";
        default:
            return "*";
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// The rules

int huntCp(const fastchess::Score& score) {
    if (score.type == fastchess::ScoreType::MATE) {
        const auto moves = static_cast<int>(std::min<int64_t>(std::abs(score.value), 1000));
        return score.value > 0 ? HUNT_MATE - moves : -(HUNT_MATE - moves);
    }
    return static_cast<int>(std::clamp<int64_t>(score.value, -HUNT_MATE + 1000, HUNT_MATE - 1000));
}

ExerciseScore huntScore(const fastchess::Score& score) {
    if (score.type == fastchess::ScoreType::MATE) return {0, static_cast<int>(score.value)};
    return {static_cast<int>(score.value), 0};
}

bool oneMoveDecides(int best, int next) {
    return (best >= HUNT_WINS_BEST && next <= HUNT_WINS_NEXT) || (best >= HUNT_SAVES_BEST && next <= HUNT_SAVES_NEXT);
}

std::optional<int> mistakeJump(int best, std::optional<int> opponent_before) {
    if (!opponent_before) return std::nullopt;
    return best + *opponent_before;  // the side to move's view before the move: −opponent_before
}

HuntKind huntKind(int best, int next, std::optional<int> jump, bool wins, bool saves) {
    // A move that wins is a win or nothing: without the opponent's mistake, it carries on what was won before (a
    // combination's next move), never a save, even when every other move loses.
    if (best >= HUNT_WINS_BEST && next <= HUNT_WINS_NEXT)
        return wins && jump && *jump >= HUNT_MISTAKE ? HuntKind::Wins : HuntKind::None;
    if (saves && best >= HUNT_SAVES_BEST && next <= HUNT_SAVES_NEXT) return HuntKind::Saves;
    return HuntKind::None;
}

bool huntRecapture(const chess::Board& board, std::optional<chess::Move> last, bool last_took, chess::Move best) {
    return last && last_took && board.isCapture(best) && best.to() == last->to();
}

bool huntForcedEscape(const chess::Board& board) {
    if (!board.inCheck()) return false;
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    return legal.size() <= HUNT_ESCAPE_MOVES;
}

bool huntFromMove(const chess::Board& board) { return static_cast<int>(board.fullMoveNumber()) >= HUNT_FROM_MOVE; }

bool huntSideWanted(chess::Color side, bool mine_only, bool white_is_user, bool black_is_user) {
    if (!mine_only) return true;
    return side == chess::Color::WHITE ? white_is_user : black_is_user;
}

// ---------------------------------------------------------------------------
// The themes

std::vector<std::string> themesOfFacts(const std::vector<commentary::Fact>& facts, commentary::Color side, bool check) {
    std::vector<std::pair<uint32_t, std::string>> found;
    for (const auto& f : facts) {
        const char* key = themeOf(f);
        if (!key) continue;
        if (const auto who = commentary::beneficiary(f); who && *who != side) continue;
        found.emplace_back(commentary::salience(f), key);
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<std::string> out;
    const bool says_check = std::any_of(found.begin(), found.end(), [](const auto& f) {
        return f.second == "doubleCheck" || f.second == "discoveredCheck";
    });
    if (check && !says_check) out.emplace_back("check");
    for (const auto& [salience, key] : found) {
        if (out.size() >= 4) break;
        if (std::find(out.begin(), out.end(), key) == out.end()) out.push_back(key);
    }
    return out;
}

std::vector<std::string> exerciseThemes(const chess::Board& board, const std::vector<std::string>& line) {
    if (line.empty()) return {};
    const auto pos   = commentary::Position::fromFen(board.getFen());
    const auto first = legalMove(board, line.front());
    if (!pos || !first) return {};
    std::vector<commentary::Move> moves;
    auto at = *pos;
    for (const auto& u : line) {
        if (moves.size() >= HUNT_SOLUTION_PLIES) break;
        const auto mv = at.parseUci(u);
        if (!mv) break;
        moves.push_back(*mv);
        at.playUnchecked(*mv);
    }
    if (moves.empty()) return {};
    // The line's facts, which it cashes in; of the move's own, those it does at once (a threat, a promotion), or all of
    // them when the line is the move alone.
    std::vector<commentary::Fact> facts;
    if (moves.size() > 1) facts = commentary::lineFacts(*pos, moves);
    for (auto& f : commentary::moveFacts(*pos, moves.front()))
        if (moves.size() == 1 || immediate(f)) facts.push_back(std::move(f));
    return themesOfFacts(facts, colourOf(board.sideToMove()), givesCheck(board, *first));
}

std::string exerciseThemeName(std::string_view key) {
    for (const auto& t : OWN_THEMES)
        if (t.key == key) return TR(t.name);
    return puzzleThemeName(key);
}

// ---------------------------------------------------------------------------
// What a search goes through

HuntGames HuntGames::ofRanges(std::vector<std::pair<uint64_t, uint64_t>> ranges) {
    HuntGames g;
    for (const auto& [from, to] : ranges) {
        if (to <= from) continue;
        g.before_.push_back(g.size_);
        g.size_ += to - from;
        g.ranges_.emplace_back(from, to);
    }
    return g;
}

HuntGames HuntGames::of(std::vector<study::GameId> ids) {
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    std::vector<std::pair<uint64_t, uint64_t>> ranges;
    for (const auto id : ids) {
        if (!ranges.empty() && ranges.back().second == id)
            ++ranges.back().second;
        else
            ranges.emplace_back(id, id + 1);
    }
    return ofRanges(std::move(ranges));
}

HuntGames HuntGames::all(uint64_t games) { return ofRanges({{0, games}}); }

study::GameId HuntGames::at(uint64_t index) const {
    if (ranges_.empty()) return 0;
    const auto it = std::upper_bound(before_.begin(), before_.end(), index);
    const auto r  = static_cast<std::size_t>(std::max<std::ptrdiff_t>(0, (it - before_.begin()) - 1));
    return ranges_[r].first + (index - before_[r]);
}

void HuntCounts::add(const HuntCounts& o) {
    games += o.games;
    positions += o.positions;
    decisive += o.decisive;
    filtered += o.filtered;
    kept += o.kept;
    found += o.found;
    wins += o.wins;
    saves += o.saves;
    missed += o.missed;
    confirmed_decisive += o.confirmed_decisive;
    confirmed_filtered += o.confirmed_filtered;
    seconds += o.seconds;
}

bool HuntState::isDone(uint64_t index) const {
    return index < done_below || std::binary_search(done_above.begin(), done_above.end(), index);
}

void HuntState::markDone(uint64_t index) {
    if (isDone(index)) return;
    done_above.insert(std::lower_bound(done_above.begin(), done_above.end(), index), index);
    while (!done_above.empty() && done_above.front() == done_below) {
        done_above.erase(done_above.begin());
        ++done_below;
    }
}

nlohmann::json huntStateJson(const HuntState& s) {
    nlohmann::json ranges = nlohmann::json::array();
    for (const auto& [from, to] : s.games.ranges()) ranges.push_back({from, to});
    const auto& c         = s.counts;
    nlohmann::json counts = {{"games", c.games},
                             {"positions", c.positions},
                             {"decisive", c.decisive},
                             {"filtered", c.filtered},
                             {"kept", c.kept},
                             {"found", c.found},
                             {"wins", c.wins},
                             {"saves", c.saves},
                             {"missed", c.missed},
                             {"confirmed_decisive", c.confirmed_decisive},
                             {"confirmed_filtered", c.confirmed_filtered},
                             {"seconds", c.seconds}};
    nlohmann::json names  = nlohmann::json::array();  // a name typed as a string, an account's as {"account": name}
    for (const auto& name : s.names) {
        if (name.account)
            names.push_back({{"account", name.name}});
        else
            names.push_back(name.name);
    }
    return {{"collection", s.collection},
            {"database", s.database},
            {"folder", s.folder},
            {"filter", s.filter},
            {"games", ranges},
            {"done_below", s.done_below},
            {"done_above", s.done_above},
            {"wins", s.wins},
            {"saves", s.saves},
            {"mine_only", s.mine_only},
            {"names", names},
            {"threads", s.threads},
            {"paused", s.paused},
            {"confirm_all", s.confirm_all},
            {"counts", counts},
            {"started", s.started},
            {"running", s.running}};
}

std::optional<HuntState> huntStateOf(const nlohmann::json& j) {
    if (!j.is_object()) return std::nullopt;
    try {
        HuntState s;
        s.collection = j.value("collection", "");
        s.database   = j.value("database", "");
        s.folder     = j.value("folder", "");
        s.filter     = j.value("filter", "");
        if (s.collection.empty() || s.folder.empty()) return std::nullopt;
        std::vector<std::pair<uint64_t, uint64_t>> ranges;
        if (const auto it = j.find("games"); it != j.end() && it->is_array())
            for (const auto& r : *it)
                if (r.is_array() && r.size() == 2 && r[0].is_number_unsigned() && r[1].is_number_unsigned())
                    ranges.emplace_back(r[0].get<uint64_t>(), r[1].get<uint64_t>());
        s.games      = HuntGames::ofRanges(std::move(ranges));
        s.done_below = std::min(j.value("done_below", uint64_t{0}), s.games.size());
        if (const auto it = j.find("done_above"); it != j.end() && it->is_array())
            for (const auto& d : *it)
                if (d.is_number_unsigned() && d.get<uint64_t>() < s.games.size())
                    s.done_above.push_back(d.get<uint64_t>());
        std::sort(s.done_above.begin(), s.done_above.end());
        s.done_above.erase(std::unique(s.done_above.begin(), s.done_above.end()), s.done_above.end());
        std::erase_if(s.done_above, [&](uint64_t d) { return d < s.done_below; });
        s.wins      = j.value("wins", true);
        s.saves     = j.value("saves", true);
        s.mine_only = j.value("mine_only", false);
        if (const auto it = j.find("names"); it != j.end() && it->is_array())
            for (const auto& n : *it)
                if (n.is_string())
                    s.names.emplace_back(n.get<std::string>());
                else if (n.is_object() && n.contains("account") && n["account"].is_string())
                    s.names.emplace_back(n["account"].get<std::string>(), true);
        s.threads     = std::max(1, j.value("threads", 1));
        s.paused      = j.value("paused", false);
        s.confirm_all = j.value("confirm_all", false);
        if (const auto it = j.find("counts"); it != j.end() && it->is_object()) {
            auto& c              = s.counts;
            c.games              = it->value("games", uint64_t{0});
            c.positions          = it->value("positions", uint64_t{0});
            c.decisive           = it->value("decisive", uint64_t{0});
            c.filtered           = it->value("filtered", uint64_t{0});
            c.kept               = it->value("kept", uint64_t{0});
            c.found              = it->value("found", uint64_t{0});
            c.wins               = it->value("wins", uint64_t{0});
            c.saves              = it->value("saves", uint64_t{0});
            c.missed             = it->value("missed", uint64_t{0});
            c.confirmed_decisive = it->value("confirmed_decisive", uint64_t{0});
            c.confirmed_filtered = it->value("confirmed_filtered", uint64_t{0});
            c.seconds            = it->value("seconds", 0.0);
        }
        s.started = j.value("started", int64_t{0});
        s.running = j.value("running", 0.0);
        return s;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

HuntEstimate huntEstimate(uint64_t games, int threads, bool wins, bool saves) {
    HuntEstimate e;
    e.seconds        = static_cast<double>(games) * HUNT_SECONDS_A_GAME / std::max(1, threads);
    const double per = (wins ? HUNT_WINS_A_GAME : 0.0) + (saves ? HUNT_SAVES_A_GAME : 0.0);
    e.exercises      = static_cast<uint64_t>(std::llround(static_cast<double>(games) * per));
    return e;
}

double huntSecondsLeft(const HuntState& state, int threads) {
    const auto left = state.games.size() - std::min(state.games.size(), state.done());
    // Its own pace once a few games are done (a game the user did not play takes nothing: counted too).
    const double per_game = state.counts.games >= 5 && state.counts.seconds > 0
                                ? state.counts.seconds / static_cast<double>(state.counts.games)
                                : HUNT_SECONDS_A_GAME;
    return static_cast<double>(left) * per_game / std::max(1, threads);
}

std::string huntCollectionName(const std::string& database, const std::string& filter) {
    return filter.empty() ? trf("Exercises · {}", database) : trf("Exercises · {} · {}", database, filter);
}

// ---------------------------------------------------------------------------
// The analysis engine

namespace {

class EngineHuntSearcher final : public HuntSearcher {
   public:
    explicit EngineHuntSearcher(EngineEntry engine) : engine_(std::move(engine)) {}
    ~EngineHuntSearcher() override { process_.stop(); }

    bool newGame() override {
        if (!started_ && !start()) return false;
        (void)process_.send("ucinewgame");
        return ready();
    }

    std::optional<std::vector<AnalysisLine>> search(const AnalysisPosition& position, uint64_t nodes, int lines,
                                                    const std::atomic<bool>& stop) override {
        if (!started_ && !start()) return std::nullopt;
        if (lines != multipv_) {
            set("MultiPV", std::to_string(lines));
            multipv_ = lines;
        }
        if (position.chess960 != chess960_) {
            set("UCI_Chess960", position.chess960 ? "true" : "false");
            chess960_ = position.chess960;
        }
        (void)process_.send(positionCommand(position));
        SearchLimit limit;
        limit.nodes = nodes;
        (void)process_.send(goCommand(limit));
        std::vector<AnalysisLine> seen, out(static_cast<std::size_t>(lines));
        std::vector<bool> exact(static_cast<std::size_t>(lines));
        // A generous deadline: an engine of 20,000 nodes a second at least, as the review allows.
        auto deadline = Clock::now() + std::chrono::seconds(30) + std::chrono::milliseconds(nodes / 20);
        bool stopped = false, got = false;
        while (!got) {
            for (const auto& line : process_.take()) {
                if (line.kind != EngineProcess::Line::Kind::Out) continue;
                if (line.text.rfind("bestmove", 0) == 0) {
                    got = true;
                    break;
                }
                if (!takeInfoLine(seen, line.text, lines)) continue;
                // A fail high or low has a line of one move: each rank's last line without a bound stays.
                for (std::size_t r = 0; r < seen.size() && r < out.size(); ++r) {
                    const auto& l = seen[r];
                    if (l.score && !l.pv.empty() && !l.lowerbound && !l.upperbound) {
                        out[r]   = l;
                        exact[r] = true;
                    }
                }
            }
            if (got) break;
            if (!process_.running()) {
                error_ = trf("{} stopped during a search.", engine_.name);
                return std::nullopt;
            }
            if (stop && !stopped) {
                (void)process_.send("stop");
                stopped  = true;
                deadline = Clock::now() + std::chrono::seconds(5);
            }
            if (Clock::now() >= deadline) {
                if (!stopped) error_ = trf("{} did not give its move in time.", engine_.name);
                return std::nullopt;
            }
            process_.wait(std::chrono::milliseconds(20));
        }
        if (stopped) return std::nullopt;
        for (std::size_t r = 0; r < out.size(); ++r)
            if (!exact[r] && r < seen.size() && seen[r].score && !seen[r].pv.empty()) out[r] = seen[r];
        while (!out.empty() && (!out.back().score || out.back().pv.empty())) out.pop_back();
        return out;
    }

    std::string error() const override { return error_; }

   private:
    template <typename Each>
    bool waitFor(std::string_view word, std::chrono::milliseconds timeout, Each&& each) {
        const auto until = Clock::now() + timeout;
        while (Clock::now() < until) {
            for (const auto& line : process_.take()) {
                if (line.kind != EngineProcess::Line::Kind::Out) continue;
                if (line.text.rfind(word, 0) == 0) return true;
                each(line.text);
            }
            if (!process_.running()) return false;
            process_.wait(std::chrono::milliseconds(20));
        }
        return false;
    }

    bool ready() {
        (void)process_.send("isready");
        if (waitFor("readyok", std::chrono::seconds(60), [](const std::string&) {})) return true;
        error_ = trf("{} does not answer isready.", engine_.name);
        return false;
    }

    void set(const std::string& name, const std::string& value) {
        if (std::any_of(options_.begin(), options_.end(), [&](const auto& o) { return o.name == name; }))
            (void)process_.send("setoption name " + name + " value " + value);
    }

    bool start() {
        started_ = true;
        std::string why;
        if (!process_.start(engineLaunch(engine_), why)) {
            error_ = trf("Cannot start {}: {}", engine_.name, toUtf8(why));
            return false;
        }
        (void)process_.send("uci");
        if (!waitFor("uciok", ENGINE_STARTUP_TIME, [&](const std::string& line) {
                if (auto o = parseUciOption(line)) options_.push_back(std::move(*o));
            })) {
            error_ = trf("{} does not answer uci: is it a UCI engine?", engine_.name);
            return false;
        }
        // The library's values, as a game sends them, buttons aside; then the search's own: one thread, a hash of the
        // review's fixed size, two lines.
        for (const auto& [name, value] : tour::forEngine(engine_.options)) {
            if (name == "Threads" || name == "Hash" || name == "MultiPV" || name == "UCI_AnalyseMode") continue;
            const auto it =
                std::find_if(options_.begin(), options_.end(), [&](const auto& o) { return o.name == name; });
            if (it == options_.end() || it->type == "button") continue;
            set(name, value);
        }
        set("UCI_AnalyseMode", "true");
        set("Threads", "1");
        set("Hash", std::to_string(REVIEW_HASH_MB));
        set("MultiPV", "2");
        multipv_ = 2;
        return ready();
    }

    EngineEntry engine_;
    EngineProcess process_;
    std::vector<UciOptionInfo> options_;
    bool started_  = false;
    bool chess960_ = false;
    int multipv_   = 1;
    std::string error_;
};

}  // namespace

std::unique_ptr<HuntSearcher> engineHuntSearcher(const EngineEntry& engine) {
    return std::make_unique<EngineHuntSearcher>(engine);
}

// ---------------------------------------------------------------------------
// One game

std::optional<HuntGame> huntGameOf(const study::Snapshot& snapshot, study::GameId id) {
    if (id >= snapshot.games() || snapshot.deleted(id)) return std::nullopt;
    // Its moves read on its board, as the searches read them.
    const auto m = snapshot.gameMoves(id);
    study::ScanBoard scan;
    if (!study::startOf(snapshot, id, m.flags, scan)) return std::nullopt;
    HuntGame g;
    g.start.set960((m.flags & study::GAME_CHESS960) != 0);
    if (!g.start.setFen(scan.fen())) return std::nullopt;
    chess::Board board = g.start;
    study::Cursor cursor(m.codes, m.plies);
    for (;;) {
        const int code = cursor.next(scan);
        if (code == study::Cursor::END) break;
        const auto move = study::moveOfCode(board, scan, code);
        if (!move) break;
        g.moves.push_back(*move);
        board.makeMove(*move);
        scan.play(scan.decode(code));
    }
    const auto row  = snapshot.row(id);
    g.ref.id        = id;
    g.ref.white     = std::string(row.white);
    g.ref.black     = std::string(row.black);
    g.ref.event     = std::string(row.event);
    g.ref.date      = dateOf(row.date);
    g.ref.result    = resultOf(row.result);
    const auto name = [](const std::string& n) { return n.empty() || n == "?" ? std::string("?") : n; };
    g.name          = name(g.ref.white) + " – " + name(g.ref.black);
    if (const auto year = row.date >> 9; year > 0) g.name += fmt::format(", {}", year);
    return g;
}

std::optional<ExerciseGameText> exerciseGameText(const study::Snapshot& snapshot, const Exercise& e) {
    if (!e.game) return std::nullopt;
    const auto game = huntGameOf(snapshot, e.game->id);
    if (!game || e.game->ply < 0 || static_cast<std::size_t>(e.game->ply) >= game->moves.size()) return std::nullopt;
    ExerciseGameText out;
    chess::Board board = game->start;
    const auto start   = board.getFen();
    if (start != chess::constants::STARTPOS || board.chess960()) out.start_fen = start;
    for (int i = 0; i < e.game->ply; ++i) {
        const auto move = game->moves[static_cast<std::size_t>(i)];
        out.moves.push_back(chess::uci::moveToUci(move, board.chess960()));
        board.makeMove(move);
    }
    // Still the exercise's position (its squares, side, castling, en passant): the database not changed since.
    const auto fields = [](const std::string& fen) {
        std::string out;
        int spaces = 0;
        for (const char c : fen) {
            if (c == ' ' && ++spaces == 4) break;
            out += c;
        }
        return out;
    };
    if (fields(board.getFen()) != fields(e.fen)) return std::nullopt;
    for (const auto& [key, value] : snapshot.game(e.game->id).tags)
        if (key != "FEN" && key != "SetUp") out.tags.emplace_back(key, value);
    return out;
}

std::optional<HuntResult> huntGame(const HuntGame& game, const HuntOptions& o, HuntSearcher& searcher,
                                   const std::function<bool()>& hold, const std::atomic<bool>& stop) {
    HuntResult out;
    out.counts.games = 1;
    // A position is a candidate when a move was played from it, from move 10, its side wanted.
    const auto candidate = [&](const chess::Board& b, std::size_t ply) {
        return ply < game.moves.size() && huntFromMove(b) &&
               huntSideWanted(b.sideToMove(), o.mine_only, game.white_is_user, game.black_is_user);
    };
    bool any = false;
    {
        chess::Board b = game.start;
        for (std::size_t ply = 0; ply < game.moves.size() && !any; ++ply) {
            any = candidate(b, ply);
            b.makeMove(game.moves[ply]);
        }
    }
    if (!any) return out;  // nothing to search: too short, or not the user's
    if (!hold()) return std::nullopt;
    if (!searcher.newGame()) return std::nullopt;
    chess::Board board = game.start;
    AnalysisPosition position{game.start.getFen(), {}, game.start.chess960()};
    std::optional<int> before;  // the best of the position before, its side to move's
    std::optional<chess::Move> last;
    bool last_took = false;
    for (std::size_t ply = 0; ply < game.moves.size(); ++ply) {
        const auto move = game.moves[ply];
        const bool cand = candidate(board, ply);
        bool reference  = false;  // the next position's opponent's mistake needs this one's best
        if (o.wins) {
            chess::Board after = board;
            after.makeMove(move);
            reference = candidate(after, ply + 1);
        }
        std::optional<int> best_now;
        if (cand || reference) {
            if (!hold()) return std::nullopt;
            const auto lines = searcher.search(position, o.screen_nodes, 2, stop);
            if (!lines) return std::nullopt;
            if (!lines->empty() && lines->front().score) best_now = huntCp(*lines->front().score);
            if (cand) {
                ++out.counts.positions;
                const auto two = [](const std::vector<AnalysisLine>& l) {
                    return l.size() >= 2 && l[0].score && l[1].score && !l[0].pv.empty() && !l[1].pv.empty();
                };
                if (two(*lines)) {
                    const int best      = huntCp(*(*lines)[0].score);
                    const int next      = huntCp(*(*lines)[1].score);
                    const auto jump     = mistakeJump(best, before);
                    const auto excluded = [&](const std::string& uci) {
                        const auto m = legalMove(board, uci);
                        return !m || huntRecapture(board, last, last_took, *m) || huntForcedEscape(board);
                    };
                    const bool decides = oneMoveDecides(best, next);
                    const bool out_    = excluded((*lines)[0].pv[0]);
                    const auto kind    = out_ ? HuntKind::None : huntKind(best, next, jump, o.wins, o.saves);
                    if (decides) ++out.counts.decisive;
                    if (decides && !out_) ++out.counts.filtered;
                    if (kind != HuntKind::None) ++out.counts.kept;
                    if (kind != HuntKind::None || (o.confirm_all && decides)) {
                        if (!hold()) return std::nullopt;
                        const auto deep = searcher.search(position, o.confirm_nodes, 2, stop);
                        if (!deep) return std::nullopt;
                        if (two(*deep)) {
                            const auto& l0       = (*deep)[0];
                            const auto& l1       = (*deep)[1];
                            const int best2      = huntCp(*l0.score);
                            const int next2      = huntCp(*l1.score);
                            const bool decides2  = oneMoveDecides(best2, next2);
                            const bool excluded2 = excluded(l0.pv[0]);
                            if (o.confirm_all && decides2) ++out.counts.confirmed_decisive;
                            if (o.confirm_all && decides2 && !excluded2) ++out.counts.confirmed_filtered;
                            const auto kind2 =
                                excluded2 ? HuntKind::None : huntKind(best2, next2, jump, o.wins, o.saves);
                            if (kind2 != HuntKind::None) {
                                Exercise e;
                                e.fen        = board.getFen();
                                e.name       = game.name;
                                e.best       = {l0.pv[0]};
                                e.game       = game.ref;
                                e.game->ply  = static_cast<int>(ply);
                                e.kind       = kind2 == HuntKind::Wins ? "wins" : "saves";
                                e.best_score = huntScore(*l0.score);
                                e.next_score = huntScore(*l1.score);
                                e.next       = l1.pv[0];
                                e.played     = chess::uci::moveToUci(move, board.chess960());
                                e.solution.assign(l0.pv.begin(),
                                                  l0.pv.begin() + static_cast<std::ptrdiff_t>(
                                                                      std::min(l0.pv.size(), HUNT_SOLUTION_PLIES)));
                                e.themes = exerciseThemes(board, e.solution);
                                ++out.counts.found;
                                ++(kind2 == HuntKind::Wins ? out.counts.wins : out.counts.saves);
                                if (e.missedInGame()) ++out.counts.missed;
                                out.exercises.push_back(std::move(e));
                            }
                        }
                    }
                }
            }
        }
        before    = best_now;
        last_took = board.isCapture(move);
        last      = move;
        position.moves.push_back(chess::uci::moveToUci(move, board.chess960()));
        board.makeMove(move);
    }
    return out;
}

// ---------------------------------------------------------------------------
// The search's processes

ExerciseHunt::ExerciseHunt(Setup setup) : setup_(std::move(setup)) {
    options_.wins        = setup_.state.wins;
    options_.saves       = setup_.state.saves;
    options_.mine_only   = setup_.state.mine_only;
    options_.confirm_all = setup_.state.confirm_all;
    const int processes  = std::max(1, setup_.processes);
    allowance_           = processes;
    for (int i = 0; i < processes; ++i) threads_.emplace_back([this, i] { work(i); });
}

ExerciseHunt::~ExerciseHunt() {
    cancel();
    for (auto& t : threads_)
        if (t.joinable()) t.join();
}

void ExerciseHunt::setAllowance(int processes) {
    if (allowance_.exchange(std::max(0, processes)) != processes) {
        std::lock_guard lock(mutex_);
        wake_.notify_all();
    }
}

void ExerciseHunt::setPaused(bool paused) {
    if (paused_.exchange(paused) != paused) {
        std::lock_guard lock(mutex_);
        wake_.notify_all();
    }
}

void ExerciseHunt::cancel() {
    cancel_ = true;
    std::lock_guard lock(mutex_);
    wake_.notify_all();
}

std::vector<HuntResult> ExerciseHunt::take() {
    std::lock_guard lock(mutex_);
    return std::exchange(results_, {});
}

bool ExerciseHunt::ended() const {
    std::lock_guard lock(mutex_);
    return ended_ >= static_cast<int>(threads_.size());
}

bool ExerciseHunt::finished() const {
    std::lock_guard lock(mutex_);
    return ended_ >= static_cast<int>(threads_.size()) && !failed_ && !cancel_ && next_ >= setup_.state.games.size();
}

std::string ExerciseHunt::error() const {
    std::lock_guard lock(mutex_);
    return error_;
}

bool ExerciseHunt::hold(int worker) {
    std::unique_lock lock(mutex_);
    while (!cancel_ && (paused_ || worker >= allowance_)) wake_.wait_for(lock, std::chrono::milliseconds(250));
    return !cancel_;
}

std::optional<uint64_t> ExerciseHunt::next() {
    std::lock_guard lock(mutex_);
    while (next_ < setup_.state.games.size() && setup_.state.isDone(next_)) ++next_;
    if (next_ >= setup_.state.games.size()) return std::nullopt;
    return next_++;
}

void ExerciseHunt::work(int worker) {
    std::unique_ptr<HuntSearcher> searcher;
    const auto& names = setup_.state.names;
    while (hold(worker)) {
        const auto index = next();
        if (!index) break;
        HuntResult result;
        auto game = setup_.snapshot ? huntGameOf(*setup_.snapshot, setup_.state.games.at(*index)) : std::nullopt;
        if (game) {
            game->ref.folder   = setup_.state.folder;
            game->ref.database = setup_.state.database;
            if (options_.mine_only) {
                game->white_is_user = isUserName(game->ref.white, names);
                game->black_is_user = isUserName(game->ref.black, names);
            }
            if (!searcher && setup_.searchers) searcher = setup_.searchers();
            if (!searcher) {
                std::lock_guard lock(mutex_);
                failed_ = true;
                error_  = TR("No engine to search with.");
                cancel_ = true;
                wake_.notify_all();
                break;
            }
            // Its time, the waits aside: the pace the time left is told by.
            const auto started = Clock::now();
            double waited      = 0;
            const auto held    = [&] {
                const auto at = Clock::now();
                --searching_;
                const bool go = hold(worker);
                ++searching_;
                waited += std::chrono::duration<double>(Clock::now() - at).count();
                return go;
            };
            ++searching_;
            auto found = huntGame(*game, options_, *searcher, held, cancel_);
            --searching_;
            if (!found) {
                if (cancel_) break;
                std::lock_guard lock(mutex_);
                failed_ = true;
                error_  = searcher->error();
                cancel_ = true;
                wake_.notify_all();
                break;
            }
            result                = std::move(*found);
            result.counts.seconds = std::chrono::duration<double>(Clock::now() - started).count() - waited;
        } else {
            result.counts.games = 1;  // a game deleted, or one that does not replay: gone through
        }
        result.index = *index;
        std::lock_guard lock(mutex_);
        results_.push_back(std::move(result));
    }
    std::lock_guard lock(mutex_);
    ++ended_;
}

}  // namespace fcg
