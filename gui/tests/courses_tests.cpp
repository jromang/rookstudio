// The courses (#130, mockup M27, Course): a game's progress kept and read back, a game played as a course from one
// question to the next (its answers kept, the first one only; a missed question made a card; the hints' points; the
// choices changed; a review of the missed ones), the shelf of the profile's games and its cards due; the courses
// shipped with the program, read from the embedded files (every game reads; the 18 endgame lessons in the
// catalogue's order, three games each). And the module itself, without App: a context of the test's own answers what
// it asks of the program (a Board taken that keeps the game it is given, a Training page that only remembers what it
// was told), a course studied from a file, stopped, resumed where it stopped, its missed question reviewed in the
// day's review, a game without a question, an endgame's lesson.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <chess.hpp>
#include <study/course.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>

#include "app_context.hpp"
#include "courses.hpp"
#include "courses_page.hpp"
#include "databases.hpp"
#include "endgames.hpp"
#include "focus_words.hpp"
#include "jobs.hpp"
#include "noon_clock.hpp"
#include "review_queue.hpp"
#include "test_support.hpp"
#include "training.hpp"

using namespace fcg;
using namespace fcg::test;
namespace fs = std::filesystem;

namespace {

// The Opera game, Paris 1858 (public domain), with notes of our own: its moments 7.Qb3, 9...b5, 10.Nxb5 (two
// variations, one marked ?), 13.Rxd7 (an author's question worth 3) and 16.Qb8+.
constexpr const char* OPERA =
    "[Event \"Paris\"]\n[Site \"Paris\"]\n[Date \"1858.??.??\"]\n[Round \"?\"]\n[White \"Morphy, Paul\"]\n"
    "[Black \"Allies\"]\n[Result \"1-0\"]\n[Annotator \"RookStudio\"]\n\n"
    "1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 7. Qb3 {Two threats at once: f7 and b7.} "
    "7... Qe7 8. Nc3 c6 9. Bg5 b5 $2 {Black wants to drive the bishop away.} 10. Nxb5 $1 {The knight is given to "
    "open the lines.} (10. Bxf6 Qxf6 11. Nxb5 {wins too.}) (10. Bd5 $2 {loses the bishop.}) 10... cxb5 11. Bxb5+ "
    "Nbd7 12. O-O-O Rd8 13. Rxd7 $1 {[%rs question 3 \"The rook takes first.\"]} 13... Rxd7 14. Rd1 Qe6 15. Bxd7+ "
    "Nxd7 16. Qb8+ $3 {The queen is given for the mate.} 16... Nxb8 17. Rd8# 1-0\n";
// A game without a word of an annotator's.
constexpr const char* BARE =
    "[Event \"Club\"]\n[White \"Tester, Sam\"]\n[Black \"Partner, Alex\"]\n[Result \"*\"]\n\n"
    "1. d4 d5 2. c4 e6 3. Nc3 Nf6 *\n";

chess::Move moveAt(const GameTree& tree, int ply, const char* uci) {
    return chess::uci::uciToMove(boardAt(tree.main, false, ply), uci);
}

// What the module asks of App, answered by the test: the profile of a scratch folder, a Board taken that keeps the
// game the module replays on it, a Training page and a day's review that only remember what they were told.
class FakeApp final : public CoursesContext {
   public:
    explicit FakeApp(const fs::path& profile) : profile_(profile), shelf_(jobs_, profile) {}

    // The program.
    int frame() const override { return 0; }
    double seconds() const override { return 100; }
    bool shortcutPressed(int) const override { return false; }
    bool scripted() const override { return false; }
    fs::path profileDir() const override { return profile_; }
    DatabaseShelf& shelf() override { return shelf_; }
    void toast(const std::string& text) override { toasts.push_back(text); }
    JobGroup& jobs() override { return jobs_; }
    int64_t now() const override { return clock_.now() + later; }  // noon: far from the training day's end

