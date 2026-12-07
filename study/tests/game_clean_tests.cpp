// A game cleaned in one gesture (#184): what there is counted, what goes, over the whole game or after a move, the
// variations kept renumbered.

#include <doctest/doctest.hpp>

#include <string>

#include <study/game_clean.hpp>
#include <study/game_marks.hpp>
#include <study/pgn_reader.hpp>

using namespace fcg;

namespace {

GameTree treeOf(const std::string& pgn) {
    const auto read = study::readPgnGame(pgn);
    REQUIRE(read.tree);
    return *read.tree;
}

const char* const PGN =
    "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
    "1. e4 { a comment } e5 $1 { [%clk 0:59:00] } 2. Nf3 { [%cal Ge2e4] } (2. Nc3 Nc6 (2... Nf6)) Nc6 $5 "
    "3. Bb5 { [%tqu \"En\",\"q\",\"\",\"\",\"a7a6\",\"\",10] } a6 (3... Nf6 4. O-O) 4. Ba4 { [%rs critical] } *\n";

}  // namespace

TEST_CASE("game clean: what a game holds, counted for the preview") {
    const auto tree = treeOf(PGN);
    const auto c    = cleanCount(tree, {});
    CHECK(c[CleanPart::Comments] == 1);
    CHECK(c[CleanPart::Symbols] == 2);
    CHECK(c[CleanPart::Marks] == 1);
    CHECK(c[CleanPart::Clocks] == 1);
    CHECK(c[CleanPart::Questions] == 1);
    CHECK(c[CleanPart::Critical] == 1);
    CHECK(c[CleanPart::Variations] == 3);
    CHECK(c.variation_moves == 5);
}

TEST_CASE("game clean: the parts asked taken out of the whole game, the moves and the others kept") {
    auto tree            = treeOf(PGN);
    const unsigned parts = 1U << static_cast<unsigned>(CleanPart::Comments) |
                           1U << static_cast<unsigned>(CleanPart::Variations) |
                           1U << static_cast<unsigned>(CleanPart::Clocks);
    const auto went      = cleanTree(tree, parts, {});
    CHECK(went[CleanPart::Comments] == 1);
    CHECK(went[CleanPart::Variations] == 3);
    CHECK(went[CleanPart::Symbols] == 0);  // not asked
    CHECK(tree.variations.empty());
    CHECK(tree.main.moves.size() == 7);
    CHECK(tree.main.moves[0].notes.after.empty());
    CHECK_FALSE(tree.main.moves[1].clock_ms.has_value());
    CHECK(tree.main.moves[1].notes.nags == std::vector<uint8_t>{1});  // kept
    CHECK(cleanCount(tree, {})[CleanPart::Questions] == 1);
}

TEST_CASE("game clean: after the move shown, the variations before it kept, those after it gone") {
    auto tree = treeOf(PGN);
    // After 3.Bb5 (position 5): 3...Nf6 goes, 2.Nc3 and its 2...Nf6 stay; the symbol of 2...Nc6 stays too.
    const CleanScope after_bb5{-1, 5};
    const unsigned parts = 1U << static_cast<unsigned>(CleanPart::Variations) |
                           1U << static_cast<unsigned>(CleanPart::Symbols) |
                           1U << static_cast<unsigned>(CleanPart::Critical);
    const auto counted   = cleanCount(tree, after_bb5);
    CHECK(counted[CleanPart::Variations] == 1);
    CHECK(counted[CleanPart::Symbols] == 0);
    CHECK(counted[CleanPart::Critical] == 1);
    const int kept_line = cleanedLine(tree, parts, after_bb5, 1);  // 2...Nf6, kept, numbered after
    cleanTree(tree, parts, after_bb5);
    CHECK(tree.variations.size() == 2);
    CHECK(kept_line == 1);
    CHECK(tree.variations[1].parent == 0);
    CHECK(tree.main.moves[3].notes.nags == std::vector<uint8_t>{5});
    CHECK(tree.main.moves[6].notes.commands.empty());
}
