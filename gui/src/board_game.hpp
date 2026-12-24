#pragma once

// A game, or a pair of games with the colours reversed, between two engines of the library from a position of the
// Board page, with a clock for each; or between the user and an engine, the user's moves made on the board. Played by
// the GUI's own engine client on a thread of its own, outside fastchess: it runs while a tournament plays without
// touching its configuration, and its threads count in the core budget. Each game is appended to a PGN file as it ends.

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <json.hpp>
#include <study/maia3.hpp>
#include <study/variant.hpp>

#include "engine_client.hpp"
#include "model.hpp"
#include "pgn_store.hpp"
#include "practical_chances.hpp"
#include "tactics_left.hpp"

namespace fcg {

// A period of a time control after its first (#218): `moves` moves in `base_s` seconds (0 moves: the rest of the
// game), `inc_s` seconds a move, an increment or a delay as the time control says.
struct ClockPeriod {
    int moves     = 0;
    double base_s = 0.0;
    double inc_s  = 0.0;

    bool operator==(const ClockPeriod&) const = default;
};

// A clock: a base time and an increment per move. The Play page's games (#218, mockup M28, points 18 to 20) also have
// up to three periods, each "N moves in M minutes" with its seconds a move, what is left of one carried over to the
// next; a simple delay instead of the increment; a fixed time a move; or no clock at all. These are defaulted, so that
// GameClock{base, inc} is a clock as before, and a plain clock is written to JSON as before (base_s and inc_s alone):
// the Board page's engine match and every file written before read and write the same.
struct GameClock {
    GameClock() = default;
    GameClock(double base, double inc) : base_s(base), inc_s(inc) {}  // GameClock{base, inc}, as before

    double base_s = 60.0;
    double inc_s  = 0.6;
    int moves     = 0;              // the first period's moves (base_s and inc_s are its own); 0: the whole game
    std::vector<ClockPeriod> more;  // the periods after it, two at most; the last one repeats when it counts moves
    bool delay    = false;          // the seconds a move are a simple delay: the clock waits that long each move
    double move_s = 0.0;            // > 0: a fixed time a move (the engine's "go movetime"), the periods aside
    bool none     = false;          // no clock: the user's side against an engine at a fixed time a move

    bool operator==(const GameClock&) const = default;
};
void to_json(nlohmann::json& j, const GameClock& clock);
void from_json(const nlohmann::json& j, GameClock& clock);

// "1+0.6", "40+0" (minutes and seconds, as the testers write it), "0:30+0.2" below a minute.
[[nodiscard]] std::string clockText(const GameClock& clock);
// A fixed time a move, and no clock, as the Play page makes them (#218): their base and increment 0.
[[nodiscard]] GameClock fixedClock(double seconds);
[[nodiscard]] GameClock noClock();

// The clock's arithmetic (#218). A side's clock is its time left, in ms, at the start of its next move, and the
// moves it made in the game: its period follows from them. Without periods, delay, fixed time nor `none`, a clock
// counts as before: its base, then each move what it took taken off and its increment added.
//
// Whether it is a clock as before: one period for the whole game, an increment, no fixed time, a clock.
[[nodiscard]] bool plainClock(const GameClock& clock);
// Its periods, the first one included.
[[nodiscard]] std::vector<ClockPeriod> clockPeriods(const GameClock& clock);
// The period of a side's next move, its `made` moves played: its index, and the moves left in it, that move included
// (0: it lasts to the end of the game).
struct PeriodAt {
    int index = 0;
    int to_go = 0;