    // The Board taken by a session, and a game replayed on it.
    std::string sessionLock() const override { return live_game ? "Locked" : ""; }
    BoardTaken takeBoard(const std::string& title, bool) override {
        ++taken;
        board_title = title;
        game        = ReplayGame{};
        ply         = 0;
        return BoardTaken{true, false, 0};
    }
    void giveBoardBack(const BoardTaken&, bool to_training) override { given_back.push_back(to_training); }
    void leaveBoard(const BoardTaken&) override { ++left; }
    void showSession() override {}
    const ReplayGame& sessionGame() const override { return game; }
    int sessionPly() const override { return ply; }
    void showSessionGame(ReplayGame g) override {
        game = std::move(g);
        ply  = static_cast<int>(game.moves.size());
    }
    void playSessionMove(chess::Move move) override { ply = playOnGame(game, false, ply, move); }
    void setFlip(bool f) override { flip = f; }
    void dropPick() override {}
    void dropTypedMove() override {}
    void beginSessionPage() override {}
    void drawBoardMessage() override {}
    void drawSessionBoard(float, const BoardDecor&, bool) override {}
    void drawMoveField() override {}
    void moveKeys() override {}
    void drawBoardTabs() override {}
    void drawFairPlayBanner() override {}
    void analyse(bool) override {}
    bool analysisKey() override { return false; }
    void replaySessionGame(ReplayGame g, int at, bool) override {
        game = std::move(g);
        ply  = at;
    }
    void showSessionPly(int at) override { ply = at; }

    // The Training page and its day's review.
    const TrainingSettings& trainingSettings() override { return settings_; }
    void setTrainingSettings(const TrainingSettings& s) override { settings_ = s; }
    void showTrainingPage(TrainingPart part) override { training_part = part; }
    bool trainingShown() const override { return training_part.has_value(); }
    void setEnterStartsPuzzles(bool) override {}
    void reviewOnly(ReviewKind) override {}
    bool reviewRunning() const override { return false; }
    bool nextReview() override { return false; }
    void stopReview() override {}
    void drawReviewNext(bool) override {}
    bool liveGameOn() const override { return live_game; }

    // What a course is studied from.
    bool boardTree(GameTree& tree, std::string& title, bool& chess960) const override {
        if (!board) return false;
        tree     = *board;
        title    = "The Board's game";
        chess960 = false;
        return true;
    }
    void chooseCourseFile(std::function<void(const std::string&)>) override {}
    void showDatabasesPage() override {}

    std::vector<std::string> toasts;
    std::vector<bool> given_back;
    int taken = 0, left = 0;
    std::string board_title;
    ReplayGame game;
    int ply   = 0;
    bool flip = false, live_game = false;
    std::optional<TrainingPart> training_part;
    std::optional<GameTree> board;
    int64_t later = 0;

   private:
    fs::path profile_;
    JobGroup jobs_;
    fcg::test::NoonClock clock_;
    DatabaseShelf shelf_;
    TrainingSettings settings_;
};

void word(CoursesPage& page, const std::string& w) {
    FocusWords words(w);
    page.addFocusWords(words, w);
    REQUIRE_MESSAGE(words.applied(), w);
}

GameTree operaTree() {
    auto read = study::readPgnGame(OPERA);
    REQUIRE(read.tree);
    return *read.tree;
}

}  // namespace

TEST_CASE("courses: a game's progress written and read back") {
    ScratchDir dir("courses");
    CourseProgress p;
    p.key          = "0123456789abcdef";
    p.course       = "shipped:capablanca-chess-fundamentals";
    p.course_title = "Capablanca";
    p.game         = 3;
    p.games        = 19;
    p.title        = "Capablanca, J. R. – Blanco, R., Havana 1913";
    p.pgn          = OPERA;
    p.stops        = study::CourseStops::White;
    p.clock_s      = 120;
    p.questions    = 17;
    p.next         = 2;
    p.answers[0]   = CourseAnswer{"e2e4", 2, 2, 0, 1000};
    p.answers[2]   = CourseAnswer{"", 0, 2, 1, 1100};
    p.cards[2]     = missedCourseCard(1100, trainingScheduler());
    p.started      = 1000;
    p.updated      = 1100;
    REQUIRE(writeCourseProgress(dir.path(), p));
    const auto back = readCourseProgress(dir / (p.key + ".json"));
    REQUIRE(back);
    CHECK(*back == p);
    CHECK(back->points() == 2);
    CHECK(back->maxPoints() == 4);
    CHECK(back->missed() == std::vector<int>{2});
    CHECK_FALSE(back->done());
    // A file without its game is none.
    std::ofstream(dir / "broken.json") << "{\"key\": \"x\"}";
    CHECK_FALSE(readCourseProgress(dir / "broken.json"));
    // The choices.
    CHECK(readCourseChoices(dir.path()) == CourseChoices{});
    writeCourseChoices(dir.path(), CourseChoices{study::CourseStops::Questions, 120});
    CHECK(readCourseChoices(dir.path()) == CourseChoices{study::CourseStops::Questions, 120});
}

