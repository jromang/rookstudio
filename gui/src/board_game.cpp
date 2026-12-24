#include "board_game.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <map>
#include <random>

#include <engine/uci_engine.hpp>
#include <tour/engine_text.hpp>
#include <tour/pgn_file.hpp>
#include <tour/util.hpp>

#include <fmt/include/fmt/format.h>
#include <fmt/include/fmt/ranges.h>

#include "board_text.hpp"
#include "board_variant.hpp"
#include "endgames.hpp"
#include "engine_remarks.hpp"
#include "engines.hpp"
#include "exercise_hunt.hpp"
#include "i18n.hpp"
#include "review_runner.hpp"

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

// An engine playing a game (EnginePlayer), from the game's thread; or, with a `seat`, the user, whose moves the window
// gives there. A pause (#218) interrupts either, as resigning and a move taken back do; Move now hurries the engine.
class Player {
   public:
    // `in_process`: a player computed in the program (#129), its moves asked by the game's loop, no process started.
    Player(const EngineEntry& entry, const std::atomic<bool>& stop, const std::atomic<bool>& resign,
           const std::atomic<bool>& takeback, const std::atomic<bool>& pause, const std::atomic<bool>& move_now,
           BoardSeat* seat = nullptr, bool in_process = false)
        : stop_(stop),
          resign_(resign),
          takeback_(takeback),
          pause_(pause),
          seat_(seat),
          in_process_(in_process && !seat),
          engine_(
              entry, stop, [&resign, &takeback, &pause] { return resign || takeback || pause; },
              [&move_now] { return move_now.load(); }) {}

    // Started, given the library's option values (and Chess960 when asked), then the options of `more` it has, and
    // ready. False with the reason.
    bool start(bool chess960, std::string& error, const std::vector<std::pair<std::string, std::string>>& more = {}) {
        return seat_ || in_process_ || engine_.start(chess960, error, more);
    }

    bool newGame() { return seat_ || in_process_ || engine_.newGame(); }

    // Its move for the position, within `budget` (its clock and the margin): the move in UCI, or nullopt (out of
    // time, stopped, resigned, a move taken back, paused, or the engine ended). `info` gets each info line with a
    // score. The user's turn is the moves played before it, `ply`: an electronic board following the game holds their
    // clock (`held`, then `released` once it runs). With `stop_late`, an engine still searching at the end of its
    // budget is stopped and the move it then gives taken.
    std::optional<std::string> go(const std::string& position, const std::string& go, std::chrono::milliseconds budget,
                                  const std::function<void(const std::string&)>& info, int ply = 0,
                                  const std::function<void()>& held = {}, const std::function<void()>& released = {},
                                  bool stop_late = false) {
        if (seat_) return userMove(budget, ply, held, released);
        return engine_.go(position, go, budget, info, stop_late);
    }

    [[nodiscard]] bool alive() const { return seat_ || in_process_ || engine_.alive(); }
    [[nodiscard]] bool human() const { return seat_ != nullptr; }
    [[nodiscard]] bool inProcess() const { return in_process_; }
    [[nodiscard]] EnginePlayer& engine() { return engine_; }
    void quit() {
        if (!seat_ && !in_process_) engine_.quit();
    }

   private:
    // The user's move, given by the window while their turn lasts: nullopt when their clock ran out, the games were
    // stopped, they resigned, took a move back or paused. A move given before their turn is not taken.
    // An electronic board following the game holds the clock first, until the engine's move stands on it (or a move
    // is given meanwhile, taking no time).
    std::optional<std::string> userMove(std::chrono::milliseconds budget, int ply, const std::function<void()>& held,
                                        const std::function<void()>& released) {
        std::unique_lock lock(seat_->mutex);
        seat_->move.reset();
        seat_->turn     = true;
        const auto done = [&] { return seat_->move || stop_ || resign_ || takeback_ || pause_; };
        // A release given for this turn before it began may be stale (a move taken back and made again): the window
        // gives it again while the boards agree.
        seat_->released = -1;
        if (seat_->follow) {
            lock.unlock();
            if (held) held();
            lock.lock();
            seat_->cv.wait(lock, [&] { return done() || !seat_->follow || seat_->released == ply || stop_; });
            lock.unlock();
            if (released) released();
            lock.lock();
        }
        seat_->cv.wait_until(lock, Clock::now() + budget, done);
        seat_->turn = false;
        return std::exchange(seat_->move, std::nullopt);
    }

    const std::atomic<bool>& stop_;
    const std::atomic<bool>& resign_;
    const std::atomic<bool>& takeback_;
    const std::atomic<bool>& pause_;
    BoardSeat* seat_ = nullptr;
    bool in_process_ = false;
    EnginePlayer engine_;
};

// The game as the user sees it while they play it: the engine's scores, depths and lines left out.
ReplayGame withoutEvaluations(ReplayGame game) {
    for (auto& m : game.moves) {
        m.score.reset();
        m.wdl.reset();
        m.depth    = 0;
        m.seldepth = 0;
        m.nodes    = 0;
        m.nps      = 0;
        m.tbhits   = 0;
        m.pv.clear();
    }
    return game;
}

std::string today() {
    const auto now = std::time(nullptr);
    const auto local = localTime(now);
    char text[16];
    std::strftime(text, sizeof(text), "%Y.%m.%d", &local);
    return text;
}

int64_t msOf(double seconds) { return static_cast<int64_t>(seconds * 1000); }

// A number of a TimeControl ("5400", "0.5"), whatever the locale; none for anything else. Its digits as a whole
// number divided by a power of ten: the double the same literal gives ("0.6" is 6 / 10).
std::optional<double> pgnNumber(std::string_view s) {
    double digits = 0, scale = 1;
    bool dot = false, digit = false;
    for (const char c : s) {
        if (c >= '0' && c <= '9') {
            digit  = true;
            digits = digits * 10 + (c - '0');
            if (dot) scale *= 10;
        } else if (c == '.' && !dot) {
            dot = true;
        } else {
            return std::nullopt;
        }
    }
    if (!digit || s.size() > 15) return std::nullopt;
    return digits / scale;
}

std::vector<std::string_view> splitOn(std::string_view s, char by) {
    std::vector<std::string_view> out;
    while (true) {
        const auto at = s.find(by);
        out.push_back(s.substr(0, at));
        if (at == std::string_view::npos) return out;
        s.remove_prefix(at + 1);
    }
}

}  // namespace

void to_json(nlohmann::json& j, const GameClock& c) {
    // A clock as before is written as before.
    j = {{"base_s", c.base_s}, {"inc_s", c.inc_s}};
    if (c.moves > 0) j["moves"] = c.moves;
    if (!c.more.empty()) {
        auto more = nlohmann::json::array();
        for (const auto& p : c.more) more.push_back({{"moves", p.moves}, {"base_s", p.base_s}, {"inc_s", p.inc_s}});
        j["more"] = std::move(more);
    }
    if (c.delay) j["delay"] = true;
    if (c.move_s > 0) j["move_s"] = c.move_s;
    if (c.none) j["none"] = true;
}

void from_json(const nlohmann::json& j, GameClock& c) {
    const GameClock d;
    GameClock out;
    out.base_s = j.value("base_s", d.base_s);
    out.inc_s  = j.value("inc_s", d.inc_s);
    out.moves  = std::max(0, j.value("moves", 0));
    if (const auto it = j.find("more"); it != j.end()) {
        for (const auto& p : *it) {
            out.more.push_back({std::max(0, p.value("moves", 0)), p.value("base_s", 0.0), p.value("inc_s", 0.0)});
            if (out.more.size() == 2) break;
        }
    }
    out.delay  = j.value("delay", false);
    out.move_s = j.value("move_s", 0.0);
    out.none   = j.value("none", false);
    c          = std::move(out);
}

GameClock fixedClock(double seconds) {
    GameClock c;
    c.base_s = c.inc_s = 0;
    c.move_s           = seconds;
    return c;
}

GameClock noClock() {
    GameClock c;
    c.base_s = c.inc_s = 0;
    c.none             = true;
    return c;
}

bool plainClock(const GameClock& c) { return c.moves <= 0 && c.more.empty() && !c.delay && c.move_s <= 0 && !c.none; }

std::vector<ClockPeriod> clockPeriods(const GameClock& c) {
    std::vector<ClockPeriod> out{{std::max(0, c.moves), c.base_s, c.inc_s}};
    // A period that lasts to the end has none after it.
    if (c.moves > 0)
        for (const auto& p : c.more) {
            out.push_back(p);
            if (p.moves <= 0) break;
        }
    return out;
}

PeriodAt clockPeriodAt(const GameClock& c, int made) {
    if (c.none || c.move_s > 0) return {};
    const auto periods = clockPeriods(c);
    int start          = 0;
    for (std::size_t i = 0; i < periods.size(); ++i) {
        const auto& p = periods[i];
        if (p.moves <= 0) return {static_cast<int>(i), 0};
        if (made < start + p.moves) return {static_cast<int>(i), start + p.moves - made};
        start += p.moves;
    }
    // Past the last period, which counts moves: it repeats.
    const int last = static_cast<int>(periods.size()) - 1;
    const int each = periods.back().moves;
    return {last, each - (made - start) % each};
}

int64_t clockStartMs(const GameClock& c) {
    if (c.none) return 0;
    if (c.move_s > 0) return msOf(c.move_s);
    return msOf(c.base_s);
}

int64_t clockIncMs(const GameClock& c, int made) {
    if (c.none || c.move_s > 0 || c.delay) return 0;
    return msOf(clockPeriods(c)[static_cast<std::size_t>(clockPeriodAt(c, made).index)].inc_s);
}

int64_t clockDelayMs(const GameClock& c, int made) {
    if (c.none || c.move_s > 0 || !c.delay) return 0;
    return msOf(clockPeriods(c)[static_cast<std::size_t>(clockPeriodAt(c, made).index)].inc_s);
}

