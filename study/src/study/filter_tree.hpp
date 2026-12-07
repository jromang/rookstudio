#pragma once

// The tree of some games (#172, mockup M21, board 5): the games of a list (a filter, a search's) through a position,
// the moves they play from it with their results, each also year by year and by band of the players' rating, and the
// move orders that lead into the position. Made on the fly, in the background, from the games themselves: a
// database's opening tree covers all its games, this one any set of them. And what it tells: each move's trend, and
// the main line overtaken by another.

#include <array>
#include <atomic>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

#include "scan_board.hpp"
#include "store.hpp"
#include "tree.hpp"

namespace fcg::study {

// The bands of the players' average rating: under 2200, 2200 to 2399, 2400 to 2599, 2600 and more, not rated (one
// rating or both not known).
inline constexpr int RATING_BANDS = 5;
[[nodiscard]] int ratingBand(const HeaderNumbers& game) noexcept;

struct FilterTreeMove {
    int code = TreeMove::END;  // on the position's board (ScanBoard::decode); END for the games that end there
    std::array<std::map<uint16_t, TreeStats>, RATING_BANDS> years;  // by band, year by year (0: not known)

    // Its games, all bands or one (-1: all), all years.
    [[nodiscard]] TreeStats stats(int band = -1) const;
    // Year by year, the bands chosen added.
    [[nodiscard]] std::map<uint16_t, TreeStats> byYear(int band = -1) const;
};

// A move order into the position: its codes from the start, its games, one of them and the ply it reaches it at.
struct FilterTreeOrder {
    std::vector<int> codes;
    uint64_t games = 0;
    GameId game    = 0;
    uint32_t ply   = 0;
};

struct FilterTree {
    uint64_t games = 0;                   // through the position
    std::vector<FilterTreeMove> moves;    // the most played first, those that end there last
    std::vector<FilterTreeOrder> orders;  // the most played first, eight at most
};

// The tree of `ids` (the games of a snapshot) at `position`: each game where it first reaches it. Stops early when
// `cancel` is set (what it has then is not the whole); `done` counts the games looked at.
[[nodiscard]] FilterTree filterTree(const Snapshot& snapshot, std::span<const GameId> ids, const ScanBoard& position,
                                    int threads = 0, const std::atomic<bool>* cancel = nullptr,
                                    std::atomic<uint64_t>* done = nullptr);

// How a move fared over the years among the moves of its position, in the band chosen: its share of the games in the
// last third of the years against the first third; rising when half again as played, fading when two thirds as much,
// steady otherwise; not known with fewer than six years or twenty games.
enum class Trend { Unknown, Steady, Rising, Fading };
[[nodiscard]] Trend trendOf(const FilterTree& tree, std::size_t move, int band = -1);

// The main line overtaken: the move most played before a year, another the most played since (both with ten games
// at least in their period), and what each scored for the side to move since that year.
struct MainLineChange {
    std::size_t old_move = 0, new_move = 0;
    uint16_t until   = 0;  // the last year the old move led
    double old_score = 0, new_score = 0;
};
[[nodiscard]] std::optional<MainLineChange> mainLineChange(const FilterTree& tree, bool white_to_move, int band = -1);

}  // namespace fcg::study