    bool operator==(const PeriodAt&) const = default;
};
[[nodiscard]] PeriodAt clockPeriodAt(const GameClock& clock, int made);
// Its time at the start: its first period's (a fixed time: that time).
[[nodiscard]] int64_t clockStartMs(const GameClock& clock);
// The seconds a move of the period of its next move: its increment, or its delay; 0 for a fixed time or no clock.
[[nodiscard]] int64_t clockIncMs(const GameClock& clock, int made);
[[nodiscard]] int64_t clockDelayMs(const GameClock& clock, int made);
// The most its next move may take before its clock falls, `left` ms left: what is left, and the delay; a fixed time
// that time; none without a clock.
[[nodiscard]] std::optional<int64_t> clockAllowance(const GameClock& clock, int made, int64_t left);
// The clock as it shows `elapsed` ms into the move: the delay held first, then counting down.
[[nodiscard]] int64_t clockRunning(const GameClock& clock, int made, int64_t left, int64_t elapsed);
// The time an engine would take for its next move (#129, an engine playing for practical chances spends it): a
// fixed time that time; else its share of what is left, `left` over the moves to go in its period plus two, or over 40
// when it lasts to the end, and its seconds a move (increment or delay); half of what is left at most, and the delay.
// 0 without a clock.
[[nodiscard]] int64_t clockMoveMs(const GameClock& clock, int made, int64_t left);
// Whether a move that took `spent` ms loses on time: beyond the allowance and the margin (CLOCK_MARGIN).
[[nodiscard]] bool clockLost(const GameClock& clock, int made, int64_t left, int64_t spent);
// The clock after its move (its `made` + 1-th) that took `spent` ms: the time taken off past the delay, the increment
// added, the next period's time added once the period's moves are made; a fixed time again that time.
// A move from the engine's openings takes nothing and gets no increment (`increment` false).
[[nodiscard]] int64_t clockAfterMove(const GameClock& clock, int made, int64_t left, int64_t spent,
                                     bool increment = true);
// The engine's UCI go for the side `side` (0 White, 1 Black) to move: "go movetime N" at a fixed time a move; else
// both sides' times, their increments, and the moves left in its period (movestogo) when it counts moves. `used` ms of
// this move spent already (before a pause) are taken off its time. A side without a clock is left out.
[[nodiscard]] std::string clockGo(const std::array<GameClock, 2>& clocks, const std::array<int64_t, 2>& left,
                                  const std::array<int, 2>& made, int side, int64_t used = 0);

// The PGN TimeControl of a clock (#218): "60+0.6" for a clock as before (written as before); the periods as the
// standard writes them, "40/5400:1800+30", an increment only where there is one; "1/10" for 10 s a move; "-" without a
// clock. A delay goes in TimeDelay: its seconds ("5"), or a period's each ("0:30") when they differ; empty without one.
[[nodiscard]] std::string pgnTimeControl(const GameClock& clock);
[[nodiscard]] std::string pgnTimeDelay(const GameClock& clock);
// And back: the clock a TimeControl (and a TimeDelay) says; none when it cannot be read ("?", a sandclock).
[[nodiscard]] std::optional<GameClock> parseTimeControl(std::string_view control, std::string_view delay = {});

struct BoardMatchSetup {
    std::string first, second;  // library engines: the first has White in the first game
    GameClock first_clock, second_clock;
    bool pair = false;  // a second game, the colours reversed
    std::string fen;    // the start position
    bool chess960 = false;
    // One of Lichess's variants (#215, mockup M28, point 8), played by its rules (study/variant.hpp): the engines are
    // told it (UCI_Variant, as Fairy-Stockfish names it) and must list it among their UCI_Variant values; its start
    // sent as "position startpos" when the game starts from the variant's own, else as the standard's FEN
    // (FenForm::Standard); its moves read and played on a VariantBoard, never on a chess::Board, its end by its rules
    // (gameEnd()), a flag fall drawn when the other side cannot win; written with its Variant tag. Chess and Chess960
    // as before: Standard (with `chess960`). No openings, no computed player, no practical chances nor tactics left.
    study::Variant variant = study::Variant::Standard;
    // The user plays one side: 0 the first (White in the first game), 1 the second; -1 two engines. Its entry is only
    // the name its games give it.
    int human = -1;

