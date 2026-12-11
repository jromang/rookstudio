// A game of one of Lichess's variants on the Board (#215, mockup M28, board "Variants"): its positions on the variant's
// board, the moves a click or a drop makes, a move typed in English or French letters ("N@d4", "C@d4", "@d6"),
// antichess's promotion to a king offered, the notation with its drops, the end said with its reason, a FEN that can
// only be a variant's, recent.json with its variant; and what keeps a variant's moves from chess.hpp's board
// (boardAt(), playMove(), analysisPosition(), the PGN writer's chess path).

#include <algorithm>
#include <string>
#include <vector>

#include <doctest/doctest.hpp>
#include <json.hpp>

#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/variant.hpp>

#include "board_page.hpp"
#include "board_text.hpp"
#include "board_variant.hpp"
#include "i18n.hpp"
#include "notation_view.hpp"
#include "piece_letters.hpp"

using namespace fcg;
using study::Variant;
using study::VariantBoard;
using L = i18n::Language;

namespace {

// The mockup's crazyhouse game (board "Variants"): the reserves after 8.Nc3, a knight and a pawn for Black, two pawns
// for White; then a drop of each side.
const char* const CRAZYHOUSE =
    "[Event \"Variants of our own\"]\n[White \"Alpha\"]\n[Black \"Beta\"]\n[Result \"*\"]\n[Variant \"Crazyhouse\"]\n\n"
    "1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Ng5 d5 5. exd5 Nxd5 6. Nxf7 Kxf7 7. Qf3+ Ke6 8. Nc3 N@d4 9. Qe4 P@f5 *\n";
// The same opening in three-check, the third check given by 10.Ne4.
const char* const THREE_CHECK =
    "[Event \"Variants of our own\"]\n[White \"Alpha\"]\n[Black \"Beta\"]\n[Result \"1-0\"]\n[Variant "
    "\"Three-check\"]\n\n"
    "1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Ng5 d5 5. exd5 Nxd5 6. Nxf7 Kxf7 7. Qf3+ Ke6 8. Nc3 Nb4 9. Qf7+ Kd6 10. Ne4# "
    "1-0\n";

study::PgnRead read(const char* pgn) {
    auto r = study::readPgnGame(pgn, true);
    REQUIRE(r.tree);
    REQUIRE(r.error.empty());
    return r;
}

std::vector<std::string> shownOf(const std::vector<TypedMove>& moves) {
    std::vector<std::string> out;
    for (const auto& m : moves) out.push_back(m.shown);
    return out;
}

bool has(const std::vector<std::string>& list, const std::string& one) {
    return std::find(list.begin(), list.end(), one) != list.end();
}

}  // namespace

TEST_CASE("board variant: the rules a game read is of, and standard rules for chess and Chess960") {
    CHECK(standardRules(Variant::Standard));
    CHECK(standardRules(Variant::Chess960));
    CHECK_FALSE(standardRules(Variant::Crazyhouse));
    CHECK(boardVariant(true, Variant::Standard) == Variant::Chess960);
    CHECK(boardVariant(false, Variant::Atomic) == Variant::Atomic);
    CHECK(boardVariant(false, Variant::Chess960) == Variant::Standard);  // Chess960 comes with `chess960` only
    BoardPage page;
    CHECK_FALSE(page.variantGame());
    page.variant = Variant::Horde;
    CHECK(page.variantGame());
}

