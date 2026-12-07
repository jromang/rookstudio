#pragma once

// The study Board's overlays (#194, mockup M20, board 4): what attacks and defends, the squares each side holds, each
// piece's mobility, the weak squares, the pawn structure, a piece's path through the game, and the squares a piece
// picked up may go to as the analysis judges them. Computed from a position, without ImGui: the Board page lays them
// over its board (BoardDecor), each a key while their bar is open (Alt+O, then 1 to 8), never during an online game.

#include <array>
#include <vector>

#include <chess.hpp>

namespace fcg::overlays {

// The overlays, a bit each, in the order of their digit.
enum Layer : unsigned {
    Attacked = 1u << 0,
    Loose    = 1u << 1,
    Control  = 1u << 2,
    Mobility = 1u << 3,
    Weak     = 1u << 4,
    Pawns    = 1u << 5,
    Path     = 1u << 6,
    Verdict  = 1u << 7,
};
inline constexpr int LAYERS = 8;

// A piece's value in pawns: 1, 3, 3, 5, 9, and 100 for a king.
[[nodiscard]] int value(chess::PieceType type);

// A piece an opponent attacks: en prise when nothing of its side defends it, or when a piece worth less attacks it;
// attacked but defended otherwise. Kings are left out: a check shows itself.
struct Attack {
    chess::Square square;
    bool hanging = false;
};
[[nodiscard]] std::vector<Attack> attacked(const chess::Board& board);

// The pieces of both sides that nothing of theirs defends, attacked or not; kings left out.
[[nodiscard]] std::vector<chess::Square> loose(const chess::Board& board);

// For each square (a1 = 0), how many more of White's men attack it than Black's: negative where Black holds it.
[[nodiscard]] std::array<int, 64> control(const chess::Board& board);

// The moves of each piece by its square, -1 where there is none: its side's legal moves, the other side's as if it
// were its turn.
[[nodiscard]] std::array<int, 64> mobility(const chess::Board& board);

// The holes of `color`: the squares of the two ranks in front of its camp (its third and fourth) that none of its pawns
// can attack any more, no pawn of its being left behind them on a file beside.
[[nodiscard]] std::vector<chess::Square> weak(const chess::Board& board, chess::Color color);

// The pawns that stand out: isolated (no pawn of its side on a file beside), doubled (another of its side on its file),
// passed (no pawn of the other side ahead of it on its file or a file beside). A pawn may be more than one.
enum class PawnKind { Isolated, Doubled, Passed };
struct PawnMark {
    chess::Square square;
    PawnKind kind;
};
[[nodiscard]] std::vector<PawnMark> pawns(const chess::Board& board);

// The squares the piece on `square` stood on, `moves` being played from `start`: from where it started to `square`,
// each once in a row; just `square` when no piece is there.
[[nodiscard]] std::vector<chess::Square> path(chess::Board start, const std::vector<chess::Move>& moves,
                                              chess::Square square);

// A move judged against the best by what it loses, in centipawns: good up to 30, playable up to 100, bad beyond.
enum class MoveVerdict { Good, Playable, Bad };
[[nodiscard]] MoveVerdict verdictOf(int loss);

}  // namespace fcg::overlays
