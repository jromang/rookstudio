// Achievements (#213): the eleven, their figures counted from the training's records, what the profile keeps of them
// (achievements.json) and what is said of them. Without ImGui.

#include "achievements.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <set>
#include <stdexcept>
#include <system_error>
#include <unordered_set>

#include <json.hpp>
#include <tour/util.hpp>

#include "calculation.hpp"
#include "collections.hpp"
#include "courses.hpp"
#include "endgames.hpp"
#include "engine_play.hpp"
#include "i18n.hpp"
#include "mistakes.hpp"
#include "profile_entries.hpp"
#include "puzzle_race.hpp"
#include "puzzles.hpp"
#include "storage.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "woodpecker.hpp"

namespace fs = std::filesystem;

namespace fcg {

namespace {

// The thresholds are the mockup's (M27, Achievements).
const std::array<AchievementInfo, ACHIEVEMENTS> CATALOGUE = {{
    {Achievement::Series,
     "series",
     N_("Puzzle series at the first try"),
     N_("offline, without a hint"),
     N_("Your longest run of puzzles of a series, offline, each one right at the first try without a hint. Lichess's "
        "puzzles online and the day's review are left out; races, collections and Woodpecker keep figures of their "
        "own."),
     {10, 25, 50}},
    {Achievement::Rating,
     "rating",
     N_("Puzzle rating"),
     N_("offline"),
     N_("RookStudio's rating of your offline puzzles (Glicko-2), as it is now: not your Lichess rating."),
     {1600, 1900, 2200}},
    {Achievement::Woodpecker,
     "woodpecker",
     N_("Woodpecker"),
     N_("cycles finished"),
     N_("The cycles of your Woodpecker sets solved to their end, every set counted."),
     {1, 3, 7}},
    {Achievement::Endgames,
     "endgames",
     N_("Endgames mastered"),
     N_("without a fault"),
     N_("The endgames of the Endgames part won or held once against the tables without a fault and without help: no "
        "move taken back, nor the hint's move, nor the tables' line shown."),
     {6, 12, 18}},
    {Achievement::Mistakes,
     "mistakes",
     N_("My mistakes understood"),
     N_("exercises known"),
     N_("The exercises of your mistakes you know: answered right since they were new, or since they were last "
        "missed (past the learning step of the spaced repetition, FSRS's Review state)."),
     {25, 100, 250}},
    {Achievement::Repertoire,
     "repertoire",
     N_("Repertoire learnt"),
     N_("positions known"),
     N_("The positions of your repertoires you know: answered right since they were new, or since they were last "
        "missed (FSRS's Review state), every repertoire counted."),
     {50, 200, 500}},
    {Achievement::Reviewed,
     "reviewed",
     N_("Games reviewed"),
     N_("your own"),
     N_("Your games (under your names, Settings › Your names) that have a review, made on the Board or in the "
        "background, as My mistakes finds them."),
     {10, 50, 200}},
    {Achievement::Guesser,
     "guesser",
     N_("Good guesser"),
     N_("games at 70 % or more"),
     N_("Games of Guess the moves with 70 % of their points or more: Strong club player, Expert or Master."),
     {1, 5, 20}},
    {Achievement::Courses,
     "courses",
     N_("Courses finished"),
     N_("every question answered"),
     N_("Games of a course whose every question has its answer, the endgame lessons' too."),
     {1, 5, 20}},
    {Achievement::Calculation,
     "calculation",
     N_("Calculation"),
     N_("exercises solved"),
     N_("Calculation exercises solved, with half their points or more; an exercise solved again counts once."),
     {10, 50, 200}},
    {Achievement::Regularity,
     "regularity",
     N_("Regularity"),
     N_("days of training in a row"),
     N_("Your longest run of days with training in a row: a day (from 4 a.m. to 4 a.m., as the day's review counts "
        "it) with at least one answer of any kind: puzzles, cards, endgames, courses, calculation, games guessed or "
        "played with a goal, board vision."),
     {7, 30, 100}},
}};

// Where the way to the first level starts: 0, but for the rating, which starts at 1500 without a Lichess account.
int floorOf(Achievement id) { return id == Achievement::Rating ? 1500 : 0; }

// The days since 1 January 1970 of a date (Howard Hinnant's days_from_civil).
int daysFromCivil(int y, int m, int d) {
    y -= m <= 2 ? 1 : 0;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int64_t fileSeconds(const fs::path& file) {
    std::error_code ec;
    const auto written = fs::last_write_time(file, ec);
    if (ec) return 0;
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::file_clock::to_sys(written).time_since_epoch())
        .count();
}

// The level an achievement stands at: the one its figure reaches, or a higher one earned before.
int standing(Achievement id, int value, int earned) { return std::max(levelOf(id, value), earned); }

double shareFrom(Achievement id, int value, int level) {
    if (level >= LEVELS) return 1.0;
    const auto& t  = achievementInfo(id).thresholds;
    const int from = level == 0 ? floorOf(id) : t[static_cast<std::size_t>(level - 1)];
    const int to   = t[static_cast<std::size_t>(level)];
    const double s = to > from ? static_cast<double>(value - from) / static_cast<double>(to - from) : 0.0;
    return std::clamp(s, 0.0, 1.0);
}

// The level earned last among those of today that Home's line stands for, by when, then the higher level.
bool laterThan(const EarnedLevel& a, const EarnedLevel& b) {
    if (a.at != b.at) return a.at > b.at;
    return a.level > b.level;
}

bool onHomeToday(const EarnedLevel& e, int today) { return !e.back && !e.shown && trainingDayNumber(e.at) == today; }

}  // namespace

const std::array<AchievementInfo, ACHIEVEMENTS>& achievementCatalogue() { return CATALOGUE; }

const AchievementInfo& achievementInfo(Achievement id) { return CATALOGUE[static_cast<std::size_t>(id)]; }

std::optional<Achievement> achievementOf(std::string_view key) {
    for (const auto& a : CATALOGUE)
        if (key == a.key) return a.id;
    return std::nullopt;
}

const char* levelName(int level) {
    switch (level) {
        case 1:
            return N_("bronze");
        case 2:
            return N_("silver");
        case 3:
            return N_("gold");
        default:
            return "";
    }
}

int levelOf(Achievement id, int value) {
    int level = 0;
    for (const int t : achievementInfo(id).thresholds)
        if (value >= t) ++level;
    return level;
}

// ---------------------------------------------------------------------------
// The figures

int trainingDayNumber(int64_t t) {
    const auto local = localTime(static_cast<std::time_t>(t));
    const int day    = daysFromCivil(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
    return local.tm_hour < 4 ? day - 1 : day;  // after midnight, still the evening before (trainingDayEnd())
}

Streaks dayStreaks(const std::vector<int>& days, int today) {
    Streaks out;
    int run = 0, last = 0;
    bool any = false;
    for (const int d : days) {
        if (d > today) break;
        if (any && d == last) continue;
        run      = any && d == last + 1 ? run + 1 : 1;
        last     = d;
        any      = true;
        out.best = std::max(out.best, run);
    }
    if (any && (last == today || last == today - 1)) out.now = run;
    return out;
}

int bestFirstTrySeries(const std::vector<PuzzleResult>& results) {
    int best = 0, run = 0;
    for (const auto& r : results) {
        if (r.online || r.review) continue;
        run  = r.win && r.hints == 0 ? run + 1 : 0;
        best = std::max(best, run);
    }
    return best;
}

bool knownCard(const study::fsrs::Card& card) { return !card.fresh() && card.state == study::fsrs::State::Review; }

AchievementFigures countAchievements(const fs::path& profile, const std::atomic<bool>* cancel) {
    AchievementFigures f;
    std::vector<int> days;
    const auto day = [&](int64_t t) {
        if (t > 0) days.push_back(trainingDayNumber(t));
    };
    const auto stopped = [&] { return cancel && cancel->load(); };
    const auto lines   = [&](const fs::path& file) {
        (void)forEachJsonLine(file, [&](const nlohmann::json& j) {
            if (const auto at = j.find("at"); at != j.end() && at->is_number_integer()) day(at->get<int64_t>());
        });
    };

    // The puzzles: their results (the series, the days), their rating, their cards, the races.
    {
        const auto folder = profile / "puzzles";
        const auto record = readPuzzleRecord(folder);
        f.series          = bestFirstTrySeries(record.results);
        if (record.rating) f.rating = static_cast<int>(std::lround(record.rating->glicko.rating));
        for (const auto& r : record.results) day(r.at);
        for (const auto& [id, c] : record.cards) day(c.card.last);
        for (const auto& r : readRaceResults(folder)) day(r.at);
    }
    if (stopped()) return f;
    // Woodpecker: the cycles finished, the one under way of the set answered last; its days (a set keeps no time per
    // answer: its cycles' starts and ends, and its file's last change).
    {
        const auto folder = profile / "puzzles" / "woodpecker";
        int64_t latest    = -1;
        for (const auto& set : readWoodpeckerSets(folder)) {
            for (const auto& c : set.cycles) {
                if (c.finished > 0) ++f.cycles;
                day(c.started);
                day(c.finished);
            }
            const auto written = fileSeconds(folder / (set.id + ".json"));
            day(written);
            if (set.current() && written > latest) {
                latest        = written;
                f.cycle_going = static_cast<int>(set.cycles.size());
            }
        }
    }
    if (stopped()) return f;
    // The collections: when each exercise was last answered, their cards' last reviews.
    for (const auto& c : readCollections(profile / "puzzles" / "collections")) {
        for (const auto& r : c.results) day(r.last);
        for (const auto& [i, card] : c.cards) day(card.last);
    }
    if (stopped()) return f;
    // The endgames: those of the catalogue done once without a fault; each one's last try, its cards' last reviews.
    {
        const auto record = readEndgameRecord(profile / "endgames");
        f.endgames_of     = static_cast<int>(endgameCatalogue().size());
        for (const auto& e : endgameCatalogue()) {
            const auto it = record.results.find(e.id);
            if (it != record.results.end() && it->second.clean) ++f.endgames;
        }
        for (const auto& [id, r] : record.results) day(r.last);
        for (const auto& [key, c] : record.cards) day(c.card.last);
    }
    if (stopped()) return f;
    // The user's mistakes: the exercises known, the games reviewed their scan found; the answers' days.
    {
        const auto folder = profile / "mistakes";
        const auto record = readMistakeRecord(folder);
        for (const auto& [key, e] : record.exercises)
            if (knownCard(e.card)) ++f.mistakes;
        f.reviewed = static_cast<int>(record.games.size());
        lines(folder / "answers.jsonl");
    }
    if (stopped()) return f;
    // The repertoires: each one's positions known, its answers' days.
    {
        std::error_code ec;
        for (fs::directory_iterator it(profile / "repertoires", ec), end; !ec && it != end; it.increment(ec)) {
            if (it->path().extension() != ".pgn") continue;
            for (const auto& [key, m] : readTrainingFile(it->path()).memories)
                if (knownCard(m.card)) ++f.repertoire;
            lines(reviewsFileOf(it->path()));
            if (stopped()) return f;
        }
    }
    // The games guessed.
    for (const auto& g : readGuessRecords(profile / "guess")) {
        if (g.max > 0 && g.percent() >= GUESSED_PERCENT) ++f.guessed;
        day(g.at);
    }
    if (stopped()) return f;
    // The courses: the games with every question answered; the answers' days, the cards' last reviews.
    {
        CourseShelf shelf(profile / "courses");
        for (const auto& [key, p] : shelf.all()) {
            if (p.done()) ++f.courses;
            for (const auto& [ply, a] : p.answers) day(a.at);
            for (const auto& [ply, c] : p.cards) day(c.card.last);
        }
    }
    if (stopped()) return f;
    // Calculation: the exercises solved, each once.
    {
        std::unordered_set<std::string> solved;
        for (const auto& r : readCalcResults(profile / "calculation")) {
            if (r.solved) solved.insert(r.id.empty() ? r.fen : r.id);
            day(r.at);
        }
        f.solved = static_cast<int>(solved.size());
    }
    // The positions played with a goal (#208), the training's games against an engine.
    for (const auto& g : readPlayedGames(profile / "play"))
        if (g.goal.goal != PlayGoal::None) day(g.at);
    // Board vision keeps its records alone, no time: its file's last change.
    day(fileSeconds(profile / "vision.json"));

    std::sort(days.begin(), days.end());
    days.erase(std::unique(days.begin(), days.end()), days.end());
    f.days = std::move(days);
    return f;
}

int achievementValue(const AchievementFigures& f, Achievement id) {
    switch (id) {
        case Achievement::Series:
            return f.series;
        case Achievement::Rating:
            return f.rating.value_or(0);
        case Achievement::Woodpecker:
            return f.cycles;
        case Achievement::Endgames:
            return f.endgames;
        case Achievement::Mistakes:
            return f.mistakes;
        case Achievement::Repertoire:
            return f.repertoire;
        case Achievement::Reviewed:
            return f.reviewed;
        case Achievement::Guesser:
            return f.guessed;
        case Achievement::Courses:
            return f.courses;
        case Achievement::Calculation:
            return f.solved;
        case Achievement::Regularity:
            return f.streaks.best;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// What the profile keeps

int AchievementState::level(Achievement id) const {
    const std::string_view key = achievementInfo(id).key;
    int out                    = 0;
    for (const auto& e : earned)
        if (e.key == key) out = std::max(out, e.level);
    return out;
}

const EarnedLevel* AchievementState::find(Achievement id, int level) const {
    const std::string_view key = achievementInfo(id).key;
    for (const auto& e : earned)
        if (e.key == key && e.level == level) return &e;
    return nullptr;
}

AchievementState readAchievementState(const fs::path& profile) {
    AchievementState out;
    const auto file = profile / "achievements.json";
    const auto j    = readProfileJson(file);
    if (!j) return out;
    ProfileEntries entries(file);
    entries.entry("counted", [&] { out.counted = j->value("counted", false); });
    entries.entry("hidden", [&] { out.hidden = j->value("hidden", false); });
    if (const auto it = j->find("earned"); it != j->end() && it->is_array()) {
        for (std::size_t i = 0; i < it->size(); ++i) {
            entries.entry("earned " + std::to_string(i + 1), [&] {
                const auto& e = (*it)[i];
                EarnedLevel level;
                level.key   = e.at("key").get<std::string>();
                level.level = e.at("level").get<int>();
                level.at    = e.at("at").get<int64_t>();
                level.back  = e.value("back", false);
                level.shown = e.value("shown", false);
                if (level.level < 1 || level.level > LEVELS) throw std::out_of_range("level");
                out.earned.push_back(std::move(level));
            });
        }
    }
    entries.entry("days", [&] {
        auto days = j->value("days", std::vector<int>{});
        std::sort(days.begin(), days.end());
        days.erase(std::unique(days.begin(), days.end()), days.end());
        out.days = std::move(days);
    });
    entries.sayUnread();
    return out;
}

bool writeAchievementState(const fs::path& profile, const AchievementState& state) {
    nlohmann::json earned = nlohmann::json::array();
    for (const auto& e : state.earned) {
        nlohmann::json line = {{"key", e.key}, {"level", e.level}, {"at", e.at}};
        if (e.back) line["back"] = true;
        if (e.shown) line["shown"] = true;
        earned.push_back(std::move(line));
    }
    return writeJson(profile / "achievements.json", {{"version", 1},
                                                     {"counted", state.counted},
                                                     {"hidden", state.hidden},
                                                     {"earned", std::move(earned)},
                                                     {"days", state.days}});
}

bool settleDays(AchievementState& state, AchievementFigures& figures, int today) {
    std::vector<int> all;
    all.reserve(state.days.size() + figures.days.size());
    std::merge(state.days.begin(), state.days.end(), figures.days.begin(), figures.days.end(), std::back_inserter(all));
    all.erase(std::unique(all.begin(), all.end()), all.end());
    const bool changed = all != state.days;
    state.days         = std::move(all);
    figures.streaks    = dayStreaks(state.days, today);
    return changed;
}

std::vector<EarnedLevel> earnLevels(AchievementState& state, const AchievementFigures& figures, int64_t now) {
    std::vector<EarnedLevel> added;
    const bool first = !state.counted;
    for (const auto& info : CATALOGUE) {
        const int reached = levelOf(info.id, achievementValue(figures, info.id));
        for (int level = 1; level <= reached; ++level) {
            if (state.find(info.id, level)) continue;
            EarnedLevel e{info.key, level, now, first, first};
            state.earned.push_back(e);
            added.push_back(std::move(e));
        }
    }
    state.counted = true;
    return added;
}

std::optional<EarnedLevel> newToday(const AchievementState& state, int64_t now) {
    const int today         = trainingDayNumber(now);
    const EarnedLevel* best = nullptr;
    for (const auto& e : state.earned)
        if (onHomeToday(e, today) && (!best || !laterThan(*best, e))) best = &e;
    if (!best) return std::nullopt;
    return *best;
}

std::size_t newTodayCount(const AchievementState& state, int64_t now) {
    const int today = trainingDayNumber(now);
    return static_cast<std::size_t>(
        std::count_if(state.earned.begin(), state.earned.end(), [&](const auto& e) { return onHomeToday(e, today); }));
}

bool markShown(AchievementState& state, int64_t now) {
    const int today = trainingDayNumber(now);
    bool any        = false;
    for (auto& e : state.earned)
        if (onHomeToday(e, today)) {
            e.shown = true;
            any     = true;
        }
    return any;
}

LevelCounts levelCounts(const AchievementState& state) {
    LevelCounts out;
    std::set<std::pair<std::string, int>> seen;  // a level counted once, whatever the file holds
    for (const auto& e : state.earned) {
        if (!achievementOf(e.key) || !seen.emplace(e.key, e.level).second) continue;
        (e.level == 1 ? out.bronze : e.level == 2 ? out.silver : out.gold) += 1;
    }
    return out;
}

const EarnedLevel* lastEarned(const AchievementState& state) {
    const EarnedLevel* out = nullptr;
    for (const auto& e : state.earned)
        if (!e.back && achievementOf(e.key) && (!out || !laterThan(*out, e))) out = &e;
    return out;
}

double levelShare(Achievement id, int value) { return shareFrom(id, value, levelOf(id, value)); }

std::optional<Nearest> nearestLevel(const AchievementFigures& figures, const AchievementState& state) {
    std::optional<Nearest> out;
    double best = 0;
    for (const auto& info : CATALOGUE) {
        const int value = achievementValue(figures, info.id);
        const int level = standing(info.id, value, state.level(info.id));
        if (level >= LEVELS) continue;
        const double share = shareFrom(info.id, value, level);
        if (share <= best) continue;
        best = share;
        out  = Nearest{info.id, level + 1, value, info.thresholds[static_cast<std::size_t>(level)]};
    }
    return out;
}

// ---------------------------------------------------------------------------
// What is said

std::string levelGoal(Achievement id, int t) {
    const auto n = static_cast<uint64_t>(std::max(0, t));
    switch (id) {
        case Achievement::Series:
            return trn("a series of {}", "a series of {}", n, ui::exactCount(n));
        case Achievement::Rating:
            return ui::exactCount(n);
        case Achievement::Woodpecker:
            return trn("{} cycle", "{} cycles", n, ui::exactCount(n));
        case Achievement::Endgames:
            return trn("{} without a fault", "{} without a fault", n, ui::exactCount(n));
        case Achievement::Mistakes:
            return trn("{} exercise known", "{} exercises known", n, ui::exactCount(n));
        case Achievement::Repertoire:
            return trn("{} position known", "{} positions known", n, ui::exactCount(n));
        case Achievement::Reviewed:
            return trn("{} game reviewed", "{} games reviewed", n, ui::exactCount(n));
        case Achievement::Guesser:
            return trn("{} game at 70 %", "{} games at 70 %", n, ui::exactCount(n));
        case Achievement::Courses:
            return trn("{} game finished", "{} games finished", n, ui::exactCount(n));
        case Achievement::Calculation:
            return trn("{} exercise solved", "{} exercises solved", n, ui::exactCount(n));
        case Achievement::Regularity:
            return trn("{} day in a row", "{} days in a row", n, ui::exactCount(n));
    }
    return ui::exactCount(n);
}

std::string earnedText(const EarnedLevel& level) {
    const auto id = achievementOf(level.key);
    if (!id) return level.key;
    const auto& info = achievementInfo(*id);
    return trf("{} · {} ({})", TR(info.name), TR(levelName(level.level)),
               levelGoal(*id, info.thresholds[static_cast<std::size_t>(level.level - 1)]));
}

std::string newAchievementText(const EarnedLevel& level) {
    const auto id = achievementOf(level.key);
    if (!id) return level.key;
    const auto& info = achievementInfo(*id);
    return trf("New achievement: {}, {} ({})", TR(info.name), TR(levelName(level.level)),
               levelGoal(*id, info.thresholds[static_cast<std::size_t>(level.level - 1)]));
}

std::string standingText(Achievement id, const AchievementFigures& f, int earned_level) {
    const int v = achievementValue(f, id);
    std::string out;
    switch (id) {
        case Achievement::Series:
            if (v > 0) out = trf("best series {}", ui::exactCount(static_cast<uint64_t>(v)));
            break;
        case Achievement::Rating:
            if (f.rating) out = ui::exactCount(static_cast<uint64_t>(std::max(0, *f.rating)));
            break;
        case Achievement::Woodpecker:
            if (v > 0) out = trn("{} cycle", "{} cycles", static_cast<uint64_t>(v), v);
            if (f.cycle_going > 0) out += (out.empty() ? "" : " · ") + trf("cycle {} under way", f.cycle_going);
            break;
        case Achievement::Endgames:
            if (v > 0) out = trf("{} of {}", v, f.endgames_of);
            break;
        case Achievement::Regularity:
            if (f.streaks.best > 0) {
                const auto best = static_cast<uint64_t>(f.streaks.best);
                out             = f.streaks.now == f.streaks.best ? trn("{} day", "{} days", best, best)
                                                                  : trn("best {} day", "best {} days", best, best);
                if (f.streaks.now > 0 && f.streaks.now != f.streaks.best) out += " · " + trf("{} now", f.streaks.now);
            }
            break;
        default:
            if (v > 0) out = ui::exactCount(static_cast<uint64_t>(v));
            break;
    }
    if (out.empty()) return TR("not yet");
    // How far the next level is, once it is near: three quarters of its threshold. Not for the rating, whose points
    // are no count of things done.
    const int level = standing(id, v, earned_level);
    if (id != Achievement::Rating && level < LEVELS) {
        const int t = achievementInfo(id).thresholds[static_cast<std::size_t>(level)];
        if (v < t && v * 4 >= t * 3) out += " · " + trf("{} more for {}", t - v, TR(levelName(level + 1)));
    }
    return out;
}

}  // namespace fcg
