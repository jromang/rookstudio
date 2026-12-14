// The themes of the games in the window (#162): each theme named with its rule, the search's Theme criterion kept with
// a search and made into the list's filter, and the games of a kept search a theme of the user's follows.

#include <doctest/doctest.hpp>

#include <atomic>
#include <cstdio>
#include <string>
#include <vector>

#include <study/imported_game.hpp>
#include <study/store.hpp>
#include <study/themes.hpp>

#include "search_fields.hpp"
#include "test_support.hpp"
#include "theme_labels.hpp"

using namespace fcg;

namespace {

study::ImportedGame game(const std::string& tags, const std::string& moves) {
    study::ImportedGame g;
    REQUIRE(study::readImportedGame(tags + "\n\n" + moves + "\n", g));
    return g;
}

}  // namespace

TEST_CASE("game themes: each theme has its name, its group's and its rule") {
    for (std::size_t t = 0; t < study::THEME_COUNT; ++t) {
        const auto theme = static_cast<study::Theme>(t);
        CHECK(std::string(themeName(theme)).size() > 2);
        CHECK(std::string(themeRule(theme)).size() > 40);
        CHECK(std::string(themeGroupName(study::themeGroup(theme))).size() > 2);
    }
    CHECK(themeNames({study::Theme::Gambit, study::Theme::Fianchetto}) == "Gambit · Fianchetto");
}

TEST_CASE("game themes: the Theme criterion kept with a search and made into the list's filter") {
    KeptSearch k;
    k.name                      = "Gambits that won";
    k.fields.more.theme         = "gambit";
    k.fields.more.theme_outcome = 1;
    const auto back             = keptSearchFrom(keptSearchJson(k));
    CHECK(back.fields.more.theme == "gambit");
    CHECK(back.fields.more.theme_outcome == 1);
    // An outcome out of range reads as either way.
    auto j                     = keptSearchJson(k);
    j["more"]["theme_outcome"] = 7;
    CHECK(keptSearchFrom(j).fields.more.theme_outcome == 2);

    study::Filter f;
    addHeaderCriteria(f, back.fields);
    CHECK(f.theme == static_cast<int>(study::Theme::Gambit));
    CHECK(f.theme_outcome == 1);
    CHECK(f.own_theme == 0);
    // One of the user's: by its id when the database has it, else a theme no game is in.
    SearchFields mine;
    mine.more.theme = "own:7";
    study::Filter g;
    addHeaderCriteria(g, mine, {3, 7});
    CHECK(g.own_theme == 7);
    CHECK(g.theme < 0);
    study::Filter h;
    addHeaderCriteria(h, mine, {3});
    CHECK(h.own_theme == ~uint32_t{0});
    // None asked: an empty filter.
    study::Filter none;
    addHeaderCriteria(none, SearchFields{});
    CHECK(none.empty());
}

TEST_CASE("game themes: the games a kept search finds, its headers and its searches together") {
    fcg::test::ScratchDir dir("fcg-themes-kept");
    auto db = study::Database::create(dir / "Kept.fcgdb");
    std::vector<study::ImportedGame> games;
    games.push_back(
        game("[White \"A\"]\n[Black \"B\"]\n[Result \"1-0\"]", "1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# 1-0"));
    games.push_back(game("[White \"C\"]\n[Black \"D\"]\n[Result \"0-1\"]", "1. d4 d5 2. c4 e6 0-1"));
    games.push_back(game("[White \"E\"]\n[Black \"F\"]\n[Result \"1-0\"]", "1. d4 d5 2. c4 dxc4 1-0"));
    db->append(std::move(games), true);
    const auto snap = db->snapshot();
    std::atomic<bool> cancel{false};
    SearchFields fields;
    fields.result = '1';
    CHECK(keptSearchGames(snap, fields, cancel) == std::vector<study::GameId>{0, 2});
    // And the text of the game: no game has comments.
    fields.more.comments = true;
    CHECK(keptSearchGames(snap, fields, cancel).empty());
    // A material at the end: White without its c-pawn after 2...dxc4.
    SearchFields material;
    material.result = '1';
    std::snprintf(material.material[0].data(), material.material[0].size(), "%s", "7");
    material.material_plies = 1;
    CHECK(keptSearchGames(snap, material, cancel) == std::vector<study::GameId>{2});
    // Cancelled: nothing.
    cancel = true;
    CHECK(keptSearchGames(snap, fields, cancel).empty());
}
