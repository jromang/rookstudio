// The achievements (#213): each figure counted from records the test writes with the training's own writers, the
// levels and their thresholds, the first count given without an announcement, Home's line once and gone after a click
// or the next day, hidden and shown again, achievements.json read back, the training days in a row across a missing
// day; and the module without App, its count in the background, on a large profile too.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <tour/util.hpp>

#include "achievements.hpp"
#include "achievements_page.hpp"
#include "app_context.hpp"
#include "calculation.hpp"
#include "collections.hpp"
#include "courses.hpp"
#include "databases.hpp"
#include "endgames.hpp"
#include "engine_play.hpp"
#include "focus_words.hpp"
#include "jobs.hpp"
#include "mistakes.hpp"
#include "puzzle_race.hpp"
#include "puzzles.hpp"
#include "test_support.hpp"
#include "training.hpp"
#include "vision.hpp"
#include "woodpecker.hpp"

using namespace fcg;
using namespace fcg::test;
namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {

// The local time `days` days from today (negative: before), at `hour`:`minute`: the training day ends at 4 a.m., so a
// test says the hour it means.
int64_t localAt(int days, int hour, int minute = 0) {
    std::tm t = localTime(std::time(nullptr));
    t.tm_mday += days;
    t.tm_hour  = hour;
    t.tm_min   = minute;
    t.tm_sec   = 0;
    t.tm_isdst = -1;
    return static_cast<int64_t>(std::mktime(&t));
}

study::fsrs::Card card(study::fsrs::State state, int64_t last) {
    study::fsrs::Card c;
    c.state     = state;
    c.last      = last;
    c.reps      = 1;
    c.stability = 3;
    c.due       = last + 3 * study::fsrs::DAY;
    return c;
}

PuzzleResult puzzle(int64_t at, bool win, int hints = 0, bool online = false, bool review = false) {
    static int n = 0;
    PuzzleResult r;
    r.id     = "p" + std::to_string(++n);
    r.at     = at;
    r.win    = win;
    r.hints  = hints;
    r.online = online;
    r.review = review;
    r.rating = 1500;
    return r;
}

// Positions of their own, each with its key, its best move and the move played: a mistake's exercise that reads back.
std::vector<MistakeExercise> mistakeExercises(std::size_t n, uint64_t seed) {
    std::mt19937_64 rng(seed);
    std::vector<MistakeExercise> out;
    std::set<uint64_t> seen;
    while (out.size() < n) {
        chess::Board board;
        std::vector<std::string> moves;
        for (int ply = 0; ply < 8; ++ply) {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (legal.empty()) break;
            const auto m = legal[static_cast<int>(rng() % static_cast<uint64_t>(legal.size()))];
            moves.push_back(chess::uci::moveToUci(m));
            board.makeMove(m);
        }
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (legal.size() < 2 || !seen.insert(board.hash()).second) continue;
        MistakeExercise e;
        e.key       = board.hash();
        e.start_fen = chess::constants::STARTPOS;
        e.moves     = moves;
        e.best      = chess::uci::moveToUci(legal[0]);
        e.played    = chess::uci::moveToUci(legal[1]);
        e.game_key  = "g" + std::to_string(out.size());
        out.push_back(std::move(e));
    }
    return out;
}

void writeText(const fs::path& file, const std::string& text) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << text;
}

// Lines of a record appended at once, without the disk synced after each one as the training's writers do: a test of
// thousands of lines.
void appendLines(const fs::path& file, const std::vector<nlohmann::json>& lines) {
    fs::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary | std::ios::app);
    for (const auto& line : lines) out << line.dump() << '\n';
}

// A puzzle's result as puzzles/results.jsonl keeps it (the fields the figures read).
nlohmann::json puzzleLine(const PuzzleResult& r) {
    return {{"id", r.id},         {"at", r.at},         {"win", r.win},    {"rating", r.rating},
            {"online", r.online}, {"review", r.review}, {"hints", r.hints}};
}

void appendPuzzles(const fs::path& profile, int n, int64_t at, bool win = true) {
    std::vector<nlohmann::json> lines;
    for (int i = 0; i < n; ++i) lines.push_back(puzzleLine(puzzle(at, win)));
    appendLines(profile / "puzzles" / "results.jsonl", lines);
}

// The clock, the pages in sight, what the module asked: a fake of the program, without App.
class FakeApp final : public AchievementsContext {
   public:
    explicit FakeApp(const fs::path& profile) : profile_(profile), shelf_(jobs_, profile) {}

