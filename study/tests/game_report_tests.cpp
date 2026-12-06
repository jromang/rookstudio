// The report on a database or a filter (#165): its games by year, results, ratings, length, and the openings, players
// and events with the most games; the deleted games left out, a filter's games only.

#include <doctest/doctest.hpp>

#include <atomic>
#include <string>
#include <vector>

#include <study/game_report.hpp>
#include <study/imported_game.hpp>
#include <study/store.hpp>

#include "test_games.hpp"

using namespace fcg::study;

namespace {

ImportedGame game(const std::string& white, const std::string& black, const std::string& date, const char* result,
                  int white_elo, const std::string& eco, const std::string& moves) {
    ImportedGame g;
    const auto text = "[Event \"Club\"]\n[Date \"" + date + "\"]\n[White \"" + white + "\"]\n[Black \"" + black +
                      "\"]\n[Result \"" + result + "\"]\n" +
                      (white_elo ? "[WhiteElo \"" + std::to_string(white_elo) + "\"]\n" : std::string()) +
                      (eco.empty() ? std::string() : "[ECO \"" + eco + "\"]\n") + "\n" + moves + " " + result + "\n";
    REQUIRE(readImportedGame(text, g));
    return g;
}

}  // namespace

TEST_CASE("game report: years, results, ratings, length and the most games of a database and of a filter") {
    fcg::test::ScratchDir dir("report");
    auto db = Database::create(dir.path() / "Base.fcgdb");
    db->append(std::vector<ImportedGame>{
        game("Martin", "Rossi", "2024.03.01", "1-0", 2200, "B90", "1. e4 c5 2. Nf3 d6"),
        game("Rossi", "Martin", "2024.05.02", "1/2-1/2", 2300, "B90", "1. e4 c5"),
        game("Dubois", "Martin", "2025.01.10", "0-1", 0, "C42", "1. e4 e5 2. Nf3 Nf6"),
        game("Dubois", "Rossi", "????.??.??", "*", 1800, "", "1. d4"),
    });
    db->setDeleted(std::vector<GameId>{3}, true);
    const auto snap = db->snapshot();
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto r = reportOn(*snap, {}, progress, cancel);
    CHECK(r.games == 3);
    REQUIRE(r.years.size() == 2);
    CHECK(r.years[0] == std::pair<int, uint64_t>{2024, 2});
    CHECK(r.years[1] == std::pair<int, uint64_t>{2025, 1});
    CHECK(r.undated == 0);
    CHECK(r.white == 1);
    CHECK(r.draws == 1);
    CHECK(r.black == 1);
    CHECK(r.ratings == 2);
    CHECK(r.rating_min == 2200);
    CHECK(r.rating_max == 2300);
    CHECK(r.plies == 4 + 2 + 4);
    REQUIRE_FALSE(r.openings.empty());
    CHECK(r.openings[0].name == "B90");
    CHECK(r.openings[0].games == 2);
    REQUIRE_FALSE(r.players.empty());
    CHECK(r.players[0].name == "Martin");
    CHECK(r.players[0].games == 3);
    REQUIRE(r.events.size() == 1);
    CHECK(r.events[0].games == 3);

    // A filter's games only.
    const std::vector<GameId> two{2, 3};
    const auto f = reportOn(*snap, two, progress, cancel);
    CHECK(f.games == 1);
    CHECK(f.black == 1);
    CHECK(f.openings.at(0).name == "C42");
}
