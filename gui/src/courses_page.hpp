#pragma once

// The courses (#130, mockup M27, Course), a module of its own (courses.hpp holds their data; study's course.hpp where
// a course stops and what an answer is worth): the Training page's part "Courses", right after Today (a kind of
// training of the page's, training_kind.hpp: the courses in progress, those shipped with RookStudio, the 18 endgame
// lessons, the user's annotated games), its card on the Today part; and an annotated game played forward on the Board
// page with its comments, stopping at the annotator's moments to ask "What would you play?" (a session of the Board's,
// board_session.hpp): any legal move is taken, no engine judges; the game's move, the annotator's comment and
// variations shown after; a hint (the author's, then the ladder's steps) costs a point a step; an optional clock; at
// the end the points and each answer, "Review" the missed ones. The missed questions come back in the day's review
// (ReviewKind::Courses, after the endgames). The progress is kept a file a game in the profile's folder "courses".
//
// The keys: a move played on the board, or typed; Alt+H a hint; after the answer Enter goes on, ← → through a
// variation played on the board; Escape stops, what is answered kept.
//
// What it needs of the program around it, it asks of its context (CoursesContext, app_context.hpp): App's, or a
// test's.

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <chess.hpp>

#include "app_context.hpp"
#include "courses.hpp"
#include "focus_words.hpp"
#include "hint_ladder.hpp"
#include "review_queue.hpp"
#include "training_kind.hpp"

namespace fcg {

// A course on the Board page: its games, the one studied, the question asked and its answer.
struct CourseRun {
    // Asking: the question; Answered: the answer judged, the game's move and the annotator's words shown; GameEnd: the
    // game's questions all asked, its points and each answer; End: the day's review of the courses done.
    enum class Phase { Asking, Answered, GameEnd, End };
    Phase phase = Phase::Asking;
    // The course: its key and name as the progress keeps them, its games (PGN), the one studied.
    std::string course, course_title;
    std::vector<std::string> games;
    std::vector<std::string> titles;  // a game's name in the course, when it has one of its own (a lesson's)
    std::size_t game_at = 0;
    CourseChoices choices;  // what its games begun now start with: where they stop, their clock
    std::optional<CourseGame> game;
    // The day's review: the cards left, (game's key, ply); and those answered, right or not.
    bool review = false;
    std::deque<std::pair<std::string, int>> cards;
    int reviewed = 0, reviewed_right = 0;
    // The question: the hints (the author's first, then the ladder of its move), its clock.
    bool author_hint = false;
    HintLadder ladder;
    std::chrono::steady_clock::time_point asked_at{};
    // The answer: the move played (none: the clock ran out), its verdict and points.
    std::optional<chess::Move> move;
    study::CourseVerdict verdict;
    int points = 0, max = 0, hints = 0;
    bool again = false;  // asked again: the first answer's points are kept
    // An annotator's variation played on the board after the answer (-1: none), and the game's move shown instead of
    // the user's.
    int variation   = -1;
    bool game_shown = false;
    // What the Board was.
    BoardTaken taken;
};

class CoursesPage final : public TrainingKind {
   public:
    explicit CoursesPage(CoursesContext& app);
    ~CoursesPage() override;
    CoursesPage(const CoursesPage&)            = delete;
    CoursesPage& operator=(const CoursesPage&) = delete;

    // Once a frame, whatever shows: the question's clock.
    void poll();

    // The Training page's part "Courses" (TrainingKind) and its card on the Today part.
    [[nodiscard]] Part part() const override;
    void drawPart() override;
    void drawTodayCards(TodayCards& cards) override;
    void drawTodayChoice(bool& enter) override;
    void drawHomeLine() override;
    // Its entries of the command palette (Ctrl+K): the part, "Study as a course" for the Board's game, the course in
    // progress resumed, each endgame lesson and shipped course; during a course, its gestures.
    void addCommands(const PaletteAdd& add, const std::string& training_view) override;
    // Its --focus words, tried where the Training page has them: course-file=FILE[@STOPS][,TOKENS] (stops: moments,
    // white, black, questions), course-shipped=ID, course-lesson=ENDGAME[,TOKENS], course-board; during a course
    // course-move=UCI, course-hint=N, course-next, course-again, course-variation=N, course-timeout, course-end and
    // course-script=TOKENS (UCI moves, next, again, hint, var0…var9, game, timeout, end, played in order).
    void addFocusWords(FocusWords& words, const std::string& word) override;

