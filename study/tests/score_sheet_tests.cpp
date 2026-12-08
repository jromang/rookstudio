// A game typed from a score sheet (#166, mockup M24, board 1): the moves that cannot be played wait as written, the
// moves most likely meant are offered for the first of them and ranked by how far the sheet then plays, the waiting
// moves survive the PGN, a pair inserted or removed replays the rest, and the clock times typed after a move. The game
// is one of the Lichess database's of January 2013 (CC0), its moves only.

#include <doctest/doctest.hpp>

#include <chrono>
#include <string>
#include <vector>

#include <study/event_games.hpp>
#include <study/game_tree.hpp>
#include <study/imported_game.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/score_sheet.hpp>
#include <study/store.hpp>

#include "test_support.hpp"

using namespace fcg;
using namespace fcg::study;

namespace {

constexpr const char* GAME =
    "1.e4 c5 2.Nf3 d6 3.d4 cxd4 4.Nxd4 Nf6 5.Nc3 e5 6.Nb3 Be6 7.Be2 Be7 8.Be3 O-O 9.O-O a6 10.a4 Nc6 11.f4 exf4 "
    "12.Bxf4 Ne5 13.Nd5 Rc8 14.Bd3 Nfg4 15.h3 Bxd5 16.exd5 Qb6+ 17.Kh1 Nf2+ 18.Rxf2 Qxf2 19.Bxe5 dxe5 20.Qh5 f5 "
    "21.Rf1 Qh4 22.Qxh4 Bxh4 23.Bxf5 Rcd8 24.Be6+ Kh8 25.Re1 Bf6 26.Nc5 Rb8 27.Nd7 Rfd8 28.Nxb8 Rxb8 29.c4 g6 "
    "30.c5 Kg7 31.b4 Kf8 32.d6 Ke8 33.b5 axb5 34.axb5 Ra8 35.c6 bxc6 36.bxc6 Bd8 37.c7 1-0";

std::vector<PendingMove> gameMoves() { return readSheetMoves(GAME, ClockReading::HoursMinutes); }

GameTree emptyTree() {
    GameTree tree;
    tree.main.start_fen = std::string(chess::constants::STARTPOS);
    return tree;
}

// The sheet typed into an empty game: its moves until one cannot be played, the rest waiting.
GameTree typed(const std::vector<PendingMove>& sheet) {
    auto tree = emptyTree();
    (void)appendToLine(tree, -1, false, sheet);
    return tree;
}

std::string san(const chess::Board& board, chess::Move m) { return chess::uci::moveToSan(board, m); }

}  // namespace

TEST_CASE("score sheet: a move as written, its capture sign required, its check sign aside") {
    chess::Board board;
    CHECK(sheetMove(board, "e4").has_value());
    CHECK(sheetMove(board, "Nf3+").has_value());  // a check sign that is none is passed over
    CHECK_FALSE(sheetMove(board, "Nxf3").has_value());
    CHECK_FALSE(sheetMove(board, "Nd3").has_value());
    board.setFen("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2");
    CHECK(sheetMove(board, "exd5").has_value());
    CHECK(sheetMove(board, "exd5!?").has_value());
    CHECK_FALSE(sheetMove(board, "e6").has_value());
    board.setFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    CHECK(sheetMove(board, "0-0").has_value());
    CHECK(sheetMove(board, "O-O-O").has_value());
    // Two rooks go to d1: the SAN must say which.
    board.setFen("4k3/8/8/8/8/8/4K3/R6R w - - 0 1");
    CHECK_FALSE(sheetMove(board, "Rd1").has_value());
    CHECK(sheetMove(board, "Rad1").has_value());
    CHECK(sheetFault(board, "Rd1").fault == SheetFault::Ambiguous);
}

TEST_CASE("score sheet: the whole game typed plays to its end, nothing waiting") {
    const auto tree = typed(gameMoves());
    CHECK(tree.main.moves.size() == 73);
    CHECK(tree.main.pending.empty());
}

