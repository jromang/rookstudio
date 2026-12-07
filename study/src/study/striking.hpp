#pragma once

// Striking games (#170, mockup M21, board 4): the sacrifices and combinations of a game, found on its moves by the
// material, then confirmed by an engine and scored by how striking they are; and a game's interest from its headers,
// without an engine, to sort a list by.

#include <cstdint>
#include <optional>
#include <vector>

#include <chess.hpp>

#include "store.hpp"

namespace fcg::study {

// A sacrifice or a combination a game played.
struct Striking {
    uint32_t ply     = 0;      // the position before its first move
    int side         = 0;      // WHITE_SIDE or BLACK_SIDE
    bool combination = false;  // checks and captures in a row that win material or mate; else a sacrifice
    int given        = 0;      // the material given, in pawns (a combination: what it won)
    int plies        = 0;      // how long the material stayed given (a combination: its length); the game's end
                               // counts when it was never won back
    int forced       = 0;      // the opponent's replies that had to be: a capture back, or out of check
    bool mate        = false;  // it ends in mate
};

// The candidates of a game played from `start` by `moves`: the moves after which their side stays behind in material
// by two pawns or more for two of the opponent's replies at least (not a trade, not taken back at once), and the series
// of two checks or captures or more that end with material won or mate. An engine is still to confirm them.
[[nodiscard]] std::vector<Striking> strikingCandidates(chess::Board start, const std::vector<chess::Move>& moves);

// How striking a confirmed one is, 0 to 100: the material given, how long, how forced, and what the engine found
// after it, from its side's point of view (centipawns; a mate: `mate` its sign).
[[nodiscard]] int strikingScore(const Striking& s, int eval_cp, int mate = 0);

// Whether the engine confirms it: a sacrifice that does not lose (−0.3 at worst), a combination that wins (+1 or a
// mate), from its side's point of view.
[[nodiscard]] bool strikingConfirmed(const Striking& s, int eval_cp, int mate = 0);

// A game's interest, 0 to 100, from its headers alone: decided, between strong players, an upset, annotated, of a
// fair length.
[[nodiscard]] int interestOf(const HeaderNumbers& game) noexcept;

}  // namespace fcg::study
