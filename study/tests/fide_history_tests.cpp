// A FIDE player's rating month by month (#225): Lichess's points read (a run given by its first and last months),
// FIDE's calendar of lists, the curve's gaps, the months of the lists downloaded since merged under Lichess's, kept in
// the profile; and FIDE's list browsed: the month before kept in short, the changes, the rises and the chips. The
// players and their ratings are invented: FIDE's own list is never part of the tests.
#include <doctest/doctest.hpp>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <study/fide_history.hpp>
#include <study/fide_list.hpp>
#include <study/query.hpp>

using namespace fcg::study;
namespace fs = std::filesystem;

TEST_CASE("fide history: FIDE's calendar of lists, twice a year, four times, six times, then every month") {
    CHECK(fideListMonth(199901));
    CHECK(fideListMonth(199907));
    CHECK_FALSE(fideListMonth(199904));
    CHECK(fideListMonth(200104));
    CHECK_FALSE(fideListMonth(200105));
    CHECK(fideListMonth(200907));
    CHECK_FALSE(fideListMonth(200908));
    CHECK(fideListMonth(201205));
    CHECK_FALSE(fideListMonth(201206));
    CHECK(fideListMonth(201208));
    CHECK(fideListMonth(202612));
    CHECK_FALSE(fideListMonth(202613));
    CHECK(nextFideListMonth(200101) == 200104);
    CHECK(nextFideListMonth(200904) == 200907);
    CHECK(nextFideListMonth(200907) == 200909);
    CHECK(nextFideListMonth(201205) == 201207);
    CHECK(nextFideListMonth(202612) == 202701);
    CHECK(fideMonthOf("2026-12") == 202612);
    CHECK(fideMonthOf("2026-13") == 0);
    CHECK(fideMonthOf("soon") == 0);
}

TEST_CASE("fide history: Lichess's points read, a run filled, a missing month a gap") {
    // An invented player: quarterly 2008, bimonthly 2010, then monthly with a run and a month Lichess lacks.
    const std::vector<int64_t> points{2008012300, 2008042320, 2010012400, 2010052400,  // a run: 2010-03 at 2400 too
                                      2026012500, 2026042500,                          // 2026-02, -03 at 2500
                                      2026062510, 2026072505, 9999,       -1};         // 2026-05 missing
    const auto months = fideMonthsOfPoints(points);
    CHECK(months.at(201003) == 2400);
    CHECK(months.at(202602) == 2500);
    CHECK(months.at(202603) == 2500);
    CHECK(months.count(202605) == 0);
    CHECK(months.count(201002) == 0);  // no list that month
    CHECK(months.size() == 11);
    const auto lines = fideCurveLines(months);
    // 2008-01, 2008-04 | 2010-01 … 2010-05 | 2026-01 … 2026-04 | 2026-06, 2026-07
    REQUIRE(lines.size() == 4);
    CHECK(lines[0].size() == 2);
    CHECK(lines[1].size() == 3);
    CHECK(lines[2].size() == 4);
    CHECK(lines[3].front() == std::make_pair(202606, 2510));
    CHECK(fideCurveLines({}).empty());
}

TEST_CASE("fide history: the lists' months under Lichess's, kept in the profile and read again") {
    const auto file = fs::temp_directory_path() / "fide-history" / "fide-history.json";
    fs::remove_all(file.parent_path());
    FideHistory h;
    h.id        = 90000001;
    h.asked     = 1796000000;
    h.points[0] = {2026102400, 2026112410};
    h.points[2] = {2026112300};
    // A list's month: where Lichess gave none, kept; where it gave one, Lichess's stays.
    CHECK(h.addListMonth(202612, {2425, 0, 2290}));
    CHECK_FALSE(h.addListMonth(202611, {2399, 0, 0}));
    CHECK_FALSE(h.addListMonth(202612, {2425, 0, 2290}));  // nothing new
    CHECK(h.merged(0).at(202611) == 2410);
    CHECK(h.merged(0).at(202612) == 2425);
    CHECK(h.merged(2).at(202612) == 2290);
    CHECK(h.merged(1).empty());
    REQUIRE(h.span());
    CHECK(*h.span() == std::make_pair(202610, 202612));
    {
        FideHistories kept(file);
        CHECK(kept.byId(90000001) == nullptr);
        kept.keep(h);
        // Lichess asked again later: its answer, the lists' months it lacks kept.
        FideHistory again = h;
        again.lists       = {};
        again.points[0]   = {2026102400, 2026112410};
        kept.keep(again);
        CHECK(kept.byId(90000001)->merged(0).at(202612) == 2425);
        // A list downloaded since: the month added to each history of a player it has.
        CHECK(kept.addListMonth(202701, [](int64_t id) -> std::optional<std::array<int, FIDE_SPEEDS>> {
            if (id == 90000001) return std::array<int, FIDE_SPEEDS>{2433, 2300, 0};
            return std::nullopt;
        }));
        kept.save();
    }
    const FideHistories read(file);
    REQUIRE(read.byId(90000001) != nullptr);
    const auto& r = *read.byId(90000001);
    CHECK(r.asked == 1796000000);
    CHECK(r.merged(0).at(202611) == 2410);
    CHECK(r.merged(0).at(202701) == 2433);
    CHECK(r.merged(1).at(202701) == 2300);
    // A file that does not read: none.
    {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out << "{\"players\": [";
    }
    CHECK(FideHistories(file).size() == 0);
}