TEST_CASE("score sheet: 14.Nd3 for 14.Bd3 waits with the 46 moves after it, and Bd3 is offered first") {
    auto sheet    = gameMoves();
    sheet[26].san = "Nd3";
    auto tree     = typed(sheet);
    REQUIRE(tree.main.moves.size() == 26);
    REQUIRE(tree.main.pending.size() == 47);
    // Typed after it, a move waits too, even one that would play.
    const auto board = lineEnd(tree, -1, false);
    const auto fault = sheetFault(board, "Nd3");
    CHECK(fault.fault == SheetFault::NoneReaches);
    CHECK(fault.piece == chess::PieceType::KNIGHT);
    CHECK(fault.square == chess::Square(chess::Square::SQ_D3).index());

    const auto t0     = std::chrono::steady_clock::now();
    const auto search = findRepairs(board, tree.main.pending);
    const auto ms     = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    MESSAGE("repairs of 14.Nd3: " << ms << " ms, " << search.pairs_tried << " pairs tried, " << search.candidates.size()
                                  << " candidates");
    REQUIRE(search.candidates.size() >= 4);
    const auto& c = search.candidates;
    CHECK(san(board, c[0].moves[0]) == "Bd3");
    CHECK(c[0].kind == RepairKind::Letter);
    CHECK(c[0].plays == 46);
    CHECK(c[0].stop == -1);
    CHECK(c[0].reach == "37.c7");
    CHECK(san(board, c[1].moves[0]) == "Qd3");
    CHECK(c[1].kind == RepairKind::Letter);
    CHECK(c[1].plays == 11);
    CHECK(c[1].reach == "20.Qh5");
    CHECK(san(board, c[2].moves[0]) == "Nd2");
    CHECK(c[2].kind == RepairKind::Square);
    CHECK(c[2].plays == 11);
    CHECK(c[2].reach == "20.Qh5");
    CHECK(san(board, c[3].moves[0]) == "Nd4");
    CHECK(c[3].kind == RepairKind::Square);
    CHECK(c[3].plays == 8);
    CHECK(c[3].reach == "18…Qxf2");
    // A pair would let 11 moves play at most: not offered beside a repair that plays them all.
    for (const auto& cand : c) CHECK(cand.kind != RepairKind::Pair);

    // Taken: the rest plays, the game is the one played.
    CHECK(applyRepair(tree, -1, false, c[0]) == 47);
    CHECK(tree.main.pending.empty());
    CHECK(tree.main.moves.size() == 73);
    CHECK(tree.main.moves[26].san == "Bd3");
}

TEST_CASE("score sheet: 21.Rf1 Qh4 forgotten, the pair offered first with 21...Qh4 alone, then 21.Qh4") {
    auto sheet = gameMoves();
    sheet.erase(sheet.begin() + 40, sheet.begin() + 42);
    auto tree = typed(sheet);
    REQUIRE(tree.main.moves.size() == 40);
    REQUIRE(tree.main.pending.size() == 31);
    const auto board = lineEnd(tree, -1, false);
    CHECK(sheetFault(board, tree.main.pending.front().san).fault == SheetFault::NothingToTake);

    const auto t0     = std::chrono::steady_clock::now();
    const auto search = findRepairs(board, tree.main.pending);
    const auto ms     = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    REQUIRE(search.candidates.size() >= 2);
    const auto& pair = search.candidates[0];
    MESSAGE("repairs of 21.Qxh4: " << ms << " ms, " << search.pairs_tried << " pairs tried, " << pair.firsts.size()
                                   << " White moves fit before 21...Qh4");
    CHECK(pair.kind == RepairKind::Pair);
    CHECK(pair.only_reply);
    CHECK(pair.plays == 30);
    CHECK(pair.stop == -1);
    const auto after_x = [&](chess::Move x) {
        auto b = board;
        b.makeMove<true>(x);
        return b;
    };
    CHECK(san(after_x(pair.moves[0]), pair.moves[1]) == "Qh4");
    bool rook = false;
    for (const auto& x : pair.firsts) rook = rook || san(board, x) == "Rf1";
    CHECK(rook);
    // "21.Qh4", without the capture, lets the whole sheet play too, but gives the queen for a bishop: after.
    const auto& quiet = search.candidates[1];
    CHECK(quiet.kind == RepairKind::Capture);
    CHECK(san(board, quiet.moves[0]) == "Qh4");
    CHECK(quiet.plays == 30);
    CHECK(quiet.material < pair.material);
    // 21.Qxh7+ (the square h7 read h4) lets none of them play: left out beside those that let them all play.
    for (const auto& c : search.candidates) CHECK(c.plays > 0);

    // The engine's order puts 21.Rf1 first; the pair taken with it gives back the game played.
    auto ordered = pair;
    for (const auto& x : pair.firsts)
        if (san(board, x) == "Rf1") orderPairFirsts(ordered, {x});
    CHECK(san(board, ordered.moves[0]) == "Rf1");
    CHECK(applyRepair(tree, -1, false, ordered) == 33);
    CHECK(tree.main.pending.empty());
    REQUIRE(tree.main.moves.size() == 73);
    CHECK(tree.main.moves[40].san == "Rf1");
    CHECK(tree.main.moves[41].san == "Qh4");
}

