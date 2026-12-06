#include "edit_games.hpp"

namespace fcg::study {

EditReport editGames(Database& db, const Snapshot& snapshot, std::span<const GameId> ids,
                     const std::function<bool(GameId, ImportedGame&)>& edit, JobProgress& progress,
                     const std::atomic<bool>& cancel, std::size_t batch) {
    EditReport report;
    progress.total = ids.size();
    progress.done  = 0;
    batch          = std::max<std::size_t>(batch, 1);
    std::vector<Database::Merge> merges;
    const auto flush = [&] {
        if (merges.empty()) return;
        const auto n      = merges.size();
        const auto states = db.merge(std::exchange(merges, {}));
        report.before.insert(report.before.end(), states.begin(), states.end());
        report.changed += n;
    };
    for (const auto id : ids) {
        if (cancel) {
            report.cancelled = true;
            break;
        }
        progress.done.fetch_add(1);
        if (id >= snapshot.games() || snapshot.deleted(id)) continue;
        auto game = snapshot.game(id);
        if (!edit(id, game)) continue;
        Database::Merge m;
        m.keep = id;
        m.game = std::move(game);
        merges.push_back(std::move(m));
        if (merges.size() >= batch) flush();
    }
    if (!report.cancelled) flush();
    return report;
}

}  // namespace fcg::study
