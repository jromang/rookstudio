// Guessing the moves, further (#210): a second try offered for a guess worth 0 or 1 and worth a point less, the hints a
// point a step, a tactical move (the only good one) and a losing mistake, the grade (a percent and a word on five
// steps), what a game counts and how guess/games.jsonl keeps it, a line written before these counts read too.
#include <doctest/doctest.hpp>

#include <fstream>
#include <string>
#include <vector>

#include <chess.hpp>

#include "analysis.hpp"
#include "mistakes.hpp"
#include "test_support.hpp"

using namespace fcg;
using namespace fcg::test;

namespace {

AnalysisLine line(std::vector<std::string> pv, fastchess::Score score) {
    AnalysisLine l;
    l.pv    = std::move(pv);
    l.score = score;
    l.depth = 14;
    return l;
}

fastchess::Score cp(int v) { return {fastchess::ScoreType::CP, v}; }
fastchess::Score mate(int v) { return {fastchess::ScoreType::MATE, v}; }

}  // namespace

TEST_CASE("guess: a second try for a guess worth 0 or 1, a point less; the hints a point a step") {
    // A move's points: its guess's, a point less at the second try, a point a step of hints, never below 0.
    CHECK(guessMovePoints(3, false, 0) == 3);
    CHECK(guessMovePoints(3, true, 0) == 2);
    CHECK(guessMovePoints(2, true, 0) == 1);
    CHECK(guessMovePoints(0, true, 0) == 0);
    CHECK(guessMovePoints(3, false, 2) == 1);
    CHECK(guessMovePoints(3, true, 2) == 0);
    CHECK(guessMovePoints(1, false, 4) == 0);
    // Offered for a guess worth 0 or 1 that is not the game's move, while a second try could bring more.
    CHECK(secondTryOffered(false, 0, 0));
    CHECK(secondTryOffered(false, 1, 0));
    CHECK_FALSE(secondTryOffered(false, 2, 0));
    CHECK_FALSE(secondTryOffered(true, 3, 0));
    CHECK(secondTryOffered(false, 1, 1));        // worth 0 after the hint, a second try 1 at most
    CHECK_FALSE(secondTryOffered(false, 0, 2));  // nothing left to win
    CHECK(secondTryMost(0) == 2);
    CHECK(secondTryMost(1) == 1);
    CHECK(secondTryMost(3) == 0);
}

TEST_CASE("guess: the grade, a percent rounded down and a word on five steps, without an Elo") {
    CHECK(guessPercent(24, 30) == 80);
    CHECK(guessPercent(33, 45) == 73);
    CHECK(guessPercent(26, 30) == 86);
    CHECK(guessPercent(0, 0) == 0);
    CHECK(guessGrade(100) == GuessGrade::Master);
    CHECK(guessGrade(90) == GuessGrade::Master);
    CHECK(guessGrade(89) == GuessGrade::Expert);
    CHECK(guessGrade(80) == GuessGrade::Expert);
    CHECK(guessGrade(79) == GuessGrade::StrongClubPlayer);
    CHECK(guessGrade(70) == GuessGrade::StrongClubPlayer);
    CHECK(guessGrade(69) == GuessGrade::ClubPlayer);
    CHECK(guessGrade(55) == GuessGrade::ClubPlayer);
    CHECK(guessGrade(54) == GuessGrade::Beginner);
    CHECK(guessGrade(0) == GuessGrade::Beginner);
    CHECK(guessGradeText(33, 45) == "73 % · Strong club player");
    CHECK(guessGradeText(27, 30) == "90 % · Master");
    CHECK(guessGradeText(16, 30) == "53 % · Beginner");
    const auto scale = guessGradeScale();
    CHECK(scale.find("90 % and more Master") != std::string::npos);
    CHECK(scale.find("55 Club player") != std::string::npos);
    CHECK(scale.find("No Elo estimate") != std::string::npos);
}

