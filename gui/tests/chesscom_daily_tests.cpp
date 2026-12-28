// The user's daily games in progress on chess.com (#238): read, kept, asked again, and the men the fair play's lock
// compares.
#include <doctest/doctest.hpp>

#include <atomic>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "chesscom.hpp"
#include "chesscom_daily.hpp"
#include "scripted_server.hpp"

using namespace fcg;

namespace {

nlohmann::json game(const std::string& page, const std::string& white, const std::string& black,
                    const std::string& turn, int64_t move_by, const std::string& rules = "chess",
                    const std::string& fen = "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2") {
    return {{"url", "https://www.chess.com/game/daily/" + page},
            {"white", "https://api.chess.com/pub/player/" + white},
            {"black", "https://api.chess.com/pub/player/" + black},
            {"turn", turn},
            {"move_by", move_by},
            {"rules", rules},
            {"rated", true},
            {"time_class", "daily"},
            {"fen", fen},
            {"pgn", fmt::format("[White \"{}\"]\n[Black \"{}\"]\n[Result \"*\"]\n[WhiteElo \"1500\"]\n[BlackElo "
                                "\"1612\"]\n{}\n1. e4 e5 *\n",
                                white == "me-1" ? "Me-1" : "Rival_9", black == "me-1" ? "Me-1" : "Rival_9",
                                rules == "chess" ? "" : "[Variant \"" + rules + "\"]\n")}};
}

std::string listOf(std::vector<nlohmann::json> games) { return nlohmann::json{{"games", games}}.dump(); }

}  // namespace

TEST_CASE("chess.com daily: the games in progress as chess.com lists them") {
    auto offered          = game("2", "rival_9", "me-1", "black", 300);
    offered["draw_offer"] = "white";
    auto mine             = game("3", "me-1", "rival_9", "black", 0);
    mine["draw_offer"]    = "white";  // the user's own offer
    auto broken           = game("4", "me-1", "rival_9", "white", 1);
    broken["fen"]         = 12;
    const auto json =
        listOf({game("1", "me-1", "rival_9", "white", 200), offered, mine, broken,
                game("5", "me-1", "rival_9", "white", 1, "bughouse"),
                game("6", "me-1", "rival_9", "white", 1, "kingofthehill"), game("7", "a", "b", "white", 1)});
    const auto read = chesscom::parseDaily(json, "me-1");
    REQUIRE(read);
    REQUIRE(read->size() == 4);  // neither the unreadable one, nor bughouse, nor others'
    const auto& g = (*read)[0];
    CHECK(g.page() == "https://www.chess.com/game/daily/1");
    CHECK(g.white);
    CHECK(g.my_turn);
    CHECK_FALSE(g.live());
    CHECK(g.opponent == "Rival_9");  // as the game writes it
    CHECK(g.opponent_rating == 1612);
    CHECK(g.move() == 2);
    CHECK(g.secondsLeft(150) == 50);
    CHECK(g.secondsLeft(250) == 0);
    CHECK_FALSE(g.draw_offered);
    CHECK(g.rules() == study::Variant::Standard);
    CHECK((*read)[1].draw_offered);
    CHECK((*read)[1].my_turn);
    CHECK_FALSE((*read)[1].white);
    CHECK((*read)[1].opponent_rating == 1500);
    CHECK_FALSE((*read)[2].draw_offered);
    CHECK_FALSE((*read)[2].my_turn);
    CHECK((*read)[3].rules() == study::Variant::KingOfTheHill);
    CHECK_FALSE(chesscom::parseDaily("{}", "me-1"));
    CHECK_FALSE(chesscom::parseDaily("<html>", "me-1"));
    CHECK(chesscom::parseDaily(listOf({}), "me-1")->empty());

    // The user's turn first, by the time left; the one whose player is away last.
    std::vector<chesscom::DailyGames> accounts{{.account = "me-1", .etag = "W/\"x\"", .read_at = 7, .games = *read}};
    std::vector<std::string> order;
    for (const auto* x : chesscom::byUrgency(accounts)) order.push_back(x->page().substr(x->page().size() - 1));
    CHECK(order == std::vector<std::string>{"6", "1", "2", "3"});
    // Kept whole in the profile: the lock holds before chess.com is asked.
    CHECK(chesscom::dailyFromJson(chesscom::toJson(accounts)) == accounts);
    CHECK(chesscom::dailyFromJson("nonsense").empty());
}

