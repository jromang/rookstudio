// The annotator's tools (#183, mockup M24, board "Annotator"): variations folded and what a folded one hides, long
// variations cut to a length, a null move played and written, the game started at a position, a variation's moves
// inserted into the game.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <chess.hpp>

#include <study/game_clean.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/score_sheet.hpp>

using namespace fcg;

namespace {

GameTree treeOf(const std::string& pgn) {
    const auto read = study::readPgnGame(pgn);
    REQUIRE(read.tree);
    return *read.tree;
}

std::string sans(const std::vector<ReplayMove>& moves) {
    std::string out;
    for (const auto& m : moves) out += (out.empty() ? "" : " ") + m.san;
    return out;
}

// The variation whose first move is `san`, branching from `parent` (-2: any).
int variationOf(const GameTree& tree, const std::string& san, int parent = -2) {
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        if (!tree.variations[v].moves.empty() && tree.variations[v].moves.front().san == san &&
            (parent == -2 || tree.variations[v].parent == parent))
            return static_cast<int>(v);
    return -1;
}

// A game whose 2.Nf3 has a long variation with two inside it, and whose 3.Bb5 has a short one.
const char* const NESTED =
    "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
    "1. e4 e5 2. Nf3 (2. Bc4 Nf6 3. d3 { a quiet line } c6 (3... Bc5 4. Nf3 d6 (4... Ng4 5. O-O)) 4. Nf3 d5 5. Bb3 "
    "dxe4 6. Ng5) 2... Nc6 3. Bb5 (3. Bc4 Bc5) a6 *\n";

}  // namespace

TEST_CASE("annotator: what a folded variation hides, counted for its line") {
    const auto tree = treeOf(NESTED);
    const int bc4   = variationOf(tree, "Bc4", -1);
    const int bc5   = variationOf(tree, "Bc5", bc4);
    const int ng4   = variationOf(tree, "Ng4");
    REQUIRE(bc4 >= 0);
    REQUIRE(bc5 >= 0);
    REQUIRE(ng4 >= 0);
    // 2.Bc4…: its own 9 moves, 3…Bc5's 3 and 4…Ng4's 2 inside it.
    const auto big = variationSize(tree, bc4);
    CHECK(big.moves == 14);
    CHECK(big.variations == 2);
    const auto mid = variationSize(tree, bc5);
    CHECK(mid.moves == 5);
    CHECK(mid.variations == 1);
    const auto leaf = variationSize(tree, ng4);
    CHECK(leaf.moves == 2);
    CHECK(leaf.variations == 0);
    // All at once, the same.
    const auto all = variationSizes(tree);
    REQUIRE(all.size() == tree.variations.size());
    for (std::size_t v = 0; v < all.size(); ++v) {
        CHECK(all[v].moves == variationSize(tree, static_cast<int>(v)).moves);
        CHECK(all[v].variations == variationSize(tree, static_cast<int>(v)).variations);
    }
}

TEST_CASE("annotator: fold all, all but the line the cursor is on, unfold, and the cursor out of a fold") {
    auto tree     = treeOf(NESTED);
    const int bc4 = variationOf(tree, "Bc4", -1);
    const int bc5 = variationOf(tree, "Bc5", bc4);
    const int ng4 = variationOf(tree, "Ng4");
    int bb5_alt   = -1;  // 3.Bc4 Bc5, the game's other variation
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        if (tree.variations[v].parent == -1 && static_cast<int>(v) != bc4) bb5_alt = static_cast<int>(v);
    REQUIRE(bb5_alt >= 0);

    // The variation the cursor is in: 4…Bc5's line holds the move to position 6 of its line.
    CHECK(cursorVariation(tree, bc5, 6) == bc5);
    // On the game's moves: the first variation shown at or after the cursor's move, else the last before.
    CHECK(cursorVariation(tree, -1, 3) == bc4);  // 2.Nf3 is shown with 2.Bc4 after it
    CHECK(cursorVariation(tree, -1, 4) == bb5_alt);
    CHECK(cursorVariation(tree, -1, 6) == bb5_alt);

    foldAllBut(tree, bc5);
    CHECK_FALSE(tree.variations[static_cast<std::size_t>(bc4)].folded);
    CHECK_FALSE(tree.variations[static_cast<std::size_t>(bc5)].folded);
    CHECK(tree.variations[static_cast<std::size_t>(ng4)].folded);
    CHECK(tree.variations[static_cast<std::size_t>(bb5_alt)].folded);

    // Its variation folded with the cursor in it: the cursor goes to the move it replaces, shown before it.
    tree.variations[static_cast<std::size_t>(bc5)].folded = true;
    const auto out                                        = outOfFolds(tree, bc5, 7);
    CHECK(out.first == bc4);
    CHECK(out.second == 6);  // 3…c6, which 3…Bc5 replaces
    // Folded from the outside in: the outermost fold wins.
    foldAll(tree, true);
    const auto top = outOfFolds(tree, ng4, 8);
    CHECK(top.first == -1);
    CHECK(top.second == 3);  // 2.Nf3
    // The cursor going into it unfolds it and those it is in.
    CHECK(unfoldTo(tree, ng4));
    CHECK_FALSE(tree.variations[static_cast<std::size_t>(ng4)].folded);
    CHECK_FALSE(tree.variations[static_cast<std::size_t>(bc5)].folded);
    CHECK_FALSE(tree.variations[static_cast<std::size_t>(bc4)].folded);
    CHECK(tree.variations[static_cast<std::size_t>(bb5_alt)].folded);
    CHECK_FALSE(unfoldTo(tree, ng4));
    foldAll(tree, false);
    for (const auto& v : tree.variations) CHECK_FALSE(v.folded);
    // Never written.
    tree.variations[0].folded = true;
    const auto written        = study::writePgnGame(tree);
    CHECK(written == study::writePgnGame(treeOf(NESTED)));
}

