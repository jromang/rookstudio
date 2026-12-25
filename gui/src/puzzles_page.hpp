#pragma once

// Puzzles (#80, mockup M12, board 1), a module of its own out of App (#107; puzzles.hpp is their data,
// lichess_puzzles.hpp their part of the network): Lichess's puzzle database kept offline (downloaded, or read from a
// file downloaded before; Update, Remove), a batch of the user's Lichess account online, its results sent back at its
// end; the user's puzzles (their RookStudio rating, their results by theme, the missed ones as cards of the day's
// review); the Training page's Puzzles part, its card and the choice of puzzles its Today part shows too (a kind of
// training of the page's, training_kind.hpp); a series on the Board page, whose column becomes the puzzle's (a session
// of the Board's, board_session.hpp); its palette commands and --focus words.
//
// What it needs of the program around it, it asks of its context (PuzzlesContext, app_context.hpp): App's, or a test's.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include <chess.hpp>

#include "analysis.hpp"
#include "app_context.hpp"
#include "focus_words.hpp"
#include "lichess_evals.hpp"
#include "lichess_puzzles.hpp"
#include "puzzle_dashboard.hpp"
#include "puzzles.hpp"
#include "repairs.hpp"
#include "review_queue.hpp"
#include "training_kind.hpp"

namespace fcg {

class PuzzlesPage final : public TrainingKind {
   public:
    // A series' puzzles, offline.
    static constexpr std::size_t PUZZLE_SERIES = 20;

    explicit PuzzlesPage(PuzzlesContext& app);
    ~PuzzlesPage() override;
    PuzzlesPage(const PuzzlesPage&)            = delete;
    PuzzlesPage& operator=(const PuzzlesPage&) = delete;

    // Once a frame, whatever shows: a preparation's end, Update's answer, the online batch's requests.
    void poll();
    // The Training page's Puzzles part (TrainingKind): the choice, the database's card once it is there, the results
    // by theme; its card on the Today part (the database, the user's rating).
    [[nodiscard]] Part part() const override;
    void drawPart() override;
    void drawTodayCards(TodayCards& cards) override;
    // The choice of puzzles (offline or online, the theme, the difficulty, what starts), on both parts of the Training
    // page; `enter`: Enter starts them, taken (false) when it did.
    void drawChooser(bool& enter);
    void drawTodayChoice(bool& enter) override { drawChooser(enter); }
    // The Home page's "In progress", while a series runs: where it is, Back to the series.
    void drawHomeLine() override;
    // Its entries of the command palette (Ctrl+K): the Puzzles part (in the view `training_view`), each theme's puzzles
    // once the database is there, its download, Update and Remove, the puzzles online.
    void addCommands(const PaletteAdd& add, const std::string& training_view) override;
    // Its --focus words, tried where the Training page has them (training_page.cpp): puzzles-online,
    // puzzles-file=FILE, puzzles-series[=THEME]. `word` is the word `words` was made with.
    void addFocusWords(FocusWords& words, const std::string& word) override;

    // A series of a theme (the Endgames part's mates): of the database on the disk, else of the account's batch when
    // the account allows it; false when there are neither (offline chosen, nothing started).
    bool startTheme(const std::string& theme);
    // The ladder of hints of the move asked (#209): its next step, as Alt+H gives it; none in a race, nor outside the
    // question.
    void puzzleHint();

    // The day's review: the missed puzzles due today and after; their series, the longest overdue first (false when
    // none is due); their share of "Review all" (TrainingKind): one step, "Next: 4 missed puzzles", "Only the puzzles".
    [[nodiscard]] ReviewCount reviewCount() override;
    bool startReview();
    [[nodiscard]] std::optional<ReviewKind> reviewKind() const override { return ReviewKind::Puzzles; }
    bool startReviewStep(std::size_t) override { return startReview(); }
    [[nodiscard]] std::string reviewNextLabel(std::size_t) override;
    [[nodiscard]] std::string dueWords(std::size_t n) const override;
    [[nodiscard]] const char* reviewOnlyLabel() const override;
    // Lichess's puzzle database read from `source` (an http(s) address, else a file of the disk) into the store.
    void startOffline(std::string source);
    // A race (#128) of the offline puzzles of the theme chosen, with these rules; false when none can start (no
    // database, the Board held, no puzzle of the theme).
    bool beginRace(RaceRules rules);
    // The rules the page's choice makes (its race's mode and clock), Timed's for a series.
    [[nodiscard]] RaceRules chosenRules() const;

