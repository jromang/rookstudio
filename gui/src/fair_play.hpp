#pragma once

// What the lists of the user's games in progress share, Lichess's (#48) and chess.com's (#238).

#include <cstdint>
#include <string>

#include "lichess_playing.hpp"

namespace fcg {

// "1 d 4 h left", "5 h 12 min left", "40 min left": the time left to move by correspondence.
[[nodiscard]] std::string timeLeftText(int64_t seconds);
// "Name (1502)", the name alone without a rating.
[[nodiscard]] std::string opponentText(const lichess::PlayingGame& game);
// "Your turn", "Their turn", "Live game", on its coloured ground, on the line of the text around it.
void turnChip(const lichess::PlayingGame& game);

}  // namespace fcg