    // A game against an engine of the Play page (#83, mockup M12, board 4):
    // - the nodes a move of the first and the second engine, its search stopped there too; 0 none;
    std::array<uint64_t, 2> nodes{};
    std::array<int, 2> depth{};  // maximum plies alongside the clock, 0 for no limit
    // - the engine's openings: its move for a position (UCI), asked from the game's thread until it has none, the
    //   engine playing from there; null, the engine from the first move;
    std::function<std::optional<std::string>(const chess::Board&)> book;
    // - the game's Event, and tags after the usual ones;
    std::string event;
    std::vector<std::pair<std::string, std::string>> tags;
    // - its Round (#219, a tournament's game): its round's number; empty, the game's number in the pair (1 or 2).
    std::string round;
    // - a game resumed (one game): its moves so far from `fen`, White's and Black's clocks before each and now, the
    //   moves taken back, where its openings ended.
    std::optional<ReplayGame> resume;
    std::vector<std::array<int64_t, 2>> resume_clocks_before;
    std::array<int64_t, 2> resume_clock_ms{};
    int resume_takebacks = 0;
    int resume_last_book = -1;
    bool resume_book_out = false;
    int resume_pauses    = 0;  // the pauses so far (#218)
    // - the engine thinking on the user's time (#218, point 22): its Ponder option set when it has one, then after
    //   each of its moves "go ponder" on the reply it expects; never shown.
    bool ponder = false;
    // - a player computed in the program instead of an engine (#129: a human-like opponent, Maia-3 since #252), the
    //   side that is not the user's: its move for the game's position (its start, as `fen` says, and the moves
    //   played), asked from the game's thread; none when it has none. Its entry only names it: no process, no option,
    //   no pondering, one thread. It answers after its thinking time (humanThinkMs(), from how sure it is of its move),
    //   its clock running throughout as an engine's does; Move now plays it at once.
    struct InProcessMove {
        std::string uci;
        std::optional<std::array<int64_t, 3>> wdl;  // its win, draw and loss, permille, from its side
        bool takes_draw = false;                    // it takes a draw the user offered
        float share     = 1.0f;  // how sure it is: the share its network gives its most probable move (#252)
    };
    std::function<std::optional<InProcessMove>(const chess::Board& start, std::span<const chess::Move> moves)>
        in_process;
    // A game between two players without the user (a tournament of the user's own, #219): the first's and the second's
    // player computed in the program as `in_process` is (Maia-3), null for an engine. Its move at once, without its
    // thinking time, no one waiting for it; chess only, as `in_process`.
    std::array<
        std::function<std::optional<InProcessMove>(const chess::Board& start, std::span<const chess::Move> moves)>, 2>
        computed;
    // - the engine playing for practical chances (#129, point 5; practical_chances.hpp), the user's opponent: at full
    //   strength, its move chosen among those that keep its evaluation, within the time it would take anyway
    //   (clockMoveMs()); no pondering. Its lines from a share of that time (MultiPV), the user's replies to each
    //   candidate from the rest, weighed by `maia` (Maia-3 at the user's rating, `maia_rating`) when given; with
    //   `tables` (the disk's, none when a tournament of this process holds them: `tables_off`), at once from
    //   CHANCES_TABLES_PIECES pieces.
    struct Chances {
        bool on = false;
        std::shared_ptr<const study::Maia3Net> maia;
        int maia_rating = 1500;
        TablesOracle tables;
        std::shared_ptr<std::atomic<bool>> tables_off;
    };
    Chances chances;
    // - an engine leaving the user tactics to find (#216, tactics_left.hpp), the user's opponent at its strength:
    //   before its moves, from move 10 to 40, `checker` (the analysis engine, or the opponent's own program at its full
    //   strength when there is none) looks for a sound-looking move after which a single move of the kind chosen wins,
    //   within TACTICS_SHARE of the time the move would take (clockMoveMs()), charged to its clock; started with the
    //   game, one thread, its own hash. At most one a game, or whenever it can (`often`). No pondering.
    struct Tactics {
        bool on = false;
        EngineEntry checker;
        TacticKind kind = TacticKind::Medium;
        bool often      = false;
    };
    Tactics tactics;
    std::vector<TacticLeft> resume_tactics;  // those it left before a game resumed
};

// The time a human-like player computed in the program takes over its move (#252, mockup M31, point 3): the rule of
// femtochess's think_time(), rewritten here under MIT with its author's agreement (2026-12-13). Its budget: its time
// left (`left` ms, its clock `clock` after its `made` moves) over the moves to go in its period (30 when it lasts to
// the end), plus 0.8 times its seconds a move (increment or delay); at a fixed time a move, 0.6 times that time;
// without a clock, 3 s. The move's difficulty: 0.1 + 1.6 x (1 - share)^1.5, `share` the share its network gives its
// most probable move, whichever move it draws (0.1 for a move it is sure of, a recapture; up to 1.7 when it
// hesitates), times 0.4 while the game's move number (`move_number`, the position's) is 6 or less. The time: budget x
// difficulty x `spread` (drawn from 0.5 to 1.5 a move), at most a quarter of its time left (the fixed time; 20 s
// without a clock), never below 0.
inline constexpr int HUMAN_THINK_MOVES        = 30;
inline constexpr double HUMAN_THINK_INCREMENT = 0.8;
inline constexpr double HUMAN_THINK_FIXED     = 0.6;
inline constexpr int64_t HUMAN_THINK_NO_CLOCK = 3000;
inline constexpr int64_t HUMAN_THINK_MOST     = 20000;  // without a clock
inline constexpr int HUMAN_THINK_OPENING      = 6;
[[nodiscard]] int64_t humanThinkMs(const GameClock& clock, int made, int64_t left, double share, int move_number,
                                   double spread);
// The difficulty above, alone.
[[nodiscard]] double humanThinkDifficulty(double share, int move_number);

// Whether the engine takes a draw the user offers (#83): it is being mated or stands clearly worse (1.5 pawns), or it
// is not better (by 0.1 pawn) once 20 moves have been played. `score` is its own, from its last search.
[[nodiscard]] bool engineAcceptsDraw(const std::optional<fastchess::Score>& score, int plies);

// The user's name in the games they play: their login name, or "Human".
[[nodiscard]] std::string humanName();

// How long a move may take beyond what the clock had before it counts as a loss on time: the time the move takes to
// come through the pipe and the GUI.
inline constexpr std::chrono::milliseconds CLOCK_MARGIN{100};

// An engine of the library playing a game, spoken to in UCI (a WinBoard engine through the adapter), from the thread
// that plays it: the games of the Board page and the Play page (#83), and a Lichess bot's games (#85).
class EnginePlayer {
   public:
    // `stop` ends any wait; `interrupt`, when given, ends a search early, the engine stopped and its bestmove read so
    // that it is ready for the next one. `hurry`, when given, stops a search and takes the move it then gives (#218,
    // "Move now").
    EnginePlayer(EngineEntry entry, const std::atomic<bool>& stop, std::function<bool()> interrupt = {},
                 std::function<bool()> hurry = {});
    ~EnginePlayer();
    EnginePlayer(const EnginePlayer&)            = delete;
    EnginePlayer& operator=(const EnginePlayer&) = delete;

