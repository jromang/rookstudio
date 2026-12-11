// A variant's game in a database (#215): imported by its rules (its Variant tag), each move kept as its chess::Move,
// two bytes, in an annex part of its own with its start and its text; read back, checked, written as PGN again the
// same. The readers of the chess codes (the searches, the tree, the checks) leave it out, the list's Variant filter
// finds it; a program that knows no variant reads it as a game whose start position was lost. And Lichess's own games,
// when FCG_LICHESS_VARIANT_PGN names files of them: every game imported and read back as its PGN reads.

#include <doctest/doctest.hpp>

#include <atomic>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <study/duplicates.hpp>
#include <study/game_tree.hpp>
#include <study/import.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/query.hpp>
#include <study/search.hpp>
#include <study/store.hpp>
#include <study/tree.hpp>
#include <study/variant.hpp>

#include "test_games.hpp"

using namespace fcg;
using namespace fcg::study;

namespace {

constexpr Variant LICHESS[] = {Variant::ThreeCheck, Variant::KingOfTheHill, Variant::RacingKings, Variant::Horde,
                               Variant::Antichess,  Variant::Atomic,        Variant::Crazyhouse};

// A game of `variant` of legal moves picked at random (seeded), up to `plies` or its end, as PGN with its Variant tag.
std::string randomGame(Variant variant, unsigned seed, int plies, const std::string& round = "1") {
    std::mt19937 rng(seed);
    GameTree tree;
    tree.main.headers   = {{"Event", "Variants"}, {"Site", "?"},      {"Date", "2026.12.11"},
                           {"Round", round},      {"White", "Alpha"}, {"Black", "Beta"}};
    tree.main.start_fen = std::string(variantStartFen(variant));
    VariantBoard board(variant);
    for (int i = 0; i < plies; ++i) {
        const auto moves = board.legalMoves();
        if (moves.empty()) break;
        const auto move = moves[rng() % moves.size()];
        ReplayMove m;
        m.move  = move;
        m.san   = variantSan(board, move);
        m.mover = board.sideToMoveColor();
        tree.main.moves.push_back(std::move(m));
        board.play(move);
    }
    tree.main.result = std::string(board.end().result());
    tree.main.headers.emplace_back("Result", tree.main.result);
    PgnWriteOptions options;
    options.variant = variant;
    return writePgnGame(tree, options);
}

std::vector<chess::Move> movesOf(const std::string& pgn, Variant* variant = nullptr) {
    const auto read = readPgnGame(pgn, true);
    REQUIRE(read.tree);
    if (variant) *variant = read.variant;
    std::vector<chess::Move> out;
    for (const auto& m : read.tree->main.moves) out.push_back(m.move);
    return out;
}

ImportedGame imported(const std::string& pgn) {
    ImportedGame g;
    REQUIRE(readImportedGame(pgn, g));
    return g;
}

}  // namespace

TEST_CASE("variant store: a crazyhouse game imported by its rules, its drops and clocks kept, no signature") {
    const std::string pgn =
        "[Event \"Rated Crazyhouse game\"]\n[Site \"https://lichess.org/game/abcdefgh\"]\n[White \"A\"]\n"
        "[Black \"B\"]\n[Result \"1-0\"]\n[Variant \"Crazyhouse\"]\n\n"
        "1. e4 { [%clk 0:01:30] } 1... d5 { [%clk 0:01:30] } 2. exd5 { [%clk 0:01:29] } 2... Qxd5 { [%clk 0:01:29] } "
        "3. Nc3 { [%clk 0:01:28] } 3... Qd8 { [%clk 0:01:28] } 4. P@d5 { [%clk 0:01:27] } 4... P@e5 { [%clk 0:01:25] } "
        "1-0\n";
    const auto g = imported(pgn);
    CHECK(g.variant == Variant::Crazyhouse);
    CHECK_FALSE(g.chess960);
    CHECK_FALSE(g.damaged);
    CHECK_FALSE(g.annotated);  // its comments are clocks only
    CHECK(g.text.empty());
    CHECK(g.plies == 8);
    REQUIRE(g.moves.size() == 16);
    CHECK_FALSE(g.signature);
    CHECK(g.clocks.size() == 8);
    CHECK(g.clocks[6] == 87000);
    // Each ply its chess::Move, high byte first: the seventh a pawn dropped on d5.
    const chess::Move drop(static_cast<uint16_t>(g.moves[12] << 8 | g.moves[13]));
    CHECK(isDrop(drop));
    CHECK(dropKind(drop) == PAWN);
    CHECK(drop.to().index() == 35);  // d5
    // Its PGN again from its codes: the same moves, the clocks after them.
    const auto again = importedPgn(g);
    CHECK(again.find("[Variant \"Crazyhouse\"]") != std::string::npos);
    CHECK(again.find("4. P@d5 {[%clk 0:01:27]}") != std::string::npos);
    Variant v{};
    CHECK(movesOf(again, &v) == movesOf(pgn));
    CHECK(v == Variant::Crazyhouse);
}

