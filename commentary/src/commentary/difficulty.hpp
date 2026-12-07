#pragma once

// How hard a position is to play (#202, mockup M22): how few moves hold and how far the evaluation swings from one
// depth to the next, said in four words. Numbers in, a verdict out: the analysis's live lines, a game's short pass and
// the review all measure it the same way.

#include <cstdint>
#include <utility>
#include <vector>

namespace fcg::commentary {

enum class Sharpness : uint8_t { Calm, Technical, Sharp, VerySharp };

// A move holds when it stays within this of the best move (centipawns), keeps a winning evaluation, or keeps the
// tablebases' verdict.
inline constexpr int HOLD_MARGIN = 50;
// A side is winning from here (centipawns): a move that keeps it holds, whatever it gives back.
inline constexpr int WINNING = 300;
// The evaluation swings when the best line's moved this much between the depths (centipawns).
inline constexpr int SWING_SHARP = 75;
// Evaluations are clamped to this for the swing: +5 then +7 is still winning.
inline constexpr int SWING_CLAMP = 400;
// The depths below this are left out of the swing: the first ones always move.
inline constexpr int SWING_FROM_DEPTH = 6;

struct DifficultyInput {
    // The moves searched, best first: centipawns, the side to move's (a mate as a large value, far beyond any other).
    std::vector<int> scores;
    // The tablebases' verdict of each, in the same order (1 win, 0 draw, -1 loss); empty when they say nothing.
    std::vector<int8_t> verdicts;
    // The best line's score at each depth (depth, centipawns), deepest last.
    std::vector<std::pair<int, int>> depths;
    bool every = false;  // every legal move was searched
    int legal  = 0;      // the legal moves; 0: not known
};

struct Difficulty {
    Sharpness level = Sharpness::Calm;
    int holding     = 0;      // the moves that hold, the best among them
    int counted     = 0;      // the moves counted
    bool more       = false;  // more may hold: not every move was searched, and each one searched holds
    int next_loss   = 0;      // how much the best move that does not hold gives back (centipawns); 0 when all hold
    int next        = -1;     // its index in the scores; -1 when all hold
    int swing       = 0;      // how far the best evaluation moved from SWING_FROM_DEPTH on (centipawns, clamped)
    int swing_from  = 0;      // the depths it was measured between
    int swing_to    = 0;
    bool forced     = false;  // a single legal move
};

// Whether a move scored `score` holds beside the best one's `best` (the side to move's, centipawns).
[[nodiscard]] bool holds(int best, int score);

// Calm: four moves or more hold, the evaluation still. Technical: two or three hold. Sharp: one only, or the evaluation
// swings. Very sharp: both. Fewer than two moves searched say nothing of how many hold: the swing alone decides.
[[nodiscard]] Difficulty difficulty(const DifficultyInput& in);

}  // namespace fcg::commentary