std::optional<int64_t> clockAllowance(const GameClock& c, int made, int64_t left) {
    if (c.none) return std::nullopt;
    if (c.move_s > 0) return msOf(c.move_s);
    return left + clockDelayMs(c, made);
}

int64_t clockMoveMs(const GameClock& c, int made, int64_t left) {
    if (c.none) return 0;
    if (c.move_s > 0) return msOf(c.move_s);
    const auto at    = clockPeriodAt(c, made);
    const int64_t of = at.to_go > 0 ? at.to_go + 2 : 40;
    const auto more  = c.delay ? clockDelayMs(c, made) : clockIncMs(c, made);
    const auto share = std::max<int64_t>(0, left) / of + more;
    return std::min(share, std::max<int64_t>(0, left) / 2 + clockDelayMs(c, made));
}

int64_t clockRunning(const GameClock& c, int made, int64_t left, int64_t elapsed) {
    if (c.none) return left;
    return left - std::max<int64_t>(0, elapsed - clockDelayMs(c, made));
}

bool clockLost(const GameClock& c, int made, int64_t left, int64_t spent) {
    const auto allowance = clockAllowance(c, made, left);
    return allowance && spent > *allowance + CLOCK_MARGIN.count();
}

int64_t clockAfterMove(const GameClock& c, int made, int64_t left, int64_t spent, bool increment) {
    if (c.none) return left;
    if (c.move_s > 0) return msOf(c.move_s);
    const auto periods = clockPeriods(c);
    const auto at      = clockPeriodAt(c, made);
    const auto& p      = periods[static_cast<std::size_t>(at.index)];
    if (c.delay)
        left -= std::max<int64_t>(0, spent - msOf(p.inc_s));
    else
        left = left - spent + (increment ? msOf(p.inc_s) : 0);
    // Its period's last move: the next period's time comes on what is left (the last one again when it repeats).
    if (at.to_go == 1) {
        const auto next = static_cast<std::size_t>(at.index) + 1;
        left += msOf((next < periods.size() ? periods[next] : periods.back()).base_s);
    }
    return left;
}

std::string clockGo(const std::array<GameClock, 2>& clocks, const std::array<int64_t, 2>& left,
                    const std::array<int, 2>& made, int side, int64_t used) {
    const auto s     = static_cast<std::size_t>(side);
    const auto& mine = clocks[s];
    if (mine.move_s > 0 && !mine.none)
        return fmt::format("go movetime {}", std::max<int64_t>(1, msOf(mine.move_s) - used));
    // Each side's time for its next move. With a delay, what is left and the delay together: within its move that is
    // exactly what the engine may spend before its clock falls, and as no increment is promised it never counts on
    // time it will not get (an increment said instead would be spent and never come back, and near the end an engine
    // keeps to a share of what is left, never using the delay).
    std::array<std::optional<int64_t>, 2> time, inc;
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& c = clocks[i];
        if (c.none) continue;
        if (c.move_s > 0) {
            time[i] = msOf(c.move_s);
            inc[i]  = 0;
            continue;
        }
        time[i] = left[i] + clockDelayMs(c, made[i]) - (i == s ? used : 0);
        inc[i]  = clockIncMs(c, made[i]);
    }
    std::string go = "go";
    if (time[0]) go += fmt::format(" wtime {}", std::max<int64_t>(1, *time[0]));
    if (time[1]) go += fmt::format(" btime {}", std::max<int64_t>(1, *time[1]));
    if (inc[0]) go += fmt::format(" winc {}", *inc[0]);
    if (inc[1]) go += fmt::format(" binc {}", *inc[1]);
    if (const auto at = clockPeriodAt(mine, made[s]); at.to_go > 0) go += fmt::format(" movestogo {}", at.to_go);
    return go;
}

std::string pgnTimeControl(const GameClock& c) {
    if (c.none) return "-";
    if (c.move_s > 0) return fmt::format("1/{:g}", c.move_s);
    if (plainClock(c)) return fmt::format("{:g}+{:g}", c.base_s, c.inc_s);  // as before
    std::string out;
    for (const auto& p : clockPeriods(c)) {
        if (!out.empty()) out += ':';
        if (p.moves > 0) out += fmt::format("{}/", p.moves);
        out += fmt::format("{:g}", p.base_s);
        if (!c.delay && p.inc_s > 0) out += fmt::format("+{:g}", p.inc_s);
    }
    return out;
}

std::string pgnTimeDelay(const GameClock& c) {
    if (!c.delay || c.none || c.move_s > 0) return {};
    const auto periods = clockPeriods(c);
    if (std::all_of(periods.begin(), periods.end(), [&](const ClockPeriod& p) { return p.inc_s == periods[0].inc_s; }))
        return fmt::format("{:g}", periods[0].inc_s);
    std::string out;
    for (const auto& p : periods) out += fmt::format("{}{:g}", out.empty() ? "" : ":", p.inc_s);
    return out;
}

std::optional<GameClock> parseTimeControl(std::string_view control, std::string_view delay) {
    const auto trim = [](std::string_view s) {
        while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
        while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
        return s;
    };
    control = trim(control);
    delay   = trim(delay);
    GameClock out;
    out.base_s = out.inc_s = 0;
    if (control == "-") {
        out.none = true;
        return out;
    }
    if (control.empty() || control == "?" || control.front() == '*') return std::nullopt;
    std::vector<ClockPeriod> periods;
    for (const auto field : splitOn(control, ':')) {
        ClockPeriod p;
        auto rest = field;
        if (const auto slash = rest.find('/'); slash != std::string_view::npos) {
            const auto moves = pgnNumber(rest.substr(0, slash));
            if (!moves || *moves < 1 || *moves != static_cast<int>(*moves)) return std::nullopt;
            p.moves = static_cast<int>(*moves);
            rest.remove_prefix(slash + 1);
        }
        const auto plus = rest.find('+');
        const auto base = pgnNumber(rest.substr(0, plus));
        if (!base) return std::nullopt;
        p.base_s = *base;
        if (plus != std::string_view::npos) {
            const auto inc = pgnNumber(rest.substr(plus + 1));
            if (!inc) return std::nullopt;
            p.inc_s = *inc;
        }
        periods.push_back(p);
    }
    // One move a period, alone and without increment: a fixed time a move.
    if (periods.size() == 1 && periods[0].moves == 1 && periods[0].inc_s == 0 && delay.empty()) {
        out.move_s = periods[0].base_s;
        return out;
    }
    out.moves  = periods[0].moves;
    out.base_s = periods[0].base_s;
    out.inc_s  = periods[0].inc_s;
    out.more.assign(periods.begin() + 1,
                    periods.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(periods.size(), 3)));
    if (!delay.empty()) {
        const auto values = splitOn(delay, ':');
        std::vector<double> seconds;
        for (const auto v : values) {
            const auto n = pgnNumber(trim(v));
            if (!n) return std::nullopt;
            seconds.push_back(*n);
        }
        out.delay     = true;
        const auto at = [&](std::size_t i) { return seconds[std::min(i, seconds.size() - 1)]; };
        out.inc_s     = at(0);
        for (std::size_t i = 0; i < out.more.size(); ++i) out.more[i].inc_s = at(i + 1);
    }
    return out;
}

EnginePlayer::EnginePlayer(EngineEntry entry, const std::atomic<bool>& stop, std::function<bool()> interrupt,
                           std::function<bool()> hurry)
    : entry_(std::move(entry)), stop_(stop), interrupt_(std::move(interrupt)), hurry_(std::move(hurry)) {}

EnginePlayer::~EnginePlayer() { quit(); }

bool EnginePlayer::start(bool chess960, std::string& error,
                         const std::vector<std::pair<std::string, std::string>>& more) {
    std::string why;
    pending_move_ = pondering_ = false;
    chess960_                  = chess960;
    more_                      = more;
    if (!process_.start(engineLaunch(entry_), why)) {
        error = trf("Cannot start {}: {}", entry_.name, toUtf8(why));
        return false;
    }
    const auto timeout = entry_.start_timeout > 0
                             ? std::chrono::milliseconds(entry_.start_timeout * 1000LL)
                             : std::chrono::duration_cast<std::chrono::milliseconds>(ENGINE_STARTUP_TIME);
    (void)process_.send("uci");
    std::vector<UciOptionInfo> options;
    if (!waitFor("uciok", Clock::now() + timeout, [&](const std::string& line) {
            if (auto o = parseUciOption(line)) options.push_back(std::move(*o));
        })) {
        error = trf("{} does not answer uci: is it a UCI engine?", entry_.name);
        return false;
    }
    options_.clear();
    for (const auto& o : options)
        if (o.type != "button") options_.push_back(o.name);
    option_infos_ = options;
    for (const auto& [name, value] : tour::forEngine(entry_.options)) {
        if (!has(name)) continue;
        if (std::any_of(more.begin(), more.end(), [&](const auto& m) { return m.first == name; })) continue;
        (void)process_.send("setoption name " + name + " value " + value);
    }
    if (chess960 && has("UCI_Chess960")) (void)process_.send("setoption name UCI_Chess960 value true");
    for (const auto& [name, value] : more)
        if (has(name)) (void)process_.send("setoption name " + name + " value " + value);
    if (!ready(timeout)) {
        error = trf("{} does not answer isready.", entry_.name);
        return false;
    }
    return true;
}

// A bestmove has no search id. If stop timed out, give the old reply one last
// chance before reusing the process. A readyok cannot substitute for it (#260).
bool EnginePlayer::drainSearch() {
    if (!pending_move_) return true;
    pending_move_ = !waitFor("bestmove", Clock::now() + std::chrono::seconds(2), [](const std::string&) {});
    return !pending_move_;
}