TEST_CASE("board variant: a crazyhouse game's positions, its reserves, the moves of a click and of a drop") {
    const auto r = read(CRAZYHOUSE);
    CHECK(r.variant == Variant::Crazyhouse);
    const auto& game = r.tree->main;
    REQUIRE(game.moves.size() == 18);
    // After 8.Nc3, as the mockup has it.
    const auto at = boardPosition(game, Variant::Crazyhouse, 15);
    CHECK(at.inReserve(study::WHITE_SIDE, study::PAWN) == 2);
    CHECK(at.inReserve(study::BLACK_SIDE, study::PAWN) == 1);
    CHECK(at.inReserve(study::BLACK_SIDE, study::KNIGHT) == 1);
    CHECK(at.fen() == "r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8");
    // Its pieces as the board draws them, a1 first.
    const auto pieces = boardPieces(at);
    CHECK(pieces[4] == chess::Piece::WHITEKING);
    CHECK(pieces[44] == chess::Piece::BLACKKING);    // e6
    CHECK(pieces[35] == chess::Piece::BLACKKNIGHT);  // d5
    CHECK_FALSE(checkedKing(at));
    // A reserve knight dropped: every empty square; a click on d4 with it picked drops it there.
    const auto knights = dropsOf(at, study::KNIGHT);
    CHECK(knights.size() == 64 - static_cast<std::size_t>(__builtin_popcountll(at.occupied())));
    CHECK(std::all_of(knights.begin(), knights.end(), [&](chess::Move m) { return at.on(m.to().index()) == 0; }));
    const auto drop = clickMoves(at, std::nullopt, study::KNIGHT, chess::Square(27));
    REQUIRE(drop.size() == 1);
    CHECK(study::isDrop(drop.front()));
    CHECK(drop.front() == game.moves[15].move);
    // A pawn never dropped on the first or last rank.
    const auto pawns = dropsOf(at, study::PAWN);
    CHECK(std::none_of(pawns.begin(), pawns.end(),
                       [](chess::Move m) { return m.to().index() < 8 || m.to().index() >= 56; }));
    // No piece of the reserve for a side that has none of that kind.
    CHECK(dropsOf(at, study::QUEEN).empty());
    // A board piece's moves (the king's from e6), drops left out.
    const auto king = movesFrom(at, chess::Square(44));
    CHECK(!king.empty());
    CHECK(std::none_of(king.begin(), king.end(), [](chess::Move m) { return study::isDrop(m); }));
    CHECK(clickMoves(at, chess::Square(44), std::nullopt, chess::Square(43)).size() == 1);  // Kd6
    CHECK(clickMoves(at, chess::Square(44), std::nullopt, chess::Square(0)).empty());
}

TEST_CASE("board variant: castling shown on the king's square, antichess's promotion to a king offered") {
    const auto castle = *VariantBoard::fromFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Variant::Atomic);
    const auto to_g1  = clickMoves(castle, chess::Square(4), std::nullopt, chess::Square(6));
    REQUIRE(to_g1.size() == 1);
    CHECK(to_g1.front().typeOf() == chess::Move::CASTLING);
    // A pawn on the seventh: five pieces to choose, a king among them.
    const auto anti   = *VariantBoard::fromFen("8/4P3/8/8/8/8/8/k7 w - - 0 1", Variant::Antichess);
    const auto promos = clickMoves(anti, chess::Square(52), std::nullopt, chess::Square(60));
    CHECK(promos.size() == 5);
    CHECK(std::count_if(promos.begin(), promos.end(), [](chess::Move m) { return study::isKingPromotion(m); }) == 1);
}

