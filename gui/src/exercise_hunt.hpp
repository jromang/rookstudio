#pragma once

// Exercises drawn from a database's games (#212, mockup M27, Database; points 20 and 21 of its decisions). A position
// is one when a single move wins clearly just after the opponent's mistake (the best +2 or more, the next +0.5 at most,
// and the side to move's best up 2 pawns or more on its view of the position before the opponent's move), or when a
// single move saves the game (the best −0.5 or more, the next −2 at most, no mistake needed); from move 10, both sides
// or only the side of the user's names; never a recapture on the square just taken, nor an escape from check with three
// legal moves or fewer. The analysis engine screens each position at 100,000 nodes with two lines, and confirms those
// the screen kept at 1,000,000, on processes of one thread each, as many as the computer's share leaves (R18): paused,
// cancelled, waiting while the Board analyses and during a live game, its state kept in the profile
// (exercise-hunt.json) so that it goes on where it was after a restart. What it finds fills a collection (#128), each
// exercise with its game, the two scores and the next move, the move played there and its themes, taken from the
// commentary's facts of the best move and its line. Without ImGui; view_exercise_hunt.cpp draws it.
//
// The measure behind the estimate (Lichess's January 2013 database, CC0, its first 100 games, Gaia 4.5.1 on one
// thread, these rules): 2.8 s a game, about 0.9 exercise a game.

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <chess.hpp>
#include <commentary/fact_types.hpp>
#include <json.hpp>
#include <study/store.hpp>

#include "analysis.hpp"
#include "collections.hpp"
#include "model.hpp"
#include "user_names.hpp"

namespace fcg {

// ---------------------------------------------------------------------------
// The rules, with fixed scores: centipawns, the side to move's, a mate ±(HUNT_MATE − its moves)

inline constexpr int HUNT_MATE               = 30000;
inline constexpr int HUNT_WINS_BEST          = 200;   // one move wins: the best +2 or more…
inline constexpr int HUNT_WINS_NEXT          = 50;    // …the next +0.5 at most
inline constexpr int HUNT_SAVES_BEST         = -50;   // one move saves: the best −0.5 or more…
inline constexpr int HUNT_SAVES_NEXT         = -200;  // …the next −2 at most
inline constexpr int HUNT_MISTAKE            = 200;   // the opponent's mistake: 2 pawns or more given
inline constexpr int HUNT_FROM_MOVE          = 10;
inline constexpr int HUNT_ESCAPE_MOVES       = 3;  // an escape from check with this many legal moves or fewer is forced
inline constexpr uint64_t HUNT_SCREEN_NODES  = 100000;
inline constexpr uint64_t HUNT_CONFIRM_NODES = 1000000;
// Measured with these rules on the first 100 games of Lichess's January 2013 database, Gaia 4.5.1 on one thread: 278 s,
// 54 wins and 36 saves.
inline constexpr double HUNT_SECONDS_A_GAME      = 2.8;
inline constexpr double HUNT_WINS_A_GAME         = 0.54;
inline constexpr double HUNT_SAVES_A_GAME        = 0.36;
inline constexpr std::size_t HUNT_SOLUTION_PLIES = 12;  // of the engine's line kept with an exercise

enum class HuntKind { None, Wins, Saves };

// An engine's score in centipawns, the side to move's; a mate ±(HUNT_MATE − its moves).
[[nodiscard]] int huntCp(const fastchess::Score& score);
// A score kept with an exercise, back from centipawns.
[[nodiscard]] ExerciseScore huntScore(const fastchess::Score& score);

// Whether one move decides (wins, or saves) by the scores alone, the opponent's mistake aside.
[[nodiscard]] bool oneMoveDecides(int best, int next);
// How much the opponent's last move gave: the side to move's best now, minus its view of the position before that
// move (`opponent_before`, the opponent's best there, from the opponent's side); none when that is not known.
[[nodiscard]] std::optional<int> mistakeJump(int best, std::optional<int> opponent_before);
// The kind of a position from its two scores and the jump, the kinds asked for: a win needs the mistake, and a
// position that wins without it is none, even when its next move loses.
[[nodiscard]] HuntKind huntKind(int best, int next, std::optional<int> jump, bool wins, bool saves);

// The best move takes back on the square the opponent's last move (`last`, `last_took`: it took there) just took.
[[nodiscard]] bool huntRecapture(const chess::Board& board, std::optional<chess::Move> last, bool last_took,
                                 chess::Move best);
// In check with three legal moves or fewer: the escape is forced.
[[nodiscard]] bool huntForcedEscape(const chess::Board& board);
// From move 10 on.
[[nodiscard]] bool huntFromMove(const chess::Board& board);
// Whether the side to move is one the search wants: both sides, or only the user's (none when neither player is).
[[nodiscard]] bool huntSideWanted(chess::Color side, bool mine_only, bool white_is_user, bool black_is_user);

// The themes of an exercise's best move and its line (UCI, the best move first), from the commentary's facts good for
// the side to move: their keys, the most telling first, four at most; "check" first when the move gives one.
[[nodiscard]] std::vector<std::string> exerciseThemes(const chess::Board& board, const std::vector<std::string>& line);
// The keys of facts (the side the exercise is for, whether its move checks), as exerciseThemes() picks them.
[[nodiscard]] std::vector<std::string> themesOfFacts(const std::vector<commentary::Fact>& facts, commentary::Color side,
                                                     bool check);
// A theme's name as the chips say it: Lichess's puzzle themes as the puzzles name them, the others here.
[[nodiscard]] std::string exerciseThemeName(std::string_view key);

// ---------------------------------------------------------------------------
// What a search goes through, how far it is, kept in the profile

// The games searched, as ranges of their numbers (a filter's games, or the whole database, in a few ranges), in the
// database's order.
class HuntGames {
   public:
    HuntGames() = default;
    [[nodiscard]] static HuntGames of(std::vector<study::GameId> ids);
    [[nodiscard]] static HuntGames all(uint64_t games);
    [[nodiscard]] uint64_t size() const noexcept { return size_; }
    // The game at `index` in that order.
    [[nodiscard]] study::GameId at(uint64_t index) const;
    [[nodiscard]] const std::vector<std::pair<uint64_t, uint64_t>>& ranges() const noexcept { return ranges_; }
    [[nodiscard]] static HuntGames ofRanges(std::vector<std::pair<uint64_t, uint64_t>> ranges);
    bool operator==(const HuntGames&) const = default;

