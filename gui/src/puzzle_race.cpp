#include "puzzle_race.hpp"

#include <algorithm>
#include <system_error>

#include <json.hpp>

#include "console.hpp"
#include "i18n.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

int raceRating(int user_rating, std::size_t n) {
    return user_rating - RACE_START_BELOW + static_cast<int>(n) * RACE_STEP;
}

int raceMistakesAllowed(RaceKind kind) {
    switch (kind) {
        case RaceKind::NoMistakes:
            return 1;
        case RaceKind::ThreeErrors:
            return 3;
        case RaceKind::Timed:
            break;
    }
    return 0;
}

RaceState startRace(RaceRules rules) {
    if (rules.kind == RaceKind::NoMistakes) rules.seconds = 0;
    if (rules.kind == RaceKind::Timed && rules.seconds <= 0) rules.seconds = 180;
    RaceState race;
    race.rules = rules;
    race.left  = rules.seconds;
    return race;
}

int raceRight(RaceState& race) {
    if (race.over()) return 0;
    ++race.right;
    ++race.streak;
    if (race.rules.kind != RaceKind::Timed || race.streak < RACE_BONUS_STREAK) return 0;
    race.streak = 0;
    race.left += RACE_BONUS;
    return RACE_BONUS;
}

int raceWrong(RaceState& race) {
    if (race.over()) return 0;
    ++race.mistakes;
    race.streak = 0;
    if (const int allowed = raceMistakesAllowed(race.rules.kind); allowed > 0 && race.mistakes >= allowed) {
        race.end = RaceState::End::Mistakes;
        return 0;
    }
    if (race.rules.kind != RaceKind::Timed) return 0;
    race.left = std::max(0.0, race.left - RACE_PENALTY);
    if (race.left <= 0) race.end = RaceState::End::Time;
    return -RACE_PENALTY;
}

bool raceSkip(RaceState& race) {
    if (race.over() || race.rules.kind != RaceKind::NoMistakes || race.skipped) return false;
    race.skipped = true;
    return true;
}

void raceTick(RaceState& race, double seconds) {
    if (race.over() || !race.clock()) return;
    race.left = std::max(0.0, race.left - seconds);
    if (race.left <= 0) race.end = RaceState::End::Time;
}

const char* raceModeKey(RaceKind kind) {
    switch (kind) {
        case RaceKind::NoMistakes:
            return "no-mistakes";
        case RaceKind::ThreeErrors:
            return "three-errors";
        case RaceKind::Timed:
            break;
    }
    return "timed";
}

std::optional<RaceKind> raceKindOf(std::string_view key) {
    for (const auto kind : {RaceKind::Timed, RaceKind::NoMistakes, RaceKind::ThreeErrors})
        if (key == raceModeKey(kind)) return kind;
    return std::nullopt;
}

std::vector<uint32_t> pickRacePuzzles(const study::PuzzleStore& store, int list, int user_rating, std::size_t n,
                                      const std::function<bool(const std::string&)>& recent, uint64_t seed) {
    std::vector<uint32_t> out;
    std::set<std::string> taken;
    const auto in_race = [&](const std::string& id) { return taken.count(id) > 0; };
    const auto fresh   = [&](const std::string& id) { return in_race(id) || (recent && recent(id)); };
    for (std::size_t i = 0; i < n; ++i) {
        const int rating = raceRating(user_rating, i);
        auto k           = store.pick(list, rating, 1, fresh, seed + i);
        if (k.empty()) k = store.pick(list, rating, 1, in_race, seed + i);
        if (k.empty()) break;
        taken.insert(store.puzzle(k.front()).id);
        out.push_back(k.front());
    }
    return out;
}

void appendRaceResult(const fs::path& folder, const RaceResult& r) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    const nlohmann::json line = {{"mode", r.mode},   {"seconds", r.seconds}, {"scope", r.scope},
                                 {"score", r.score}, {"at", r.at},           {"puzzles", r.puzzles}};
    (void)appendJsonLine(folder / "races.jsonl", line);
}

std::vector<RaceResult> readRaceResults(const fs::path& folder) {
    std::vector<RaceResult> out;
    const auto file   = folder / "races.jsonl";
    std::size_t wrong = 0;
    // A line of another type, or cut short by a crash, is left out and said; the file, only added to, keeps it.
    const auto cut = forEachJsonLine(file, [&](const nlohmann::json& j) {
        try {
            RaceResult r;
            r.mode    = j.value("mode", "");
            r.seconds = j.value("seconds", 0);
            r.scope   = j.value("scope", "");
            r.score   = j.value("score", 0);
            r.at      = j.value("at", int64_t{0});
            if (const auto it = j.find("puzzles"); it != j.end() && it->is_array())
                for (const auto& id : *it)
                    if (id.is_string()) r.puzzles.push_back(id.get<std::string>());
            if (raceKindOf(r.mode)) out.push_back(std::move(r));
        } catch (const std::exception&) {
            ++wrong;
        }
    });
    if (const auto unread = wrong + cut; unread > 0)
        Console::instance().add(trn("{}: {} line could not be read and was left out",
                                    "{}: {} lines could not be read and were left out", unread, file.string(), unread),
                                true);
    return out;
}

RaceRecords raceRecords(const std::vector<RaceResult>& results, std::string_view mode, int seconds,
                        std::string_view scope, int64_t day_start, int64_t now) {
    RaceRecords out;
    const auto better = [](std::optional<int>& best, int score) {
        if (!best || score > *best) best = score;
    };
    for (const auto& r : results) {
        if (r.mode != mode || r.seconds != seconds || r.scope != scope) continue;
        better(out.ever, r.score);
        if (r.at >= day_start) better(out.today, r.score);
        if (r.at >= now - 7 * 24 * 3600) better(out.week, r.score);
    }
    return out;
}

std::set<std::string> racedSince(const std::vector<RaceResult>& results, int64_t since) {
    std::set<std::string> out;
    for (const auto& r : results)
        if (r.at >= since) out.insert(r.puzzles.begin(), r.puzzles.end());
    return out;
}

}  // namespace fcg
