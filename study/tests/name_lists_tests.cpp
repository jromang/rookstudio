// A database's names (#159, #165): annotators, sources and teams with their games, players with their score, ratings
// and years; headers edited over many games, the ratings from the table of names near the game's date.

#include <doctest/doctest.hpp>

#include <atomic>
#include <string>
#include <vector>

#include <study/name_lists.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using fcg::test::database;

namespace {

ImportedGame game(const std::string& white, const std::string& black, const std::string& result, int we, int be,
                  const std::string& date, const std::string& extra) {
    const std::string text =
        "[Event \"Open\"]\n[Site \"Paris\"]\n[Date \"" + date + "\"]\n[White \"" + white + "\"]\n[Black \"" + black +
        "\"]\n[Result \"" + result + "\"]\n" + (we ? "[WhiteElo \"" + std::to_string(we) + "\"]\n" : "") +
        (be ? "[BlackElo \"" + std::to_string(be) + "\"]\n" : "") + extra + "\n1. e4 e5 " + result + "\n";
    ImportedGame g;
    REQUIRE(readImportedGame(text, g));
    return g;
}

std::string tag(const ImportedGame& g, const std::string& key) {
    for (const auto& [k, v] : g.tags)
        if (k == key) return v;
    return {};
}

}  // namespace

TEST_CASE("name lists: annotators, sources and teams with their games, the deleted ones left out") {
    std::vector<ImportedGame> games{
        game("Haddad, S.", "Rossi, A.", "1-0", 2450, 2400, "2025.03.14",
             "[Annotator \"Haddad, S.\"]\n[Source \"Club bulletin\"]\n[WhiteTeam \"Vincennes\"]\n[BlackTeam "
             "\"Lutece\"]\n"),
        game("Rossi, A.", "Haddad, S.", "1/2-1/2", 2405, 2451, "2025.06.11",
             "[Annotator \"S. Haddad\"]\n[Source \"Club bulletin\"]\n[WhiteTeam \"Lutece\"]\n"),
        game("Martin, L.", "Rossi, A.", "0-1", 2312, 0, "2024.11.02", "[Annotator \"Haddad, S.\"]\n")};
    auto db = database("names-lists", std::move(games));
    JobProgress progress;
    std::atomic<bool> cancel{false};
    auto annotators = listNames(*db->snapshot(), NameKind::Annotator, progress, cancel);
    REQUIRE(annotators.size() == 2);
    CHECK(annotators[0].name == "Haddad, S.");
    CHECK(annotators[0].games == std::vector<GameId>{0, 2});
    CHECK(annotators[0].last == packDate("2025.03.14"));
    CHECK(annotators[1].name == "S. Haddad");
    const auto sources = listNames(*db->snapshot(), NameKind::Source, progress, cancel);
    REQUIRE(sources.size() == 1);
    CHECK(sources[0].games.size() == 2);
    const auto teams = listNames(*db->snapshot(), NameKind::Team, progress, cancel);
    REQUIRE(teams.size() == 2);
    CHECK(teams[0].name == "Lutece");
    CHECK(teams[0].games == std::vector<GameId>{0, 1});

    db->setDeleted(std::vector<GameId>{2}, true);
    annotators = listNames(*db->snapshot(), NameKind::Annotator, progress, cancel);
    CHECK(annotators[0].games == std::vector<GameId>{0});
}

TEST_CASE("name lists: the players with their games, score, ratings and years") {
    auto db = database("names-players", {game("Haddad, S.", "Rossi, A.", "1-0", 2450, 2400, "2025.03.14", ""),
                                         game("Rossi, A.", "Haddad, S.", "1/2-1/2", 2405, 2451, "2025.06.11", ""),
                                         game("Martin, L.", "Rossi, A.", "0-1", 2312, 0, "2023.11.02", "")});
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto players = listPlayers(*db->snapshot(), progress, cancel);
    REQUIRE(players.size() == 3);
    CHECK(players[0].name == "Rossi, A.");
    CHECK(players[0].games == 3);
    CHECK(players[0].points == doctest::Approx(1.5));  // a loss, a draw, a win
    CHECK(players[0].elo_min == 2400);
    CHECK(players[0].elo_max == 2405);
    CHECK(players[0].first_year == 2023);
    CHECK(players[0].last_year == 2025);
    CHECK(players[0].ids == std::vector<GameId>{0, 1, 2});
    CHECK(players[1].name == "Haddad, S.");
    CHECK(players[1].points == doctest::Approx(1.5));
}

TEST_CASE("header edit: tags kept, set or cleared; ratings from the table of names near the game's date") {
    auto db = database("names-edit",
                       {game("Haddad, S.", "Rossi, A.", "1-0", 0, 2390, "2025.03.14", "[WhiteTeam \"Vincennes\"]\n"),
                        game("Haddad, S.", "Rossi, A.", "1-0", 0, 0, "2019.03.14", "")});
    const auto snap = db->snapshot();
    // The table of names: Haddad matched with FIDE's list of March 2025.
    Player haddad;
    haddad.name     = "Haddad, S.";
    haddad.standard = 2451;
    haddad.list     = "2025-03";
    for (uint32_t id = 0; id < snap->names(); ++id)
        if (snap->name(id) == "Haddad, S.") haddad.spellings.push_back(id);
    db->setPlayers(PlayerTable({haddad}));
    const auto rating = ratingsOf(*db->snapshot());

    HeaderEdit edit;
    edit.fields  = {{"Event", HeaderEdit::Mode::Set, "Open de Paris 2025"},
                    {"Site", HeaderEdit::Mode::Keep, ""},
                    {"WhiteTeam", HeaderEdit::Mode::Clear, ""}};
    edit.ratings = HeaderEdit::Ratings::FromTable;
    CHECK_FALSE(edit.empty());
    auto g            = db->snapshot()->game(0);
    const auto before = g;
    CHECK(applyHeaderEdit(g, edit, rating));
    CHECK(tag(g, "Event") == "Open de Paris 2025");
    CHECK(tag(g, "Site") == "Paris");
    CHECK(tag(g, "WhiteTeam").empty());
    CHECK(tag(g, "WhiteElo") == "2451");
    CHECK(tag(g, "BlackElo") == "2390");  // Rossi not in the table: left
    const auto changes = headerChanges(before, g);
    CHECK(changes.size() == 3);  // Event, WhiteElo, WhiteTeam

    // Six years before the list: no rating set.
    auto old = db->snapshot()->game(1);
    HeaderEdit ratings_only;
    ratings_only.ratings = HeaderEdit::Ratings::FromTable;
    CHECK_FALSE(applyHeaderEdit(old, ratings_only, rating));

    HeaderEdit clear;
    clear.ratings = HeaderEdit::Ratings::Clear;
    CHECK(applyHeaderEdit(g, clear, rating));
    CHECK(tag(g, "WhiteElo").empty());
    CHECK(tag(g, "BlackElo").empty());
    CHECK(HeaderEdit{}.empty());
}
