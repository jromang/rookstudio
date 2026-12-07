// The views (#43, mockup M6): the three offered, a profile of the spaces read as two views, what settings.json keeps
// read back and made sound.

#include <doctest/doctest.hpp>

#include <json.hpp>

#include "views.hpp"

using namespace fcg::views;

TEST_CASE("views: the pages by their ids, the icons and colours") {
    for (const auto p : allPages()) {
        REQUIRE(pageOf(idOf(p)));
        CHECK(*pageOf(idOf(p)) == p);
    }
    CHECK(idOf(PageId::Tournaments) == "tournaments");
    CHECK_FALSE(pageOf("nowhere"));
    CHECK(iconNames().size() == 13);
    CHECK(palette().size() == 6);
}

TEST_CASE("views: the three offered, and the spaces as two of them") {
    const auto offered = proposed();
    REQUIRE(offered.size() == 3);
    // Tests: the Engines space's pages, in its order, its Board.
    CHECK(offered[0].pages == std::vector<PageId>{PageId::Tournaments, PageId::Engines, PageId::Books, PageId::Board,
                                                  PageId::Suites, PageId::Ratings, PageId::Log, PageId::Settings});
    CHECK_FALSE(offered[0].study_board);
    // Study: the Chess space's, the study's Board.
    CHECK(offered[1].pages == std::vector<PageId>{PageId::Home, PageId::Board, PageId::Databases, PageId::Openings,
                                                  PageId::Training, PageId::Play, PageId::Lichess, PageId::Engines,
                                                  PageId::Settings});
    CHECK(offered[1].study_board);
    // Everything: every page.
    CHECK(offered[2].pages.size() == allPages().size());
    for (const auto& v : offered) CHECK(v.holds(PageId::Settings));
    const auto spaces = fromSpaces();
    REQUIRE(spaces.size() == 2);
    CHECK(spaces[0] == offered[0]);
    CHECK(spaces[1] == offered[1]);
}

TEST_CASE("views: kept in settings.json and read back, made sound") {
    auto views      = proposed();
    views[1].name   = "Prep";
    views[1].icon   = "crown";
    views[1].colour = 3;
    const auto read = fromJson(toJson(views));
    REQUIRE(read);
    CHECK(*read == views);

    // What a hand or an older version left: unknown pages out, each once, Settings added, a name, a known icon and
    // colour, three views at most.
    const auto odd  = nlohmann::json::parse(R"([
        {"name": "", "icon": "dragon", "colour": 9, "pages": ["board", "board", "nowhere", 3], "board": "engines"},
        {"name": "B", "pages": ["home"]}, {"name": "C"}, {"name": "D"}])");
    const auto made = fromJson(odd);
    REQUIRE(made);
    REQUIRE(made->size() == 3);
    const auto& first = made->front();
    CHECK_FALSE(first.name.empty());
    CHECK(first.icon == "flask");
    CHECK(first.colour == 5);
    CHECK(first.pages == std::vector<PageId>{PageId::Board, PageId::Settings});
    CHECK_FALSE(first.study_board);
    CHECK((*made)[1].study_board);
    CHECK((*made)[2].pages == std::vector<PageId>{PageId::Settings});
    // Nothing to read.
    CHECK_FALSE(fromJson(nlohmann::json::object()));
    CHECK_FALSE(fromJson(nlohmann::json::array()));
}

TEST_CASE("views: the study Board's layout and its shares, kept per view (#191)") {
    auto views = proposed();
    // By default: one tab at a time, the notation above the analysis in a view with the Analysis page.
    CHECK(views[1].layout() == BoardLayout::Tabs);
    CHECK(analysisView().layout() == BoardLayout::Stack);
    // Nothing is written for a view that kept its defaults: a profile of before reads as it was.
    auto json = toJson(views);
    CHECK_FALSE(json[1].contains("board_layout"));
    CHECK_FALSE(json[1].contains("board_split"));

    views[1].board_layout = BoardLayout::Middle;
    views[1].board_split  = 0.3f;
    views[1].board_side   = 0.45f;
    views[2].board_layout = BoardLayout::Side;
    views[2].overlays     = 0b101;  // the overlays on (#194)
    json                  = toJson(views);
    CHECK(json[2]["overlays"] == 5);
    CHECK(json[1]["board_layout"] == "middle");
    const auto back = fromJson(json);
    REQUIRE(back);
    CHECK(*back == views);
    CHECK((*back)[0].layout() == BoardLayout::Tabs);

    // Shares beyond what leaves each panel room, or of another kind, made sound; an unknown layout is the default.
    json[1]["board_split"]  = 2.0;
    json[1]["board_side"]   = -1;
    json[2]["board_layout"] = "sideways";
    json[2]["board_split"]  = "half";
    const auto sound        = fromJson(json);
    REQUIRE(sound);
    CHECK((*sound)[1].board_split == doctest::Approx(0.85f));
    CHECK((*sound)[1].board_side == 0.0f);
    CHECK((*sound)[2].board_layout == BoardLayout::Default);
    CHECK((*sound)[2].board_split == 0.5f);
    for (const auto l : {BoardLayout::Tabs, BoardLayout::Stack, BoardLayout::Side, BoardLayout::Middle})
        CHECK(layoutOf(idOf(l)) == l);
}
