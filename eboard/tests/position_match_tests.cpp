// What the board's pieces mean for the game (#132): a move made by hand is the legal move whose position they stand
// in, whatever order the pieces were lifted in; a take-back, a corrected move and two quick moves are seen; a board
// turned round is read the right way; a board half way through a move is shown square by square.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <eboard/position_match.hpp>

#include <eboard/simulated_board.hpp>

using namespace fcg::eboard;

namespace {

struct Game {
    std::vector<std::string> before;  // FENs: chess::Board has no virtual destructor to be kept in a vector
    chess::Board board;
    std::array<std::uint8_t, 64> codes = startCodes();

    explicit Game(const std::string& fen = std::string(chess::constants::STARTPOS)) : board(fen) {
        codes = toCodes(board);
    }
    void play(const std::string& uci) {
        before.push_back(board.getFen());
        board.makeMove(chess::uci::uciToMove(board, uci));
    }
    // The board's codes for a game position, as the hands will have left them.
    static std::array<std::uint8_t, 64> toCodes(const chess::Board& b) {
        static const std::uint8_t of[12] = {dgt::WPawn,   dgt::WKnight, dgt::WBishop, dgt::WRook,
                                            dgt::WQueen,  dgt::WKing,   dgt::BPawn,   dgt::BKnight,
                                            dgt::BBishop, dgt::BRook,   dgt::BQueen,  dgt::BKing};
        std::array<std::uint8_t, 64> c{};
        for (int sq = 0; sq < 64; ++sq) {
            const auto p      = b.at(chess::Square(sq));
            const int f       = (7 - sq / 8) * 8 + sq % 8;
            c[std::size_t(f)] = p == chess::Piece::NONE ? dgt::Empty : of[int(p.internal())];
        }
        return c;
    }
    void hand(const char* square, std::uint8_t code) { codes[std::size_t(field(square))] = code; }
    void hand(const char* from, const char* to) {
        const auto code = codes[std::size_t(field(from))];
        hand(from, dgt::Empty);
        hand(to, code);
    }
    Reading read() const {
        std::vector<Squares> pieces;
        for (const auto& fen : before) pieces.push_back(squaresOf(chess::Board(fen)));
        const chess::Board previous(before.empty() ? board.getFen() : before.back());
        return fcg::eboard::read(board, pieces, before.empty() ? nullptr : &previous,
                                 fromBoard(codes, Orientation::Normal));
    }
};

std::string uci(const Reading& r) {
    std::string s;
    for (const auto m : r.moves) s += (s.empty() ? "" : " ") + chess::uci::moveToUci(m);
    return s;
}

}  // namespace

TEST_CASE("eboard: the start position, the board lying either way") {
    const auto start = squaresOf(chess::Board());
    CHECK(fromBoard(startCodes(), Orientation::Normal) == start);
    CHECK(orientationOf(startCodes(), start) == Orientation::Normal);
    auto turned = startCodes();
    std::reverse(turned.begin(), turned.end());
    CHECK(orientationOf(turned, start) == Orientation::Rotated);
    CHECK(fromBoard(turned, Orientation::Rotated) == start);
    std::array<std::uint8_t, 64> empty{};
    CHECK_FALSE(orientationOf(empty, start));
}

