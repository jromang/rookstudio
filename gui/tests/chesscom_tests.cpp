// A chess.com player's games (#74): their name, the list of their months, what to ask for, what the profile keeps.
#include <doctest/doctest.hpp>

#include <atomic>
#include <chrono>
#include <set>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <fmt/include/fmt/ranges.h>

#include "chesscom.hpp"
#include "free_ports.hpp"
#include "https.hpp"
#include "scripted_server.hpp"

using namespace fcg;

TEST_CASE("chess.com: a player's name, their months, the months to ask for") {
    CHECK(chesscom::playerKey("Some_Player-1") == "some_player-1");
    CHECK(chesscom::playerKey(" spaced name ") == "spacedname");
    CHECK(chesscom::playerKey("bad/name").empty());
    CHECK(chesscom::playerKey("é").empty());
    CHECK(chesscom::archivesUrl("p1") == "https://api.chess.com/pub/player/p1/games/archives");
    CHECK(chesscom::monthUrl("p1", "2026/10") == "https://api.chess.com/pub/player/p1/games/2026/10");
    const auto months = chesscom::parseArchives(
        R"({"archives":["https://api.chess.com/pub/player/p1/games/2026/10","https://api.chess.com/pub/player/p1/games/2025/12",)"
        R"("https://api.chess.com/pub/player/p1/games/2026/01","not a month"]})");
    CHECK(months == std::vector<std::string>{"2025/12", "2026/01", "2026/10"});
    CHECK(chesscom::parseArchives("{}").empty());
    CHECK(chesscom::parseArchives("not json").empty());
    // Nothing added: every month. Some added: the others, and the newest added again (it may have grown).
    CHECK(chesscom::monthsToAsk(months, {}) == months);
    CHECK(chesscom::monthsToAsk(months, {"2025/12", "2026/01"}) == std::vector<std::string>{"2026/01", "2026/10"});
    CHECK(chesscom::monthsToAsk(months, {"2025/12", "2026/01", "2026/10"}) == std::vector<std::string>{"2026/10"});
}

TEST_CASE("chess.com: the followed players the profile keeps") {
    std::vector<chesscom::Followed> players{{.name = "p1", .database = "/data/Mine.fcgdb"},
                                            {.name = "p2", .database = "/data/Other.fcgdb"}};
    players[0].add("2026/09", "W/\"a\"", 100);
    players[0].add("2026/10", "W/\"b\"", 200);
    players[0].list_etag        = "W/\"c\"";
    players[0].looked           = 300;
    players[0].choice.speeds[0] = false;
    players[1].choice.variants  = false;
    const chesscom::Players both{players, {{.name = "rival", .database = "/data/Rival.fcgdb"}}};
    CHECK(chesscom::fromJson(chesscom::toJson(both)) == both);
    CHECK(chesscom::fromJson("nonsense") == chesscom::Players{});
    // Written before the games could be chosen (#239): every game, no ETag.
    const auto old =
        chesscom::fromJson(R"({"players":[{"name":"p1","database":"/data/a","months":["2026/09"]}]})").followed;
    REQUIRE(old.size() == 1);
    CHECK(old[0].choice == chesscom::Choice{});
    CHECK(old[0].months == std::set<std::string>{"2026/09"});
    CHECK(old[0].etag.empty());
}

TEST_CASE("chess.com: a followed player's months count for the games and the database they were asked for") {
    chesscom::Followed f{.name = "p1", .database = "/data/a"};
    f.choice.speeds[0] = false;  // no bullet
    f.add("2026/09", "e9", 900);
    f.add("2026/10", "e10", 1000);
    f.add("2026/09", "e9b", 901);  // an older month's ETag is not the newest's
    CHECK(f.etag == "e10");
    CHECK(f.seen == 1000);
    auto wanted = f.choice;
    CHECK(f.holds(wanted, "/data/a"));
    CHECK_FALSE(f.holds(wanted, "/data/b"));
    CHECK_FALSE(f.holds(wanted, ""));
    wanted.speeds[1] = false;  // fewer games: nothing to ask for again
    CHECK(f.holds(wanted, "/data/a"));
    wanted.speeds = {true, true, true, true};  // bullet too: every month again
    CHECK_FALSE(f.holds(wanted, "/data/a"));
    f.restart(wanted, "/data/a");
    CHECK(f == chesscom::Followed{.name = "p1", .database = "/data/a"});
}

namespace {

// A game as the API's month gives it, its PGN's tags after the usual ones.
std::string gameJson(int64_t ended, const std::string& speed, const std::string& rules, const std::string& tags = {},
                     const std::string& more = {}, bool pgn = true) {
    std::string text = "[Event \\\"Live Chess\\\"]\\n[White \\\"p1\\\"]\\n[Black \\\"p2\\\"]\\n" + tags +
                       "\\n1. e4 e5 " + std::to_string(ended) + " *\\n";
    return fmt::format(R"({{"end_time":{},"time_class":"{}","rules":"{}"{}{}}})", ended, speed, rules,
                       pgn ? ",\"pgn\":\"" + text + "\"" : std::string(), more);
}

std::string monthJson(const std::vector<std::string>& games) {
    return fmt::format("{{\"games\":[{}]}}", fmt::join(games, ","));
}

}  // namespace

TEST_CASE("chess.com: a month's games wanted, those left out counted, chess.com's accuracies kept (#239)") {
    const auto json = monthJson({
        gameJson(10, "bullet", "chess"),
        gameJson(20, "blitz", "chess", "", R"(,"accuracies":{"white":85.87,"black":70})"),
        gameJson(30, "daily", "chess960", "[Variant \\\"Chess960\\\"]\\n"),
        gameJson(40, "blitz", "threecheck", "[Variant \\\"3 Checks Chess\\\"]\\n"),  // a name the reader has not
        gameJson(50, "blitz", "bughouse", "", "", false),
        gameJson(60, "blitz", "oddschess"),
        gameJson(70, "rapid", "chess", "", "", false),
    });
    const auto all  = chesscom::monthGames(json, {});
    REQUIRE(all);
    CHECK(all->games == 4);
    CHECK(all->last == 70);
    CHECK(all->left == chesscom::LeftOut{.bughouse = 1, .unread = 2});
    CHECK(all->pgn.find("[WhiteAccuracy \"85.87\"]\n[BlackAccuracy \"70\"]\n\n1. e4 e5 20 *\n\n") != std::string::npos);
    CHECK(all->pgn.find("[Variant \"Chess960\"]\n\n1. e4 e5 30 *") != std::string::npos);
    CHECK(all->pgn.find("[Variant \"Three-check\"]\n\n1. e4 e5 40 *") != std::string::npos);
    CHECK(all->pgn.find("3 Checks") == std::string::npos);
    // A game with nothing to add is chess.com's text.
    CHECK(all->pgn.starts_with("[Event \"Live Chess\"]\n[White \"p1\"]\n[Black \"p2\"]\n\n1. e4 e5 10 *\n\n"));

    chesscom::Choice choice;
    choice.speeds[0] = false;
    choice.variants  = false;
    const auto some  = chesscom::monthGames(json, choice);
    REQUIRE(some);
    CHECK(some->games == 1);
    CHECK(some->left == chesscom::LeftOut{.speeds = {1, 0, 0, 0}, .variants = 2, .bughouse = 1, .unread = 2});
    CHECK(some->left.total() == 6);
    // Asked again: the games left out before are not told twice.
    CHECK(chesscom::monthGames(json, choice, 40)->left == chesscom::LeftOut{.bughouse = 1, .unread = 2});
    CHECK(chesscom::monthGames(json, choice, 70)->left.total() == 0);

    CHECK(chesscom::monthGames(monthJson({}), {}) == chesscom::Month{});
    CHECK_FALSE(chesscom::monthGames("{}", {}));
    CHECK_FALSE(chesscom::monthGames("<html>", {}));
}

TEST_CASE("chess.com: a month and a list that did not change are not sent again (#239)") {
    std::atomic<int> whole{0};
    fcg::test::ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        (void)fcg::test::requestBody(head, c);
        if (head.find("If-None-Match: W/\"now\"\r\n") != std::string::npos) {
            c.sendAll("HTTP/1.1 304 Not Modified\r\nETag: W/\"now\"\r\n\r\n");
            return;
        }
        ++whole;
        const auto body = fcg::test::requestPath(head).ends_with("/archives")
                              ? std::string(R"({"archives":["https://api.chess.com/pub/player/p1/games/2026/10"]})")
                              : monthJson({gameJson(20, "blitz", "chess")});
        c.sendAll(fmt::format("HTTP/1.1 200 OK\r\nETag: W/\"now\"\r\nContent-Length: {}\r\n\r\n{}", body.size(), body));
    });
    REQUIRE(server.ok());
    chesscom::setServer(fmt::format("http://127.0.0.1:{}", server.port()));

    const auto list = chesscom::fetchMonths("p1");
    CHECK(list.months == std::vector<std::string>{"2026/10"});
    CHECK(list.etag == "W/\"now\"");
    CHECK_FALSE(list.unchanged);
    const auto month = chesscom::fetchMonth("p1", "2026/10", {});
    CHECK(month.month.games == 1);
    CHECK(month.etag == "W/\"now\"");
    CHECK(whole == 2);

    const auto same = chesscom::fetchMonths("p1", nullptr, list.etag);
    CHECK(same.unchanged);
    CHECK(same.failure.kind == NetFailure::Kind::None);
    CHECK(same.etag == list.etag);
    const auto still = chesscom::fetchMonth("p1", "2026/10", {}, 0, month.etag);
    CHECK(still.unchanged);
    CHECK(still.failure.kind == NetFailure::Kind::None);
    CHECK(still.month.pgn.empty());
    CHECK(whole == 2);
    // An older one: sent whole.
    CHECK(chesscom::fetchMonth("p1", "2026/10", {}, 0, "W/\"before\"").month.games == 1);
    chesscom::setServer("https://api.chess.com");
}

