#include <doctest/doctest.hpp>

#include <fstream>
#include <string>
#include <vector>

#include "collections.hpp"
#include "test_support.hpp"

using namespace fcg;
using fcg::test::ScratchDir;

namespace {

// Positions of our own, as an EPD file writes them: a line refused for an illegal move, one for a missing king.
const char* const SUITE = R"(# a suite of our own
2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - bm Qg6; id "Ours.001"; c0 "the queen comes";
r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - am Nxe5; id "Ours.002";

rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - bm Ke2; id "Ours.003";
8/8/8/8/8/8/8/k7 w - - bm Kb1; id "Ours.004";
6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - hmvc 12; fmvn 40; bm Ra8#; id "Ours.005";
)";

// Two games of our own as exercises, a variation in the first; a third whose position has no black king.
const char* const GAMES = R"([Event "Club"]
[Round "3"]
[FEN "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1"]
[SetUp "1"]

{back rank} 1. Ra8# (1. Rd1 h6) *

[Event "Scholar"]

1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# *

[Event "Broken"]
[FEN "8/8/8/8/8/8/8/K7 w - - 0 1"]
[SetUp "1"]

1. Kb1 *
)";

}  // namespace

TEST_CASE("collections: an EPD suite read, its bm and am as moves, the lines left out numbered with their reason") {
    const auto read = readExercisesText(SUITE, "");
    CHECK(read.format == "EPD");
    REQUIRE(read.exercises.size() == 3);
    const auto& first = read.exercises[0];
    CHECK(first.fen == "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1");
    CHECK(first.best == std::vector<std::string>{"g3g6"});
    CHECK(first.name == "Ours.001");
    CHECK(first.comment == "the queen comes");
    CHECK(first.line == 2);
    CHECK(first.judge() == Exercise::Judge::Best);
    CHECK(read.exercises[1].avoid == std::vector<std::string>{"f3e5"});
    CHECK(read.exercises[1].judge() == Exercise::Judge::Avoid);
    CHECK(read.exercises[2].fen == "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 12 40");
    CHECK(read.exercises[2].best == std::vector<std::string>{"a1a8"});
    CHECK(read.count(Exercise::Judge::Best) == 2);

    REQUIRE(read.refused.size() == 2);
    CHECK(read.refused[0] == RefusedLine{5, "“bm Ke2” is not legal in this position"});
    CHECK(read.refused[1] == RefusedLine{6, "the position has no white king"});
}

TEST_CASE("collections: a list of FEN, judged by the engine; positions that are not ones refused") {
    const auto read = readExercisesText(
        "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4\n"
        "8/8/8/8/8/8/8/8 w - - 0 1\n"
        "4k3/8/8/8/8/8/8/4K2P w - - 0 1\n"
        "4k3/8/8/8/8/8/8/R3K3 b - - 0 1\n"
        "4k3/8/8/8/8/8/8/4R1K1 w - - 0 1\n"
        "not a fen at all\n",
        "");
    CHECK(read.format == "FEN");
    REQUIRE(read.exercises.size() == 2);
    CHECK(read.exercises[0].judge() == Exercise::Judge::Engine);
    CHECK(read.exercises[0].fen == "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4");
    REQUIRE(read.refused.size() == 4);
    CHECK(read.refused[0] == RefusedLine{2, "the position has no white king"});
    CHECK(read.refused[1] == RefusedLine{3, "a pawn stands on the first or the last rank"});
    CHECK(read.refused[2] == RefusedLine{5, "the side that does not move is in check"});
    CHECK(read.refused[3] == RefusedLine{6, "it is not a position"});
}

