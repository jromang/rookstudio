#include "fide_history.hpp"

#include <algorithm>
#include <fstream>

#include <json.hpp>
#include <tour/files.hpp>

namespace fcg::study {

namespace {

constexpr const char* SPEED_KEYS[FIDE_SPEEDS] = {"standard", "rapid", "blitz"};

bool validMonth(int month) {
    return month / 100 >= 1900 && month / 100 <= 2200 && month % 100 >= 1 && month % 100 <= 12;
}

int nextMonth(int month) { return month % 100 == 12 ? (month / 100 + 1) * 100 + 1 : month + 1; }

}  // namespace

bool fideListMonth(int month) {
    if (!validMonth(month)) return false;
    const int m = month % 100;
    if (month >= 201207) return true;                                   // monthly
    if (month >= 200907) return m % 2 == 1;                             // the odd months
    if (month >= 200001) return m == 1 || m == 4 || m == 7 || m == 10;  // quarterly
    return m == 1 || m == 7;                                            // twice a year
}

int nextFideListMonth(int month) {
    if (!validMonth(month)) return 0;
    int next = nextMonth(month);
    while (!fideListMonth(next)) next = nextMonth(next);
    return next;
}

int fideMonthOf(std::string_view key) {
    if (key.size() < 7 || key[4] != '-') return 0;
    int year = 0, month = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        if (key[i] < '0' || key[i] > '9') return 0;
        year = year * 10 + (key[i] - '0');
    }
    for (std::size_t i = 5; i < 7; ++i) {
        if (key[i] < '0' || key[i] > '9') return 0;
        month = month * 10 + (key[i] - '0');
    }
    const int out = year * 100 + month;
    return validMonth(out) ? out : 0;
}

FideMonths fideMonthsOfPoints(std::span<const int64_t> points) {
    std::vector<std::pair<int, int>> read;
    for (const auto p : points) {
        if (p <= 0) continue;
        const int month  = static_cast<int>(p / 10000);
        const int rating = static_cast<int>(p % 10000);
        if (validMonth(month) && rating > 0) read.emplace_back(month, rating);
    }
    std::sort(read.begin(), read.end());
    FideMonths out;
    for (std::size_t i = 0; i < read.size(); ++i) {
        out[read[i].first] = read[i].second;
        // A run: the months between two points of the same rating are at it.
        if (i + 1 < read.size() && read[i + 1].second == read[i].second)
            for (int m = nextFideListMonth(read[i].first); m != 0 && m < read[i + 1].first; m = nextFideListMonth(m))
                out[m] = read[i].second;
    }
    return out;
}

std::vector<std::vector<std::pair<int, int>>> fideCurveLines(const FideMonths& months) {
    std::vector<std::vector<std::pair<int, int>>> lines;
    int last = 0;
    for (const auto& [month, rating] : months) {
        // Joined to the month before when no list month lies between them.
        if (lines.empty() || last == 0 || nextFideListMonth(last) < month) lines.emplace_back();
        lines.back().emplace_back(month, rating);
        last = month;
    }
    return lines;
}

FideMonths FideHistory::merged(int speed) const {
    auto out = fideMonthsOfPoints(points[static_cast<std::size_t>(speed)]);
    for (const auto& [month, rating] : lists[static_cast<std::size_t>(speed)]) out.emplace(month, rating);
    return out;
}

bool FideHistory::addListMonth(int month, const std::array<int, FIDE_SPEEDS>& ratings) {
    if (!validMonth(month)) return false;
    bool changed = false;
    for (std::size_t s = 0; s < FIDE_SPEEDS; ++s) {
        if (ratings[s] <= 0) continue;
        // Lichess's month stays.
        const auto given = fideMonthsOfPoints(points[s]);
        if (given.count(month)) continue;
        auto& kept = lists[s][month];
        if (kept != ratings[s]) {
            kept    = ratings[s];
            changed = true;
        }
    }
    return changed;
}

std::optional<std::pair<int, int>> FideHistory::span() const {
    std::optional<std::pair<int, int>> out;
    for (int s = 0; s < FIDE_SPEEDS; ++s) {
        const auto m = merged(s);
        if (m.empty()) continue;
        if (!out)
            out = std::make_pair(m.begin()->first, m.rbegin()->first);
        else
            out = std::make_pair(std::min(out->first, m.begin()->first), std::max(out->second, m.rbegin()->first));
    }
    return out;
}

FideHistories::FideHistories(std::filesystem::path file) : file_(std::move(file)) {
    std::ifstream in(file_, std::ios::binary);
    if (!in) return;
    try {
        const auto j       = nlohmann::json::parse(in);
        const auto players = j.find("players");
        if (players == j.end() || !players->is_array()) return;
        for (const auto& p : *players) {
            if (!p.is_object()) continue;
            FideHistory h;
            h.id    = p.value("id", int64_t{0});
            h.asked = p.value("asked", int64_t{0});
            if (h.id <= 0) continue;
            for (std::size_t s = 0; s < FIDE_SPEEDS; ++s) {
                if (const auto it = p.find("lichess"); it != p.end() && it->is_object())
                    if (const auto v = it->find(SPEED_KEYS[s]); v != it->end() && v->is_array())
                        for (const auto& point : *v)
                            if (point.is_number_integer()) h.points[s].push_back(point.get<int64_t>());
                if (const auto it = p.find("lists"); it != p.end() && it->is_object())
                    if (const auto v = it->find(SPEED_KEYS[s]); v != it->end() && v->is_array())
                        for (const auto& point : *v)
                            if (point.is_number_integer()) {
                                const auto x     = point.get<int64_t>();
                                const int month  = static_cast<int>(x / 10000);
                                const int rating = static_cast<int>(x % 10000);
                                if (validMonth(month) && rating > 0) h.lists[s][month] = rating;
                            }
            }
            histories_[h.id] = std::move(h);
        }
    } catch (const std::exception&) {
        histories_.clear();
    }
}

const FideHistory* FideHistories::byId(int64_t id) const {
    const auto it = histories_.find(id);
    return it == histories_.end() ? nullptr : &it->second;
}

void FideHistories::keep(FideHistory history) {
    if (history.id <= 0) return;
    // The lists' months kept before stay, where Lichess's new answer has none.
    if (const auto it = histories_.find(history.id); it != histories_.end())
        for (std::size_t s = 0; s < FIDE_SPEEDS; ++s)
            for (const auto& [month, rating] : it->second.lists[s]) {
                const std::array<int, FIDE_SPEEDS> r{s == 0 ? rating : 0, s == 1 ? rating : 0, s == 2 ? rating : 0};
                history.addListMonth(month, r);
            }
    histories_[history.id] = std::move(history);
}

void FideHistories::save() const {
    nlohmann::json players = nlohmann::json::array();
    for (const auto& [id, h] : histories_) {
        nlohmann::json lichess = nlohmann::json::object(), lists = nlohmann::json::object();
        for (std::size_t s = 0; s < FIDE_SPEEDS; ++s) {
            lichess[SPEED_KEYS[s]] = h.points[s];
            std::vector<int64_t> months;
            for (const auto& [month, rating] : h.lists[s]) months.push_back(int64_t{month} * 10000 + rating);
            lists[SPEED_KEYS[s]] = months;
        }
        players.push_back({{"id", id}, {"asked", h.asked}, {"lichess", lichess}, {"lists", lists}});
    }
    std::error_code ec;
    std::filesystem::create_directories(file_.parent_path(), ec);
    tour::replaceFile(file_, nlohmann::json{{"players", players}}.dump());
}

}  // namespace fcg::study
