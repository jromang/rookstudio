// What "In your lines" and the followed positions keep in the profile (#178): the games seen at the last visits, the
// rule for a database no visit knew, the positions and repertoires followed; and a game put into a repertoire of the
// shelf, its file written, taken back.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/pgn_reader.hpp>
#include <study/repertoire_games.hpp>
#include <study/scan_board.hpp>

#include "repertoire_watch.hpp"
#include "repertoires.hpp"
#include "test_support.hpp"

namespace fs = std::filesystem;
using namespace fcg;
using fcg::test::ScratchDir;

namespace {

std::vector<chess::Move> moves(const std::vector<std::string>& line) {
    chess::Board board;
    std::vector<chess::Move> out;
    for (const auto& san : line) {
        out.push_back(chess::uci::parseSan(board, san));
        board.makeMove<false>(out.back());
    }
    return out;
}

}  // namespace

TEST_CASE("repertoire watch: the games seen at the last visits, kept and read back") {
    const ScratchDir dir("lines-seen");
    CHECK(readLinesSeen(dir.path()) == LinesSeen{});
    LinesSeen seen;
    seen = afterVisit(seen, {{"/a.fcgdb", 120}, {"/b.fcgdb", 7}}, 1000);
    CHECK(seen.seen.at("/a.fcgdb") == 120);
    CHECK(seen.before.empty());
    CHECK(seen.at == 1000);
    // The next visit: the last marks become the visit before's; a database it did not measure keeps its mark.
    seen = afterVisit(seen, {{"/a.fcgdb", 150}}, 2000);
    CHECK(seen.seen.at("/a.fcgdb") == 150);
    CHECK(seen.seen.at("/b.fcgdb") == 7);
    CHECK(seen.before.at("/a.fcgdb") == 120);
    CHECK(seen.before_at == 1000);
    writeLinesSeen(dir.path(), seen);
    CHECK(fs::exists(dir.path() / "repertoires" / "lines-seen.json"));
    CHECK(readLinesSeen(dir.path()) == seen);
    // A file cut short: as if there were none.
    {
        std::ofstream out(dir.path() / "repertoires" / "lines-seen.json", std::ios::binary | std::ios::trunc);
        out << "{\"seen\": {\"/a.fcg";
    }
    CHECK(readLinesSeen(dir.path()) == LinesSeen{});
}

TEST_CASE("repertoire watch: the new games of a database, after its mark, or all of one imported lately") {
    const int64_t now = 1'800'000'000;
    const std::map<std::string, uint64_t> marks{{"/a.fcgdb", 100}};
    CHECK(firstNew(marks, "/a.fcgdb", 130, now - 10, now) == 100);
    // Games deleted since: none new.
    CHECK(firstNew(marks, "/a.fcgdb", 80, now, now) == 80);
    // A database no visit knew: imported these days, all its games; long ago, none; its time not known, none.
    CHECK(firstNew(marks, "/new.fcgdb", 500, now - 3600, now) == 0);
    CHECK(firstNew(marks, "/new.fcgdb", 500, now - LINES_LATELY - 1, now) == 500);
    CHECK(firstNew(marks, "/new.fcgdb", 500, 0, now) == 500);
}

TEST_CASE("repertoire watch: the positions followed and the repertoires followed whole, kept and read back") {
    const ScratchDir dir("followed");
    CHECK(readFollowed(dir.path()) == FollowedPositions{});
    FollowedPositions f;
    f.lines       = {{"e4", "e6", "d4", "d5", "e5", "c5"}, {}};
    f.repertoires = {"French"};
    writeFollowed(dir.path(), f);
    CHECK(readFollowed(dir.path()) == f);
    // The start's key, a line's, and none for a move that is not legal.
    chess::Board board;
    study::ScanBoard scan;
    REQUIRE(scan.set(board));
    CHECK(lineKey({}) == scan.key());
    CHECK(lineKey({"e4", "e6"}) != lineKey({"e4", "e5"}));
    CHECK(lineKey({"d4", "e6", "e4"}) == lineKey({"e4", "e6", "d4"}));
    CHECK_FALSE(lineKey({"e4", "e4"}));
    // A line that does not read is left out.
    {
        std::ofstream out(dir.path() / "followed-positions.json", std::ios::binary | std::ios::trunc);
        out << R"({"positions": [["e4", "Ke7"], ["d4"], 3], "repertoires": ["French", 4]})";
    }
    const auto read = readFollowed(dir.path());
    CHECK(read.lines == std::vector<std::vector<std::string>>{{"d4"}});
    CHECK(read.repertoires == std::vector<std::string>{"French"});
}

TEST_CASE("repertoire watch: a game put into a repertoire of the shelf, its file written, then taken back") {
    const ScratchDir dir("to-repertoire");
    RepertoireShelf shelf(dir.path());
    const auto index = shelf.create("French", chess::Color::BLACK);
    shelf.addLine(index, {}, moves({"e4", "e6", "d4", "d5", "e5", "c5"}));
    const auto before = shelf.entries()[index].lines;
    const auto game   = moves({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "Be2"});
    const auto plan   = study::planAddition(shelf.map(index), game, 10);
    REQUIRE(plan.moves.size() == 4);
    CHECK(plan.own() == 2);
    CHECK(shelf.addGame(index, game, plan) == 4);
    CHECK(shelf.has(index, moves({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3"}),
                    moves({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6"}).back()));
    // Its file holds them: a shelf read again has them.
    {
        RepertoireShelf again(dir.path());
        REQUIRE(again.entries().size() == 1);
        CHECK(again.map(0).size() == shelf.map(index).size());
    }
    // Planned again: nothing new. Taken back: as it was, its file too.
    CHECK(study::planAddition(shelf.map(index), game, 10).empty());
    shelf.restore(index, before);
    RepertoireShelf again(dir.path());
    CHECK(again.map(0).size() == 7);
}