TEST_CASE("score sheet: candidates that let no move play kept only when no candidate lets one play") {
    // The sheet's last move cannot be played: nothing waits after it, every candidate plays 0, and they are offered.
    auto last = typed(readSheetMoves("1.e4 e5 2.Nd3", ClockReading::HoursMinutes));
    REQUIRE(last.main.pending.size() == 1);
    const auto board  = lineEnd(last, -1, false);
    const auto search = findRepairs(board, last.main.pending);
    REQUIRE_FALSE(search.candidates.empty());
    for (const auto& c : search.candidates) CHECK(c.plays == 0);
    CHECK(search.candidates.front().kind == RepairKind::Letter);  // at an equal count, a letter first: Bd3
    // With a move after it that plays after Nf3 only, the others go.
    auto more        = typed(readSheetMoves("1.e4 e5 2.Nd3 Nc6 3.Nxe5", ClockReading::HoursMinutes));
    const auto found = findRepairs(lineEnd(more, -1, false), more.main.pending);
    REQUIRE_FALSE(found.candidates.empty());
    CHECK(san(board, found.candidates.front().moves[0]) == "Nf3");
    for (const auto& c : found.candidates) CHECK(c.plays > 0);
}

TEST_CASE("score sheet: an Open Sicilian's 3.d4 cxd4 forgotten, the pair before the capture sign dropped") {
    // 3.Nxd4 typed after 2...d6: "3.Nd4" (the sign dropped) and the pair 3.d4 cxd4 let the same moves play with the
    // same material; the "x" written says a capture happened, which the pair explains.
    auto tree = typed(readSheetMoves("1.e4 c5 2.Nf3 d6 3.Nxd4 Nf6 4.Nc3 a6", ClockReading::HoursMinutes));
    REQUIRE(tree.main.moves.size() == 4);
    const auto board  = lineEnd(tree, -1, false);
    const auto search = findRepairs(board, tree.main.pending);
    REQUIRE(search.candidates.size() >= 2);
    const auto& pair = search.candidates[0];
    CHECK(pair.kind == RepairKind::Pair);
    auto after_x = board;
    after_x.makeMove<true>(pair.moves[0]);
    CHECK(san(board, pair.moves[0]) == "d4");
    CHECK(san(after_x, pair.moves[1]) == "cxd4");
    CHECK(pair.plays == 3);
    CHECK(search.candidates[1].kind == RepairKind::Capture);
    CHECK(san(board, search.candidates[1].moves[0]) == "Nd4");
    CHECK(search.candidates[1].plays == 3);
    // A capture sign added keeps its place before a pair: "Bc6" for 4.Bxc6 (the test below) stays first.
}

TEST_CASE("score sheet: two moves swapped with the side's next one") {
    // 3.Bc4 Nf6 4.O-O written as 3.O-O Nf6 4.Bc4: castling waits behind the bishop.
    auto tree = typed(readSheetMoves("1.e4 e5 2.Nf3 Nc6 3.O-O Nf6 4.Bc4 Bc5 5.c3 d6", ClockReading::HoursMinutes));
    REQUIRE(tree.main.moves.size() == 4);
    REQUIRE(tree.main.pending.size() == 6);
    const auto board  = lineEnd(tree, -1, false);
    const auto search = findRepairs(board, tree.main.pending);
    REQUIRE_FALSE(search.candidates.empty());
    const auto& swap = search.candidates.front();
    CHECK(swap.kind == RepairKind::Swap);
    CHECK(swap.plays == 5);
    CHECK(swap.consumed == 3);
    CHECK(san(board, swap.moves[0]) == "Bc4");
    CHECK(applyRepair(tree, -1, false, swap) == 6);
    CHECK(tree.main.pending.empty());
    CHECK(tree.main.moves[4].san == "Bc4");
    CHECK(tree.main.moves[6].san == "O-O");
}