    // The user's collections (#128), read from the profile once, by name; one by its id (null when none); one kept
    // after a change; one removed, and given back (Ctrl+Z).
    [[nodiscard]] std::vector<Collection>& collections();
    [[nodiscard]] Collection* collection(const std::string& id);
    void saveCollection(const Collection& collection);
    void dropCollection(const std::string& id);
    void restoreCollection(Collection collection);
    [[nodiscard]] std::filesystem::path collectionsFolder() const { return puzzlesFolder() / "collections"; }
    // Solving one, as the page's How says: a series of 20 from where it stopped, or a race (its exercises mixed, those
    // the engine judges left out when a clock runs). False when none can start. `only`, when given, its exercises
    // asked (their places, in order): those missed in their games (#212), say.
    bool startCollection(const std::string& id, const std::vector<std::size_t>* only = nullptr);
    // The collection chosen on the Puzzles part ("Where from": a collection), and choosing one there.
    void chooseCollection(const std::string& id);

    // The Woodpecker sets (#128), read from the profile once, the most recent first; one by its id; one kept, removed,
    // given back; started again (a new cycle 1, the cycles before kept as they were). The set under way: the most
    // recent one not done.
    [[nodiscard]] std::vector<WoodpeckerSet>& woodpeckerSets();
    [[nodiscard]] WoodpeckerSet* woodpeckerSet(const std::string& id);
    [[nodiscard]] WoodpeckerSet* currentWoodpecker();
    void saveWoodpecker(const WoodpeckerSet& set);
    void dropWoodpecker(const std::string& id);
    void restoreWoodpecker(WoodpeckerSet set);
    void restartWoodpecker(const std::string& id);
    [[nodiscard]] std::filesystem::path woodpeckerFolder() const { return puzzlesFolder() / "woodpecker"; }
    // Its cycle on the Board: the one under way where it stopped, else the next one. False when none can start.
    bool startWoodpecker(const std::string& id);

    // What the other parts of the Training page show of them: the database on the disk (its state, its store, null
    // when there is none), the user's rating, their puzzles.
    [[nodiscard]] OfflinePuzzles::State storeState() const { return offline_puzzles_->state(); }
    [[nodiscard]] std::shared_ptr<const study::PuzzleStore> store() const { return offline_puzzles_->store(); }
    [[nodiscard]] PuzzleRating puzzleRating();  // the user's, or where it would start
    [[nodiscard]] PuzzleRecord& puzzleRecord();
    // "Your puzzles", the part's last card (#155); what it asked for, done here (a theme chosen, a puzzle played again
    // or opened on the Board, the day's review): as a click on it does (the tests).
    [[nodiscard]] PuzzleDashboard& dashboard() noexcept { return dashboard_; }
    void dashboardAsked(const PuzzleDashboard::Asked& asked);
    // A range chosen offline (#121): how many of its puzzles of the theme chosen were never seen; none while they are
    // counted, or when no range is chosen or the database is not there.
    [[nodiscard]] std::optional<std::size_t> rangeLeft();
    [[nodiscard]] bool puzzleScopes() const;  // the token may read and write puzzles
    // Why the last request of the batch online gave nothing (empty when it went through), as the Puzzles part says it.
    [[nodiscard]] const std::string& onlineError() const { return online_error_; }
    // The same as a notice, in place of its line (#146): a token refused with Link Lichess again… (the answers kept go
    // by themselves once the account is linked again), a permission Lichess says the token lacks with the button that
    // asks for it, an outage, Lichess in trouble or its pause with Try again (the answers sent again, else the batch
    // asked again), the pause counted down; none while nothing failed. A fix of it carried out: Try again the module's
    // own (queued through the host's pause), the others the program's.
    [[nodiscard]] std::optional<Notice> onlineNotice() const;
    void repair(const Fix& fix);

