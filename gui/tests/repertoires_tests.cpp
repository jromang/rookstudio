#include <doctest/doctest.hpp>

#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/pgn_reader.hpp>
#include <study/scan_board.hpp>
#include <tour/pgn_index.hpp>

#include "repertoires.hpp"
#include "test_support.hpp"

namespace fs = std::filesystem;
using namespace fcg;
using fcg::test::readFile;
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

chess::Move next(const std::vector<std::string>& line, const std::string& san) {
    chess::Board board;
    for (const auto& s : line) board.makeMove<false>(chess::uci::parseSan(board, s));
    return chess::uci::parseSan(board, san);
}

}  // namespace

TEST_CASE("repertoires: a line shown on the board, a repertoire's name with quotes and a backslash as its event") {
    CHECK(lineMovetext({"e4", "c5", "Nf3"}) == "1.e4 c5 2.Nf3");
    CHECK(lineMovetext({}).empty());
    // A double quote in the name ended the tag's value there: the rest broke the header (#101).
    const std::string title = R"(Sicilian "Najdorf" \ 6.Bg5)";
    const auto pgn          = linePgn({"e4", "c5", "Nf3", "d6"}, title);
    CHECK(pgn.rfind(R"([Event "Sicilian \"Najdorf\" \\ 6.Bg5"])", 0) == 0);
    // As the Board page reads it: its list of games, then the game.
    std::istringstream in(pgn);
    const auto index = tour::indexPgn(in);
    REQUIRE(index.games.size() == 1);
    CHECK(index.strings[index.games[0].event] == title);
    const auto read = study::readPgnGame(pgn);
    REQUIRE_MESSAGE(read.tree, read.error);
    CHECK(read.error.empty());
    CHECK(read.tree->main.header("Event") == title);
    CHECK(read.tree->main.moves.size() == 4);
}

TEST_CASE("repertoires: made, starred moves added and taken out, kept in their PGN files") {
    const auto profile = fs::temp_directory_path() / "repertoires-profile";
    fs::remove_all(profile);
    fs::create_directories(profile);
    {
        RepertoireShelf shelf(profile);
        CHECK(shelf.entries().empty());
        CHECK(shelf.active() == -1);
        const auto white = shelf.activeOrNew(chess::Color::WHITE);
        CHECK(shelf.entries()[white].name == "White");
        CHECK(shelf.active() == static_cast<int>(white));
        CHECK(shelf.toggle(white, {}, next({}, "e4")));
        CHECK(shelf.toggle(white, moves({"e4", "c5"}), next({"e4", "c5"}, "Nf3")));
        CHECK(shelf.has(white, moves({"e4", "c5"}), next({"e4", "c5"}, "Nf3")));
        CHECK_FALSE(shelf.has(white, moves({"e4", "c5"}), next({"e4", "c5"}, "Nc3")));
        const auto black = shelf.create("Najdorf", chess::Color::BLACK);
        CHECK(shelf.active() == static_cast<int>(black));
        CHECK(shelf.entries()[black].side == chess::Color::BLACK);
        shelf.setActive(static_cast<int>(white));
    }
    {
        RepertoireShelf shelf(profile);
        REQUIRE(shelf.entries().size() == 2);
        REQUIRE(shelf.active() >= 0);
        const auto white = static_cast<std::size_t>(shelf.active());
        CHECK(shelf.entries()[white].name == "White");
        CHECK(shelf.entries()[1 - white].side == chess::Color::BLACK);
        CHECK(shelf.has(white, {}, next({}, "e4")));
        CHECK(shelf.has(white, moves({"e4", "c5"}), next({"e4", "c5"}, "Nf3")));
        // Taken out: the move and what follows it.
        CHECK_FALSE(shelf.toggle(white, {}, next({}, "e4")));
        CHECK_FALSE(shelf.has(white, {}, next({}, "e4")));
        CHECK_FALSE(shelf.has(white, moves({"e4", "c5"}), next({"e4", "c5"}, "Nf3")));
    }
}

