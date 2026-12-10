#pragma once

// Calculation (#211, mockup M27, Calc and Main; points 1, 18 and 19 of the batch's decisions), a module of its own
// (calculation.hpp holds what it computes and keeps): the Training page's part "Calculation", right after Puzzles (a
// kind of training of the page's, training_kind.hpp: where the exercises come from, how they are done, the last
// results), its card on the Today part; and an exercise on the Board page, whose column becomes the exercise's (a
// session of the Board's, board_session.hpp), in three steps:
//
// 1. the candidates: the moves the user would consider, typed in the program's move field, Enter after each, five at
//    most, as chips a click takes away; "My candidates are in · Ctrl+Enter";
// 2. the lines: for each candidate the whole line, both sides' moves (numbers or not), Tab to the next one, and a
//    verdict (mate, wins, equal, loses; ↑ ↓ in the field); a move that cannot be played is said in place, nothing
//    else; Shift held alone shows the position at the end of the line in focus while it is held (a tap: 2 s), the
//    board otherwise never moves; "Check · Ctrl+Enter". "A blind line" is one line typed from the start, without the
//    candidates; "the candidates only" stops after step 1;
// 3. the verdict: the analysis engine (one thread, about a second a position) judges in the background, its progress
//    shown, Esc back to the lines; the points and their parts, the candidates found, each line followed to its first
//    move that is not right with the engine's better line, the user's verdict against the engine's; each line's end
//    or the engine's line on the board on demand. The engine, the tree and the notes stay hidden until then.
//
// The ladder of hints (Alt+H) gives the moment and the idea during step 1 (and during a blind line), never the piece
// nor the move: finding them is the exercise; each step takes a point off the total. An exercise with less than half
// its points comes back in the day's review (ReviewKind::Calculation, after the played positions: a calculation is
// asked again as one, not as a puzzle's single move, and it takes minutes, not seconds). Each answer is a line of the
// profile's calculation/results.jsonl.
//
// What it needs of the program around it, it asks of its context (CalculationContext, app_context.hpp): App's, or a
// test's.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <chess.hpp>

#include "analysis.hpp"
#include "app_context.hpp"
#include "calculation.hpp"
#include "focus_words.hpp"
#include "hint_ladder.hpp"
#include "review_queue.hpp"
#include "training_kind.hpp"

namespace fcg {

// An exercise on the Board page.
struct CalcRun {
    // Candidates, Lines: the user's steps 1 and 2 (a blind line is Lines from the start); Checking: the engine at work;
    // Verdict: its report; End: the day's review of these exercises done.
    enum class Step { Candidates, Lines, Checking, Verdict, End };
    Step step = Step::Candidates;
    CalcExercise exercise;
    CalcMode mode = CalcMode::Lines;
    // The day's review: the cards after this one, those answered and solved.
    bool review = false;
    std::deque<CalcExercise> queue;
    int reviewed = 0, reviewed_solved = 0;
    // Step 1: the candidates; step 2: a line for each (one for a blind line), its text, what it reads, its verdict.
    std::vector<chess::Move> candidates;
    struct Line {
        std::array<char, 200> text{};
        std::string kept;    // the text as last typed, which Escape keeps
        bool given = false;  // set from outside the field (a script): the field, if it has the keys, lets them go
        TypedLine read;
        CalcVerdict verdict = CalcVerdict::None;
    };
    std::vector<Line> lines;
    int focused     = 0;      // the line in focus (or the last one that was)
    int focus_asked = -1;     // a line given the focus at the next frame
    int to_end      = -1;     // the line given the focus, its cursor put after its text once it has it
    bool typing     = false;  // one of the lines' fields has the keys
    double edited   = 0;      // when a line was last changed (ImGui's seconds)
    // The ladder of hints: the moment and the idea only.
    HintLadder ladder;
    bool ladder_made = false;
    // The board: a line shown instead of the exercise's position (the moves from it), and till when a tap of Shift
    // shows it; Shift held alone since `shift_at` (none: not held), another key pressed meanwhile.
    std::optional<std::vector<chess::Move>> shown;
    double shown_until   = 0;
    bool shown_by_button = false;
    double shift_at      = -1;
    bool shift_spoiled   = false;
    int verdict_line     = -1;  // the verdict's line shown on the board (-1: none), its end or the engine's
    bool verdict_engine  = false;
    // The engine: the analysis's, one thread; the searches made, by position; the one under way.
    Analyser engine;
    std::string engine_name;
    std::map<uint64_t, std::vector<CalcSearch>> searches;
    std::optional<CalcJudge::Query> asked;
    AnalysisPosition asked_position;
    std::size_t to_check = 0;  // the positions the verdict still waits for, as last counted
    std::string error;         // why it cannot judge (no engine, its failure)
    // The verdict.
    CalcReport report;
    std::chrono::steady_clock::time_point started, checked;
    double check_seconds = 0;  // from Check to the verdict
    // What the Board was.
    BoardTaken taken;
};

class CalculationPage final : public TrainingKind {
   public:
    explicit CalculationPage(CalculationContext& app);
    ~CalculationPage() override;
    CalculationPage(const CalculationPage&)            = delete;
    CalculationPage& operator=(const CalculationPage&) = delete;

    // Once a frame, whatever shows: the engine's searches, the next one asked, the verdict once they are in.
    void poll();