TEST_CASE("variant store: a game of each variant written to a database, read back, checked and written the same") {
    const fcg::test::ScratchDir dir("variant-store.fcgdb");
    std::vector<std::string> texts;
    std::vector<ImportedGame> games;
    games.push_back(fcg::test::make({"1. e4 e5 2. Nf3 Nc6", '*'}, 0));  // a chess game beside them
    for (unsigned k = 0; k < 7; ++k) {
        texts.push_back(randomGame(LICHESS[k], 100 + k, 70, std::to_string(k + 1)));
        games.push_back(imported(texts.back()));
        CHECK(games.back().variant == LICHESS[k]);
        CHECK_FALSE(games.back().damaged);
    }
    {
        auto db = Database::create(dir);
        db->append(games);
    }
    auto db         = Database::open(dir);
    const auto snap = db->snapshot();
    REQUIRE(snap->games() == 8);
    CHECK_FALSE(variantGame(snap->numbers(0).flags));
    CHECK(gameVariant(snap->numbers(0).flags) == Variant::Standard);
    for (unsigned k = 0; k < 7; ++k) {
        CAPTURE(variantName(LICHESS[k]));
        const GameId id = k + 1;
        const auto n    = snap->numbers(id);
        CHECK(variantGame(n.flags));
        CHECK(gameVariant(n.flags) == LICHESS[k]);
        CHECK((n.flags & GAME_FEN) != 0);  // a start an older program finds lost
        CHECK((n.flags & GAME_CHESS960) == 0);
        CHECK(n.plies == games[id].plies);
        CHECK_FALSE(snap->damaged(id));
        CHECK((snap->row(id).flags & GAME_DAMAGED) == 0);
        // Nothing for the readers of the chess codes: no codes in moves.bin, no FEN in the annex's, no signature.
        CHECK(snap->moves(id).empty());
        CHECK(snap->gameMoves(id).plies == 0);
        CHECK(snap->startFen(id).empty());
        CHECK_FALSE(snap->signature(id));
        ScanBoard board;
        CHECK_FALSE(startOf(*snap, id, n.flags, board));
        // Read back as it was imported, and as its PGN reads.
        const auto g = snap->game(id);
        CHECK(g.variant == LICHESS[k]);
        CHECK(g.moves == games[id].moves);
        CHECK(g.plies == games[id].plies);
        CHECK(g.start_fen == games[id].start_fen);
        CHECK_FALSE(g.damaged);
        const auto pgn = importedPgn(g);
        Variant v{};
        CHECK(movesOf(pgn, &v) == movesOf(texts[k]));
        CHECK(v == LICHESS[k]);
        // Written again from what it read: the same text.
        const auto read = readPgnGame(pgn, true);
        PgnWriteOptions options;
        options.variant = read.variant;
        CHECK(writePgnGame(*read.tree, options) == writePgnGame(*readPgnGame(texts[k], true).tree, options));
    }
    // Racing kings and horde keep their FEN tag, as Lichess writes them.
    CHECK(!snap->game(3).start_fen.empty());
    CHECK(!snap->game(4).start_fen.empty());
    CHECK(snap->game(1).start_fen.empty());
    // The check reads them by their rules: nothing damaged.
    CheckProgress progress;
    std::atomic<bool> cancel{false};
    const auto report = db->check(progress, cancel, 2);
    CHECK(report.damaged.empty());
    CHECK(report.segments.empty());
}

TEST_CASE("variant store: an annotated variant game keeps its text, its variations and comments, apart from chess's") {
    const std::string pgn =
        "[Event \"?\"]\n[Result \"*\"]\n[Variant \"Atomic\"]\n\n"
        "1. e4 { A start. } 1... d5 (1... e5 2. Nf3) 2. exd5 $1 *\n";
    const auto g = imported(pgn);
    CHECK(g.variant == Variant::Atomic);
    CHECK(g.annotated);
    CHECK(g.plies == 3);
    CHECK_FALSE(g.text.empty());
    const fcg::test::ScratchDir dir("variant-annotated.fcgdb");
    auto db = Database::create(dir);
    db->append({g});
    const auto snap = db->snapshot();
    const auto back = snap->game(0);
    CHECK(back.text == g.text);
    CHECK(back.annotated);
    CHECK(importedPgn(back) == g.text);
    const auto read = readPgnGame(importedPgn(back), true);
    REQUIRE(read.tree);
    CHECK(read.variant == Variant::Atomic);
    CHECK(read.tree->variations.size() == 1);
    // A search of the comments is chess's: it reads no variant's text.
    TextQuery q;
    q.words = {"start"};
    CHECK_FALSE(searchGame(*snap, 0, q, true));
}

