#include "puzzle_stats.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>

#include "puzzles.hpp"

namespace fcg {

const char* statsPeriodKey(StatsPeriod period) {
    switch (period) {
        case StatsPeriod::Today:
            return "today";
        case StatsPeriod::Week:
            return "7";
        case StatsPeriod::Month:
            return "30";
        case StatsPeriod::Quarter:
            return "90";
        case StatsPeriod::All:
            return "all";
    }
    return "30";
}

std::optional<StatsPeriod> statsPeriodOf(std::string_view key) {
    for (const auto p : STATS_PERIODS)
        if (key == statsPeriodKey(p)) return p;
    return std::nullopt;
}

int statsPeriodDays(StatsPeriod period) {
    switch (period) {
        case StatsPeriod::Today:
            return 1;
        case StatsPeriod::Week:
            return 7;
        case StatsPeriod::Month:
            return 30;
        case StatsPeriod::Quarter:
            return 90;
        case StatsPeriod::All:
            return 0;
    }
    return 30;
}

int64_t statsPeriodStart(StatsPeriod period, int64_t today_start) {
    const int days = statsPeriodDays(period);
    return days == 0 ? 0 : today_start - static_cast<int64_t>(days - 1) * 24 * 3600;
}

std::optional<int> puzzlePerformance(const std::vector<int>& ratings, int won) {
    if (static_cast<int>(ratings.size()) < STATS_RANKED || won < 0 || won > static_cast<int>(ratings.size()))
        return std::nullopt;
    const auto [lowest, highest] = std::minmax_element(ratings.begin(), ratings.end());
    double low = *lowest - 400.0, high = *highest + 400.0;
    if (won == 0) return static_cast<int>(std::lround(low));
    if (won == static_cast<int>(ratings.size())) return static_cast<int>(std::lround(high));
    // The expected score grows with the rating: the one that expects `won` lies between the two bounds.
    const auto expected = [&](double r) {
        double sum = 0;
        for (const int p : ratings) sum += 1.0 / (1.0 + std::pow(10.0, (p - r) / 400.0));
        return sum;
    };
    for (int i = 0; i < 60 && high - low > 0.01; ++i) {
        const double mid                   = (low + high) / 2;
        (expected(mid) < won ? low : high) = mid;
    }
    return static_cast<int>(std::lround((low + high) / 2));
}

int StatsLine::rate() const { return tried ? static_cast<int>(std::lround(100.0 * won / tried)) : 0; }

int StatsLine::averageRating() const { return tried ? static_cast<int>(std::lround(double(rating_sum) / tried)) : 0; }

int PuzzleStats::rate() const { return played ? static_cast<int>(std::lround(100.0 * won / played)) : 0; }

bool countsInStats(const PuzzleResult& result) { return !result.review; }

namespace {

// A line per key, with the ratings of its puzzles kept for its performance.
struct Gathered {
    StatsLine line;
    std::vector<int> ratings;
};

std::vector<StatsLine> finish(std::unordered_map<std::string, Gathered>& by_key) {
    std::vector<StatsLine> out;
    out.reserve(by_key.size());
    for (auto& [key, g] : by_key) {
        g.line.key         = key;
        g.line.performance = puzzlePerformance(g.ratings, g.line.won);
        out.push_back(std::move(g.line));
    }
    std::sort(out.begin(), out.end(), [](const StatsLine& a, const StatsLine& b) {
        return a.tried != b.tried ? a.tried > b.tried : a.key < b.key;
    });
    return out;
}

void add(Gathered& g, const PuzzleResult& r) {
    ++g.line.tried;
    g.line.won += r.win && r.hints == 0 ? 1 : 0;  // right at the first try without a hint, as the rating counts
    g.line.rating_sum += r.rating;
    g.ratings.push_back(r.rating);
}

}  // namespace

PuzzleStats puzzleStats(const std::vector<PuzzleResult>& results, int64_t from, const PastOpenings& past_openings) {
    PuzzleStats stats;
    std::vector<int> ratings;
    std::unordered_map<std::string, Gathered> themes, openings;
    const PuzzleResult* earliest_offline = nullptr;
    for (std::size_t i = results.size(); i-- > 0;) {  // the most recent first: the history's order
        const auto& r = results[i];
        if (!countsInStats(r)) continue;
        stats.last = std::max(stats.last, r.at);
        if (r.at < from) continue;
        ++stats.played;
        stats.won += r.win && r.hints == 0 ? 1 : 0;
        ratings.push_back(r.rating);
        stats.history.push_back(i);
        for (const auto& t : r.themes) add(themes[t], r);
        const std::vector<std::string>* family = &r.openings;
        if (family->empty() && past_openings) {
            if (const auto* known = past_openings(r.id)) family = known;
        }
        // A puzzle's first tag is its opening's family (its variation follows): the families are ranked, enough
        // puzzles reaching each.
        if (family->empty())
            ++stats.without_opening;
        else
            add(openings[family->front()], r);
        if (!r.online && r.after > 0) {
            stats.rating_curve.emplace_back(r.at, r.after);
            earliest_offline = &r;
        }
    }
    std::reverse(stats.rating_curve.begin(), stats.rating_curve.end());
    // From before the earliest offline puzzle of the period to after the latest.
    if (earliest_offline) {
        const double start  = earliest_offline->before > 0 ? earliest_offline->before : earliest_offline->after;
        stats.rating_change = stats.rating_curve.back().second - start;
    }
    stats.performance = puzzlePerformance(ratings, stats.won);
    stats.themes      = finish(themes);
    stats.openings    = finish(openings);
    return stats;
}

bool rankedTheme(std::string_view key) {
    // Lichess's tags for a puzzle's length, its evaluation, where it comes from, or a mix of themes.
    static constexpr std::string_view NOT[] = {"short",       "long",     "veryLong",  "oneMove",        "advantage",
                                               "crushing",    "equality", "master",    "masterVsMaster", "superGM",
                                               "playerGames", "mix",      "healthyMix"};
    return std::find(std::begin(NOT), std::end(NOT), key) == std::end(NOT);
}

RankedLines rankLines(const std::vector<StatsLine>& lines, int rating, bool themes) {
    RankedLines out;
    for (const auto& l : lines) {
        if (!l.performance || l.tried < STATS_RANKED || (themes && !rankedTheme(l.key))) continue;
        (*l.performance < rating ? out.work : out.strong).push_back(l);
    }
    std::sort(out.work.begin(), out.work.end(), [](const StatsLine& a, const StatsLine& b) {
        return *a.performance != *b.performance ? *a.performance < *b.performance : a.key < b.key;
    });
    std::sort(out.strong.begin(), out.strong.end(), [](const StatsLine& a, const StatsLine& b) {
        return *a.performance != *b.performance ? *a.performance > *b.performance : a.key < b.key;
    });
    if (out.work.size() > STATS_LISTED) out.work.resize(STATS_LISTED);
    if (out.strong.size() > STATS_LISTED) out.strong.resize(STATS_LISTED);
    return out;
}

}  // namespace fcg
