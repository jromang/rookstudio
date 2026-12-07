#pragma once

// The starter repertoires (#177, mockup M23, board 3): six PGN files written for RookStudio from the moves of Lichess's
// named openings (CC0), with the obvious moves a repertoire needs after them, and embedded (gui/assets/repertoires):
// White and Black, for a beginner (to move 6 or 7), a club player (to move 10) and a tournament player (to move 14),
// each answering the opponent's main replies. One is adopted as a copy of the user's own (RepertoireShelf::create),
// which they edit then.

#include <cstddef>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <study/game.hpp>

namespace fcg {

struct StarterRepertoire {
    std::string_view id;  // its file's name: "white-beginner"
    chess::Color side = chess::Color::WHITE;
    const char* title = "";  // in English (N_()): "White · beginner"
    const char* lines = "";  // what it plays, in English (N_())
    std::string_view pgn;
};

// The six, White's first, each side's by level.
[[nodiscard]] const std::vector<StarterRepertoire>& starterRepertoires();

// A starter's lines as the shelf keeps a repertoire's, and its size: its positions and the last move of its side.
struct StarterLines {
    GameTree lines;
    std::size_t positions = 0;
    int last_move         = 0;
};
[[nodiscard]] const StarterLines& starterLines(std::size_t index);

}  // namespace fcg