    int frame() const override { return 0; }
    double seconds() const override { return 100; }
    bool shortcutPressed(int) const override { return false; }
    bool scripted() const override { return false; }
    fs::path profileDir() const override { return profile_; }
    DatabaseShelf& shelf() override { return shelf_; }
    void toast(const std::string&) override {}
    JobGroup& jobs() override { return jobs_; }
    int64_t now() const override { return clock; }
    const TrainingSettings& trainingSettings() override { return settings_; }
    void setTrainingSettings(const TrainingSettings& s) override { settings_ = s; }
    void showTrainingPage(TrainingPart p) override {
        part     = p;
        training = true;
        home     = false;
    }
    bool trainingShown() const override { return training; }
    void setEnterStartsPuzzles(bool) override {}
    void reviewOnly(ReviewKind) override {}
    bool reviewRunning() const override { return false; }
    bool nextReview() override { return false; }
    void stopReview() override {}
    void drawReviewNext(bool) override {}
    bool liveGameOn() const override { return live; }
    void showHomePage() override {
        home     = true;
        training = false;
    }
    bool homePageShown() const override { return home; }

    int64_t clock = localAt(0, 12);
    bool live = false, training = false, home = false;
    std::optional<TrainingPart> part;

   private:
    fs::path profile_;
    JobGroup jobs_;
    DatabaseShelf shelf_;
    TrainingSettings settings_;
};

// The module's count, waited for: poll() until a count started at the last call has ended and been taken.
void counted(AchievementsPage& page) {
    page.poll();  // a count asked for starts
    REQUIRE(waitUntil([&] {
        page.poll();
        return !page.counting() && page.figures().has_value();
    }));
}

}  // namespace

TEST_CASE("achievements: the eleven, their thresholds and the levels they give") {
    const auto& all = achievementCatalogue();
    CHECK(all.size() == 11);
    std::set<std::string> keys;
    for (std::size_t i = 0; i < all.size(); ++i) {
        CHECK(static_cast<std::size_t>(all[i].id) == i);
        CHECK(keys.insert(all[i].key).second);
        CHECK(achievementOf(all[i].key) == all[i].id);
        CHECK(all[i].thresholds[0] < all[i].thresholds[1]);
        CHECK(all[i].thresholds[1] < all[i].thresholds[2]);
    }
    CHECK_FALSE(achievementOf("nothing").has_value());
    // The mockup's thresholds.
    const auto t = [](Achievement id) { return achievementInfo(id).thresholds; };
    CHECK(t(Achievement::Series) == std::array{10, 25, 50});
    CHECK(t(Achievement::Rating) == std::array{1600, 1900, 2200});
    CHECK(t(Achievement::Woodpecker) == std::array{1, 3, 7});
    CHECK(t(Achievement::Endgames) == std::array{6, 12, 18});
    CHECK(t(Achievement::Mistakes) == std::array{25, 100, 250});
    CHECK(t(Achievement::Repertoire) == std::array{50, 200, 500});
    CHECK(t(Achievement::Reviewed) == std::array{10, 50, 200});
    CHECK(t(Achievement::Guesser) == std::array{1, 5, 20});
    CHECK(t(Achievement::Courses) == std::array{1, 5, 20});
    CHECK(t(Achievement::Calculation) == std::array{10, 50, 200});
    CHECK(t(Achievement::Regularity) == std::array{7, 30, 100});
    // A threshold reached is its level; one less is not.
    CHECK(levelOf(Achievement::Series, 0) == 0);
    CHECK(levelOf(Achievement::Series, 9) == 0);
    CHECK(levelOf(Achievement::Series, 10) == 1);
    CHECK(levelOf(Achievement::Series, 24) == 1);
    CHECK(levelOf(Achievement::Series, 25) == 2);
    CHECK(levelOf(Achievement::Series, 50) == 3);
    CHECK(levelOf(Achievement::Series, 500) == 3);
    CHECK(levelOf(Achievement::Rating, 1642) == 1);
    CHECK(std::string(levelName(1)) == "bronze");
    CHECK(std::string(levelName(2)) == "silver");
    CHECK(std::string(levelName(3)) == "gold");
    // The way to the next level: from the level reached; the rating's from 1500, where it starts.
    CHECK(levelShare(Achievement::Series, 19) == doctest::Approx(0.6));
    CHECK(levelShare(Achievement::Reviewed, 48) == doctest::Approx(0.95));
    CHECK(levelShare(Achievement::Rating, 1642) == doctest::Approx(42.0 / 300.0));
    CHECK(levelShare(Achievement::Rating, 1400) == doctest::Approx(0.0));
    CHECK(levelShare(Achievement::Rating, 1550) == doctest::Approx(0.5));
    CHECK(levelShare(Achievement::Calculation, 0) == doctest::Approx(0.0));
    CHECK(levelShare(Achievement::Woodpecker, 7) == doctest::Approx(1.0));
}

