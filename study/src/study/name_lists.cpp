#include "name_lists.hpp"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <memory>
#include <unordered_map>

namespace fcg::study {

namespace {

std::string tagOf(const ImportedGame& game, std::string_view key) {
    for (const auto& [k, v] : game.tags)
        if (k == key) return v;
    return {};
}

// "2026-11" as a count of months.
int monthsOf(std::string_view ym) {
    if (ym.size() < 7) return 0;
    return std::atoi(std::string(ym.substr(0, 4)).c_str()) * 12 + std::atoi(std::string(ym.substr(5, 2)).c_str());
}

}  // namespace

std::vector<NameLine> listNames(const Snapshot& snapshot, NameKind kind, JobProgress& progress,
                                const std::atomic<bool>& cancel) {
    std::map<std::string, NameLine> by_name;
    progress.total = snapshot.games();
    progress.done  = 0;
    const auto add = [&](std::string name, GameId id, uint32_t date) {
        if (name.empty() || name == "?") return;
        auto& line = by_name[name];
        if (line.games.empty() || line.games.back() != id) line.games.push_back(id);
        line.last = std::max(line.last, date);
    };
    for (GameId id = 0; id < snapshot.games(); ++id) {
        if ((id & 0xFFF) == 0) {
            progress.done = id;
            if (cancel) break;
        }
        if (snapshot.deleted(id)) continue;
        const auto date = snapshot.numbers(id).date;
        switch (kind) {
            case NameKind::Annotator:
                add(std::string(snapshot.row(id).annotator), id, date);
                break;
            case NameKind::Source:
                add(snapshot.tag(id, "Source"), id, date);
                break;
            case NameKind::Team:
                add(snapshot.tag(id, "WhiteTeam"), id, date);
                add(snapshot.tag(id, "BlackTeam"), id, date);
                break;
        }
    }
    progress.done = progress.total.load();
    std::vector<NameLine> out;
    out.reserve(by_name.size());
    for (auto& [name, line] : by_name) {
        line.name = name;
        out.push_back(std::move(line));
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const NameLine& a, const NameLine& b) { return a.games.size() > b.games.size(); });
    return out;
}

std::vector<PlayerLine> listPlayers(const Snapshot& snapshot, JobProgress& progress, const std::atomic<bool>& cancel) {
    const auto& table = *snapshot.players();
    // A player of the table, or a name in none: its own key.
    std::unordered_map<uint64_t, PlayerLine> lines;
    progress.total   = snapshot.games();
    progress.done    = 0;
    const auto keyOf = [&](uint32_t name_id) -> uint64_t {
        if (const auto p = table.playerOf(name_id)) return (uint64_t{1} << 40) | *p;
        return name_id;
    };
    const auto add = [&](uint32_t name_id, GameId id, const HeaderNumbers& n, bool white) {
        const auto name = snapshot.shownName(name_id);
        if (name.empty() || name == "?") return;
        auto& line = lines[keyOf(name_id)];
        if (line.games == 0) {
            line.name    = std::string(name);
            line.name_id = name_id;
            if (const auto* p = table.of(name_id)) line.federation = p->federation;
        }
        ++line.games;
        line.ids.push_back(id);
        if (n.result == '1' || n.result == '0' || n.result == '=') {
            ++line.scored;
            line.points += n.result == '=' ? 0.5 : (n.result == '1') == white ? 1.0 : 0.0;
        }
        if (const auto elo = white ? n.white_elo : n.black_elo) {
            line.elo_min = line.elo_min ? std::min(line.elo_min, elo) : elo;
            line.elo_max = std::max(line.elo_max, elo);
        }
        if (const auto year = static_cast<uint16_t>(n.date >> 9)) {
            line.first_year = line.first_year ? std::min(line.first_year, year) : year;
            line.last_year  = std::max(line.last_year, year);
        }
    };
    for (GameId id = 0; id < snapshot.games(); ++id) {
        if ((id & 0xFFF) == 0) {
            progress.done = id;
            if (cancel) break;
        }
        if (snapshot.deleted(id)) continue;
        const auto ids = snapshot.rowIds(id);
        const auto n   = snapshot.numbers(id);
        add(ids.white, id, n, true);
        add(ids.black, id, n, false);
    }
    progress.done = progress.total.load();
    std::vector<PlayerLine> out;
    out.reserve(lines.size());
    for (auto& [key, line] : lines) {
        std::sort(line.ids.begin(), line.ids.end());
        line.ids.erase(std::unique(line.ids.begin(), line.ids.end()), line.ids.end());
        out.push_back(std::move(line));
    }
    std::sort(out.begin(), out.end(), [](const PlayerLine& a, const PlayerLine& b) {
        return a.games != b.games ? a.games > b.games : a.name < b.name;
    });
    return out;
}

bool HeaderEdit::empty() const {
    return ratings == Ratings::Keep &&
           std::all_of(fields.begin(), fields.end(), [](const Field& f) { return f.mode == Mode::Keep; });
}

RatingAt ratingsOf(const Snapshot& snapshot) {
    struct Known {
        int standard = 0;
        int months   = 0;
    };
    auto by_name = std::make_shared<std::unordered_map<std::string, Known>>();
    for (const auto& p : snapshot.players()->players()) {
        if (p.standard <= 0 || p.list.empty()) continue;
        const Known k{p.standard, monthsOf(p.list)};
        (*by_name)[p.name] = k;
        for (const auto id : p.spellings)
            if (id < snapshot.names()) (*by_name)[std::string(snapshot.name(id))] = k;
    }
    return [by_name](const std::string& name, uint32_t date) -> std::optional<int> {
        const auto it = by_name->find(name);
        if (it == by_name->end()) return std::nullopt;
        const int year = static_cast<int>(date >> 9), month = static_cast<int>((date >> 5) & 15);
        if (year == 0) return std::nullopt;  // a game not dated: no list is near it
        const int months = year * 12 + (month ? month : 6);
        if (std::abs(months - it->second.months) > 12) return std::nullopt;
        return it->second.standard;
    };
}

bool applyHeaderEdit(ImportedGame& game, const HeaderEdit& edit, const RatingAt& rating) {
    bool changed = false;
    for (const auto& f : edit.fields) {
        if (f.mode == HeaderEdit::Mode::Keep) continue;
        changed |= setGameTag(game, f.tag, f.mode == HeaderEdit::Mode::Set ? f.value : std::string());
    }
    if (edit.ratings == HeaderEdit::Ratings::Clear) {
        changed |= setGameTag(game, "WhiteElo", "");
        changed |= setGameTag(game, "BlackElo", "");
    } else if (edit.ratings == HeaderEdit::Ratings::FromTable && rating) {
        const auto date = packDate(tagOf(game, "Date"));
        for (const auto* side : {"White", "Black"}) {
            if (const auto elo = rating(tagOf(game, side), date))
                changed |= setGameTag(game, std::string(side) + "Elo", std::to_string(*elo));
        }
    }
    return changed;
}

std::vector<TagChange> headerChanges(const ImportedGame& before, const ImportedGame& after) {
    std::vector<TagChange> out;
    std::map<std::string, std::string> a(before.tags.begin(), before.tags.end());
    std::map<std::string, std::string> b(after.tags.begin(), after.tags.end());
    for (const auto& [k, v] : b)
        if (const auto it = a.find(k); it == a.end() || it->second != v)
            out.push_back({k, it == a.end() ? "" : it->second, v});
    for (const auto& [k, v] : a)
        if (!b.count(k)) out.push_back({k, v, ""});
    return out;
}

}  // namespace fcg::study
