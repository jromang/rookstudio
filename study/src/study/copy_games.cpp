#include "copy_games.hpp"

#include <vector>

namespace fcg::study {

CopyReport copyGames(const Snapshot& from, std::span<const GameId> ids, Database& to, JobProgress& progress,
                     const std::atomic<bool>& cancel, std::size_t batch, const std::string& source) {
    CopyReport report;
    progress.total = ids.size();
    progress.done  = 0;
    batch          = std::max<std::size_t>(batch, 1);
    std::vector<ImportedGame> games;
    games.reserve(std::min(batch, ids.size()));
    const auto flush = [&] {
        if (games.empty()) return;
        const auto appended = to.append(std::exchange(games, {}), false, source);
        report.copied += appended.added;
        report.duplicates += appended.duplicates;
        if (appended.added > 0) report.added.emplace_back(appended.first, appended.first + appended.added);
        games.reserve(batch);
    };
    for (const auto id : ids) {
        if (cancel) {
            report.cancelled = true;
            break;
        }
        progress.done.fetch_add(1);
        if (id >= from.games() || from.deleted(id)) continue;
        games.push_back(from.game(id));
        if (games.size() >= batch) flush();
    }
    if (!report.cancelled) flush();
    return report;
}

}  // namespace fcg::study
