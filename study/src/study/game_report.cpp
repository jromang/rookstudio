#include "game_report.hpp"

#include <algorithm>
#include <map>
#include <unordered_map>

namespace fcg::study {

namespace {

std::vector<GameReport::Count> topOf(std::unordered_map<std::string, uint64_t>& counts, std::size_t top) {
    std::vector<GameReport::Count> out;
    out.reserve(counts.size());
    for (auto& [name, n] : counts) out.push_back({name, n});
    const auto n = std::min(top, out.size());
    std::partial_sort(
        out.begin(), out.begin() + static_cast<std::ptrdiff_t>(n), out.end(),
        [](const auto& a, const auto& b) { return a.games != b.games ? a.games > b.games : a.name < b.name; });
    out.resize(n);
    return out;
}

}  // namespace

GameReport reportOn(const Snapshot& snapshot, std::span<const GameId> ids, JobProgress& progress,
                    const std::atomic<bool>& cancel, std::size_t top) {
    GameReport r;
    const uint64_t total = ids.empty() ? snapshot.games() : ids.size();
    progress.total       = total;
    progress.done        = 0;
    std::map<int, uint64_t> years;
    std::unordered_map<std::string, uint64_t> openings, players, events;
    for (uint64_t i = 0; i < total; ++i) {
        if ((i & 4095) == 0) {
            if (cancel) {
                r.cancelled = true;
                break;
            }
            progress.done = i;
        }
        const GameId id = ids.empty() ? i : ids[i];
        if (id >= snapshot.games() || snapshot.deleted(id)) continue;
        const auto row = snapshot.row(id);
        ++r.games;
        if (const int year = static_cast<int>(row.date >> 9); year > 0)
            ++years[year];
        else
            ++r.undated;
        switch (row.result) {
            case '1':
                ++r.white;
                break;
            case '0':
                ++r.black;
                break;
            case '=':
                ++r.draws;
                break;
            default:
                ++r.unfinished;
                break;
        }
        for (const int elo : {static_cast<int>(row.white_elo), static_cast<int>(row.black_elo)}) {
            if (elo <= 0) continue;
            r.rating_min = r.ratings == 0 ? elo : std::min(r.rating_min, elo);
            r.rating_max = std::max(r.rating_max, elo);
            r.rating_sum += elo;
            ++r.ratings;
        }
        if (row.plies > 0) {
            r.plies += row.plies;
            ++r.with_moves;
        }
        if (row.eco) ++openings[ecoText(row.eco)];
        for (const auto name : {row.white, row.black})
            if (!name.empty() && name != "?") ++players[std::string(name)];
        if (!row.event.empty() && row.event != "?") ++events[std::string(row.event)];
    }
    if (!r.cancelled) progress.done = total;
    r.years.assign(years.begin(), years.end());
    r.openings = topOf(openings, top);
    r.players  = topOf(players, top);
    r.events   = topOf(events, top);
    return r;
}

}  // namespace fcg::study
