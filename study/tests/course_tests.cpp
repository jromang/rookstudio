// Annotated games as courses (#130, mockup M27, Course, points 6 to 8): the author's question written in a move's
// comment and read back, through PGN too (what is written reads back to the same tree, and writing what was read
// changes nothing); where a course stops (the annotator's moments, every move of a side, the author's questions);
// what an answer is worth without an engine; a game's own number; a PGN's games split.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <study/course.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>

using namespace fcg;
using namespace fcg::study;

namespace {

// The Opera game, Paris 1858 (public domain), with notes of our own: comments at 7.Qb3, 9...b5, 10.Nxb5 and 16.Qb8+,
// symbols, two variations in place of 10.Nxb5 (one of them marked ?), an author's question at 13.Rxd7.
constexpr const char* OPERA =
    "[Event \"Paris\"]\n[Site \"Paris\"]\n[Date \"1858.??.??\"]\n[Round \"?\"]\n[White \"Morphy, Paul\"]\n"
    "[Black \"Allies\"]\n[Result \"1-0\"]\n[Annotator \"RookStudio\"]\n\n"
    "1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 7. Qb3 {Two threats at once: f7 and b7.} "
    "7... Qe7 8. Nc3 c6 9. Bg5 b5 $2 {Black wants to drive the bishop away and delays the development again; the "
    "king is still in the centre.} 10. Nxb5 $1 {The knight is given to open the lines towards the king left in the "
    "centre.} (10. Bxf6 Qxf6 11. Nxb5 {wins too, but gives Black time to breathe.}) (10. Bd5 $2 {loses the bishop "
    "to cxd5.}) 10... cxb5 11. Bxb5+ Nbd7 12. O-O-O Rd8 13. Rxd7 $1 {[%rs question 3 \"The rook takes first.\" "
    "time=60]} 13... Rxd7 14. Rd1 Qe6 15. Bxd7+ Nxd7 16. Qb8+ $3 {The queen is given for the mate.} 16... Nxb8 "
    "17. Rd8# 1-0\n";

GameTree tree(const std::string& pgn) {
    auto read = readPgnGame(pgn);
    REQUIRE(read.tree);
    REQUIRE_MESSAGE(read.error.empty(), read.error);
    return *read.tree;
}

chess::Move uci(const GameTree& t, int ply, const char* move) {
    return chess::uci::uciToMove(boardAt(t.main, false, ply), move);
}

std::vector<int> plies(const std::vector<CourseStop>& stops) {
    std::vector<int> out;
    for (const auto& s : stops) out.push_back(s.ply);
    return out;
}

}  // namespace

TEST_CASE("course: the author's question written and read back") {
    CourseQuestion q;
    q.points           = 3;
    q.hint             = "The black king is still in the centre: open the lines, \"even\" at a piece's cost.";
    q.solution         = "Morphy gives the knight back\\forth";
    q.seconds          = 90;
    const auto command = questionCommand(q);
    CHECK(command ==
          "[%rs question 3 \"The black king is still in the centre: open the lines, \\\"even\\\" at a piece's "
          "cost.\" solution=\"Morphy gives the knight back\\\\forth\" time=90]");
    const auto back = readQuestion(command);
    REQUIRE(back);
    CHECK(*back == q);
    CHECK(questionCommand(*back) == command);

    // Its smallest forms: the points alone, nothing at all (2 points), a hint without points.
    CHECK(questionCommand(CourseQuestion{}) == "[%rs question 2]");
    REQUIRE(readQuestion("[%rs question]"));
    CHECK(readQuestion("[%rs question]")->points == 2);
    REQUIRE(readQuestion("[%rs question \"Look at f7.\"]"));
    CHECK(readQuestion("[%rs question \"Look at f7.\"]")->hint == "Look at f7.");
    CHECK(readQuestion("[%rs question \"Look at f7.\"]")->points == 2);

    // The fields in any order, a field of a later version kept and written back after the known ones.
    const auto later = readQuestion("[%rs question 1 time=30 level=\"club\" solution=\"Qxf7#\" \"Mate.\"]");
    REQUIRE(later);  // the hint comes before the fields: after them, "Mate." is no field, kept as written
    CHECK(later->hint.empty());
    CHECK(later->seconds == 30);
    CHECK(later->extra == std::vector<std::string>{"level=\"club\"", "\"Mate.\""});
    const auto any = readQuestion("[%rs question 1 \"Mate.\" time=30 level=\"club\" solution=\"Qxf7#\"]");
    REQUIRE(any);
    CHECK(any->points == 1);
    CHECK(any->hint == "Mate.");
    CHECK(any->seconds == 30);
    CHECK(any->solution == "Qxf7#");
    CHECK(any->extra == std::vector<std::string>{"level=\"club\""});
    CHECK(questionCommand(*any) == "[%rs question 1 \"Mate.\" solution=\"Qxf7#\" time=30 level=\"club\"]");

    // What would end the command or the comment is left out of a text, its spaces made single.
    CourseQuestion odd;
    odd.hint = "a  ]b}\n c ";
    CHECK(questionCommand(odd) == "[%rs question 2 \"a b c\"]");
    CHECK(readQuestion(questionCommand(odd))->hint == "a b c");

    // Other commands are not questions.
    CHECK_FALSE(readQuestion("[%rs questions 2]"));
    CHECK_FALSE(readQuestion("[%rs game \"x\" \"y\" 1 \"\" \"\" \"\" \"\" 0]"));
    CHECK_FALSE(readQuestion("[%rs question \"not closed]"));
}

