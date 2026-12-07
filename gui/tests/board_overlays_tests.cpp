// The study Board's overlays (#194): what each computes from a position.

#include <algorithm>

#include <string_view>

#include <doctest/doctest.hpp>

#include "board_overlays.hpp"

using namespace fcg;

namespace {

chess::Square sq(const char* name) { return chess::Square(std::string_view(name)); }

bool has(const std::vector<chess::Square>& squares, const char* name) {
    return std::find(squares.begin(), squares.end(), sq(name)) != squares.end();
}

std::vector<chess::Move> play(chess::Board board, std::initializer_list<const char*> uci) {
    std::vector<chess::Move> out;
    for (const char* u : uci) {
        out.push_back(chess::uci::uciToMove(board, u));
        board.makeMove(out.back());
    }
    return out;
}

}  // namespace

TEST_CASE("overlays: attacked pieces, en prise when undefended or attacked by a piece worth less") {
    // e4 and d5 attack each other; c6 defends d5, nothing defends e4.
    const chess::Board pawns("4k3/8/2p5/3p4/4P3/8/8/4K3 w - - 0 1");
    auto attacked = overlays::attacked(pawns);
    REQUIRE(attacked.size() == 2);
    for (const auto& a : attacked) {
        if (a.square == sq("d5")) CHECK_FALSE(a.hanging);
        if (a.square == sq("e4")) CHECK(a.hanging);
    }
    // A knight attacked by a pawn is en prise, defended or not; the kings are left out.
    attacked = overlays::attacked(chess::Board("4k3/8/2p5/3N4/8/8/8/3QK3 w - - 0 1"));
    REQUIRE(attacked.size() == 1);
    CHECK(attacked.front().square == sq("d5"));
    CHECK(attacked.front().hanging);
}

TEST_CASE("overlays: undefended pieces, control of the squares, mobility") {
    const chess::Board start;
    const auto loose = overlays::loose(start);
    CHECK(has(loose, "a1"));
    CHECK(has(loose, "h8"));
    CHECK_FALSE(has(loose, "d1"));  // the king defends the queen
    CHECK_FALSE(has(loose, "e1"));  // kings left out

    const auto held = overlays::control(start);
    CHECK(held[static_cast<std::size_t>(sq("e3").index())] == 2);
    CHECK(held[static_cast<std::size_t>(sq("e6").index())] == -2);
    CHECK(held[static_cast<std::size_t>(sq("e4").index())] == 0);

    const auto moves = overlays::mobility(start);
    CHECK(moves[static_cast<std::size_t>(sq("g1").index())] == 2);
    CHECK(moves[static_cast<std::size_t>(sq("a1").index())] == 0);
    CHECK(moves[static_cast<std::size_t>(sq("b8").index())] == 2);  // Black's, as if it were its turn
    CHECK(moves[static_cast<std::size_t>(sq("e4").index())] == -1);
}

TEST_CASE("overlays: weak squares and the pawns that stand out") {
    // White's pawns on a2 and c2: the squares of files d and b stay covered, e3 and e4 are holes.
    const chess::Board board("4k3/pp3ppp/8/8/8/8/P1P5/4K3 w - - 0 1");
    const auto holes = overlays::weak(board, chess::Color::WHITE);
    CHECK(has(holes, "e3"));
    CHECK(has(holes, "e4"));
    CHECK_FALSE(has(holes, "d3"));
    CHECK_FALSE(has(holes, "b4"));
    const auto black_holes = overlays::weak(board, chess::Color::BLACK);
    CHECK(has(black_holes, "d6"));
    CHECK_FALSE(has(black_holes, "a6"));

    // c2 and c3 doubled and isolated, both passed with no black pawn; a black pawn on d5 stops c2's and c3's.
    auto marks       = overlays::pawns(chess::Board("4k3/8/8/8/8/2P5/2P5/4K3 w - - 0 1"));
    const auto count = [&](overlays::PawnKind kind) {
        return std::count_if(marks.begin(), marks.end(), [&](const auto& m) { return m.kind == kind; });
    };
    CHECK(count(overlays::PawnKind::Doubled) == 2);
    CHECK(count(overlays::PawnKind::Isolated) == 2);
    CHECK(count(overlays::PawnKind::Passed) == 2);
    marks = overlays::pawns(chess::Board("4k3/8/8/3p4/8/2P5/2P5/4K3 w - - 0 1"));
    CHECK(count(overlays::PawnKind::Passed) == 0);
}

TEST_CASE("overlays: a piece's path through the game, castling and captures followed") {
    const chess::Board start;
    auto moves = play(start, {"g1f3", "d7d5", "f3g5"});
    CHECK(overlays::path(start, moves, sq("g5")) == std::vector{sq("g1"), sq("f3"), sq("g5")});
    CHECK(overlays::path(start, moves, sq("d5")) == std::vector{sq("d7"), sq("d5")});
    CHECK(overlays::path(start, moves, sq("e4")) == std::vector{sq("e4")});  // no piece there

    moves = play(start, {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "e1g1"});
    CHECK(overlays::path(start, moves, sq("g1")) == std::vector{sq("e1"), sq("g1")});
    CHECK(overlays::path(start, moves, sq("f1")) == std::vector{sq("h1"), sq("f1")});

    // A piece that took another stands on its square; the one taken is gone.
    moves = play(start, {"e2e4", "d7d5", "e4d5", "d8d5"});
    CHECK(overlays::path(start, moves, sq("d5")) == std::vector{sq("d8"), sq("d5")});
}

TEST_CASE("overlays: a move's verdict by what it loses") {
    CHECK(overlays::verdictOf(0) == overlays::MoveVerdict::Good);
    CHECK(overlays::verdictOf(30) == overlays::MoveVerdict::Good);
    CHECK(overlays::verdictOf(31) == overlays::MoveVerdict::Playable);
    CHECK(overlays::verdictOf(100) == overlays::MoveVerdict::Playable);
    CHECK(overlays::verdictOf(101) == overlays::MoveVerdict::Bad);
}