bool EnginePlayer::settle() {
    if (drainSearch()) return true;
    if (stop_) return false;
    // Still silent: the program interrupted that search, so it is no fault of the game's. The same engine again.
    const auto more = more_;
    std::string error;
    quit();
    if (start(chess960_, error, more) && newGame()) return true;
    quit();
    return false;
}

bool EnginePlayer::newGame() {
    if (pending_move_ && !settle()) return false;
    (void)process_.send("ucinewgame");
    return ready(std::chrono::seconds(60));
}

std::optional<std::string> EnginePlayer::go(const std::string& position, const std::string& go,
                                            std::chrono::milliseconds budget,
                                            const std::function<void(const std::string&)>& info, bool stop_late) {
    if (pondering_) stopPonder();
    if (!settle()) return std::nullopt;
    (void)process_.send(position);
    (void)process_.send(go);
    return search(budget, info, stop_late);
}

void EnginePlayer::ponder(const std::string& position, const std::string& go) {
    if (pondering_) stopPonder();
    if (!settle()) return;
    (void)process_.send(position);
    (void)process_.send(go);
    pondering_ = true;
}

std::optional<std::string> EnginePlayer::ponderHit(std::chrono::milliseconds budget,
                                                   const std::function<void(const std::string&)>& info,
                                                   bool stop_late) {
    if (!pondering_) return std::nullopt;
    pondering_ = false;
    (void)process_.send("ponderhit");
    return search(budget, info, stop_late);
}

void EnginePlayer::stopPonder() {
    if (!pondering_) return;
    pondering_ = false;
    if (!process_.running()) return;
    // Its move, on a reply that did not come, thrown away with its lines.
    (void)process_.send("stop");
    pending_move_ = true;
    (void)drainSearch();
}

std::optional<std::string> EnginePlayer::search(std::chrono::milliseconds budget,
                                                const std::function<void(const std::string&)>& info, bool stop_late) {
    std::optional<std::string> move;
    const auto each = [&](const std::string& line) {
        if (line.rfind("info", 0) == 0 && line.find(" score ") != std::string::npos) info(line);
    };
    if (waitFor("bestmove", Clock::now() + budget, each, &move, true)) return move;
    // Interrupted while it searched: stopped and its bestmove read, ready for the next search. Late, with
    // `stop_late`: stopped, and its move taken if it comes soon.
    const bool interrupted = interrupt_ && interrupt_();
    if (!stop_ && process_.running()) {
        (void)process_.send("stop");
        pending_move_ = true;
        if (interrupted) {
            (void)drainSearch();
        } else if (stop_late && waitFor("bestmove", Clock::now() + std::chrono::seconds(1), each, &move)) {
            pending_move_ = false;
            return move;
        }
    }
    return std::nullopt;
}

bool EnginePlayer::alive() const { return process_.running(); }

bool EnginePlayer::has(const std::string& option) const {
    return std::find(options_.begin(), options_.end(), option) != options_.end();
}

bool EnginePlayer::playsVariant(std::string_view uci_name) const {
    for (const auto& o : option_infos_)
        if (o.name == "UCI_Variant") return std::find(o.vars.begin(), o.vars.end(), uci_name) != o.vars.end();
    return false;
}

void EnginePlayer::setOption(const std::string& name, const std::string& value) {
    if (!has(name)) return;
    // Kept for an engine started again (settle()).
    std::erase_if(more_, [&](const auto& m) { return m.first == name; });
    more_.emplace_back(name, value);
    if (process_.running()) (void)process_.send("setoption name " + name + " value " + value);
}

int EnginePlayer::optionMax(const std::string& option) const {
    for (const auto& o : option_infos_) {
        if (o.name != option || o.type != "spin") continue;
        try {
            return std::stoi(o.max);
        } catch (const std::exception&) {
            return 0;
        }
    }
    return 0;
}

void EnginePlayer::quit() {
    if (process_.started()) process_.stop(std::chrono::milliseconds(500));
}

bool EnginePlayer::ready(std::chrono::milliseconds timeout) {
    (void)process_.send("isready");
    return waitFor("readyok", Clock::now() + timeout, [](const std::string&) {});
}

bool EnginePlayer::waitFor(std::string_view word, Clock::time_point deadline,
                           const std::function<void(const std::string&)>& each, std::optional<std::string>* move,
                           bool interruptible) {
    bool hurried = false;
    while (true) {
        for (auto& line : process_.take()) {
            if (line.kind != EngineProcess::Line::Kind::Out) continue;
            const auto& text = line.text;
            if (text.rfind(word, 0) == 0 && (text.size() == word.size() || text[word.size()] == ' ')) {
                if (move) {
                    auto rest = text.substr(std::min(text.size(), word.size() + 1));
                    *move     = rest.substr(0, rest.find(' '));
                }
                if (word == "bestmove") {
                    // "bestmove e2e4 ponder e7e5": the reply it expects (#218).
                    ponder_move_.clear();
                    if (const auto at = text.find(" ponder "); at != std::string::npos) {
                        const auto rest = text.substr(at + 8);
                        ponder_move_    = rest.substr(0, rest.find(' '));
                    }
                }
                return true;
            }
            each(text);
        }
        if (stop_ || (interruptible && interrupt_ && interrupt_()) || !process_.running() || Clock::now() >= deadline)
            return false;
        // Move now (#218): the search stopped, its move awaited as any.
        if (interruptible && !hurried && hurry_ && hurry_()) {
            (void)process_.send("stop");
            hurried = true;
        }
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now());
        process_.wait(std::clamp(left, std::chrono::milliseconds(1), std::chrono::milliseconds(50)));
    }
}

ChancesSearch chancesSearch(EnginePlayer& engine, const BoardMatchSetup::Chances& chances, const std::string& start_fen,
                            bool chess960, std::span<const chess::Move> played, int64_t time_ms,
                            std::chrono::milliseconds budget, const std::function<bool()>& hurried,
                            const std::string& normal_go) {
    ChancesSearch out;
    const auto began   = Clock::now();
    const auto elapsed = [&] { return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - began); };
    const auto left    = [&] { return std::max(std::chrono::milliseconds(1), budget - elapsed()); };
    chess::Board start;
    start.set960(chess960);
    start.setFen(start_fen);
    auto board = start;
    std::vector<std::string> line;
    for (const auto m : played) {
        line.push_back(chess::uci::moveToUci(m, chess960));
        board.makeMove<true>(m);
    }
    const auto history    = positionKeys(start, played);
    const auto positionOf = [&](const std::string& then) {
        std::string position = "position fen " + start_fen;
        if (!line.empty() || !then.empty()) position += " moves";
        for (const auto& m : line) position += " " + m;
        if (!then.empty()) position += " " + then;
        return position;
    };
    const auto finish = [&] {
        out.took_ms = elapsed().count();
        return out;
    };
    // Its move as any engine's: lost by the tables, without MultiPV, a single move, too little time. Late, its move
    // taken all the same: at a fixed time a move its time is a limit of its search; with a clock, the game sees it
    // lost.
    const auto asAny = [&] {
        out.move = engine.go(positionOf({}), normal_go, left(), [&](const std::string& l) { out.info = l; }, true);
        return finish();
    };
    // Maia's shares of the user's replies after a move of its, at the user's rating.
    RepliesShares shares;
    if (chances.maia)
        shares = [&](chess::Move m) -> std::optional<study::MaiaEval> {
            std::vector<chess::Move> after(played.begin(), played.end());
            after.push_back(m);
            return chances.maia->evaluate(start, after, chances.maia_rating, chances.maia_rating);
        };
    const bool tables    = chances.tables && !(chances.tables_off && chances.tables_off->load());
    const auto tablesSay = [&](const chess::Board& b) -> std::optional<lichess::Tablebase> {
        if (!tables || piecesOf(b) > CHANCES_TABLES_PIECES || !b.castlingRights().isEmpty()) return std::nullopt;
        return chances.tables(b);
    };
    // The tables, at once: their practical choice while not lost.
    if (const auto answer = tablesSay(board)) {
        const auto result = outcomeResult(answer->outcome);
        if (!result || *result < 0) return asAny();
        if (auto pick = tablesChance(board, history, *answer, tablesSay, shares)) {
            out.move     = pick->uci;
            out.tables   = true;
            out.searched = true;
            out.choice   = std::move(pick->choice);
            out.moves    = std::move(pick->moves);
            // A draw kept says its score (the engine takes a draw offered on it); a win says none.
            if (*result == 0) out.info = "info depth 1 score cp 0 pv " + *out.move;
            return finish();
        }
    }
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    const int most = engine.optionMax("MultiPV");
    // Some margin for the searches' own overheads (the engine told, its answer read).
    const int64_t target = time_ms * 9 / 10;
    if (most < 2 || legal.size() < 2 || target < CHANCES_LEAST_MS) return asAny();
    // Its MultiPV given back once the choice is made, however it ends.
    std::string kept = "1";
    for (const auto& [name, value] : engine.entry().options)
        if (name == "MultiPV") kept = value;
    struct Restore {
        EnginePlayer& engine;
        const std::string& value;
        ~Restore() { engine.setOption("MultiPV", value); }
    } restore{engine, kept};

    // Its lines.
    const int k = std::min({static_cast<int>(legal.size()), CHANCES_LINES, most});
    engine.setOption("MultiPV", std::to_string(k));
    std::vector<AnalysisLine> lines;
    std::map<std::string, std::string> said;  // each move's last info line, by its move
    const auto first = std::max<int64_t>(1, static_cast<int64_t>(static_cast<double>(target) * CHANCES_FIRST_SHARE));
    const auto best  = engine.go(
        positionOf({}), fmt::format("go movetime {}", first), left(),
        [&](const std::string& l) {
            if (!takeInfoLine(lines, l, k)) return;
            const auto parsed = fastchess::engine::UciEngine::parseInfo(l);
            if (!parsed.pv.empty()) said[parsed.pv.front()] = l;
        },
        true);
    out.lines_ms = elapsed().count();
    if (!best) return finish();  // interrupted
    out.searched = true;
    out.moves    = chanceMovesOfLines(board, lines);
    if (out.moves.empty()) {
        out.move = best;
        return finish();
    }
    // A capture into the tables' positions that they call a draw: a dead draw.
    if (tables && piecesOf(board) > CHANCES_TABLES_PIECES) {
        for (auto& m : out.moves) {
            auto after = board;
            after.makeMove<true>(chess::uci::uciToMove(board, m.uci));
            if (const auto a = tablesSay(after); a && outcomeResult(a->outcome) == 0) m.dead_draw = true;
        }
    }
    out.choice = chanceCandidates(out.moves, history);
    // The first CHANCES_CANDIDATES in its order: each gets its share of the time.
    if (out.choice.candidates.size() > static_cast<std::size_t>(CHANCES_CANDIDATES))
        out.choice.candidates.resize(CHANCES_CANDIDATES);
    // The user's replies to each candidate, every one, over the rest of its time.
    if (out.choice.why == ChanceWhy::Chances) {
        const auto n = out.choice.candidates.size();
        for (std::size_t c = 0; c < n && !hurried(); ++c) {
            auto& m         = out.moves[out.choice.candidates[c]];
            const auto move = chess::uci::uciToMove(board, m.uci);
            auto after      = board;
            after.makeMove<true>(move);
            chess::Movelist replies;
            chess::movegen::legalmoves(replies, after);
            if (replies.empty()) {
                m.weighed = true;
                continue;
            }
            const auto rest = std::max<int64_t>(1, (target - elapsed().count()) / static_cast<int64_t>(n - c));
            const int r     = std::min(static_cast<int>(replies.size()), most);
            engine.setOption("MultiPV", std::to_string(r));
            std::vector<AnalysisLine> theirs;
            const auto got = engine.go(
                positionOf(m.uci), fmt::format("go movetime {}", rest), left(),
                [&](const std::string& l) { (void)takeInfoLine(theirs, l, r); }, true);
            if (!got) {
                if (hurried()) break;
                return finish();  // interrupted
            }
            m.replies = chanceRepliesOfLines(theirs);
            if (shares)
                if (const auto eval = shares(move)) weighReplies(m.replies, *eval, after);
            m.weighed = true;
        }
    }
    chooseChance(out.moves, out.choice);
    out.move = out.moves[out.choice.index].uci;
    if (const auto it = said.find(*out.move); it != said.end()) out.info = it->second;
    return finish();
}