TEST_CASE("score sheet: a pair written twice, dropped, the rest played (#183)") {
    // 2.Nf3 Nc6 copied twice: the knights stand on f3 and c6 already, and without the copy the sheet plays on.
    auto tree = typed(readSheetMoves("1.e4 e5 2.Nf3 Nc6 3.Nf3 Nc6 3.Bb5 a6 4.Ba4 Nf6", ClockReading::HoursMinutes));
    REQUIRE(tree.main.moves.size() == 4);
    REQUIRE(tree.main.pending.size() == 6);
    const auto search = findRepairs(lineEnd(tree, -1, false), tree.main.pending);
    REQUIRE_FALSE(search.candidates.empty());
    const auto& twice = search.candidates.front();
    CHECK(twice.kind == RepairKind::Twice);
    CHECK(twice.moves.empty());
    CHECK(twice.consumed == 2);
    CHECK(twice.plays == 5);
    CHECK(twice.stop == -1);
    CHECK(applyRepair(tree, -1, false, twice) == 4);
    CHECK(tree.main.pending.empty());
    std::string line;
    for (const auto& m : tree.main.moves) line += (line.empty() ? "" : " ") + m.san;
    CHECK(line == "e4 e5 Nf3 Nc6 Bb5 a6 Ba4 Nf6");
    // Not offered when nothing plays after the pair: dropping it would leave nothing to play.
    auto other = typed(readSheetMoves("1.e4 e5 2.Nf3 Nc6 3.Nc3 Nf6 4.Nc3 Nf6", ClockReading::HoursMinutes));
    REQUIRE(other.main.moves.size() == 6);
    const auto found = findRepairs(lineEnd(other, -1, false), other.main.pending);
    for (const auto& c : found.candidates) CHECK(c.kind != RepairKind::Twice);
}

TEST_CASE("score sheet: the capture sign, missing or written where nothing is taken") {
    auto tree = typed(readSheetMoves("1.e4 e5 2.Nf3 Nc6 3.Bb5 a6 4.Bc6 dxc6 5.O-O", ClockReading::HoursMinutes));
    REQUIRE(tree.main.moves.size() == 6);
    const auto board = lineEnd(tree, -1, false);
    CHECK(sheetFault(board, "Bc6").fault == SheetFault::TakesUnsaid);
    const auto search = findRepairs(board, tree.main.pending);
    REQUIRE_FALSE(search.candidates.empty());
    CHECK(search.candidates[0].kind == RepairKind::Capture);
    CHECK(san(board, search.candidates[0].moves[0]) == "Bxc6");
    CHECK(search.candidates[0].plays == 2);
    // A pawn's capture written without its sign is read as one: its files say it.
    chess::Board pawns;
    pawns.setFen("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2");
    CHECK(sheetMove(pawns, "ed5").has_value());
}

