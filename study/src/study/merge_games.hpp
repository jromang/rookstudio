#pragma once

// Games merged into one (#189, mockup M24, board "Merge", point 13): each game becomes a variation of the base game
// where it leaves its line, whole or cut some plies after its departure, its players, year and result in a comment at
// the variation's end; two copies of one game put together, the notes of both kept. Without ImGui: the Board's sheet
// and the Databases list call it, and say in words what it did (gui/src/game_compare.hpp).
//
// - The games start from the base's position: a game from another is left out, and said so.
// - A game is followed through the base's tree by its moves, not by its positions: the line's own move first, then
//   the variations there, those merged before it included. It goes where it leaves the deepest line it followed: a
//   variation of the game, or a sub-variation of the variation it left. A game that follows a line to its end and goes
//   on is added after that line's last move; a game that never leaves adds nothing. A game that reaches a position of
//   the line by another order of moves (a transposition) is merged where its moves leave, by its moves only.
// - Its own notes on the moves added (comments, symbols, arrows and squares) are kept, and its variations that branch
//   from them, as sub-variations.
// - Two copies of one game (isCopyOf()): the moves they share get both notes (mergeNotes()); the copy's variations are
//   merged at their branch points, as games would be; a different ending is a departure. The base's headers are kept.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "game.hpp"

namespace fcg::study {

struct MergeOptions {
    // Each game's variation cut this many plies after its departure (its first move the first of them); 0: whole.
    std::size_t cut = 0;
    // The name before a copy's comments, by game: its Annotator tag when empty or missing, else "Copy N" (N its place
    // among the copies, the base being the first).
    std::vector<std::string> annotators;
    const std::atomic<bool>* cancel = nullptr;
    std::atomic<std::size_t>* done  = nullptr;  // the games merged so far
};

enum class MergeOutcome : uint8_t {
    Variation,     // a new variation of the game, where it leaves the game's moves
    SubVariation,  // a new variation of a variation, where it leaves it
    Extended,      // it follows a line to its end and goes on: its moves added after that line's last
    Nothing,       // it follows a line to its end (or stops before): no move added
    OtherStart,    // it starts from another position: not merged
};

// What happened to one game.
struct MergedGame {
    MergeOutcome outcome = MergeOutcome::Nothing;
    bool copy            = false;  // a copy of the base game: their notes put together
    std::string label;             // its end comment: "Sorel – Vidal, 2019, ½-½" (gameLabel())
    std::string annotator;         // the name before its comments, when a copy
    int line             = -1;     // the line it followed last, in the merged tree (-1 the game)
    int ply              = 0;      // where it leaves that line, or where it ends on it: the moves before
    int added            = -1;     // the variation made, or the line extended
    int followed         = -1;     // the game of this merge that made the line it left, by its index; -1 none
    std::size_t moves    = 0;      // moves added, its own variations' included
    std::size_t lines    = 0;      // variations added: its departure, its own, a copy's
    bool cut             = false;  // its moves past the cut left out
    std::size_t comments = 0, symbols = 0, marks = 0;  // a copy's notes added to the moves the two share
};

struct MergeResult {
    GameTree tree;
    std::vector<MergedGame> games;  // in the order given
    std::size_t base_lines = 0;     // the base's variations: those after them in `tree` are new
    // What the result holds that the base did not, counted in it.
    std::size_t variations     = 0;                    // new lines branching from the game's moves
    std::size_t sub_variations = 0;                    // new lines branching from a variation
    std::size_t moves          = 0;                    // moves added, the lines extended included
    std::size_t nothing        = 0;                    // games that added nothing (neither a move nor a note)
    std::size_t other_start    = 0;                    // games not merged: another start position
    std::size_t comments = 0, symbols = 0, marks = 0;  // copies' notes added
    // The moves whose notes a copy added to: their line and the position after them, in the merged tree.
    std::vector<std::pair<int, int>> noted;
    // The lines extended (-1 the game) and their length before, in plies from the start.
    std::vector<std::pair<int, int>> extended;
    bool cancelled = false;
    [[nodiscard]] bool any() const noexcept { return moves > 0 || comments + symbols + marks > 0; }
};

// `others` merged into `base`, in their order (MergeOptions::cancel stops between two games, `cancelled` then, the
// games merged so far kept).
[[nodiscard]] MergeResult mergeGames(const GameTree& base, std::span<const GameTree> others,
                                     const MergeOptions& options = {});

// "Sorel – Vidal, 2019, ½-½": the players' surnames, the year when known, the result when the game has one (#188's
// references write them so). Empty when neither player nor the year is known.
[[nodiscard]] std::string gameLabel(std::string_view white, std::string_view black, int year, char result);
[[nodiscard]] std::string gameLabel(const ReplayGame& game);
// A player as the notation names them: the surname of "Surname, First names", "?" when not known.
[[nodiscard]] std::string playerSurname(std::string_view name);
// A date's year ("2019.03.04", "2019.??.??"); 0 when not known.
[[nodiscard]] int yearOf(std::string_view date);
// A game's date as its database keeps it (knownDate()): Date, or UTCDate when Date's year is not known.
[[nodiscard]] std::string gameDate(const ReplayGame& game);

// Whether two games start from the same position (their FEN's placement, side, castling and en passant square).
[[nodiscard]] bool sameStart(const ReplayGame& a, const ReplayGame& b);
// Whether `game` is a copy of `base`: the same start and the same moves, one game's main line the other's or a part of
// it from the start; or the same players (known), their dates and rounds not differing where both give them, whose
// main lines part only in the last quarter of the shorter one (a different ending).
[[nodiscard]] bool isCopyOf(const ReplayGame& base, const ReplayGame& game);

// A copy's notes on a move joined to the base's: its symbols, arrows and squares not there yet added (an arrow or a
// square on the same squares in another colour left out), a comment only it has kept, two different comments one
// after the other, the second after "<annotator>: ", an identical one (or one joined so before) once; each
// language's text alike (#190); its time, commands and clock when the base has none.
struct NotesJoined {
    std::size_t comments = 0, symbols = 0, marks = 0;
};
NotesJoined mergeNotes(MoveNotes& into, const MoveNotes& from, std::string_view annotator);
// One comment joined to another by that rule: false when nothing changed.
bool joinComment(std::string& into, std::string_view from, std::string_view annotator);

}  // namespace fcg::study