    // A series holds the Board; it, while it does.
    [[nodiscard]] bool onBoard() const override { return puzzle_ != nullptr; }
    [[nodiscard]] const PuzzleRun* series() const { return puzzle_.get(); }

    // The Board's hooks while a series holds it (BoardSession).
    void sessionMove(chess::Move move) override { puzzleAnswer(move); }
    void drawSessionPage() override { drawPuzzlePage(); }
    void sessionDropped() override { dropPuzzles(); }
    void closeSession(bool back) override { closePuzzles(back); }
    [[nodiscard]] bool hidesAids() const override;
    [[nodiscard]] bool keptAside() const override { return puzzle_ && puzzle_->aside; }
    [[nodiscard]] const char* guideTopic() const override;
    [[nodiscard]] bool hintOffered() const override {
        return puzzle_ && puzzle_->phase == PuzzleRun::Phase::Asking && puzzle_->play &&
               (!puzzle_->race || puzzle_->practice);
    }
    void sessionHint() override { puzzleHint(); }

   private:
    [[nodiscard]] std::filesystem::path puzzlesFolder() const { return app_.profileDir() / "puzzles"; }
    // A run's question at `index`: a puzzle's, or an exercise's.
    [[nodiscard]] std::optional<PuzzlePlay> playOf(const PuzzleRun& run, std::size_t index) const;
    // An exercise answered: its collection's results, its card of the day's review when asked for (no rating).
    void recordExercise(bool win);
    // An answer the engine judges (#128): the position's search, then the answer's; its verdict.
    void startChecking();
    void pollChecking();
    void exerciseJudged();
    [[nodiscard]] bool fromCollection() const { return !puzzles_online_ && from_collection_; }
    [[nodiscard]] std::optional<int> lichessPuzzleRating() const;  // the linked account's, when known
    [[nodiscard]] std::string puzzleLock() const;                  // why a series cannot start, empty when it can
    // A series.
    void startPuzzles();  // of the page's choice
    // The page's choice (theme, difficulty, range), read from the profile once; saved when it changed (not by a run
    // for screenshots).
    void loadChoice();
    void saveChoice();
    [[nodiscard]] PuzzleChoice choice() const;
    // A range (#121): its slider (the puzzles of the theme by rating behind it, the user's rating marked) and the line
    // that says how many puzzles it holds that the user never saw, that count (none while the puzzles are counted).
    std::optional<std::size_t> drawRange(bool& enter, const study::PuzzleStore& store, int list);
    [[nodiscard]] std::optional<std::size_t> rangeLeftOf(const study::PuzzleStore& store, int list);
    [[nodiscard]] const std::vector<uint32_t>* countsOf(int list);                       // null while counted
    [[nodiscard]] std::optional<int> chosenList(const study::PuzzleStore& store) const;  // -1 every puzzle
    void startPuzzleRun(std::unique_ptr<PuzzleRun> run);
    void askPuzzle();  // the next puzzle of the queue, the opponent's move played
    void showPuzzlePosition(std::size_t index,
                            std::size_t played);  // the board at the question, `played` solution moves after
    void puzzleAnswer(chess::Move move);
    void puzzleGrade(bool win);  // the first answer to the puzzle asked, kept
    void syncLadder();           // the ladder of the move asked, made when that move changed
    void puzzleDontKnow();
    void puzzleRetry();
    void puzzleSolutionStep();  // the solution, a move at a time
    void puzzleNext();
    void finishPuzzles(bool stopped);
    void endOfQueue();  // no puzzle left to ask: the series' end, or the race's
    // A race (#128).
    [[nodiscard]] std::unique_ptr<PuzzleRun> makeRace(RaceRules rules);  // its puzzles picked; null when none
    void raceAgain();                                                    // Another: the same rules, the board kept
    void raceAnswered(bool win);  // the puzzle's answer counted, then the next one or the end
    void raceGrade(bool win);
    void raceSkipPuzzle();  // No mistakes' one skip
    void raceTimeUp();      // the puzzle asked cut, the race over
    void stopRace();
    void raceFinish();                                     // over: the end shown, the result kept with the records
    void showOutcome(std::size_t puzzle);                  // at the end, a puzzle's position and its solution's arrow
    [[nodiscard]] std::vector<RaceResult>& raceResults();  // read from the profile once
    void drawRaceChoice(bool& enter, const OfflinePuzzles::State& state, const std::string& lock);
    void drawRaceClock();  // a race's clock chosen: Timed's 3 or 5 minutes, Three errors' none, 3 or 5
    void drawCollectionChoice(bool& enter, const std::string& lock);
    // Woodpecker (#128): the set under way and its cycle, or a new set made; its column on the Board; a cycle's end.
    void drawWoodpeckerChoice(bool& enter, const OfflinePuzzles::State& state, const std::string& lock);
    void drawNewWoodpecker(bool& enter, const std::string& lock);
    std::optional<std::string> createWoodpecker();  // the new set's id
    void woodpeckerGrade(bool win);
    void drawWoodpeckerColumn();
    void drawWoodpeckerEnd();
    void drawRaceColumn();
    void drawRaceEnd();
    void drawMissedPuzzles(const std::vector<const PuzzleRun::Outcome*>& missed);
    void reviewMissedPuzzles();  // "Review the 4 now": the puzzles missed in a series of their own
    void closePuzzles(bool to_training);
    void dropPuzzles();  // another game came on the board: the series left where it is
    // The Board page during a series.
    void puzzleKeys();
    void drawPuzzlePage();
    void drawPuzzleBoard(float size);
    void drawPuzzleColumn();
    void drawPuzzleEnd();
    // The Training page.
    void drawPuzzleStoreCard();
    void drawOnlinePuzzles(bool& enter);
    void replayPuzzle(const study::Puzzle& puzzle);
    void analysePuzzle(const study::Puzzle& puzzle);
    // Online (lichess_puzzles.hpp): the batches kept in the profile, a theme each (#257), their requests one at a time.
    lichess::OnlineBatches& onlineBatches();  // read from the profile once
    void saveOnlineBatches();
    void askPuzzleScopes();
    [[nodiscard]] std::string onlineAngle() const;  // the theme chosen, as Lichess's API names it
    void askOnlineBatch();                          // of the theme and the difficulty chosen
    void sendAnswers(const std::string& angle);     // the ones given so far, before the batch's end
    void sendNextAnswers();                         // the first batch whose answers go
    void leaveBatch(const std::string& angle);
    void askAgain(Retry what);  // its own Try again: the answers sent again, else a batch asked
    void drawOnlineBatch(lichess::OnlineBatch& batch, const std::string& lock);
    void drawOnlineProblem();

