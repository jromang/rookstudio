#pragma once

// A repertoire's tree (#180, mockup M23, board 4): its lines as rows, as the Openings page shows them. A row runs from
// a position where the opponent has several replies ready (or from the start) along the moves that follow one another
// alone, and ends on the side's move before the next such position: "4.e5 c5 5.a3 Bxc3+ 6.bxc3 Ne7". Its rows are
// the replies there, one level deeper. Where the side itself has several moves ready, each is a row of its own beside
// the first, with the same moves before it ("3.Nc3 Bb4" and "3.Nc3 dxe4"). A position the tree has shown already, by
// another move order or a repetition, ends the row that comes back to it: its branch is where it was first shown.
//
// The rows come in the order the Openings page lists them: a row, then its rows, depth first, the repertoire's own
// order (the game's moves first, then its variations').

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "repertoire.hpp"

namespace fcg::study {

inline constexpr std::size_t NO_ROW = static_cast<std::size_t>(-1);

// A move of a row.
struct RowMove {
    std::string san;
    uint64_t from  = 0;      // the position it is played from
    bool own       = false;  // a move of the repertoire's side
    bool important = false;  // marked important (IMPORTANT_MARK)
};

struct RepertoireRow {
    std::size_t parent = NO_ROW;  // the row it branches from; NO_ROW at the top
    int depth          = 0;
    std::vector<std::size_t> children;  // its rows: the opponent's replies at its end, in the repertoire's order
    std::vector<std::string> before;    // the moves from the start to its first, in SAN
    std::vector<RowMove> moves;
    uint64_t end = 0;  // the position after its last move
    // Ends where the tree has shown the position already (a transposition, a repetition): its branch goes on in the
    // row `joined`, from its move `joined_at` (the number of that row's moves before the position).
    bool joins            = false;
    std::size_t joined    = NO_ROW;
    std::size_t joined_at = 0;
    bool gap              = false;  // ends on an opponent's move the repertoire has no answer to
    std::size_t positions = 0;      // the positions of its branch where the side moves, each once: its own, its rows'

    // The moves from the start to its end; to its move `at` (the position it is played from).
    [[nodiscard]] std::vector<std::string> line() const;
    [[nodiscard]] std::vector<std::string> lineTo(std::size_t at) const;
    // Its last move of the side, the one its star marks; none when it has none. Whether it is marked important.
    [[nodiscard]] const RowMove* last() const;
    [[nodiscard]] bool important() const {
        const auto* m = last();
        return m && m->important;
    }
};

[[nodiscard]] std::vector<RepertoireRow> repertoireRows(const Repertoire& repertoire);

// The row and the move of it played from the position `key` (its number of moves before it), where the tree shows the
// position first; the number of its moves for the position its last move leads to. None when the repertoire does not
// reach it.
[[nodiscard]] std::optional<std::pair<std::size_t, std::size_t>> rowAt(const std::vector<RepertoireRow>& rows,
                                                                       uint64_t key);

// A position of the side, as an exercise from a row asks it: its key and the moves that lead to it along the tree.
struct RowPosition {
    uint64_t key = 0;
    std::vector<std::string> line;
};
// The positions of the side in the branch of `row` from its move `from` on: the row's own, then its rows', depth first,
// each once.
[[nodiscard]] std::vector<RowPosition> branchPositions(const std::vector<RepertoireRow>& rows, std::size_t row,
                                                       std::size_t from = 0);
// Those of the variation through `row` from its move `from` on: the row's own, then those of its first row, of that
// row's first, and so on to the end of the line.
[[nodiscard]] std::vector<RowPosition> variationPositions(const std::vector<RepertoireRow>& rows, std::size_t row,
                                                          std::size_t from = 0);
// That variation's moves from the start to its end.
[[nodiscard]] std::vector<std::string> variationLine(const std::vector<RepertoireRow>& rows, std::size_t row);

}  // namespace fcg::study