namespace {

// The lines of a search as the checks read them: each rank's last line without a bound (a fail high or low gives a
// line of one move), else its last one.
struct ExactLines {
    int k = 1;
    std::vector<AnalysisLine> seen, out;
    std::vector<bool> exact;
    void take(const std::string& info) {
        if (!takeInfoLine(seen, info, k)) return;
        out.resize(seen.size());
        exact.resize(seen.size());
        for (std::size_t r = 0; r < seen.size(); ++r) {
            const auto& l = seen[r];
            if (l.score && !l.pv.empty() && !l.lowerbound && !l.upperbound) {
                out[r]   = l;
                exact[r] = true;
            }
        }
    }
    [[nodiscard]] std::vector<AnalysisLine> lines() const {
        auto result = out;
        for (std::size_t r = 0; r < result.size(); ++r)
            if (!exact[r]) result[r] = seen[r];
        while (!result.empty() && (!result.back().score || result.back().pv.empty())) result.pop_back();
        return result;
    }
};

}  // namespace

std::optional<AnalysisLine> tacticsJudge(EnginePlayer& checker, const std::string& start_fen, bool chess960,
                                         std::span<const chess::Move> played, int64_t time_ms) {
    if (time_ms <= 0) return std::nullopt;
    std::string position = "position fen " + start_fen;
    if (!played.empty()) position += " moves";
    for (const auto m : played) position += " " + chess::uci::moveToUci(m, chess960);
    checker.setOption("MultiPV", "1");
    ExactLines lines;
    const auto got = checker.go(
        position, fmt::format("go nodes {}", TACTICS_NODES), std::chrono::milliseconds(time_ms),
        [&](const std::string& l) { lines.take(l); }, true);
    const auto found = lines.lines();
    if (!got || found.empty() || !found.front().score) return std::nullopt;
    return found.front();
}

std::vector<std::pair<std::string, std::string>> tacticsCheckerOptions() {
    return {{"Threads", "1"},     {"Hash", std::to_string(REVIEW_HASH_MB)}, {"UCI_AnalyseMode", "true"},
            {"OwnBook", "false"}, {"UCI_LimitStrength", "false"},           {"MultiPV", "1"}};
}

TacticsSearch tacticsSearch(EnginePlayer& checker, const std::string& start_fen, bool chess960,
                            std::span<const chess::Move> played, std::span<const TacticLeft> left, bool often,
                            std::optional<TacticKind> kind, int64_t time_ms) {
    TacticsSearch out;
    const auto began   = Clock::now();
    const auto elapsed = [&] {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - began).count();
    };
    chess::Board board;
    board.set960(chess960);
    board.setFen(start_fen);
    std::string position = "position fen " + start_fen;
    if (!played.empty()) position += " moves";
    for (const auto m : played) {
        position += " " + chess::uci::moveToUci(m, chess960);
        board.makeMove<true>(m);
    }
    const int most = checker.optionMax("MultiPV");
    bool asked     = false;
    // One search of the checker: its lines, none when it was interrupted or the time is out.
    const auto search = [&](const std::string& where, const std::string& go,
                            int k) -> std::optional<std::vector<AnalysisLine>> {
        if (out.interrupted || out.late) return std::nullopt;
        asked           = true;
        const auto rest = time_ms - elapsed();
        if (rest <= 0) {
            out.late = true;
            return std::nullopt;
        }
        checker.setOption("MultiPV", std::to_string(k));
        ExactLines lines;
        lines.k = k;
        const auto got =
            checker.go(where, go, std::chrono::milliseconds(rest), [&](const std::string& l) { lines.take(l); }, true);
        if (!got) {
            out.interrupted = elapsed() < time_ms;
            out.late        = !out.interrupted;
            return std::nullopt;
        }
        if (elapsed() > time_ms) {  // cut short at its time: what it found is not a check's
            out.late = true;
            return std::nullopt;
        }
        return lines.lines();
    };
    const auto nodes = fmt::format("go nodes {}", TACTICS_NODES);
    TacticSearches searches;
    searches.eval = [&]() -> std::optional<int> {
        const auto lines = search(position, nodes, 1);
        if (!lines || lines->empty() || !lines->front().score) return std::nullopt;
        out.eval = huntCp(*lines->front().score);
        return out.eval;
    };
    searches.look = [&]() -> std::optional<std::vector<AnalysisLine>> {
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (legal.size() < 2) return std::nullopt;  // nothing to choose
        auto lines = search(position, fmt::format("go depth {}", TACTICS_LOOK_DEPTH),
                            std::max(1, std::min(static_cast<int>(legal.size()), most)));
        if (lines) out.candidates = static_cast<int>(tacticCandidates(board, *lines).size());
        return lines;
    };
    searches.check = [&](const std::string& candidate) {
        auto lines = search(position + (played.empty() ? " moves " : " ") + candidate, nodes, 2);
        if (lines) ++out.checked;
        return lines;
    };
    if (most >= 2) {
        if (kind) {
            out.tactic = chooseTactic(board, left, often, *kind, searches);
        } else {
            // A measure: every chance of every kind in a contested position.
            if (const auto eval = searches.eval(); eval && tacticsContested(*eval))
                if (const auto look = searches.look())
                    out.found = findTactics(board, *look, std::nullopt, searches.check);
        }
    }
    if (asked) checker.setOption("MultiPV", "1");
    out.took_ms = elapsed();
    return out;
}

double humanThinkDifficulty(double share, int move_number) {
    const double sure = std::clamp(share, 0.0, 1.0);
    double out        = 0.1 + 1.6 * std::pow(1.0 - sure, 1.5);
    if (move_number <= HUMAN_THINK_OPENING) out *= 0.4;
    return out;
}

int64_t humanThinkMs(const GameClock& clock, int made, int64_t left, double share, int move_number, double spread) {
    double budget = 0, most = 0;
    if (clock.none) {
        budget = static_cast<double>(HUMAN_THINK_NO_CLOCK);
        most   = static_cast<double>(HUMAN_THINK_MOST);
    } else if (clock.move_s > 0) {
        most   = clock.move_s * 1000.0;
        budget = HUMAN_THINK_FIXED * most;
    } else {
        const double own = static_cast<double>(std::max<int64_t>(0, left));
        const int to_go  = clockPeriodAt(clock, made).to_go;
        const int moves  = std::max(1, to_go > 0 ? to_go : HUMAN_THINK_MOVES);
        // Its seconds a move: an increment, or a delay, which spares as much.
        const auto inc = clockIncMs(clock, made) + clockDelayMs(clock, made);
        budget         = own / moves + HUMAN_THINK_INCREMENT * static_cast<double>(inc);
        most           = own / 4;
    }
    const double time = budget * humanThinkDifficulty(share, move_number) * spread;
    return static_cast<int64_t>(std::clamp(time, 0.0, most));
}

bool engineAcceptsDraw(const std::optional<fastchess::Score>& score, int plies) {
    if (!score) return false;
    if (score->type == fastchess::ScoreType::MATE) return score->value < 0;
    if (score->value <= -150) return true;
    return plies >= 40 && score->value <= 10;
}

std::string humanName() {
    for (const char* var : {"USER", "USERNAME", "LOGNAME"}) {
        if (const char* value = std::getenv(var); value && *value) return toUtf8(value);
    }
    return "Human";
}