TEST_CASE("annotator: long variations cut to a length, those after the cut gone, the notes kept") {
    auto tree      = treeOf(NESTED);
    const int bc4  = variationOf(tree, "Bc4", -1);
    unsigned parts = 1U << static_cast<unsigned>(CleanPart::LongVariations);
    const CleanScope four{-1, -1, 4};
    // 2.Bc4 (9 moves) cut after 3…c6: 5 of its moves go; 3…Bc5, which replaces 3…c6, stays, its 3 moves within the
    // length, and 4…Ng4 with it.
    const auto counted = cleanCount(tree, four);
    CHECK(counted[CleanPart::LongVariations] == 1);
    CHECK(counted.cut_moves == 5);
    CHECK(counted.cut_example == bc4);
    // At 2: 2.Bc4 loses 7, 3…Bc5 (from position 5, past the cut at 4) goes with its 4…Ng4: 3 + 2; 3.Bc4 Bc5 is 2.
    const auto two = cleanCount(tree, CleanScope{-1, -1, 2});
    CHECK(two[CleanPart::LongVariations] == 1);
    CHECK(two.cut_moves == 7 + 3 + 2);

    const auto went = cleanTree(tree, parts, four);
    CHECK(went[CleanPart::LongVariations] == 1);
    CHECK(went.cut_moves == 5);
    const int kept = variationOf(tree, "Bc4", -1);
    REQUIRE(kept >= 0);
    CHECK(sans(tree.variations[static_cast<std::size_t>(kept)].moves) == "Bc4 Nf6 d3 c6");
    CHECK(tree.variations[static_cast<std::size_t>(kept)].moves[2].notes.after == "a quiet line");
    CHECK(variationOf(tree, "Ng4") >= 0);
    const int bc5 = variationOf(tree, "Bc5", kept);
    REQUIRE(bc5 >= 0);
    CHECK(sans(tree.variations[static_cast<std::size_t>(bc5)].moves) == "Bc5 Nf3 d6");  // 3 plies: not cut
    CHECK(sans(tree.main.moves) == "e4 e5 Nf3 Nc6 Bb5 a6");
    // Nothing left to cut; the variations gone whole leave nothing to cut either.
    CHECK(cleanCount(tree, four)[CleanPart::LongVariations] == 0);
    auto again = treeOf(NESTED);
    parts |= 1U << static_cast<unsigned>(CleanPart::Variations);
    const auto whole = cleanTree(again, parts, four);
    CHECK(whole[CleanPart::LongVariations] == 0);
    CHECK(again.variations.empty());
    // The line shown, numbered after a cut that removed lines: gone with them, or numbered after them.
    const auto third         = treeOf(NESTED);
    const unsigned long_only = 1U << static_cast<unsigned>(CleanPart::LongVariations);
    const int ng4            = variationOf(third, "Ng4");
    const int gone_bc5       = variationOf(third, "Bc5", variationOf(third, "Bc4", -1));
    CHECK(cleanedLine(third, long_only, CleanScope{-1, -1, 2}, ng4) == -1);
    CHECK(cleanedLine(third, long_only, CleanScope{-1, -1, 2}, gone_bc5) == -1);
    for (std::size_t v = 0; v < third.variations.size(); ++v) {
        const auto gone = [&](std::size_t w) { return static_cast<int>(w) == ng4 || static_cast<int>(w) == gone_bc5; };
        if (gone(v)) continue;
        int before = 0;
        for (std::size_t w = 0; w < v; ++w) before += gone(w) ? 0 : 1;
        CHECK(cleanedLine(third, long_only, CleanScope{-1, -1, 2}, static_cast<int>(v)) == before);
    }
}