TEST_CASE("achievements: the training days and the days in a row, across a missing day") {
    // The day's review's day: from 4 a.m. to 4 a.m.
    const int today = trainingDayNumber(localAt(0, 12));
    CHECK(trainingDayNumber(localAt(0, 4)) == today);
    CHECK(trainingDayNumber(localAt(0, 23, 59)) == today);
    CHECK(trainingDayNumber(localAt(1, 3, 59)) == today);
    CHECK(trainingDayNumber(localAt(0, 3, 59)) == today - 1);
    CHECK(trainingDayNumber(localAt(1, 12)) == today + 1);
    CHECK(trainingDayNumber(localAt(-30, 12)) == today - 30);
    CHECK(trainingDayNumber(localAt(-400, 12)) == today - 400);

    // Three days, a day missed, two days up to today.
    std::vector<int> days = {today - 5, today - 4, today - 3, today - 1, today};
    auto s                = dayStreaks(days, today);
    CHECK(s.best == 3);
    CHECK(s.now == 2);
    // Today not trained yet: the run up to yesterday still counts, it may go on.
    days = {today - 3, today - 2, today - 1};
    s    = dayStreaks(days, today);
    CHECK(s.best == 3);
    CHECK(s.now == 3);
    // The day before yesterday last: the run is over.
    days = {today - 4, today - 3, today - 2};
    s    = dayStreaks(days, today);
    CHECK(s.best == 3);
    CHECK(s.now == 0);
    // A day twice, and a day after today, change nothing.
    days = {today - 1, today - 1, today, today + 1, today + 2};
    s    = dayStreaks(days, today);
    CHECK(s.best == 2);
    CHECK(s.now == 2);
    CHECK(dayStreaks({}, today).best == 0);
    CHECK(dayStreaks({}, today).now == 0);
}

TEST_CASE("achievements: the series of puzzles right at the first try") {
    const auto at = localAt(0, 12);
    std::vector<PuzzleResult> results;
    for (int i = 0; i < 4; ++i) results.push_back(puzzle(at, true));
    results.push_back(puzzle(at, false));  // missed: the run ends
    for (int i = 0; i < 6; ++i) results.push_back(puzzle(at, true));
    results.push_back(puzzle(at, false, 0, true));         // online: passed over
    results.push_back(puzzle(at, false, 0, false, true));  // the day's review: passed over
    results.push_back(puzzle(at, true));                   // the run goes on: 7
    results.push_back(puzzle(at, true, 2));                // solved after a hint: the run ends
    results.push_back(puzzle(at, true));
    CHECK(bestFirstTrySeries(results) == 7);
    CHECK(bestFirstTrySeries({}) == 0);
}

