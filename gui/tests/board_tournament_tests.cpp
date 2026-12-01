// A tournament from the Board's position (#153): its openings, and the PGN book the setup is given.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <initializer_list>
#include <string>
#include <vector>

#include <chess.hpp>

#include <game/book/pgn_reader.hpp>
#include <study/game_tree.hpp>

#include "board_tournament.hpp"
#include "test_support.hpp"

using namespace fcg;
using fcg::test::ScratchDir;
namespace fs = std::filesystem;

namespace {

std::vector<ReplayMove> movesOf(std::initializer_list<const char*> uci, const std::string& fen = {}) {
    chess::Board board;
    if (!fen.empty()) board.setFen(fen);
    std::vector<ReplayMove> out;
    for (const auto* m : uci) {
        ReplayMove move;
        move.move  = chess::uci::uciToMove(board, m);
        move.san   = chess::uci::moveToSan(board, move.move);
        move.mover = board.sideToMove();
        board.makeMove<true>(move.move);
        out.push_back(std::move(move));
    }
    return out;
}

std::string uci(const fastchess::book::Opening& opening) {
    std::string out;
    for (const auto& m : opening.moves) out += (out.empty() ? "" : " ") + chess::uci::moveToUci(m);
    return out;
}

const char* const AFTER_BB5 = "r1bqkbnr/pppp1ppp/2n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3";

// 1.e4 e5 2.Nf3 Nc6 3.Bb5 a6, with 3...Nf6 and 3...d6.
GameTree ruyLopez() {
    GameTree tree;
    tree.main.moves = movesOf({"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6"});
    tree.variations.push_back({-1, 5, movesOf({"g8f6"}, AFTER_BB5)});
    tree.variations.push_back({-1, 5, movesOf({"d7d6"}, AFTER_BB5)});
    return tree;
}

}  // namespace

TEST_CASE("board tournament: the position's openings, or one for each of its candidate moves") {
    const auto tree          = ruyLopez();
    const auto shown         = lineOf(tree, -1);
    const std::string prefix = "e2e4 e7e5 g1f3 b8c6 f1b5";

    auto openings = boardOpenings(shown, tree, -1, 5, false);
    REQUIRE(openings.size() == 1);
    CHECK(uci(openings[0]) == prefix);
    CHECK(openings[0].fen_epd == chess::constants::STARTPOS);

    CHECK(boardCandidates(shown, tree, -1, 5) == 3);
    openings = boardOpenings(shown, tree, -1, 5, true);
    REQUIRE(openings.size() == 3);
    CHECK(uci(openings[0]) == prefix + " a7a6");
    CHECK(uci(openings[1]) == prefix + " g8f6");
    CHECK(uci(openings[2]) == prefix + " d7d6");

    // Shown from a variation: the same.
    CHECK(boardOpenings(lineOf(tree, 1), tree, 1, 5, true).size() == 3);
    // At the end of the game: the position alone; before its first move, that move.
    CHECK(boardCandidates(shown, tree, -1, 6) == 0);
    REQUIRE(boardOpenings(shown, tree, -1, 6, true).size() == 1);
    CHECK(boardOpenings(shown, tree, -1, 6, true)[0].moves.size() == 6);
    CHECK(uci(boardOpenings(shown, tree, -1, 0, true)[0]) == "e2e4");

    // A game shown without its tree (one of a tournament's): its own next move only.
    const GameTree none;
    CHECK(boardCandidates(shown, none, -1, 5) == 1);
    CHECK(uci(boardOpenings(shown, none, -1, 5, true)[0]) == prefix + " a7a6");

    // From a position: its FEN.
    ReplayGame from;
    from.start_fen = AFTER_BB5;
    from.moves     = movesOf({"a7a6", "b5a4"}, AFTER_BB5);
    openings       = boardOpenings(from, GameTree{from, {}}, -1, 1, false);
    REQUIRE(openings.size() == 1);
    CHECK(openings[0].fen_epd == AFTER_BB5);
    CHECK(uci(openings[0]) == "a7a6");
}

TEST_CASE("board tournament: the openings written to a PGN book the setup plays, a match of the Board's engines") {
    const ScratchDir dir("board-tournament");
    const auto tree     = ruyLopez();
    const auto openings = boardOpenings(lineOf(tree, -1), tree, -1, 5, true);

    MatchSetup setup;
    setup.format          = TournamentFormat::RoundRobin;
    setup.book_random     = true;
    setup.book_plies      = 8;
    setup.book_variations = true;
    setup.book_start      = 4;
    const auto book       = setBoardBook(setup, openings, dir / "books", false, "Alpha", "Beta");
    CHECK(book.parent_path() == dir / "books");
    CHECK(book.filename().string().rfind("board-", 0) == 0);
    CHECK(setup.book == book.string());
    CHECK(setup.book_plies == -1);
    CHECK_FALSE(setup.book_variations);
    CHECK_FALSE(setup.book_random);
    CHECK(setup.book_start == 1);
    CHECK(setup.format == TournamentFormat::Match);
    CHECK(setup.engine_a == "Alpha");
    CHECK(setup.engine_b == "Beta");

    const fastchess::book::PgnReader reader(book.string());
    REQUIRE(reader.get().size() == 3);
    for (std::size_t i = 0; i < 3; ++i) CHECK(uci(reader.get()[i]) == uci(openings[i]));

    // Again within the same second: another file. Without both engines, the format stays.
    setup.format      = TournamentFormat::Gauntlet;
    const auto second = setBoardBook(setup, openings, dir / "books", false, "Alpha", "");
    CHECK(second != book);
    CHECK(setup.format == TournamentFormat::Gauntlet);
    CHECK(setup.engine_a == "Alpha");  // unchanged
}
