#pragma once

// A game and its variations walked and edited: the position after a line's moves, a line's moves from the start, a
// move played into the tree, a variation removed or promoted. The Board page edits games with them, and a repertoire
// (repertoire.hpp) is a game and its variations too.

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>

#include "game.hpp"
#include "variant.hpp"

namespace fcg {

// The position after the first `ply` moves of `game` (its start position for 0). The moves were checked when the game
// was read or played. A variant's game (#215) is no chess game: its positions are variantBoardAt()'s; given here by
// mistake, its start is the standard one when chess.hpp cannot hold it, and the moves stop at a drop or a pawn
// promoted to a king (chessStart()).
[[nodiscard]] chess::Board boardAt(const ReplayGame& game, bool chess960, int ply);
// Whether a start position can be chess.hpp's: not crazyhouse's reserve (its brackets, a promoted piece's '~', or a
// ninth rank), not a side without its king or with two (horde's White).
[[nodiscard]] bool chessStart(std::string_view fen) noexcept;

// A null move (#183): the side to move passes, to show what the other threatens. Read from "--" or "Z0", written "--";
// never played in check.
inline constexpr std::string_view NULL_MOVE_SAN = "--";
[[nodiscard]] bool isNullMove(chess::Move move) noexcept;
// A move made on `board`, a null move as one.
void playMove(chess::Board& board, chess::Move move);
// A move's SAN, "--" for a null move.
[[nodiscard]] std::string moveSan(const chess::Board& board, chess::Move move);

// Plays `move` on the game after its first `ply` moves: the game's next move when it is that one, otherwise the moves
// after `ply` give way to it. Returns the new ply.
int playOnGame(ReplayGame& game, bool chess960, int ply, chess::Move move);

// The moves of a line from the start: the game's (-1), or a variation's after those of its parents up to where it
// starts. Its tags are the game's.
[[nodiscard]] ReplayGame lineOf(const GameTree& tree, int line);
// The moves played from position `ply` of `line` (#153): the next move of every line that reaches that position by
// the same moves, the game's first and then its variations' in their order, each once. Empty where every such line
// ends. The candidate moves of a position, as a study writes them.
[[nodiscard]] std::vector<chess::Move> movesFrom(const GameTree& tree, int line, int ply);
// The line that holds the move after position `ply` of `line`: the line itself, or a parent when `ply` is before the
// line starts.
[[nodiscard]] int ownerOf(const GameTree& tree, int line, int ply);
// The position of the game that a line leaves it at (its own start, or its first parent's); the line's ply for the
// game itself.
[[nodiscard]] int branchPly(const GameTree& tree, int line, int ply);
// Plays `move` after position `ply` of `line`: the line's next move when it is that one, a variation from there that
// starts with it, else a new variation; at the end of a line, the line grows. The line and ply shown after.
std::pair<int, int> playInTree(GameTree& tree, bool chess960, int line, int ply, chess::Move move);
// Removes a variation and those branching from it. Returns its parent, as numbered after the removal.
int removeVariation(GameTree& tree, int line);
// The variation becomes the line it branches from, whose moves after it become the variation: those branching from
// either follow their moves. Returns that line.
int promoteVariation(GameTree& tree, int line);

// The variations that branch at position `ply` of `line` (#187): alternatives to the move after it, in their order.
[[nodiscard]] std::vector<int> variationsAt(const GameTree& tree, int line, int ply);
// Into a variation from position `ply` of `line` (↓): the first that replaces the next move, or from a variation's
// first move the next of those beside it; its line and ply then. None where no variation branches.
[[nodiscard]] std::optional<std::pair<int, int>> enterVariation(const GameTree& tree, int line, int ply);
// Out of the variation (↑): the line it branches from, at the position it leaves it. None in the game itself.
[[nodiscard]] std::optional<std::pair<int, int>> leaveVariation(const GameTree& tree, int line, int ply);
// Every move of the tree as the notation writes it: the game's moves, each followed by the variations that replace it
// (theirs in turn): each as its line and the position it leads to.
[[nodiscard]] std::vector<std::pair<int, int>> treeOrder(const GameTree& tree);

// The move that leads to position `ply` of `line`, in the line that holds it, and its notes; none at the start.
[[nodiscard]] ReplayMove* moveAt(GameTree& tree, int line, int ply);
[[nodiscard]] MoveNotes* notesAt(GameTree& tree, int line, int ply);
// Takes away the move that leads to position `ply` of `line` and those after it in its line, with the variations
// branching from them; the whole variation for its first move. An alternative to the first move taken away carries
// the line on. The line and ply shown after.
std::pair<int, int> truncateAt(GameTree& tree, int line, int ply);
// A symbol on a move, or off it when it has it: one judgement of the move (!, ?, ...: $1 to $9) and one of the
// position ($10 to $21) at most, and a side's symbol in place of the other side's (nags.hpp).
void toggleNag(std::vector<uint8_t>& nags, uint8_t nag);
// An arrow (from != to) or a square's mark in a colour (G, R, Y, B) on a move: off when it has the same, recoloured
// when it has it in another colour.
void toggleMark(MoveNotes& notes, char colour, int from, int to);

// --- Variations folded (#183, mockup M24, board "Annotator", point 5) ---

// What a folded variation hides, as it says so: its moves and those of the variations inside it (all their depths),
// and how many those are.
struct VariationSize {
    int moves      = 0;
    int variations = 0;
};
[[nodiscard]] VariationSize variationSize(const GameTree& tree, int line);
// The same for every variation at once, by its number: once a frame, however many are folded.
[[nodiscard]] std::vector<VariationSize> variationSizes(const GameTree& tree);
// The variation the cursor is in (the line that holds the move leading to position `ply` of `line`); on the game's
// moves, the game's first variation shown at the cursor's move or after it, else its last one before. -1 when none.
[[nodiscard]] int cursorVariation(const GameTree& tree, int line, int ply);
// Whether `line` is `ancestor` or branches from it, at any depth (the game, -1, holds every line).
[[nodiscard]] bool within(const GameTree& tree, int line, int ancestor);
// Every variation folded, or unfolded.
void foldAll(GameTree& tree, bool folded);
// Every variation folded but `line` and those it branches from: the line the cursor is on stays open.
void foldAllBut(GameTree& tree, int line);
// `line` and those it branches from unfolded: the cursor went into it. True when one was folded.
bool unfoldTo(GameTree& tree, int line);
// Where the cursor goes when a variation it is in folds: the move that variation replaces, shown before it, of the
// line it branches from, for the outermost folded variation the cursor's move is in; the cursor as it was when none
// is.
[[nodiscard]] std::pair<int, int> outOfFolds(const GameTree& tree, int line, int ply);

// --- The game starts at a position (#183, point 8) ---

// The game's moves up to position `ply` taken away: the position after them becomes its start (its FEN, and the SetUp
// and FEN tags), the variations that left the game before it go, those after it follow their moves; the comment after
// the last move taken away becomes the game's comment before its first move. Its arrows and squares are given back
// (`marks`), for the start position's. False, and nothing changed, when `ply` is not one of the game's positions after
// its first move.
bool startGameAt(GameTree& tree, bool chess960, int ply, MoveNotes* marks = nullptr);

// --- A game of a variant (#215) ---

// The same for a game of any variant (variant.hpp): standard chess and Chess960 on chess.hpp's board as above, the
// variants of Lichess on theirs. A variant's game holds its moves as chess's does (drops among them, as chess::Move
// encodes them there), its start in `start_fen` (the variant's own when empty).
[[nodiscard]] study::VariantBoard variantBoardAt(const ReplayGame& game, study::Variant variant, int ply);
[[nodiscard]] std::string moveSan(const study::VariantBoard& board, chess::Move move);
int playOnGame(ReplayGame& game, study::Variant variant, int ply, chess::Move move);
std::pair<int, int> playInTree(GameTree& tree, study::Variant variant, int line, int ply, chess::Move move);
bool startGameAt(GameTree& tree, study::Variant variant, int ply, MoveNotes* marks = nullptr);

}  // namespace fcg
