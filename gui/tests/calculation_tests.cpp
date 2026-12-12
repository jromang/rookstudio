// Calculation (#211, mockup M27, Calc): the moves and lines typed (numbers or not, checks and mates, the notation's
// letters, a move that cannot be played said where it is), the scores and the good move's threshold, the verdicts,
// the judge on the artboard's exercise (Lichess's puzzle 01FmQ after its first move, CC0: the engine's searches of
// Gaia 4.5.1 as the brief gives them, written by hand), a blind line, the candidates alone, the points and a missed
// exercise, the results and the cards read back, the puzzles of 3 moves or more drawn from a store; and the module
// itself, without App, an exercise typed through its steps to its verdict and its card in the day's review.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>

#include <chess.hpp>
#include <study/game_tree.hpp>
#include <study/puzzles.hpp>

#include "analysis.hpp"
#include "app_context.hpp"
#include "calculation.hpp"
#include "calculation_page.hpp"
#include "collections.hpp"
#include "databases.hpp"
#include "focus_words.hpp"
#include "jobs.hpp"
#include "mistakes.hpp"
#include "mock_engines.hpp"
#include "noon_clock.hpp"
#include "review_queue.hpp"
#include "test_support.hpp"
#include "training.hpp"

using namespace fcg;
using namespace fcg::test;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using fastchess::Score;
using fastchess::ScoreType;

namespace {

// Lichess's puzzle 01FmQ (CC0): the position before White's 32.e7, and after it, Black to play.
constexpr const char* BEFORE = "3r2k1/2B3pp/1Q2Pp2/2b5/P3n3/5N2/2q2PPP/5RK1 w - - 0 32";
constexpr const char* START  = "3r2k1/2B1P1pp/1Q3p2/2b5/P3n3/5N2/2q2PPP/5RK1 b - - 0 32";

Score cp(int v) { return Score{ScoreType::CP, v}; }
// fastchess's scores have no ==.
bool same(const Score& a, const Score& b) { return a.type == b.type && a.value == b.value; }
Score mate(int v) { return Score{ScoreType::MATE, v}; }

chess::Move uci(const chess::Board& board, const char* move) { return chess::uci::uciToMove(board, move); }

std::vector<chess::Move> movesOf(chess::Board board, const std::vector<std::string>& line) {
    std::vector<chess::Move> out;
    for (const auto& u : line) {
        const auto m = chess::uci::uciToMove(board, u);
        out.push_back(m);
        board.makeMove<true>(m);
    }
    return out;
}

std::vector<std::string> split(const std::string& text) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at < text.size()) {
        const auto end = std::min(text.find(' ', at), text.size());
        if (end > at) out.push_back(text.substr(at, end - at));
        at = end + 1;
    }
    return out;
}

// The searches of the artboard's exercise, by the moves from its position: the side to move's score, its line. The
// figures are Gaia 4.5.1's as the brief gives them (32…Qxf2+ mate in 3; 32…Rd1? 33.Qe6+ mates; 32…Bxf2+ −6.85, and
// after 33.Rxf2 Rd1+ 34.Rf1! −6.12), the others alike.
std::map<std::string, std::vector<CalcSearch>> artboardSearches() {
    std::map<std::string, std::vector<CalcSearch>> s;
    s[""]                    = {{mate(3), split("c2f2 f1f2 d8d1 f3e1 d1e1")},
                                {cp(-685), split("c5f2 f1f2 d8d1 f2f1 d1f1 g1f1")},
                                {cp(-700), split("e4f2 f1f2 c5f2 g1f2")},
                                {cp(-760), split("c2b1 f1b1 d8d1 b1d1")},
                                {mate(-3), split("d8d1 b6e6 g8h8 e7e8q c5f8 e8f8")}};
    s["c2f2"]                = {{mate(-2), split("f1f2 d8d1 f3e1 d1e1")}};
    s["c2f2 f1f2"]           = {{mate(2), split("d8d1 f3e1 d1e1")}};
    s["c2f2 f1f2 d8d1"]      = {{mate(-1), split("f3e1 d1e1")}};
    s["c2f2 f1f2 d8d1 f3e1"] = {{mate(1), split("d1e1")}};
    s["d8d1"]                = {{mate(3), split("b6e6 g8h8 e7e8q c5f8 e8f8")}};
    s["d8d1 f1d1"]           = {{mate(2), split("c2d1 f3e1 d1e1")}};
    s["d8d1 f1d1 c2d1"]      = {{mate(-1), split("f3e1 d1e1")}};
    s["d8d1 f1d1 c2d1 f3e1"] = {{mate(1), split("d1e1")}};
    s["c5f2"]                = {{cp(694), split("b6f2 c2f2 f1f2 d8c8")}};  // 33.Qxf2 the best, 33.Rxf2 wins too
    s["c5f2 f1f2"]           = {{cp(-650), split("d8d1 f2f1 d1f1 g1f1")}};
    s["c5f2 f1f2 d8d1"]      = {{cp(612), split("f2f1 d1f1 g1f1")}};
    return s;
}

std::string pathKey(const std::vector<chess::Move>& path) {
    std::string out;
    for (const auto& m : path) out += (out.empty() ? "" : " ") + chess::uci::moveToUci(m, false);
    return out;
}