namespace {

constexpr std::size_t WIDTHS[] = {15, 61, 4, 4, 5, 5, 15, 4, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4};

std::string row(const std::vector<std::string>& values) {
    std::string out;
    for (std::size_t c = 0; c < values.size(); ++c) {
        auto v = values[c];
        v.resize(std::max(v.size(), WIDTHS[c]), ' ');
        out += v;
    }
    return out + "\r\n";
}

std::string player(const std::string& id, const std::string& name, const std::string& fed, const std::string& sex,
                   const std::string& title, int standard, int rapid, int blitz, int born,
                   const std::string& flag = "") {
    return row({id, name, fed, sex, title, "", "", "", std::to_string(standard), "0", "20", std::to_string(rapid), "0",
                "20", std::to_string(blitz), "0", "20", std::to_string(born), flag});
}

fs::path writeList(const std::string& name, const std::string& players) {
    const auto file = fs::temp_directory_path() / name;
    std::ofstream out(file, std::ios::binary);
    out << row({"ID Number", "Name", "Fed", "Sex", "Tit", "WTit", "OTit", "FOA", "SRtng", "SGm", "SK", "RRtng", "RGm",
                "Rk", "BRtng", "BGm", "BK", "B-day", "Flag"})
        << players;
    return file;
}

FideList prepared(const std::string& name, const std::string& month, const std::string& players) {
    FidePrepareProgress progress;
    std::atomic<bool> cancel{false};
    const auto out = fs::temp_directory_path() / "fide-browse" / (name + ".bin");
    (void)prepareFideList(writeList(name + ".txt", players), out, month, progress, cancel);
    return FideList(out);
}

}  // namespace