    // Started, given the library's option values, Chess960 when asked, then the options of `more` it has (name,
    // value), and ready. False with the reason.
    bool start(bool chess960, std::string& error, const std::vector<std::pair<std::string, std::string>>& more = {});
    // Ready for a new game; for the next search, the reply still due to one interrupted read and thrown away. An engine
    // that does not give that reply in time is ended and started again as it was, its options too (#261). False when
    // it cannot be, or on a stop.
    bool newGame();
    bool settle();
    // Its move for the position, within `budget`: the move in UCI, or nullopt (out of time, stopped, interrupted, or
    // the engine ended). `info` gets each info line with a score. With `stop_late`, a search still going at the end of
    // its budget is stopped, and the move it then gives within a second is taken.
    std::optional<std::string> go(const std::string& position, const std::string& go, std::chrono::milliseconds budget,
                                  const std::function<void(const std::string&)>& info, bool stop_late = false);
    // Thinking on the opponent's time (#218): "go ponder" on `position` (the reply it expects played), not waited for;
    // then its move once the reply came, ponderhit sent; or the search stopped and its move thrown away, the reply
    // another one (or the game going elsewhere). The lines of its pondering are read with the search's.
    void ponder(const std::string& position, const std::string& go);
    std::optional<std::string> ponderHit(std::chrono::milliseconds budget,
                                         const std::function<void(const std::string&)>& info, bool stop_late = false);
    void stopPonder();
    [[nodiscard]] bool pondering() const noexcept { return pondering_; }
    // The reply it expects, from its last bestmove ("bestmove e2e4 ponder e7e5"); empty when it gave none.
    [[nodiscard]] const std::string& ponderMove() const noexcept { return ponder_move_; }
    [[nodiscard]] bool alive() const;
    // An option the engine named at its start.
    [[nodiscard]] bool has(const std::string& option) const;
    // Whether its UCI_Variant option, as it named it at its start, lists `uci_name` ("3check", "crazyhouse"...).
    [[nodiscard]] bool playsVariant(std::string_view uci_name) const;
    // Between two searches, an option it has set (#129: MultiPV); the largest value a spin option takes, 0 for none.
    void setOption(const std::string& name, const std::string& value);
    [[nodiscard]] int optionMax(const std::string& option) const;
    [[nodiscard]] const EngineEntry& entry() const noexcept { return entry_; }
    void quit();