TEST_CASE("courses: a game played from one question to the next, its answers kept") {
    const auto scheduler = trainingScheduler();
    auto game            = openCourseGame(OPERA, std::nullopt, CourseChoices{});
    REQUIRE(game);
    const auto tree = operaTree();
    CHECK(game->progress().key == study::courseGameKey(tree));
    CHECK(game->progress().title == "Morphy, Paul – Allies, Paris 1858");
    CHECK(game->progress().questions == 5);
    REQUIRE(game->current());
    CHECK(game->current()->ply == 12);
    CHECK(game->readFrom() == 0);
    CHECK(game->questionNumber() == 1);
    // 7.Qb3: the game's move.
    auto v = game->answer(moveAt(tree, 12, "f3b3"), 0, 1000, scheduler);
    CHECK(v.game_move);
    CHECK(game->lastPoints() == 2);
    REQUIRE(game->next());
    // 9...b5: another move, nothing the annotator says, missed: a card of the day's review.
    CHECK(game->current()->ply == 17);
    CHECK(game->readFrom() == 12);  // 7.Qb3 and its comment read again
    v = game->answer(moveAt(tree, 17, "h7h6"), 0, 1010, scheduler);
    CHECK(game->lastPoints() == 0);
    CHECK(game->progress().cards.contains(17));
    // Asked again: the first answer is the one kept.
    (void)game->answer(moveAt(tree, 17, "b7b5"), 0, 1020, scheduler);
    CHECK(game->progress().answers.at(17).points == 0);
    REQUIRE(game->next());
    // 10.Nxb5 after two hint steps: 2 less 2; the variation's 10.Bxf6 would have been worth 1 less 2, none.
    CHECK(game->current()->ply == 18);
    (void)game->answer(moveAt(tree, 18, "c3b5"), 1, 1030, scheduler);
    CHECK(game->lastPoints() == 1);
    CHECK(game->progress().answers.at(18).hints == 1);
    CHECK_FALSE(game->progress().cards.contains(18));
    CHECK(game->progress().next == 3);
    CHECK(game->progress().points() == 3);
    CHECK(game->progress().maxPoints() == 6);

    // Resumed: where it stopped, 13.Rxd7, the author's question worth 3.
    auto resumed = openCourseGame(OPERA, game->progress(), CourseChoices{study::CourseStops::Black, 0});
    REQUIRE(resumed);
    CHECK(resumed->progress().stops == study::CourseStops::Moments);  // the game's own choices
    REQUIRE(resumed->current());
    CHECK(resumed->current()->ply == 24);
    CHECK(resumed->current()->authored);
    CHECK(resumed->current()->question.points == 3);
    CHECK(resumed->readFrom() == 18);
    // The clock out: nothing played, missed.
    (void)resumed->answer(std::nullopt, 0, 1040, scheduler);
    CHECK(resumed->progress().answers.at(24).move.empty());
    CHECK(resumed->progress().answers.at(24).max == 3);
    CHECK(resumed->progress().cards.contains(24));
    REQUIRE(resumed->next());
    (void)resumed->answer(moveAt(tree, 30, "b3b8"), 0, 1050, scheduler);
    CHECK_FALSE(resumed->next());
    CHECK(resumed->finished());
    CHECK(resumed->progress().done());
    CHECK(resumed->progress().missed() == std::vector<int>{17, 24});

    // The missed ones reviewed: the progress's points unchanged, their cards graded.
    auto review = openCourseGame(OPERA, resumed->progress(), CourseChoices{});
    REQUIRE(review);
    CHECK(review->finished());
    review->reviewOnly(review->progress().missed());
    REQUIRE(review->current());
    CHECK(review->current()->ply == 17);
    CHECK(review->questionCount() == 2);
    const auto due_before = review->progress().cards.at(17).card.due;
    (void)review->answer(moveAt(tree, 17, "b7b5"), 0, 2000, scheduler);
    CHECK(review->lastPoints() == 2);
    CHECK(review->progress().answers.at(17).points == 0);
    CHECK(review->progress().cards.at(17).card.due > due_before);
    REQUIRE(review->next());
    CHECK(review->current()->ply == 24);
    CHECK_FALSE(review->next());
}

