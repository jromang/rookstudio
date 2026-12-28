// A chess.com player's ratings (#237): read, kept, their curves from the games of a database; an opponent's last months
// brought into a database (#236).
#include <doctest/doctest.hpp>

#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <study/import.hpp>
#include <study/imported_game.hpp>
#include <study/store.hpp>

#include "chesscom_profile.hpp"
#include "scripted_server.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;

namespace {

// A game of ours as chess.com writes one: the ratings after it, its end, its page.
std::string pgn(const std::string& white, const std::string& black, int white_elo, int black_elo,
                const std::string& control, const std::string& date, const std::string& end_date,
                const std::string& end_time, const std::string& page, const std::string& moves,
                const std::string& more = {}) {
    return fmt::format(
        "[Event \"Live Chess\"]\n[Site \"Chess.com\"]\n[Date \"{}\"]\n[Round \"-\"]\n[White \"{}\"]\n[Black \"{}\"]\n"
        "[Result \"1-0\"]\n[WhiteElo \"{}\"]\n[BlackElo \"{}\"]\n[TimeControl \"{}\"]\n[EndDate \"{}\"]\n"
        "[EndTime \"{}\"]\n[Link \"https://www.chess.com/game/live/{}\"]\n{}\n{} 1-0\n\n",
        date, white, black, white_elo, black_elo, control, end_date, end_time, page, more, moves);
}

std::vector<study::ImportedGame> gamesOf(const std::vector<std::string>& pgns) {
    std::vector<study::ImportedGame> games;
    for (const auto& text : pgns) {
        study::ImportedGame g;
        REQUIRE(study::readImportedGame(text, g));
        games.push_back(std::move(g));
    }
    return games;
}

constexpr const char* STATS = R"({
 "chess_blitz":{"last":{"rating":1512,"date":2000,"rd":40},"best":{"rating":1547,"date":1500,"game":"https://www.chess.com/game/live/77"},"record":{"win":9,"loss":7,"draw":2}},
 "chess_rapid":{"last":{"rating":1604,"date":1000},"record":{"win":3,"loss":1,"draw":0}},
 "chess_bullet":{"last":{"rating":"high"}},
 "chess960_daily":{"last":{"rating":1700,"date":9000}},
 "tactics":{"highest":{"rating":2400}},"fide":0})";

}  // namespace

TEST_CASE("chess.com ratings: a player's stats read, kept, the news they tell of") {
    const auto read = chesscom::parseStats(STATS);
    REQUIRE(read);
    CHECK_FALSE(read->speeds[0]);  // not a rating: left out, the others read
    CHECK_FALSE(read->speeds[3]);  // Chess960 has a rating of its own
    REQUIRE(read->speeds[1]);
    CHECK(read->speeds[1]->rating == 1512);
    CHECK(read->speeds[1]->best == 1547);
    CHECK(read->speeds[1]->best_game == "https://www.chess.com/game/live/77");
    CHECK(read->speeds[1]->games() == 18);
    REQUIRE(read->speeds[2]);
    CHECK(read->speeds[2]->best == 0);
    CHECK_FALSE(chesscom::parseStats("[]"));
    CHECK_FALSE(chesscom::parseStats("not json"));
    CHECK_FALSE(chesscom::parseStats("{}")->any());

    const fcg::test::ScratchDir dir("fcg-chesscom-stats");
    auto stats    = *read;
    stats.player  = "p1";
    stats.read_at = 5000;
    chesscom::keepStats(dir.path(), stats);
    CHECK(chesscom::keptStats(dir.path(), "p1") == stats);
    CHECK_FALSE(chesscom::keptStats(dir.path(), "p2"));

    // A game after the latest one seen, in a speed wanted; none once looked at since.
    chesscom::Followed f{.name = "p1"};
    f.seen = 2000;
    CHECK_FALSE(chesscom::newGames(stats, f));
    f.seen = 1999;
    CHECK(chesscom::newGames(stats, f));
    f.choice.speeds[1] = false;
    CHECK_FALSE(chesscom::newGames(stats, f));
    f.choice.speeds[1] = true;
    f.looked           = 2500;
    CHECK_FALSE(chesscom::newGames(stats, f));
}

