// Where games were played (#225): a game's country read from its Site (a code at its end, a country's name), else
// from its event's country; the map shipped with the program read, a country found under a point; the countries of a
// database's games counted. The sites and games are of our own making.
#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include <study/import.hpp>
#include <study/places.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;

TEST_CASE("places: FIDE's federations, each a country of the map or a point, in the order of their codes") {
    const auto feds = fideFederations();
    CHECK(feds.size() >= 200);
    CHECK(std::is_sorted(feds.begin(), feds.end(), [](const auto& a, const auto& b) { return a.fide < b.fide; }));
    REQUIRE(fideFederation("GER") != nullptr);
    CHECK(fideFederation("GER")->country == "DEU");
    CHECK(fideFederation("ENG")->country == "GBR");
    CHECK(fideFederation("XYZ") == nullptr);
    // Every federation with a country of today is on the map, as rings or as a point.
    const auto& map = worldMap();
    std::vector<std::string> missing;
    for (const auto& f : feds)
        if (!f.country.empty() && !map.find(f.country)) missing.emplace_back(f.fide);
    CHECK(missing.empty());
    CHECK(countryName("DEU") == "Germany");
    CHECK(countryName("GBR") == "United Kingdom");  // England, Scotland and Wales together
    CHECK(countryName("MCO") == "Monaco");          // a point
    CHECK(countryName("GRL") == "Greenland");       // the map's name: no federation's
}

TEST_CASE("places: a site's country, from a code at its end or a country's name") {
    CHECK(siteCountry("Cappelle-la-Grande FRA") == "FRA");
    CHECK(siteCountry("Wijk aan Zee NED") == "NLD");
    CHECK(siteCountry("Bad Wiessee GER") == "DEU");
    CHECK(siteCountry("London (ENG)") == "GBR");
    CHECK(siteCountry("Saint Louis, MO USA") == "USA");
    CHECK(siteCountry("Biel SUI") == "CHE");
    CHECK(siteCountry("Monte Carlo MNC") == "MCO");
    CHECK(siteCountry("Bonn FRG") == "DEU");
    CHECK(siteCountry("Lisboa PRT") == "PRT");  // an ISO code that is no federation's
    CHECK(siteCountry("Wijk aan Zee, Netherlands") == "NLD");
    CHECK(siteCountry("Paris, France") == "FRA");
    CHECK(siteCountry("France") == "FRA");
    CHECK(siteCountry("Reykjavik (Iceland)") == "ISL");
    CHECK(siteCountry("Linares, España") == "ESP");
    CHECK(siteCountry("Zürich, Schweiz") == "CHE");
    CHECK(siteCountry("Hastings England") == "GBR");
    // Nothing: no site, online, a city alone, a country that no longer exists, an unknown code.
    CHECK(siteCountry("").empty());
    CHECK(siteCountry("?").empty());
    CHECK(siteCountry("https://lichess.org/abcdefgh").empty());
    CHECK(siteCountry("lichess.org").empty());
    CHECK(siteCountry("Chess.com").empty());
    CHECK(siteCountry("Moscow").empty());
    CHECK(siteCountry("Moscow URS").empty());
    CHECK(siteCountry("Belgrade YUG").empty());
    CHECK(siteCountry("Internet INT").empty());
    CHECK(siteCountry("Open NYC").empty());
}

TEST_CASE("places: the map shipped read, each country under a point of its own") {
    const auto& map = worldMap();
    CHECK(map.countries().size() > 170);
    CHECK(map.points() > 9000);
    CHECK(worldMapText().size() > 90000);
    CHECK(worldMapText().substr(0, 16) == "# Natural Earth,");
    struct Place {
        float longitude, latitude;
        const char* country;
    };
    for (const auto& [lon, lat, country] :
         {Place{2.35f, 48.86f, "FRA"}, Place{13.40f, 52.52f, "DEU"}, Place{-0.13f, 51.51f, "GBR"},
          Place{4.90f, 52.37f, "NLD"}, Place{37.62f, 55.75f, "RUS"}, Place{-98.0f, 38.5f, "USA"},
          Place{116.4f, 39.9f, "CHN"}, Place{28.3f, -29.5f, "LSO"},  // in ZAF
          Place{28.0f, -26.2f, "ZAF"}, Place{-58.4f, -34.6f, "ARG"}, Place{7.42f, 43.74f, "MCO"},
          Place{14.51f, 35.90f, "MLT"}}) {
        CAPTURE(country);
        const auto found = map.atPlace(lon, lat);
        REQUIRE(found);
        CHECK(map.countries()[*found].code == country);
    }
    CHECK_FALSE(map.atPlace(-30.0f, 40.0f));    // the Atlantic
    CHECK_FALSE(map.atPlace(-140.0f, -30.0f));  // the Pacific
    // Each ring's triangles cover it: their area is the ring's.
    for (const auto& c : map.countries()) {
        CHECK(c.rings.size() == c.triangles.size());
        for (std::size_t r = 0; r < c.rings.size(); ++r) {
            const auto& ring = c.rings[r];
            double area      = 0;
            for (std::size_t i = 0; i < ring.size(); ++i) {
                const auto& a = ring[i];
                const auto& b = ring[(i + 1) % ring.size()];
                area += static_cast<double>(a[0]) * b[1] - static_cast<double>(b[0]) * a[1];
            }
            double covered = 0;
            for (std::size_t t = 0; t + 2 < c.triangles[r].size(); t += 3) {
                const auto& a = ring[c.triangles[r][t]];
                const auto& b = ring[c.triangles[r][t + 1]];
                const auto& d = ring[c.triangles[r][t + 2]];
                covered += std::abs((b[0] - a[0]) * (d[1] - a[1]) - (b[1] - a[1]) * (d[0] - a[0]));
            }
            CAPTURE(c.code);
            CHECK(covered == doctest::Approx(std::abs(area)).epsilon(0.01));
        }
    }
}