   private:
    std::vector<std::pair<uint64_t, uint64_t>> ranges_;  // [from, to)
    std::vector<uint64_t> before_;                       // the games in the ranges before each
    uint64_t size_ = 0;
};

// What the search counted: the games gone through; the positions searched (from move 10, the side wanted); of them,
// those where one move decides at the screen, without the recaptures and the forced escapes, with the opponent's
// mistake before a win (sent to the confirmation); the exercises confirmed, wins and saves, and those missed in the
// game. With `confirm_all` (a measure), every position where one move decides is confirmed, and the confirmation's own
// counts kept as the screen's are.
struct HuntCounts {
    uint64_t games = 0, positions = 0, decisive = 0, filtered = 0, kept = 0;
    uint64_t found = 0, wins = 0, saves = 0, missed = 0;
    uint64_t confirmed_decisive = 0, confirmed_filtered = 0;
    double seconds = 0;  // the processes' time on the games gone through, added up
    void add(const HuntCounts& other);
    bool operator==(const HuntCounts&) const = default;
};

struct HuntState {
    std::string collection;  // the collection it fills, its id
    std::string database;    // the database's name
    std::string folder;      // its folder
    std::string filter;      // what the collection's name says of the games ("Elo 1800"), empty for all of them
    HuntGames games;
    uint64_t done_below = 0;           // every game before this place is done
    std::vector<uint64_t> done_above;  // those done after it, in order
    bool wins = true, saves = true;    // the kinds asked for
    bool mine_only = false;            // only the side of `names`
    UserNames names;                   // the user's names when it started
    int threads      = 1;              // the processes asked for, one thread each
    bool paused      = false;          // by the user: kept so after a restart
    bool confirm_all = false;
    HuntCounts counts;
    int64_t started = 0;  // seconds since the epoch
    double running  = 0;  // the seconds it ran, waits aside