TEST_CASE("courses: the choices changed, the questions made again") {
    const auto scheduler = trainingScheduler();
    auto game            = openCourseGame(OPERA, std::nullopt, CourseChoices{study::CourseStops::Questions, 0});
    REQUIRE(game);
    CHECK(game->progress().questions == 1);
    CHECK(game->current()->ply == 24);
    // The author's clock, else the course's.
    CHECK(game->seconds() == 0);
    game->setChoices(study::CourseStops::White, COURSE_CLOCK_S);
    CHECK(game->progress().questions == 17);
    CHECK(game->current()->ply == 24);  // from the question asked: the White moves after it
    CHECK(game->seconds() == COURSE_CLOCK_S);
    (void)game->answer(moveAt(operaTree(), 24, "d1d7"), 0, 1000, scheduler);
    // Changed again from the end: from the start, what is not answered.
    while (game->next()) {
    }
    game->setChoices(study::CourseStops::Black, 0);
    REQUIRE(game->current());
    CHECK(game->current()->ply == 1);
    // A game without an annotator's word has no question at its moments.
    auto bare = openCourseGame(BARE, std::nullopt, CourseChoices{});
    REQUIRE(bare);
    CHECK(bare->progress().questions == 0);
    CHECK(bare->finished());
    CHECK_FALSE(openCourseGame("not a game", std::nullopt, CourseChoices{}));
}

TEST_CASE("courses: the shelf of the profile's games and the cards due") {
    ScratchDir dir("courses_shelf");
    const auto scheduler = trainingScheduler();
    auto game            = openCourseGame(OPERA, std::nullopt, CourseChoices{});
    REQUIRE(game);
    (void)game->answer(moveAt(operaTree(), 12, "a2a3"), 0, 10000, scheduler);
    {
        CourseShelf shelf(dir.path());
        CHECK(shelf.all().empty());
        CHECK(shelf.put(game->progress()));
        CHECK(shelf.dueCount(10000 + study::fsrs::DAY) == 1);
        CHECK(shelf.dueCount(10000) == 0);  // FSRS's ten minutes first
    }
    CourseShelf again(dir.path());
    REQUIRE(again.find(game->progress().key));
    CHECK(again.recent().size() == 1);
    const auto due = again.dueCards(10000 + 3600);
    REQUIRE(due.size() == 1);
    CHECK(due.front() == std::pair<std::string, int>{game->progress().key, 12});
    CHECK(courseRating(2, 2) == study::fsrs::Rating::Good);
    CHECK(courseRating(1, 2) == study::fsrs::Rating::Hard);
    CHECK(courseRating(0, 2) == study::fsrs::Rating::Again);
    // The courses after the endgames, the positions played with a goal after them (#208).
    const auto& kinds = reviewKinds();
    const auto at     = std::find(kinds.begin(), kinds.end(), ReviewKind::Courses);
    REQUIRE(at != kinds.end());
    REQUIRE(at + 1 != kinds.end());
    CHECK(*(at + 1) == ReviewKind::Played);
    CHECK(*(at - 1) == ReviewKind::Endgames);
}