std::string clockText(const GameClock& c) {
    if (c.base_s >= 60 && std::fmod(c.base_s, 60.0) == 0) return fmt::format("{:g}+{:g}", c.base_s / 60, c.inc_s);
    const auto whole = static_cast<int>(c.base_s);
    return fmt::format("{}:{:02}+{:g}", whole / 60, whole % 60, c.inc_s);
}

template <typename F>
void BoardMatch::update(F f) {
    std::lock_guard lock(mutex_);
    f(state_);
    ++state_.version;
}

bool BoardMatch::start(const EngineEntry& first, const EngineEntry& second, const BoardMatchSetup& setup,
                       const std::filesystem::path& pgn, std::string& error) {
    stop();
    for (int i = 0; i < 2; ++i) {
        if (setup.human == i || (setup.human >= 0 && setup.in_process)) continue;  // the user, or computed here (#129)
        if (setup.human < 0 && setup.computed[static_cast<std::size_t>(i)]) continue;  // computed here (#219)
        const auto* e = i == 0 ? &first : &second;
        std::error_code ec;
        if (e->machine.empty() && !std::filesystem::is_regular_file(e->cmd, ec)) {
            error = trf("File not found: {}", e->cmd);
            return false;
        }
    }
    {
        std::lock_guard lock(mutex_);
        const auto version = state_.version;
        state_             = State{};
        state_.version     = version + 1;
        state_.games       = setup.pair ? 2 : 1;
        state_.running     = true;
        state_.pgn         = pgn;
    }
    stop_       = false;
    resign_     = false;
    takeback_   = false;
    draw_offer_ = false;
    pause_      = false;
    move_now_   = false;
    // The engine's threads, for the whole game: thinking on the user's time too (#218), they are busy then as well.
    claim_.set(std::max(setup.human == 0 ? 0 : first.threads(), setup.human == 1 ? 0 : second.threads()));
    thread_ = std::thread([this, first, second, setup, pgn] { run(first, second, setup, pgn); });
    return true;
}

void BoardMatch::stop() {
    {
        // Under the seat's lock: the user's wait cannot miss it.
        std::lock_guard lock(seat_.mutex);
        stop_ = true;
    }
    seat_.cv.notify_all();
    if (thread_.joinable()) thread_.join();
    claim_.set(0);
}

void BoardMatch::play(const std::string& uci) {
    {
        std::lock_guard lock(seat_.mutex);
        if (!seat_.turn) return;
        seat_.move = uci;
    }
    seat_.cv.notify_all();
}

void BoardMatch::followedByBoard(bool on) {
    {
        std::lock_guard lock(seat_.mutex);
        if (seat_.follow == on) return;
        seat_.follow = on;
    }
    seat_.cv.notify_all();
}

void BoardMatch::releaseClock(int ply) {
    {
        std::lock_guard lock(seat_.mutex);
        if (seat_.released == ply) return;
        seat_.released = ply;
    }
    seat_.cv.notify_all();
}

int64_t BoardMatch::State::clockNow(int side, std::chrono::steady_clock::time_point now) const {
    const auto ms = clock_ms[static_cast<std::size_t>(side)];
    if (thinking != (side == 0 ? chess::Color::WHITE : chess::Color::BLACK) || held) return ms;
    // Stopped where the pause found it (#218).
    const auto until = paused ? paused_at : now;
    const auto elapsed =
        think_used +
        std::max<int64_t>(0, std::chrono::duration_cast<std::chrono::milliseconds>(until - think_start).count());
    return clockRunning(controls[static_cast<std::size_t>(side)], madeBy(side), ms, elapsed);
}

int BoardMatch::State::madeBy(int side) const {
    const auto colour = side == 0 ? chess::Color::WHITE : chess::Color::BLACK;
    return static_cast<int>(std::count_if(current.moves.begin(), current.moves.end(),
                                          [&](const ReplayMove& m) { return m.mover == colour; }));
}

void BoardMatch::resign() {
    {
        std::lock_guard lock(mutex_);
        if (!state_.running || !state_.you) return;
    }
    {
        std::lock_guard lock(seat_.mutex);
        resign_ = true;
    }
    seat_.cv.notify_all();
}

void BoardMatch::takeBack() {
    {
        std::lock_guard lock(mutex_);
        if (!state_.running || !state_.you) return;
        const auto you = *state_.you;
        if (std::none_of(state_.current.moves.begin(), state_.current.moves.end(),
                         [&](const ReplayMove& m) { return m.mover == you; }))
            return;
    }
    {
        std::lock_guard lock(seat_.mutex);
        takeback_ = true;
    }
    seat_.cv.notify_all();
}

void BoardMatch::pause(bool on) {
    {
        std::lock_guard lock(mutex_);
        if (on && (!state_.running || !state_.you)) return;
    }
    {
        // Under the seat's lock: the user's wait cannot miss it, nor the game's wait for the end of the pause.
        std::lock_guard lock(seat_.mutex);
        pause_ = on;
    }
    seat_.cv.notify_all();
}

void BoardMatch::moveNow() {
    {
        std::lock_guard lock(mutex_);
        if (!state_.running || !state_.you || !state_.thinking || *state_.thinking == *state_.you || state_.paused)
            return;
    }
    {
        // Under the seat's lock too: the wait of a player computed here (its thinking time, #252) cannot miss it.
        std::lock_guard lock(seat_.mutex);
        move_now_ = true;
    }
    seat_.cv.notify_all();
}

void BoardMatch::offerDraw() {
    std::lock_guard lock(mutex_);
    if (!state_.running || !state_.you || state_.draw_offered) return;
    draw_offer_         = true;
    state_.draw_offered = true;
    ++state_.version;
}

bool BoardMatch::state(State& out, uint64_t& version) const {
    std::lock_guard lock(mutex_);
    if (state_.version == version) return false;
    out     = state_;
    version = state_.version;
    return true;
}

bool BoardMatch::running() const {
    std::lock_guard lock(mutex_);
    return state_.running;
}

