#include "chesscom_profile.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iterator>
#include <tuple>
#include <utility>

#include <json.hpp>
#include <study/dossier.hpp>
#include <study/import.hpp>
#include <study/imported_game.hpp>
#include <tour/files.hpp>
#include <tour/util.hpp>

#include "https.hpp"

namespace fcg::chesscom {

namespace {

constexpr const char* KEPT = "chesscom-stats.json";

nlohmann::json toJson(const Stats& s) {
    nlohmann::json speeds = nlohmann::json::object();
    for (std::size_t i = 0; i < SPEEDS.size(); ++i)
        if (const auto& v = s.speeds[i])
            speeds[std::string(SPEEDS[i])] = {{"rating", v->rating},   {"last", v->last},      {"best", v->best},
                                              {"best_at", v->best_at}, {"game", v->best_game}, {"win", v->win},
                                              {"draw", v->draw},       {"loss", v->loss}};
    return {{"player", s.player}, {"read_at", s.read_at}, {"speeds", speeds}};
}

// The day of a PGN date ("2026.11.01"), since 1970-01-01; none when it is not whole.
std::optional<int64_t> dayOf(std::string_view date) {
    if (date.size() != 10) return std::nullopt;
    int v[3]             = {0, 0, 0};
    const int from[3]    = {0, 5, 8};
    const int figures[3] = {4, 2, 2};
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < figures[k]; ++i) {
            const char c = date[static_cast<std::size_t>(from[k] + i)];
            if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
            v[k] = v[k] * 10 + (c - '0');
        }
    const std::chrono::year_month_day ymd{std::chrono::year(v[0]), std::chrono::month(static_cast<unsigned>(v[1])),
                                          std::chrono::day(static_cast<unsigned>(v[2]))};
    if (!ymd.ok()) return std::nullopt;
    return std::chrono::sys_days(ymd).time_since_epoch().count();
}

// "9:05:01" and "09:05:01" compared alike.
std::string timeKey(std::string time) {
    if (time.size() == 7) time.insert(time.begin(), '0');
    return time;
}

// The end of a game's page, which names it: ".../game/live/41213397731".
std::string_view pageKey(std::string_view page) {
    const auto slash = page.rfind('/');
    return slash == std::string_view::npos ? page : page.substr(slash + 1);
}

std::optional<std::size_t> speedAt(study::Speed speed) {
    switch (speed) {
        case study::Speed::Bullet:
            return 0;
        case study::Speed::Blitz:
            return 1;
        case study::Speed::Rapid:
            return 2;
        case study::Speed::Correspondence:
            return 3;
        default:
            return std::nullopt;
    }
}

}  // namespace

std::string statsUrl(const std::string& player) {
    const auto months = archivesUrl(player);  // ".../pub/player/NAME/games/archives"
    return months.substr(0, months.size() - std::string_view("games/archives").size()) + "stats";
}

std::optional<Stats> parseStats(std::string_view json) {
    const auto j = nlohmann::json::parse(json, nullptr, false);
    if (!j.is_object()) return std::nullopt;
    Stats out;
    for (std::size_t i = 0; i < SPEEDS.size(); ++i) {
        const auto it = j.find("chess_" + std::string(SPEEDS[i]));
        if (it == j.end()) continue;
        try {
            SpeedStats s;
            const auto& last = it->at("last");
            s.rating         = last.at("rating").get<int>();
            s.last           = last.value("date", int64_t{0});
            if (const auto best = it->find("best"); best != it->end()) {
                s.best      = best->value("rating", 0);
                s.best_at   = best->value("date", int64_t{0});
                s.best_game = best->value("game", std::string());
            }
            if (const auto record = it->find("record"); record != it->end()) {
                s.win  = record->value("win", 0);
                s.draw = record->value("draw", 0);
                s.loss = record->value("loss", 0);
            }
            out.speeds[i] = std::move(s);
        } catch (const nlohmann::json::exception&) {
            // not a speed as it is known: left out
        }
    }
    return out;
}

