#pragma once

// A game's marks (#161, mockup M18, board 1): best game, decisive game, model game, novelty, opening theory, tactics,
// strategy, endgame, and the user's orange flag. Written in the game's tags as words that a person and another program
// read (`[Marks "model novelty"]`); the marks of a database imported from a CBH file (its "Medals" tag, a number of
// bits) read as the nearest of these. A critical position is marked on its move, as a command of the move's comment
// (CRITICAL_MARK), as arrows and squares are.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "imported_game.hpp"

namespace fcg::study {

class Snapshot;

// The marks, a bit each, in the menu's order (its keys 1 to 9).
inline constexpr uint16_t MARK_BEST     = 1 << 0;
inline constexpr uint16_t MARK_DECISIVE = 1 << 1;
inline constexpr uint16_t MARK_MODEL    = 1 << 2;
inline constexpr uint16_t MARK_NOVELTY  = 1 << 3;
inline constexpr uint16_t MARK_THEORY   = 1 << 4;
inline constexpr uint16_t MARK_TACTICS  = 1 << 5;
inline constexpr uint16_t MARK_STRATEGY = 1 << 6;
inline constexpr uint16_t MARK_ENDGAME  = 1 << 7;
inline constexpr uint16_t MARK_FLAG     = 1 << 8;
inline constexpr std::size_t MARK_COUNT = 9;
// Each mark's word in the tag, in the bits' order.
inline constexpr std::array<std::string_view, MARK_COUNT> MARK_WORDS{
    "best", "decisive", "model", "novelty", "theory", "tactics", "strategy", "endgame", "flag"};

// The command a critical position's move carries in its comment.
inline constexpr std::string_view CRITICAL_MARK = "[%rs critical]";
// The command a sacrifice's or a combination's first move carries, once marked (#170).
inline constexpr std::string_view SACRIFICE_MARK = "[%rs sacrifice]";

// The marks a tag's words name (others passed over), and the words of marks.
[[nodiscard]] uint16_t marksOfText(std::string_view words);
[[nodiscard]] std::string marksText(uint16_t marks);
// The marks a CBH database's medals read as (cbvault's bits: best game, decided the tournament, model game, novelty,
// pawn structure, strategy, tactics, with attack, sacrifice, defence, material, piece play, endgame, tactical blunder,
// strategic blunder, the user's).
[[nodiscard]] uint16_t marksOfMedals(uint32_t medals);
// The medals' bits that read as marks: those a game's marks, once set by hand, take over.
inline constexpr uint32_t MEDALS_AS_MARKS = 0xFFFF;

// A game's marks: its Marks tag's, and those its Medals tag reads as.
[[nodiscard]] uint16_t gameMarks(const std::vector<std::pair<std::string, std::string>>& tags);
[[nodiscard]] uint16_t gameMarks(const Snapshot& snapshot, uint64_t id);
// Sets a game's marks: its Marks tag written (or taken out when none), its Medals tag taken out (the marks set by hand
// take over what it said). True when the game changed.
bool setGameMarks(ImportedGame& game, uint16_t marks);

}  // namespace fcg::study