TEST_CASE("course: a move's question set, changed in place and taken away") {
    MoveNotes notes;
    notes.commands = {"[%rs critical]", "[%tqu \"x\"]"};
    CHECK_FALSE(questionOf(notes));
    CourseQuestion q;
    q.hint = "Check first.";
    CHECK(setQuestion(notes, q));
    REQUIRE(notes.commands.size() == 3);
    CHECK(notes.commands[2] == "[%rs question 2 \"Check first.\"]");
    CHECK_FALSE(setQuestion(notes, q));  // the same: nothing changed
    // Changed where it is among the commands.
    std::swap(notes.commands[0], notes.commands[2]);
    q.points = 4;
    CHECK(setQuestion(notes, q));
    CHECK(notes.commands[0] == "[%rs question 4 \"Check first.\"]");
    CHECK(questionOf(notes)->points == 4);
    CHECK(setQuestion(notes, std::nullopt));
    CHECK(notes.commands == std::vector<std::string>{"[%tqu \"x\"]", "[%rs critical]"});
    CHECK_FALSE(setQuestion(notes, std::nullopt));
}

TEST_CASE("course: a game with questions written as PGN reads back the same, and is written the same again") {
    auto t = tree(OPERA);
    REQUIRE(hasQuestions(t));
    // A question added by the editor, on 16.Qb8+, beside its comment.
    auto* notes = notesAt(t, -1, 31);
    REQUIRE(notes);
    CourseQuestion q;
    q.points   = 2;
    q.hint     = "A queen for a mate.";
    q.solution = "16.Qb8+! Nxb8 17.Rd8#";
    CHECK(setQuestion(*notes, q));
    const auto pgn = writePgnGame(t);
    CHECK(pgn.find("[%rs question 2 \"A queen for a mate.\" solution=\"16.Qb8+! Nxb8 17.Rd8#\"]") != std::string::npos);
    const auto back = tree(pgn);
    CHECK(back.main.moves.size() == t.main.moves.size());
    for (std::size_t i = 0; i < t.main.moves.size(); ++i) CHECK(back.main.moves[i].notes == t.main.moves[i].notes);
    CHECK(back.variations.size() == t.variations.size());
    CHECK(writePgnGame(back) == pgn);
    // The game as read, written: the same text again when read and written once more.
    const auto once = writePgnGame(tree(OPERA));
    CHECK(writePgnGame(tree(once)) == once);
    REQUIRE(questionOf(back.main.moves[24].notes));
    CHECK(questionOf(back.main.moves[24].notes)->points == 3);
    CHECK(questionOf(back.main.moves[24].notes)->seconds == 60);
    CHECK(questionOf(back.main.moves[30].notes)->solution == "16.Qb8+! Nxb8 17.Rd8#");
}

TEST_CASE("course: where it stops") {
    const auto t = tree(OPERA);
    // The annotator's moments: 7.Qb3 (a comment), 9...b5 (a symbol, a comment), 10.Nxb5 (a symbol, a comment,
    // variations), 13.Rxd7 (a symbol, a question), 16.Qb8+ (a symbol, a comment).
    const auto moments = courseStops(t, CourseStops::Moments);
    CHECK(plies(moments) == std::vector<int>{12, 17, 18, 24, 30});
    CHECK(moments[3].authored);
    CHECK(moments[3].question.points == 3);
    CHECK(moments[3].question.hint == "The rook takes first.");
    CHECK_FALSE(moments[2].authored);
    CHECK(moments[2].question.points == COURSE_POINTS);
    // Each kind of moment alone.
    CHECK(annotatorMoment(t, 12));  // a comment
    CHECK(annotatorMoment(t, 24));  // a symbol and a question
    CHECK_FALSE(annotatorMoment(t, 0));
    auto bare                 = t;
    bare.main.moves[18].notes = {};  // 10.Nxb5 without its words: its variations still make it a moment
    CHECK(annotatorMoment(bare, 18));
    bare.variations.clear();
    CHECK_FALSE(annotatorMoment(bare, 18));
    bare.main.moves[18].notes.nags = {5};  // !?
    CHECK(annotatorMoment(bare, 18));
    bare.main.moves[18].notes.nags = {14};  // += is the position's, no judgement of the move
    CHECK_FALSE(annotatorMoment(bare, 18));
    bare.main.moves[18].notes.assistant = "The assistant's words.";  // not the annotator's
    CHECK_FALSE(annotatorMoment(bare, 18));
    // Every move of a side.
    const auto white = courseStops(t, CourseStops::White);
    CHECK(white.size() == 17);
    CHECK(white.front().ply == 0);
    CHECK(white.back().ply == 32);
    const auto black = courseStops(t, CourseStops::Black);
    CHECK(black.size() == 16);
    CHECK(black.front().ply == 1);
    // The author's questions only.
    CHECK(plies(courseStops(t, CourseStops::Questions)) == std::vector<int>{24});
}