StatsAnswer fetchStats(const std::string& player, const std::atomic<bool>* cancel) {
    HttpRequest request;
    request.url    = statsUrl(player);
    request.method = "GET";
    request.headers.emplace_back("Accept", "application/json");
    const auto answer = politeRequest(request, cancel);
    StatsAnswer out;
    out.failure = netFailureOf(answer, request.url);
    if (out.failure.kind != NetFailure::Kind::None) return out;
    out.stats = parseStats(answer.body);
    if (!out.stats) {
        out.failure.kind   = NetFailure::Kind::Unexpected;
        out.failure.detail = "not a player's stats from " + request.url;
        return out;
    }
    out.stats->player  = player;
    out.stats->read_at = static_cast<int64_t>(std::time(nullptr));
    return out;
}

void keepStats(const std::filesystem::path& root, const Stats& stats) {
    try {
        tour::replaceFile(root / KEPT, toJson(stats).dump(2));
    } catch (const std::exception&) {
        // a profile that cannot keep them asks chess.com again next time
    }
}

std::optional<Stats> keptStats(const std::filesystem::path& root, const std::string& player) {
    std::ifstream in(root / KEPT, std::ios::binary);
    if (!in) return std::nullopt;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    try {
        const auto j = nlohmann::json::parse(text);
        Stats out;
        out.player = j.at("player").get<std::string>();
        if (out.player != player) return std::nullopt;
        out.read_at        = j.at("read_at").get<int64_t>();
        const auto& speeds = j.at("speeds");
        for (std::size_t i = 0; i < SPEEDS.size(); ++i) {
            const auto it = speeds.find(std::string(SPEEDS[i]));
            if (it == speeds.end()) continue;
            SpeedStats s;
            s.rating      = it->value("rating", 0);
            s.last        = it->value("last", int64_t{0});
            s.best        = it->value("best", 0);
            s.best_at     = it->value("best_at", int64_t{0});
            s.best_game   = it->value("game", std::string());
            s.win         = it->value("win", 0);
            s.draw        = it->value("draw", 0);
            s.loss        = it->value("loss", 0);
            out.speeds[i] = std::move(s);
        }
        return out;
    } catch (const nlohmann::json::exception&) {
        return std::nullopt;  // not its file: chess.com is asked again
    }
}

bool newGames(const Stats& stats, const Followed& followed) {
    const auto known = std::max(followed.seen, followed.looked);
    for (std::size_t i = 0; i < SPEEDS.size(); ++i)
        if (followed.choice.speeds[i] && stats.speeds[i] && stats.speeds[i]->last > known) return true;
    return false;
}

RatingCurves ratingCurves(const study::Snapshot& games, const std::string& player, int64_t since_day,
                          const std::array<std::string, 4>& pages, const std::atomic<bool>& cancel) {
    RatingCurves out;
    const auto account = lower(player);
    std::vector<uint8_t> theirs(games.names() + 1, 0);
    for (uint32_t id = 0; id < games.names(); ++id) theirs[id] = lower(games.name(id)) == account ? 1 : 0;
    struct Point {
        int64_t day = 0;
        std::string time;
        study::GameId id = 0;
        int rating       = 0;
    };
    std::array<std::vector<Point>, 4> points;
    const bool any_page = std::any_of(pages.begin(), pages.end(), [](const auto& p) { return !p.empty(); });
    for (study::GameId id = 0; id < games.games(); ++id) {
        if ((id & 0x3FF) == 0 && cancel.load(std::memory_order_relaxed)) return {};
        if (games.deleted(id)) continue;
        const auto ids   = games.rowIds(id);
        const bool white = ids.white < theirs.size() && theirs[ids.white];
        const bool black = ids.black < theirs.size() && theirs[ids.black];
        if (white == black) continue;
        const auto numbers = games.numbers(id);
        // The variants, and a start position of its own, count for other ratings.
        if (study::variantGame(numbers.flags) || (numbers.flags & (study::GAME_CHESS960 | study::GAME_FEN))) continue;
        const auto row   = games.row(id);
        const auto speed = speedAt(study::gameSpeed(row.time_control, row.event, study::Site::ChessCom));
        if (!speed) continue;
        if (any_page && !pages[*speed].empty() && !out.pages[*speed])
            if (const auto link = games.tag(id, "Link"); !link.empty() && pageKey(link) == pageKey(pages[*speed]))
                out.pages[*speed] = id;
        const int rating = white ? numbers.white_elo : numbers.black_elo;
        if (rating <= 0) continue;
        // The rating a game gives is the one after it: dated by its end, days after its start for a daily game (a
        // start two years before the day at most).
        const auto start = dayOf(study::dateText(numbers.date));
        if (start && *start < since_day - 730) continue;
        auto day = dayOf(games.tag(id, "EndDate"));
        if (!day) day = start;
        if (!day || *day < since_day) continue;
        points[*speed].push_back({*day, timeKey(games.tag(id, "EndTime")), id, rating});
    }
    for (std::size_t i = 0; i < points.size(); ++i) {
        auto& p = points[i];
        std::sort(p.begin(), p.end(), [](const Point& a, const Point& b) {
            return std::tie(a.day, a.time, a.id) < std::tie(b.day, b.time, b.id);
        });
        for (const auto& x : p) {
            if (!out.speeds[i].empty() && out.speeds[i].back().day == x.day)
                out.speeds[i].back().rating = x.rating;
            else
                out.speeds[i].push_back({x.day, x.rating});
        }
    }
    return out;
}

