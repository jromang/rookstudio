#pragma once

// Games merged and two games compared (#189, mockup M24, board "Merge", points 13 and 14), the program's side without
// ImGui: the merge's summary in words (the merge itself is study/merge_games.hpp); two games compared move by move,
// their main lines aligned by ply, where they part and where they meet again by another order of moves, what each of
// two copies has that the other lacks, the banner that says so and the plies F3 stops at. The sheets are
// view_board_merge.cpp.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <study/game.hpp>
#include <study/merge_games.hpp>

namespace fcg {

// --- The merge in words ---

// A game as the summary names it: "Laine – Okafor, 2020", else `fallback` (its title).
[[nodiscard]] std::string mergeName(const ReplayGame& game, const std::string& fallback);
// "3 games: 2 new variations and 1 sub-variation, 129 moves added".
[[nodiscard]] std::string mergeHeadline(const study::MergeResult& result);
// What became of game `game` (`names` by game, mergeName()): "Laine – Okafor, 2020 follows the variation of Navarro –
// Kim, 2023 up to 13.O-O, then leaves it: it is added there as a sub-variation, its players at its end."
[[nodiscard]] std::string mergeGameLine(const study::MergeResult& result, std::size_t game, bool chess960,
                                        const std::vector<std::string>& names);
// What the toast says once merged: "2 new variations and 1 sub-variation".
[[nodiscard]] std::string mergeDone(const study::MergeResult& result);
// The name before a copy's comments: its Annotator tag, else its database and number ("Club 2024 #12"), else
// "Copy N" (N its place among the copies, the base the first).
[[nodiscard]] std::string copyAnnotator(const ReplayGame& game, const std::string& database, std::optional<uint32_t> id,
                                        int number);
// The annotators of `games` merged into `base` (MergeOptions::annotators): each copy's, the others empty.
[[nodiscard]] std::vector<std::string> copyAnnotators(const ReplayGame& base, const std::vector<GameTree>& games,
                                                      const std::vector<std::string>& databases,
                                                      const std::vector<std::optional<uint32_t>>& ids);
// A move numbered as the notation writes it, in the interface's piece letters: "11.Bh3", "10…Kb8". Empty past the
// game's moves (ply: the position after it, from 1).
[[nodiscard]] std::string numberedPly(const ReplayGame& game, bool chess960, std::size_t ply);

// --- Two games compared ---

// What one of two copies has that the other lacks, on a move or in all.
struct NotesMore {
    int comments = 0, variations = 0, symbols = 0, marks = 0;
    [[nodiscard]] bool any() const noexcept { return comments + variations + symbols + marks > 0; }
    NotesMore& operator+=(const NotesMore& o) noexcept {
        comments += o.comments;
        variations += o.variations;
        symbols += o.symbols;
        marks += o.marks;
        return *this;
    }
};

struct GameComparison {
    std::size_t a_plies = 0, b_plies = 0;
    std::size_t shared = 0;              // the moves the two play alike from the start
    std::optional<std::size_t> parting;  // the first ply both play and play differently (1: the first move)
    struct Meeting {
        std::size_t a = 0, b = 0;  // the plies after which A and B reach the same position again
    };
    std::optional<Meeting> meeting;  // after the parting, by position (another order of moves)
    std::vector<bool> differ;        // by ply from 1 (index ply-1): the positions after it differ, or one has none
    std::vector<NotesMore> b_more, a_more;  // by ply, on the moves they share: what one has that the other lacks
    NotesMore b_total, a_total;             // the comments before the first move counted too
};
[[nodiscard]] GameComparison compareGames(const GameTree& a, const GameTree& b, bool chess960);

// The plies F3 goes to, in their order: where a run of differing plies starts (the parting, where one game goes on
// alone), and the moves they share where one has notes the other lacks.
[[nodiscard]] std::vector<std::size_t> differenceStops(const GameComparison& comparison);
// The next stop after ply `from` (forward), or the one before it; round to the first (the last) past the end. None
// without a stop.
[[nodiscard]] std::optional<std::size_t> nextDifference(const std::vector<std::size_t>& stops, std::size_t from,
                                                        bool forward);

// The banner: "They part at 11.Bh3 (A) / 11.h5 (B), and do not meet again. B plays Bh3 1 move later."; "… and meet
// again after 12.h5 (A) / 12.Bh3 (B): the same position by another order of moves."; "The same moves: B has 4
// comments, 2 variations and 3 symbols that A lacks."
[[nodiscard]] std::string compareBanner(const GameComparison& comparison, const ReplayGame& a, const ReplayGame& b,
                                        bool chess960);
// What one side has more, in words: "4 comments, 2 variations and 3 symbols". Empty when nothing.
[[nodiscard]] std::string notesMoreText(const NotesMore& more);

// The rows of the side-by-side view: a move number, the plies of White's and Black's moves on it (0: none), from the
// games' start position up to `plies`.
struct CompareRow {
    int number        = 0;
    std::size_t white = 0, black = 0;
};
[[nodiscard]] std::vector<CompareRow> compareRows(const ReplayGame& game, bool chess960, std::size_t plies);

}  // namespace fcg