    // The day's review: the missed questions due (TrainingKind), after the endgames.
    [[nodiscard]] std::optional<ReviewKind> reviewKind() const override { return ReviewKind::Courses; }
    [[nodiscard]] ReviewCount reviewCount() override;
    bool startReviewStep(std::size_t) override { return startReview(); }
    [[nodiscard]] std::string reviewNextLabel(std::size_t) override;
    [[nodiscard]] std::string dueWords(std::size_t n) const override;
    bool startReview();

    // A course holds the Board; it, while it does.
    [[nodiscard]] bool onBoard() const override { return run_ != nullptr; }
    [[nodiscard]] const CourseRun* session() const { return run_.get(); }

    // The Board's hooks while a course holds it (BoardSession).
    void sessionMove(chess::Move move) override { answer(move); }
    void drawSessionPage() override { drawCoursePage(); }
    void sessionDropped() override { dropCourse(); }
    void closeSession(bool back) override { closeCourse(back); }
    [[nodiscard]] bool hidesAids() const override;
    [[nodiscard]] bool keptAside() const override { return run_ && run_->taken.aside; }
    [[nodiscard]] const char* guideTopic() const override;
    [[nodiscard]] bool hintOffered() const override;
    void sessionHint() override { hint(); }

    // A course started: the Board's game (with the author's questions only when it has some, proposed so); a game
    // of a database (`pgn`, `course` its key "db:…", `title` its name); a PGN file's games; one of the program's; an
    // endgame's lesson; a game in progress resumed where it stopped, or reviewed (its missed questions) once done.
    // False when nothing started (a lock, nothing to ask).
    bool studyBoardGame();
    bool studyGame(const std::string& pgn, const std::string& course, const std::string& title);
    bool studyFile(const std::string& path, std::optional<study::CourseStops> stops = std::nullopt);
    bool startShipped(const std::string& id);
    bool startLesson(const std::string& endgame);
    bool resume(const std::string& key);
    // An endgame's lesson as the Endgames part says it: "done", "2 of 7 questions", empty before it was begun.
    [[nodiscard]] std::string lessonState(const std::string& endgame);
    [[nodiscard]] bool hasLesson(const std::string& endgame) const;

    // The profile's courses, and the choices a course starts with.
    [[nodiscard]] CourseShelf& shelf();
    [[nodiscard]] const CourseChoices& choices();
    void setChoices(const CourseChoices& choices);

   private:
    [[nodiscard]] std::filesystem::path coursesFolder() const { return app_.profileDir() / "courses"; }
    // A course of these games started at `at` (the first not done when none is given).
    bool startCourse(std::string course, std::string title, std::vector<std::string> games,
                     std::vector<std::string> titles, std::optional<std::size_t> at,
                     std::optional<study::CourseStops> stops = std::nullopt);
    bool openGame(std::size_t at, bool review_missed);  // the course's game `at` on the Board
    void ask();                                         // the question asked now on the Board, or the game's end
    void answer(chess::Move move);
    void timeOut();
    void judge(std::optional<chess::Move> move);
    void hint();
    void next();             // on to the next question, or the game's end
    void askAgain();         // the same question again, the first answer kept
    void showAnswerBoard();  // the board after the answer: the user's move, the game's, or a variation's
    void playVariation(int variation);
    void nextCard();      // the day's review: the next card's question, or its end
    void reviewMissed();  // the game's missed questions asked again
    void nextGame();
    void save();
    void playScript(const std::string& tokens);  // a --focus word's gestures, in order
    void finish();                               // the game's end
    void closeCourse(bool to_training);
    void dropCourse();
    // The Board page during a course.
    void courseKeys();
    void drawCoursePage();
    void drawCourseBoard(float size);
    void drawCourseColumn();
    void drawReading(float width);
    void drawQuestion();
    void drawAnswer();
    void drawChoices(bool in_session);
    void drawGameEnd();
    void drawReviewEnd();
    // The Training page's part.
    void drawInProgress(bool& enter);
    void drawShippedCard(float width);
    void drawLessonsCard(float width);
    void drawOwnCard(float width);
    [[nodiscard]] std::string progressLine(const CourseProgress& p) const;
    [[nodiscard]] const CourseProgress* inProgress();  // the most recent game begun and not done

    CoursesContext& app_;
    std::unique_ptr<CourseShelf> shelf_;
    std::optional<CourseChoices> choices_;
    std::unique_ptr<CourseRun> run_;
    std::map<std::string, int> lesson_questions_;  // an endgame lesson's questions, counted once
    std::string part_error_;                       // why the last course asked for did not start
};

}  // namespace fcg