TEST_CASE("annotator: long variations cut after the move shown only") {
    auto tree = treeOf(NESTED);
    // After 2…Nc6 (position 4): 2.Bc4's line leaves the game before it and stays whole.
    const CleanScope after{-1, 4, 1};
    const auto counted = cleanCount(tree, after);
    CHECK(counted[CleanPart::LongVariations] == 1);  // 3.Bc4 Bc5, cut to 3.Bc4
    CHECK(counted.cut_moves == 1);
    cleanTree(tree, 1U << static_cast<unsigned>(CleanPart::LongVariations), after);
    for (const auto& v : tree.variations) {
        if (v.parent == -1 && v.from == 2) CHECK(v.moves.size() == 9);  // 2.Bc4's: before the scope
        if (v.parent == -1 && v.from == 4) CHECK(sans(v.moves) == "Bc4");
    }
}

TEST_CASE("annotator: a null move played, refused in check, written -- and read back") {
    auto tree = treeOf("[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. e4 e5 2. Nf3 *\n");
    // Black passes, to show what White threatens: Nxe5.
    const auto [line, ply] = playInTree(tree, false, -1, 3, chess::Move(chess::Move::NULL_MOVE));
    CHECK(line == -1);
    CHECK(ply == 4);
    REQUIRE(tree.main.moves.size() == 4);
    CHECK(isNullMove(tree.main.moves[3].move));
    CHECK(tree.main.moves[3].san == "--");
    const auto board = boardAt(tree.main, false, 4);
    CHECK(board.sideToMove() == chess::Color::WHITE);
    CHECK(board.fullMoveNumber() == 3);
    (void)playInTree(tree, false, -1, 4, chess::uci::uciToMove(board, "f3e5"));
    const auto pgn = study::writePgnGame(tree);
    CHECK(pgn.find("2. Nf3 -- 3. Nxe5") != std::string::npos);
    const auto back = treeOf(pgn);
    REQUIRE(back.main.moves.size() == 5);
    CHECK(isNullMove(back.main.moves[3].move));
    CHECK(study::writePgnGame(back) == pgn);
    // A variation that passes, from the move before.
    (void)playInTree(tree, false, -1, 2, chess::Move(chess::Move::NULL_MOVE));
    REQUIRE(tree.variations.size() == 1);
    CHECK(tree.variations[0].from == 2);
    CHECK(study::writePgnGame(tree).find("(2. --)") != std::string::npos);
    // The sheet's replay reads it, never in check.
    chess::Board check("rnbqkbnr/ppppp1pp/8/5p1Q/4P3/8/PPPP1PPP/RNB1KBNR b KQkq - 1 2");
    CHECK(check.inCheck());
    CHECK_FALSE(study::sheetMove(check, "--"));
    CHECK(study::sheetMove(chess::Board(), "--").has_value());
}

TEST_CASE("annotator: the game starts at a move, its headers and its variations following") {
    auto tree = treeOf(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
        "1. e4 (1. d4 d5) e5 2. Nf3 { The knight comes out [%cal Gf3e5] } Nc6 (2... d6 3. d4) 3. Bb5 (3. Bc4 Bc5) "
        "a6 *\n");
    const auto expected = boardAt(tree.main, false, 3).getFen();
    MoveNotes marks;
    CHECK_FALSE(startGameAt(tree, false, 0));
    CHECK_FALSE(startGameAt(tree, false, 99));
    REQUIRE(startGameAt(tree, false, 3, &marks));
    CHECK(tree.main.start_fen == expected);
    CHECK(tree.main.header("SetUp") == "1");
    CHECK(tree.main.header("FEN") == expected);
    CHECK(sans(tree.main.moves) == "Nc6 Bb5 a6");
    CHECK(tree.main.pre_comment == "The knight comes out");
    REQUIRE(marks.arrows.size() == 1);
    // 1.d4 went; 2…d6 is an alternative to the first move left, 3.Bc4 to the second.
    REQUIRE(tree.variations.size() == 2);
    CHECK(sans(tree.variations[0].moves) == "d6 d4");
    CHECK(tree.variations[0].from == 0);
    CHECK(tree.variations[1].from == 1);
    const auto pgn = study::writePgnGame(tree);
    CHECK(pgn.find("[SetUp \"1\"]") != std::string::npos);
    CHECK(pgn.find("The knight comes out") != std::string::npos);
    CHECK(pgn.find("2... Nc6 (2... d6 3. d4) 3. Bb5 (3. Bc4 Bc5) 3... a6") != std::string::npos);
    const auto back = treeOf(pgn);
    CHECK(back.main.start_fen == expected);
    CHECK(study::writePgnGame(back) == pgn);
}

