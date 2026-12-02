#include "woodpecker.hpp"

#include <algorithm>
#include <fstream>
#include <numeric>
#include <random>
#include <system_error>

#include <json.hpp>

#include "console.hpp"
#include "i18n.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

std::size_t WoodpeckerCycle::rightCount() const {
    return static_cast<std::size_t>(std::count(right.begin(), right.end(), true));
}

bool WoodpeckerCycle::held() const { return finished > 0 && (target <= 0 || seconds <= target); }

const WoodpeckerCycle* WoodpeckerSet::current() const {
    return !cycles.empty() && cycles.back().finished == 0 ? &cycles.back() : nullptr;
}

WoodpeckerCycle* WoodpeckerSet::current() {
    return !cycles.empty() && cycles.back().finished == 0 ? &cycles.back() : nullptr;
}

double nextTarget(const WoodpeckerSet& set) {
    for (auto it = set.cycles.rbegin(); it != set.cycles.rend(); ++it)
        if (it->finished > 0) return std::max(it->seconds / 2, WOODPECKER_FLOOR * static_cast<double>(set.size()));
    return 0;
}

WoodpeckerCycle& beginCycle(WoodpeckerSet& set, int64_t now, uint64_t seed) {
    WoodpeckerCycle cycle;
    cycle.target  = nextTarget(set);
    cycle.started = now;
    cycle.order.resize(set.size());
    std::iota(cycle.order.begin(), cycle.order.end(), std::size_t{0});
    std::mt19937_64 rng(seed);
    std::shuffle(cycle.order.begin(), cycle.order.end(), rng);  // the positions, not their places, are recognised
    cycle.right.assign(set.size(), false);
    set.cycles.push_back(std::move(cycle));
    return set.cycles.back();
}

bool answerCycle(WoodpeckerSet& set, bool right, double seconds, int64_t now) {
    auto* cycle = set.current();
    if (!cycle || cycle->done >= cycle->order.size()) return false;
    cycle->right[cycle->order[cycle->done]] = right;
    cycle->seconds += std::max(0.0, seconds);
    ++cycle->done;
    if (cycle->done < cycle->order.size()) return true;
    cycle->finished = now;
    if (cycle->target > 0 && cycle->held() &&
        static_cast<double>(cycle->rightCount()) >= WOODPECKER_RIGHT * static_cast<double>(set.size()))
        set.done = true;
    return true;
}

int64_t nextCycleReady(const WoodpeckerSet& set) {
    if (set.done || set.cycles.empty() || set.current()) return 0;
    return set.cycles.back().finished + static_cast<int64_t>(WOODPECKER_REST_DAYS) * 24 * 3600;
}

std::optional<std::pair<double, double>> cyclePace(const WoodpeckerSet& set) {
    const auto* cycle = set.current();
    if (!cycle || cycle->target <= 0 || cycle->order.empty()) return std::nullopt;
    return std::pair{static_cast<double>(cycle->done) / static_cast<double>(cycle->order.size()),
                     cycle->seconds / cycle->target};
}

