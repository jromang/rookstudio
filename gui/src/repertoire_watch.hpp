#pragma once

// What the Openings page's "In your lines" and the followed positions keep in the profile (#178, mockup M23, board 5):
// the games of each database the user saw at their last visits of "In your lines", and the positions followed in the
// broadcasts. Without ImGui.

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace fcg {

// The games each database held at the user's last two visits of "In your lines": repertoires/lines-seen.json. The
// games added since the last are the new ones; those since the one before, "the last ones again".
struct LinesSeen {
    std::map<std::string, uint64_t> seen;         // a database's folder: its games then
    std::map<std::string, uint64_t> before;       // the same at the visit before
    int64_t at                              = 0;  // when, in seconds since the epoch; 0: never
    int64_t before_at                       = 0;
    bool operator==(const LinesSeen&) const = default;
};
[[nodiscard]] LinesSeen readLinesSeen(const std::filesystem::path& profile);
void writeLinesSeen(const std::filesystem::path& profile, const LinesSeen& seen);
// A visit ended at `now`, the databases holding `games`: its marks the last, the last ones the visit before. A
// database the visit did not measure keeps its mark.
[[nodiscard]] LinesSeen afterVisit(LinesSeen seen, const std::map<std::string, uint64_t>& games, int64_t now);

// A database no visit knew is new when it changed within this (an import of these days).
inline constexpr int64_t LINES_LATELY = 14 * 24 * 3600;
// The first of a database's games new to the user: those after the mark of `marks`; for a database no visit knew, all
// its games when it changed (`changed`, seconds since the epoch) within LINES_LATELY of `now`, none else.
[[nodiscard]] uint64_t firstNew(const std::map<std::string, uint64_t>& marks, const std::string& folder, uint64_t games,
                                int64_t changed, int64_t now);

// The positions followed (#178): each by its line from the standard start, and the repertoires followed whole, by
// their names: followed-positions.json.
struct FollowedPositions {
    std::vector<std::vector<std::string>> lines;  // SAN
    std::vector<std::string> repertoires;
    bool operator==(const FollowedPositions&) const = default;
};
[[nodiscard]] FollowedPositions readFollowed(const std::filesystem::path& profile);
void writeFollowed(const std::filesystem::path& profile, const FollowedPositions& followed);
// The key (Polyglot's) of the position after a line from the standard start; none when a move is not legal.
[[nodiscard]] std::optional<uint64_t> lineKey(const std::vector<std::string>& line);

}  // namespace fcg
