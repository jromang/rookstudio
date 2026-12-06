// What the games say, checked (#160): a mate or a stalemate on the board with another result, a side far ahead with
// the result against it, a day the month does not have, a player twice in a round, a rating far from the month's.

#include <doctest/doctest.hpp>

#include <atomic>
#include <string>
#include <vector>

#include <study/game_checks.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using fcg::test::database;

namespace {

ImportedGame pgn(const std::string& tags, const std::string& moves, const std::string& result) {
    ImportedGame g;
    REQUIRE(readImportedGame(tags + "[Result \"" + result + "\"]\n\n" + moves + " " + result + "\n", g));
    return g;
}

std::vector<GameFinding> of(const std::vector<GameFinding>& all, FindingKind kind) {
    std::vector<GameFinding> out;
    for (const auto& f : all)
        if (f.kind == kind) out.push_back(f);
    return out;
}

}  // namespace

TEST_CASE("game checks: a mate or a stalemate with another result, a side far ahead, an impossible date") {
    std::vector<ImportedGame> games{
        pgn("[White \"A\"]\n[Black \"B\"]\n[Date \"2025.03.01\"]\n", "1. f3 e5 2. g4 Qh4#", "1-0"),  // Black mates
        pgn("[White \"A\"]\n[Black \"B\"]\n[Date \"2025.03.02\"]\n",
            "1. e3 a5 2. Qh5 Ra6 3. Qxa5 h5 4. h4 Rah6 5. Qxc7 f6 6. Qxd7+ Kf7 7. Qxb7 Qd3 8. Qxb8 Qh7 9. Qxc8 Kg6 10. "
            "Qe6",
            "1-0"),  // stalemate
        pgn("[White \"A\"]\n[Black \"B\"]\n[Date \"2025.03.03\"]\n[SetUp \"1\"]\n[FEN \"4k3/8/8/8/8/8/8/QR2K3 w - - 0 "
            "1\"]\n",
            "1. Kd2", "0-1"),  // White a queen and a rook ahead
        pgn("[White \"A\"]\n[Black \"B\"]\n[Date \"2019.04.31\"]\n", "1. e4 e5", "*"),                // no 31 April
        pgn("[White \"A\"]\n[Black \"B\"]\n[Date \"2025.03.04\"]\n", "1. f3 e5 2. g4 Qh4#", "0-1")};  // all right
    auto db = database("game-checks", std::move(games));
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto all     = checkGames(*db->snapshot(), progress, cancel);
    const auto results = of(all, FindingKind::Result);
    REQUIRE(results.size() == 3);
    CHECK(results[0].id == 0);
    CHECK(results[0].sure);
    CHECK(results[0].why == GameFinding::Why::Mate);
    CHECK(results[0].value == "0-1");
    CHECK(results[1].id == 1);
    CHECK(results[1].sure);
    CHECK(results[1].why == GameFinding::Why::Stalemate);
    CHECK(results[1].value == "1/2-1/2");
    CHECK(results[2].id == 2);
    CHECK_FALSE(results[2].sure);  // a guess: a loss on time, a typo
    CHECK(results[2].material == 14);
    CHECK(results[2].value == "1-0");
    const auto dates = of(all, FindingKind::Date);
    REQUIRE(dates.size() == 1);
    CHECK(dates[0].id == 3);
    CHECK(dates[0].value == "2019.04.30");
    CHECK_FALSE(dates[0].sure);
}

TEST_CASE("game checks: a player twice in one round, a rating far from the month's other games") {
    const std::string event = "[Event \"Open\"]\n[Site \"Paris\"]\n";
    std::vector<ImportedGame> games{
        pgn(event +
                "[Round \"5\"]\n[White \"Haddad\"]\n[Black \"Rossi\"]\n[Date \"2025.06.01\"]\n[WhiteElo \"2400\"]\n",
            "1. e4 e5", "1-0"),
        pgn(event +
                "[Round \"5\"]\n[White \"Martin\"]\n[Black \"Haddad\"]\n[Date \"2025.06.02\"]\n[BlackElo \"2410\"]\n",
            "1. d4 d5", "0-1"),
        pgn(event +
                "[Round \"6\"]\n[White \"Haddad\"]\n[Black \"Okafor\"]\n[Date \"2025.06.03\"]\n[WhiteElo \"2405\"]\n",
            "1. c4 e5", "1-0"),
        pgn(event +
                "[Round \"7\"]\n[White \"Haddad\"]\n[Black \"Dubois\"]\n[Date \"2025.06.04\"]\n[WhiteElo \"1405\"]\n",
            "1. Nf3 d5", "1-0")};
    auto db = database("game-checks-rounds", std::move(games));
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto all    = checkGames(*db->snapshot(), progress, cancel);
    const auto rounds = of(all, FindingKind::Round);
    REQUIRE(rounds.size() == 2);
    CHECK(rounds[0].name == "Haddad");
    CHECK(rounds[0].round == "5");
    CHECK(rounds[0].tag.empty());  // said, no fix proposed
    const auto ratings = of(all, FindingKind::Rating);
    REQUIRE(ratings.size() == 1);
    CHECK(ratings[0].id == 3);
    CHECK(ratings[0].elo == 1405);
    CHECK(ratings[0].median == 2405);
    CHECK(ratings[0].tag == "WhiteElo");
    CHECK(ratings[0].value == "2405");
}