lichess::SpeedRating speedRating(std::size_t speed, const SpeedStats& stats, std::vector<lichess::RatingPoint> curve) {
    lichess::SpeedRating out;
    out.key     = speed == 3 ? "correspondence" : std::string(SPEEDS[std::min(speed, SPEEDS.size() - 1)]);
    out.rating  = stats.rating;
    out.games   = stats.games();
    out.history = std::move(curve);
    return out;
}

Choice prepChoice() {
    Choice choice;
    choice.speeds[0] = false;
    choice.variants  = false;
    return choice;
}

PrepReport fetchRecent(study::Database& db, Followed record, PrepProgress& progress, const std::atomic<bool>& cancel) {
    PrepReport out;
    out.record       = std::move(record);
    auto& r          = out.record;
    const auto ended = [&](NetFailure failure) {
        out.cancelled = failure.cancelled() || cancel;
        if (!out.cancelled) out.failure = std::move(failure);
        return out;
    };
    auto list = fetchMonths(r.name, &cancel, r.list_etag);
    if (list.failure.kind != NetFailure::Kind::None) return ended(std::move(list.failure));
    if (list.unchanged) list.months.assign(r.months.begin(), r.months.end());
    auto recent = list.months;
    if (recent.size() > PREP_MONTHS) recent.erase(recent.begin(), recent.end() - PREP_MONTHS);
    const auto wanted = monthsToAsk(recent, r.months);
    progress.months   = static_cast<int>(wanted.size());
    for (const auto& month : wanted) {
        ++progress.month;
        if (cancel) return ended({});
        const bool newest = !r.months.empty() && month == *r.months.rbegin();
        auto answer       = fetchMonth(r.name, month, r.choice, 0, newest ? r.etag : std::string(), &cancel);
        if (answer.failure.kind != NetFailure::Kind::None) return ended(std::move(answer.failure));
        std::vector<study::ImportedGame> games;
        for (const auto text : study::splitGames(answer.month.pgn)) {
            study::ImportedGame g;
            if (study::readImportedGame(text, g)) games.push_back(std::move(g));
        }
        if (!games.empty()) {
            try {
                const auto appended = db.append(std::move(games));
                out.added += appended.added;
                out.duplicates += appended.duplicates;
            } catch (const std::exception& e) {
                out.refused = e.what();
                return out;
            }
        }
        r.add(month, answer.etag, answer.month.last);
    }
    // The list is asked for again whole while it names months not taken: a player followed wants them all.
    if (std::all_of(list.months.begin(), list.months.end(), [&](const auto& m) { return r.months.contains(m); })) {
        r.list_etag = list.etag;
        r.looked    = static_cast<int64_t>(std::time(nullptr));
    }
    return out;
}

}  // namespace fcg::chesscom