TEST_CASE("annotator: a variation inserted before the same moves: the pair played twice dropped") {
    // 2.Bc4 Nf6 inserted before 2…Nc6: the game's own 3.Bc4 Nf6 then wait, already played.
    auto tree = treeOf(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
        "1. e4 e5 2. Nf3 (2. Bc4 Nf6) 2... Nc6 3. Bc4 Nf6 4. d3 Be7 5. O-O O-O *\n");
    const auto done = study::insertVariation(tree, 0, false);
    REQUIRE(done.line.has_value());
    CHECK(done.waiting == 6);
    const auto search = study::findRepairs(study::lineEnd(tree, -1, false), tree.main.pending);
    REQUIRE_FALSE(search.candidates.empty());
    const auto& first = search.candidates.front();
    CHECK(first.kind == study::RepairKind::Twice);
    CHECK(first.plays == 5);  // as far as the pairs forgotten that also let all play: it comes first
    CHECK(study::applyRepair(tree, -1, false, first) == 4);
    CHECK(tree.main.pending.empty());
    CHECK(sans(tree.main.moves) == "e4 e5 Bc4 Nf6 Nf3 Nc6 d3 Be7 O-O O-O");
}

TEST_CASE("annotator: a variation's moves inserted into the game, the rest replayed, a move waiting") {
    // 2.Bc4 Nf6 was forgotten: typed as a variation of 2.Nf3, with 2…Bc5 inside it.
    auto tree = treeOf(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
        "1. e4 e5 2. Nf3 (2. Bc4 { the bishop first } Nf6 (2... Bc5)) (2. d4 exd4) 2... Nc6 3. Bc4 { here } Nf6 4. "
        "d3 (4. Ng5 d5) *\n");
    const int bc4 = variationOf(tree, "Bc4", -1);
    REQUIRE(bc4 >= 0);
    const auto done = study::insertVariation(tree, bc4, false);
    REQUIRE(done.line.has_value());
    CHECK(*done.line == -1);
    CHECK(done.moves == 2);
    // 3.Nf3 Nc6 play; 4.Bc4 does not (the bishop is there already): it waits, with 4…Nf6 and 5.d3.
    CHECK(sans(tree.main.moves) == "e4 e5 Bc4 Nf6 Nf3 Nc6");
    CHECK(done.waiting == 3);
    REQUIRE(tree.main.pending.size() == 3);
    CHECK(tree.main.pending[0].san == "Bc4");
    CHECK(tree.main.moves[2].notes.after == "the bishop first");
    // 2…Bc5 follows its move; 2.d4 stays an alternative to the first move inserted; 4.Ng5 left with the moves waiting.
    const int bc5 = variationOf(tree, "Bc5");
    REQUIRE(bc5 >= 0);
    CHECK(tree.variations[static_cast<std::size_t>(bc5)].parent == -1);
    CHECK(tree.variations[static_cast<std::size_t>(bc5)].from == 3);
    const int d4 = variationOf(tree, "d4");
    REQUIRE(d4 >= 0);
    CHECK(tree.variations[static_cast<std::size_t>(d4)].from == 2);
    CHECK(variationOf(tree, "Ng5") < 0);
    CHECK(tree.variations.size() == 2);
    // Written and read back the same, the moves waiting with it.
    const auto pgn = study::writePgnGame(tree);
    CHECK(study::writePgnGame(treeOf(pgn)) == pgn);
    // No variation: nothing done.
    CHECK_FALSE(study::insertVariation(tree, 7, false).line.has_value());
}