TEST_CASE("variant store: a move its rules refuse ends a variant game there, damaged, its text kept") {
    const std::string pgn = "[Event \"?\"]\n[Result \"*\"]\n[Variant \"Crazyhouse\"]\n\n1. e4 e5 2. N@e4 Nc6 *\n";
    const auto g          = imported(pgn);
    CHECK(g.variant == Variant::Crazyhouse);
    CHECK(g.damaged);
    CHECK(g.plies == 2);
    CHECK(g.text == pgn);
    const auto damage = damageOf(g);
    CHECK_FALSE(damage.bad_start);
    CHECK(damage.move == "N@e4");
    // A FEN of no position of the variant: no move kept.
    const auto bad = imported("[Event \"?\"]\n[Variant \"Horde\"]\n[FEN \"8/8/8/8/8/8/8/8 w - - 0 1\"]\n\n1. e4 *\n");
    CHECK(bad.damaged);
    CHECK(bad.plies == 0);
    CHECK(damageOf(bad).bad_start);
}

TEST_CASE("variant store: the readers of the chess codes leave variant games out; the duplicates found among them") {
    const fcg::test::ScratchDir dir("variant-readers.fcgdb");
    std::vector<ImportedGame> games;
    // Three-check's first moves are chess's: 1.e4 e5 2.Nf3 in both, a chess game and three-check's.
    const std::string moves =
        "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4 6. cxd4 Bb4+ 7. Bd2 Bxd2+ "
        "8. Nbxd2 d5 9. exd5 Nxd5 10. Qb3 Nce7 11. O-O O-O";
    games.push_back(fcg::test::make({moves, '*'}, 0));
    games.push_back(fcg::test::make({"1. e4 e5 2. Nf3 d6", '1'}, 1));
    for (int copy = 0; copy < 2; ++copy)
        games.push_back(
            imported("[Event \"Variants\"]\n[Round \"1\"]\n[White \"A\"]\n[Black \"B\"]\n[Date "
                     "\"2026.12.11\"]\n[Result \"*\"]\n[Variant \"Three-check\"]\n\n" +
                     moves + " *\n"));
    auto db = Database::create(dir);
    db->append(games, true);
    const auto snap = db->snapshot();
    REQUIRE(snap->games() == 4);
    // The position after 1.e4 e5 2.Nf3: the chess games only.
    PositionQuery q;
    REQUIRE(q.position.setFen("rnbqkbnr/pppp1ppp/8/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2", false));
    CHECK(searchGame(*snap, 0, q, true));
    CHECK(searchGame(*snap, 1, q, true));
    CHECK_FALSE(searchGame(*snap, 2, q, true));
    CHECK_FALSE(searchGame(*snap, 3, q, false));
    // The opening tree: the chess games alone.
    std::atomic<bool> cancel{false};
    TreeProgress tree_progress;
    REQUIRE(buildTree(*db, *snap, {}, tree_progress, cancel).error.empty());
    const auto tree = Tree::open(db->folder());
    REQUIRE(tree);
    ScanBoard start;
    REQUIRE(start.setFen(chess::constants::STARTPOS, false));
    const auto root = tree->at(*snap, start.key());
    REQUIRE(root);
    CHECK(root->total.games == 2);
    // The two copies of the three-check game are each other's duplicates, the chess games none of theirs.
    DuplicateProgress progress;
    const auto found = findDuplicates(snap, 0, progress, cancel);
    REQUIRE(found.groups.size() == 1);
    CHECK(found.groups.front().games == std::vector<GameId>{2, 3});
}

TEST_CASE("variant store: the list's Variant filter") {
    const fcg::test::ScratchDir dir("variant-filter.fcgdb");
    std::vector<ImportedGame> games;
    games.push_back(fcg::test::make({"1. e4 e5", '*'}, 0));
    games.push_back(imported(randomGame(Variant::Crazyhouse, 1, 20)));
    games.push_back(imported(randomGame(Variant::Atomic, 2, 20)));
    games.push_back(imported(randomGame(Variant::Crazyhouse, 3, 20, "2")));
    fcg::test::Spec s960{"1. e4 e5", '*'};
    s960.chess960 = true;
    games.push_back(fcg::test::make(s960, 9));
    auto db = Database::create(dir);
    db->append(games);
    const auto snap = db->snapshot();
    Filter f;
    CHECK(makeView(snap, f, SortBy::Number).ids.size() == 5);
    f.variant = Variant::Crazyhouse;
    CHECK_FALSE(f.empty());
    CHECK(makeView(snap, f, SortBy::Number).ids == std::vector<GameId>{1, 3});
    f.variant = Variant::Atomic;
    CHECK(makeView(snap, f, SortBy::Number).ids == std::vector<GameId>{2});
    f.variant = Variant::Standard;
    CHECK(makeView(snap, f, SortBy::Number).ids == std::vector<GameId>{0});
    f.variant = Variant::Chess960;
    CHECK(makeView(snap, f, SortBy::Number).ids == std::vector<GameId>{4});
}

