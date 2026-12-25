#pragma once

// Puzzles (#80, mockup M12, board 1). Lichess's puzzle database kept offline: the store in the profile
// (study/puzzles.hpp), made from the database while it downloads (or from a file downloaded before); a preparation
// cut short goes on from where it stopped. And what the user keeps of their puzzles, in the profile's puzzles/ folder,
// which removing the store leaves alone: their RookStudio rating (Glicko-2, starting from their Lichess puzzle rating
// when an account is linked), a line per puzzle answered, and the puzzles missed, cards of the day's review (FSRS, as
// the repertoires' training). Nothing leaves the machine but the request for the file.
//
// A series runs on the Board page (puzzles_page.hpp, the puzzles' module, #107), whose column becomes the puzzle's:
// PuzzleRun is its state.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>
#include <study/fsrs.hpp>
#include <study/glicko2.hpp>
#include <study/puzzles.hpp>
#include <study/training.hpp>

#include "collections.hpp"
#include "hint_ladder.hpp"
#include "jobs.hpp"
#include "puzzle_race.hpp"
#include "woodpecker.hpp"
#include "zstd_reading.hpp"

namespace fcg {

// What the database of 1 November 2026 measured (docs/design/puzzles.md), for what is said before a download.
inline constexpr uint64_t PUZZLES_FILE_BYTES  = 309751173ull;
inline constexpr uint64_t PUZZLES_COUNT       = 6193530ull;
inline constexpr uint64_t PUZZLES_STORE_BYTES = 307628754ull;

class OfflinePuzzles {
   public:
    struct Progress : ZstdProgress {       // the compressed bytes read, the file's size, a reading gone on
        std::atomic<uint64_t> lines{0};    // puzzles of the database read
        std::atomic<uint64_t> kept{0};     // of them, kept
        std::atomic<bool> writing{false};  // the store being written, sorted by rating
        std::atomic<uint64_t> written{0}, total{0};
    };
    // What the folder holds.
    struct State {
        bool ready       = false;  // a store
        uint32_t puzzles = 0;
        uint64_t bytes   = 0;
        std::string date;  // of the database read, "" when not known
        // A preparation cut short: where its reading stopped, what it kept so far.
        bool stopped        = false;
        uint64_t stopped_at = 0, size = 0, kept = 0;
        std::string source;
    };

    // A preparation under way when it goes is cancelled and parked in `jobs` (#105).
    OfflinePuzzles(JobGroup& jobs, std::filesystem::path folder);
    OfflinePuzzles(const OfflinePuzzles&)            = delete;
    OfflinePuzzles& operator=(const OfflinePuzzles&) = delete;

    [[nodiscard]] const std::filesystem::path& folder() const noexcept { return folder_; }
    // The store, null when there is none. Shared: a thread holding it keeps its file open.
    [[nodiscard]] std::shared_ptr<const study::PuzzleStore> store() const;
    [[nodiscard]] State state() const;
    [[nodiscard]] uint64_t generation() const noexcept { return generation_; }  // changes with the store

    // A preparation: the database read from `source` (an http(s) address, else a file). One cut short goes on, unless
    // its source was another: then it starts again. The store there answers until the new one replaces it.
    void start(std::string source);
    [[nodiscard]] bool busy() const noexcept { return job_.running(); }
    void cancel() noexcept { job_.cancel(); }
    [[nodiscard]] const Progress& progress() const noexcept { return job_.state(); }
    // Once a preparation has stopped: how it ended, done when it went to its end.
    [[nodiscard]] std::optional<TaskEnd> finished();
    // The store removed, a preparation under way cancelled first: no store at once; the files go once it ended, at the
    // finished() that sees its end (it writes in the folder until then), and it is not said. The user's own puzzles
    // stay (another folder).
    void remove();
    // A preparation cut short forgotten, its files removed; the store, if any, stays.
    void forgetStopped();

    // The tests: seconds between saved places, the wait after a cut.
    void setCheckpointEvery(double seconds) noexcept { checkpoint_every_ = seconds; }
    void setRetryWait(std::chrono::milliseconds wait) noexcept { retry_wait_ = wait; }
    void setOnSaved(std::function<void()> f) { on_saved_ = std::move(f); }

   private:
    void reload();
    void removeNow();  // the folder removed, nothing preparing in it
    [[nodiscard]] std::filesystem::path build() const { return folder_ / "build"; }