TEST_CASE("guess: a tactical move is the only good one, 1.5 pawns ahead, no recapture nor escape; a losing mistake") {
    // Anderssen–Dufresne, Berlin 1852, White's 20th move: 20.Rxe7+ alone keeps the attack, 20.Be4 is far behind.
    const chess::Board move20("1r2k1r1/pbppnp1p/1bn2P2/8/Q7/B1PB1q2/P4PPP/3RR1K1 w - - 0 20");
    const auto qxf3 = chess::Move::make<chess::Move::NORMAL>(chess::Square::SQ_H5, chess::Square::SQ_F3);  // 19…Qxf3
    const std::vector<AnalysisLine> lines{line({"e1e7", "c6e7", "a4d7"}, cp(376)), line({"d3e4", "f3f6"}, cp(-610))};
    CHECK(tacticalMove(move20, qxf3, lines, "e1e7"));
    CHECK_FALSE(tacticalMove(move20, qxf3, lines, "d3e4"));  // not the engine's best
    // The next move only 1.26 pawns behind: no tactic; a mate ahead of a winning move: one.
    CHECK_FALSE(tacticalMove(move20, qxf3, std::vector<AnalysisLine>{line({"e1e7"}, cp(376)), line({"d3e4"}, cp(250))},
                             "e1e7"));
    CHECK(tacticalMove(move20, qxf3, std::vector<AnalysisLine>{line({"e1e7"}, mate(5)), line({"d3e4"}, cp(450))},
                       "e1e7"));
    // A single line (a forced move, or MultiPV 1): no tactic.
    CHECK_FALSE(tacticalMove(move20, qxf3, std::vector<AnalysisLine>{line({"e1e7"}, cp(376))}, "e1e7"));
    CHECK_FALSE(tacticalMove(move20, qxf3, {}, "e1e7"));
    // 18.exf6 takes back on f6, where 17…gxf6 just took: a recapture, no tactic however far ahead of the next move.
    const chess::Board move18("1r2k2r/pbppnp1p/1bn2p2/4P2q/Q7/B1PB1N2/P4PPP/R3R1K1 w k - 0 18");
    const auto gxf6 = chess::Move::make<chess::Move::NORMAL>(chess::Square::SQ_G7, chess::Square::SQ_F6);
    const std::vector<AnalysisLine> retake{line({"e5f6", "h8g8"}, cp(420)), line({"e4e5"}, cp(-150))};
    CHECK(obviousMove(move18, gxf6, chess::uci::uciToMove(move18, "e5f6")));
    CHECK_FALSE(tacticalMove(move18, gxf6, retake, "e5f6"));
    // 22…Ke8, out of the check with two moves: no tactic either.
    const chess::Board move22("1r4r1/pbpknp1p/1b3P2/5B2/8/B1P2q2/P4PPP/3R2K1 b - - 1 22");
    const auto bf5 = chess::Move::make<chess::Move::NORMAL>(chess::Square::SQ_D3, chess::Square::SQ_F5);
    const std::vector<AnalysisLine> escape{line({"d7e8", "f5d7"}, cp(-900)), line({"d7c6"}, mate(-2))};
    CHECK(obviousMove(move22, bf5, chess::uci::uciToMove(move22, "d7e8")));
    CHECK_FALSE(tacticalMove(move22, bf5, escape, "d7e8"));
    // 20.Rxe7+ captures, but not where 19…Qxf3 landed: no recapture.
    CHECK_FALSE(obviousMove(move20, qxf3, chess::uci::uciToMove(move20, "e1e7")));
    // A losing mistake: 2 pawns or more against the game's move, or the result changed; never while a win is kept.
    CHECK(losingGuess(376, -610));
    CHECK(losingGuess(50, -200));
    CHECK_FALSE(losingGuess(50, -20));
    CHECK_FALSE(losingGuess(1000, 600));
}