    PuzzlesContext& app_;
    OwnRetries retries_;
    // Lichess's database offline, in the profile.
    std::unique_ptr<OfflinePuzzles> offline_puzzles_;
    PuzzleDashboard dashboard_;          // "Your puzzles", the part's last card (#155)
    std::string offline_puzzles_error_;  // why the last preparation stopped
    NetFailure offline_puzzles_failure_;  // the download's or the file's failure it says (#141), the file beside it
    std::string offline_puzzles_note_;   // what Update found
    bool offline_puzzles_remove_ = false;
    std::future<EvalsSize> offline_puzzles_update_;
    std::chrono::steady_clock::time_point offline_puzzles_since_{};
    uint64_t offline_puzzles_from_ = 0;
    // The user's puzzles: their rating, their results, the puzzles missed (in the profile's puzzles/ folder).
    std::optional<PuzzleRecord> puzzle_record_;
    // The page's choice: offline or online, the theme ("" every theme, else a theme's key or "opening:<key>"), the
    // difficulty.
    bool puzzles_online_ = false;
    std::string puzzles_theme_;
    PuzzleDifficulty puzzles_difficulty_ = PuzzleDifficulty::Normal;
    int puzzles_low_ = 1400, puzzles_high_ = 1600;  // the range's bounds, kept while a level is chosen
    bool choice_loaded_ = false;
    PuzzleChoice choice_saved_;
    // How they are solved (#128): "series", or a race's mode; the races' clocks.
    std::string how_   = "series";
    int timed_seconds_ = 180;
    int three_seconds_ = 0;
    std::optional<std::vector<RaceResult>> race_results_;
    // The collections (#128), where from (a collection, its id), the engine that judges answers without a solution.
    std::optional<std::vector<Collection>> collections_;
    bool from_collection_ = false;
    std::string collection_;
    Analyser judge_;
    std::string judge_engine_;
    int judge_stage_ = 0;  // 1 the position searched, 2 the answer
    // The Woodpecker sets, and a new one being made: of the database (its themes, its ratings, its size) or of the
    // collection chosen (its first N exercises, 0 all), its name.
    std::optional<std::vector<WoodpeckerSet>> woodpecker_sets_;
    bool woodpecker_new_ = false;
    std::vector<std::string> woodpecker_themes_;
    int woodpecker_low_ = 0, woodpecker_high_ = 0;  // 0: the user's rating less 200, plus 100
    std::size_t woodpecker_size_  = WOODPECKER_SIZE;
    std::size_t woodpecker_first_ = 0;
    std::array<char, 64> woodpecker_name_{};
    // The range's slider: the bound typed (1 low, 2 high, 0 none) and its text; the puzzles by rating of each list
    // (-1 every puzzle) of the store they were counted in, counted off the frame.
    int range_typing_      = 0;
    bool range_typing_new_ = false;  // focus given to its field
    std::array<char, 8> range_text_{};
    const study::PuzzleStore* counts_store_ = nullptr;
    std::map<int, std::vector<uint32_t>> rating_counts_;
    std::map<int, std::future<std::vector<uint32_t>>> rating_counting_;
    // The puzzles of the range never seen, counted one by one when they are few: for (list, low, high, seen).
    std::tuple<int, int, int, std::size_t> left_key_{-2, 0, 0, 0};
    std::size_t left_count_              = 0;
    bool puzzles_themes_open_            = false;  // the list of every theme and opening
    std::array<char, 48> puzzles_filter_{};
    // A series on the Board page.
    std::unique_ptr<PuzzleRun> puzzle_;
    // Online: the batches, their requests, why the last one gave nothing.
    lichess::OnlineBatches online_batches_;
    bool online_batches_loaded_ = false;
    std::future<lichess::Answer<lichess::PuzzleBatch>> online_ask_;
    std::future<lichess::Answer<lichess::PuzzleSolved>> online_send_;
    std::string online_asked_, online_asked_level_;         // the theme and the difficulty of the batch being asked
    std::string online_sent_;                               // the theme whose answers are being sent
    std::size_t online_sent_count_ = 0;                     // how many
    std::string online_error_;                              // why the last request gave nothing
    std::string online_error_of_;                           // the batch whose answers it is about; empty: a batch asked
    std::string online_leaving_;                            // the batch whose ✕ was clicked: asked first
    lichess::Failure online_failure_;                       // the failure it says (none: nothing Lichess refused)
    std::string online_refused_token_;  // the token Lichess refused: once another is linked, the answers go with it
    std::chrono::steady_clock::time_point online_retry_{};  // a send that failed tried again then
    bool online_start_after_ = false;                       // the batch, once it comes, starts a series
    // The last 30 days on Lichess, by theme (puzzle:read): asked once a session, when the online choice shows.
    std::future<lichess::Answer<lichess::PuzzleDashboard>> online_dashboard_job_;
    std::optional<lichess::PuzzleDashboard> online_dashboard_;
    bool online_dashboard_asked_ = false;
};

}  // namespace fcg
