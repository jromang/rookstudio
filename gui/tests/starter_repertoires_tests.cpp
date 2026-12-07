#include <doctest/doctest.hpp>

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include <chess.hpp>
#include <commentary/openings.hpp>
#include <study/game_tree.hpp>
#include <study/opening_names.hpp>
#include <study/pgn_reader.hpp>
#include <study/repertoire.hpp>
#include <study/repertoire_make.hpp>

#include "starter_repertoires.hpp"

using namespace fcg;

TEST_CASE("starter repertoires: six, legal, the side's move at each of its positions, from the named openings") {
    const auto& starters = starterRepertoires();
    REQUIRE(starters.size() == 6);
    const study::OpeningNames names(commentary::openingsTable());
    REQUIRE(names.size() > 3000);
    std::set<std::string> titles;
    // The depth each level prepares the side's moves to, at most and at least.
    const int deepest[] = {7, 10, 14}, shallowest[] = {6, 10, 14};
    for (std::size_t i = 0; i < starters.size(); ++i) {
        const auto& s = starters[i];
        CAPTURE(s.id);
        titles.insert(s.title);
        CHECK(s.side == (i < 3 ? chess::Color::WHITE : chess::Color::BLACK));
        // Read back: every move legal, the side in its tag.
        const auto read = study::readPgnGame(s.pgn);
        REQUIRE(read.tree);
        CHECK_MESSAGE(read.error.empty(), read.error);
        const auto& lines = *read.tree;
        CHECK(lines.main.header("RepertoireSide") == (s.side == chess::Color::WHITE ? "White" : "Black"));
        const study::Repertoire rep(lines, s.side);
        // The lines, each to its end: the game's and every variation's.
        std::size_t moves = lines.main.moves.size();
        for (const auto& v : lines.variations) moves += v.moves.size();
        CHECK(rep.size() > 100);
        // The side has its move at each of its positions the lines reach (a line never ends on the opponent's move),
        // and answers several of the opponent's moves at its first.
        for (const auto& [key, pos] : rep.positions()) {
            (void)key;
            if (!pos.own) continue;
            CHECK_MESSAGE(!pos.moves.empty(), "no move of the side at ", pos.fen);
        }
        const auto* start = rep.at(rep.start());
        REQUIRE(start);
        if (s.side == chess::Color::WHITE) {
            CHECK(start->moves.size() == 1);  // 1.e4
            REQUIRE(rep.at(start->moves.front().to));
            CHECK(rep.at(start->moves.front().to)->moves.size() >= 6);  // the replies to 1.e4
        } else {
            CHECK(start->moves.size() >= 3);  // 1.e4, 1.d4 and others
        }
        // Each line a named opening's moves, then a few more: it passes a named position after its first two plies,
        // and goes at most twelve plies further than the last it passes.
        for (int line = -1; line < static_cast<int>(lines.variations.size()); ++line) {
            const auto game = lineOf(lines, line);
            chess::Board board;
            std::size_t last = 0;
            for (std::size_t ply = 0; ply < game.moves.size(); ++ply) {
                board.makeMove<false>(game.moves[ply].move);
                if (names.at(board.hash())) last = ply + 1;
            }
            std::string text;
            for (const auto& m : game.moves) text += m.san + " ";
            CAPTURE(text);
            CHECK(last >= 2);
            CHECK(game.moves.size() - last <= 12);
        }
        // Its depth: the level's.
        const auto level = static_cast<int>(i % 3);
        const auto depth = study::lastMove(rep);
        CHECK(depth >= shallowest[level]);
        CHECK(depth <= deepest[level]);
        // What the card shows.
        const auto& card = starterLines(i);
        CHECK(card.positions == rep.size());
        CHECK(card.last_move == depth);
        CHECK(card.lines.main.moves.size() == lines.main.moves.size());
        CHECK(moves > 0);
    }
    CHECK(titles.size() == 6);
    // A level prepares more than the one below it.
    for (std::size_t i = 0; i < 6; i += 3) {
        CHECK(starterLines(i).positions < starterLines(i + 1).positions);
        CHECK(starterLines(i + 1).positions < starterLines(i + 2).positions);
    }
}