// The judge given the searches it asks for, one at a time, until it can report: how many it asked.
int drive(CalcJudge& judge, const std::map<std::string, std::vector<CalcSearch>>& searches) {
    int asked = 0;
    while (const auto q = judge.next()) {
        const auto it = searches.find(pathKey(q->path));
        REQUIRE_MESSAGE(it != searches.end(), pathKey(q->path));
        judge.give(q->key, it->second);
        ++asked;
        REQUIRE(asked < 50);
    }
    return asked;
}

// The artboard's answer: three candidates, a line each, a verdict each.
CalcAnswer artboardAnswer() {
    const chess::Board start(START);
    CalcAnswer a;
    a.mode           = CalcMode::Lines;
    a.candidates     = {uci(start, "c2f2"), uci(start, "d8d1"), uci(start, "c5f2")};
    const auto after = [&](const char* first, const std::vector<std::string>& rest) {
        auto b = start;
        b.makeMove<true>(uci(start, first));
        return movesOf(b, rest);
    };
    a.lines    = {after("c2f2", split("f1f2 d8d1 f3e1 d1e1")), after("d8d1", split("f1d1 c2d1 f3e1 d1e1")),
                  after("c5f2", split("f1f2 d8d1"))};
    a.verdicts = {CalcVerdict::Mate, CalcVerdict::Mate, CalcVerdict::Wins};
    return a;
}

}  // namespace