TEST_CASE("courses: those shipped, read from the files embedded in the program") {
    const auto& all = shippedCourses();
    REQUIRE(all.size() >= 1);
    CHECK(all.front().id == "endgame-lessons");
    CHECK(all.front().lessons);
    std::size_t games = 0;
    for (const auto& c : all) {
        INFO(c.id);
        CHECK_FALSE(c.title.empty());
        CHECK_FALSE(c.games.empty());
        for (const auto& g : c.games) {
            const auto read = study::readPgnGame(g);
            REQUIRE(read.tree);
            CHECK_MESSAGE(read.error.empty(), g.substr(0, 200) << ": " << read.error);
            CHECK_FALSE(read.tree->main.moves.empty());
            // Every game stops somewhere at the annotator's moments.
            CHECK_MESSAGE(!study::courseStops(*read.tree, study::CourseStops::Moments).empty(), g.substr(0, 200));
            ++games;
        }
    }
    CHECK(games >= 54);
    CHECK(shippedCourse("endgame-lessons") == &all.front());
    CHECK_FALSE(shippedCourse("nothing"));
    CHECK(shippedSizes().at("endgame-lessons") > 30000);
    // The 18 lessons, in the catalogue's order, three games each in their order.
    const auto lessons = lessonEndgames();
    REQUIRE(lessons.size() == 18);
    std::vector<std::string> catalogue;
    for (const auto& e : endgameCatalogue()) catalogue.emplace_back(e.id);
    CHECK(lessons == catalogue);
    for (const auto& id : lessons) {
        INFO(id);
        const auto g = lessonGames(id);
        REQUIRE(g.size() == 3);
        for (std::size_t i = 0; i < g.size(); ++i) {
            CHECK(g[i].find("[EndgameId \"" + id + "\"]") != std::string::npos);
            CHECK(g[i].find("[Round \"" + std::to_string(i + 1) + "\"]") != std::string::npos);
        }
    }
    CHECK(lessonGames("nothing").empty());
}

TEST_CASE("courses: a course studied from a file, stopped, resumed, its missed question in the day's review") {
    ScratchDir dir("courses_page");
    std::ofstream(dir / "opera.pgn") << OPERA << "\n\n" << BARE;
    FakeApp app(dir.path());
    const auto tree = operaTree();
    {
        CoursesPage page(app);
        CHECK(page.part().place == TrainingPart::Courses);
        CHECK(page.reviewKind() == ReviewKind::Courses);
        REQUIRE(page.studyFile((dir / "opera.pgn").string()));
        REQUIRE(page.onBoard());
        CHECK(app.taken == 1);
        CHECK(app.board_title == "Course · opera.pgn");
        const auto* run = page.session();
        REQUIRE(run);
        CHECK(run->games.size() == 2);
        CHECK(run->phase == CourseRun::Phase::Asking);
        CHECK(page.hidesAids());
        // The board at the question, the game's moves after it unknown.
        CHECK(app.ply == 12);
        CHECK(app.game.moves.size() == 12);
        CHECK_FALSE(app.flip);
        // 7.Qb3 found.
        page.sessionMove(moveAt(tree, 12, "f3b3"));
        CHECK(run->phase == CourseRun::Phase::Answered);
        CHECK(run->points == 2);
        CHECK_FALSE(page.hidesAids());
        CHECK(app.ply == 13);  // the game's move shown
        CHECK(fs::exists(dir / "courses" / (study::courseGameKey(tree) + ".json")));
        // On to 9...b5, Black's: the board turned; a move at another position than the question's is not taken.
        word(page, "course-next");
        CHECK(app.ply == 17);
        CHECK(app.flip);
        app.ply = 16;
        page.sessionMove(moveAt(tree, 16, "c1g5"));
        CHECK(run->phase == CourseRun::Phase::Asking);
        app.ply = 17;
        word(page, "course-move=h7h6");  // missed: a card
        CHECK(run->points == 0);
        CHECK(app.ply == 18);  // the user's move on the board
        CHECK(app.game.moves.back().move == moveAt(tree, 17, "h7h6"));
        word(page, "course-next");
        // 10.Nxb5: the ladder's hint (the author has none here), then 10.Bxf6, in the annotator's variation.
        CHECK(page.hintOffered());
        word(page, "course-hint=1");
        word(page, "course-move=g5f6");
        CHECK(run->verdict.variation == 0);
        CHECK(run->points == 0);  // half of 2, less the hint
        word(page, "course-variation=0");
        CHECK(run->variation == 0);
        CHECK(app.game.moves.size() == 21);  // the game's 18 moves, then the variation's 3
        CHECK(app.ply == 19);                // after its first move
        // Stopped: the Board given back, what is answered kept.
        page.closeSession(true);
        CHECK_FALSE(page.onBoard());
        CHECK(app.given_back == std::vector<bool>{true});
        // Its missed questions due in the day's review, once FSRS's ten minutes are over.
        CHECK(page.reviewCount().due == 2);
        CHECK(page.dueWords(2) == "missed course questions");
        REQUIRE(page.shelf().recent().size() == 1);
        CHECK(page.shelf().recent().front()->answers.size() == 3);
    }
    {
        // Another launch: the course resumed where it stopped, 13.Rxd7, the author's question.
        CoursesPage page(app);
        const auto key = study::courseGameKey(tree);
        REQUIRE(page.shelf().find(key));
        REQUIRE(page.resume(key));
        const auto* run = page.session();
        REQUIRE(run);
        CHECK(run->games.size() == 2);  // its file's games, the file still there
        REQUIRE(run->game);
        CHECK(run->game->current()->ply == 24);
        CHECK(run->max == 3);
        // Its hint: the author's first.
        CHECK(page.hintOffered());
        page.sessionHint();
        CHECK(run->author_hint);
        CHECK(run->hints == 1);
        word(page, "course-move=d1d7");
        CHECK(run->points == 2);
        word(page, "course-next");
        word(page, "course-move=b3b8");
        word(page, "course-next");
        CHECK(run->phase == CourseRun::Phase::GameEnd);
        const auto* p = page.shelf().find(key);
        REQUIRE(p);
        CHECK(p->done());
        CHECK(p->points() == 6);
        CHECK(p->maxPoints() == 11);
        page.closeSession(true);

        // The day's review, later in the day: the two missed questions, then its end.
        app.later = 3600;
        REQUIRE(page.startReview());
        run = page.session();
        REQUIRE(run);
        CHECK(run->review);
        REQUIRE(run->game);
        CHECK(run->game->current()->ply == 17);
        word(page, "course-move=b7b5");
        CHECK(run->points == 2);
        word(page, "course-next");
        CHECK(run->game->current()->ply == 18);
        word(page, "course-timeout");
        CHECK(run->points == 0);
        word(page, "course-next");
        CHECK(run->phase == CourseRun::Phase::End);
        CHECK(run->reviewed == 2);
        CHECK(run->reviewed_right == 1);
        // The points of the game unchanged by the review.
        CHECK(page.shelf().find(key)->points() == 6);
        page.closeSession(true);
        CHECK(page.reviewCount().due == 1);  // the one missed again, back within the day
    }
}