namespace {

nlohmann::json puzzleJson(const study::Puzzle& p) {
    return {{"id", p.id},
            {"fen", p.fen},
            {"moves", p.moves},
            {"rating", p.rating},
            {"deviation", p.deviation},
            {"themes", p.themes},
            {"openings", p.openings},
            {"game", p.game}};
}

std::vector<std::string> strings(const nlohmann::json& j, const char* key) {
    std::vector<std::string> out;
    if (const auto it = j.find(key); it != j.end() && it->is_array())
        for (const auto& s : *it)
            if (s.is_string()) out.push_back(s.get<std::string>());
    return out;
}

study::Puzzle puzzleFrom(const nlohmann::json& j) {
    study::Puzzle p;
    p.id        = j.value("id", "");
    p.fen       = j.value("fen", "");
    p.moves     = strings(j, "moves");
    p.rating    = j.value("rating", 0);
    p.deviation = j.value("deviation", 0);
    p.themes    = strings(j, "themes");
    p.openings  = strings(j, "openings");
    p.game      = j.value("game", "");
    return p;
}

nlohmann::json toJson(const WoodpeckerSet& set) {
    nlohmann::json puzzles = nlohmann::json::array(), exercises = nlohmann::json::array(),
                   cycles = nlohmann::json::array();
    for (const auto& p : set.puzzles) puzzles.push_back(puzzleJson(p));
    for (const auto& e : set.exercises) exercises.push_back(exerciseJson(e));
    for (const auto& c : set.cycles) {
        std::vector<int> right(c.right.begin(), c.right.end());
        cycles.push_back({{"seconds", c.seconds},
                          {"target", c.target},
                          {"sessions", c.sessions},
                          {"started", c.started},
                          {"finished", c.finished},
                          {"order", c.order},
                          {"done", c.done},
                          {"right", right}});
    }
    return {{"name", set.name}, {"source", set.source}, {"scope", set.scope},     {"created", set.created},
            {"done", set.done}, {"puzzles", puzzles},   {"exercises", exercises}, {"cycles", cycles}};
}

WoodpeckerSet fromJson(const nlohmann::json& j, std::string id) {
    WoodpeckerSet set;
    set.id      = std::move(id);
    set.name    = j.value("name", set.id);
    set.source  = j.value("source", "puzzles");
    set.scope   = j.value("scope", "");
    set.created = j.value("created", int64_t{0});
    set.done    = j.value("done", false);
    if (const auto it = j.find("puzzles"); it != j.end() && it->is_array())
        for (const auto& p : *it)
            if (p.is_object()) set.puzzles.push_back(puzzleFrom(p));
    if (const auto it = j.find("exercises"); it != j.end() && it->is_array())
        for (const auto& e : *it)
            if (auto exercise = exerciseOf(e)) set.exercises.push_back(std::move(*exercise));
    const auto size = set.size();
    if (const auto it = j.find("cycles"); it != j.end() && it->is_array())
        for (const auto& c : *it) {
            if (!c.is_object()) continue;
            WoodpeckerCycle cycle;
            cycle.seconds  = c.value("seconds", 0.0);
            cycle.target   = c.value("target", 0.0);
            cycle.sessions = c.value("sessions", 0);
            cycle.started  = c.value("started", int64_t{0});
            cycle.finished = c.value("finished", int64_t{0});
            cycle.done     = c.value("done", std::size_t{0});
            if (const auto order = c.find("order"); order != c.end() && order->is_array())
                for (const auto& k : *order)
                    if (k.is_number_unsigned() && k.get<std::size_t>() < size)
                        cycle.order.push_back(k.get<std::size_t>());
            if (const auto right = c.find("right"); right != c.end() && right->is_array())
                for (const auto& r : *right) cycle.right.push_back(r.is_number() && r.get<int>() != 0);
            // A cycle that does not fit its set (a hand edit) is set right: every place once, its answers kept.
            if (cycle.order.size() != size) {
                cycle.order.resize(size);
                std::iota(cycle.order.begin(), cycle.order.end(), std::size_t{0});
            }
            cycle.right.resize(size, false);
            cycle.done = std::min(cycle.done, size);
            set.cycles.push_back(std::move(cycle));
        }
    return set;
}

}  // namespace

std::vector<WoodpeckerSet> readWoodpeckerSets(const fs::path& folder) {
    std::vector<WoodpeckerSet> out;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        if (entry.path().extension() != ".json") continue;
        std::ifstream in(entry.path(), std::ios::binary);
        const auto j = nlohmann::json::parse(in, nullptr, false);
        try {
            if (!j.is_object()) throw std::runtime_error("not an object");
            out.push_back(fromJson(j, entry.path().stem().string()));
        } catch (const std::exception&) {
            Console::instance().add(
                trf("{}: the Woodpecker set could not be read and was left out", entry.path().string()), true);
        }
    }
    std::sort(out.begin(), out.end(),
              [](const WoodpeckerSet& a, const WoodpeckerSet& b) { return a.created > b.created; });
    return out;
}

bool writeWoodpeckerSet(const fs::path& folder, const WoodpeckerSet& set) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / (set.id + ".json"), toJson(set));
}

bool removeWoodpeckerSet(const fs::path& folder, const std::string& id) {
    std::error_code ec;
    return fs::remove(folder / (id + ".json"), ec);
}

}  // namespace fcg