TEST_CASE("chess.com ratings: their curves, from the games of a database") {
    const fcg::test::ScratchDir dir("fcg-chesscom-curves");
    auto db = study::Database::create(dir.path() / "own.fcgdb");
    db->append(gamesOf({
        // Two the same day: the last one's rating, whatever their order.
        pgn("Me-1", "a", 1510, 1400, "180", "2026.10.05", "2026.10.05", "21:00:00", "3", "1. e4 e5"),
        pgn("b", "me-1", 1400, 1502, "180+2", "2026.10.05", "2026.10.05", "9:30:00", "2", "1. d4 d5"),
        pgn("me-1", "c", 1520, 1400, "300+5", "2026.10.07", "2026.10.07", "08:00:00", "4", "1. c4 e5"),
        // Ten minutes: rapid. A daily game: dated by its end.
        pgn("me-1", "c", 1604, 1400, "600", "2026.10.08", "2026.10.08", "08:00:00", "5", "1. Nf3 d5"),
        pgn("me-1", "c", 1475, 1400, "1/259200", "2025.12.01", "2026.09.02", "08:00:00", "6", "1. g3 d5"),
        // Before the day, not theirs, another rating's.
        pgn("me-1", "c", 1300, 1400, "180", "2025.01.01", "2025.01.01", "08:00:00", "77", "1. b3 d5"),
        pgn("d", "c", 1900, 1400, "180", "2026.10.08", "2026.10.08", "08:00:00", "8", "1. b4 d5"),
        pgn("me-1", "c", 1999, 1400, "180", "2026.10.09", "2026.10.09", "08:00:00", "9", "1. f4 d5",
            "[Variant \"Chess960\"]\n[SetUp \"1\"]\n"
            "[FEN \"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\"]\n"),
    }));
    const std::atomic<bool> cancel{false};
    const int64_t since = std::chrono::sys_days(std::chrono::year(2026) / 6 / 1).time_since_epoch().count();
    const auto day      = [&](unsigned m, unsigned d) {
        return std::chrono::sys_days(std::chrono::year(2026) / std::chrono::month(m) / std::chrono::day(d))
            .time_since_epoch()
            .count();
    };
    const auto c = chesscom::ratingCurves(*db->snapshot(), "me-1", since,
                                          {"", "https://www.chess.com/game/live/77", "", ""}, cancel);
    using P      = lichess::RatingPoint;
    CHECK(c.speeds[0].empty());
    CHECK(c.speeds[1] == std::vector<P>{{day(10, 5), 1510}, {day(10, 7), 1520}});
    CHECK(c.speeds[2] == std::vector<P>{{day(10, 8), 1604}});
    CHECK(c.speeds[3] == std::vector<P>{{day(9, 2), 1475}});
    CHECK(c.pages[1] == std::optional<study::GameId>{5});  // the best one's page, older than the curve
    CHECK_FALSE(c.pages[2]);
    // What it did lately, as Lichess's card says it.
    chesscom::SpeedStats now;
    now.rating        = 1530;
    const auto lately = lichess::progressOf(chesscom::speedRating(1, now, c.speeds[1]), day(10, 13));
    CHECK(lately.known);
    CHECK(lately.week);
    CHECK(lately.delta == 20);
}