TEST_CASE("collections: PGN games as exercises, a variation another line admitted, a broken position refused") {
    const auto read = readExercisesText(GAMES, "PGN");
    CHECK(read.format == "PGN");
    REQUIRE(read.exercises.size() == 2);
    const auto& club = read.exercises[0];
    CHECK(club.name == "Club 3");
    CHECK(club.comment == "back rank");
    CHECK(club.line == 1);
    CHECK(club.judge() == Exercise::Judge::Lines);
    CHECK(club.lines == std::vector<std::vector<std::string>>{{"a1a8"}, {"a1d1", "h7h6"}});
    const auto& scholar = read.exercises[1];
    CHECK(scholar.name == "Scholar");
    CHECK(scholar.fen == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    REQUIRE(scholar.lines.size() == 1);
    CHECK(scholar.lines[0].size() == 7);
    CHECK(scholar.lines[0].back() == "h5f7");
    REQUIRE(read.refused.size() == 1);
    CHECK(read.refused[0].line == 12);
    CHECK(read.refused[0].why == "the position has no black king");
}

TEST_CASE("collections: kept in the profile with their results and cards, a name each, given back as EPD and PGN") {
    CHECK(collectionId("Win at Chess", {}) == "win-at-chess");
    CHECK(collectionId("Win at Chess", {"win-at-chess"}) == "win-at-chess-2");
    CHECK(collectionId("Club, mardi!", {}) == "club-mardi");
    CHECK(collectionId("   ", {}) == "collection");

    const ScratchDir dir("collections");
    Collection suite;
    suite.id        = "ours";
    suite.name      = "Ours";
    suite.origin    = "ours.epd";
    suite.format    = "EPD";
    suite.imported  = 1'800'000'000;
    suite.review    = true;
    suite.next      = 1;
    suite.exercises = readExercisesText(SUITE, "").exercises;
    suite.results.resize(suite.exercises.size());
    suite.results[0]   = {2, true, 1'800'000'100};
    suite.results[1]   = {1, false, 1'800'000'200};
    suite.cards[1].due = 1'800'086'400;
    Collection games;
    games.id        = "club";
    games.name      = "Club";
    games.format    = "PGN";
    games.exercises = readExercisesText(GAMES, "PGN").exercises;
    games.results.resize(games.exercises.size());
    REQUIRE(writeCollection(dir.path(), suite));
    REQUIRE(writeCollection(dir.path(), games));

    const auto kept = readCollections(dir.path());
    REQUIRE(kept.size() == 2);
    CHECK(kept[0] == games);  // by name
    CHECK(kept[1] == suite);
    CHECK(kept[1].done() == 2);
    CHECK(kept[1].right() == 1);

    // EPD and PGN given back read again as they were.
    const auto epd = readExercisesText(collectionEpd(suite), "EPD");
    REQUIRE(epd.exercises.size() == suite.exercises.size());
    for (std::size_t i = 0; i < epd.exercises.size(); ++i) {
        CHECK(epd.exercises[i].best == suite.exercises[i].best);
        CHECK(epd.exercises[i].avoid == suite.exercises[i].avoid);
        CHECK(epd.exercises[i].name == suite.exercises[i].name);
        CHECK(epd.exercises[i].comment == suite.exercises[i].comment);
    }
    const auto pgn = readExercisesText(collectionPgn(games), "PGN");
    REQUIRE(pgn.exercises.size() == games.exercises.size());
    for (std::size_t i = 0; i < pgn.exercises.size(); ++i) {
        CHECK(pgn.exercises[i].lines == games.exercises[i].lines);
        CHECK(pgn.exercises[i].fen == games.exercises[i].fen);
    }

    CHECK(removeCollection(dir.path(), "club"));
    CHECK(readCollections(dir.path()).size() == 1);
}

TEST_CASE("collections: a file's format from its name") {
    const ScratchDir dir("collections-files");
    std::ofstream(dir / "suite.epd") << SUITE;
    std::ofstream(dir / "games.PGN") << GAMES;
    std::ofstream(dir / "list.txt") << "4k3/8/8/8/8/8/8/4K2R w K - 0 1\n";
    CHECK(readExercisesFile(dir / "suite.epd").format == "EPD");
    CHECK(readExercisesFile(dir / "games.PGN").exercises.size() == 2);
    const auto list = readExercisesFile(dir / "list.txt");
    CHECK(list.format == "FEN");
    CHECK(list.exercises.size() == 1);
}