TEST_CASE("fide list browsed: the month before in short, the change of a month, the chips and the rises") {
    // November: our invented players.
    const auto november = prepared("nov", "2026-11",
                                   player("91000001", "Laurent, Hugo", "FRA", "M", "IM", 2456, 2431, 2502, 2007) +
                                       player("91000002", "Benali, Sami", "FRA", "M", "FM", 2361, 2350, 0, 2008) +
                                       player("91000003", "Petit, Lea", "FRA", "F", "", 2351, 0, 2318, 2006, "w") +
                                       player("91000004", "Garnier, Tom", "FRA", "M", "FM", 2295, 0, 0, 1960) +
                                       player("91000005", "Old, Timer", "FRA", "M", "", 2100, 0, 0, 1955, "i") +
                                       player("91000006", "Svensson, Ann", "SWE", "F", "WFM", 2200, 0, 0, 1990, "w") +
                                       player("91000009", "Unrated, Nobody", "FRA", "M", "", 0, 0, 0, 2000));
    const auto previous_file = fs::temp_directory_path() / "fide-browse" / "previous.bin";
    writeFidePrevious(november, previous_file);
    const FidePrevious previous(previous_file);
    CHECK(previous.month() == "2026-11");
    CHECK(previous.size() == 6);  // the unrated one left out
    // Each: the id's gap (4 bytes for the first, 1 after), the speeds, the ratings.
    CHECK(fs::file_size(previous_file) == 20 + (4 + 1 + 6) + (1 + 1 + 4) + (1 + 1 + 4) + (1 + 1 + 2) * 2 + (1 + 1 + 2));
    REQUIRE(previous.ratings(91000003));
    CHECK((*previous.ratings(91000003))[2] == 2318);
    CHECK_FALSE(previous.ratings(91000009));
    CHECK_THROWS((void)FidePrevious(writeList("not-previous.txt", "")));

    // December.
    const auto december = prepared("dec", "2026-12",
                                   player("91000001", "Laurent, Hugo", "FRA", "M", "IM", 2468, 2431, 2502, 2007) +
                                       player("91000002", "Benali, Sami", "FRA", "M", "FM", 2392, 2350, 0, 2008) +
                                       player("91000003", "Petit, Lea", "FRA", "F", "WIM", 2351, 0, 2318, 2006, "w") +
                                       player("91000004", "Garnier, Tom", "FRA", "M", "FM", 2287, 0, 0, 1960) +
                                       player("91000005", "Old, Timer", "FRA", "M", "", 2100, 0, 0, 1955, "i") +
                                       player("91000006", "Svensson, Ann", "SWE", "F", "WFM", 2210, 0, 0, 1990, "w") +
                                       player("91000007", "Faure, Noe", "FRA", "M", "CM", 2281, 2240, 0, 1961) +
                                       player("91000008", "Rousseau, Anais", "FRA", "F", "WFM", 2296, 0, 0, 2010, "w"));
    const auto row0     = december.row(*december.byId(91000003));
    CHECK(row0.woman);
    CHECK(FideList::titleName(row0.title) == "WIM");
    CHECK(december.federations()[row0.federation] == "FRA");

    FideBrowseQuery q;
    auto rows = browseFideList(december, &previous, q);
    // The active players rated in standard, the highest first; the inactive one left out.
    REQUIRE(rows.size() == 7);
    CHECK(december.row(rows[0].index).id == 91000001);
    CHECK(rows[0].rating == 2468);
    CHECK(rows[0].known);
    CHECK(rows[0].change == 12);
    const auto of = [&](uint32_t id) {
        for (const auto& r : rows)
            if (december.row(r.index).id == id) return r;
        FAIL("not listed");
        return FideBrowseRow{};
    };
    CHECK(of(91000004).change == -8);
    CHECK_FALSE(of(91000007).known);  // new this month

    q.federation = "FRA";
    rows         = browseFideList(december, &previous, q);
    CHECK(rows.size() == 6);
    q.women = true;
    rows    = browseFideList(december, &previous, q);
    CHECK(rows.size() == 2);
    q.women = false;
    q.age   = FideAge::Juniors;  // born in 2006 or later for the list of 2026
    rows    = browseFideList(december, &previous, q);
    CHECK(rows.size() == 4);
    q.age = FideAge::Seniors65;  // born in 1961 or before
    rows  = browseFideList(december, &previous, q);
    REQUIRE(rows.size() == 2);
    q.age = FideAge::Seniors50;
    CHECK(browseFideList(december, &previous, q).size() == 2);
    q.age   = FideAge::Any;
    q.rises = true;  // France's biggest rise first; the new players left out
    rows    = browseFideList(december, &previous, q);
    REQUIRE(rows.size() == 4);
    CHECK(december.row(rows[0].index).id == 91000002);
    CHECK(rows[0].change == 31);
    CHECK(rows.back().change == -8);
    // Without the month before: no change known, the rises not given.
    rows = browseFideList(december, nullptr, q);
    CHECK(rows.size() == 6);
    CHECK_FALSE(rows[0].known);
    q.rises = false;
    q.speed = 2;  // blitz
    rows    = browseFideList(december, &previous, q);
    REQUIRE(rows.size() == 2);
    CHECK(rows[0].rating == 2502);
    q.speed = 0;
    q.name  = foldText("rousseau");
    rows    = browseFideList(december, &previous, q);
    REQUIRE(rows.size() == 1);
    CHECK(december.row(rows[0].index).id == 91000008);
    q.name       = {};
    q.federation = "XYZ";
    CHECK(browseFideList(december, &previous, q).empty());
    std::atomic<bool> cancel{true};
    q.federation = {};
    CHECK(browseFideList(december, &previous, q, &cancel).empty());
    CHECK(fideJunior(2006, 2026));
    CHECK_FALSE(fideJunior(2005, 2026));
    CHECK_FALSE(fideJunior(0, 2026));
    CHECK(fideSenior(1976, 2026, 50));
    CHECK_FALSE(fideSenior(1977, 2026, 50));
}