TEST_CASE("course: what an answer is worth") {
    const auto t = tree(OPERA);
    // 10.Nxb5, the game's move: all the points.
    auto v = judgeCourseMove(t, 18, uci(t, 18, "c3b5"), 2);
    CHECK(v.game_move);
    CHECK(v.points == 2);
    // 10.Bxf6, the first move of the annotator's variation, not marked: half.
    v = judgeCourseMove(t, 18, uci(t, 18, "g5f6"), 2);
    CHECK_FALSE(v.game_move);
    CHECK(v.variation == 0);
    CHECK_FALSE(v.marked_bad);
    CHECK(v.points == 1);
    CHECK(judgeCourseMove(t, 18, uci(t, 18, "g5f6"), 3).points == 1);  // rounded down
    CHECK(judgeCourseMove(t, 18, uci(t, 18, "g5f6"), 5).points == 2);
    // 10.Bd5, a variation marked ?: nothing, said so.
    v = judgeCourseMove(t, 18, uci(t, 18, "c4d5"), 2);
    CHECK(v.variation == 1);
    CHECK(v.marked_bad);
    CHECK(v.points == 0);
    // 10.Be2, nothing the annotator says: nothing.
    v = judgeCourseMove(t, 18, uci(t, 18, "c4e2"), 2);
    CHECK(v.variation == -1);
    CHECK(v.points == 0);

    // ?? as ?; !? and ?! still half; two variations of one first move, the one not marked counts.
    const auto marks = tree(
        "[Event \"Marks\"]\n[Result \"*\"]\n\n1. e4 (1. f3 $4 {Weakens the king.}) (1. g4 $2) (1. d4 $5) "
        "(1. c4 $6) (1. Nf3 $2) (1. Nf3 {As good.}) e5 *\n");
    CHECK(judgeCourseMove(marks, 0, uci(marks, 0, "f2f3"), 2).points == 0);
    CHECK(judgeCourseMove(marks, 0, uci(marks, 0, "f2f3"), 2).marked_bad);
    CHECK(judgeCourseMove(marks, 0, uci(marks, 0, "g2g4"), 2).points == 0);
    CHECK(judgeCourseMove(marks, 0, uci(marks, 0, "d2d4"), 2).points == 1);
    CHECK(judgeCourseMove(marks, 0, uci(marks, 0, "c2c4"), 2).points == 1);
    const auto nf3 = judgeCourseMove(marks, 0, uci(marks, 0, "g1f3"), 2);
    CHECK(nf3.points == 1);
    CHECK(nf3.variation == 5);
    CHECK(courseVariations(marks, 0).size() == 6);
}

TEST_CASE("course: a game's own number, the same whatever its comments") {
    const auto t = tree(OPERA);
    auto bare    = t;
    for (auto& m : bare.main.moves) m.notes = {};
    bare.variations.clear();
    CHECK(courseGameId(bare) == courseGameId(t));
    CHECK(courseGameKey(t).size() == 16);
    auto shorter = t;
    shorter.main.moves.pop_back();
    CHECK(courseGameId(shorter) != courseGameId(t));
}

TEST_CASE("course: a PGN's games split, each its own text") {
    const std::string two = std::string(OPERA) + "\n\n[Event \"Second\"]\n[Result \"*\"]\n\n1. d4 d5 *\n";
    const auto games      = splitPgnGames(two);
    REQUIRE(games.size() == 2);
    CHECK(games[0].rfind("[Event \"Paris\"]", 0) == 0);
    CHECK(games[1] == "[Event \"Second\"]\n[Result \"*\"]\n\n1. d4 d5 *");
    CHECK(splitPgnGames("").empty());
}
