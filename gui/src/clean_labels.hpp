#pragma once

// What a cleaning takes out, as the sheets of the Board and of the game list say it (#184, mockup M19, board 2).

#include <string>

#include <study/game_clean.hpp>

namespace fcg {

// The box of a part: "Your comments", "The variations"...
[[nodiscard]] const char* cleanPartLabel(CleanPart part);
// The long variations cut (#183): "1 line cut, 2 moves removed", or "nothing to cut".
[[nodiscard]] std::string cutSummary(const CleanCount& count);
// "38 comments, 21 variations (64 moves), 88 clock times": the parts of `parts` that `count` has; empty when none.
[[nodiscard]] std::string cleanSummary(const CleanCount& count, unsigned parts);
[[nodiscard]] constexpr unsigned cleanBit(CleanPart part) { return 1U << static_cast<unsigned>(part); }
// The sheets' line of the long variations (#183, mockup M24, board "Annotator", point 6): its box, the length typed
// (CUT_PLIES_MIN to CUT_PLIES_MAX plies), what it cuts (`count`, none while it is counted) and the first line cut
// (`example`, "18.Kg1… ends at 20…Nfxd3+"). True when the box or the length changed.
bool drawCleanCut(unsigned& parts, int& plies, const CleanCount* count, const std::string& example, const char* id);

}  // namespace fcg