TEST_CASE("guess: what a game counts, kept in guess/games.jsonl, and a line written before these counts") {
    std::vector<GuessRun::Guess> guesses(5);
    // 4.b4, a move of theory: not counted.
    guesses[0].theory = true;
    guesses[0].same   = true;
    // 17.Nf6+, as the game, a tactical move found.
    guesses[1].same = true;
    guesses[1].raw = guesses[1].points = 3;
    guesses[1].tactical                = true;
    // 20.Be4 (−6.10, a losing mistake), then 20.Rxe7+ at the second try: 2 points, the tactical move found.
    guesses[2].second      = true;
    guesses[2].first       = "d3e4";
    guesses[2].first_raw   = 0;
    guesses[2].same        = true;
    guesses[2].raw         = 3;
    guesses[2].points      = 2;
    guesses[2].tactical    = true;
    guesses[2].losing      = true;
    guesses[2].game_pawns  = 3.76;
    guesses[2].guess_pawns = 3.76;
    // Worse, the game's move shown: none.
    guesses[3].revealed    = true;
    guesses[3].raw         = 0;
    guesses[3].game_pawns  = 0.4;
    guesses[3].guess_pawns = -0.6;
    // As good after a step of the ladder: 1.
    guesses[4].raw         = 2;
    guesses[4].points      = 1;
    guesses[4].hints       = 1;
    guesses[4].game_pawns  = 0.3;
    guesses[4].guess_pawns = 0.2;
    auto r                 = tallyGuesses(guesses, 2);  // and two moves of theory passed by themselves
    CHECK(r.moves == 4);
    CHECK(r.points == 6);
    CHECK(r.max == 12);
    CHECK(r.percent() == 50);
    CHECK(r.same == 2);
    CHECK(r.tactics == 2);
    CHECK(r.tactics_found == 2);
    CHECK(r.losing == 1);
    CHECK(r.seconds == 1);
    CHECK(r.seconds_good == 1);
    CHECK(r.hints == 1);
    CHECK(r.theory == 3);
    CHECK(r.loss == doctest::Approx((1.0 + 0.1) / 4));

    // Kept, and read back with its counts; a line written before them read with none.
    ScratchDir dir("guess-record");
    const auto folder = dir.path() / "guess";
    r.at              = 1765000000;
    r.title           = "Anderssen – Dufresne";
    appendGuessRecord(folder, r);
    auto kept = lastGuessRecord(folder);
    REQUIRE(kept);
    CHECK(kept->points == 6);
    CHECK(kept->tactics == 2);
    CHECK(kept->tactics_found == 2);
    CHECK(kept->losing == 1);
    CHECK(kept->seconds == 1);
    CHECK(kept->seconds_good == 1);
    CHECK(kept->hints == 1);
    CHECK(kept->theory == 3);
    std::ofstream(folder / "games.jsonl", std::ios::binary | std::ios::app)
        << R"({"at":1764000000,"title":"Before","white":false,"points":20,"max":30,"same":5,"moves":10,"loss":0.4})"
        << "\n";
    kept = lastGuessRecord(folder);
    REQUIRE(kept);
    CHECK(kept->title == "Before");
    CHECK(kept->percent() == 66);
    CHECK(kept->tactics == 0);
    CHECK(kept->seconds == 0);
    CHECK(kept->theory == 0);
}

TEST_CASE("guess: the costliest tries, a mended first guess among them; the moves that come back in the review") {
    std::vector<GuessRun::Guess> guesses(4);
    // 19.Be4 for 19.Rad1: 0.4 pawn.
    guesses[0].raw         = 1;
    guesses[0].points      = 1;
    guesses[0].game_pawns  = 0.6;
    guesses[0].guess_pawns = 0.2;
    // 20.Be4 (−5.99, a losing mistake), then 20.Rxe7+: the first try listed, marked, though the move scored 2.
    guesses[1].second      = true;
    guesses[1].same        = true;
    guesses[1].raw         = 3;
    guesses[1].points      = 2;
    guesses[1].losing      = true;
    guesses[1].game_pawns  = 3.76;
    guesses[1].guess_pawns = 3.76;
    guesses[1].first_pawns = -5.99;
    // As good: not listed. A move of theory: never.
    guesses[2].raw         = 2;
    guesses[2].points      = 2;
    guesses[2].game_pawns  = 0.3;
    guesses[2].guess_pawns = 0.15;
    guesses[3].theory      = true;
    guesses[3].game_pawns  = 0.3;
    guesses[3].guess_pawns = -2.0;
    const auto costly      = costlyGuesses(guesses, 5);
    REQUIRE(costly.size() == 2);
    CHECK(costly[0].guess == 1);
    CHECK(costly[0].first);
    CHECK(costly[0].loss == doctest::Approx(9.75));
    CHECK(costly[1].guess == 0);
    CHECK_FALSE(costly[1].first);
    CHECK(costlyGuesses(guesses, 1).size() == 1);

    // Back in the day's review: worth nothing in the end, not the game's move, not offered still, never theory.
    GuessRun::Guess shown;
    shown.revealed = true;
    CHECK(missedMoveCard(shown));
    shown.offered = true;  // a second try still offered: not yet
    CHECK_FALSE(missedMoveCard(shown));
    GuessRun::Guess failed;  // a second try that failed too
    failed.second = true;
    CHECK(missedMoveCard(failed));
    GuessRun::Guess playable;  // worth 1: kept out
    playable.points = 1;
    CHECK_FALSE(missedMoveCard(playable));
    GuessRun::Guess theory;
    theory.theory = true;
    CHECK_FALSE(missedMoveCard(theory));
    GuessRun::Guess hinted;  // the game's move, worth nothing after the hints: not missed
    hinted.same = true;
    CHECK_FALSE(missedMoveCard(hinted));
}