TEST_CASE("places: a map of our own read, a ring and a point; what is not a map refused") {
    const auto map = WorldMap::parse(
        "# ours\nAAA Square land\n 0,0 1000,0 1000,1000 0,1000\nBBB Inner\n 400,400 600,400 "
        "600,600 400,600\n");
    REQUIRE(map.countries().size() >= 2);
    CHECK(map.countries()[*map.find("AAA")].name == "Square land");
    CHECK(map.countries()[*map.atPlace(1.0f, 1.0f)].code == "AAA");
    CHECK(map.countries()[*map.atPlace(5.0f, 5.0f)].code == "BBB");  // the smaller one inside the larger
    CHECK_FALSE(map.atPlace(20.0f, 5.0f));
    // The small countries come as points.
    REQUIRE(map.find("SGP"));
    CHECK(map.countries()[*map.find("SGP")].point);
    CHECK_THROWS((void)WorldMap::parse("nothing"));
    CHECK_THROWS((void)WorldMap::parse(" 1,2 3,4 5,6\n"));
    CHECK_THROWS((void)WorldMap::parse("AAA x\n 1;2 3,4 5,6\n"));
    // A concave ring cut into its triangles: an L.
    const std::vector<std::array<float, 2>> l{{0, 0}, {2, 0}, {2, 1}, {1, 1}, {1, 2}, {0, 2}};
    CHECK(triangulate(l).size() == 12);
    CHECK(triangulate({{0, 0}, {1, 0}}).empty());
}

TEST_CASE("places: the countries of a database's games, the site first, then the event's country") {
    const auto game = [](const std::string& site, const std::string& event, const std::string& extra) {
        ImportedGame g;
        const auto text = "[Event \"" + event + "\"]\n[Site \"" + site + "\"]\n[White \"A\"]\n[Black \"B\"]\n" + extra +
                          "[Result \"1-0\"]\n\n1. e4 e5 1-0\n";
        REQUIRE(readImportedGame(text, g));
        return g;
    };
    std::vector<ImportedGame> games;
    games.push_back(game("Cappelle-la-Grande FRA", "Open", ""));
    games.push_back(game("Paris, France", "Open B", ""));
    games.push_back(game("Wijk aan Zee NED", "Masters", ""));
    games.push_back(game("?", "Club league", "[EventCountry \"BEL\"]\n"));
    games.push_back(game("?", "Club league", ""));  // its event's country, read from the first game
    games.push_back(game("lichess.org", "Rated blitz game", ""));
    games.push_back(game("Moscow URS", "Championship", ""));
    const auto db       = database("places-db", std::move(games));
    const auto snapshot = db->snapshot();
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto places = placesOf(*snapshot, progress, cancel);
    CHECK(places.total == 7);
    CHECK(places.without == 2);
    REQUIRE(places.countries.size() == 3);
    CHECK(places.countries[0] == "FRA");
    CHECK(places.games[0] == 2);
    CHECK(std::set<std::string>(places.countries.begin() + 1, places.countries.end()) ==
          std::set<std::string>{"NLD", "BEL"});
    CHECK(places.gamesOf(0) == std::vector<GameId>{0, 1});
    REQUIRE(places.of.size() == 7);
    CHECK(places.of[5] == NO_PLACE);
    CHECK(places.countries[places.of[4]] == "BEL");
    CHECK(progress.done == 7);
    cancel = true;
    CHECK(placesOf(*snapshot, progress, cancel).cancelled);

    PlaceReader reader(*snapshot);
    CHECK(reader.country(2) == "NLD");
    CHECK(reader.country(6).empty());
    CHECK(reader.country(99).empty());
}