TEST_CASE("score sheet: the moves waiting survive the PGN and a database, and are written the same again") {
    auto sheet                    = gameMoves();
    sheet[26].san                 = "Nd3";
    auto tree                     = typed(sheet);
    tree.main.headers             = {{"White", "A"}, {"Black", "B"}, {"TimeControl", "5400+30"}};
    tree.main.result              = "1-0";
    tree.main.pending[0].clock_ms = 72 * 60 * 1000;
    tree.main.pending[1].emt_ms   = 3 * 60 * 1000 + 40 * 1000;
    // A variation of 13...Rc8 with a move of its own waiting.
    tree.variations.push_back({-1, 25, {}, {}});
    (void)appendToLine(tree, 0, false, readSheetMoves("Qb6 Kh1 Qxb3 Nd9", ClockReading::HoursMinutes));
    REQUIRE(tree.variations[0].moves.size() == 3);
    REQUIRE(tree.variations[0].pending.size() == 1);

    const auto pgn = writePgnGame(tree, {});
    CHECK(pgn.find("[%rs pending \"14.Nd3 1:12:00 Nfg4 +0:03:40 15.h3") != std::string::npos);
    const auto read = readPgnGame(pgn);
    REQUIRE(read.tree);
    CHECK(read.error.empty());
    CHECK(read.tree->main.pending == tree.main.pending);
    REQUIRE(read.tree->variations.size() == 1);
    CHECK(read.tree->variations[0].pending == tree.variations[0].pending);
    CHECK(read.tree->main.moves.back().notes.commands.empty());
    CHECK(writePgnGame(*read.tree, {}) == pgn);

    ImportedGame stored;
    REQUIRE(readImportedGame(pgn, stored));
    const auto back = readPgnGame(importedPgn(stored));
    REQUIRE(back.tree);
    CHECK(back.tree->main.pending == tree.main.pending);

    // Clock times alone, which a database keeps apart from the text: written back with the moves.
    auto timed = typed(readSheetMoves("1.e4 1:29 c5 1:30:15 2.Nf3 0:59:59.5", ClockReading::HoursMinutes));
    ImportedGame kept;
    REQUIRE(readImportedGame(writePgnGame(timed, {}), kept));
    CHECK(kept.text.empty());
    REQUIRE(kept.clocks.size() == 3);
    const auto timed_back = readPgnGame(importedPgn(kept));
    REQUIRE(timed_back.tree);
    REQUIRE(timed_back.tree->main.moves.size() == 3);
    CHECK(timed_back.tree->main.moves[0].clock_ms == 89 * 60 * 1000);
    CHECK(timed_back.tree->main.moves[1].clock_ms == (90 * 60 + 15) * 1000);
    CHECK(timed_back.tree->main.moves[2].clock_ms == 3599500);

    // A sheet whose first move already waits: its moves before the game's first.
    auto none = typed(readSheetMoves("1.e5 e5", ClockReading::HoursMinutes));
    REQUIRE(none.main.moves.empty());
    REQUIRE(none.main.pending.size() == 2);
    const auto none_pgn  = writePgnGame(none, {});
    const auto none_read = readPgnGame(none_pgn);
    REQUIRE(none_read.tree);
    CHECK(none_read.tree->main.pending == none.main.pending);
    CHECK(none_read.tree->main.pre_comment.empty());
}

TEST_CASE("score sheet: a pasted sheet's moves after the one it stops at") {
    const std::string pgn = "[Event \"?\"]\n\n1.e4 e5 2.Nf3 Nc6 3.Bf5 {[%clk 0:59:00]} a6 (3...Nf6) 4.Ba4 1-0\n";
    const auto read       = readPgnGame(pgn);
    REQUIRE(read.tree);
    REQUIRE(read.tree->main.moves.size() == 4);
    std::string result;
    const auto rest = sheetRemainder(pgn, read.tree->main.moves.size(), &result);
    REQUIRE(rest.size() == 3);
    CHECK(result == "1-0");
    CHECK(rest[0].san == "Bf5");
    CHECK(rest[0].clock_ms == 59 * 60 * 1000);
    CHECK(rest[1].san == "a6");
    CHECK(rest[2].san == "Ba4");
}

