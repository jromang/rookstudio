#pragma once

// A game cleaned in one gesture (#184, mockup M19, board 2): its comments, the assistant's, its variations, symbols,
// arrows and squares, evaluations, clock times, training questions or critical positions taken out, its long
// variations cut to a length (#183, mockup M24, board "Annotator", point 6), over the whole game or after the move
// shown; what there is counted first, for the preview.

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
    // The variations longer than a length (CleanScope::cut_plies), cut after it (#183): the variations that leave them
    // after the cut go with their moves; the notes of the moves kept stay.
    LongVariations,
};
inline constexpr std::size_t CLEAN_PARTS = 10;
// The length long variations are cut to, in plies: by default, and the range offered.
inline constexpr int CUT_PLIES     = 6;
inline constexpr int CUT_PLIES_MIN = 1;
inline constexpr int CUT_PLIES_MAX = 40;

// How many of each: the moves' items (a comment, a symbol, an arrow), the variations removed whole, the lines cut.
struct CleanCount {
    std::array<int, CLEAN_PARTS> of{};
    int variation_moves = 0;   // the moves of the variations
    int cut_moves       = 0;   // the moves the cut takes away, those of the variations that go with them included
    int cut_example     = -1;  // the first line cut in the notation's order, to name it
    [[nodiscard]] int operator[](CleanPart part) const { return of[static_cast<std::size_t>(part)]; }
};

// The scope: the whole game (`from_ply` < 0), or the moves after position `from_ply` of `line` and the variations that
// leave that line there or later. The long variations are cut after `cut_plies`.
struct CleanScope {
    int line      = -1;
    int from_ply  = -1;
    int cut_plies = CUT_PLIES;
};

[[nodiscard]] CleanCount cleanCount(const GameTree& tree, CleanScope scope);
// Takes out the parts asked (`parts`: a bit each, by CleanPart): what was taken out. The variations' numbers change;
// the line shown stays when it does (a scope's line always does).
CleanCount cleanTree(GameTree& tree, unsigned parts, CleanScope scope);
// The line `line` is numbered after a cleaning that kept it; -1 when it went.
[[nodiscard]] int cleanedLine(const GameTree& before, unsigned parts, CleanScope scope, int line);

}  // namespace fcg