TEST_CASE("achievements: each figure counted from the records the training keeps") {
    ScratchDir dir("achievements_count");
    const auto profile = dir.path();
    const int today    = trainingDayNumber(localAt(0, 12));
    std::set<int> days;  // the days the records date

    // Puzzles: a series of 12 right at the first try, then a hint; the rating; a race, a card.
    {
        const auto folder = profile / "puzzles";
        appendPuzzles(profile, 12, localAt(-10, 12));
        appendPuzzleResult(folder, puzzle(localAt(-10, 13), true, 1));  // the training's own writer, once
        days.insert(today - 10);
        PuzzleRating rating;
        rating.glicko.rating = 1641.6;
        rating.games         = 13;
        REQUIRE(writePuzzleRating(folder, rating));
        RaceResult race;
        race.mode = "timed";
        race.at   = localAt(-9, 12);
        appendRaceResult(folder, race);
        days.insert(today - 9);
    }
    // Woodpecker: one set, a cycle finished, the second under way.
    {
        WoodpeckerSet set;
        set.id   = "set-1";
        set.name = "Forks";
        WoodpeckerCycle first;
        first.started  = localAt(-8, 12);
        first.finished = localAt(-8, 13);
        WoodpeckerCycle second;
        second.started = localAt(-7, 12);
        set.cycles     = {first, second};
        REQUIRE(writeWoodpeckerSet(profile / "puzzles" / "woodpecker", set));
        days.insert(today - 8);
        days.insert(today - 7);
        days.insert(trainingDayNumber(std::time(nullptr)));  // its file's last change: now, whatever the hour
    }
    // A collection: an exercise answered.
    {
        Collection c;
        c.id   = "mine";
        c.name = "Mine";
        Exercise e;
        e.fen  = chess::constants::STARTPOS;
        e.best = {"e2e4"};
        c.exercises.push_back(e);
        ExerciseResult r;
        r.tries = 1;
        r.last  = localAt(-6, 12);
        c.results.push_back(r);
        REQUIRE(writeCollection(profile / "puzzles" / "collections", c));
        days.insert(today - 6);
    }
    // Endgames: three of the catalogue without a fault, one with; one not of the catalogue.
    {
        EndgameRecord record;
        for (const char* id : {"queen", "rook", "lucena"}) {
            EndgameResult r;
            r.tries = r.done   = 1;
            r.clean            = true;
            r.last             = localAt(-5, 12);
            record.results[id] = r;
        }
        EndgameResult faulty;
        faulty.tries               = 2;
        faulty.last                = localAt(-5, 13);
        record.results["philidor"] = faulty;
        EndgameResult gone;
        gone.clean             = true;
        record.results["gone"] = gone;
        REQUIRE(writeEndgameRecord(profile / "endgames", record));
        days.insert(today - 5);
    }
    // The user's mistakes: 5 exercises, 3 known (Review), one relearning, one new; 4 games reviewed; an answer.
    {
        MistakeRecord record;
        auto exercises    = mistakeExercises(5, 1);
        exercises[0].card = card(study::fsrs::State::Review, localAt(-4, 12));
        exercises[1].card = card(study::fsrs::State::Review, localAt(-4, 12));
        exercises[2].card = card(study::fsrs::State::Review, localAt(-4, 12));
        exercises[3].card = card(study::fsrs::State::Relearning, localAt(-4, 12));
        for (auto& e : exercises) record.exercises.emplace(e.key, e);
        for (int g = 0; g < 4; ++g) record.games["game" + std::to_string(g)] = ScannedGame{"sig", {}};
        REQUIRE(writeMistakeRecord(profile / "mistakes", record));
        appendMistakeAnswer(profile / "mistakes", exercises[0].key, localAt(-4, 12), study::fsrs::Rating::Good, 3000,
                            exercises[0].best);
        days.insert(today - 4);
    }
    // Two repertoires: 3 positions known and a learning one, 2 known; an answer of each.
    {
        const auto folder = profile / "repertoires";
        for (const auto& [name, known] : {std::pair{"White", 3}, std::pair{"Black", 2}}) {
            const auto pgn = folder / (std::string(name) + ".pgn");
            writeText(pgn, "[Event \"" + std::string(name) + "\"]\n\n1. e4 e5 *\n");
            TrainingFile file;
            for (int i = 0; i < known; ++i)
                file.memories[static_cast<uint64_t>(100 + i)].card = card(study::fsrs::State::Review, localAt(-3, 12));
            file.memories[999].card = card(study::fsrs::State::Learning, localAt(-3, 12));
            REQUIRE(writeTrainingFile(pgn, file));
            appendReview(pgn, 100, localAt(-3, 12), study::fsrs::Rating::Good, 2000, "e4");
        }
        // A training file without its repertoire is no repertoire's.
        TrainingFile orphan;
        orphan.memories[1].card = card(study::fsrs::State::Review, localAt(-3, 12));
        REQUIRE(writeTrainingFile(folder / "Gone.pgn", orphan));
        days.insert(today - 3);
    }
    // Games guessed: 73 % and 70 % count, 69 % does not, one without points neither.
    {
        const auto folder = profile / "guess";
        for (const auto& [points, max] :
             {std::pair{73, 100}, std::pair{70, 100}, std::pair{69, 100}, std::pair{0, 0}}) {
            GuessRecord g;
            g.at     = localAt(-2, 12);
            g.points = points;
            g.max    = max;
            appendGuessRecord(folder, g);
        }
        days.insert(today - 2);
    }
    // Courses: a game with every question answered, one half way.
    {
        const auto folder = profile / "courses";
        CourseProgress done;
        done.key        = "done";
        done.pgn        = "1. e4 e5 *";
        done.questions  = 2;
        done.answers[1] = CourseAnswer{"e7e5", 2, 2, 0, localAt(-2, 13)};
        done.answers[3] = CourseAnswer{"g1f3", 2, 2, 0, localAt(-2, 14)};
        REQUIRE(writeCourseProgress(folder, done));
        CourseProgress half = done;
        half.key            = "half";
        half.questions      = 3;
        REQUIRE(writeCourseProgress(folder, half));
        writeText(folder / "choices.json", "{\"stops\": \"moments\"}");
    }
    // Calculation: an exercise solved twice, another solved, one missed.
    {
        const auto folder = profile / "calculation";
        for (const auto& [id, solved] :
             {std::pair{"a", true}, std::pair{"a", true}, std::pair{"b", true}, std::pair{"c", false}}) {
            CalcResult r;
            r.at     = localAt(-1, 12);
            r.id     = id;
            r.solved = solved;
            appendCalcResult(folder, r);
        }
        days.insert(today - 1);
    }
    // A game played with a goal counts as a day of training; one without, against an engine, does not.
    {
        PlayedGame with;
        with.at        = localAt(-12, 12);
        with.goal.goal = PlayGoal::Win;
        appendPlayedGame(profile / "play", with);
        PlayedGame without;
        without.at = localAt(-14, 12);
        appendPlayedGame(profile / "play", without);
        days.insert(today - 12);
    }

    const auto f = countAchievements(profile);
    CHECK(f.series == 12);
    REQUIRE(f.rating.has_value());
    CHECK(*f.rating == 1642);
    CHECK(f.cycles == 1);
    CHECK(f.cycle_going == 2);
    CHECK(f.endgames == 3);
    CHECK(f.endgames_of == 18);
    CHECK(f.mistakes == 3);
    CHECK(f.reviewed == 4);
    CHECK(f.repertoire == 5);
    CHECK(f.guessed == 2);
    CHECK(f.courses == 1);
    CHECK(f.solved == 2);
    CHECK(f.days == std::vector<int>(days.begin(), days.end()));
    // The values the thresholds are compared to.
    CHECK(achievementValue(f, Achievement::Series) == 12);
    CHECK(achievementValue(f, Achievement::Rating) == 1642);
    CHECK(achievementValue(f, Achievement::Calculation) == 2);

    // An empty profile: nothing, no rating, no day.
    ScratchDir empty("achievements_empty");
    const auto none = countAchievements(empty.path());
    CHECK(none.series == 0);
    CHECK_FALSE(none.rating.has_value());
    CHECK(none.days.empty());
    CHECK(none.endgames_of == 18);
}