   private:
    bool pending_move_ = false;  // stop sent, still owed a bestmove (#260)
    bool drainSearch();
    // As it was started, for settle().
    bool chess960_ = false;
    std::vector<std::pair<std::string, std::string>> more_;
    bool ready(std::chrono::milliseconds timeout);
    // The search sent: its move within `budget` (go()).
    std::optional<std::string> search(std::chrono::milliseconds budget,
                                      const std::function<void(const std::string&)>& info, bool stop_late);
    // Reads its lines until one starting with `word`, passing the others to `each`; `move` gets the word's first
    // argument (bestmove e2e4). False on the deadline, a stop or the engine's end, and, `interruptible`, when the
    // search is interrupted.
    bool waitFor(std::string_view word, std::chrono::steady_clock::time_point deadline,
                 const std::function<void(const std::string&)>& each, std::optional<std::string>* move = nullptr,
                 bool interruptible = false);

    EngineEntry entry_;
    const std::atomic<bool>& stop_;
    std::function<bool()> interrupt_;
    std::function<bool()> hurry_;
    std::vector<std::string> options_;  // as the engine named them
    std::vector<UciOptionInfo> option_infos_;
    EngineProcess process_;
    bool pondering_ = false;
    std::string ponder_move_;
};

// The move of an engine playing for practical chances (#129, practical_chances.hpp), from the game's thread: the game
// from `start_fen` and the moves `played`, the engine's time for it `time_ms` (clockMoveMs()), its hard limit
// `budget` (its clock and the margin). With the tables (5 pieces or fewer), their practical choice at once, or, lost,
// its search as any (`normal_go`, its clock's go); else its lines (MultiPV CHANCES_LINES) over CHANCES_FIRST_SHARE of
// the time, then the candidates' replies, every one, over the rest. `hurried` (Move now) stops the weighing and takes
// the choice from what is weighed. The move none when the search was interrupted (a pause, a move taken back, the
// game stopped) or the engine ended.
struct ChancesSearch {
    std::optional<std::string> move;
    std::string info;  // the info line of the move played (its score), as the engine gave it; empty without one
    ChanceChoice choice;
    std::vector<ChanceMove> moves;  // the engine's moves weighed, in its order
    bool tables      = false;       // chosen by the tables
    bool searched    = false;       // weighed at all: false when the engine played its move as any (worse, no MultiPV)
    int64_t lines_ms = 0;           // the time of its lines, and of the whole choice
    int64_t took_ms  = 0;
};
[[nodiscard]] ChancesSearch chancesSearch(EnginePlayer& engine, const BoardMatchSetup::Chances& chances,
                                          const std::string& start_fen, bool chess960,
                                          std::span<const chess::Move> played, int64_t time_ms,
                                          std::chrono::milliseconds budget, const std::function<bool()>& hurried,
                                          const std::string& normal_go);

// The checks of an engine leaving tactics (#216, tactics_left.hpp) on the game from `start_fen` and the moves
// `played`, the engine to move, by `checker` (started, one thread, with MultiPV), chooseTactic()'s searches as far as
// they go: the position's evaluation at TACTICS_NODES, the first look at TACTICS_LOOK_DEPTH over every legal move, each
// candidate's check at TACTICS_NODES with two lines; within `time_ms` in all. `kind` none: a measure, every chance of
// every kind, the window and the frequency aside.
struct TacticsSearch {
    std::optional<TacticLeft> tactic;  // the one left
    std::vector<TacticLeft> found;     // a measure's: every chance found
    std::optional<int> eval;           // the position's evaluation, the engine's (huntCp()), when it was searched
    int candidates = 0, checked = 0;
    bool interrupted = false;  // a search interrupted (a pause, a move taken back, the game stopped, Move now)
    bool late        = false;  // out of its time
    int64_t took_ms  = 0;
};
[[nodiscard]] TacticsSearch tacticsSearch(EnginePlayer& checker, const std::string& start_fen, bool chess960,
                                          std::span<const chess::Move> played, std::span<const TacticLeft> left,
                                          bool often, std::optional<TacticKind> kind, int64_t time_ms);
// The checker's view of the position (the side to move's), at TACTICS_NODES within `time_ms`: the user's reply to a
// tactic left, judged at the engine's next turn. None when it was interrupted or out of time.
[[nodiscard]] std::optional<AnalysisLine> tacticsJudge(EnginePlayer& checker, const std::string& start_fen,
                                                       bool chess960, std::span<const chess::Move> played,
                                                       int64_t time_ms);
// The options a checker is started with: one thread, the review's hash, the analysis mode, no book of its own.
[[nodiscard]] std::vector<std::pair<std::string, std::string>> tacticsCheckerOptions();

// The user's side of a game, between the window and the game's thread: whether their move is awaited, and the move
// given.
// An electronic board following the game (#132, mockup M25) holds the user's clock at their turn until the engine's
// move stands on it: `follow` says one follows, `released` the turn (the moves played before it) whose clock may run.
struct BoardSeat {
    std::mutex mutex;
    std::condition_variable cv;
    bool turn = false;
    std::optional<std::string> move;
    bool follow  = false;
    int released = -1;
};

class BoardMatch {
   public:
    struct State {
        uint64_t version = 0;
        int game         = 0;  // the one being played (or the last), from 0
        int games        = 1;
        ReplayGame current;                 // its moves so far, each with the engine's score, depth and time
        std::array<int64_t, 2> clock_ms{};  // White's and Black's, at the last move
        std::optional<chess::Color> thinking;
        // The side the user plays in the game being played. While it plays, the engine's scores and lines are left
        // out of `current` and `info`, which would tell its plan; the finished game has them.
        std::optional<chess::Color> you;
        std::chrono::steady_clock::time_point think_start{};
        // The user's turn, their clock held until the engine's move stands on the electronic board (#132): it does
        // not run meanwhile.
        bool held = false;
        std::string info;  // the last info line of the side thinking
        std::vector<ReplayGame> finished;
        bool running = false;
        std::string error;  // why it could not start or go on
        // The player at fault (#219): 0 the first, 1 the second, the one that could not start, did not answer isready,
        // does not play the variant, crashed or played an illegal move; -1 none. A tournament's game counts it lost.
        int failed = -1;
        std::filesystem::path pgn;
        // A game against an engine of the Play page (#83): White's and Black's clocks before each move of `current`
        // (what a move taken back gives back), the moves taken back, the ply of the engine's last move from its
        // openings and whether they ended, a draw offered waiting for the engine's answer, and the ply of the move it
        // declined one with.
        std::vector<std::array<int64_t, 2>> clocks_before;
        int takebacks     = 0;
        int last_book     = -1;
        bool book_out     = false;
        bool draw_offered = false;
        int draw_declined = -1;
        // The game's time controls, White's and Black's (#218): their periods, delay, fixed time, or no clock.
        std::array<GameClock, 2> controls{};
        // The pause (#218, point 21): both clocks stopped since `paused_at`, the engine's search stopped and thrown
        // away; the pauses so far. `think_used`: what the side to move spent on this move before a pause, counted
        // with what it spends after it.
        bool paused = false;
        std::chrono::steady_clock::time_point paused_at{};
        int pauses         = 0;
        int64_t think_used = 0;
        // The engine thinks on the user's time (#218, point 22): only that it does, never on what.
        bool pondering = false;
        // Against an engine leaving tactics (#216): those it left so far, never shown before the end; why it leaves
        // none (its checker would not start), said on the game's card.
        std::vector<TacticLeft> tactics;
        std::string tactics_error;
        // The engine's evaluation of each of its moves in a game against the user, by ply, its side's (remarkCp(): its
        // search's score, or a computed player's win, draw and loss); none for the user's moves, its openings' and a
        // move leaving a tactic (#216). What the opponent's remarks read of its mood (#220): kept apart from `current`,
        // never shown.
        std::vector<std::optional<int>> engine_cp;