    // The Training page's part "Calculation" (TrainingKind) and its card on the Today part.
    [[nodiscard]] Part part() const override;
    void drawPart() override;
    void drawTodayCards(TodayCards& cards) override;
    void drawHomeLine() override;
    // Its entries of the command palette (Ctrl+K): the part, "A calculation exercise", "A blind line".
    void addCommands(const PaletteAdd& add, const std::string& training_view) override;
    // Its --focus words: calc-start, calc-blind, calc-fen=FEN[;UCI][;MODE] (an exercise of a position, the move that
    // led to it, how), calc-review, and during an exercise calc-script=TOKENS (';' between them: cand=SAN, in,
    // lineN=TEXT|VERDICT, check, show=N, hint, end=N, engine=N, back), each played in order.
    void addFocusWords(FocusWords& words, const std::string& word) override;

    // The day's review: the missed exercises due, after the played positions.
    [[nodiscard]] std::optional<ReviewKind> reviewKind() const override { return ReviewKind::Calculation; }
    [[nodiscard]] ReviewCount reviewCount() override;
    bool startReviewStep(std::size_t) override { return startReview(); }
    [[nodiscard]] std::string reviewNextLabel(std::size_t) override;
    [[nodiscard]] std::string dueWords(std::size_t n) const override;
    [[nodiscard]] const char* reviewOnlyLabel() const override;
    bool startReview();

    // An exercise holds the Board; it, while it does.
    [[nodiscard]] bool onBoard() const override { return run_ != nullptr; }
    [[nodiscard]] const CalcRun* session() const { return run_.get(); }

    // The Board's hooks while an exercise holds it (BoardSession).
    void sessionMove(chess::Move move) override { addCandidate(move); }
    void drawSessionPage() override { drawCalcPage(); }
    void sessionDropped() override { dropRun(); }
    void closeSession(bool back) override { closeRun(back); }
    [[nodiscard]] bool hidesAids() const override;
    [[nodiscard]] bool keptAside() const override { return run_ && run_->taken.aside; }
    [[nodiscard]] const char* guideTopic() const override;
    [[nodiscard]] bool hintOffered() const override;
    void sessionHint() override { hint(); }

    // An exercise started: from the part's choice (its source, `mode` else the choice's); of a position; false when
    // none started (a lock, no exercise, no engine: said in the part).
    bool start(std::optional<CalcMode> mode = std::nullopt);
    bool startExercise(CalcExercise exercise, CalcMode mode);
    // Its steps, as the keys and buttons do them (the tests too): a candidate (five at most, each once); one taken
    // away; the candidates in (step 2, or the check for the candidates alone); a line's text and verdict; the check;
    // back to the lines from the check; the ladder's next step; a line's end shown on the board, held or not, and the
    // exercise's position again.
    bool addCandidate(chess::Move move);
    void removeCandidate(std::size_t index);
    bool candidatesIn();
    void setLine(std::size_t index, const std::string& text, std::optional<CalcVerdict> verdict = std::nullopt);
    bool check();
    void backToLines();
    void hint();
    void showLineEnd(std::size_t index);
    void showExercise();
    // After the verdict: the next exercise (the next card in the day's review), or the end.
    void nextExercise();

    // What the part shows: its choice, the results kept, the cards.
    [[nodiscard]] const CalcChoice& choice();
    void setChoice(const CalcChoice& choice);
    [[nodiscard]] const std::vector<CalcResult>& results();
    [[nodiscard]] std::map<std::string, CalcCard>& cards();
    // Why the last exercise asked for did not start, as the part says it (empty when it started).
    [[nodiscard]] const std::string& startError() const { return start_error_; }
    // The answer as typed, as the judge reads it.
    [[nodiscard]] CalcAnswer answer() const;
    // The verdict made from searches given by hand (the tests): the report, the result kept, the card.
    void giveSearch(uint64_t key, std::vector<CalcSearch> lines);

   private:
    [[nodiscard]] std::filesystem::path folder() const { return app_.profileDir() / "calculation"; }
    // An exercise of the part's source: the next one, none when there is none (why in start_error_).
    [[nodiscard]] std::optional<CalcExercise> pickExercise(CalcSource source);
    void readLine(std::size_t index);  // a line's text read again
    void makeLadder();
    void searchNext();     // the next search the engine makes: the verdict's, else one ahead while the user types
    void finishVerdict();  // every search in: the report, kept
    void showBoard();      // the board at the exercise's position, or the line shown
    void closeRun(bool to_training);
    void dropRun();
    void playScript(const std::string& tokens);
    // The Board page during an exercise.
    void calcKeys();
    void shiftPreview();
    void drawCalcPage();
    void drawCalcBoard(float size);
    void drawColumn();
    void drawSteps();
    void drawCandidates();
    void drawLines();
    void drawChecking();
    void drawVerdict();
    void drawReviewEnd();
    void drawHint();
    // The Training page's part.
    void drawChoice(bool& enter);
    void drawResults();
    [[nodiscard]] std::string sourcesText();                     // where the exercises can come from now
    [[nodiscard]] std::string sourceProblem(CalcSource source);  // why a source gives nothing now; empty when it does

    CalculationContext& app_;
    std::unique_ptr<CalcRun> run_;
    std::optional<CalcChoice> choice_;
    std::optional<std::vector<CalcResult>> results_;
    std::optional<std::map<std::string, CalcCard>> cards_;
    std::string start_error_;
    uint64_t picks_ = 0;  // the exercises drawn, a seed each
};

}  // namespace fcg
