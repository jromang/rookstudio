#pragma once

// chess::Board has virtual functions (setFen, placePiece, removePiece) but no virtual destructor, so clang warns
// wherever a container or an optional destroys one (-Wdelete-non-abstract-non-virtual-dtor). What keeps boards by
// value keeps this instead: a copy of a board that nothing derives from, read as the chess::Board it is.

#include <chess.hpp>

namespace fcg {

struct HeldBoard final : chess::Board {
    HeldBoard() = default;
    HeldBoard(const chess::Board& board) : chess::Board(board) {}  // implicit, as a copy is
};

}  // namespace fcg