TEST_CASE("score sheet: a pair inserted before a move or removed with its reply, the rest replayed") {
    auto tree = typed(readSheetMoves("1.e4 e5 2.Nf3 Nc6 3.Bb5 a6 4.Ba4 Nf6", ClockReading::HoursMinutes));
    tree.main.moves[4].notes.after = "the Spanish";
    // A variation of 4...Nf6, after the pair: it follows its move.
    tree.variations.push_back({-1, 7, {}, {}});
    (void)appendToLine(tree, 0, false, readSheetMoves("b5 Bb3", ClockReading::HoursMinutes));
    REQUIRE(tree.variations[0].moves.size() == 2);

    // 2.Nf3 Nc6 removed: 3.Bb5 still plays, 3...a6 4.Ba4 Nf6 too, and the variation with them.
    auto removed               = tree;
    const auto [line, waiting] = rewriteLine(removed, -1, false, 2, 2, {});
    CHECK(line == -1);
    CHECK(waiting == 0);
    REQUIRE(removed.main.moves.size() == 6);
    CHECK(removed.main.moves[2].san == "Bb5");
    CHECK(removed.main.moves[2].notes.after == "the Spanish");
    REQUIRE(removed.variations.size() == 1);
    CHECK(removed.variations[0].from == 5);
    CHECK(removed.variations[0].moves.size() == 2);

    // Put back before 3.Bb5: the game as it was.
    auto board     = boardAt(removed.main, false, 2);
    const auto nf3 = *sheetMove(board, "Nf3");
    board.makeMove<true>(nf3);
    const auto nc6 = *sheetMove(board, "Nc6");
    auto back      = removed;
    (void)rewriteLine(back, -1, false, 2, 0, {nf3, nc6});
    REQUIRE(back.main.moves.size() == 8);
    CHECK(back.main.moves[4].san == "Bb5");
    CHECK(back.main.pending.empty());
    REQUIRE(back.variations.size() == 1);
    CHECK(back.variations[0].from == 7);

    // In 4.Bxc6, the knight taken came with 2...Nc6: without it the capture no longer plays, and waits.
    auto spanish = typed(readSheetMoves("1.e4 e5 2.Nf3 Nc6 3.Bb5 a6 4.Bxc6 dxc6", ClockReading::HoursMinutes));
    spanish.variations.push_back({-1, 7, {}, {}});
    (void)appendToLine(spanish, 0, false, readSheetMoves("bxc6", ClockReading::HoursMinutes));
    const auto w = rewriteLine(spanish, -1, false, 2, 2, {}).second;
    CHECK(w == 2);
    CHECK(spanish.main.moves.size() == 4);
    CHECK(spanish.main.pending.front().san == "Bxc6");
    CHECK(spanish.variations.empty());  // its move waits now
}

TEST_CASE("score sheet: clock times typed after a move") {
    CHECK(clockReading("5400+30") == ClockReading::HoursMinutes);
    CHECK(clockReading("300+2") == ClockReading::MinutesSeconds);
    CHECK(clockReading("") == ClockReading::HoursMinutes);
    CHECK(clockReading("?") == ClockReading::HoursMinutes);
    CHECK(clockReading("40/7200:3600") == ClockReading::HoursMinutes);
    CHECK(typedTime("1:12", ClockReading::HoursMinutes) == 72 * 60 * 1000);
    CHECK(typedTime("1:12", ClockReading::MinutesSeconds) == 72 * 1000);
    CHECK(typedTime("1:12:30", ClockReading::MinutesSeconds) == (3600 + 12 * 60 + 30) * 1000);
    CHECK(typedTime("0:45", ClockReading::MinutesSeconds) == 45 * 1000);
    CHECK(typedTime("0:45.5", ClockReading::MinutesSeconds) == 45500);
    CHECK_FALSE(typedTime("1:72", ClockReading::HoursMinutes));
    CHECK_FALSE(typedTime("1:12:60", ClockReading::HoursMinutes));
    CHECK_FALSE(typedTime("45", ClockReading::HoursMinutes));
    CHECK_FALSE(typedTime("a:12", ClockReading::HoursMinutes));
    CHECK(typedSpent("3:40") == 220 * 1000);
    CHECK(typedSpent("1:03:40") == (3600 + 220) * 1000);
    CHECK(sheetTime(72 * 60 * 1000) == "1:12:00");

    auto e = readTypedEntry("Bd3 1:12 +3:40", ClockReading::HoursMinutes);
    CHECK(e.move == "Bd3");
    CHECK(e.clock_ms == 72 * 60 * 1000);
    CHECK(e.emt_ms == 220 * 1000);
    CHECK(e.bad_time.empty());
    e = readTypedEntry("Bd3 1:72", ClockReading::HoursMinutes);
    CHECK(e.move == "Bd3");
    CHECK(e.bad_time == "1:72");
    CHECK_FALSE(e.clock_ms);
    e = readTypedEntry("1:12", ClockReading::MinutesSeconds);  // a time alone: for the move shown
    CHECK(e.move.empty());
    CHECK(e.clock_ms == 72 * 1000);
    e = readTypedEntry("Qb6+ !?", ClockReading::HoursMinutes);
    CHECK(e.move == "Qb6+!?");

    CHECK(typedResult("1-0") == "1-0");
    CHECK(typedResult("0-1") == "0-1");
    CHECK(typedResult("1/2") == "1/2-1/2");
    CHECK(typedResult("½-½") == "1/2-1/2");
    CHECK_FALSE(typedResult("Nf3"));

    std::string result;
    const auto moves =
        readSheetMoves("14.Nd3 1:12 Nfg4 +0:30 15.h3 15...Bxd5 1-0", ClockReading::MinutesSeconds, &result);
    REQUIRE(moves.size() == 4);
    CHECK(moves[0].san == "Nd3");
    CHECK(moves[0].clock_ms == 72 * 1000);
    CHECK(moves[1].emt_ms == 30 * 1000);
    CHECK(moves[3].san == "Bxd5");
    CHECK(result == "1-0");
}