    std::filesystem::path folder_;
    mutable std::mutex mutex_;
    std::shared_ptr<const study::PuzzleStore> store_;
    State state_;
    std::atomic<uint64_t> generation_{0};
    bool remove_when_ended_  = false;  // remove() during a preparation
    double checkpoint_every_ = 5;
    std::chrono::milliseconds retry_wait_{2000};
    std::function<void()> on_saved_;
    Job<TaskEnd, Progress> job_;
};

// ---------------------------------------------------------------------------
// The user's puzzles

// Their RookStudio rating: Glicko-2 over the offline puzzles, a puzzle a game against its own rating.
struct PuzzleRating {
    study::glicko2::Rating glicko;
    int games        = 0;
    std::string from = "default";  // "lichess": started from the linked account's puzzle rating
    int64_t last     = 0;          // the last puzzle rated, seconds since the epoch
};
// Where it starts: the Lichess puzzle rating when one is known (its deviation too), else 1500 and a new player's
// deviation.
[[nodiscard]] PuzzleRating startingRating(std::optional<int> lichess_rating, std::optional<int> lichess_deviation = {});
// The rating after a puzzle, the days since the last one widening its deviation first; `win`: solved at the first
// try, without a hint.
[[nodiscard]] PuzzleRating ratedAfter(const PuzzleRating& before, int puzzle_rating, int puzzle_deviation, bool win,
                                      int64_t now);

// A puzzle answered, as puzzles/results.jsonl keeps it (a line each).
struct PuzzleResult {
    std::string id;
    int64_t at    = 0;  // seconds since the epoch
    bool win      = false;
    int rating    = 0;             // the puzzle's
    double before = 0, after = 0;  // the user's rating (offline puzzles only)
    std::vector<std::string> themes;
    int64_t ms                                 = 0;
    bool online                                = false;  // a puzzle of a Lichess batch: its result goes to Lichess
    bool review                                = false;  // a missed puzzle asked again by the day's review: no rating
    // The puzzle itself, so that "Your puzzles" shows it again (#155): its opening tags (the family first), its
    // position and moves, its game. Results written before kept none of them.
    std::vector<std::string> openings;
    std::string fen;
    std::vector<std::string> moves;
    std::string game;
    std::string played;  // missed: the move played instead (UCI), empty after a hint or "I don't know"
    int hints = 0;       // the ladder's steps climbed before the answer (#209): 1–2 solved but hard, 3–4 missed
    bool operator==(const PuzzleResult&) const = default;
};

// A puzzle missed: a card of the day's review, the puzzle kept with it (it needs no store to be asked again).
struct PuzzleCard {
    study::Puzzle puzzle;
    study::fsrs::Card card;
    int64_t since                            = 0;  // when it was missed first
    bool operator==(const PuzzleCard&) const = default;
};

// A theme's results: puzzles tried, solved at the first try.
struct ThemeResults {
    int tried = 0, won = 0;
};

// What the profile keeps of the user's puzzles.
struct PuzzleRecord {
    std::optional<PuzzleRating> rating;       // none before the first offline puzzle
    std::vector<PuzzleResult> results;        // in the order answered
    std::map<std::string, PuzzleCard> cards;  // by puzzle id
    // Read from the results: the puzzles seen (never picked again), each theme's results (offline and online).
    std::set<std::string> seen;
    std::map<std::string, ThemeResults> themes;
    void add(const PuzzleResult& result);  // to the results, the seen and the themes
};
[[nodiscard]] PuzzleRecord readPuzzleRecord(const std::filesystem::path& folder);
void appendPuzzleResult(const std::filesystem::path& folder, const PuzzleResult& result);
bool writePuzzleRating(const std::filesystem::path& folder, const PuzzleRating& rating);
bool writePuzzleCards(const std::filesystem::path& folder, const std::map<std::string, PuzzleCard>& cards);

// The card of a puzzle just missed: graded Again, back once the training day ends (not within the series): due a
// second after `day_end`, it counts for tomorrow.
[[nodiscard]] PuzzleCard missedCard(const study::Puzzle& puzzle, int64_t now, int64_t day_end,
                                    const study::fsrs::Scheduler& scheduler);
// The cards due by the end of a training day, by `limit` (seconds since the epoch).
[[nodiscard]] std::size_t cardsDue(const std::map<std::string, PuzzleCard>& cards, int64_t limit);

// ---------------------------------------------------------------------------
// Solving

// The position of the puzzle's question (the opponent's move played) and the moves of the solution, as the board
// plays them; none when the puzzle's moves do not play (a store from another program's file).
struct PuzzlePlay {
    chess::Board before;                // the puzzle's position, before the opponent's move
    chess::Move opponent;               // that move; none for an exercise of a collection, its position the question
    std::vector<chess::Move> solution;  // the solver's moves at even places, the opponent's replies at odd ones
    // An exercise's (#128): how it is judged; its lines (a PGN's moves, then its variations, each from its position),
    // a move of one making it the solution; bm's moves, am's.
    Exercise::Judge judge = Exercise::Judge::Lines;
    std::vector<std::vector<chess::Move>> lines;
    std::vector<chess::Move> best, avoid;
    // The ply of the question on the board: after the opponent's move, or at once for an exercise.
    [[nodiscard]] std::size_t first() const noexcept { return opponent == chess::Move::NO_MOVE ? 0 : 1; }
    [[nodiscard]] bool exercise() const noexcept { return opponent == chess::Move::NO_MOVE; }
};
[[nodiscard]] std::optional<PuzzlePlay> puzzlePlay(const study::Puzzle& puzzle);
// An exercise's: none when its position or its moves do not play.
[[nodiscard]] std::optional<PuzzlePlay> exercisePlay(const Exercise& exercise);

// A move of the solver's at `step` (an even place of the solution): right (the next move of the solution, or a
// checkmate, which Lichess accepts whatever the solution), the puzzle solved by it, or wrong.
// For an exercise judged by am or by the engine alone, Check: the engine says (the move to avoid is wrong at once, a
// mate right).
enum class PuzzleAnswer { Right, Solved, Wrong, Check };
[[nodiscard]] PuzzleAnswer judgeMove(const PuzzlePlay& play, std::size_t step, const chess::Board& board,
                                     chess::Move move);
// An exercise's line that the moves played so far and `move` follow, the solution first: its index in `play.lines`;
// none when none does.
[[nodiscard]] std::optional<std::size_t> followedLine(const PuzzlePlay& play, std::size_t step, chess::Move move);

// Lichess's theme keys in the words of the interface ("fork": "Fork", "mateIn2": "Mate in 2"); a key it does not know
// as it is.
[[nodiscard]] std::string puzzleThemeName(std::string_view key);
// The themes in the order the page offers them first: the motifs, then the mates, the phases, the lengths.
[[nodiscard]] const std::vector<std::string_view>& puzzleThemesShown();
// An opening tag ("Sicilian_Defense_Najdorf_Variation") as a name ("Sicilian Defense Najdorf Variation").
[[nodiscard]] std::string puzzleOpeningName(std::string_view key);

// Lichess's puzzle difficulties, by how far from the user's rating: easiest -600, easier -300, normal, harder +300,
// hardest +600; or, offline only, a range of ratings of the user's (#121).
enum class PuzzleDifficulty { Easiest, Easier, Normal, Harder, Hardest, Range };
[[nodiscard]] int difficultyOffset(PuzzleDifficulty difficulty);  // 0 for a range
// Lichess's word ("easiest" to "hardest"); "normal" for a range, which Lichess does not know.
[[nodiscard]] const char* difficultyKey(PuzzleDifficulty difficulty);

// A range's bounds: by 50 points from 400 ("and below") to 3000 ("and above").
constexpr int PUZZLE_RANGE_MIN  = 400;
constexpr int PUZZLE_RANGE_MAX  = 3000;
constexpr int PUZZLE_RANGE_STEP = 50;
// The ratings a range asks of the store: its open ends to the ends of the scale.
[[nodiscard]] std::pair<int, int> puzzleRangeRatings(int low, int high);
// A range as the page says it: "1400–1600", "≤ 400–600", "2800–3000+".
[[nodiscard]] std::string puzzleRangeText(int low, int high);
// A range typed in the command palette ("puzzles fork 1400-1600"), its bounds in order and kept within the scale;
// none when the text has none.
[[nodiscard]] std::optional<std::pair<int, int>> puzzleRangeIn(std::string_view text);

// The page's choice, kept from a launch to the next (choice.json in the profile's puzzles/ folder): the theme ("" every
// theme, a theme's key, "opening:<key>"), the difficulty, the range's bounds (kept while a level is chosen), and how
// they are solved.
// How they are solved (#128): "series", or a race's mode (raceModeKey()); a Timed race's clock (180 or 300 seconds),
// a Three errors race's (0 without one, 180 or 300). Where from: "offline", or "collection" and the collection's id.
struct PuzzleChoice {
    std::string theme;
    PuzzleDifficulty difficulty = PuzzleDifficulty::Normal;
    int low = 1400, high = 1600;
    std::string how                            = "series";
    int timed_seconds                          = 180;
    int three_seconds                          = 0;
    std::string from                           = "offline";
    std::string collection;
    // "Your puzzles" (#155): its period (statsPeriodKey()), by opening rather than by theme.
    std::string period                         = "30";
    bool by_opening                            = false;
    bool operator==(const PuzzleChoice&) const = default;
};
[[nodiscard]] PuzzleChoice readPuzzleChoice(const std::filesystem::path& folder);
bool writePuzzleChoice(const std::filesystem::path& folder, const PuzzleChoice& choice);

// A series on the Board page.
struct PuzzleRun {
    enum class Source { Offline, Online, Review, Collection, Woodpecker };
    enum class Phase { Asking, Reply, Checking, Right, Wrong, End };
    Source source = Source::Offline;
    std::string title;  // "Fork", "Puzzles to review"…
    std::string angle;  // Online: the theme of the batch it is of (OnlineBatch::angle)
    std::vector<study::Puzzle> puzzles;
    std::deque<std::size_t> queue;  // the puzzles still to ask, the one asked first
    std::size_t total = 0;          // asked in all, those asked again in a review counted once
    std::size_t done  = 0;          // answered
    Phase phase       = Phase::Asking;

