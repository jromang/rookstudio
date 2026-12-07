#pragma once

// A game cleaned in one gesture (#184, mockup M19, board 2): its comments, the assistant's, its variations, symbols,
// arrows and squares, evaluations, clock times, training questions or critical positions taken out, over the whole
// game or after the move shown; what there is counted first, for the preview.

#include <array>
#include <cstddef>

#include "game.hpp"

namespace fcg {

enum class CleanPart : uint8_t {
    Comments,   // the text comments, before and after the moves
    Assistant,  // the assistant's comments
    Variations,
    Symbols,    // $1 to $255
    Marks,      // the arrows and the squares
    Evals,      // the engines' evaluations and what goes with them (depth, line, nodes...)
    Clocks,     // [%clk] and [%emt]
    Questions,  // the training questions ([%tqu])
    Critical,   // the critical positions (#161)
};
inline constexpr std::size_t CLEAN_PARTS = 9;

// How many of each: the moves' items (a comment, a symbol, an arrow), the variations removed whole.
struct CleanCount {
    std::array<int, CLEAN_PARTS> of{};
    int variation_moves = 0;  // the moves of the variations
    [[nodiscard]] int operator[](CleanPart part) const { return of[static_cast<std::size_t>(part)]; }
};

// The scope: the whole game (`from_ply` < 0), or the moves after position `from_ply` of `line` and the variations that
// leave that line there or later.
struct CleanScope {
    int line     = -1;
    int from_ply = -1;
};

[[nodiscard]] CleanCount cleanCount(const GameTree& tree, CleanScope scope);
// Takes out the parts asked (`parts`: a bit each, by CleanPart): what was taken out. The variations' numbers change;
// the line shown stays when it does (a scope's line always does).
CleanCount cleanTree(GameTree& tree, unsigned parts, CleanScope scope);
// The line `line` is numbered after a cleaning that kept it; -1 when it went.
[[nodiscard]] int cleanedLine(const GameTree& before, unsigned parts, CleanScope scope, int line);

}  // namespace fcg
