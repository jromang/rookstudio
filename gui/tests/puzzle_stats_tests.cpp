#include <doctest/doctest.hpp>

#include <map>
#include <string>
#include <vector>

#include "puzzle_stats.hpp"
#include "puzzles.hpp"

using namespace fcg;

namespace {

constexpr int64_t DAY = 24 * 3600;

PuzzleResult answer(std::string id, int64_t at, bool win, int rating, std::vector<std::string> themes,
                    std::vector<std::string> openings = {}) {
    PuzzleResult r;
    r.id       = std::move(id);
    r.at       = at;
    r.win      = win;
    r.rating   = rating;
    r.themes   = std::move(themes);
    r.openings = std::move(openings);
    return r;
}

}  // namespace

TEST_CASE("puzzle stats: a performance as for a tournament, none under five puzzles, bounded all right or all wrong") {
    CHECK_FALSE(puzzlePerformance({1500, 1500, 1500, 1500}, 2));
    const std::vector<int> ten(10, 1500);
    CHECK(puzzlePerformance(ten, 5) == 1500);
    // 8 of 10 against 1500: an expectation of 0.8, 400·log10(4) over.
    CHECK(puzzlePerformance(ten, 8) == 1741);
    CHECK(puzzlePerformance(ten, 2) == 1259);
    // Harder puzzles, the same share: a higher performance.
    CHECK(*puzzlePerformance(std::vector<int>(10, 1800), 8) == 2041);
    const std::vector<int> mixed{1200, 1400, 1600, 1800, 2000};
    CHECK(puzzlePerformance(mixed, 0) == 800);
    CHECK(puzzlePerformance(mixed, 5) == 2400);
    CHECK(puzzlePerformance(mixed, 6) == std::nullopt);
}

TEST_CASE("puzzle stats: the period's puzzles, the review left out, by theme and opening family, the history") {
    const int64_t today = 1'800'000'000;
    std::vector<PuzzleResult> results;
    results.push_back(answer("old", today - 40 * DAY, true, 1500, {"fork"}, {"French_Defense"}));
    results.push_back(
        answer("a", today - 3 * DAY, true, 1600, {"fork", "short"}, {"French_Defense", "French_Defense_Winawer"}));
    results.push_back(answer("b", today - 2 * DAY, false, 1700, {"pin"}));  // written before results kept openings
    auto review   = answer("b", today - DAY, true, 1700, {"pin"});
    review.review = true;  // asked again by the day's review: left out
    results.push_back(review);
    results.push_back(answer("c", today + 600, false, 1650, {"fork", "endgame"}, {"Italian_Game"}));
    results.push_back(answer("d", today + 900, true, 1550, {"mateIn2"}));  // after move 20: no opening

    const std::map<std::string, std::vector<std::string>> known{{"b", {"Italian_Game", "Italian_Game_Two_Knights"}}};
    const PastOpenings past = [&](const std::string& id) -> const std::vector<std::string>* {
        const auto it = known.find(id);
        return it == known.end() ? nullptr : &it->second;
    };
    const auto week = puzzleStats(results, statsPeriodStart(StatsPeriod::Week, today), past);
    CHECK(week.played == 4);
    CHECK(week.won == 2);
    CHECK(week.rate() == 50);
    CHECK_FALSE(week.performance);  // four puzzles
    CHECK(week.last == today + 900);
    CHECK(week.history == std::vector<std::size_t>{5, 4, 2, 1});
    REQUIRE(week.themes.size() == 5);
    CHECK(week.themes[0].key == "fork");  // the most tried first
    CHECK(week.themes[0].tried == 2);
    CHECK(week.themes[0].won == 1);
    CHECK(week.themes[0].averageRating() == 1625);
    REQUIRE(week.openings.size() == 2);
    CHECK(week.openings[0].key == "Italian_Game");  // two puzzles: c's, and b's found in the past openings
    CHECK(week.openings[0].tried == 2);
    CHECK(week.openings[1].key == "French_Defense");
    CHECK(week.without_opening == 1);

    const auto today_only = puzzleStats(results, statsPeriodStart(StatsPeriod::Today, today), past);
    CHECK(today_only.played == 2);
    CHECK(today_only.history == std::vector<std::size_t>{5, 4});
    const auto all = puzzleStats(results, 0);
    CHECK(all.played == 5);
    CHECK(all.without_opening == 2);  // b without the past openings
    const auto none = puzzleStats(results, today + DAY);
    CHECK(none.played == 0);
    CHECK(none.history.empty());
    CHECK(none.last == today + 900);  // when the last one was, for the empty period's line
}