TEST_CASE("event games: Berger tables for 8 players, each pair once, colours balanced") {
    const auto rounds = bergerRounds(8);
    REQUIRE(rounds.size() == 7);
    // FIDE's table: round 1 1-8 2-7 3-6 4-5, round 2 8-5 6-4 7-3 1-2 (from 1).
    CHECK(rounds[0] == EventRound{{0, 7}, {1, 6}, {2, 5}, {3, 4}});
    CHECK(rounds[1] == EventRound{{7, 4}, {5, 3}, {6, 2}, {0, 1}});
    CHECK(rounds[6] == EventRound{{3, 7}, {4, 2}, {5, 1}, {6, 0}});
    std::vector<std::vector<int>> met(8, std::vector<int>(8, 0));
    std::vector<int> whites(8, 0), blacks(8, 0);
    for (const auto& r : rounds) {
        CHECK(r.size() == 4);
        for (const auto& b : r) {
            ++met[static_cast<std::size_t>(b.white)][static_cast<std::size_t>(b.black)];
            ++met[static_cast<std::size_t>(b.black)][static_cast<std::size_t>(b.white)];
            ++whites[static_cast<std::size_t>(b.white)];
            ++blacks[static_cast<std::size_t>(b.black)];
        }
    }
    for (int a = 0; a < 8; ++a) {
        for (int b = 0; b < 8; ++b)
            if (a != b) CHECK(met[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] == 1);
        CHECK(std::abs(whites[static_cast<std::size_t>(a)] - blacks[static_cast<std::size_t>(a)]) == 1);
    }
}

TEST_CASE("event games: Berger tables for 7 players, a bye each round, colours balanced") {
    const auto rounds = bergerRounds(7);
    REQUIRE(rounds.size() == 7);
    std::vector<std::vector<int>> met(7, std::vector<int>(7, 0));
    std::vector<int> whites(7, 0), blacks(7, 0), byes(7, 0);
    for (const auto& r : rounds) {
        CHECK(r.size() == 3);
        std::vector<bool> plays(7, false);
        for (const auto& b : r) {
            ++met[static_cast<std::size_t>(b.white)][static_cast<std::size_t>(b.black)];
            ++met[static_cast<std::size_t>(b.black)][static_cast<std::size_t>(b.white)];
            ++whites[static_cast<std::size_t>(b.white)];
            ++blacks[static_cast<std::size_t>(b.black)];
            plays[static_cast<std::size_t>(b.white)] = plays[static_cast<std::size_t>(b.black)] = true;
        }
        for (int p = 0; p < 7; ++p)
            if (!plays[static_cast<std::size_t>(p)]) ++byes[static_cast<std::size_t>(p)];
    }
    for (int a = 0; a < 7; ++a) {
        for (int b = 0; b < 7; ++b)
            if (a != b) CHECK(met[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] == 1);
        CHECK(byes[static_cast<std::size_t>(a)] == 1);
        CHECK(whites[static_cast<std::size_t>(a)] == 3);
        CHECK(blacks[static_cast<std::size_t>(a)] == 3);
    }
}