TEST_CASE("achievements: the first count gives what is earned at once, without an announcement") {
    const auto now = localAt(0, 12);
    AchievementFigures f;
    f.series   = 19;
    f.endgames = 12;
    AchievementState state;
    const auto given = earnLevels(state, f, now);
    REQUIRE(given.size() == 3);  // the series' bronze; the endgames' bronze and silver
    CHECK(given[0] == EarnedLevel{"series", 1, now, true, true});
    CHECK(given[1] == EarnedLevel{"endgames", 1, now, true, true});
    CHECK(given[2] == EarnedLevel{"endgames", 2, now, true, true});
    CHECK(state.counted);
    CHECK(state.level(Achievement::Endgames) == 2);
    CHECK(state.level(Achievement::Calculation) == 0);
    // Nothing on Home, nothing as the last earned: they were earned before.
    CHECK_FALSE(newToday(state, now).has_value());
    CHECK(lastEarned(state) == nullptr);
    // Counted again with the same figures: nothing new.
    CHECK(earnLevels(state, f, now + 60).empty());
    // A level reached after the first count is new.
    f.series        = 25;
    const auto news = earnLevels(state, f, now + 120);
    REQUIRE(news.size() == 1);
    CHECK(news[0] == EarnedLevel{"series", 2, now + 120, false, false});
    REQUIRE(lastEarned(state) != nullptr);
    CHECK(*lastEarned(state) == news[0]);
    // A level earned stays when its figure falls back.
    f.series = 3;
    CHECK(earnLevels(state, f, now + 180).empty());
    CHECK(state.level(Achievement::Series) == 2);
    const auto counts = levelCounts(state);
    CHECK(counts.bronze == 2);
    CHECK(counts.silver == 2);
    CHECK(counts.gold == 0);
    CHECK(counts.total() == 4);
}

TEST_CASE("achievements: a level earned today shows once on Home, gone after a click or the next day") {
    const auto now = localAt(0, 12);
    AchievementState state;
    state.counted = true;
    AchievementFigures f;
    f.endgames = 12;
    (void)earnLevels(state, f, now - 3600);  // bronze and silver at once, an hour ago
    f.courses = 1;
    (void)earnLevels(state, f, now - 60);  // then the courses' bronze
    // The line says the latest; it stands for the three.
    auto line = newToday(state, now);
    REQUIRE(line.has_value());
    CHECK(line->key == "courses");
    CHECK(newTodayCount(state, now) == 3);
    CHECK(newAchievementText(*line) == "New achievement: Courses finished, bronze (1 game finished)");
    // Of one achievement at once, the higher level first.
    AchievementState two;
    two.counted = true;
    (void)earnLevels(two, AchievementFigures{.endgames = 12}, now);
    REQUIRE(newToday(two, now).has_value());
    CHECK(newToday(two, now)->level == 2);
    CHECK(newAchievementText(*newToday(two, now)) == "New achievement: Endgames mastered, silver (12 without a fault)");
    // Still there late in the evening, and after midnight until 4 a.m.: the same training day.
    CHECK(newToday(state, localAt(0, 23)).has_value());
    CHECK(newToday(state, localAt(1, 3, 30)).has_value());
    // The next day: gone, without a click.
    CHECK_FALSE(newToday(state, localAt(1, 4)).has_value());
    CHECK_FALSE(newToday(state, localAt(1, 12)).has_value());
    // A click: gone, all three; the next level earned today shows again.
    CHECK(markShown(state, now));
    CHECK_FALSE(newToday(state, now).has_value());
    CHECK_FALSE(markShown(state, now));
    f.courses = 5;
    (void)earnLevels(state, f, now + 60);
    REQUIRE(newToday(state, now + 120).has_value());
    CHECK(newToday(state, now + 120)->level == 2);
    CHECK(newTodayCount(state, now + 120) == 1);
}