void BoardMatch::run(EngineEntry first, EngineEntry second, BoardMatchSetup setup, std::filesystem::path pgn) {
    // A player computed in the program (#129) is the user's opponent.
    // A computed player knows chess only (#215): never in a variant's game.
    const bool in_process =
        setup.human >= 0 && static_cast<bool>(setup.in_process) && !study::lichessVariant(setup.variant);
    // Without the user (#219): either player computed here, each its own.
    const auto computedOf = [&](int who) {
        return setup.human < 0 && static_cast<bool>(setup.computed[static_cast<std::size_t>(who)]) &&
               !study::lichessVariant(setup.variant);
    };
    Player one(first, stop_, resign_, takeback_, pause_, move_now_, setup.human == 0 ? &seat_ : nullptr,
               in_process || computedOf(0));
    Player two(second, stop_, resign_, takeback_, pause_, move_now_, setup.human == 1 ? &seat_ : nullptr,
               in_process || computedOf(1));
    // A variant's game (#215): its positions on a VariantBoard, never on chess.hpp's board; no computed player, no
    // practical chances, no tactics left (chess's).
    const bool variant = study::lichessVariant(setup.variant);
    chess::Board in_process_start;  // the game's start, for the moves asked of it
    in_process_start.set960(setup.chess960);
    if (!variant) in_process_start.setFen(setup.fen);
    // While the user plays, what the engine thinks is not shown: its scores come with the finished game.
    const bool hide = setup.human >= 0;
    // The thinking time of a player computed here (#252), varied from one move to the next.
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> spread(0.5, 1.5);
    // An engine playing for practical chances (#129), the user's opponent.
    const bool chances = setup.human >= 0 && setup.chances.on && !in_process && !variant;
    // An engine leaving the user tactics (#216), the user's opponent: its checker, started with the game. Without it
    // the engine plays as any, and the game's card says why.
    std::unique_ptr<EnginePlayer> checker;
    std::string checker_error;
    if (setup.human >= 0 && setup.tactics.on && !in_process && !chances && !variant) {
        checker = std::make_unique<EnginePlayer>(setup.tactics.checker, stop_,
                                                 [this] { return resign_ || takeback_ || pause_ || move_now_; });
        if (!checker->start(setup.chess960, checker_error, tacticsCheckerOptions())) {
            checker.reset();
        } else if (checker->optionMax("MultiPV") < 2) {
            checker_error = trf("{} has no MultiPV setting: it cannot weigh the moves to leave you a tactic.",
                                setup.tactics.checker.name);
            checker.reset();
        }
        if (!checker_error.empty()) checker_error = trf("No tactic will be left in this game: {}", checker_error);
    }
    // Thinking on the user's time (#218): its Ponder option, when it has one.
    std::vector<std::pair<std::string, std::string>> more;
    if (setup.ponder && setup.human >= 0) more.emplace_back("Ponder", "true");
    // A variant (#215): told to the engines before they are ready, as Fairy-Stockfish names it.
    if (variant) more.emplace_back("UCI_Variant", std::string(study::uciVariantName(setup.variant)));
    // Its start, read once: the variant's own, or the position given in either of its FEN forms.
    std::optional<study::VariantBoard> vstart;
    if (variant)
        vstart = setup.fen.empty() ? std::optional<study::VariantBoard>(study::VariantBoard(setup.variant))
                                   : study::VariantBoard::fromFen(setup.fen, setup.variant);
    std::string error;
    if (variant && !vstart)
        error = trf("The game's start is no position of {}: {}", variantInSentence(setup.variant), setup.fen);
    int failed = -1;  // the player that could not start (#219)
    if (error.empty()) {
        if (!one.start(setup.chess960 && !variant, error, more))
            failed = 0;
        else if (!two.start(setup.chess960 && !variant, error, more))
            failed = 1;
    }
    if (!error.empty() || failed >= 0) {
        update([&](State& s) {
            s.error   = stop_ ? std::string() : error;
            s.failed  = stop_ ? -1 : failed;
            s.running = false;
        });
        one.quit();
        two.quit();
        return;
    }
    // Each engine of a variant's game plays it: its UCI_Variant lists the variant.
    if (variant) {
        for (Player* p : {&one, &two}) {
            if (p->human() || p->inProcess() || p->engine().playsVariant(study::uciVariantName(setup.variant)))
                continue;
            update([&](State& s) {
                s.error =
                    trf("{} does not play {}: its UCI_Variant setting does not offer it. Fairy-Stockfish does, "
                        "from the engine picker.",
                        p->engine().entry().name, variantInSentence(setup.variant));
                s.failed  = p == &one ? 0 : 1;
                s.running = false;
            });
            one.quit();
            two.quit();
            return;
        }
    }
    // Sent to the engines from the variant's start as "startpos", else as the standard's FEN (#215).
    std::string variant_position;
    if (vstart)
        variant_position = *vstart == study::VariantBoard(setup.variant)
                               ? std::string("position startpos")
                               : "position fen " + vstart->fen(study::FenForm::Standard);

    const int games = setup.pair ? 2 : 1;
    for (int g = 0; g < games && !stop_; ++g) {
        // The first engine has White in the first game, Black in the second.
        Player& white          = g == 0 ? one : two;
        Player& black          = g == 0 ? two : one;
        const auto& white_name = g == 0 ? first.name : second.name;
        const auto& black_name = g == 0 ? second.name : first.name;
        // White's and Black's time controls: a clock as before, or (#218) periods, a delay, a fixed time a move, none.
        const std::array<GameClock, 2> controls = {g == 0 ? setup.first_clock : setup.second_clock,
                                                   g == 0 ? setup.second_clock : setup.first_clock};
        const std::array<uint64_t, 2> nodes     = {g == 0 ? setup.nodes[0] : setup.nodes[1],
                                                   g == 0 ? setup.nodes[1] : setup.nodes[0]};

        ReplayGame game;
        game.start_fen = variant ? vstart->fen() : setup.fen;
        game.headers   = {{"Event", setup.event.empty() ? std::string("RookStudio board game") : setup.event},
                          {"Site", "?"},
                          {"Date", today()},
                          {"Round", setup.round.empty() ? std::to_string(g + 1) : setup.round},
                          {"White", white_name},
                          {"Black", black_name}};
        if (pgnTimeControl(controls[0]) == pgnTimeControl(controls[1])) {
            game.headers.emplace_back("TimeControl", pgnTimeControl(controls[0]));
        } else {
            game.headers.emplace_back("WhiteTimeControl", pgnTimeControl(controls[0]));
            game.headers.emplace_back("BlackTimeControl", pgnTimeControl(controls[1]));
        }
        // A delay in a tag of its own (#218).
        if (const auto d0 = pgnTimeDelay(controls[0]), d1 = pgnTimeDelay(controls[1]); d0 == d1) {
            if (!d0.empty()) game.headers.emplace_back("TimeDelay", d0);
        } else {
            if (!d0.empty()) game.headers.emplace_back("WhiteTimeDelay", d0);
            if (!d1.empty()) game.headers.emplace_back("BlackTimeDelay", d1);
        }
        if (variant) game.headers.emplace_back("Variant", std::string(study::variantName(setup.variant)));  // (#215)
        for (const auto& tag : setup.tags) game.headers.push_back(tag);
        std::array<int64_t, 2> clock_ms = {clockStartMs(controls[0]), clockStartMs(controls[1])};
        // The user's side: the first has White in the first game.
        std::optional<chess::Color> you;
        if (setup.human >= 0) you = (setup.human == 0) == (g == 0) ? chess::Color::WHITE : chess::Color::BLACK;
        // The engine's openings, until they have no move (#83); what a move taken back takes back with it.
        bool book_on    = static_cast<bool>(setup.book) && you.has_value() && !variant;  // chess's openings only
        int last_book   = -1;
        int book_out_at = -1;  // the ply they had no move at
        std::vector<std::array<int64_t, 2>> clocks_before;
        int takebacks = 0;
        int pauses    = 0;
        // The tactics left so far (#216), and the one the engine's move being made leaves.
        std::vector<TacticLeft> tactics_left;
        std::optional<TacticLeft> leaving;
        // The engine's evaluation of its moves, for the opponent's remarks (#220).
        std::vector<std::optional<int>> engine_cp;
        if (checker && !checker->newGame()) {
            checker_error =
                trf("No tactic will be left in this game: {} does not answer isready.", setup.tactics.checker.name);
            checker.reset();
        }
        // The engine thinking on the user's time (#218): the user's opponent, when asked and it has the option; the
        // reply it expects, never shown; that reply played.
        EnginePlayer* ponderer = nullptr;
        if (you && setup.ponder) {
            Player& engine = *you == chess::Color::WHITE ? black : white;
            if (!engine.human() && engine.engine().has("Ponder")) ponderer = &engine.engine();
        }
        std::string expected;
        bool ponder_hit       = false;
        const auto stopPonder = [&] {
            if (ponderer && ponderer->pondering()) ponderer->stopPonder();
            expected.clear();
            ponder_hit = false;
        };

        chess::Board board;
        board.set960(setup.chess960);
        // A variant's position and the keys of those before it, for the repetition (#215); chess's board unused then.
        std::optional<study::VariantBoard> vboard = vstart;
        std::vector<uint64_t> keys;
        if (!variant) board.setFen(setup.fen);
        std::vector<std::string> moves;
        // A game resumed (#83): its moves so far, its clocks and what it had taken back.
        if (setup.resume && g == 0) {
            game = *setup.resume;
            if (game.start_fen.empty()) game.start_fen = variant ? vstart->fen() : setup.fen;
            for (const auto& m : game.moves) {
                if (vboard) {
                    moves.push_back(study::variantUci(*vboard, m.move));
                    keys.push_back(vboard->key());
                    vboard->play(m.move);
                    continue;
                }
                moves.push_back(chess::uci::moveToUci(m.move, setup.chess960));
                board.makeMove<true>(m.move);
            }
            clock_ms      = setup.resume_clock_ms;
            clocks_before = setup.resume_clocks_before;
            clocks_before.resize(game.moves.size(), clock_ms);
            takebacks = setup.resume_takebacks;
            last_book = setup.resume_last_book;
            pauses    = setup.resume_pauses;
            tactics_left = setup.resume_tactics;
            std::erase_if(tactics_left, [&](const TacticLeft& t) { return t.ply >= static_cast<int>(moves.size()); });
            engine_cp.resize(moves.size());
            if (setup.resume_book_out && book_on) {
                book_on     = false;
                book_out_at = last_book >= 0 ? last_book + 2 : 0;
            }
        }
        resign_     = false;
        takeback_   = false;
        draw_offer_ = false;
        update([&](State& s) {
            s.game          = g;
            s.current       = hide ? withoutEvaluations(game) : game;
            s.clock_ms      = clock_ms;
            s.clocks_before = clocks_before;
            s.takebacks     = takebacks;
            s.last_book     = last_book;
            s.book_out      = !book_on;
            s.draw_offered  = false;
            s.draw_declined = -1;
            s.thinking.reset();
            s.held = false;
            s.info.clear();
            s.you        = you;
            s.controls   = controls;
            s.paused     = false;
            s.pauses     = pauses;
            s.think_used = 0;
            s.pondering  = false;
            s.tactics       = tactics_left;
            s.tactics_error = checker_error;
            s.engine_cp     = engine_cp;
        });

        std::string result = "*", reason;
        int at_fault       = -1;  // the player at fault (#219): 0 the first, 1 the second
        if (!white.newGame()) {
            at_fault = g == 0 ? 0 : 1;
        } else if (!black.newGame()) {
            at_fault = g == 0 ? 1 : 0;
        }
        if (at_fault >= 0) {
            reason = TR("an engine does not answer isready");
            stop_  = true;
        }
        const auto positionOf = [&](const std::vector<std::string>& line) {
            std::string position = variant ? variant_position : "position fen " + setup.fen;
            if (!line.empty()) {
                position += " moves";
                for (const auto& m : line) position += " " + m;
            }
            return position;
        };

        while (!stop_) {
            if (vboard) {
                // A variant's end by its rules: its own (the third check, a king in the centre or exploded…), a mate,
                // the draws as it has them, the third repetition (#215).
                if (const auto end = study::gameEnd(*vboard, keys); end.over()) {
                    result = std::string(end.result());
                    reason = endReasonWords(end.reason);
                    break;
                }
            } else if (const auto [why, outcome] = board.isGameOver(); outcome != chess::GameResult::NONE) {
                const bool mated = why == chess::GameResultReason::CHECKMATE;
                result           = mated ? (board.sideToMove() == chess::Color::WHITE ? "0-1" : "1-0") : "1/2-1/2";
                reason           = mated                                                   ? TR("checkmate")
                                   : why == chess::GameResultReason::STALEMATE             ? TR("stalemate")
                                   : why == chess::GameResultReason::INSUFFICIENT_MATERIAL ? TR("insufficient material")
                                   : why == chess::GameResultReason::FIFTY_MOVE_RULE       ? TR("50-move rule")
                                                                                           : TR("threefold repetition");
                break;
            }
            if (moves.size() >= 1000) {
                result = "1/2-1/2";
                reason = TR("game too long");
                break;
            }
            const auto stm       = vboard ? vboard->sideToMoveColor() : board.sideToMove();
            const int side       = stm == chess::Color::WHITE ? 0 : 1;
            const auto at        = static_cast<std::size_t>(side);
            Player& player       = side == 0 ? white : black;
            const auto& name     = side == 0 ? white_name : black_name;
            const bool engine_up = you && stm != *you;
            // The moves each side made: the period of its clock (#218).
            std::array<int, 2> made{};
            for (const auto& m : game.moves) ++made[m.mover == chess::Color::WHITE ? 0 : 1];

            // The engine's openings first: their move played at once, taking no time (#83).
            std::optional<std::string> book_move;
            if (engine_up && book_on) {
                book_move = setup.book(board);
                if (!book_move) {
                    book_on     = false;
                    book_out_at = static_cast<int>(game.moves.size());
                }
            }
            if (book_move) stopPonder();
            const auto position  = positionOf(moves);
            const auto withLimits = [&](std::string go) {
                const int depth = setup.depth[g == 0 ? at : 1 - at];
                if (depth > 0) go += fmt::format(" depth {}", depth);
                if (nodes[at] > 0) go += fmt::format(" nodes {}", nodes[at]);
                return go;
            };
            // An engine at a fixed time a move is stopped past its time and the margin, and plays what it found then:
            // its time is a limit of its search, not a clock it could lose on (#218).
            const bool fixed_engine = !player.human() && controls[at].move_s > 0 && !controls[at].none;
            std::optional<std::string> move;
            std::string last_info;
            std::optional<BoardMatchSetup::InProcessMove> computed;  // the move of a player computed here (#129)
            int64_t used = 0, elapsed = 0;  // this move's time before a pause, and after it
            leaving.reset();
            if (book_move) {
                update([&](State& s) {
                    s.thinking    = stm;
                    s.think_start = Clock::now();
                    s.think_used  = 0;
                    s.held        = false;
                    s.info.clear();
                    s.book_out = !book_on;
                });
                move = book_move;
            }
            while (!book_move) {
                // The pause (#218): both clocks stopped, nothing searched, until it ends; the move goes on after it.
                if (pause_ && !stop_) {
                    stopPonder();
                    const auto now = Clock::now();
                    ++pauses;
                    update([&](State& s) {
                        s.thinking    = stm;
                        s.paused      = true;
                        s.paused_at   = now;
                        s.think_start = now;
                        s.think_used  = used;
                        s.held        = false;
                        s.pauses      = pauses;
                        s.pondering   = false;
                    });
                    {
                        std::unique_lock lock(seat_.mutex);
                        seat_.cv.wait(lock, [&] { return !pause_ || stop_ || resign_ || takeback_; });
                    }
                    update([&](State& s) { s.paused = false; });
                    if (stop_) break;
                }
                // A search taken back or paused whose reply is still due: waited for, or the engine started again,
                // before its clock runs (#261).
                if (!player.human() && !player.inProcess()) (void)player.engine().settle();
                const auto go        = withLimits(clockGo(controls, clock_ms, made, side, used));
                const auto allowance = clockAllowance(controls[at], made[at], clock_ms[at]);
                const auto budget =
                    allowance ? std::chrono::milliseconds(std::max<int64_t>(0, *allowance - used)) + CLOCK_MARGIN
                              : std::chrono::milliseconds(std::chrono::hours(24 * 365));
                if (!player.human()) move_now_ = false;  // Move now asked for this search only
                auto start = Clock::now();
                update([&](State& s) {
                    s.thinking    = stm;
                    s.think_start = start;
                    s.think_used  = used;
                    s.held        = false;
                    s.paused      = false;
                    s.info.clear();
                    s.book_out  = !book_on;
                    s.pondering = ponderer && ponderer->pondering() && !engine_up;
                });
                const auto info = [&](const std::string& line) {
                    last_info = line;
                    if (!hide) update([&](State& s) { s.info = line; });
                };
                if (player.inProcess()) {
                    // Computed here (#129), then played once its thinking time is over (#252), unless the game is
                    // stopped, resigned, a move taken back or paused meanwhile (Move now plays it at once). The time
                    // computing it took is part of it, and it never takes more than its clock allows.
                    std::vector<chess::Move> line;
                    line.reserve(game.moves.size());
                    for (const auto& m : game.moves) line.push_back(m.move);
                    // Without the user (#219): the player's own, at once, no one waiting for it.
                    const bool alone = setup.human < 0;
                    computed = alone ? setup.computed[static_cast<std::size_t>((side == 0) == (g == 0) ? 0 : 1)](
                                           in_process_start, line)
                                     : setup.in_process(in_process_start, line);
                    int64_t think    = 0;
                    if (!alone && computed) {
                        think = humanThinkMs(controls[at], made[at], clock_ms[at] - used, computed->share,
                                             static_cast<int>(board.fullMoveNumber()), spread(rng));
                        if (allowance) think = std::min(think, std::max<int64_t>(0, *allowance - used));
                    }
                    const auto until   = start + std::chrono::milliseconds(think);
                    const auto stopped = [&] { return stop_ || resign_ || takeback_ || pause_; };
                    {
                        std::unique_lock lock(seat_.mutex);
                        seat_.cv.wait_until(lock, until, [&] { return stopped() || move_now_; });
                    }
                    if (computed && !stopped()) move = computed->uci;
                } else if (chances && engine_up && !player.human()) {
                    // An engine playing for practical chances (#129): its move among those that keep its evaluation,
                    // within the time it would take for it anyway.
                    std::vector<chess::Move> line;
                    line.reserve(game.moves.size());
                    for (const auto& m : game.moves) line.push_back(m.move);
                    const auto time  = std::max<int64_t>(0, clockMoveMs(controls[at], made[at], clock_ms[at]) - used);
                    const auto found = chancesSearch(
                        player.engine(), setup.chances, setup.fen, setup.chess960, line, time, budget,
                        [this] { return move_now_.load(); }, go);
                    move = found.move;
                    if (!found.info.empty()) info(found.info);
                } else if (checker && engine_up && !player.human()) {
                    // An engine leaving tactics (#216): its checks first, within their share of the time the move
                    // would take; a chance of the kind chosen is played, else its own move as any engine's, the
                    // checks' time taken off its clock's.
                    std::vector<chess::Move> line;
                    line.reserve(game.moves.size());
                    for (const auto& m : game.moves) line.push_back(m.move);
                    const auto share =
                        static_cast<int64_t>(static_cast<double>(std::max<int64_t>(
                                                 0, clockMoveMs(controls[at], made[at], clock_ms[at]) - used)) *
                                             TACTICS_SHARE);
                    // The user's reply to the one left last, judged once: the end says what it gave.
                    const int ply = static_cast<int>(game.moves.size());
                    if (!tactics_left.empty() && tactics_left.back().ply == ply - 2 && !tactics_left.back().reply_cp)
                        if (const auto judged = tacticsJudge(*checker, setup.fen, setup.chess960, line, share)) {
                            auto& t      = tactics_left.back();
                            t.reply_cp   = -huntCp(*judged->score);
                            t.reply_line = judged->pv;
                            if (t.reply_line.size() > TACTICS_PLIES) t.reply_line.resize(TACTICS_PLIES);
                        }
                    const auto found = tacticsSearch(*checker, setup.fen, setup.chess960, line, tactics_left,
                                                     setup.tactics.often, setup.tactics.kind, share);
                    if (found.tactic) {
                        leaving      = found.tactic;
                        leaving->ply = ply;
                        move         = leaving->move;
                        // Its score with the finished game, as the check found it: the user's best, from its side.
                        const auto mate = leaving->best >= HUNT_MATE - 1000;
                        last_info =
                            fmt::format("info depth {} score {} {} pv {} {}", leaving->depth, mate ? "mate" : "cp",
                                        mate ? -(HUNT_MATE - leaving->best) : -leaving->best, leaving->move,
                                        fmt::join(leaving->line, " "));
                    } else if (!stop_ && !resign_ && !takeback_ && !pause_) {
                        const auto checks =
                            std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
                        const auto go_now = withLimits(clockGo(controls, clock_ms, made, side, used + checks));
                        move              = player.go(
                            position, go_now,
                            std::max(std::chrono::milliseconds(1), budget - std::chrono::milliseconds(checks)), info,
                            static_cast<int>(moves.size()), {}, {}, fixed_engine);
                    }
                } else if (ponder_hit && !player.human()) {
                    // The reply it expected: it goes on searching, its clock running from now.
                    ponder_hit = false;
                    expected.clear();
                    move = player.engine().ponderHit(budget, info, fixed_engine);
                } else {
                    move = player.go(
                        position, go, budget, info, static_cast<int>(moves.size()),
                        [&] { update([&](State& s) { s.held = true; }); },
                        [&] {
                            start = Clock::now();
                            update([&](State& s) {
                                s.held        = false;
                                s.think_start = start;
                            });
                        },
                        fixed_engine);
                }
                elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
                if (!move && pause_ && !stop_ && !resign_ && !takeback_) {
                    used += elapsed;
                    elapsed = 0;
                    continue;
                }
                break;
            }
            const int64_t spent = book_move ? 0 : used + elapsed;
            if (stop_) break;
            if (you && resign_) {
                stopPonder();
                result  = *you == chess::Color::WHITE ? "0-1" : "1-0";
                reason  = trf("{} resigns", *you == chess::Color::WHITE ? white_name : black_name);
                resign_ = false;
                break;
            }
            // A move taken back (#83): the user's last one, and what followed it, the clocks as they were before it.
            if (you && takeback_) {
                stopPonder();
                takeback_ = false;
                int last  = -1;
                for (int i = static_cast<int>(game.moves.size()) - 1; i >= 0; --i)
                    if (game.moves[static_cast<std::size_t>(i)].mover == *you) {
                        last = i;
                        break;
                    }
                if (last >= 0) {
                    const auto keep = static_cast<std::size_t>(last);
                    clock_ms        = keep < clocks_before.size() ? clocks_before[keep] : clock_ms;
                    game.moves.resize(keep);
                    moves.resize(keep);
                    engine_cp.resize(std::min(engine_cp.size(), keep));
                    clocks_before.resize(std::min(clocks_before.size(), keep));
                    if (vboard) {
                        vboard = vstart;
                        keys.clear();
                        for (const auto& m : game.moves) {
                            keys.push_back(vboard->key());
                            vboard->play(m.move);
                        }
                    } else {
                        board.setFen(setup.fen);
                        for (const auto& m : game.moves) board.makeMove<true>(m.move);
                    }
                    ++takebacks;
                    // The tactics left after it are gone with it (#216).
                    std::erase_if(tactics_left, [&](const TacticLeft& t) { return t.ply >= last; });
                    // Back before its openings had no move: they are asked again.
                    while (last_book >= last) last_book -= 2;
                    if (last_book < 0) last_book = -1;
                    if (book_out_at >= 0 && last <= book_out_at) {
                        book_on     = true;
                        book_out_at = -1;
                    }
                }
                update([&](State& s) {
                    s.current       = hide ? withoutEvaluations(game) : game;
                    s.clock_ms      = clock_ms;
                    s.clocks_before = clocks_before;
                    s.takebacks     = takebacks;
                    s.last_book     = last_book;
                    s.book_out      = !book_on;
                    s.thinking.reset();
                    s.held       = false;
                    s.think_used = 0;
                    s.pondering  = false;
                    s.tactics    = tactics_left;
                    s.engine_cp  = engine_cp;
                });
                continue;
            }
            const char* winner = side == 0 ? "0-1" : "1-0";
            // A variant's flag fall (#215): drawn when the other side cannot win, as its rules have it.
            const auto onTime = [&] {
                if (vboard && vboard->cannotWin(1 - side)) {
                    result = "1/2-1/2";
                    reason = trf("{} ran out of time; {} cannot win", name, side == 0 ? black_name : white_name);
                } else {
                    result = winner;
                    reason = trf("{} loses on time", name);
                }
            };
            if (!move) {
                if (player.alive()) {
                    onTime();
                } else {
                    result   = winner;
                    reason   = trf("{}'s engine stopped", name);
                    at_fault = (side == 0) == (g == 0) ? 0 : 1;
                }
                break;
            }
            if (!fixed_engine && clockLost(controls[at], made[at], clock_ms[at], spent)) {
                onTime();
                break;
            }
            chess::Move parsed = chess::Move::NO_MOVE;
            if (vboard) {
                // A variant's move, a drop among them ("N@d4"), read by its rules (#215).
                if (const auto m = study::parseVariantUci(*vboard, *move)) parsed = *m;
            } else {
                parsed = chess::uci::uciToMove(board, *move);
                chess::Movelist legal;
                chess::movegen::legalmoves(legal, board);
                if (std::find(legal.begin(), legal.end(), parsed) == legal.end()) parsed = chess::Move::NO_MOVE;
            }
            if (parsed == chess::Move::NO_MOVE) {
                result   = winner;
                reason   = trf("illegal move {} by {}", *move, name);
                at_fault = (side == 0) == (g == 0) ? 0 : 1;
                break;
            }
            std::optional<fastchess::Score> score;
            if (!last_info.empty())
                if (const auto info = fastchess::engine::UciEngine::parseInfo(last_info); info.score)
                    score = *info.score;
            // A draw offered (#83): the engine answers with its search, its move otherwise.
            int declined = -1;
            if (engine_up && draw_offer_) {
                draw_offer_ = false;
                const bool takes =
                    computed ? computed->takes_draw : engineAcceptsDraw(score, static_cast<int>(game.moves.size()));
                if (!book_move && takes) {
                    result = "1/2-1/2";
                    reason = TR("draw by agreement");
                    update([&](State& s) { s.draw_offered = false; });
                    break;
                }
                declined = static_cast<int>(game.moves.size());
            }
            // The user's move: the reply the engine pondered on, or another one, its search then stopped (#218).
            if (ponderer && you && stm == *you && ponderer->pondering()) {
                if (!expected.empty() && (vboard ? study::parseVariantUci(*vboard, expected) == parsed
                                                 : chess::uci::uciToMove(board, expected) == parsed))
                    ponder_hit = true;
                else
                    stopPonder();
            }
            clocks_before.push_back(clock_ms);
            clock_ms[at] = clockAfterMove(controls[at], made[at], clock_ms[at], spent, !book_move);

            ReplayMove played;
            played.move    = parsed;
            played.mover   = stm;
            played.san     = vboard ? study::variantSan(*vboard, parsed) : chess::uci::moveToSan(board, parsed);
            played.time_ms = spent;
            // Periods or a delay (#218): the clock after the move written with it ([%clk]), which the game's PGN does
            // not otherwise give; a clock as before, as before.
            if (const auto& c = controls[at]; !plainClock(c) && !c.none && c.move_s <= 0)
                played.clock_ms = clock_ms[at];
            if (computed && !book_move) played.wdl = computed->wdl;  // a player computed here (#129)
            if (!last_info.empty()) {
                const auto info = fastchess::engine::UciEngine::parseInfo(last_info);
                if (info.score) played.score = *info.score;
                played.depth = static_cast<int>(info.depth.value_or(0));
                if (info.nodes) played.nodes = *info.nodes;
                if (info.wdl) played.wdl = *info.wdl;
            }
            if (book_move) last_book = static_cast<int>(game.moves.size());
            // A tactic left (#216): kept with its place, never shown before the end.
            const bool left_one = leaving && !book_move && leaving->move == *move;
            if (left_one) tactics_left.push_back(*leaving);
            leaving.reset();
            if (vboard) {
                moves.push_back(study::variantUci(*vboard, parsed));
                keys.push_back(vboard->key());
                vboard->play(parsed);
            } else {
                moves.push_back(chess::uci::moveToUci(parsed, setup.chess960));
                board.makeMove<true>(parsed);
            }
            game.moves.push_back(played);
            // Its evaluation, for the opponent's remarks (#220): not a move from its openings, nor one leaving a tactic
            // (the check's score, not its own).
            engine_cp.resize(game.moves.size());
            if (hide && engine_up && !book_move && !left_one) engine_cp.back() = remarkCp(played.score, played.wdl);
            // The engine's move: it thinks on the user's time, on the reply it expects, when that reply leaves the game
            // going (#218). Its clock does not run meanwhile; what it expects and what it finds are never shown.
            if (ponderer && engine_up && !book_move) {
                expected     = ponderer->ponderMove();
                bool goes_on = false;
                std::string reply_uci;
                if (vboard) {
                    // A variant's reply, by its rules (#215).
                    if (const auto reply =
                            expected.empty() ? std::nullopt : study::parseVariantUci(*vboard, expected)) {
                        auto after_keys = keys;
                        after_keys.push_back(vboard->key());
                        goes_on   = !study::gameEnd(vboard->after(*reply), after_keys).over();
                        reply_uci = study::variantUci(*vboard, *reply);
                    }
                } else {
                    const auto reply = expected.empty() ? chess::Move::NO_MOVE : chess::uci::uciToMove(board, expected);
                    chess::Movelist replies;
                    chess::movegen::legalmoves(replies, board);
                    if (reply != chess::Move::NO_MOVE &&
                        std::find(replies.begin(), replies.end(), reply) != replies.end()) {
                        auto after = board;
                        after.makeMove<true>(reply);
                        goes_on   = after.isGameOver().second == chess::GameResult::NONE;
                        reply_uci = chess::uci::moveToUci(reply, setup.chess960);
                    }
                }
                if (goes_on) {
                    auto next = made;
                    ++next[at];
                    const auto go = clockGo(controls, clock_ms, next, side);
                    auto line     = moves;
                    line.push_back(reply_uci);
                    ponderer->ponder(positionOf(line), withLimits("go ponder" + go.substr(2)));
                } else {
                    expected.clear();
                }
            }
            update([&](State& s) {
                s.current       = hide ? withoutEvaluations(game) : game;
                s.clock_ms      = clock_ms;
                s.clocks_before = clocks_before;
                s.last_book     = last_book;
                s.book_out      = !book_on;
                if (declined >= 0) {
                    s.draw_offered  = false;
                    s.draw_declined = declined;
                }
                s.thinking.reset();
                s.held       = false;
                s.think_used = 0;
                s.pondering  = ponderer && ponderer->pondering();
                s.tactics    = tactics_left;
                s.engine_cp  = engine_cp;
            });
        }
        stopPonder();

        game.result        = result;
        game.final_comment = stop_ && reason.empty() ? std::string(TR("stopped")) : reason;
        if (pauses > 0) game.headers.emplace_back("Pauses", std::to_string(pauses));  // (#218)
        if (!game.final_comment.empty()) game.headers.emplace_back("Termination", game.final_comment);
        std::string written;
        if (!pgn.empty()) {
            try {
                tour::appendShared(
                    pgn, variant ? gamePgn(GameTree{game, {}}, setup.variant) : gamePgn(game, setup.chess960));
            } catch (const std::exception& e) {
                written = trf("Cannot write {}: {}", pgn.string(), e.what());
            }
        }
        update([&](State& s) {
            s.current = game;
            s.finished.push_back(game);
            s.thinking.reset();
            s.held          = false;
            s.clock_ms      = clock_ms;
            s.clocks_before = clocks_before;
            s.takebacks     = takebacks;
            s.paused        = false;
            s.pauses        = pauses;
            s.pondering     = false;
            s.tactics       = tactics_left;
            s.engine_cp     = engine_cp;
            if (at_fault >= 0) s.failed = at_fault;  // (#219)
            if (!written.empty()) s.error = written;
        });
    }
    if (checker) checker->quit();
    one.quit();
    two.quit();
    update([&](State& s) { s.running = false; });
}

void BoardMatch::reap() {
    if (running() || !thread_.joinable()) return;
    thread_.join();
    claim_.set(0);
}

}  // namespace fcg
