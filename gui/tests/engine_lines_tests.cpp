// The analysis's lines beyond its search (#198, #202): the moves left out, what each move does, the lines as text,
// how hard the position is by the lines.

#include <doctest/doctest.hpp>

#include <algorithm>

#include "analysis.hpp"
#include "engine_lines.hpp"

using namespace fcg;

namespace {

AnalysisLine lineOf(int cp, std::vector<std::string> pv, int depth = 20) {
    AnalysisLine l;
    l.score    = fastchess::Score{fastchess::ScoreType::CP, cp};
    l.pv       = std::move(pv);
    l.depth    = depth;
    l.seldepth = depth + 10;
    return l;
}

// The French game of the mockup, before 8.h4.
const char* kFrench = "rnbq1rk1/pppnbppp/4p3/3pP3/3P4/2PB1N2/PP3PPP/RNBQK2R w KQ - 1 8";

}  // namespace

TEST_CASE("engine lines: a search kept to the moves but some") {
    const chess::Board board(kFrench);
    CHECK(searchMovesWithout(board, {}).empty());
    const auto rest = searchMovesWithout(board, {"h2h4"});
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    CHECK(rest.size() + 1 == legal.size());
    CHECK(std::find(rest.begin(), rest.end(), "h2h4") == rest.end());
    CHECK(std::find(rest.begin(), rest.end(), "c1e3") != rest.end());

    SearchLimit limit;
    limit.searchmoves = {"c1e3", "b1d2"};
    CHECK(goCommand(limit) == "go infinite searchmoves c1e3 b1d2");
    limit.movetime_ms = 2000;
    CHECK(goCommand(limit) == "go movetime 2000 searchmoves c1e3 b1d2");

    AnalysisPosition p{std::string(chess::constants::STARTPOS), {"e2e4", "e7e5"}, false};
    CHECK(positionBoard(p).getFen() == "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2");
}

TEST_CASE("engine lines: what a move does") {
    const chess::Board board(kFrench);
    // 8.h4 makes a new threat: Bxh7+ (the Greek gift), which it did not threaten before.
    CHECK(moveDoes(board, lineOf(231, {"h2h4"}), 0).find("threatens") == std::string::npos);
    // A knight put where a bishop takes it.
    CHECK(moveDoes(board, lineOf(-209, {"f3g5", "e7g5"}), 440) == "puts the knight en prise (8…Bxg5)");
    // A capture with check, refuted further on.
    CHECK(moveDoes(board, lineOf(-207, {"d3h7", "g8h7", "f3g5", "e7g5"}), 438) ==
          "capture, check, refuted by 8…Kxh7 9.Ng5+ Bxg5");
    CHECK(moveDoes(board, lineOf(105, {"e1g1"}), 126) == "castles");

    // A queen move that threatens mate.
    const chess::Board scholar("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/8/PPPP1PPP/RNBQK1NR w KQkq - 2 3");
    CHECK(moveDoes(scholar, lineOf(0, {"d1h5"}), 0) == "threatens mate (4.Qxf7#)");
}

TEST_CASE("engine lines: the lines as text") {
    const chess::Board board(kFrench);
    std::vector<AnalysisLine> lines{lineOf(231, {"h2h4", "f7f5", "f3g5"}), lineOf(124, {"c1e3", "c7c5"})};
    lines.front().depth    = 24;
    lines.front().seldepth = 38;
    const auto text        = linesText("Gaia", board, lines, {}, true);
    CHECK(text == std::string("Gaia · depth 24/38 · ") + kFrench + "\n+2.31  8.h4 f5 9.Ng5\n+1.24  8.Be3 c5\n");
    const auto without = linesText("Gaia", board, {lines[1]}, {"h2h4"}, true);
    CHECK(without.find("without 8.h4\n") != std::string::npos);
    // Black to move: the scores stay White's.
    const chess::Board black("rnbq1rk1/pppnbppp/4p3/3pP3/3P3P/2PB1N2/PP3PP1/RNBQK2R b KQ - 0 8");
    const auto after = linesText("Gaia", black, {lineOf(-250, {"f7f5"})}, {}, true);
    CHECK(after.find("+2.50  8...f5") != std::string::npos);
}

TEST_CASE("engine lines: how hard the position is by the lines shown") {
    const chess::Board board(kFrench);
    std::vector<AnalysisLine> lines{lineOf(231, {"h2h4"}), lineOf(124, {"c1e3"}), lineOf(122, {"b1d2"})};
    const std::vector<std::pair<int, fastchess::Score>> depths{{6, {fastchess::ScoreType::CP, 200}},
                                                               {24, {fastchess::ScoreType::CP, 231}}};
    const auto d = linesDifficulty(board, lines, depths, false);
    REQUIRE(d);
    CHECK(d->level == commentary::Sharpness::Sharp);
    CHECK(d->holding == 1);
    CHECK(std::string(sharpnessWord(d->level)) == "sharp");
    CHECK(difficultySaid(board, lines, *d, false) ==
          "For White, to move: 1 move holds of the 3 shown, 8.h4; the next one gives back 1.07 (8.Be3). The "
          "evaluation steady (0.31 between depths 6 and 24).");
    CHECK_FALSE(linesDifficulty(board, {}, depths, false));
}