TEST_CASE("achievements: achievements.json read back") {
    ScratchDir dir("achievements_json");
    AchievementState state;
    state.counted = true;
    state.hidden  = true;
    state.earned  = {EarnedLevel{"series", 1, 1000, true, true}, EarnedLevel{"series", 2, 2000, false, false},
                     EarnedLevel{"regularity", 1, 3000, false, true},
                     EarnedLevel{"of-a-later-version", 1, 4000, false, false}};
    state.days    = {20400, 20401, 20403};
    REQUIRE(writeAchievementState(dir.path(), state));
    CHECK(readAchievementState(dir.path()) == state);
    // Missing: not counted yet, shown.
    ScratchDir empty("achievements_json_empty");
    const auto none = readAchievementState(empty.path());
    CHECK_FALSE(none.counted);
    CHECK_FALSE(none.hidden);
    CHECK(none.earned.empty());
    // A level of another type is set aside, the others kept; the days sorted, each once.
    writeText(dir.path() / "achievements.json",
              R"({"version": 1, "counted": true, "hidden": false,
                  "earned": [{"key": "series", "level": "one", "at": 5}, {"key": "rating", "level": 1, "at": 6},
                             {"key": "rating", "level": 9, "at": 7}],
                  "days": [5, 3, 3, 4]})");
    const auto read = readAchievementState(dir.path());
    CHECK(read.counted);
    REQUIRE(read.earned.size() == 1);
    CHECK(read.earned[0] == EarnedLevel{"rating", 1, 6, false, false});
    CHECK(read.days == std::vector<int>{3, 4, 5});
    // A level of an achievement this version does not know is kept, and counted nowhere.
    CHECK(levelCounts(state).total() == 3);
}

TEST_CASE("achievements: the training days seen are kept, the runs counted from them all") {
    const int today = trainingDayNumber(localAt(0, 12));
    AchievementState state;
    state.days = {today - 9, today - 8, today - 7};
    AchievementFigures f;
    f.days = {today - 6, today - 5, today - 4, today - 3, today - 2, today - 1};
    CHECK(settleDays(state, f, today));
    CHECK(f.streaks.best == 9);
    CHECK(f.streaks.now == 9);
    CHECK(state.days.size() == 9);
    CHECK(achievementValue(f, Achievement::Regularity) == 9);
    // The days a record no longer dates (an endgame's last try overwritten) stay.
    AchievementFigures later;
    later.days = {today};
    CHECK(settleDays(state, later, today));
    CHECK(later.streaks.best == 10);
    CHECK_FALSE(settleDays(state, later, today));
}

TEST_CASE("achievements: where the user stands, in words") {
    AchievementFigures f;
    f.series      = 19;
    f.rating      = 1642;
    f.cycles      = 1;
    f.cycle_going = 2;
    f.endgames    = 12;
    f.endgames_of = 18;
    f.mistakes    = 31;
    f.repertoire  = 214;
    f.reviewed    = 48;
    f.guessed     = 3;
    f.courses     = 1;
    f.solved      = 0;
    f.streaks     = {9, 9};
    const auto at = [&](Achievement id) { return standingText(id, f, levelOf(id, achievementValue(f, id))); };
    CHECK(at(Achievement::Series) == "best series 19 · 6 more for silver");
    CHECK(at(Achievement::Rating) == "1,642");
    CHECK(at(Achievement::Woodpecker) == "1 cycle · cycle 2 under way");
    CHECK(at(Achievement::Endgames) == "12 of 18");
    CHECK(at(Achievement::Mistakes) == "31");
    CHECK(at(Achievement::Repertoire) == "214");
    CHECK(at(Achievement::Reviewed) == "48 · 2 more for silver");
    CHECK(at(Achievement::Guesser) == "3");
    CHECK(at(Achievement::Courses) == "1");
    CHECK(at(Achievement::Calculation) == "not yet");
    CHECK(at(Achievement::Regularity) == "9 days");
    // The run of today shorter than the best.
    f.streaks = {12, 3};
    CHECK(at(Achievement::Regularity) == "best 12 days · 3 now");
    f.streaks = {12, 0};
    CHECK(at(Achievement::Regularity) == "best 12 days");
    // A cycle under way before the first is finished; no rating yet.
    AchievementFigures fresh;
    fresh.cycle_going = 1;
    CHECK(standingText(Achievement::Woodpecker, fresh, 0) == "cycle 1 under way");
    CHECK(standingText(Achievement::Rating, fresh, 0) == "not yet");
    // At gold, nothing more to aim at.
    fresh.solved = 230;
    CHECK(standingText(Achievement::Calculation, fresh, 3) == "230");

    // The goals of the levels, as Home's line says them.
    CHECK(levelGoal(Achievement::Series, 25) == "a series of 25");
    CHECK(levelGoal(Achievement::Rating, 1900) == "1,900");
    CHECK(levelGoal(Achievement::Woodpecker, 1) == "1 cycle");
    CHECK(levelGoal(Achievement::Regularity, 30) == "30 days in a row");
    CHECK(earnedText(EarnedLevel{"endgames", 2, 0, false, false}) == "Endgames mastered · silver (12 without a fault)");

    // The nearest level: the reviewed games, two from silver, before the series (60 % of its way).
    AchievementState state;
    (void)earnLevels(state, f, 1000);
    f.streaks          = {9, 9};
    const auto closest = nearestLevel(f, state);
    REQUIRE(closest.has_value());
    CHECK(closest->id == Achievement::Reviewed);
    CHECK(closest->level == 2);
    CHECK(closest->value == 48);
    CHECK(closest->threshold == 50);
    f.reviewed = 10;
    CHECK(nearestLevel(f, state)->id == Achievement::Series);
    // Nothing done: no nearest.
    CHECK_FALSE(nearestLevel(AchievementFigures{}, AchievementState{}).has_value());
}

