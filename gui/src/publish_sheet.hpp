#pragma once

// Positions published together (#214, mockup M34, boards 1 and 2): a worksheet of exercises, 4 to 12 a page, with
// lines to answer on and the solutions at the end or each in a QR code, which holds the solution itself (a phone shows
// it without the Internet); a game on a page of its positions; and the pictures of a series, numbered in their order.
// The positions come from the user's collections and mistakes, a game, or the games of a list at the position found.

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <study/game.hpp>

#include "publish_doc.hpp"
#include "publish_draw.hpp"
#include "publish_game.hpp"

namespace fcg {
struct Exercise;
struct MistakeExercise;
}  // namespace fcg

namespace fcg::publish {

struct SheetPosition {
    DiagramSpec spec;      // the position, its side to move, the last move and the marks drawn there
    std::string solution;  // "1.Nf5+ Kh7 2.Qg7#", its pieces' letters the interface's; empty when none is known
    std::string prompt;    // "Mate in 2"; empty when nothing more than the side to move is known
    int level = 0;         // 1 to 3 by the moves to find; 0 without a solution
    std::string caption;   // the move that led to it, "After 3…Bg4"
    std::string number;    // in a picture's file name: the move's or the position's, "03"
};

inline constexpr int SOLUTION_PLIES = 7;  // a solution is printed up to its solver's fourth move

// Moves (UCI) from a position as a solution, numbered from 1; those that play.
[[nodiscard]] std::string solutionText(const std::string& fen, const std::vector<std::string>& moves);
[[nodiscard]] SheetPosition sheetPosition(const Exercise& exercise, const appearance::BoardColours& colours);
[[nodiscard]] SheetPosition sheetPosition(const MistakeExercise& exercise, const appearance::BoardColours& colours);
// The positions of a game after the plies given, with the marks of their moves; `number` their moves'.
[[nodiscard]] std::vector<SheetPosition> gamePositions(const ReplayGame& game, bool chess960,
                                                       const MoveNotes* start_notes, const std::vector<int>& plies,
                                                       const appearance::BoardColours& colours);
// The plies after every `moves` moves of a game, its last position with them.
[[nodiscard]] std::vector<int> everyMoves(const ReplayGame& game, bool chess960, int moves);

enum class SheetOrder : int { AsGiven = 0, EasyFirst, Shuffled };
// The positions in the order asked; shuffled, the same `seed` gives the same order on every system.
void orderPositions(std::vector<SheetPosition>& positions, SheetOrder order, uint32_t seed);

enum class SolutionsAt : int { End = 0, Qr, None };

struct SheetOptions {
    std::string title;
    PageSetup setup;            // the paper, its margins, the font
    int per_page          = 6;  // 4, 6, 9 or 12
    SolutionsAt solutions = SolutionsAt::End;
    bool name_line        = true;  // a line for the pupil's name and the date
    bool lines            = true;  // two lines to answer on, under each diagram
    bool levels           = false;
    bool prompts          = false;
    bool solver_below     = true;  // the board turned to the side that plays
    bool coordinates      = false;
    bool black_and_white  = true;
    bool captions         = false;  // a page of diagrams, not of exercises: each one's caption, nothing to answer
};

[[nodiscard]] std::vector<Page> sheetPages(const std::vector<SheetPosition>& positions, const SheetOptions& options,
                                           const DocumentLook& look);

}  // namespace fcg::publish
