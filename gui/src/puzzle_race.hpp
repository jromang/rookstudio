#pragma once

// Races (#128, mockup M14, board 2): puzzles against the clock or against mistakes, offline, on the puzzle database or
// a collection. Their rules (Timed: 3 or 5 minutes, five right in a row add time, a mistake takes some; No mistakes:
// until the first mistake, one puzzle skipped allowed, no clock; Three errors: the third one ends it, with a clock or
// without), the puzzles that get harder one after the other, and the records, kept in the profile's puzzles/races.jsonl
// (a line a race). The user's rating stays as it is: speed is not strength.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <study/puzzles.hpp>

namespace fcg {

enum class RaceKind { Timed, NoMistakes, ThreeErrors };

struct RaceRules {
    RaceKind kind = RaceKind::Timed;
    int seconds   = 180;  // the clock's; 0 without one (No mistakes always, Three errors when chosen)
    bool operator==(const RaceRules&) const = default;
};

inline constexpr int RACE_PENALTY      = 10;  // seconds a mistake takes (Timed)
inline constexpr int RACE_BONUS        = 5;   // seconds five right in a row give (Timed)
inline constexpr int RACE_BONUS_STREAK = 5;
inline constexpr int RACE_START_BELOW  = 400;  // the first puzzle, under the user's rating
inline constexpr int RACE_STEP         = 30;   // each next one, harder
// The puzzles picked before a race starts: more than five minutes can use.
inline constexpr std::size_t RACE_PUZZLES = 150;

// The rating aimed at for the n-th puzzle of a race (0 the first), from the user's: 400 below, then 30 more each.
[[nodiscard]] int raceRating(int user_rating, std::size_t n);

// The mistakes that end a race: No mistakes the first, Three errors the third; Timed none (its clock ends it).
[[nodiscard]] int raceMistakesAllowed(RaceKind kind);

// A race as it goes.
struct RaceState {
    RaceRules rules;
    double left  = 0;  // the clock's seconds, when there is one
    int right    = 0;  // the score
    int mistakes = 0;
    int streak   = 0;      // right in a row since the last bonus or mistake (Timed: five give the bonus)
    bool skipped = false;  // No mistakes: its one skip used
    enum class End { None, Time, Mistakes, Stopped, NoPuzzle };
    End end = End::None;
    [[nodiscard]] bool over() const noexcept { return end != End::None; }
    [[nodiscard]] bool clock() const noexcept { return rules.seconds > 0; }
};
[[nodiscard]] RaceState startRace(RaceRules rules);
// A puzzle solved: the score, and the streak's bonus (its seconds, else 0).
int raceRight(RaceState& race);
// A puzzle missed: the mistakes counted, the streak lost, Timed's penalty (its seconds, negative; else 0); the race
// ended when that was the mistake too many.
int raceWrong(RaceState& race);
// No mistakes: the puzzle passed, once; false when not allowed (another race, or used).
bool raceSkip(RaceState& race);
// The clock run for `seconds`; at zero the race ends (End::Time).
void raceTick(RaceState& race, double seconds);

// The words of a race's mode, as races.jsonl and the command palette keep them: "timed", "no-mistakes",
// "three-errors".
[[nodiscard]] const char* raceModeKey(RaceKind kind);
[[nodiscard]] std::optional<RaceKind> raceKindOf(std::string_view key);

// Puzzles for a race, of the store's list `list` (-1 every puzzle): the n-th as near raceRating(user, n) as there is,
// never one picked before in it, and those `recent` says (raced in the past month) only when no other is left at that
// rating. Fewer when the list runs out.
[[nodiscard]] std::vector<uint32_t> pickRacePuzzles(const study::PuzzleStore& store, int list, int user_rating,
                                                    std::size_t n,
                                                    const std::function<bool(const std::string&)>& recent,
                                                    uint64_t seed);

// A race finished, as races.jsonl keeps it.
struct RaceResult {
    std::string mode;   // raceModeKey()
    int seconds = 0;    // the clock's at the start, 0 without one
    std::string scope;  // "" every theme, a theme's key, "opening:<key>", "collection:<id>"
    int score  = 0;
    int64_t at = 0;                    // seconds since the epoch
    std::vector<std::string> puzzles;  // the ids asked, the one cut by the end of time among them
    bool operator==(const RaceResult&) const = default;
};
void appendRaceResult(const std::filesystem::path& folder, const RaceResult& result);
[[nodiscard]] std::vector<RaceResult> readRaceResults(const std::filesystem::path& folder);

// The best scores of one mode, clock and scope: of all time, of the training day, of the last seven days; none when no
// race of them was run then.
struct RaceRecords {
    std::optional<int> ever, today, week;
};
[[nodiscard]] RaceRecords raceRecords(const std::vector<RaceResult>& results, std::string_view mode, int seconds,
                                      std::string_view scope, int64_t day_start, int64_t now);
// The puzzles raced since `since`.
[[nodiscard]] std::set<std::string> racedSince(const std::vector<RaceResult>& results, int64_t since);

}  // namespace fcg