TEST_CASE("achievements: the module counts in the background, earns, says it once on Home, hides and shows") {
    ScratchDir dir("achievements_module");
    const auto profile = dir.path();
    FakeApp app(profile);
    // Before: a series of 10 right at the first try, two days ago.
    appendPuzzles(profile, 10, localAt(-2, 12));

    {
        AchievementsPage page(app);
        CHECK(page.part().place == TrainingPart::Achievements);
        CHECK(std::string(page.part().word) == "achievements");
        counted(page);
        // The first count: the bronze given at once, kept, no line on Home.
        REQUIRE(page.state() != nullptr);
        CHECK(page.state()->counted);
        CHECK(page.state()->level(Achievement::Series) == 1);
        CHECK(page.state()->earned[0].back);
        CHECK_FALSE(page.homeNews());
        CHECK(readAchievementState(profile).level(Achievement::Series) == 1);
        // Today, more puzzles: counted again when Home comes into sight, the silver earned and said there.
        appendPuzzles(profile, 15, app.clock - 600);
        page.poll();
        CHECK_FALSE(page.homeNews());  // not counted again while no page comes into sight
        app.showHomePage();
        counted(page);
        CHECK(page.figures()->series == 25);
        REQUIRE(page.homeNews());
        CHECK(page.state()->find(Achievement::Series, 2) != nullptr);
        CHECK_FALSE(page.state()->find(Achievement::Series, 2)->back);
        // Not during a live game on Lichess (R17); back after it.
        app.live = true;
        CHECK_FALSE(page.homeNews());
        app.live = false;
        CHECK(page.homeNews());
        // Hidden: neither on Home nor on the Today part; kept so; still counted.
        page.setHidden(true);
        CHECK_FALSE(page.homeNews());
        CHECK(readAchievementState(profile).hidden);
        appendPuzzles(profile, 25, app.clock - 300);
        app.showTrainingPage(TrainingPart::Today);  // another page come into sight: counted again
        counted(page);
        CHECK(page.figures()->series == 50);
        CHECK(page.state()->level(Achievement::Series) == 3);
        // Shown again: the line is there, the gold with it.
        page.setHidden(false);
        CHECK_FALSE(readAchievementState(profile).hidden);
        REQUIRE(page.homeNews());
        // A click: gone, the part shown.
        page.homeLineClicked();
        CHECK_FALSE(page.homeNews());
        CHECK(app.part == TrainingPart::Achievements);
        CHECK(readAchievementState(profile).find(Achievement::Series, 3)->shown);
    }
    {
        // Another launch, the next day: the levels read back, nothing on Home, the day kept.
        app.clock    = localAt(1, 12);
        app.training = app.home = false;
        AchievementsPage page(app);
        counted(page);
        CHECK(page.state()->level(Achievement::Series) == 3);
        CHECK_FALSE(page.homeNews());
        CHECK(page.figures()->streaks.best == 1);  // two days ago, then today: a day missed between
        const auto kept = readAchievementState(profile).days;
        CHECK(kept.size() == 2);
        // Ctrl+K: the part, and hiding them.
        std::vector<std::string> names;
        std::vector<std::function<void()>> runs;
        page.addCommands(
            [&](std::string name, std::string, std::function<void()> run) {
                names.push_back(std::move(name));
                runs.push_back(std::move(run));
            },
            "Training");
        REQUIRE(names.size() == 2);
        CHECK(names[0] == "Achievements");
        CHECK(names[1] == "Hide the achievements");
        runs[1]();
        CHECK(page.state()->hidden);
        CHECK(app.part == TrainingPart::Achievements);
        names.clear();
        runs.clear();
        page.addCommands(
            [&](std::string name, std::string, std::function<void()> run) {
                names.push_back(std::move(name));
                runs.push_back(std::move(run));
            },
            "Training");
        CHECK(names[1] == "Show the achievements");
        runs[1]();
        CHECK_FALSE(page.state()->hidden);
        // The focus words: the part hidden (not kept), Home's line as if earned today.
        FocusWords hidden("achievements-hidden");
        page.addFocusWords(hidden, "achievements-hidden");
        CHECK(hidden.applied());
        CHECK(page.state()->hidden);
        CHECK_FALSE(readAchievementState(profile).hidden);
        page.setHidden(false);
        FocusWords home("achievements-home");
        page.addFocusWords(home, "achievements-home");
        CHECK(home.applied());
        CHECK(app.home);
        CHECK(page.homeNews());
        page.homeLineClicked();
        CHECK_FALSE(page.homeNews());
    }
}