TEST_CASE("board variant: a move typed in English and French letters, a drop with its piece's letter or none") {
    const auto r  = read(CRAZYHOUSE);
    const auto at = boardPosition(r.tree->main, Variant::Crazyhouse, 15);
    // English: "N@d" offers the knight's drops on the d-file, "@d6" and "P@d6" the pawn's.
    const auto knights = shownOf(typedMoves(at, "N@d", L::English));
    CHECK(has(knights, "@d4") == false);
    CHECK(has(knights, "N@d4"));
    CHECK(knights.size() >= 3);
    CHECK(typedMove(at, "N@d4", L::English) == r.tree->main.moves[15].move);
    const auto pawn = typedMove(at, "@d6", L::English);
    REQUIRE(pawn);
    CHECK(study::isDrop(*pawn));
    CHECK(study::dropKind(*pawn) == study::PAWN);
    CHECK(typedMove(at, "P@d6", L::English) == pawn);
    CHECK(!typedMoves(at, "@d", L::English).empty());
    // French: "C@d4" a knight, "@d6" a pawn; the moves shown in French letters.
    const auto french = shownOf(typedMoves(at, "C@d", L::French));
    CHECK(has(french, "C@d4"));
    CHECK(typedMove(at, "C@d4", L::French) == r.tree->main.moves[15].move);
    CHECK(typedMove(at, "@d6", L::French) == pawn);
    // English letters read in French too.
    CHECK(typedMove(at, "N@d4", L::French) == r.tree->main.moves[15].move);
    // A drop the rules refuse: a pawn on the eighth rank, a queen not in the reserve.
    CHECK_FALSE(typedMove(at, "@d8", L::English));
    CHECK_FALSE(typedMove(at, "Q@d4", L::English));
    // The keys that open the field: '@' and 'P' where a piece may be dropped.
    CHECK(beginsMove('@', L::French, true));
    CHECK(beginsMove('P', L::English, true));
    CHECK_FALSE(beginsMove('@', L::French));
}

TEST_CASE("board variant: the notation's drops in the interface's letters and figurines") {
    CHECK(sanIn("N@d4", L::French) == "C@d4");
    CHECK(sanIn("P@d6", L::French) == "@d6");
    CHECK(sanIn("P@d6", L::German) == "@d6");
    CHECK(sanIn("P@d6", L::English) == "P@d6");  // as Lichess writes it
    CHECK(sanIn("Q@e7+", L::Russian) == "Ф@e7+");
    const auto knight = figurineOf("N@d4");
    REQUIRE(knight);
    CHECK(knight->type == chess::PieceType::KNIGHT);
    CHECK(knight->rest == "@d4");
    const auto pawn = figurineOf("P@d6");
    REQUIRE(pawn);
    CHECK(pawn->type == chess::PieceType::PAWN);
    CHECK(pawn->rest == "@d6");
    const auto bare = figurineOf("@d6");
    REQUIRE(bare);
    CHECK(bare->type == chess::PieceType::PAWN);
    CHECK(bare->rest == "@d6");
    CHECK_FALSE(figurineOf("Pe4"));  // no pawn's letter in chess's SAN
    // The positions a notation walks, a variant's on its own board.
    const auto r = read(CRAZYHOUSE);
    GamePosition at(r.tree->main, false, Variant::Crazyhouse, 15);
    CHECK(at.chessBoard() == nullptr);
    CHECK(at.fullMoveNumber() == 8);
    CHECK(at.sideToMove() == chess::Color::BLACK);
    CHECK(at.san(r.tree->main.moves[15].move) == "N@d4");
    at.play(r.tree->main.moves[15].move);
    CHECK(at.sideToMove() == chess::Color::WHITE);
    const GamePosition chess(r.tree->main, false, Variant::Standard, 0);
    CHECK(chess.chessBoard() != nullptr);
}

