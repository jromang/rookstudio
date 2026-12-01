// The moves played from a position of a game and its variations: the candidate moves a study writes (#153).

#include <doctest/doctest.hpp>

#include <initializer_list>
#include <string>
#include <vector>

#include <chess.hpp>

#include <study/game_tree.hpp>

using namespace fcg;

namespace {

// Moves in UCI from `fen` (the initial position when empty), as a game read from a PGN holds them.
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

std::vector<std::string> uci(const std::vector<chess::Move>& moves) {
    std::vector<std::string> out;
    for (const auto& m : moves) out.push_back(chess::uci::moveToUci(m));
    return out;
}

}  // namespace

TEST_CASE("game tree: the moves played from a position, the game's first, then its variations'") {
    // 1.e4 e5 2.Nf3 Nc6 3.Bb5 a6, with 3...Nf6 (3...Nf6 4.O-O), 3...d6 and 3...a6 again from position 5, and
    // 2.Nc3 from position 2, which leaves the others' path.
    GameTree tree;
    tree.main.moves      = movesOf({"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6"});
    const auto after_bb5 = std::string("r1bqkbnr/pppp1ppp/2n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3");
    tree.variations.push_back({-1, 5, movesOf({"g8f6", "e1g1"}, after_bb5)});
    tree.variations.push_back({-1, 5, movesOf({"d7d6"}, after_bb5)});
    tree.variations.push_back({-1, 5, movesOf({"a7a6"}, after_bb5)});  // the game's move again: given once
    tree.variations.push_back(
        {-1, 2, movesOf({"b1c3"}, "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2")});

    CHECK(uci(movesFrom(tree, -1, 5)) == std::vector<std::string>{"a7a6", "g8f6", "d7d6"});
    // From a variation at the same position: the same moves, in the same order.
    CHECK(uci(movesFrom(tree, 1, 5)) == std::vector<std::string>{"a7a6", "g8f6", "d7d6"});
    // Position 2: the game's 2.Nf3 and the variation's 2.Nc3; the variations of position 5 go on from 2.Nf3 too.
    CHECK(uci(movesFrom(tree, -1, 2)) == std::vector<std::string>{"g1f3", "b1c3"});
    // Inside the variation 3...Nf6: its own next move only.
    CHECK(uci(movesFrom(tree, 0, 6)) == std::vector<std::string>{"e1g1"});
    // At the end of every line through it, and beyond the line: none.
    CHECK(movesFrom(tree, -1, 6).empty());
    CHECK(movesFrom(tree, -1, 7).empty());
    CHECK(movesFrom(tree, 3, 3).empty());
    // The initial position: the first move.
    CHECK(uci(movesFrom(tree, -1, 0)) == std::vector<std::string>{"e2e4"});
}
