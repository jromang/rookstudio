#pragma once

// A file of positions (EPD, or one FEN a line) read as games (#156, mockup M18, board 5): each position a game that
// starts from it and has no move yet, its id (or the file's name and the line's number) its event, its comments (c0 to
// c9) and its other operations (bm, am…) its comment, as they are written. What importing such a file gives.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "imported_game.hpp"

namespace fcg::study {

// Whether `file`'s name says it holds positions rather than games: .epd or .fen.
[[nodiscard]] bool positionsFile(std::string_view file_name);

// One line: its game; false for a blank line, a comment line (#, %), or a position that is not one.
bool epdGame(std::string_view line, const std::string& name, uint64_t number, ImportedGame& out);

struct EpdGames {
    std::vector<ImportedGame> games;
    uint64_t unread = 0;  // lines that held something but no position
};
// Every line of a file's text; `name` names the positions that have no id ("name 12" for its 12th position).
[[nodiscard]] EpdGames epdGames(std::string_view text, const std::string& name);

}  // namespace fcg::study
