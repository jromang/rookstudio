#pragma once

// What a cleaning takes out, as the sheets of the Board and of the game list say it (#184, mockup M19, board 2).

#include <string>

#include <study/game_clean.hpp>

namespace fcg {

// The box of a part: "Your comments", "The variations"...
[[nodiscard]] const char* cleanPartLabel(CleanPart part);
// "38 comments, 21 variations (64 moves), 88 clock times": the parts of `parts` that `count` has; empty when none.
[[nodiscard]] std::string cleanSummary(const CleanCount& count, unsigned parts);
[[nodiscard]] constexpr unsigned cleanBit(CleanPart part) { return 1U << static_cast<unsigned>(part); }

}  // namespace fcg
