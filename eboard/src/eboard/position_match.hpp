#pragma once

// What the pieces on an electronic board mean for the game on the screen (#132). The board says what stands on each
// square, never which move was made: the move is the legal move whose position is the one on the board. While a
// move is being made the board passes through positions that match nothing (a piece in the hand, a captured piece
// lifted first); nothing is done until the pieces stand as a move or a take-back leaves them. A board whose pieces
// stand otherwise is shown square by square until it is set right.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include <chess.hpp>

namespace fcg::eboard {

// The 64 squares, a1 = 0 as chess::Square counts them.
using Squares = std::array<chess::Piece, 64>;

Squares squaresOf(const chess::Board& board);

// How the board lies: White's side near the player (the board's a8 square at the far left), or turned round.
enum class Orientation { Normal, Rotated };

// The board's 64 codes (a8 first, dgt::readBoardDump's order) as squares, the board lying as said.
Squares fromBoard(const std::array<std::uint8_t, 64>& codes, Orientation orientation);

// How the board lies, read from pieces that stand as `expected` does, one way or the other (the start position
// when a game begins): nullopt when they stand as neither, or as both (a position symmetric under the half turn).
std::optional<Orientation> orientationOf(const std::array<std::uint8_t, 64>& codes, const Squares& expected);

// A square where the board and the game disagree.
struct SquareDifference {
    chess::Square square;
    chess::Piece wanted;  // what the game has there (NONE: the square should be empty)
    chess::Piece found;   // what the board has there
};
std::vector<SquareDifference> differences(const Squares& wanted, const Squares& found);

// What the board's pieces mean.
struct Reading {
    enum class Kind {
        InStep,    // they stand as the game's position
        Moves,     // `moves` were played on the board from the game's position (one, or two in quick succession)
        TakeBack,  // they stand as the position `take_back` moves before
        Replaced,  // the last `take_back` moves were taken back and `moves` played instead (a move corrected)
        Unknown,   // they stand as nothing reachable: shown square by square
    };
    Kind kind = Kind::Unknown;
    std::vector<chess::Move> moves;
    int take_back = 0;
};

// Reads the board against the game: `board` is the game's position, `before` the pieces of the positions that led
// to it (the game's start first, the position before the last move last), so that a move taken back on the board is
// seen, and `previous` the position before the last move (null at the start), so that a corrected move is. Tried in
// this order, the first that fits: the same position; one legal move; a take-back of any length; the last move
// replaced by another; two moves.
Reading read(const chess::Board& board, std::span<const Squares> before, const chess::Board* previous,
             const Squares& found);

// A move the board shows that the rules do not allow: a piece of the side to move gone from one square and put on
// another (taking what stood there, if anything), where no legal move goes.
struct ImpossibleMove {
    chess::Piece piece;
    chess::Square from;
    chess::Square to;
};
std::optional<ImpossibleMove> impossibleMove(const chess::Board& board, const std::vector<SquareDifference>& diff);

}  // namespace fcg::eboard