TEST_CASE("puzzle stats: the rating's curve over the period, offline puzzles only, and its change") {
    const int64_t today = 1'800'000'000;
    std::vector<PuzzleResult> results;
    auto r1          = answer("a", today + 10, true, 1500, {"fork"});
    r1.before        = 1700;
    r1.after         = 1708;
    auto r2          = answer("b", today + 20, false, 1600, {"fork"});
    r2.online        = true;  // its result goes to Lichess's rating
    auto r3          = answer("c", today + 30, false, 1600, {"pin"});
    r3.before        = 1708;
    r3.after         = 1699;
    results          = {r1, r2, r3};
    const auto stats = puzzleStats(results, today);
    REQUIRE(stats.rating_curve.size() == 2);
    CHECK(stats.rating_curve.front() == std::pair<int64_t, double>{today + 10, 1708});
    CHECK(stats.rating_curve.back() == std::pair<int64_t, double>{today + 30, 1699});
    CHECK(stats.rating_change == doctest::Approx(-1));
    CHECK(puzzleStats({r2}, today).rating_curve.empty());
}

TEST_CASE("puzzle stats: the two lists, ranked themes with five puzzles or more, under and over the rating") {
    const auto line = [](std::string key, int tried, int performance) {
        StatsLine l;
        l.key         = std::move(key);
        l.tried       = tried;
        l.performance = performance;
        return l;
    };
    std::vector<StatsLine> lines{line("fork", 30, 1900),
                                 line("pin", 20, 1600),
                                 line("short", 40, 1500),
                                 line("mateIn2", 9, 2000),
                                 line("skewer", 4, 1400),
                                 line("deflection", 8, 1700),
                                 line("endgame", 12, 1750),
                                 line("sacrifice", 6, 1800),
                                 line("rookEndgame", 7, 1550),
                                 line("mateIn1", 5, 1950),
                                 line("discoveredAttack", 9, 1650),
                                 line("crushing", 50, 2100),
                                 line("hangingPiece", 10, 1850),
                                 line("attraction", 5, 1720)};
    const auto ranked = rankLines(lines, 1742, true);
    std::vector<std::string> work, strong;
    for (const auto& l : ranked.work) work.push_back(l.key);
    for (const auto& l : ranked.strong) strong.push_back(l.key);
    // "short" and "crushing" are not ranked, "skewer" has too few puzzles; five each at most.
    CHECK(work == std::vector<std::string>{"rookEndgame", "pin", "discoveredAttack", "deflection", "attraction"});
    CHECK(strong == std::vector<std::string>{"mateIn2", "mateIn1", "fork", "hangingPiece", "sacrifice"});
    // Openings are not themes: none left out by name.
    CHECK(rankLines({line("short", 6, 1500)}, 1742, false).work.size() == 1);
    CHECK(rankedTheme("fork"));
    CHECK(rankedTheme("endgame"));
    CHECK_FALSE(rankedTheme("oneMove"));
    CHECK_FALSE(rankedTheme("master"));
}

TEST_CASE("puzzle stats: periods kept by their keys, each starting so many training days back") {
    for (const auto p : STATS_PERIODS) CHECK(statsPeriodOf(statsPeriodKey(p)) == p);
    CHECK_FALSE(statsPeriodOf("365"));
    const int64_t today = 1'800'000'000;
    CHECK(statsPeriodStart(StatsPeriod::Today, today) == today);
    CHECK(statsPeriodStart(StatsPeriod::Week, today) == today - 6 * DAY);
    CHECK(statsPeriodStart(StatsPeriod::Month, today) == today - 29 * DAY);
    CHECK(statsPeriodStart(StatsPeriod::All, today) == 0);
}

TEST_CASE("puzzle stats: a puzzle solved after a hint is tried, not right at the first try, as the rating counts it") {
    const int64_t today = 1'800'000'000;
    std::vector<PuzzleResult> results;
    results.push_back(answer("a", today + 60, true, 1600, {"fork"}));
    auto hinted  = answer("b", today + 120, true, 1600, {"fork"});
    hinted.hints = 2;  // the moment and the idea: solved, but hard (#209)
    results.push_back(hinted);
    const auto day = puzzleStats(results, today, {});
    CHECK(day.played == 2);
    CHECK(day.won == 1);
    REQUIRE(day.themes.size() == 1);
    CHECK(day.themes[0].tried == 2);
    CHECK(day.themes[0].won == 1);
}
