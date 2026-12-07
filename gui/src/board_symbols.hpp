#pragma once

// The annotation symbols the Board's bar offers (#182, mockup M19, board 1): in three groups (the move, the position,
// the play), each with its name; a side's symbol given by White's number, set for the side that just moved (zugzwang:
// the side to move), Shift for the other.

#include <cstdint>
#include <span>
#include <string>

namespace fcg {

struct BarSymbol {
    uint8_t nag = 0;              // White's, for a side's symbol
    int group   = 0;              // 0 the move, 1 the position, 2 the play
    const char* name;             // N_(): the symbol, "With the initiative"
    const char* white = nullptr;  // N_(): a side's symbol, said of White and of Black
    const char* black = nullptr;
    bool to_move      = false;  // a side's symbol for the side to move (zugzwang), not the one that just moved
};

[[nodiscard]] std::span<const BarSymbol> barSymbols();
// What a symbol on a move says, translated: "Black has the initiative"; "Symbol $165" for one of no name.
[[nodiscard]] std::string nagName(uint8_t nag);

}  // namespace fcg
