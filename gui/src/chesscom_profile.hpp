#pragma once

// A chess.com player's ratings (#237, mockup M38): the current and the best of each speed with their record, from the
// public API without an account, kept a day in the profile and shown dated when chess.com cannot be reached. The API
// gives no history: a rating's curve is read from the player's games in a database, each of which has their rating.
// And the games of an opponent who plays there (#236): their last months into a database of their own.

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <study/store.hpp>

#include "chesscom.hpp"
#include "lichess_profile.hpp"  // RatingPoint, progressOf()

namespace fcg::chesscom {

// A speed's figures.
struct SpeedStats {
    int rating      = 0;
    int64_t last    = 0;  // when it last changed, seconds since the epoch: a rated game's end (a daily game's, about)
    int best        = 0;  // 0: chess.com gives none
    int64_t best_at = 0;
    std::string best_game;  // its page
    int win = 0, draw = 0, loss = 0;
    [[nodiscard]] int games() const noexcept { return win + draw + loss; }
    bool operator==(const SpeedStats&) const = default;
};
struct Stats {
    std::string player;
    int64_t read_at = 0;                              // when chess.com was asked, seconds since the epoch
    std::array<std::optional<SpeedStats>, 4> speeds;  // as SPEEDS; none: not played
    [[nodiscard]] bool any() const noexcept { return speeds[0] || speeds[1] || speeds[2] || speeds[3]; }
    bool operator==(const Stats&) const = default;
};
[[nodiscard]] std::string statsUrl(const std::string& player);
// Read from the API's JSON (standard chess alone: the variants have ratings of their own); a value of another type
// leaves its speed out. None when it is not a player's stats.
[[nodiscard]] std::optional<Stats> parseStats(std::string_view json);
struct StatsAnswer {
    std::optional<Stats> stats;
    NetFailure failure;
};
// Asked of the API, as fetchMonths().
[[nodiscard]] StatsAnswer fetchStats(const std::string& player, const std::atomic<bool>* cancel = nullptr);

// Kept in the profile: chesscom-stats.json, the last player's asked for; none for another player.
void keepStats(const std::filesystem::path& root, const Stats& stats);
[[nodiscard]] std::optional<Stats> keptStats(const std::filesystem::path& root, const std::string& player);

// Games to look for, or not: whether one was played after the last seen in the followed player's months. `followed`
// looked at since, it says no: a daily rating's date can be later than its game's.
[[nodiscard]] bool newGames(const Stats& stats, const Followed& followed);

// What the player's games in a database say of their ratings: those of each speed since a day, a point a day (after its
// last game), and the games whose pages are `pages` (a speed's best).
struct RatingCurves {
    std::array<std::vector<lichess::RatingPoint>, 4> speeds;  // as SPEEDS, oldest first
    std::array<std::optional<study::GameId>, 4> pages;
};
[[nodiscard]] RatingCurves ratingCurves(const study::Snapshot& games, const std::string& player, int64_t since_day,
                                        const std::array<std::string, 4>& pages, const std::atomic<bool>& cancel);
// A speed as Lichess's card reads one, for progressOf().
[[nodiscard]] lichess::SpeedRating speedRating(std::size_t speed, const SpeedStats& stats,
                                               std::vector<lichess::RatingPoint> curve);

// The games of an opponent, before a game against them: their last twelve months with games, without bullet or
// variants, into their database. What `record` has already is not asked for again, but its newest month (it may have
// grown).
inline constexpr std::size_t PREP_MONTHS = 12;
[[nodiscard]] Choice prepChoice();
struct PrepProgress {
    std::atomic<int> month{0}, months{0};  // the one asked for, of how many
};
struct PrepReport {
    Followed record;  // with the months that came
    uint64_t added = 0, duplicates = 0;
    NetFailure failure;   // chess.com's or the network's: the months before stay
    std::string refused;  // the database's own words
    bool cancelled = false;
};
[[nodiscard]] PrepReport fetchRecent(study::Database& db, Followed record, PrepProgress& progress,
                                     const std::atomic<bool>& cancel);

}  // namespace fcg::chesscom