TEST_CASE("chess.com: an opponent's last months into their database, the newest alone asked for again (#236)") {
    std::mutex lock;
    std::vector<std::string> asked;
    int fail_at = 0;  // the request refused, counted from 1; 0 none
    std::vector<std::string> months;
    for (int m = 1; m <= 12; ++m) months.push_back(fmt::format("2025/{:02}", m));
    for (int m = 1; m <= 3; ++m) months.push_back(fmt::format("2026/{:02}", m));
    const auto month = [](const std::string& of) {
        const auto game = [&](const char* speed, const char* rules, const std::string& page, const char* control) {
            const auto date = of.substr(0, 4) + "." + of.substr(5) + ".10";
            return nlohmann::json{
                {"time_class", speed},
                {"rules", rules},
                {"end_time", 100},
                {"pgn", pgn("rival", "x" + page, 1500, 1500, control, date, date, "08:00:00", page, "1. e4 e5")}};
        };
        return nlohmann::json{{"games",
                               {game("blitz", "chess", "1", "180"), game("bullet", "chess", "2", "60"),
                                game("rapid", "chess", "3", "600"), game("daily", "crazyhouse", "4", "1/86400")}}}
            .dump();
    };
    fcg::test::ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        (void)fcg::test::requestBody(head, c);
        const auto path = fcg::test::requestPath(head);
        const auto what = path.substr(path.find("/games/") + 7);
        const std::lock_guard hold(lock);
        asked.push_back(what);
        if (fail_at > 0 && static_cast<int>(asked.size()) == fail_at) {
            c.sendAll("HTTP/1.1 503 No\r\nContent-Length: 0\r\n\r\n");
            return;
        }
        const auto tag = "W/\"" + what + "\"";
        if (head.find("If-None-Match: " + tag + "\r\n") != std::string::npos) {
            c.sendAll("HTTP/1.1 304 Not Modified\r\nETag: " + tag + "\r\n\r\n");
            return;
        }
        std::string body;
        if (what == "archives") {
            nlohmann::json list = nlohmann::json::array();
            for (const auto& m : months) list.push_back("https://api.chess.com/pub/player/rival/games/" + m);
            body = nlohmann::json{{"archives", list}}.dump();
        } else {
            body = month(what);
        }
        c.sendAll(fmt::format("HTTP/1.1 200 OK\r\nETag: {}\r\nContent-Length: {}\r\n\r\n{}", tag, body.size(), body));
    });
    REQUIRE(server.ok());
    chesscom::setServer(fmt::format("http://127.0.0.1:{}", server.port()));

    const fcg::test::ScratchDir dir("fcg-chesscom-prep");
    auto db = study::Database::create(dir.path() / "rival.fcgdb");
    std::atomic<bool> cancel{false};
    chesscom::Followed record{.name = "rival", .database = "there", .choice = chesscom::prepChoice()};
    const auto fresh = [&](int fail) {
        const std::lock_guard hold(lock);
        asked.clear();
        fail_at = fail;
    };

    // Cut at the third month: the two before stay, in the database and in the record.
    fresh(4);
    chesscom::PrepProgress progress;
    auto cut = chesscom::fetchRecent(*db, record, progress, cancel);
    CHECK(cut.failure.kind == NetFailure::Kind::Status);
    CHECK(cut.added == 4);  // the blitz and the rapid of each
    CHECK(cut.record.months == std::set<std::string>{"2025/04", "2025/05"});
    CHECK(cut.record.list_etag.empty());
    CHECK(progress.months == 12);

    // Again: the rest, and the newest of those that came asked whether it changed.
    fresh(0);
    auto done = chesscom::fetchRecent(*db, cut.record, progress, cancel);
    CHECK_FALSE(done.failure.failed());
    CHECK(done.added == 20);
    CHECK(done.record.months.size() == 12);
    CHECK(asked.size() == 1 + 11);
    CHECK(db->snapshot()->games() == 24);

    // A second preparation: the list, and the month that may have grown.
    fresh(0);
    const auto again = chesscom::fetchRecent(*db, done.record, progress, cancel);
    CHECK(asked == std::vector<std::string>{"archives", "2026/03"});
    CHECK(again.added == 0);
    CHECK(db->snapshot()->games() == 24);

    // Cancelled: nothing said to have failed.
    cancel             = true;
    const auto stopped = chesscom::fetchRecent(*db, record, progress, cancel);
    CHECK(stopped.cancelled);
    CHECK_FALSE(stopped.failure.failed());
    chesscom::setServer("https://api.chess.com");
}