TEST_CASE("variant store: what a program that knows no variant finds in a variant's record") {
    // RookStudio 0.7.0-preview.14 and before read a record by these rules (store.cpp, game()): codes in moves.bin, a
    // start position in the annex's FEN part when the flags say GAME_FEN, the text in its text part. A variant's
    // record gives them none: its codes and start are in its own part, its flags say a start the annex has not. Such
    // a program reads it as a game whose start position was lost: damaged, without moves, never its codes as chess's.
    const fcg::test::ScratchDir dir("variant-older.fcgdb");
    auto db = Database::create(dir);
    db->append(
        {imported("[Event \"?\"]\n[Result \"*\"]\n[Variant \"Horde\"]\n[FEN \"" +
                  std::string(variantStartFen(Variant::Horde)) + "\"]\n\n1. e5 { a comment } d6 (1... c6) *\n")});
    const auto snap = db->snapshot();
    const auto n    = snap->numbers(0);
    CHECK((n.flags & GAME_FEN) != 0);
    CHECK((n.flags & GAME_ANNOTATED) != 0);
    CHECK(n.plies == 2);
    CHECK(snap->moves(0).empty());
    CHECK(snap->startFen(0).empty());
    // The tags an older program shows: the Variant tag among them, no FEN tag.
    CHECK(snap->tag(0, "Variant") == "Horde");
    CHECK(snap->tag(0, "FEN").empty());
    // Its annex's parts: neither FEN nor text where such a program reads them.
    const auto files = fcg::test::readFile(dir / "seg-000001" / "annex.bin");
    REQUIRE_FALSE(files.empty());
    const auto parts = static_cast<uint8_t>(files.front());
    CHECK((parts & 1) == 0);  // ANNEX_FEN
    CHECK((parts & 4) == 0);  // ANNEX_TEXT
}

// Lichess's monthly databases of its variants (CC0), when FCG_LICHESS_VARIANT_PGN names some of their files (separated
// by ':'): each file imported into a database of its own, every game read back by its rules as its PGN reads, the
// database checked sound.
TEST_CASE("variant store: Lichess's games imported, when FCG_LICHESS_VARIANT_PGN names files of them") {
    const char* files = std::getenv("FCG_LICHESS_VARIANT_PGN");
    if (!files || !*files) {
        MESSAGE("FCG_LICHESS_VARIANT_PGN names no file of Lichess's variant games: skipped");
        return;
    }
    std::stringstream list(files);
    int n = 0;
    for (std::string path; std::getline(list, path, ':');) {
        if (path.empty()) continue;
        std::ifstream in(path, std::ios::binary);
        REQUIRE_MESSAGE(in.good(), path);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const fcg::test::ScratchDir dir("lichess-variants-" + std::to_string(n++) + ".fcgdb");
        std::vector<std::string_view> pgns;
        std::vector<ImportedGame> games;
        std::size_t damaged = 0;
        for (const auto game : splitGames(text)) {
            ImportedGame g;
            if (!readImportedGame(game, g)) continue;
            damaged += g.damaged;
            pgns.push_back(game);
            games.push_back(std::move(g));
        }
        auto db = Database::create(dir);
        db->append(games, true);
        const auto snap  = db->snapshot();
        std::size_t same = 0, plies = 0;
        for (GameId id = 0; id < snap->games(); ++id) {
            const auto read = readPgnGame(importedPgn(snap->game(id)), true);
            const auto was  = readPgnGame(pgns[static_cast<std::size_t>(id)], true);
            if (!read.tree || !was.tree || read.variant != was.variant) continue;
            plies += was.tree->main.moves.size();
            std::vector<chess::Move> a, b;
            for (const auto& m : read.tree->main.moves) a.push_back(m.move);
            for (const auto& m : was.tree->main.moves) b.push_back(m.move);
            same += a == b;
        }
        CheckProgress progress;
        std::atomic<bool> cancel{false};
        const auto report = db->check(progress, cancel);
        MESSAGE(path << ": " << snap->games() << " games, " << plies << " plies, " << damaged << " damaged, " << same
                     << " read back the same, " << report.damaged.size() << " found damaged by the check");
        CHECK(damaged == 0);
        CHECK(same == snap->games());
        CHECK(report.damaged.empty());
    }
}