    // The puzzle asked.
    std::size_t current = 0;  // its index in `puzzles`
    std::optional<PuzzlePlay> play;
    std::size_t step           = 0;      // the solution's next move
    // The ladder of hints of the move asked (#209), made for the solution's move `ladder_step` (none yet: npos); the
    // highest step climbed in this puzzle: 1–2 leave it solved but hard, without a rating gain, 3–4 make it missed.
    HintLadder ladder;
    std::size_t ladder_step    = static_cast<std::size_t>(-1);
    int hinted                 = 0;
    bool retry                 = false;  // played again after a wrong answer: not graded again
    bool shown                 = false;  // "I don't know", or the solution shown
    std::size_t solution_shown = 0;      // the solution's moves on the board, a move at a time
    bool again                 = false;  // a review's puzzle asked again in the series
    bool practice              = false;  // "Review them now": the missed puzzles again, nothing graded
    bool replay                = false;  // a puzzle of "Your puzzles" played again (#155): its end, the Training page
    std::string played;                  // the wrong move, in SAN
    chess::Move played_move{};
    std::chrono::steady_clock::time_point started, asked, answered, reply_at;
    double seconds = 0;
    // What the answer changed.
    double rating_before = 0, rating_after = 0;
    int64_t next_review = 0;      // a review's card: when it comes back (seconds since the epoch)
    bool next_again     = false;  // a review's card asked again in this series
    bool hovered        = false;  // the mouse on the answer: no going on by itself meanwhile