TEST_CASE("board variant: the end said after the moves, the checks given and the king's distance beside the names") {
    const auto three = read(THREE_CHECK);
    CHECK(variantEndText(three.tree->main, Variant::ThreeCheck) == "Three-check · 1-0 · the third check");
    const auto end = lineEnd(three.tree->main, Variant::ThreeCheck);
    CHECK(end.reason == study::EndReason::ThirdCheck);
    const auto at15 = boardPosition(three.tree->main, Variant::ThreeCheck, 15);
    CHECK(variantPlayerText(at15, study::WHITE_SIDE) == "checks given ●○○");
    CHECK(variantPlayerText(at15, study::BLACK_SIDE) == "checks given ○○○");
    // A game going on: its variant alone; a result the rules see without one written.
    CHECK(variantEndText(read(CRAZYHOUSE).tree->main, Variant::Crazyhouse) == "Crazyhouse");
    auto unwritten   = three.tree->main;
    unwritten.result = "*";
    CHECK(variantEndText(unwritten, Variant::ThreeCheck) == "Three-check · 1-0 · the third check");
    // The king of the hill (the mockup's position): the white king two squares from the centre, the black one three.
    const auto hill =
        *VariantBoard::fromFen("r1b1r1k1/ppp2ppp/5n2/2bP4/8/2N2PK1/PPPB2PP/R4B1R b - - 4 12", Variant::KingOfTheHill);
    CHECK(centreDistance(hill, study::WHITE_SIDE) == 2);
    CHECK(centreDistance(hill, study::BLACK_SIDE) == 3);
    CHECK(variantPlayerText(hill, study::WHITE_SIDE) == "king 2 squares from the centre");
    const auto horde = VariantBoard(Variant::Horde);
    CHECK(centreDistance(horde, study::WHITE_SIDE) == -1);  // no white king
    CHECK(variantPlayerText(horde, study::WHITE_SIDE).empty());
    // Each variant's rule in one line, and why each function of chess's is off.
    for (const auto v : {Variant::ThreeCheck, Variant::KingOfTheHill, Variant::RacingKings, Variant::Horde,
                         Variant::Antichess, Variant::Atomic, Variant::Crazyhouse}) {
        CHECK(!variantRule(v).empty());
        CHECK(!variantLabel(v).empty());
        for (const auto what :
             {VariantOff::Analysis, VariantOff::Tree, VariantOff::Questions, VariantOff::Endgames, VariantOff::Training,
              VariantOff::Lichess, VariantOff::Play, VariantOff::Eboard, VariantOff::Other})
            CHECK(!variantOffText(v, what).empty());
    }
    CHECK(variantOffText(Variant::Crazyhouse, VariantOff::Tree).rfind("A crazyhouse game", 0) == 0);
}