TEST_CASE("calculation: a move typed, with its number, its signs, the notation's letters or English ones") {
    const chess::Board start(START);
    const auto queen = uci(start, "c2f2");
    const auto read  = [&](const char* t, i18n::Language l = i18n::Language::English) {
        return readTypedMove(start, t, l);
    };
    CHECK(read("Qxf2+").move == queen);
    CHECK(read("32...Qxf2+").move == queen);
    CHECK(read("32…Qxf2").move == queen);
    CHECK(read("Qf2").move == queen);  // the capture's x left out
    CHECK(read("Qxf2!?").move == queen);
    CHECK(read("Dxf2+", i18n::Language::French).move == queen);  // the French letters
    CHECK(read("Qxf2+", i18n::Language::French).move == queen);  // English ones read too
    CHECK(read("Rd1").move == uci(start, "d8d1"));
    CHECK(read("Bxf2+").move == uci(start, "c5f2"));
    CHECK(read("Nxf2").move == uci(start, "e4f2"));
    CHECK(read("Qxe8").status == TypedStatus::Illegal);
    CHECK(read("xyz").status == TypedStatus::NotAMove);
    CHECK(read("33.").status == TypedStatus::NotAMove);
    // Two knights for one square: which one, said; named more than it needs, taken.
    const chess::Board knights("7k/8/8/8/8/2N1N3/8/4K3 w - - 0 1");
    const auto both = readTypedMove(knights, "Nd5", i18n::Language::English);
    CHECK(both.status == TypedStatus::Ambiguous);
    CHECK(both.options.size() == 2);
    CHECK(readTypedMove(knights, "Ncd5", i18n::Language::English).move == uci(knights, "c3d5"));
    CHECK(readTypedMove(knights, "N3d5", i18n::Language::English).status == TypedStatus::Ambiguous);
    CHECK(readTypedMove(knights, "Nc3b5", i18n::Language::English).move == uci(knights, "c3b5"));
    // Castling with O or 0; a promotion with its = or not.
    const chess::Board castles("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    CHECK(readTypedMove(castles, "0-0", i18n::Language::English).move == uci(castles, "e1g1"));
    CHECK(readTypedMove(castles, "O-O-O", i18n::Language::English).move == uci(castles, "e1c1"));
    const chess::Board pawn("8/P7/8/8/8/8/8/k6K w - - 0 1");
    CHECK(readTypedMove(pawn, "a8=Q", i18n::Language::English).move == uci(pawn, "a7a8q"));
    CHECK(readTypedMove(pawn, "a8Q+", i18n::Language::English).move == uci(pawn, "a7a8q"));
    CHECK(readTypedMove(pawn, "a8q", i18n::Language::English).move == uci(pawn, "a7a8q"));
    CHECK(readTypedMove(pawn, "a8=N", i18n::Language::English).move == uci(pawn, "a7a8n"));
}

TEST_CASE("calculation: a whole line typed, numbered or not, and the first move that cannot be played") {
    const chess::Board start(START);
    const auto queen = uci(start, "c2f2");
    auto after       = start;
    after.makeMove<true>(queen);
    const auto want = movesOf(after, split("f1f2 d8d1 f3e1 d1e1"));
    for (const char* text : {"33.Rxf2 Rd1+ 34.Ne1 Rxe1#", "Rxf2 Rd1+ Ne1 Rxe1#", "33. Rxf2 Rd1+ 34. Ne1 Rxe1# 0-1",
                             "33.Rxf2 33...Rd1+ 34.Ne1 34…Rxe1#", "  33.Rxf2, Rd1+  34.Ne1 Rxe1  "}) {
        const auto line = readTypedLine(after, text, i18n::Language::English);
        CHECK_MESSAGE(line.ok(), text);
        CHECK_MESSAGE(line.moves == want, text);
    }
    // A move that cannot be played: said, numbered as typed, the moves before it kept.
    const auto wrong = readTypedLine(after, "33.Rxf2 Rd1+ 34.Ne2 Rxe1#", i18n::Language::English);
    CHECK_FALSE(wrong.ok());
    CHECK(wrong.error == "34.Ne2 cannot be played here");
    CHECK(wrong.error_at == 2);
    CHECK(wrong.moves.size() == 2);
    const auto black = readTypedLine(after, "33.Rxf2 Qd1", i18n::Language::English);
    CHECK(black.error == "33…Qd1 cannot be played here");  // the queen was taken
    const auto nothing = readTypedLine(after, "33.Rxf2 zzz", i18n::Language::English);
    CHECK(nothing.error == "“zzz” is not a move");
    // After the mate, nothing more.
    const auto over = readTypedLine(after, "33.Rxf2 Rd1+ 34.Ne1 Rxe1# 35.Kh1", i18n::Language::English);
    CHECK(over.error == "35.Kh1: the game is over before it");
    // The candidate typed again at the line's start: left out.
    const auto again = readTypedLine(after, "32...Qxf2+ 33.Rxf2", i18n::Language::English, &start, queen);
    CHECK(again.ok());
    CHECK(again.repeated);
    CHECK(again.moves.size() == 1);
    // Written back, numbered from Black's move.
    std::vector<chess::Move> all{queen};
    all.insert(all.end(), want.begin(), want.end());
    CHECK(calcLineText(start, all) == "32…Qxf2+ 33.Rxf2 Rd1+ 34.Ne1 Rxe1#");
    CHECK(calcLineText(after, std::vector<std::string>{"f1f2", "d8d1"}) == "33.Rxf2 Rd1+");
}

TEST_CASE("calculation: the scores, the good move within 0.3 pawn, the mates, the verdicts") {
    CHECK(same(parentScore(mate(0)), mate(1)));
    CHECK(same(parentScore(mate(-2)), mate(3)));
    CHECK(same(parentScore(mate(3)), mate(-3)));
    CHECK(same(parentScore(cp(50)), cp(-50)));
    CHECK(same(userScore(mate(0), false), mate(1)));
    CHECK(same(userScore(cp(612), false), cp(-612)));
    CHECK(same(userScore(mate(-3), false), mate(3)));
    CHECK(same(userScore(cp(40), true), cp(40)));
    // Within 0.3 pawn of the best.
    CHECK(keepsResult(cp(100), cp(70)));
    CHECK_FALSE(keepsResult(cp(100), cp(69)));
    CHECK(keepsResult(cp(-30), cp(-60)));
    CHECK(keepsResult(cp(0), mate(4)));
    CHECK_FALSE(keepsResult(cp(0), mate(-4)));
    // A mate keeps the result: any mate when the best mates; when mated, as long a defence.
    CHECK(keepsResult(mate(3), mate(5)));
    CHECK_FALSE(keepsResult(mate(3), cp(900)));
    CHECK(keepsResult(mate(-3), mate(-3)));
    CHECK_FALSE(keepsResult(mate(-3), mate(-2)));
    CHECK(keepsResult(mate(-3), cp(-500)));
    // The opponent's best defence: within 0.3 too, or, winning anyway, another win (33.Rxf2 rather than 33.Qxf2 after
    // 32…Bxf2+); losing, the best defence only.
    CHECK(keepsDefence(cp(694), cp(612)));
    CHECK_FALSE(keepsResult(cp(694), cp(612)));
    CHECK_FALSE(keepsDefence(cp(694), cp(150)));
    CHECK_FALSE(keepsDefence(cp(-300), cp(-800)));
    CHECK_FALSE(keepsDefence(mate(2), cp(900)));
    CHECK(keepsDefence(cp(300), mate(6)));
    // The verdicts, the user's, against the engine's score.
    CHECK(verdictHolds(CalcVerdict::Mate, mate(2)));
    CHECK_FALSE(verdictHolds(CalcVerdict::Mate, cp(900)));
    CHECK(verdictHolds(CalcVerdict::Wins, cp(150)));
    CHECK(verdictHolds(CalcVerdict::Wins, mate(1)));
    CHECK_FALSE(verdictHolds(CalcVerdict::Wins, cp(99)));
    CHECK(verdictHolds(CalcVerdict::Equal, cp(150)));
    CHECK_FALSE(verdictHolds(CalcVerdict::Equal, cp(200)));
    CHECK_FALSE(verdictHolds(CalcVerdict::Equal, mate(5)));
    CHECK(verdictHolds(CalcVerdict::Loses, cp(-612)));
    CHECK(verdictHolds(CalcVerdict::Loses, mate(-1)));
    CHECK_FALSE(verdictHolds(CalcVerdict::None, cp(0)));
    CHECK(engineVerdict(cp(612)) == CalcVerdict::Wins);
    CHECK(engineVerdict(cp(120)) == CalcVerdict::Equal);
    CHECK(engineVerdict(cp(160)) == CalcVerdict::Wins);
    CHECK(engineVerdict(mate(-2)) == CalcVerdict::Loses);
    CHECK(engineVerdict(mate(1)) == CalcVerdict::Mate);
    CHECK(calcScoreText(cp(-612)) == "-6.12");
    CHECK(calcScoreText(mate(3)) == "mate in 3");
    CHECK(calcVerdictName(CalcVerdict::Wins, chess::Color::BLACK) == "Black wins");
    for (const auto v :
         {CalcVerdict::None, CalcVerdict::Mate, CalcVerdict::Wins, CalcVerdict::Equal, CalcVerdict::Loses})
        CHECK(calcVerdictOf(calcVerdictKey(v)) == v);
}

TEST_CASE("calculation: the judge follows the artboard's three lines to their verdicts and points") {
    const chess::Board start(START);
    CalcJudge judge(start, artboardAnswer());
    // Ahead, each move taken as right: the position, four of each mate's line, three of the third.
    CHECK(judge.ahead().size() == 12);
    CHECK(judge.next()->path.empty());
    CHECK(judge.next()->lines == CALC_ROOT_LINES);
    // Searched as the lines go: the second stops at its first move, its later positions never asked.
    CHECK(drive(judge, artboardSearches()) == 10);
    REQUIRE(judge.done());
    const auto r = judge.report();
    // The candidates: the only good move found, and it is the best.
    REQUIRE(r.candidates.size() == 3);
    CHECK(r.candidates[0].good);
    CHECK(r.candidates[0].best);
    CHECK(same(r.candidates[0].score, mate(3)));
    CHECK_FALSE(r.candidates[1].good);
    CHECK_FALSE(r.candidates[2].good);
    CHECK(same(r.candidates[2].score, cp(-685)));
    CHECK(r.good == std::vector<std::string>{"c2f2"});
    CHECK(r.candidate_points == 2);
    CHECK(r.candidate_max == 2);
    // 32…Qxf2+ right to the mate: all three points.
    REQUIRE(r.lines.size() == 3);
    CHECK(r.lines[0].complete);
    CHECK(r.lines[0].ends);
    CHECK(r.lines[0].verdict_right);
    CHECK(r.lines[0].points == 3);
    // 32…Rd1: White does not take, it mates; the line stops at its first move, an opponent's.
    CHECK_FALSE(r.lines[1].complete);
    REQUIRE(r.lines[1].stop);
    CHECK(*r.lines[1].stop == 0);
    CHECK_FALSE(r.lines[1].stop_user);
    CHECK(r.lines[1].engine == CalcVerdict::Loses);
    CHECK_FALSE(r.lines[1].verdict_right);
    CHECK(r.lines[1].points == 0);
    // 32…Bxf2+ 33.Rxf2 Rd1+: right, but White holds (34.Rf1!): not the user's verdict.
    CHECK(r.lines[2].complete);
    CHECK_FALSE(r.lines[2].ends);
    CHECK(same(r.lines[2].at, cp(-612)));
    CHECK(r.lines[2].engine == CalcVerdict::Loses);
    CHECK_FALSE(r.lines[2].verdict_right);
    CHECK(r.lines[2].correct == 2);
    CHECK(r.lines[2].points == 0);
    // The points: 5 of 11 (the artboard's scale, 3 a line at most), under half: missed.
    CHECK(r.line_points == 3);
    CHECK(r.line_max == 9);
    CHECK(r.points == 5);
    CHECK(r.max == 11);
    CHECK(r.missed());
    // What the verdict says.
    CHECK(calcPointsText(r.points, r.max) == "5 points of 11");
    CHECK(calcPartsText(r) == "candidates 2 of 2 · lines 3 of 9");
    const auto candidates = calcCandidatesText(start, r);
    CHECK_MESSAGE(candidates.find("You found the only good move, 32…Qxf2+ (mate in 3).") != std::string::npos,
                  candidates);
    CHECK_MESSAGE(candidates.find("32…Rd1, and White mates") != std::string::npos, candidates);
    CHECK_MESSAGE(candidates.find("32…Bxf2+ -6.85") != std::string::npos, candidates);
    CHECK_MESSAGE(candidates.find("The engine sees no other move within 0.3 pawn of the best.") != std::string::npos,
                  candidates);
    CHECK(calcLineTitle(start, r.lines[0], r.mode) ==
          "32…Qxf2+ 33.Rxf2 Rd1+ 34.Ne1 Rxe1# · right to the end · 3 points");
    CHECK(calcLineTitle(start, r.lines[1], r.mode) == "32…Rd1 · your line stops at 33.Rxd1 · 0 points");
    CHECK(calcLineTitle(start, r.lines[2], r.mode) == "32…Bxf2+ 33.Rxf2 Rd1+ · right, but not your verdict · 0 points");
    const auto stopped = calcLineExplanation(start, r.lines[1], r.mode);
    CHECK_MESSAGE(stopped.find("White does not take: 33.Qe6+ Kh8 34.e8=Q+ Bf8 35.Qxf8#.") != std::string::npos,
                  stopped);
    CHECK_MESSAGE(stopped.find("You expected the capture; the best defence is a check.") != std::string::npos, stopped);
    CHECK_MESSAGE(stopped.find("You thought: mate.") != std::string::npos, stopped);
    const auto held = calcLineExplanation(start, r.lines[2], r.mode);
    CHECK_MESSAGE(held.find("34.Rf1 Rxf1+ 35.Kxf1, -6.12 for Black.") != std::string::npos, held);
    CHECK_MESSAGE(held.find("You thought: Black wins.") != std::string::npos, held);
    CHECK(calcLineExplanation(start, r.lines[0], r.mode).rfind("Checkmate.", 0) == 0);
    // The positions where each verdict was weighed.
    CHECK(calcLineEnd(r.lines[1], r.mode).size() == 1);
    CHECK(calcLineEnd(r.lines[2], r.mode).size() == 3);
    // A hint takes a point off the total.
    auto hinted  = artboardAnswer();
    hinted.hints = 2;
    CalcJudge again(start, hinted);
    again.take(judge);
    REQUIRE(again.done());
    CHECK(again.report().points == 3);
    CHECK(calcPartsText(again.report()) == "candidates 2 of 2 · lines 3 of 9 · 2 hints −2");
}

TEST_CASE("calculation: a line's opponent move within 0.3 pawn of the best defence, or not") {
    const chess::Board start;  // the usual position, White the user
    const auto run = [&](int after_e5) {
        CalcAnswer a;
        a.mode       = CalcMode::Lines;
        a.candidates = {uci(start, "e2e4")};
        auto b       = start;
        b.makeMove<true>(a.candidates[0]);
        a.lines    = {movesOf(b, split("e7e5 g1f3"))};
        a.verdicts = {CalcVerdict::Equal};
        std::map<std::string, std::vector<CalcSearch>> s;
        s[""]               = {{cp(30), split("e2e4 e7e5")},
                               {cp(25), split("d2d4 d7d5")},
                               {cp(20), split("g1f3 d7d5")},
                               {cp(10), split("c2c4 e7e5")},
                               {cp(-20), split("e2e3 e7e5")}};
        s["e2e4"]           = {{cp(-30), split("c7c5 g1f3")}};
        s["e2e4 e7e5"]      = {{cp(after_e5), split("g1f3 b8c6")}};
        s["e2e4 e7e5 g1f3"] = {{cp(-40), split("b8c6 f1b5")}};
        CalcJudge judge(start, a);
        drive(judge, s);
        return judge.report();
    };
    // 1…e5 gives White +0.50 where 1…c5 gives +0.30: within 0.3, a best defence; the line goes on to its end.
    const auto close = run(50);
    REQUIRE(close.lines.size() == 1);
    CHECK(close.lines[0].complete);
    CHECK(close.lines[0].correct == 2);
    CHECK(close.lines[0].verdict_right);
    CHECK(close.lines[0].points == 2);
    // The candidates: one of the four good moves, the best; the others named.
    CHECK(close.good.size() == 4);
    CHECK(close.candidate_points == 2);
    CHECK(close.candidate_max == 5);
    const auto text = calcCandidatesText(start, close);
    CHECK_MESSAGE(text.find("You found 1 of the 4 good moves: 1.e4 (+0.30).") != std::string::npos, text);
    CHECK_MESSAGE(text.find("The other good moves: 1.d4 (+0.25), 1.Nf3 (+0.20), 1.c4 (+0.10).") != std::string::npos,
                  text);
    // +0.70: Black's 1…e5 is no best defence any more: the line stops there, at the opponent's move.
    const auto beyond = run(70);
    REQUIRE(beyond.lines[0].stop);
    CHECK(*beyond.lines[0].stop == 0);
    CHECK_FALSE(beyond.lines[0].stop_user);
    CHECK(beyond.lines[0].points == 0);
    CHECK(beyond.lines[0].engine_line.front() == "c7c5");
}

TEST_CASE("calculation: a blind line from the start, and the candidates alone") {
    const chess::Board start(START);
    const auto searches = artboardSearches();
    CalcAnswer blind;
    blind.mode     = CalcMode::Blind;
    blind.lines    = {movesOf(start, split("c2f2 f1f2 d8d1 f3e1 d1e1"))};
    blind.verdicts = {CalcVerdict::Mate};
    CalcJudge judge(start, blind);
    drive(judge, searches);
    const auto r = judge.report();
    CHECK(r.candidate_points == 2);
    CHECK(r.candidate_max == 2);
    REQUIRE(r.lines.size() == 1);
    CHECK(r.lines[0].points == 3);
    CHECK(r.points == 5);
    CHECK(r.max == 5);
    CHECK_FALSE(r.missed());
    CHECK(calcCandidatesText(start, r) == "Your first move, 32…Qxf2+ (mate in 3), is the best.");
    // The candidates alone: two that are not good.
    CalcAnswer only;
    only.mode       = CalcMode::Candidates;
    only.candidates = {uci(start, "c5f2"), uci(start, "d8d1")};
    CalcJudge weighed(start, only);
    CHECK(drive(weighed, searches) == 1);  // their scores are the position's lines
    const auto w = weighed.report();
    CHECK(w.lines.empty());
    CHECK(w.points == 0);
    CHECK(w.max == 2);
    CHECK(calcPartsText(w) == "candidates 0 of 2");
    const auto text = calcCandidatesText(start, w);
    CHECK_MESSAGE(text.rfind("None of your candidates is good: the best is 32…Qxf2+ (mate in 3).", 0) == 0, text);
}

TEST_CASE("calculation: the results and the cards kept in the profile and read back") {
    ScratchDir dir("calculation_profile");
    const auto e = positionExercise(BEFORE, "e6e7", "A position");
    REQUIRE(e);
    CHECK(e->board().getFen() == START);
    CHECK(e->side() == chess::Color::BLACK);
    CHECK(calcExerciseOf(calcExerciseJson(*e)) == *e);
    CalcJudge judge(e->board(), artboardAnswer());
    drive(judge, artboardSearches());
    const auto report = judge.report();
    const auto first  = calcResultOf(*e, report, 1000, 95000, false);
    CHECK(first.points == 5);
    CHECK(first.max == 11);
    CHECK(first.found == 1);
    CHECK(first.best);
    CHECK(first.lines == 3);
    CHECK_FALSE(first.solved);
    auto second   = first;
    second.at     = 2000;
    second.points = 9;
    second.solved = true;
    second.review = true;
    second.hints  = 1;
    second.themes = {"mateIn3", "pin"};
    appendCalcResult(dir.path(), first);
    appendCalcResult(dir.path(), second);
    const auto read = readCalcResults(dir.path());
    REQUIRE(read.size() == 2);
    CHECK(read[0] == first);
    CHECK(read[1] == second);
    const auto t = calcTotals(read);
    CHECK(t.tried == 2);
    CHECK(t.solved == 1);
    CHECK(t.points == 14);
    // A missed exercise's card: due once the training day ends, read back, graded by the next answer.
    const NoonClock clock;
    const auto now  = clock.now();
    const auto day  = trainingDay(now);
    const auto card = missedCalcCard(*e, now, day.end, trainingScheduler());
    CHECK(card.card.due > day.end);
    std::map<std::string, CalcCard> cards{{e->id, card}};
    REQUIRE(writeCalcCards(dir.path(), cards));
    const auto again = readCalcCards(dir.path());
    REQUIRE(again.size() == 1);
    CHECK(again.at(e->id) == card);
    CHECK(calcCardsDue(again, day.end).empty());
    CHECK(calcCardsDue(again, day.end + study::fsrs::DAY).size() == 1);
    CHECK(calcRating(report) == study::fsrs::Rating::Again);
    CalcReport good;
    good.points = 5;
    good.max    = 5;
    CHECK(calcRating(good) == study::fsrs::Rating::Good);
    good.hints = 1;
    CHECK(calcRating(good) == study::fsrs::Rating::Hard);
    // The part's choice.
    CalcChoice c;
    c.from       = CalcSource::Collection;
    c.collection = "my-set";
    c.mode       = CalcMode::Blind;
    REQUIRE(writeCalcChoice(dir.path(), c));
    CHECK(readCalcChoice(dir.path()) == c);
}

TEST_CASE("calculation: the puzzles of 3 moves or more for the solver, drawn from the store") {
    ScratchDir dir("calculation_store");
    study::Puzzle p;
    p.id     = "01FmQ";
    p.fen    = BEFORE;
    p.moves  = split("e6e7 c2f2 f1f2 d8d1 f3e1 d1e1");
    p.rating = 1643;
    CHECK(puzzleSolverMoves(p) == 3);
    CHECK(calcPuzzle(p));
    auto short_one  = p;
    short_one.moves = split("e6e7 c2f2 f1f2 d8d1");
    CHECK(puzzleSolverMoves(short_one) == 2);
    CHECK_FALSE(calcPuzzle(short_one));
    auto broken  = p;
    broken.moves = split("e6e7 c2f2 f1f2 d8d1 f3e2 d1e1");
    CHECK_FALSE(calcPuzzle(broken));
    const auto e = puzzleExercise(p);
    REQUIRE(e);
    CHECK(e->id == "lichess:01FmQ");
    CHECK(e->title == "Lichess 01FmQ (CC0) · 1643");
    CHECK(e->board().getFen() == START);
    CHECK(e->solution.size() == 5);
    // A store with a long puzzle and short ones near the same rating: only the long one is drawn.
    study::PuzzleBuilder builder(dir.path() / "build");
    builder.line("PuzzleId,FEN,Moves,Rating,RatingDeviation,Popularity,NbPlays,Themes,GameUrl,OpeningTags,DailyDate");
    builder.line(
        fmt::format("01FmQ,{},e6e7 c2f2 f1f2 d8d1 f3e1 d1e1,1643,75,90,500,long mateIn3 pin,"
                    "https://lichess.org/abcdefgh#63,,",
                    BEFORE));
    builder.line(
        fmt::format("00srt,{},e6e7 c2f2 f1f2 d8d1,1650,75,90,500,short crushing,"
                    "https://lichess.org/abcdefgi#63,,",
                    BEFORE));
    builder.line(
        "00one,6k1/5ppp/8/8/8/8/5PPP/R5K1 b - - 0 1,g8f8 a1a8,1640,75,90,500,oneMove mateIn1,"
        "https://lichess.org/abcdefgj#2,,");
    const auto file = study::nextPuzzleStore(dir.path());
    REQUIRE(builder.finish(file, "2026-11-01") == "");
    const study::PuzzleStore store(file);
    for (uint64_t seed = 1; seed <= 5; ++seed) {
        const auto picked = pickCalcPuzzle(store, 1640, {}, seed);
        REQUIRE(picked);
        CHECK(picked->id == "01FmQ");
        CHECK(std::find(picked->themes.begin(), picked->themes.end(), "pin") != picked->themes.end());
    }
    CHECK_FALSE(pickCalcPuzzle(store, 1640, {"01FmQ"}, 1));  // tried already: none left
}

namespace {

// What the module asks of App, answered by the test: the profile of a scratch folder, a Board taken that keeps the
// game it is given, a Training page that only remembers what it was told, no engine (the searches given by hand).
class FakeApp final : public CalculationContext {
   public:
    explicit FakeApp(const fs::path& profile) : profile_(profile), shelf_(jobs_, profile) {}

    int frame() const override { return 0; }
    double seconds() const override { return seconds_; }
    bool shortcutPressed(int) const override { return false; }
    bool scripted() const override { return false; }
    fs::path profileDir() const override { return profile_; }
    DatabaseShelf& shelf() override { return shelf_; }
    void toast(const std::string& text) override { toasts.push_back(text); }
    JobGroup& jobs() override { return jobs_; }
    int64_t now() const override { return clock_.now() + later; }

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

    const EngineEntry* analysisEngine() override { return engine ? &*engine : nullptr; }
    const AnalysisSettings& analysisSettings() override { return analysis_; }
    std::map<std::string, std::size_t> mistakeKinds(uint32_t) override { return {}; }
    std::vector<const MistakeExercise*> mistakeExercises() override { return {}; }
    std::shared_ptr<const study::PuzzleStore> puzzleStore() const override { return nullptr; }
    int puzzleLevel() override { return 1500; }
    const std::vector<Collection>& exerciseCollections() override { return collections; }

    std::vector<std::string> toasts;
    std::vector<bool> given_back;
    int taken = 0, left = 0;
    std::string board_title;
    ReplayGame game;
    int ply   = 0;
    bool flip = false, live_game = false;
    std::optional<TrainingPart> training_part;
    std::vector<Collection> collections;
    std::optional<EngineEntry> engine;
    int64_t later   = 0;
    double seconds_ = 100;

   private:
    fs::path profile_;
    JobGroup jobs_;
    NoonClock clock_;
    DatabaseShelf shelf_;
    TrainingSettings settings_;
    AnalysisSettings analysis_;
};

void setEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

struct ScopedEnv {
    const char* name;
    ScopedEnv(const char* n, const char* value) : name(n) { setEnv(n, value); }
    ~ScopedEnv() { setEnv(name, nullptr); }
};

// The random mover as an analysis engine (FCG_MOCK_ANALYSIS): its lines at once, scored by material.
EngineEntry mockEngine() {
    EngineEntry e;
    e.name     = "Mock";
    e.cmd      = randomMover();
    e.protocol = "uci";
    return e;
}

void word(CalculationPage& page, const std::string& w) {
    FocusWords words(w);
    page.addFocusWords(words, w);
    REQUIRE_MESSAGE(words.applied(), w);
}

// The verdict's searches given to the page as its judge asks for them.
void giveSearches(CalculationPage& page) {
    const auto searches = artboardSearches();
    REQUIRE(page.session());
    CalcJudge judge(page.session()->exercise.board(), page.answer());
    while (const auto q = judge.next()) {
        const auto it = searches.find(pathKey(q->path));
        REQUIRE_MESSAGE(it != searches.end(), pathKey(q->path));
        judge.give(q->key, it->second);
        page.giveSearch(q->key, it->second);
    }
}

}  // namespace

TEST_CASE("calculation: the module without App, an exercise through its three steps, its card in the day's review") {
    ScratchDir dir("calculation_page");
    FakeApp app(dir.path());
    CalculationPage page(app);
    CHECK(page.part().place == TrainingPart::Calculation);
    CHECK(page.reviewKind() == ReviewKind::Calculation);
    CHECK(reviewKinds().back() == ReviewKind::Calculation);
    CHECK_FALSE(page.onBoard());
    // Without the puzzles' database nor an engine, the part's Start says why; a position still starts by its word.
    CHECK_FALSE(page.start());
    CHECK_FALSE(page.startError().empty());
    word(page, std::string("calc-fen=") + BEFORE + ";e6e7");
    REQUIRE(page.onBoard());
    const auto& r = *page.session();
    CHECK(app.taken == 1);
    CHECK(app.flip);  // seen from Black, who plays
    CHECK(app.ply == 1);
    CHECK(app.game.moves.size() == 1);  // 32.e7, the last move shown
    CHECK(r.step == CalcRun::Step::Candidates);
    CHECK(page.hidesAids());
    // Step 1: the candidates, each once, five at most; one taken away and given back.
    const chess::Board start(START);
    CHECK(page.addCandidate(uci(start, "c2f2")));
    CHECK_FALSE(page.addCandidate(uci(start, "c2f2")));
    CHECK(app.toasts.back() == "Already among your candidates.");
    CHECK(page.addCandidate(uci(start, "d8d1")));
    CHECK(page.addCandidate(uci(start, "e4f2")));
    page.removeCandidate(2);
    CHECK(page.addCandidate(uci(start, "c5f2")));
    CHECK(r.candidates.size() == 3);
    CHECK(app.ply == 1);  // the board never moved
    REQUIRE(page.candidatesIn());
    CHECK(r.step == CalcRun::Step::Lines);
    // Step 2: the lines typed; a line to a mate says its verdict; an illegal move holds the check.
    page.setLine(0, "33.Rxf2 Rd1+ 34.Ne1 Rxe1#");
    CHECK(r.lines[0].verdict == CalcVerdict::Mate);
    page.setLine(1, "33.Rxd1 Qxd1+ 34.Ne1 Qxe1#", CalcVerdict::Mate);
    page.setLine(2, "33.Rxf2 Rd1+ 34.Ne2", CalcVerdict::Wins);
    CHECK(r.lines[2].read.error == "34.Ne2 cannot be played here");
    CHECK_FALSE(page.check());
    page.setLine(2, "33.Rxf2 Rd1+");
    // The end of a line on the board, then the exercise again.
    page.showLineEnd(0);
    CHECK(app.ply == 6);
    page.showExercise();
    CHECK(app.ply == 1);
    REQUIRE(page.check());
    CHECK(r.step == CalcRun::Step::Checking);
    CHECK_FALSE(r.error.empty());  // no engine: said
    page.backToLines();
    CHECK(r.step == CalcRun::Step::Lines);
    REQUIRE(page.check());
    // Step 3: the verdict, from the searches given.
    giveSearches(page);
    REQUIRE(r.step == CalcRun::Step::Verdict);
    CHECK_FALSE(page.hidesAids());
    CHECK(r.report.points == 5);
    CHECK(r.report.max == 11);
    // Kept: its line of the results, its card (missed), read back by another module.
    CHECK(page.results().size() == 1);
    CHECK(readCalcResults(dir.path() / "calculation").size() == 1);
    CHECK(page.cards().size() == 1);
    CalculationPage other(app);
    REQUIRE(other.results().size() == 1);
    CHECK(other.results().back().points == 5);
    CHECK(other.cards().size() == 1);
    CHECK(page.reviewCount().due == 0);
    CHECK(page.reviewCount().tomorrow == 1);
    // The next day: the card due, asked again in the day's review, solved this time (a blind line would not do: the
    // review asks the candidates then the lines).
    page.closeSession(true);
    CHECK_FALSE(page.onBoard());
    app.later = study::fsrs::DAY;
    CHECK(page.reviewCount().due == 1);
    CHECK(page.dueWords(1) == "missed calculation exercise");
    REQUIRE(page.startReviewStep(0));
    REQUIRE(page.session());
    CHECK(page.session()->review);
    CHECK(page.addCandidate(uci(start, "c2f2")));
    REQUIRE(page.candidatesIn());
    page.setLine(0, "Rxf2 Rd1+ Ne1 Rxe1#");
    REQUIRE(page.check());
    giveSearches(page);
    REQUIRE(page.session()->step == CalcRun::Step::Verdict);
    CHECK(page.session()->report.points == 5);
    CHECK(page.session()->report.max == 5);
    CHECK(page.reviewCount().due == 0);  // graded, not due again today
    CHECK(page.results().size() == 2);
    CHECK(page.results().back().review);
    page.nextExercise();
    CHECK(page.session()->step == CalcRun::Step::End);
    page.closeSession(true);
    // A live game on Lichess: locked.
    app.live_game = true;
    CHECK_FALSE(page.startExercise(*positionExercise(BEFORE, "e6e7", "A position"), CalcMode::Lines));
}

TEST_CASE("calculation: a blind line typed from the start, and the hints that cost a point") {
    ScratchDir dir("calculation_blind");
    FakeApp app(dir.path());
    CalculationPage page(app);
    word(page, std::string("calc-fen=") + BEFORE + ";e6e7;blind");
    REQUIRE(page.onBoard());
    const auto& r = *page.session();
    CHECK(r.step == CalcRun::Step::Lines);
    CHECK(r.lines.size() == 1);
    CHECK_FALSE(page.addCandidate(uci(chess::Board(START), "c2f2")));  // no candidates in a blind line
    // The ladder: the moment and the idea only, once the engine's search of the position is in.
    CHECK_FALSE(page.hintOffered());
    const auto searches = artboardSearches();
    page.giveSearch(chess::Board(START).hash(), searches.at(""));
    REQUIRE(page.hintOffered());
    page.hint();
    CHECK(r.ladder.climbed == 1);
    CHECK_FALSE(r.ladder.piece);
    CHECK_FALSE(r.ladder.move);
    word(page, "calc-script=line0=32...Qxf2+ 33.Rxf2 Rd1+ 34.Ne1 Rxe1#|mate;check");
    CHECK(r.step == CalcRun::Step::Checking);
    giveSearches(page);
    REQUIRE(r.step == CalcRun::Step::Verdict);
    CHECK(r.report.points == 5 - r.ladder.climbed);
    CHECK(r.report.max == 5);
    CHECK(r.report.hints == r.ladder.climbed);
    CHECK(calcPartsText(r.report) == "first move 2 of 2 · lines 3 of 3 · 1 hint −1");
}

TEST_CASE("calculation: a collection's exercise checked by an engine, searched ahead while the lines are typed") {
    ScopedEnv analysis("FCG_MOCK_ANALYSIS", "1");
    ScratchDir dir("calculation_engine");
    FakeApp app(dir.path());
    app.engine = mockEngine();
    Collection set;
    set.id   = "my-set";
    set.name = "My set";
    Exercise one;
    one.fen = START;
    set.exercises.push_back(one);
    set.results.resize(1);
    app.collections.push_back(set);
    CalculationPage page(app);
    CalcChoice c;
    c.from       = CalcSource::Collection;
    c.collection = "my-set";
    page.setChoice(c);
    REQUIRE(page.start());
    const auto& r = *page.session();
    CHECK(r.exercise.id == "collection:my-set#0");
    CHECK(r.exercise.title == "My set · exercise 1");
    CHECK(app.ply == 0);  // no move before it
    // The position searched at once, while the candidates are typed: its ladder of hints then.
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return r.searches.contains(chess::Board(START).hash());
        },
        60s));
    CHECK(r.ladder_made);
    const chess::Board start(START);
    REQUIRE(page.addCandidate(uci(start, "c2f2")));
    REQUIRE(page.addCandidate(uci(start, "c5f2")));
    REQUIRE(page.candidatesIn());
    page.setLine(0, "33.Rxf2 Rd1+ 34.Ne1 Rxe1#");
    page.setLine(1, "33.Rxf2 Rd1+", CalcVerdict::Wins);
    // A moment without typing: the lines' positions searched ahead, before the check.
    app.seconds_ += 5;
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return r.searches.size() >= 5;
        },
        60s));
    REQUIRE(page.check());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return r.step == CalcRun::Step::Verdict;
        },
        60s));
    CHECK(r.error.empty());
    CHECK(r.report.lines.size() == 2);
    CHECK(r.report.candidates.size() == 2);
    CHECK(r.report.max >= 2 + 6);
    REQUIRE(page.results().size() == 1);
    CHECK(page.results().back().source == CalcSource::Collection);
    // The next exercise of the collection: the same one, the only one, tried already.
    page.nextExercise();
    REQUIRE(page.session());
    CHECK(page.session()->step == CalcRun::Step::Candidates);
    CHECK(page.session()->candidates.empty());
    page.closeSession(true);
}
