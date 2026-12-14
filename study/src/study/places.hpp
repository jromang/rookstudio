#pragma once

// Where games were played (#225, mockup M32, board "Players"): a game's country read from its Site tag (a FIDE or IOC
// code at its end, "Cappelle-la-Grande FRA", or a country's name, "Wijk aan Zee, Netherlands"), else from its event's
// country (the EventCountry tag of the event's games); and the countries drawn by the program from Natural Earth's
// "Admin 0 - Countries" at 1:110m (public domain), shipped with it (study/data/countries-110m.txt, made by
// tools/make_world_map.py from Natural Earth's download): no tile, nothing asked online.
//
// A country is named by its code on the map (Natural Earth's ADM0_A3: "FRA", "DEU", "GBR"); FIDE's federations map to
// those (GER to DEU; ENG, SCO and WLS to the United Kingdom, which the map draws as one). The countries too small
// for the map (Monaco, Malta, Singapore…) are points of their own. The codes of countries that no longer exist (URS,
// TCH, YUG…), FIDE's own (FID) and the internet's (INT) give no country: a game of theirs is counted without one.

#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "background.hpp"
#include "store.hpp"

namespace fcg::study {

// A FIDE federation: its code, the map's country it is part of, the country's name in English.
struct Federation {
    std::string_view fide, country, name;
};
// FIDE's federations (2026), in the order of their codes.
[[nodiscard]] std::span<const Federation> fideFederations();
[[nodiscard]] const Federation* fideFederation(std::string_view fide_code);

// A country's name in English: its federation's, else the map's; the code itself when neither knows it.
[[nodiscard]] std::string countryName(std::string_view code);

// The country a Site tag says: a FIDE (IOC) code at its end, "FRG" and "GDR" as Germany; else an ISO code at its end
// (a country of the map that is no federation's code); else a country's name at its end ("…, Netherlands") or the
// whole site ("France"), in English or as the country writes it. Empty when it says none: no site, an online one
// ("lichess.org", "https://…", "INT"), a city alone, a country that no longer exists.
[[nodiscard]] std::string siteCountry(std::string_view site);

// The map's projection, Natural Earth's (Šavrič et al., 2011): longitude and latitude in degrees to x (east) and y
// (north), about -2.7 to 2.7 and -1.4 to 1.4.
[[nodiscard]] std::array<float, 2> naturalEarth(float longitude, float latitude);

class WorldMap {
   public:
    struct Country {
        std::string code, name;
        // Its outer rings, projected (naturalEarth()), and each ring's triangles (indexes into it, three a triangle).
        std::vector<std::vector<std::array<float, 2>>> rings;
        std::vector<std::vector<uint32_t>> triangles;
        std::array<float, 4> box{};  // min x, min y, max x, max y of its rings; of its point for a point
        bool point = false;          // too small for the map: a point where it is
    };
    // The map file read (the shipped one's format), the small countries added as points. Throws std::runtime_error
    // when it is not one.
    [[nodiscard]] static WorldMap parse(std::string_view text);
    [[nodiscard]] const std::vector<Country>& countries() const noexcept { return countries_; }
    [[nodiscard]] std::optional<std::size_t> find(std::string_view code) const;
    // The country under a projected point: the smallest whose rings hold it, else a point country within `radius`.
    [[nodiscard]] std::optional<std::size_t> at(float x, float y, float radius = 0) const;
    // The same at a longitude and latitude.
    [[nodiscard]] std::optional<std::size_t> atPlace(float longitude, float latitude) const;
    // The points of the rings, all countries together.
    [[nodiscard]] std::size_t points() const noexcept { return points_; }

   private:
    std::vector<Country> countries_;  // the largest first, the points last
    std::unordered_map<std::string, std::size_t> by_code_;
    std::size_t points_ = 0;
};
// The map shipped with the program, read once.
[[nodiscard]] const WorldMap& worldMap();
// Its file as shipped: for the tests.
[[nodiscard]] std::string_view worldMapText();

// The triangles of a simple polygon (ear clipping), indexes into its points, three a triangle; its points in either
// order. Empty for fewer than three points.
[[nodiscard]] std::vector<uint32_t> triangulate(const std::vector<std::array<float, 2>>& polygon);

// The countries of a database's games, read from their sites, each site and event read once.
class PlaceReader {
   public:
    explicit PlaceReader(const Snapshot& snapshot) : snapshot_(&snapshot) {}
    // A game's country code; empty when its site and its event say none.
    [[nodiscard]] const std::string& country(GameId id);

   private:
    const Snapshot* snapshot_;
    std::unordered_map<uint32_t, std::string> sites_, events_;
};

inline constexpr uint8_t NO_PLACE = 255;

// The countries of all the games of a snapshot (those deleted left out).
struct Places {
    std::vector<std::string> countries;  // the codes met, the most games first
    std::vector<uint64_t> games;         // by country
    std::vector<uint8_t> of;             // by game: its country's index in `countries`, NO_PLACE when none
    uint64_t total = 0, without = 0;     // the games read, and those without a country
    bool cancelled = false;
    // The games of a country, in their order.
    [[nodiscard]] std::vector<GameId> gamesOf(std::size_t country) const;
};
[[nodiscard]] Places placesOf(const Snapshot& snapshot, JobProgress& progress, const std::atomic<bool>& cancel);

}  // namespace fcg::study