TEST_CASE("achievements: a large profile counted in the background") {
    ScratchDir dir("achievements_large");
    const auto profile = dir.path();
    // A year of training: 20,000 puzzles, 2,000 exercises of mistakes and 6,000 answers, three repertoires of 3,000
    // positions and 30,000 answers, 600 games guessed, 100 course games, 3,000 calculation exercises.
    std::mt19937 rng(7);
    std::vector<int64_t> mornings;  // 10 a.m. of each day of the year, the oldest first
    for (int d = -365; d <= 0; ++d) mornings.push_back(localAt(d, 10));
    const auto day_of = [&](int i, int per_day) {
        const auto d = std::min<std::size_t>(mornings.size() - 1, static_cast<std::size_t>(i / per_day));
        return mornings[d] + 60 * (i % per_day);
    };
    {
        std::vector<nlohmann::json> lines;
        for (int i = 0; i < 20000; ++i) lines.push_back(puzzleLine(puzzle(day_of(i, 55), rng() % 5 != 0)));
        appendLines(profile / "puzzles" / "results.jsonl", lines);
    }
    {
        MistakeRecord record;
        for (auto& e : mistakeExercises(2000, 3)) {
            e.card = card(rng() % 2 ? study::fsrs::State::Review : study::fsrs::State::Learning, day_of(0, 1));
            record.exercises.emplace(e.key, e);
        }
        for (int g = 0; g < 400; ++g) record.games["game" + std::to_string(g)] = ScannedGame{"sig", {}};
        REQUIRE(writeMistakeRecord(profile / "mistakes", record));
        std::vector<nlohmann::json> lines;
        for (int i = 0; i < 6000; ++i)
            lines.push_back({{"key", "0000000000000001"}, {"at", day_of(i, 17)}, {"rating", 3}, {"ms", 1000}});
        appendLines(profile / "mistakes" / "answers.jsonl", lines);
    }
    for (int r = 0; r < 3; ++r) {
        const auto pgn = profile / "repertoires" / ("R" + std::to_string(r) + ".pgn");
        writeText(pgn, "[Event \"R\"]\n\n1. e4 *\n");
        TrainingFile file;
        for (int i = 0; i < 3000; ++i)
            file.memories[static_cast<uint64_t>(i + 1)].card = card(study::fsrs::State::Review, day_of(i, 9));
        REQUIRE(writeTrainingFile(pgn, file));
        std::vector<nlohmann::json> lines;
        for (int i = 0; i < 10000; ++i)
            lines.push_back({{"key", "0000000000000001"}, {"at", day_of(i, 28)}, {"rating", 3}, {"ms", 900}});
        appendLines(reviewsFileOf(pgn), lines);
    }
    {
        std::vector<nlohmann::json> lines;
        for (int i = 0; i < 600; ++i)
            lines.push_back({{"at", day_of(i, 2)}, {"points", 60 + static_cast<int>(rng() % 30)}, {"max", 100}});
        appendLines(profile / "guess" / "games.jsonl", lines);
    }
    for (int i = 0; i < 100; ++i) {
        CourseProgress p;
        p.key        = "c" + std::to_string(i);
        p.pgn        = "1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 *";
        p.questions  = 2;
        p.answers[1] = CourseAnswer{"e7e5", 2, 2, 0, day_of(i, 1)};
        if (i % 2 == 0) p.answers[3] = CourseAnswer{"g1f3", 2, 2, 0, day_of(i, 1)};
        REQUIRE(writeCourseProgress(profile / "courses", p));
    }
    {
        std::vector<nlohmann::json> lines;
        for (int i = 0; i < 3000; ++i) {
            CalcResult r;
            r.at     = day_of(i, 9);
            r.id     = "x" + std::to_string(i % 1500);
            r.solved = i % 3 != 0;
            lines.push_back(calcResultJson(r));
        }
        appendLines(profile / "calculation" / "results.jsonl", lines);
    }

    const auto start   = std::chrono::steady_clock::now();
    const auto figures = countAchievements(profile);
    const auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    MESSAGE("a large profile counted in " << ms << " ms");
    CHECK(figures.repertoire == 9000);
    CHECK(figures.reviewed == 400);
    CHECK(figures.courses == 50);
    CHECK(figures.solved == 1000);  // an id whose number is a multiple of 3 is never solved
    CHECK(figures.days.size() >= 360);
    // The module counts it in the background: the frame that starts the count does not wait for it.
    FakeApp app(profile);
    AchievementsPage page(app);
    const auto frame = std::chrono::steady_clock::now();
    page.poll();
    const auto frame_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - frame).count();
    MESSAGE("the frame that starts the count took " << frame_ms << " ms");
    CHECK(page.counting());
    CHECK_FALSE(page.figures().has_value());
    counted(page);
    CHECK(page.figures()->repertoire == 9000);
}
