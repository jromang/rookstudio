#pragma once

// A tournament from the Board's position (#153): the moves that lead to it written as a PGN book, which the next
// tournament plays, each opening twice with the colours reversed; with its candidate moves, one opening for each move
// played from the position in the game and its variations, each played as often as the others.

#include <filesystem>
#include <string>
#include <vector>

#include <game/book/opening.hpp>
#include <study/game.hpp>

#include "model.hpp"

namespace fcg {

// The openings from position `ply` of the line `shown` (line `line` of `tree`): its moves up to there; with
// `candidates`, one per move played from there (movesFrom()), or the position alone when none is.
[[nodiscard]] std::vector<fastchess::book::Opening> boardOpenings(const ReplayGame& shown, const GameTree& tree,
                                                                  int line, int ply, bool candidates);

// The moves played from that position in the game and its variations: how many openings `candidates` gives.
[[nodiscard]] int boardCandidates(const ReplayGame& shown, const GameTree& tree, int line, int ply);

// `openings` written to a PGN book in `folder` (made if needed), named after the time ("board-20261201-153012.pgn",
// with a number when taken), which becomes the setup's openings: in their order, every move, without variations; a
// match between `white` and `black` when both are given. Returns the book. Throws std::runtime_error when it cannot be
// written.
std::filesystem::path setBoardBook(MatchSetup& setup, const std::vector<fastchess::book::Opening>& openings,
                                   const std::filesystem::path& folder, bool chess960, const std::string& white,
                                   const std::string& black);

}  // namespace fcg
