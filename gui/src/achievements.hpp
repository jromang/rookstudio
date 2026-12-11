#pragma once

// Achievements (#213, mockup M27, Achievements; point 22 of its decisions): eleven milestones of the training, three
// levels each (bronze, silver, gold), counted back from the records the training already keeps in the profile, on the
// machine: the puzzles' results and rating, the Woodpecker sets, the endgames' record, the cards of the user's mistakes
// and of the repertoires, the user's reviewed games, the games guessed, the courses, the calculation exercises, and the
// days of training they all date. Nothing leaves the machine, and no account is needed (R15).
//
// What the profile keeps of them, achievements.json: each level earned and when (those given at once at the first
// count, without an announcement, marked so), whether they are hidden, which levels Home's line has shown, and the
// training days seen. A level earned stays earned, whatever its figure does after. A record that keeps only the last
// day of a kind (an endgame's last try, a Woodpecker set's file, board vision's) gives that day when it is counted, and
// the day stays among those seen.
//
// Without ImGui: the Training page's part, the Today card and Home's line are achievements_page.hpp's.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <study/fsrs.hpp>

namespace fcg {

struct PuzzleResult;

enum class Achievement {
    Series,       // puzzles of a series right at the first try, without a hint, in a row
    Rating,       // RookStudio's offline puzzle rating
    Woodpecker,   // Woodpecker cycles finished
    Endgames,     // endgames of the catalogue done once without a fault
    Mistakes,     // exercises of the user's mistakes known
    Repertoire,   // positions of the repertoires known
    Reviewed,     // the user's own games reviewed
    Guesser,      // games guessed at 70 % or more
    Courses,      // games of a course with every question answered
    Calculation,  // calculation exercises solved
    Regularity,   // training days in a row
};
inline constexpr std::size_t ACHIEVEMENTS = 11;
inline constexpr int LEVELS               = 3;  // bronze, silver, gold

struct AchievementInfo {
    Achievement id   = Achievement::Series;
    const char* key  = "";  // as achievements.json keeps it
    const char* name = "";  // N_(): translated where it is shown
    const char* what = "";  // N_(): what it counts, in a few words
    const char* tip  = "";  // N_(): what it counts exactly, its tooltip
    std::array<int, LEVELS> thresholds{};
};
// The eleven, in the order the part lists them, with the mockup's thresholds.
[[nodiscard]] const std::array<AchievementInfo, ACHIEVEMENTS>& achievementCatalogue();
[[nodiscard]] const AchievementInfo& achievementInfo(Achievement id);
[[nodiscard]] std::optional<Achievement> achievementOf(std::string_view key);
// "bronze", "silver", "gold" for the levels 1 to 3 (N_()).
[[nodiscard]] const char* levelName(int level);
// The level a figure reaches: 0 none, 1 bronze, 2 silver, 3 gold.
[[nodiscard]] int levelOf(Achievement id, int value);

// ---------------------------------------------------------------------------
// The figures, counted from the records

// A training day, as the day's review counts it (trainingDayEnd(): from 4 a.m. to 4 a.m., local time), as a number
// that goes up by one a day: the days since 1 January 1970 of its local date.
[[nodiscard]] int trainingDayNumber(int64_t t);

// The longest run of days in a row, and the run that ends today, or yesterday when today has none yet (it may still
// come): 0 when neither has a training day.
struct Streaks {
    int best = 0;
    int now  = 0;
};
[[nodiscard]] Streaks dayStreaks(const std::vector<int>& days, int today);

// The longest run of offline puzzles of a series right at the first try without a hint: the online ones (Lichess's)
// and the day's review asking a puzzle again are passed over; any other answer ends the run.
[[nodiscard]] int bestFirstTrySeries(const std::vector<PuzzleResult>& results);

// A card known: past its learning step, in FSRS's Review state (answered right since it was new, or since it was last
// missed); a card relearning after a miss is not, until it is answered right again.
[[nodiscard]] bool knownCard(const study::fsrs::Card& card);

struct AchievementFigures {
    int series = 0;                     // the longest series of puzzles right at the first try
    std::optional<int> rating;          // the offline puzzle rating, none before the first offline puzzle rated
    int cycles      = 0;                // Woodpecker cycles finished, every set
    int cycle_going = 0;                // the cycle under way of the set answered last (its number from 1), 0 for none
    int endgames = 0, endgames_of = 0;  // the catalogue's endgames done without a fault, of its endgames
    int mistakes   = 0;                 // exercises of the user's mistakes known
    int repertoire = 0;                 // positions of the repertoires known
    int reviewed   = 0;                 // the user's games reviewed (those the mistakes' scan found)
    int guessed    = 0;                 // games guessed at GUESSED_PERCENT or more
    int courses    = 0;                 // games of a course with every question answered
    int solved     = 0;                 // calculation exercises solved, each once
    std::vector<int> days;              // the training days the records date, sorted, each once
    Streaks streaks;                    // of `days`, once the days kept are merged in (settleDays())
};
inline constexpr int GUESSED_PERCENT = 70;

// Every record of the profile's training read, in the background (big files are read whole): what the eleven count and
// the days they date. `cancel`, when set, cuts the reading short (the figures then partial).
[[nodiscard]] AchievementFigures countAchievements(const std::filesystem::path& profile,
                                                   const std::atomic<bool>* cancel = nullptr);
// The figure an achievement's thresholds are compared to.
[[nodiscard]] int achievementValue(const AchievementFigures& figures, Achievement id);

// ---------------------------------------------------------------------------
// What the profile keeps

struct EarnedLevel {
    std::string key;     // the achievement's
    int level  = 0;      // 1 bronze, 2 silver, 3 gold
    int64_t at = 0;      // seconds since the epoch
    bool back  = false;  // given at the first count, as earned before it: never announced
    bool shown = false;  // Home's line clicked away
    bool operator==(const EarnedLevel&) const = default;
};

struct AchievementState {
    bool counted = false;             // counted once: what is earned from then on is new
    bool hidden  = false;             // neither on Home nor on the Today part; still counted
    std::vector<EarnedLevel> earned;  // in the order earned
    std::vector<int> days;            // the training days seen, sorted, each once
    // The highest level earned, 0 for none; a level's entry, null when it is not earned.
    [[nodiscard]] int level(Achievement id) const;
    [[nodiscard]] const EarnedLevel* find(Achievement id, int level) const;
    bool operator==(const AchievementState&) const = default;
};
// achievements.json in the profile: an empty state (not counted) when it is missing; an entry of another type than
// the one written set aside and said, as the training's files are (#136).
[[nodiscard]] AchievementState readAchievementState(const std::filesystem::path& profile);
bool writeAchievementState(const std::filesystem::path& profile, const AchievementState& state);

// The training days of the figures merged into those the state kept (a day seen stays: a record that keeps only its
// last day overwrites it later), and the streaks counted from them all; true when the state's days changed.
bool settleDays(AchievementState& state, AchievementFigures& figures, int today);

// The levels the figures reach that the state had not earned, added at `now`: at the first count (none counted
// before), given back at once, already shown, without an announcement; after it, new, for Home's line. A level is
// never taken back. Those added, in the catalogue's order, the lower level first.
std::vector<EarnedLevel> earnLevels(AchievementState& state, const AchievementFigures& figures, int64_t now);

// Home's line: the level earned on today's training day, neither given back nor shown yet; the latest when several
// are, the higher level of one achievement first. None otherwise: the line goes away the next day.
[[nodiscard]] std::optional<EarnedLevel> newToday(const AchievementState& state, int64_t now);
// How many levels newToday() stands for (the line says the others with it).
[[nodiscard]] std::size_t newTodayCount(const AchievementState& state, int64_t now);
// Home's line clicked: the levels it stands for shown; false when there was none.
bool markShown(AchievementState& state, int64_t now);

// The levels earned, of each medal and in all ("12 achievements of 33": bronze 10, silver 2, gold 0).
struct LevelCounts {
    int bronze = 0, silver = 0, gold = 0;
    [[nodiscard]] int total() const { return bronze + silver + gold; }
};
[[nodiscard]] LevelCounts levelCounts(const AchievementState& state);
// The last level earned that was not given back at the first count (the Today card's), none.
[[nodiscard]] const EarnedLevel* lastEarned(const AchievementState& state);

// The share of the way from the level reached to the next (0 to 1; 1 at gold); the next level's threshold.
[[nodiscard]] double levelShare(Achievement id, int value);
// The nearest level not earned yet, by that share: the Today card's "the nearest". None when all are gold.
struct Nearest {
    Achievement id = Achievement::Series;
    int level      = 0;  // the next level
    int value      = 0;
    int threshold  = 0;
};
[[nodiscard]] std::optional<Nearest> nearestLevel(const AchievementFigures& figures, const AchievementState& state);

// ---------------------------------------------------------------------------
// What is said of them

// A level's goal in words: "a series of 25", "1,900", "12 without a fault", "30 days in a row".
[[nodiscard]] std::string levelGoal(Achievement id, int threshold);
// "Endgames mastered · silver (12 without a fault)"
[[nodiscard]] std::string earnedText(const EarnedLevel& level);
// "New achievement: Endgames mastered, silver (12 without a fault)"
[[nodiscard]] std::string newAchievementText(const EarnedLevel& level);
// Where the user stands: "best series 19 · 6 more for silver", "12 of 18", "1 cycle · cycle 2 under way",
// "not yet"; "N more for <level>" once the figure is three quarters of the next threshold.
[[nodiscard]] std::string standingText(Achievement id, const AchievementFigures& figures, int earned_level);

}  // namespace fcg
