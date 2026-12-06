#pragma once

// Games of a database changed together (#156, #159, #160, #161; mockup M18): their marks, their headers, a fix. Each
// game read from a snapshot, changed by a function, and the changed ones replaced in batches, each batch one commit
// (Database::merge()); their states before are kept, which Database::restore() puts back: the change undone.

#include <atomic>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

#include "background.hpp"
#include "store.hpp"

namespace fcg::study {

struct EditReport {
    uint64_t changed = 0;  // the games replaced
    // Their states before (Snapshot::state()), in the order they were replaced: what undoing it restores.
    std::vector<GameState> before;
    bool cancelled = false;  // stopped between two batches: the batches committed stay
};

// `edit` changes a game (its number given) and says whether it did; the games it changed replace theirs, `batch` at a
// time. The deleted games and the numbers the snapshot does not have are passed over. Throws what Database::merge()
// throws (the batches before stay, their states in no report: the caller says the change is half done).
[[nodiscard]] EditReport editGames(Database& db, const Snapshot& snapshot, std::span<const GameId> ids,
                                   const std::function<bool(GameId, ImportedGame&)>& edit, JobProgress& progress,
                                   const std::atomic<bool>& cancel, std::size_t batch = 5000);

}  // namespace fcg::study