TEST_CASE("courses: the Board's game with the author's questions, a lesson, a lock") {
    ScratchDir dir("courses_board");
    FakeApp app(dir.path());
    CoursesPage page(app);
    // Nothing on the Board: nothing starts.
    CHECK_FALSE(page.studyBoardGame());
    // The Board's game has a question of its author's: the course stops at it only.
    app.board = operaTree();
    REQUIRE(page.studyBoardGame());
    REQUIRE(page.session());
    REQUIRE(page.session()->game);
    CHECK(page.session()->game->progress().stops == study::CourseStops::Questions);
    CHECK(page.session()->game->current()->ply == 24);
    page.closeSession(false);
    // A game without a word of an annotator's: nothing to ask at the annotator's moments, its end says so.
    REQUIRE(page.studyGame(BARE, "db:club#1", "Club, game 2"));
    REQUIRE(page.session());
    CHECK(page.session()->phase == CourseRun::Phase::GameEnd);
    CHECK(page.session()->game->progress().questions == 0);
    page.closeSession(false);
    // An endgame's lesson: its three games.
    CHECK(page.hasLesson("lucena"));
    CHECK_FALSE(page.hasLesson("nothing"));
    CHECK(page.lessonState("lucena").empty());
    REQUIRE(page.startLesson("lucena"));
    REQUIRE(page.session());
    CHECK(page.session()->games.size() == 3);
    CHECK(page.session()->course == "lesson:lucena");
    REQUIRE(page.session()->game);
    CHECK(page.session()->game->progress().title == "Lucena · lesson, 1 of 3");
    const auto* s = page.session()->game->current();
    REQUIRE(s);
    // The game's move answered: the lesson begun.
    const auto& main = page.session()->game->tree().main;
    page.sessionMove(main.moves[static_cast<std::size_t>(s->ply)].move);
    CHECK(page.session()->points == 2);
    CHECK_FALSE(page.lessonState("lucena").empty());
    page.closeSession(true);
    // A game of the user's on Lichess: nothing starts.
    app.live_game = true;
    CHECK_FALSE(page.startLesson("queen"));
    CHECK_FALSE(page.onBoard());
}