TEST_CASE("chess.com daily: asked again, what changed; a failure keeps the last list") {
    std::atomic<int> state{0};
    fcg::test::ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        (void)fcg::test::requestBody(head, c);
        CHECK(fcg::test::requestPath(head) == "/pub/player/me-1/games");
        if (state == 2) {
            c.sendAll("HTTP/1.1 503 No\r\nContent-Length: 0\r\n\r\n");
            return;
        }
        const auto tag = fmt::format("W/\"{}\"", state.load());
        if (head.find("If-None-Match: " + tag + "\r\n") != std::string::npos) {
            c.sendAll("HTTP/1.1 304 Not Modified\r\nETag: " + tag + "\r\n\r\n");
            return;
        }
        const auto body = state == 0
                              ? listOf({game("1", "me-1", "a", "white", 200), game("2", "me-1", "b", "white", 300)})
                              : listOf({game("2", "me-1", "b", "black", 400)});
        c.sendAll(fmt::format("HTTP/1.1 200 OK\r\nETag: {}\r\nContent-Length: {}\r\n\r\n{}", tag, body.size(), body));
    });
    REQUIRE(server.ok());
    chesscom::setServer(fmt::format("http://127.0.0.1:{}", server.port()));

    const auto first = chesscom::fetchDaily({.account = "me-1"});
    CHECK(first.failure.kind == NetFailure::Kind::None);
    CHECK(first.games.games.size() == 2);
    CHECK(first.games.read_at > 0);
    CHECK(first.ended.empty());

    auto before     = first.games;
    before.read_at  = 1;
    const auto same = chesscom::fetchDaily(before);  // not sent again
    CHECK(same.games.games == first.games.games);
    CHECK(same.games.read_at > 1);
    CHECK(same.ended.empty());

    state            = 1;
    const auto after = chesscom::fetchDaily(first.games);
    REQUIRE(after.games.games.size() == 1);
    CHECK_FALSE(after.games.games[0].my_turn);
    CHECK(after.ended == std::vector<std::string>{"https://www.chess.com/game/daily/1"});

    state          = 2;
    const auto cut = chesscom::fetchDaily(after.games);
    CHECK(cut.failure.kind == NetFailure::Kind::Status);
    CHECK(cut.games == after.games);  // and the lock with it
    CHECK(cut.ended.empty());
    chesscom::setServer("https://api.chess.com");
}

TEST_CASE("chess.com daily: a variant's position compared by its men, however its FEN writes its reserve") {
    using lichess::menOf;
    const std::string placement = "r1bqkbnr/ppp2ppp/2n5/3pp3/4P3/5N2/PPPP1PPP/RNBQKB1R";
    const auto plain            = menOf(placement + " w KQkq - 0 4");
    REQUIRE(plain);
    CHECK(menOf(placement + "[Pn] w KQkq - 0 4") == plain);
    CHECK(menOf(placement + "/Pn w KQkq - 0 4") == plain);
    CHECK(menOf(placement + " b KQkq - 0 4") != plain);
    CHECK(menOf("r1bqkbnr/ppp2ppp/2n5/3pp3/4P3/5N2/PPPP1PPP/RNBQ~KB1R w KQkq - 0 4") == plain);
    for (const auto variant : {study::Variant::KingOfTheHill, study::Variant::Crazyhouse, study::Variant::ThreeCheck}) {
        const study::VariantBoard board(variant);
        CHECK(menOf(board) == *menOf(std::string_view(board.fen())));
    }
}
