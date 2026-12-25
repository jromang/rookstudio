#pragma once

// Two things printed for the board's side (#221, mockup M34, board 5): a repertoire as tables of theory, a row a line
// and a column a move, a page for each position where a large repertoire divides; and an event's score sheets, blank,
// with a round's names, or filled with the moves played, two A5 on a page or one.

#include <optional>
#include <string>
#include <vector>

#include <study/game.hpp>
#include <study/repertoire.hpp>

#include "publish_doc.hpp"
#include "publish_game.hpp"

namespace fcg::publish {

enum class TheoryLast : int { Notes = 0, Nothing };  // the last column

struct TheoryOptions {
    bool one_table  = false;  // every line in a single table, however many
    TheoryLast last = TheoryLast::Notes;
};
inline constexpr std::size_t THEORY_ROWS = 14;  // more lines than that: a table for each branch that has several

// The tables of a repertoire; its gaps, when measured, as lines that end with "?".
[[nodiscard]] Document theoryDocument(const std::string& name, chess::Color side, const GameTree& lines,
                                      const std::optional<study::Coverage>& coverage, const TheoryOptions& options,
                                      const DocumentLook& look);
// How many lines it has: a table needs two.
[[nodiscard]] std::size_t theoryLines(const GameTree& lines);

struct ScoreSheet {
    std::string event, round, date, white, black, result;
    std::vector<std::string> moves;  // as they are written; none on a blank sheet
};
struct ScoreSheetOptions {
    PageSetup setup;
    int moves   = 60;     // 40, 60 or 80 a sheet; a longer game goes on on another
    bool two_up = true;   // two sheets side by side on a page in landscape
    bool times  = false;  // a narrow column for the clock after each move
};
[[nodiscard]] std::vector<Page> scoreSheetPages(const std::vector<ScoreSheet>& sheets,
                                                const ScoreSheetOptions& options);

}  // namespace fcg::publish
