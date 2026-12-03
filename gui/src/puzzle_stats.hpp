#pragma once

// The figures of "Your puzzles", the Puzzles part's last card (#155, mockup M15): the user's puzzles over a period,
// read from the results the profile keeps (puzzles.hpp) and computed here, on the machine. What counts is what moves
// the rating: the puzzles of a series, offline or of a Lichess batch, right at the first try without a hint. The day's
// review asks puzzles seen before and is left out; races, Woodpecker cycles and collections keep figures of their own
// and write no result.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fcg {

struct PuzzleResult;

// The periods offered, the first one the user sees being Month.
enum class StatsPeriod { Today, Week, Month, Quarter, All };
inline constexpr StatsPeriod STATS_PERIODS[] = {StatsPeriod::Today, StatsPeriod::Week, StatsPeriod::Month,
                                                StatsPeriod::Quarter, StatsPeriod::All};
// The puzzles of a theme (or an opening) in the period before it gets a performance and is ranked; of all the
// period's puzzles before the period gets one.
inline constexpr int STATS_RANKED         = 5;
inline constexpr std::size_t STATS_LISTED = 5;  // themes in each of the two lists

// "today", "7", "30", "90", "all": as choice.json keeps it.
[[nodiscard]] const char* statsPeriodKey(StatsPeriod period);
[[nodiscard]] std::optional<StatsPeriod> statsPeriodOf(std::string_view key);
// How many days back it goes: 1 for Today, 0 for All.
[[nodiscard]] int statsPeriodDays(StatsPeriod period);
// When it starts (seconds since the epoch): the training day's start for Today, so many training days before it
// otherwise, today counted; 0 for All.
[[nodiscard]] int64_t statsPeriodStart(StatsPeriod period, int64_t today_start);

// The rating at which `won` of puzzles of these ratings were expected right, as a tournament's performance: each
// puzzle a game against its rating, with Elo's expectation. None under STATS_RANKED puzzles. All right or all wrong:
// 400 over the hardest or under the easiest, where the expectation stops telling anything.
[[nodiscard]] std::optional<int> puzzlePerformance(const std::vector<int>& ratings, int won);

// A theme's, or an opening's, puzzles in the period.
struct StatsLine {
    std::string key;  // a Lichess theme ("fork"), or an opening family ("Sicilian_Defense")
    int tried = 0, won = 0;
    int64_t rating_sum = 0;  // of its puzzles
    std::optional<int> performance;
    [[nodiscard]] int rate() const;           // % right at the first try
    [[nodiscard]] int averageRating() const;  // of its puzzles
    bool operator==(const StatsLine&) const = default;
};

struct PuzzleStats {
    int played = 0, won = 0;
    std::optional<int> performance;
    [[nodiscard]] int rate() const;  // % right at the first try
    // The user's rating after each offline puzzle of the period (online ones go to Lichess's rating), with when; its
    // change over the period, from before the first to after the last.
    std::vector<std::pair<int64_t, double>> rating_curve;
    double rating_change = 0;
    // By theme and by opening family, the most tried first (then by key).
    std::vector<StatsLine> themes;
    std::vector<StatsLine> openings;
    int without_opening = 0;  // puzzles of the period without one: taken after move 20, or not known
    int64_t last        = 0;  // when the last puzzle that counts was answered, the period or not (0: none ever)
    // The period's puzzles, as indexes into the results, the most recent first: its history.
    std::vector<std::size_t> history;
};

// The openings of a puzzle answered before results kept theirs (found once in the database), by its id; null when not
// known.
using PastOpenings = std::function<const std::vector<std::string>*(const std::string& id)>;
// The figures of the puzzles answered from `from` on.
[[nodiscard]] PuzzleStats puzzleStats(const std::vector<PuzzleResult>& results, int64_t from,
                                      const PastOpenings& past_openings = {});
// Whether a result counts in them: a series' answer, not the day's review asking it again.
[[nodiscard]] bool countsInStats(const PuzzleResult& result);

// Whether a Lichess theme says what the puzzle trains (a motif, a mate, a phase), not its length, its evaluation or
// where it comes from ("short", "crushing", "master"): only those are ranked.
[[nodiscard]] bool rankedTheme(std::string_view key);

// The two lists: the lines with a performance under the user's rating, the lowest first, and over it, the highest
// first; STATS_LISTED each. `themes`: the lines are themes, and only ranked ones are kept.
struct RankedLines {
    std::vector<StatsLine> work, strong;
};
[[nodiscard]] RankedLines rankLines(const std::vector<StatsLine>& lines, int rating, bool themes);

}  // namespace fcg