        // White's (0) or Black's (1) clock now: the side thinking's running since think_start (its delay first),
        // unless held; stopped while paused.
        [[nodiscard]] int64_t clockNow(int side, std::chrono::steady_clock::time_point now) const;
        // The moves White (0) or Black (1) made in `current`.
        [[nodiscard]] int madeBy(int side) const;
        // Whether that side plays with a clock.
        [[nodiscard]] bool timed(int side) const { return !controls[static_cast<std::size_t>(side)].none; }
    };

    BoardMatch() = default;
    ~BoardMatch() { stop(); }
    BoardMatch(const BoardMatch&)            = delete;
    BoardMatch& operator=(const BoardMatch&) = delete;

    // Starts the games on a thread of its own, appended to `pgn` as each ends (none when it is empty). False, with
    // the reason, when an engine has no program.
    bool start(const EngineEntry& first, const EngineEntry& second, const BoardMatchSetup& setup,
               const std::filesystem::path& pgn, std::string& error);
    // Ends the games: the one being played ends without a result ("*"), its engines are told to quit.
    void stop();
    // The user's move (UCI) in the game they play, taken when it is their turn; ignored otherwise. The window gives
    // only legal moves.
    void play(const std::string& uci);
    // The user resigns the game being played, whoever is to move; the second game of a pair follows.
    void resign();
    // The user takes back their last move, and the engine's answer when it came (#83): at their turn, or while the
    // engine thinks, its search stopped; the clocks as they were before it. Nothing before their first move.
    void takeBack();
    // The user offers a draw (#83): the engine answers when it next searches, by engineAcceptsDraw(); a move from its
    // openings declines it.
    void offerDraw();
    // The pause (#218, point 21), in a game against an engine: both clocks stop; the engine's search, when it
    // searches, is stopped and its move thrown away, and it searches again once the game resumes, with its clock as
    // it stood. `on` false resumes it.
    void pause(bool on);
    // Move now (#218, point 22): the engine searching is told to stop, and plays the best move it found; the time it
    // took stays taken.
    void moveNow();
    // The pause asked for, before the game's thread stops the clocks.
    [[nodiscard]] bool pauseAsked() const noexcept { return pause_; }
    // An electronic board follows the game, or no longer does (#132): the user's clock is then held at their turn
    // until releaseClock() is given that turn, the moves played before it.
    void followedByBoard(bool on);
    void releaseClock(int ply);
    // Once the games are over: their thread joined, their threads no longer counted. From the thread that started
    // them, now and then.
    void reap();

    // The state, copied when it changed since `version`; false when it did not.
    bool state(State& out, uint64_t& version) const;
    [[nodiscard]] bool running() const;
    // The threads its engines use, counted in the core budget while it plays: the larger of the two (they take
    // turns).
    [[nodiscard]] int threads() const noexcept { return claim_.threads(); }

   private:
    void run(EngineEntry first, EngineEntry second, BoardMatchSetup setup, std::filesystem::path pgn);
    template <typename F>
    void update(F f);

    std::thread thread_;
    std::atomic<bool> stop_{false};
    std::atomic<bool> resign_{false};
    std::atomic<bool> takeback_{false};
    std::atomic<bool> draw_offer_{false};
    std::atomic<bool> pause_{false};
    std::atomic<bool> move_now_{false};
    BoardSeat seat_;
    mutable std::mutex mutex_;
    State state_;
    CoreClaim claim_;
};

}  // namespace fcg
