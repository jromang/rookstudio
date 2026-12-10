#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include "hint_ladder.hpp"
#include "mistakes.hpp"
#include "puzzles.hpp"

using namespace fcg;

namespace {

// Lichess's puzzle 00jPH (the Lichess database is CC0): White takes on f5, the knight forks with check instead of
// taking back.
study::Puzzle forkPuzzle() {
    study::Puzzle p;
    p.id     = "00jPH";
    p.fen    = "1k1r3r/1b1p1p2/p3p3/1p2Pn2/3n2Np/P1Q5/1P3PPP/1B2NRK1 w - - 2 26";
    p.moves  = {"b1f5", "d4e2", "g1h1", "e2c3"};
    p.rating = 1380;
    p.themes = {"advantage", "fork", "middlegame", "short"};
    return p;
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// The position of the mockup's game against an engine (M27, Hints), White to play its 12th move.
constexpr const char* ITALIAN = "r2qr1k1/bpp2pp1/p1npbn1p/4p3/4P3/1BPP1N1P/PP3PP1/R1BQRNK1 w - - 4 12";

AnalysisLine line(std::vector<std::string> pv, fastchess::Score score, int depth = 12) {
    AnalysisLine l;
    l.pv    = std::move(pv);
    l.score = score;
    l.depth = depth;
    return l;
}

fastchess::Score cp(int v) { return {fastchess::ScoreType::CP, v}; }
fastchess::Score mate(int v) { return {fastchess::ScoreType::MATE, v}; }

}  // namespace

TEST_CASE("hint ladder: its steps in order, those with nothing to say left out, the button naming the next") {
    HintLadder l;
    CHECK(l.empty());
    CHECK(l.buttonLabel() == "A hint · Alt+H");
    CHECK_FALSE(l.climb());
    l.moment     = "Only one move holds.";
    l.piece      = chess::Square::SQ_D4;
    l.piece_text = "the knight on d4";
    l.move       = chess::Move::make<chess::Move::NORMAL>(chess::Square::SQ_D4, chess::Square::SQ_E2);
    l.move_text  = "26…Ne2+";
    CHECK(l.next() == HINT_MOMENT);
    CHECK(l.line(HINT_MOMENT) == "1 · The moment");  // its title alone until shown
    CHECK(l.line(HINT_IDEA).empty());                // nothing to say: not listed
    REQUIRE(l.climb());
    CHECK(l.shown == HINT_MOMENT);
    CHECK(l.climbed == 1);
    CHECK(l.line(HINT_MOMENT) == "1 · The moment: “Only one move holds.”");
    // The idea has nothing: the next step is the piece.
    CHECK(l.next() == HINT_PIECE);
    CHECK(l.buttonLabel() == "Again · Alt+H (the piece)");
    REQUIRE(l.climb());
    CHECK(l.ringShown());
    CHECK_FALSE(l.moveShown());
    CHECK(l.line(HINT_PIECE) == "3 · The piece: the knight on d4, ringed.");
    CHECK(l.buttonLabel() == "Again · Alt+H (the move)");
    REQUIRE(l.climb());
    CHECK_FALSE(l.ringShown());
    CHECK(l.moveShown());
    CHECK(l.line(HINT_MOVE) == "4 · The move: 26…Ne2+, from d4 to e2.");
    CHECK(l.buttonLabel() == "The move is shown");
    CHECK_FALSE(l.climb());
    // Up to a step at once, the steps on the way shown.
    HintLadder m = l;
    m.shown      = 0;
    m.climbTo(HINT_IDEA);
    CHECK(m.shown == HINT_PIECE);  // the first step at or past it that has something
}

TEST_CASE("hint ladder: a puzzle's moment from its themes and the capture not to take back, its idea, piece, move") {
    const auto puzzle = forkPuzzle();
    const auto play   = puzzlePlay(puzzle);
    REQUIRE(play);
    auto l = puzzleLadder(*play, 0, puzzle.themes);
    CHECK(l.moment == "Do not take back at once: one move wins more.");
    CHECK(l.idea == "A fork, with check.");
    REQUIRE(l.piece);
    CHECK(*l.piece == chess::Square::SQ_D4);
    CHECK(l.piece_text == "the knight on d4");
    REQUIRE(l.move);
    CHECK(chess::uci::moveToUci(*l.move) == "d4e2");
    CHECK(l.move_text == "26…Ne2+");
    // The puzzle's second move: the combination goes on, the knight takes the queen.
    l = puzzleLadder(*play, 2, puzzle.themes);
    CHECK(l.moment == "The combination goes on: one move keeps it going.");
    REQUIRE(l.move);
    CHECK(chess::uci::moveToUci(*l.move) == "e2c3");

    // A mate's themes (a position of our own, a mate in two on the back rank): the mate counted from the move asked.
    study::Puzzle m;
    m.id          = "m2";
    m.fen         = "5r1k/p5pp/8/8/8/8/4RPPP/4R1K1 b - - 0 1";
    m.moves       = {"a7a6", "e2e8", "f8e8", "e1e8"};
    m.themes      = {"mateIn2", "backRankMate"};
    const auto mp = puzzlePlay(m);
    REQUIRE(mp);
    l = puzzleLadder(*mp, 0, m.themes);
    CHECK(l.moment == "There is a mate in 2 moves.");
    CHECK(l.idea == "A back-rank mate.");
    l = puzzleLadder(*mp, 2, m.themes);
    CHECK(l.moment == "There is a mate in 1 move.");

    // A theme of each kind: the motif first, with check when the move checks, then the mate's pattern.
    const std::vector<std::string> themes{"deflection", "backRankMate", "crushing"};
    CHECK(themesIdea(themes, false) == "A deflection: draw a defender away. A back-rank mate.");
    CHECK(themesIdea(std::vector<std::string>{"fork"}, true) == "A fork, with check.");
    CHECK(themesIdea(std::vector<std::string>{"middlegame", "long"}, false).empty());
}

TEST_CASE("hint ladder: a collection's exercise without themes, its idea from the facts of its solution") {
    // A position of our own: the black knight forks the king and the rook, then takes the rook.
    PuzzlePlay play;
    play.before   = chess::Board("4k3/8/8/8/1n6/8/8/R3K3 b - - 0 1");
    play.opponent = chess::Move::NO_MOVE;
    for (const char* u : {"b4c2", "e1d2", "c2a1"}) {
        auto board = play.before;
        for (const auto& m : play.solution) board.makeMove(m);
        play.solution.push_back(chess::uci::uciToMove(board, u));
    }
    const auto l = puzzleLadder(play, 0, {});
    CHECK(l.moment == "One move wins material.");
    CHECK(l.idea == "A fork, with check.");
    REQUIRE(l.piece);
    CHECK(l.piece_text == "the knight on b4");
}

TEST_CASE("hint ladder: a mistake's moment from its review, its idea from the best line, else its kind") {
    MistakeExercise e;
    e.start_fen = "4k3/8/8/8/1n6/8/8/R3K3 b - - 0 1";
    e.best      = "b4c2";
    e.line      = "b4c2 e1d2 c2a1";
    e.score     = cp(480);
    e.after     = cp(-20);  // the opponent's point of view after the move played: it lost 4.6 pawns
    auto l      = mistakeLadder(e);
    CHECK(l.moment == "In the game your move cost 4.6 pawns. One move keeps a winning position.");
    CHECK(l.idea == "A fork, with check.");
    REQUIRE(l.move);
    CHECK(l.move_text == "1…Nc2+");
    // A mate found by the review.
    e.score = mate(3);
    CHECK(mistakeLadder(e).moment == "There is a mate in 3 moves.");
    // Without a review's score: no moment, the ladder starting at the idea.
    e.score.reset();
    l = mistakeLadder(e);
    CHECK(l.moment.empty());
    CHECK(l.next() == HINT_IDEA);
}

TEST_CASE("hint ladder: a repertoire's moves, its idea from the move's facts, the note kept when it names the move") {
    const chess::Board start;
    const std::vector<std::string> two{"e4", "d4"};
    auto l = repertoireLadder(start, two, "", false);
    CHECK(l.moment == "Your repertoire has 2 moves here: any of them is right.");
    REQUIRE(l.move);
    CHECK(l.move_text == "1.e4");
    CHECK(l.piece_text == "the pawn on e2");
    // One move, marked important; a note that names the move is not said.
    chess::Board after("rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2");
    const std::vector<std::string> one{"Nf3"};
    l = repertoireLadder(after, one, "Nf3 attacks e5 at once.", true);
    CHECK(l.moment == "Your repertoire has one move here. It is marked important.");
    CHECK_FALSE(contains(l.idea, "attacks e5"));
    CHECK(l.piece_text == "the knight on g1");
}

TEST_CASE("hint ladder: an endgame's verdict and the moves that keep it, its own idea, no piece step") {
    lichess::Tablebase answer;
    answer.outcome = lichess::Outcome::Win;
    answer.dtm     = 15;
    lichess::TablebaseMove keeps, spoils;
    keeps.uci      = "e1d2";
    keeps.san      = "Kd2";
    keeps.outcome  = lichess::Outcome::Loss;  // for the other side after it
    spoils.uci     = "e1f2";
    spoils.san     = "Kf2";
    spoils.outcome = lichess::Outcome::Draw;
    answer.moves   = {keeps, spoils};
    const chess::Board board("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");
    auto l = endgameLadder(board, answer, "Take the opposition.", false);
    CHECK(l.moment == "A win, and only one move keeps it. Mate in 8 moves at best.");
    CHECK(l.idea == "Take the opposition.");
    CHECK_FALSE(l.has(HINT_PIECE));
    REQUIRE(l.move);
    CHECK(l.move_text == "1.Kd2");
    REQUIRE(l.climb());
    REQUIRE(l.climb());
    CHECK(l.next() == HINT_MOVE);  // the piece left out: the tables' move next
    CHECK(l.buttonLabel() == "Again · Alt+H (the move)");
    // A draw held by two moves.
    answer.outcome = lichess::Outcome::Draw;
    answer.dtm.reset();
    answer.moves[0].outcome = lichess::Outcome::Draw;
    l                       = endgameLadder(board, answer, "", false);
    CHECK(l.moment == "A draw: 2 moves hold it.");
}

TEST_CASE("hint ladder: a searched position's moment from the engine's lines, its idea from the best line") {
    const chess::Board italian(ITALIAN);
    // About as good as the next: no tactic to find; the best clearly better: only one move.
    std::vector<AnalysisLine> lines{line({"b3c2", "c6e7"}, cp(33)), line({"c1e3"}, cp(20))};
    auto l = analysedLadder(italian, std::nullopt, false, lines, std::nullopt);
    CHECK(l.moment == "Several moves are about as good: no tactic to find here.");
    REQUIRE(l.move);
    CHECK(l.move_text == "12.Bc2");
    lines = {line({"b3c2"}, cp(260)), line({"c1e3"}, cp(40))};
    CHECK(analysedLadder(italian, std::nullopt, false, lines, std::nullopt).moment == "Only one move keeps the win.");
    lines = {line({"b3c2"}, cp(60)), line({"c1e3"}, cp(-10))};
    CHECK(analysedLadder(italian, std::nullopt, false, lines, std::nullopt).moment == "One move keeps the advantage.");
    // The score the user's last move had: the opponent's mistake shows.
    lines = {line({"b3c2"}, cp(320)), line({"c1e3"}, cp(250))};
    CHECK(analysedLadder(italian, std::nullopt, false, lines, 30).moment ==
          "Your opponent just went wrong: one move takes advantage.");
    lines = {line({"b3c2"}, mate(2))};
    CHECK(analysedLadder(italian, std::nullopt, false, lines, std::nullopt).moment == "There is a mate in 2 moves.");

    // The puzzle's position after White took on f5: taking back loses, the fork wins.
    auto before          = chess::Board(forkPuzzle().fen);
    const auto took      = chess::uci::uciToMove(before, "b1f5");
    const bool capturing = before.isCapture(took);
    before.makeMove(took);
    lines = {line({"d4e2", "g1h1", "e2c3"}, cp(556)), line({"e6f5"}, cp(-598))};
    l     = analysedLadder(before, took, capturing, lines, std::nullopt);
    CHECK(l.moment == "Do not take back at once: one move wins more.");
    CHECK(l.idea == "A fork, with check.");
    CHECK(l.piece_text == "the knight on d4");
    // Nothing searched yet: nothing to say.
    CHECK(analysedLadder(italian, std::nullopt, false, {}, std::nullopt).empty());
}

TEST_CASE("hint ladder: a game's move without an engine, for the courses: its idea, piece and move, no moment") {
    const chess::Board board("4k3/8/8/8/1n6/8/8/R3K3 b - - 0 1");
    const auto l = moveLadder(board, chess::uci::uciToMove(board, "b4c2"));
    CHECK(l.moment.empty());
    CHECK_FALSE(l.idea.empty());
    CHECK(l.piece_text == "the knight on b4");
    CHECK(l.next() == HINT_IDEA);
    CHECK(moveLadder(board, chess::uci::uciToMove(board, "e8e7")).has(HINT_MOVE));
}

TEST_CASE("hint ladder: what the steps cost, kind by kind") {
    // Puzzles, collections, Woodpecker: the moment and the idea solved but hard, the piece and the move missed.
    CHECK(puzzleHintCost(0) == PuzzleHintCost::None);
    CHECK(puzzleHintCost(HINT_MOMENT) == PuzzleHintCost::Hard);
    CHECK(puzzleHintCost(HINT_IDEA) == PuzzleHintCost::Hard);
    CHECK(puzzleHintCost(HINT_PIECE) == PuzzleHintCost::Missed);
    CHECK(puzzleHintCost(HINT_MOVE) == PuzzleHintCost::Missed);
    // The review's grade: a puzzle solved after the idea is Hard (it was Again before the ladder: the card came back
    // too soon).
    CHECK(puzzleReviewGrade(true, 0) == study::fsrs::Rating::Good);
    CHECK(puzzleReviewGrade(true, HINT_IDEA) == study::fsrs::Rating::Hard);
    CHECK(puzzleReviewGrade(true, HINT_PIECE) == study::fsrs::Rating::Again);
    CHECK(puzzleReviewGrade(false, 0) == study::fsrs::Rating::Again);
    // Mistakes and repertoire: 1 to 3 Hard, 4 Again; the time alone makes it hard as before.
    CHECK(hintedGrade(true, 0, 5.0) == study::fsrs::Rating::Good);
    CHECK(hintedGrade(true, 0, 30.0) == study::fsrs::Rating::Hard);
    CHECK(hintedGrade(true, HINT_MOMENT, 5.0) == study::fsrs::Rating::Hard);
    CHECK(hintedGrade(true, HINT_PIECE, 5.0) == study::fsrs::Rating::Hard);
    CHECK(hintedGrade(true, HINT_MOVE, 5.0) == study::fsrs::Rating::Again);
    CHECK(hintedGrade(false, 0, 5.0) == study::fsrs::Rating::Again);
    // Guessing and courses: a point for each step shown, never below zero; a ladder without a moment pays 1 for its
    // idea, its first step shown, not 2 (its number).
    CHECK(hintedPoints(3, 0) == 3);
    CHECK(hintedPoints(3, 1) == 2);
    CHECK(hintedPoints(2, 4) == 0);
    HintLadder skipped;
    skipped.idea       = "A fork.";
    skipped.piece      = chess::Square::SQ_D4;
    skipped.piece_text = "the knight on d4";
    skipped.move       = chess::Move::make<chess::Move::NORMAL>(chess::Square::SQ_D4, chess::Square::SQ_E2);
    skipped.move_text  = "26…Ne2+";
    REQUIRE(skipped.climb());
    CHECK(skipped.shown == HINT_IDEA);
    CHECK(skipped.climbed == 1);
    CHECK(hintedPoints(3, skipped.climbed) == 2);
    REQUIRE(skipped.climb());
    CHECK(skipped.shown == HINT_PIECE);
    CHECK(skipped.climbed == 2);
    CHECK(hintedPoints(3, skipped.climbed) == 1);
    // Endgames: only the move is help.
    CHECK_FALSE(endgameHelped(HINT_IDEA));
    CHECK(endgameHelped(HINT_MOVE));
    for (const auto kind : {HintKind::Puzzle, HintKind::Woodpecker, HintKind::Mistake, HintKind::Repertoire,
                            HintKind::Endgame, HintKind::EngineGame})
        CHECK_FALSE(hintCostText(kind, 0).empty());
}

TEST_CASE("warning before a losing move: two pawns, or the expected result changed; never while a win is kept") {
    // The mockup's: 12.d4 (−0.83 where 12.Bc2 gives +0.33) is not held; 12.Bg5, a piece lost, is.
    CHECK_FALSE(warnsBeforeMove(33, -83));
    CHECK(warnsBeforeMove(33, -300));
    // Two pawns exactly, where the result stays what it was (a loss).
    CHECK(warnsBeforeMove(-300, -300 - WARN_LOSS_CP));
    CHECK_FALSE(warnsBeforeMove(-300, -300 - WARN_LOSS_CP + 1));
    // A win into a draw, a draw into a loss, with less than two pawns lost.
    CHECK(expectedResult(250) == ExpectedResult::Win);
    CHECK(expectedResult(60) == ExpectedResult::Draw);
    CHECK(expectedResult(-200) == ExpectedResult::Loss);
    CHECK_FALSE(expectedResult(110).has_value());  // between a draw and a win: not crossed by a small change
    CHECK(warnsBeforeMove(250, 60));
    CHECK(warnsBeforeMove(-50, -200));
    CHECK_FALSE(warnsBeforeMove(160, 110));
    // A win kept: no warning, whatever it gives up; a lost position losing two pawns more: warned.
    CHECK_FALSE(warnsBeforeMove(1000, 600));
    CHECK(warnsBeforeMove(-500, -800));
    CHECK(warningCp(mate(3)) == 1000);
    CHECK(warningCp(mate(-2)) == -1000);
    CHECK(warningCp(cp(-150)) == -150);
}

TEST_CASE("warning before a losing move: what the band says the move loses, the engine's answer after it") {
    const chess::Board italian(ITALIAN);
    const auto bg5 = chess::uci::uciToMove(italian, "c1g5");
    CHECK(warningText(italian, bg5, std::vector<std::string>{"h6g5", "f3g5", "f6h7"}, 33, -300) ==
          "12.Bg5 loses a piece: 12…hxg5.");
    // An exchange first: the answer said over three moves, the material counted where the captures stop.
    CHECK(warningText(italian, bg5, std::vector<std::string>{"e6b3", "a2b3", "h6g5", "f3g5", "f6h7"}, 33, -300) ==
          "12.Bg5 loses a piece: 12…Bxb3 13.axb3 hxg5.");
    // A line cut in the middle of the captures: what it loses in pawns.
    CHECK(warningText(italian, bg5, std::vector<std::string>{"h6g5", "f3g5"}, 33, -300) ==
          "12.Bg5 loses 3.3 pawns: 12…hxg5.");
    // A mate allowed.
    CHECK(contains(warningText(italian, bg5, std::vector<std::string>{"h6g5"}, 33, -1000), "allows a mate"));
    // Nothing the line wins: the result said.
    const auto bc2 = chess::uci::uciToMove(italian, "b3c2");
    CHECK(warningText(italian, bc2, {}, 260, 60) == "12.Bc2 lets the win go.");
}

TEST_CASE(
    "guessing the moves: why a guess is worse, the engine's reply and its line, the material when it explains it") {
    // Anderssen–Dufresne, Berlin 1852, White's 20th move: 20.Be4 lets 20…Qxf6 take the pawn back; the pawn alone does
    // not explain −6.10, so the line is said without it.
    const chess::Board berlin("1r2k1r1/pbppnp1p/1bn2P2/8/Q7/B1PB1q2/P4PPP/3RR1K1 w - - 0 20");
    const auto be4 = chess::uci::uciToMove(berlin, "d3e4");
    CHECK(refutationText(berlin, be4, std::vector<std::string>{"f3f6", "e4c6", "b7c6", "a4c6", "f6c6"}, 376, -610,
                         "−6.10") == "20…Qxf6 21.Bxc6 Bxc6 22.Qxc6 (−6.10)");
    // Gaia 4.5.1's line after 20.Be4, a second on one thread: four moves of it.
    CHECK(refutationText(berlin, be4, std::vector<std::string>{"f3f6", "g1h1", "e8f8", "d1d7", "f8g7", "a4d1"}, 376,
                         -584, "−5.84") == "20…Qxf6 21.Kh1 Kf8 22.Rxd7 (−5.84)");
    // A piece given for a pawn, most of what the guess loses: said.
    const chess::Board italian(ITALIAN);
    const auto bg5 = chess::uci::uciToMove(italian, "c1g5");
    CHECK(refutationText(italian, bg5, std::vector<std::string>{"h6g5", "f3g5", "f6h7"}, 33, -300, "−3.00") ==
          "12.Bg5 loses a piece: 12…hxg5 13.Nxg5 Nh7 (−3.00)");
    // A mate allowed; no line, nothing to say.
    CHECK(contains(refutationText(italian, bg5, std::vector<std::string>{"h6g5"}, 33, -1000, "#-"), "allows a mate"));
    CHECK(refutationText(italian, bg5, {}, 33, -300, "−3.00").empty());
    // A line that does not play from the position: cut where it stops.
    CHECK(refutationText(italian, bg5, std::vector<std::string>{"h6g5", "h1h8"}, 33, -300, "−3.00") ==
          "12.Bg5 loses a piece: 12…hxg5 (−3.00)");
}
