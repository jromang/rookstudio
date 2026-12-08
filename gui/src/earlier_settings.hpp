#pragma once

// What "Annotate with earlier games" writes (#188, mockup M24, board "References", point 12): the user's choices, kept
// with the Board's settings (board.json), the many-games sheet's too. Without ImGui.

#include <string>

#include <json.hpp>

namespace fcg {

struct EarlierSettings {
    int mode  = 0;           // 0 the departures as short variations (proposed), 1 the games followed as comments
    bool mine = true;        // the user's databases
    std::string chosen;      // a database chosen besides, by its folder; empty: none
    bool masters   = false;  // Lichess's masters, the account linked (one game at a time)
    int book_games = 5;      // a theory move: played in at least this many earlier games
    int plies      = 6;      // a reference stops after this many plies
    bool operator==(const EarlierSettings&) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(EarlierSettings, mode, mine, chosen, masters, book_games, plies)

inline constexpr int EARLIER_BOOK_MIN = 1, EARLIER_BOOK_MAX = 100;
inline constexpr int EARLIER_PLIES_MIN = 1, EARLIER_PLIES_MAX = 40;

}  // namespace fcg