TEST_CASE("event games: a Swiss's first round by Elo, the players, the time control, the dates, the games") {
    const auto players = readEventPlayers(
        "1  Martin, Paul 1920\n2  Leroy, Anne 1875\n3. Garcia, Lucas 1810\nDubois, Emma 1790\n\n"
        "Bernard, Hugo 1765\nMoreau, Léa 1720\nPetit, Noah 1690\nRoux, Chloé 1650\n");
    REQUIRE(players.size() == 8);
    CHECK(players[0].name == "Martin, Paul");
    CHECK(players[0].elo == 1920);
    CHECK(players[2].name == "Garcia, Lucas");
    CHECK(readEventPlayers("Someone")[0].elo == 0);
    // The mockup's: 1-5, 6-2, 3-7, 8-4.
    CHECK(eloRound(players) == EventRound{{0, 4}, {5, 1}, {2, 6}, {7, 3}});
    CHECK(listedRound(5) == EventRound{{0, 1}, {2, 3}});

    CHECK(pgnTimeControl("90 min + 30 s") == "5400+30");
    CHECK(pgnTimeControl("90+30") == "5400+30");
    CHECK(pgnTimeControl("5400+30") == "5400+30");
    CHECK(pgnTimeControl("1h30+30") == "5400+30");
    CHECK(pgnTimeControl("90'+30''") == "5400+30");
    CHECK(pgnTimeControl("40/7200:3600") == "40/7200:3600");
    CHECK_FALSE(pgnTimeControl("fast"));
    CHECK(roundDate("2024.03.02", 3, 7) == "2024.03.16");
    CHECK(roundDate("2024.02.28", 2, 1) == "2024.02.29");
    CHECK(roundDate("2024.03.02", 3, 0) == "2024.03.02");
    CHECK(roundDate("2024.??.??", 3, 7) == "2024.??.??");

    EventSpec spec;
    spec.event        = "Club championship";
    spec.site         = "Lyon";
    spec.first_date   = "2024.03.02";
    spec.time_control = "5400+30";
    spec.players      = players;
    const auto t0     = std::chrono::steady_clock::now();
    const auto games  = eventGames(spec, bergerRounds(8), 1);
    const auto ms     = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    MESSAGE("28 games made in " << ms << " ms");
    REQUIRE(games.size() == 28);
    const auto tag = [](const ImportedGame& g, const std::string& key) {
        for (const auto& [k, v] : g.tags)
            if (k == key) return v;
        return std::string();
    };
    CHECK(tag(games[0], "Round") == "1");
    CHECK(tag(games[0], "Board") == "1");
    CHECK(tag(games[0], "White") == "Martin, Paul");
    CHECK(tag(games[0], "Black") == "Roux, Chloé");
    CHECK(tag(games[0], "WhiteElo") == "1920");
    CHECK(tag(games[0], "TimeControl") == "5400+30");
    CHECK(tag(games[0], "Result") == "*");
    CHECK(tag(games[9], "Round") == "3");
    CHECK(tag(games[9], "Board") == "2");
    CHECK(tag(games[9], "Date") == "2024.03.16");
    CHECK(games[0].plies == 0);
    CHECK(games[0].result == '*');

    // A later round: by score, no pair twice.
    const std::vector<EventRound> past = {eloRound(players)};
    const auto next                    = nextSwissRound(players, past, {{'1', '0', '=', '1'}});
    REQUIRE(next.size() == 4);
    for (const auto& b : next)
        for (const auto& old : past[0])
            CHECK_FALSE(
                ((b.white == old.white && b.black == old.black) || (b.white == old.black && b.black == old.white)));
}

TEST_CASE("event games: 28 games written into a database in one commit, empty, in round and board order") {
    fcg::test::ScratchDir dir("event-games");
    auto db = Database::create(dir / "club");
    EventSpec spec;
    spec.event      = "Club championship";
    spec.first_date = "2024.03.02";
    for (int i = 0; i < 8; ++i) spec.players.push_back({"Player " + std::to_string(i + 1), 2000 - 20 * i});
    const auto t0    = std::chrono::steady_clock::now();
    const auto added = db->append(eventGames(spec, bergerRounds(8), 1), true);
    const auto ms    = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    MESSAGE("28 games made and committed in " << ms << " ms");
    CHECK(added.added == 28);
    const auto snap = db->snapshot();
    REQUIRE(snap->games() == 28);
    CHECK(snap->row(added.first).plies == 0);
    CHECK(snap->row(added.first).round == "1");
    CHECK(snap->tag(added.first + 27, "Board") == "4");
    CHECK(snap->row(added.first + 27).round == "7");
    // Taken back as the sheet's Ctrl+Z does: marked deleted, in one commit.
    std::vector<GameId> ids;
    for (GameId id = added.first; id < added.first + 28; ++id) ids.push_back(id);
    db->setDeleted(ids, true);
    CHECK(db->snapshot()->deletedCount() == 28);
}