    [[nodiscard]] uint64_t done() const noexcept { return done_below + done_above.size(); }
    [[nodiscard]] bool finished() const noexcept { return done() >= games.size(); }
    [[nodiscard]] bool isDone(uint64_t index) const;
    void markDone(uint64_t index);
    bool operator==(const HuntState&) const = default;
};

[[nodiscard]] nlohmann::json huntStateJson(const HuntState& state);
[[nodiscard]] std::optional<HuntState> huntStateOf(const nlohmann::json& j);

// What a search of `games` takes on `threads` processes, from the measure: its seconds and its exercises, of the kinds
// asked for.
struct HuntEstimate {
    double seconds     = 0;
    uint64_t exercises = 0;
};
[[nodiscard]] HuntEstimate huntEstimate(uint64_t games, int threads, bool wins = true, bool saves = true);
// The seconds left, on `threads` processes: from its own pace once a few games are done, from the measure before.
[[nodiscard]] double huntSecondsLeft(const HuntState& state, int threads);

// The collection's name: "Exercises · Lichess, January 2013 · Elo 1800".
[[nodiscard]] std::string huntCollectionName(const std::string& database, const std::string& filter);

// ---------------------------------------------------------------------------
// The search

// The searches of one engine process, as the search asks them (a fake in the tests).
class HuntSearcher {
   public:
    virtual ~HuntSearcher() = default;
    // Ready for another game (its hash emptied); false when the engine failed (error()).
    virtual bool newGame() = 0;
    // The best `lines` lines of the position, best first, their scores the side to move's (fewer when the position has
    // fewer moves); none when `stop` was set, or the engine failed (error() then says why).
    virtual std::optional<std::vector<AnalysisLine>> search(const AnalysisPosition& position, uint64_t nodes, int lines,
                                                            const std::atomic<bool>& stop) = 0;
    [[nodiscard]] virtual std::string error() const                                        = 0;
};
using HuntSearchers = std::function<std::unique_ptr<HuntSearcher>()>;

// The analysis engine as the search uses it: its library's options, then one thread, a hash of 64 MB, the analysis
// mode on.
[[nodiscard]] std::unique_ptr<HuntSearcher> engineHuntSearcher(const EngineEntry& engine);

// One game as the search reads it: its start and moves, which of its players are the user's, where it is.
struct HuntGame {
    chess::Board start;
    std::vector<chess::Move> moves;
    bool white_is_user = false, black_is_user = false;
    ExerciseGame ref;  // its ply is each exercise's
    std::string name;  // "White – Black, 2013"
};
// The game `id` of a snapshot, as the search reads it; none for a game deleted, or one that does not replay.
[[nodiscard]] std::optional<HuntGame> huntGameOf(const study::Snapshot& snapshot, study::GameId id);

// The game of a database's exercise up to its position, as the PGN export writes it: its tags, its start, its moves;
// none when the snapshot no longer has it there (deleted, or its moves no longer reach the exercise's position).
[[nodiscard]] std::optional<ExerciseGameText> exerciseGameText(const study::Snapshot& snapshot, const Exercise& e);

struct HuntOptions {
    bool wins = true, saves = true, mine_only = false, confirm_all = false;
    uint64_t screen_nodes  = HUNT_SCREEN_NODES;
    uint64_t confirm_nodes = HUNT_CONFIRM_NODES;
};

// One game gone through: its exercises, what it counted.
struct HuntResult {
    uint64_t index = 0;  // its place in the search's games
    std::vector<Exercise> exercises;
    HuntCounts counts;
};

// The exercises of one game: each position from move 10 (the one before too, for the opponent's mistake) screened,
// those it keeps confirmed. `hold`, asked between two searches, waits while the search is paused and says false once it
// is cancelled; `stop` cuts the search under way short. None then, or when the engine failed.
[[nodiscard]] std::optional<HuntResult> huntGame(const HuntGame& game, const HuntOptions& options,
                                                 HuntSearcher& searcher, const std::function<bool()>& hold,
                                                 const std::atomic<bool>& stop);

class ExerciseHunt {
   public:
    struct Setup {
        std::shared_ptr<const study::Snapshot> snapshot;
        HuntState state;          // what it goes through, and where it was
        HuntSearchers searchers;  // a process each
        int processes = 1;        // at most
    };

    explicit ExerciseHunt(Setup setup);
    ~ExerciseHunt();  // cancelled, its processes ended
    ExerciseHunt(const ExerciseHunt&)            = delete;
    ExerciseHunt& operator=(const ExerciseHunt&) = delete;

    // The processes that may search now (the computer's share left), at most those asked for; the others wait.
    void setAllowance(int processes);
    // Paused: each process waits after its search under way, its game kept.
    void setPaused(bool paused);
    void cancel();

    // The games gone through since the last call.
    [[nodiscard]] std::vector<HuntResult> take();
    // Its processes all ended: every game gone through, cancelled, or an engine failed (error()).
    [[nodiscard]] bool ended() const;
    // Every game gone through (taken or not).
    [[nodiscard]] bool finished() const;
    [[nodiscard]] std::string error() const;
    // The processes searching now.
    [[nodiscard]] int searching() const noexcept { return searching_; }

   private:
    void work(int worker);
    // Waits while paused or beyond the allowance; false once cancelled.
    bool hold(int worker);
    std::optional<uint64_t> next();

    Setup setup_;
    HuntOptions options_;
    std::atomic<bool> cancel_{false};
    std::atomic<bool> paused_{false};
    std::atomic<int> allowance_{1};
    std::atomic<int> searching_{0};
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    uint64_t next_ = 0;  // the next place to give a process
    int ended_     = 0;  // processes that ended
    bool failed_   = false;
    std::string error_;
    std::vector<HuntResult> results_;
    std::vector<std::thread> threads_;
};

}  // namespace fcg