    // The first answer to each puzzle, in the order asked.
    struct Outcome {
        std::size_t puzzle = 0;
        bool win           = false;
        std::string played;      // the wrong move in SAN, "" for "I don't know"
        bool skipped   = false;  // a race's: passed (No mistakes), neither right nor wrong
        bool cut       = false;  // a race's: cut by the end of its time, not answered
        double seconds = 0;
    };
    std::vector<Outcome> outcomes;
    double rating_start = 0;  // the user's rating when the series began (offline)

    // The board before the series, given back after it.
    bool aside = false;
    bool flip  = false;
    int tab    = 0;

    // The end.
    double took      = 0;
    bool stopped     = false;
    int missed_shown = -1;  // the missed puzzle whose position the board shows

    // A race (#128): its rules and how it goes; none for a series. The user's rating stays as it is.
    std::optional<RaceState> race;
    std::string scope;          // the race's theme, as its records keep it ("" every theme)
    int user_rating = 0;        // when it began
    int hardest     = 0;        // the hardest puzzle solved
    std::optional<int> record;  // the best score of these rules and scope before it
    struct RaceEvent {
        int delta  = 0;  // the seconds it gave or took, 0 for none
        bool right = false;
        std::string text;
    };
    std::deque<RaceEvent> events;                  // the last ones, the newest first
    bool stop_asked = false;                       // Escape once: a second one stops it
    std::chrono::steady_clock::time_point ticked;  // the clock's last run

    // Exercises of collections (#128), each at the place of the puzzle that stands for it (its position, its name): the
    // exercise (an empty position where a puzzle stands), its collection and its place there. Empty for a run of
    // Lichess's puzzles alone. `collection`: the one it was started for ("" the day's review).
    std::string collection;
    std::string woodpecker;  // a Woodpecker set's id (#128): its cycle under way
    std::vector<Exercise> exercises;
    std::vector<std::pair<std::string, std::size_t>> places;
    [[nodiscard]] bool exerciseAt(std::size_t index) const {
        return index < exercises.size() && !exercises[index].fen.empty();
    }
    // An answer the engine judges: the position's search, then the answer's; what they said.
    std::string best_move;  // the position's best move, UCI
    int best_cp   = 0;      // its score, the solver's point of view
    int answer_cp = 0;      // the answer's, the same point of view
    bool judged   = false;  // both known
    bool admitted = false;
    std::string check_error;  // why it could not be judged (no engine)
};

}  // namespace fcg