TEST_CASE("eboard: a move, a capture, castling, en passant and a promotion made by hand") {
    Game game;
    CHECK(game.read().kind == Reading::Kind::InStep);

    game.hand("e2", "e4");
    auto r = game.read();
    CHECK(r.kind == Reading::Kind::Moves);
    CHECK(uci(r) == "e2e4");
    game.play("e2e4");

    for (const auto* move : {"d7d5"}) {
        game.hand("d7", "d5");
        CHECK(uci(game.read()) == move);
        game.play(move);
    }
    // The captured pawn lifted first, then the capturing pawn put in its place.
    game.hand("d5", dgt::Empty);
    CHECK(game.read().kind == Reading::Kind::Unknown);
    game.hand("e4", "d5");
    CHECK(uci(game.read()) == "e4d5");
    game.play("e4d5");

    Game castle("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    // The king first: the king on g1 with the rook still on h1 is no move, the rook put on f1 makes it castling.
    castle.hand("e1", "g1");
    CHECK(castle.read().kind == Reading::Kind::Unknown);
    castle.hand("h1", "f1");
    r = castle.read();
    REQUIRE(r.moves.size() == 1);
    CHECK(r.moves[0].typeOf() == chess::Move::CASTLING);
    // The rook first is a move of its own (Rf1), which the king put on g1 then replaces by castling.
    Game rook_first("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    rook_first.hand("h1", "f1");
    CHECK(uci(rook_first.read()) == "h1f1");
    rook_first.play("h1f1");
    rook_first.hand("e1", "g1");
    r = rook_first.read();
    CHECK(r.kind == Reading::Kind::Replaced);
    REQUIRE(r.moves.size() == 1);
    CHECK(r.moves[0].typeOf() == chess::Move::CASTLING);

    Game passant("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    passant.hand("e5", "d6");
    passant.hand("d5", dgt::Empty);
    r = passant.read();
    REQUIRE(r.moves.size() == 1);
    CHECK(r.moves[0].typeOf() == chess::Move::ENPASSANT);

    Game promote("4k3/1P6/8/8/8/8/8/4K3 w - - 0 1");
    promote.hand("b7", dgt::Empty);
    promote.hand("b8", dgt::WKnight);  // under-promotion: the piece put down says which
    CHECK(uci(promote.read()) == "b7b8n");
}

TEST_CASE("eboard: moves taken back on the board, and a move corrected") {
    Game game;
    for (const auto* move : {"e2e4", "e7e5", "g1f3", "b8c6"}) {
        game.codes = Game::toCodes([&] {
            auto b = game.board;
            b.makeMove(chess::uci::uciToMove(b, move));
            return b;
        }());
        game.play(move);
    }
    CHECK(game.read().kind == Reading::Kind::InStep);

    game.hand("c6", "b8");
    auto r = game.read();
    CHECK(r.kind == Reading::Kind::TakeBack);
    CHECK(r.take_back == 1);

    game.hand("f3", "g1");
    r = game.read();
    CHECK(r.kind == Reading::Kind::TakeBack);
    CHECK(r.take_back == 2);

    // Black's move put back and another made instead: ...Nc6 taken back, ...d6 played.
    game.hand("g1", "f3");
    CHECK(game.read().take_back == 1);
    game.hand("d7", "d6");
    r = game.read();
    CHECK(r.kind == Reading::Kind::Replaced);
    CHECK(r.take_back == 1);
    CHECK(uci(r) == "d7d6");
}

TEST_CASE("eboard: two moves in quick succession, and a board half way through a move") {
    Game game;
    game.hand("e2", "e4");
    game.hand("c7", "c5");
    auto r = game.read();
    CHECK(r.kind == Reading::Kind::Moves);
    CHECK(uci(r) == "e2e4 c7c5");

    Game lifted;
    lifted.hand("g1", dgt::Empty);  // the knight in the hand
    r = lifted.read();
    CHECK(r.kind == Reading::Kind::Unknown);
    const auto diff = differences(squaresOf(lifted.board), fromBoard(lifted.codes, Orientation::Normal));
    REQUIRE(diff.size() == 1);
    CHECK(diff[0].square == chess::Square::SQ_G1);
    CHECK(diff[0].wanted == chess::Piece::WHITEKNIGHT);
    CHECK(diff[0].found == chess::Piece::NONE);
}

TEST_CASE("eboard: a move the rules forbid is named") {
    Game game;
    game.hand("a1", "a3");  // the rook through its own pawn
    const auto r = game.read();
    CHECK(r.kind == Reading::Kind::Unknown);
    const auto diff       = differences(squaresOf(game.board), fromBoard(game.codes, Orientation::Normal));
    const auto impossible = impossibleMove(game.board, diff);
    REQUIRE(impossible);
    CHECK(impossible->piece == chess::Piece::WHITEROOK);
    CHECK(impossible->from == chess::Square::SQ_A1);
    CHECK(impossible->to == chess::Square::SQ_A3);
    // Black's piece moved while White is to move is no move of White's.
    Game wrong_side;
    wrong_side.hand("b8", "c6");
    CHECK_FALSE(impossibleMove(
        wrong_side.board, differences(squaresOf(wrong_side.board), fromBoard(wrong_side.codes, Orientation::Normal))));
}
