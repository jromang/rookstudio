// Guessing the moves, further (#210): a second try offered for a guess worth 0 or 1 and worth a point less, the hints a
// point a step, a tactical move (the only good one) and a losing mistake, the grade (a percent and a word on five
// steps), what a game counts and how guess/games.jsonl keeps it, a line written before these counts read too.
#include <doctest/doctest.hpp>

#include <fstream>
#include <string>
#include <vector>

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

TEST_CASE("guess: a tactical move is the only good one, 1.5 pawns ahead of the next; a losing mistake") {
    // Anderssen–Dufresne, Berlin 1852, White's 20th move: 20.Rxe7+ alone keeps the attack, 20.Be4 is far behind.
    const std::vector<AnalysisLine> lines{line({"e1e7", "c6e7", "a4d7"}, cp(376)), line({"d3e4", "f3f6"}, cp(-610))};
    CHECK(tacticalMove(lines, "e1e7"));
    CHECK_FALSE(tacticalMove(lines, "d3e4"));  // not the engine's best
    // The next move only 1.26 pawns behind: no tactic; a mate ahead of a winning move: one.
    CHECK_FALSE(tacticalMove(std::vector<AnalysisLine>{line({"e1e7"}, cp(376)), line({"d3e4"}, cp(250))}, "e1e7"));
    CHECK(tacticalMove(std::vector<AnalysisLine>{line({"e1e7"}, mate(5)), line({"d3e4"}, cp(450))}, "e1e7"));
    // A single line (a forced move, or MultiPV 1): no tactic.
    CHECK_FALSE(tacticalMove(std::vector<AnalysisLine>{line({"e1e7"}, cp(376))}, "e1e7"));
    CHECK_FALSE(tacticalMove({}, "e1e7"));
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