TEST_CASE("chess.com: the player's months that cannot be had keep why by their kind, worded by the sheet (#141)") {
    using namespace std::chrono_literals;
    using Kind = NetFailure::Kind;
    auto& gate = HostGate::instance();
    gate.setPause(50ms);  // the host's minute after a 429, shorter for the test
    std::atomic<int> status{200};
    fcg::test::ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        (void)fcg::test::requestBody(head, c);
        if (status == 200)
            c.sendAll("HTTP/1.1 200 OK\r\nContent-Length: 16\r\n\r\n{\"archives\": []}");
        else
            c.sendAll(fmt::format("HTTP/1.1 {} No\r\nContent-Length: 0\r\n\r\n", status.load()));
    });
    const auto port = server.port();
    REQUIRE(server.ok());
    chesscom::setServer(fmt::format("http://127.0.0.1:{}", port));

    status      = 404;
    auto got    = chesscom::fetchMonths("nobody");
    auto failed = got.failure;
    CHECK(got.months.empty());
    CHECK(failed.kind == Kind::NotFound);
    CHECK(chesscom::monthsSaid(failed) == "chess.com knows no player of that name.");

    status = 502;
    failed = chesscom::fetchMonths("someone").failure;
    CHECK(failed.kind == Kind::Status);
    CHECK(failed.status == 502);
    CHECK(chesscom::monthsSaid(failed) == "HTTP 502");
    CHECK(chesscom::fetchMonth("someone", "2026/10", {}).failure.kind == Kind::Status);

    status = 429;
    failed = chesscom::fetchMonths("someone").failure;
    CHECK(failed.kind == Kind::RateLimited);
    CHECK(gate.pausedFor(failed.host) > 0ms);
    CHECK(chesscom::monthsSaid(failed) == "chess.com asks to wait: too many requests.");
    CHECK(gate.waitPause(failed.host));

    // A player without a game: no month, and no failure.
    status = 200;
    got    = chesscom::fetchMonths("someone");
    CHECK(got.months.empty());
    CHECK(got.failure.kind == Kind::None);

    // An answer that is not a month of games: said, not taken for an empty one.
    CHECK(chesscom::fetchMonth("someone", "2026/10", {}).failure.kind == Kind::Unexpected);

    // No server at all: an outage (freePort(): a free port nothing is started on).
    chesscom::setServer(fmt::format("http://127.0.0.1:{}", fcg::test::freePort()));
    failed = chesscom::fetchMonths("someone").failure;
    CHECK(failed.kind == Kind::Offline);
    CHECK(chesscom::monthsSaid(failed) == "chess.com cannot be reached from here.");
    chesscom::setServer("https://api.chess.com");
}
