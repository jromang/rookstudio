#pragma once

// What a database's games say, checked (#160, mockup M18, board 4): a result the final position contradicts (a mate or
// a stalemate on the board, a side far ahead in material), a date that cannot be (a day the month does not have), a
// player twice in one round of an event, a rating far from the player's other games of the same month. Each finding
// with the fix it proposes, sure (a mate, a stalemate) or guessed (the others: never applied by default).

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include "background.hpp"
#include "store.hpp"

namespace fcg::study {

enum class FindingKind : uint8_t { Result, Date, Round, Rating };

struct GameFinding {
    GameId id        = 0;
    FindingKind kind = FindingKind::Result;
    bool sure        = false;  // a fix that cannot be wrong (a mate on the board)
    // The fix: a tag and its value (empty tag: none proposed, only said).
    std::string tag, value;
    // What the window says of it.
    char recorded                                              = '*';  // Result: the result written
    enum class Why : uint8_t { Mate, Stalemate, Material } why = Why::Mate;
    int material  = 0;                   // Result, Material: White's lead, in pawns (a negative number: Black's)
    uint32_t date = 0;                   // Date: as written (packDate())
    std::string name;                    // Round, Rating: the player
    std::string round;                   // Round: the round written twice
    int elo = 0, median = 0, games = 0;  // Rating: the one written, the month's other games' median and count
};

// Every game of `snapshot` read (its deleted games left out), the findings in the games' order. `progress` counts the
// games read; `cancel` gives what was found so far.
[[nodiscard]] std::vector<GameFinding> checkGames(const Snapshot& snapshot, JobProgress& progress,
                                                  const std::atomic<bool>& cancel);

}  // namespace fcg::study
