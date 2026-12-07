#pragma once

// The analysis's lines beyond its search (#198 #202, mockup M22, board 1): the moves left out of a search
// (searchmoves), what each legal move does, the lines copied as text, and how hard the position is to play by the
// lines the engine shows. Without ImGui.

#include <optional>
#include <string>
#include <vector>

#include <chess.hpp>
#include <commentary/difficulty.hpp>

#include "analysis.hpp"

namespace fcg {

// The board of a position to search: its start, then its moves.
[[nodiscard]] chess::Board positionBoard(const AnalysisPosition& position);

// The legal moves of `board` (UCI) but the `excluded` ones: what "Without this move" searches. Empty when none is
// excluded, or when nothing would be left.
[[nodiscard]] std::vector<std::string> searchMovesWithout(const chess::Board& board,
                                                          const std::vector<std::string>& excluded);

// What a move does, in a few words of the interface: "capture, check", "castles", "threatens 9.Bxh7+", "threatens
// mate (9.Qh7#)", "puts the knight en prise (8…Bxg5)", "refuted by 8…Kxh7 9.Ng5+ Bxg5". `line` is the engine's line
// for it (its first move the move), `loss_cp` how much it gives back beside the best move. Empty: nothing to say.
[[nodiscard]] std::string moveDoes(const chess::Board& board, const AnalysisLine& line, int loss_cp);

// The lines as text for a forum or a message: the engine, its depth and the FEN, the moves left out, then each line
// with its evaluation (White's), in the interface's piece letters or, `english`, in English.
//   Gaia · depth 24/38 · rnbq1rk1/… w KQ - 1 8
//   without 8.h4
//   +1.24  8.Be3 c5 9.h4 f5 …
[[nodiscard]] std::string linesText(const std::string& engine, const chess::Board& board,
                                    const std::vector<AnalysisLine>& lines, const std::vector<std::string>& excluded,
                                    bool english);

// How hard the position is for the side to move, from the engine's lines (best first, the side to move's) and its
// best line's score by depth; `every`: the lines are every legal move's. None without a score.
[[nodiscard]] std::optional<commentary::Difficulty> linesDifficulty(
    const chess::Board& board, const std::vector<AnalysisLine>& lines,
    const std::vector<std::pair<int, fastchess::Score>>& depths, bool every);

// The level's word: "calm", "technical", "sharp", "very sharp" (translated); as a label, "Calm"…
[[nodiscard]] const char* sharpnessWord(commentary::Sharpness level);
[[nodiscard]] const char* sharpnessLabel(commentary::Sharpness level);
// The words that explain it, for the side to move: "For White, to move: one of the 3 moves shown holds, 8.h4; the
// next gives back 1.07. The evaluation steady (0.40 between depths 6 and 24)." `lines` as given to linesDifficulty.
[[nodiscard]] std::string difficultySaid(const chess::Board& board, const std::vector<AnalysisLine>& lines,
                                         const commentary::Difficulty& d, bool every);

}  // namespace fcg
