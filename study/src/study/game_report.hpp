#pragma once

// The report on a database or on a filter of it (#165, mockup M18, board 3): its games by year, its results, its
// ratings and lengths, the openings played most, the players and events with the most games. Read from the games'
// headers alone, in the background.

#include <atomic>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "background.hpp"
#include "store.hpp"

namespace fcg::study {

struct GameReport {
    uint64_t games = 0;                           // read (the deleted ones left out)
    std::vector<std::pair<int, uint64_t>> years;  // year, games: the years with games, in order
    uint64_t undated = 0;                         // games with no year
    uint64_t white = 0, draws = 0, black = 0, unfinished = 0;
    uint64_t ratings  = 0;  // the players' ratings known
    double rating_sum = 0;
    int rating_min = 0, rating_max = 0;
    uint64_t plies = 0, with_moves = 0;  // the games' plies, of the games with moves
    struct Count {
        std::string name;  // a player, an event; an opening's ECO code ("B90")
        uint64_t games = 0;
    };
    std::vector<Count> openings, players, events;  // the most games first, `top` at most
    bool cancelled = false;
};

// The report on `ids` of `snapshot`, or on all its games when `ids` is empty; `progress` counts the games read.
[[nodiscard]] GameReport reportOn(const Snapshot& snapshot, std::span<const GameId> ids, JobProgress& progress,
                                  const std::atomic<bool>& cancel, std::size_t top = 10);

}  // namespace fcg::study
