#pragma once

// Games copied from one database into another (#156, mockup M18, board 1): the games chosen in a list, or a whole
// database, read from a snapshot and appended to the other database in batches, each batch committed. A game the other
// database already has is left out and counted. What was added is a run of numbers at the end of the other database,
// which undoing the copy marks deleted.

#include <atomic>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "background.hpp"
#include "store.hpp"

namespace fcg::study {

struct CopyReport {
    uint64_t copied     = 0;  // added to the other database
    uint64_t duplicates = 0;  // left out: a game it already had
    // The numbers the games added took in the other database, a run [first, last) per batch committed (another
    // program's import may commit between two batches).
    std::vector<std::pair<GameId, GameId>> added;
    bool cancelled = false;  // stopped between two batches: the batches committed stay
};

// The games `ids` of `from` (deleted ones and numbers it does not have passed over) appended to `to`, `batch` at a
// time; `progress` counts the games read. Throws what Database::append() throws (the batches before stay).
[[nodiscard]] CopyReport copyGames(const Snapshot& from, std::span<const GameId> ids, Database& to,
                                   JobProgress& progress, const std::atomic<bool>& cancel, std::size_t batch = 20000,
                                   const std::string& source = {});

}  // namespace fcg::study
