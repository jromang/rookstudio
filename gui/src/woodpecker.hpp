#pragma once

// Woodpecker sets (#128, mockup M14, board 3): a fixed set of puzzles solved whole, then again, each cycle aimed at
// half the time of the one before, after a few days of rest (the method of Axel Smith and Hans Tikkanen). Each set
// keeps its puzzles (of the database, or a collection's exercises: it needs neither afterwards) and its cycles, in the
// profile's puzzles/woodpecker/<id>.json. The user's rating stays as it is: solving the same puzzles again would swell
// it.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <study/puzzles.hpp>

#include "collections.hpp"

namespace fcg {

inline constexpr std::size_t WOODPECKER_SIZE    = 100;   // a set proposed: 100 puzzles
inline constexpr int WOODPECKER_BELOW           = 200;   // of the user's rating less 200
inline constexpr int WOODPECKER_ABOVE           = 100;   // to plus 100
inline constexpr double WOODPECKER_FLOOR        = 10;    // a target never under 10 s a puzzle
inline constexpr double WOODPECKER_RIGHT        = 0.95;  // a cycle that holds its target with 95 % right ends the set
inline constexpr int WOODPECKER_REST_DAYS       = 2;     // proposed between two cycles, never imposed
inline constexpr std::size_t WOODPECKER_SIZES[] = {50, 100, 200, 500};

struct WoodpeckerCycle {
    double seconds  = 0;                // the time spent on its puzzles, the pauses aside
    double target   = 0;                // what it aims at; 0 for the first, which measures
    int sessions    = 0;                // the times it was taken up
    int64_t started = 0, finished = 0;  // seconds since the epoch; finished 0 while under way
    std::vector<std::size_t> order;     // the set's places in the order asked, mixed for each cycle
    std::size_t done = 0;               // of them, answered
    std::vector<bool> right;            // by the set's place: right in this cycle
    [[nodiscard]] std::size_t rightCount() const;
    [[nodiscard]] bool held() const;  // finished within its target (the first: no target to hold)
    bool operator==(const WoodpeckerCycle&) const = default;
};

struct WoodpeckerSet {
    std::string id;
    std::string name;
    std::string source;  // "puzzles" (the database), or "collection:<id>"
    std::string scope;   // what it was made of, as the page says it: "Fork, Pin · 1540–1840"
    int64_t created = 0;
    std::vector<study::Puzzle> puzzles;  // a set of the database's puzzles
    std::vector<Exercise> exercises;     // or of a collection's exercises
    std::vector<WoodpeckerCycle> cycles;
    bool done = false;  // a cycle held its target with 95 % right

    [[nodiscard]] std::size_t size() const { return puzzles.empty() ? exercises.size() : puzzles.size(); }
    // The cycle under way (begun and not finished), none between two.
    [[nodiscard]] const WoodpeckerCycle* current() const;
    [[nodiscard]] WoodpeckerCycle* current();
    bool operator==(const WoodpeckerSet&) const = default;
};

// The target of the cycle after `cycles` finished ones: half the last one's time, never under 10 s a puzzle; 0 for the
// first.
[[nodiscard]] double nextTarget(const WoodpeckerSet& set);
// A new cycle begun at `now`, its order mixed by `seed`, its target the next one.
WoodpeckerCycle& beginCycle(WoodpeckerSet& set, int64_t now, uint64_t seed);
// An answer of the cycle under way at its next place: right or not, `seconds` spent on it. The cycle finished when it
// was the last, the set done when that cycle held its target with 95 % right. False without a cycle under way.
bool answerCycle(WoodpeckerSet& set, bool right, double seconds, int64_t now);
// When the next cycle is proposed: two days after the last one finished; 0 when one is under way or the set is done.
[[nodiscard]] int64_t nextCycleReady(const WoodpeckerSet& set);
// How far the cycle under way is ahead of its target: its share of the set done against its share of the target spent
// (0.65 of the set in 0.64 of the target: ahead). None without a target.
[[nodiscard]] std::optional<std::pair<double, double>> cyclePace(const WoodpeckerSet& set);

// The sets of the profile's puzzles/woodpecker/ folder, the most recent first; one that does not read is said and left
// out.
[[nodiscard]] std::vector<WoodpeckerSet> readWoodpeckerSets(const std::filesystem::path& folder);
bool writeWoodpeckerSet(const std::filesystem::path& folder, const WoodpeckerSet& set);
bool removeWoodpeckerSet(const std::filesystem::path& folder, const std::string& id);

}  // namespace fcg