TEST_CASE("repertoires: a move starred at a position its lines reach by another order") {
    const auto profile = fs::temp_directory_path() / "repertoires-transposed";
    fs::remove_all(profile);
    RepertoireShelf shelf(profile);
    const auto white = shelf.activeOrNew(chess::Color::WHITE);
    // 1. d4 Nf6 2. c4 e6, a move at a time.
    const std::vector<std::pair<std::vector<std::string>, std::string>> steps = {
        {{}, "d4"}, {{"d4"}, "Nf6"}, {{"d4", "Nf6"}, "c4"}, {{"d4", "Nf6", "c4"}, "e6"}};
    for (const auto& [line, san] : steps) CHECK(shelf.toggle(white, moves(line), next(line, san)));
    // Reached by 1. c4 Nf6 2. d4 e6, the position takes the move where the lines have it already.
    CHECK(shelf.toggle(white, moves({"c4", "Nf6", "d4", "e6"}), next({"c4", "Nf6", "d4", "e6"}, "Nf3")));
    CHECK(shelf.has(white, moves({"d4", "Nf6", "c4", "e6"}), next({"d4", "Nf6", "c4", "e6"}, "Nf3")));
    CHECK(shelf.entries()[white].lines.variations.empty());
    // Taken out from the other order too.
    CHECK_FALSE(shelf.toggle(white, moves({"c4", "Nf6", "d4", "e6"}), next({"c4", "Nf6", "d4", "e6"}, "Nf3")));
    CHECK_FALSE(shelf.has(white, moves({"d4", "Nf6", "c4", "e6"}), next({"d4", "Nf6", "c4", "e6"}, "Nf3")));
}

TEST_CASE("repertoires: one made with its lines, then taken away with its file") {
    const auto profile = fs::temp_directory_path() / "repertoires-made-profile";
    fs::remove_all(profile);
    fs::create_directories(profile);
    const auto read =
        study::readPgnGame("[Event \"Proposed\"]\n[Result \"1-0\"]\n\n1. e4 e5 (1... c5 2. c3) 2. Nf3 *\n");
    REQUIRE(read.tree);
    {
        RepertoireShelf shelf(profile);
        const auto before = shelf.create("Before", chess::Color::BLACK);
        const auto made   = shelf.create("White · main lines", chess::Color::WHITE, *read.tree);
        CHECK(shelf.active() == static_cast<int>(made));
        const auto& e = shelf.entries()[made];
        CHECK(e.side == chess::Color::WHITE);
        CHECK(e.lines.main.header("Event") == "Proposed");
        CHECK(e.lines.main.header("RepertoireSide") == "White");
        CHECK(shelf.has(made, moves({"e4", "c5"}), next({"e4", "c5"}, "c3")));
        CHECK(fs::exists(e.file));
        const auto file = e.file;
        // Taken away: its file deleted, the active one the first left.
        CHECK(shelf.remove(made));
        CHECK_FALSE(fs::exists(file));
        REQUIRE(shelf.entries().size() == 1);
        CHECK(shelf.entries()[0].name == "Before");
        CHECK(shelf.active() == 0);
        CHECK_FALSE(shelf.remove(5));
        // A repertoire before the active one taken away: the active one moves up with it.
        const auto again = shelf.create("Again", chess::Color::WHITE, *read.tree);
        CHECK(again == 1);
        CHECK(shelf.remove(before));
        CHECK(shelf.active() == 0);
        CHECK(shelf.entries()[0].name == "Again");
    }
    RepertoireShelf shelf(profile);
    REQUIRE(shelf.entries().size() == 1);
    CHECK(shelf.entries()[0].name == "Again");
    CHECK(shelf.entries()[0].side == chess::Color::WHITE);
    CHECK(shelf.has(0, {}, next({}, "e4")));
}

TEST_CASE("repertoires: a move marked important, written in its PGN, read back, the mark taken off (#180)") {
    const ScratchDir profile("repertoires-important");
    chess::Board after_e4;
    after_e4.makeMove<false>(chess::uci::parseSan(after_e4, "e4"));
    study::ScanBoard scan;
    REQUIRE(scan.set(after_e4));
    std::string plain;
    {
        RepertoireShelf shelf(profile.path());
        const auto black = shelf.create("French", chess::Color::BLACK);
        REQUIRE(shelf.toggle(black, moves({"e4"}), next({"e4"}, "e6")));
        REQUIRE(shelf.toggle(black, moves({"e4", "e6", "d4"}), next({"e4", "e6", "d4"}, "d5")));
        plain              = readFile(shelf.entries()[black].file);
        const auto changed = shelf.entries()[black].revision;
        CHECK(shelf.setImportant(black, scan.key(), "e6", true));
        CHECK(shelf.entries()[black].revision != changed);
        CHECK(shelf.map(black).at(scan.key())->moves.at(0).important);
        CHECK_FALSE(shelf.setImportant(black, scan.key(), "e6", true));  // already
        CHECK_FALSE(shelf.setImportant(black, scan.key(), "c5", true));  // not played there
        CHECK_FALSE(shelf.setImportant(black + 1, scan.key(), "e6", true));
        CHECK(readFile(shelf.entries()[black].file).find("[%imp]") != std::string::npos);
    }
    {
        RepertoireShelf shelf(profile.path());
        REQUIRE(shelf.entries().size() == 1);
        CHECK(shelf.map(0).at(scan.key())->moves.at(0).important);
        CHECK(shelf.setImportant(0, scan.key(), "e6", false));
        CHECK(readFile(shelf.entries()[0].file) == plain);
    }
}