TEST_CASE("board variant: a FEN that can only be a variant's, read as that variant's position") {
    CHECK(variantOfFen("r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8") ==
          Variant::Crazyhouse);
    CHECK(variantOfFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR/Pp w KQkq - 0 1") == Variant::Crazyhouse);
    CHECK(variantOfFen("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1 +1+0") == Variant::ThreeCheck);
    CHECK(variantOfFen("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 3+3 0 1") == Variant::ThreeCheck);
    CHECK_FALSE(variantOfFen("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));
    CHECK_FALSE(variantOfFen("8/8/8/8/8/8/krbnNBRK/qrbnNBRQ w - - 0 1"));  // racing kings' start: a chess FEN too
    // A PGN's first line, words: no FEN.
    CHECK_FALSE(variantOfFen("[Event \"Variants of our own\"]"));
    CHECK_FALSE(variantOfFen("1. e4 e5 2. Nf3 +1+0"));
    CHECK_FALSE(variantOfFen("[Variant \"Crazyhouse\"]"));
    // The Board reads it so in the Chess space; the Engines space reads chess as before.
    const auto text = readBoardText("r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8", true);
    CHECK(text.kind == BoardText::Kind::Position);
    CHECK(text.variant == Variant::Crazyhouse);
    CHECK(text.fen == "r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8");
    const auto chess = readBoardText("r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8");
    CHECK(chess.variant == Variant::Standard);
    // A crazyhouse game's PGN read as games, its tag pairs no FEN.
    const auto games = readBoardText(CRAZYHOUSE, true);
    CHECK(games.kind == BoardText::Kind::Games);
    // A FEN of no position of it: said.
    const auto bad = readBoardText("8/8/8/8/8/8/8/8[Q] w - - 0 1", true);
    CHECK(bad.kind == BoardText::Kind::Nothing);
    CHECK(!bad.error.empty());
}

TEST_CASE("board variant: the PGN written with its Variant tag and read back the same; recent.json keeps it apart") {
    const auto r   = read(CRAZYHOUSE);
    const auto pgn = gamePgn(*r.tree, Variant::Crazyhouse);
    CHECK(pgn.find("[Variant \"Crazyhouse\"]") != std::string::npos);
    CHECK(pgn.find("8. Nc3 N@d4 9. Qe4 P@f5") != std::string::npos);
    const auto again = study::readPgnGame(pgn, true);
    REQUIRE(again.tree);
    CHECK(again.variant == Variant::Crazyhouse);
    CHECK(gamePgn(*again.tree, Variant::Crazyhouse) == pgn);
    // Chess960 and chess as before.
    const auto chess = study::readPgnGame("[Event \"?\"]\n\n1. e4 e5 *\n");
    REQUIRE(chess.tree);
    CHECK(gamePgn(*chess.tree, Variant::Standard) == gamePgn(*chess.tree, false));
    // recent.json: a variant's PGN under its own key, "pgn" empty for a program that knows no variant.
    nlohmann::json entry;
    putRecentPgn(entry, *r.tree, false, Variant::Crazyhouse);
    CHECK(entry["pgn"] == "");
    CHECK(entry["variant"] == "Crazyhouse");
    CHECK(!study::readPgnGame(entry["pgn"].get<std::string>()).tree);  // what such a program reads: nothing
    const auto back = readRecentPgn(entry);
    REQUIRE(back);
    CHECK(back->variant == Variant::Crazyhouse);
    CHECK_FALSE(back->chess960);
    REQUIRE(back->tree.main.moves.size() == r.tree->main.moves.size());
    for (std::size_t i = 0; i < back->tree.main.moves.size(); ++i)
        CHECK(back->tree.main.moves[i].move == r.tree->main.moves[i].move);
    // A chess game's entry as before.
    nlohmann::json plain;
    putRecentPgn(plain, *chess.tree, false, Variant::Standard);
    CHECK(!plain.contains("variant_pgn"));
    const auto plain_back = readRecentPgn(plain);
    REQUIRE(plain_back);
    CHECK(plain_back->variant == Variant::Standard);
}

TEST_CASE("board variant: a variant's moves never reach chess.hpp's board, by mistake either") {
    const auto r     = read(CRAZYHOUSE);
    const auto& game = r.tree->main;
    // Its start, crazyhouse's with its reserve, is no start of chess.hpp's: the standard start for chess's boardAt().
    CHECK(boardAt(game, false, 10).getFen() == chess::constants::STARTPOS);
    // From chess's start, boardAt() stops at the first drop: the position before it, as chess.hpp has it.
    auto from_chess      = game;
    from_chess.start_fen = std::string(chess::constants::STARTPOS);
    const auto chess     = boardAt(from_chess, false, static_cast<int>(game.moves.size()));
    CHECK(chess.getFen() == "r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R b KQ - 3 8");
    // playMove() leaves a drop unmade.
    auto board = chess;
    playMove(board, game.moves[15].move);
    CHECK(board.getFen() == chess.getFen());
    // A start chess.hpp cannot hold (crazyhouse's reserve, horde's White without a king): the standard start.
    CHECK_FALSE(chessStart(study::variantStartFen(Variant::Horde)));
    CHECK_FALSE(chessStart("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR[] w KQkq - 0 1"));
    CHECK(chessStart(chess::constants::STARTPOS));
    ReplayGame horde;
    horde.start_fen = std::string(study::variantStartFen(Variant::Horde));
    CHECK(boardAt(horde, false, 0).getFen() == chess::constants::STARTPOS);
    // The analysis's position stops there too.
    CHECK(analysisPosition(game, false, 10).moves.empty());
    const auto position = analysisPosition(from_chess, false, static_cast<int>(game.moves.size()));
    CHECK(position.moves.size() == 15);
    // The PGN writer's chess path, given a variant's game: "--" for a drop, never chess.hpp's move.
    const auto as_chess = study::writePgnGame(*r.tree);
    CHECK(as_chess.find("Nc3 --") != std::string::npos);
}
