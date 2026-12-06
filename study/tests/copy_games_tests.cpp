// Games copied between databases (#156): the deleted ones passed over, those the other database has counted, the
// numbers taken kept for undoing it; and a file of positions read as games.

#include <doctest/doctest.hpp>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <vector>

#include <study/copy_games.hpp>
#include <study/epd.hpp>
#include <study/import.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using fcg::test::database;
using fcg::test::make;
using fcg::test::Spec;

TEST_CASE("copy games: the chosen ones appended in batches, deleted ones passed over, duplicates counted, undone") {
    auto from = database(
        "copy-from", make(std::vector<Spec>{{"1. e4 e5"}, {"1. d4 d5"}, {"1. c4 e5"}, {"1. Nf3 d5"}, {"1. g3 g6"}}));
    from->setDeleted(std::vector<GameId>{3}, true);
    auto to = database("copy-to", {});
    // The other database already has the second game.
    to->append({from->snapshot()->game(1)});
    REQUIRE(to->snapshot()->games() == 1);

    JobProgress progress;
    std::atomic<bool> cancel{false};
    const std::vector<GameId> ids{0, 1, 2, 3, 4, 99};
    const auto report = copyGames(*from->snapshot(), ids, *to, progress, cancel, 2);
    CHECK(report.copied == 3);      // 0, 2 and 4
    CHECK(report.duplicates == 1);  // 1, which it had
    CHECK_FALSE(report.cancelled);
    CHECK(progress.done == ids.size());
    REQUIRE_FALSE(report.added.empty());
    uint64_t in_runs = 0;
    for (const auto& [a, b] : report.added) in_runs += b - a;
    CHECK(in_runs == 3);
    CHECK(report.added.front().first == 1);  // after the game it had
    const auto snap = to->snapshot();
    CHECK(snap->games() == 4);
    CHECK(snap->game(1).moves == from->snapshot()->game(0).moves);

    // Undone: the games it took marked deleted.
    std::vector<GameId> taken;
    for (const auto& [a, b] : report.added)
        for (auto id = a; id < b; ++id) taken.push_back(id);
    to->setDeleted(taken, true);
    CHECK(to->snapshot()->games() - to->snapshot()->deletedCount() == 1);

    // Cancelled before it starts: nothing copied.
    cancel          = true;
    const auto none = copyGames(*from->snapshot(), ids, *to, progress, cancel);
    CHECK(none.cancelled);
    CHECK(none.copied == 0);
    CHECK(none.added.empty());
}

TEST_CASE("copy games: append says the number of the first game it added") {
    auto db      = database("append-first", make(std::vector<Spec>{{"1. e4 e5"}, {"1. d4 d5"}}));
    const auto a = db->append(make(std::vector<Spec>{{"1. c4 c5"}, {"1. b3 e5"}}));
    CHECK(a.added == 2);
    CHECK(a.first == 2);
    CHECK(db->snapshot()->games() == 4);
}

TEST_CASE("positions as games: an EPD line's id, comment and operations, a FEN line's counters, lines not read") {
    CHECK(positionsFile("tests.epd"));
    CHECK(positionsFile("Mes positions.FEN"));
    CHECK_FALSE(positionsFile("games.pgn"));
    CHECK_FALSE(positionsFile("noext"));

    ImportedGame g;
    REQUIRE(epdGame(
        R"(r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - bm Qxf7#; id "Scholar 1"; c0 "a mate in one";)",
        "tests", 1, g));
    CHECK(g.start_fen == "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 0 1");
    CHECK(g.plies == 0);
    std::string event;
    for (const auto& [k, v] : g.tags)
        if (k == "Event") event = v;
    CHECK(event == "Scholar 1");
    CHECK(g.annotated);
    CHECK(g.text.find("a mate in one") != std::string::npos);
    CHECK(g.text.find("bm Qxf7#") != std::string::npos);

    REQUIRE(epdGame("8/8/8/4k3/8/8/4P3/4K3 b - - 12 57", "endings", 3, g));
    CHECK(g.start_fen == "8/8/8/4k3/8/8/4P3/4K3 b - - 12 57");
    for (const auto& [k, v] : g.tags)
        if (k == "Event") event = v;
    CHECK(event == "endings 3");

    CHECK_FALSE(epdGame("", "x", 1, g));
    CHECK_FALSE(epdGame("# a comment", "x", 1, g));
    CHECK_FALSE(epdGame("not a position at all", "x", 1, g));

    const auto read =
        epdGames("8/8/8/4k3/8/8/4P3/4K3 w - -\n\nnonsense here\n4k3/8/8/8/8/8/8/4K2R w K - id \"castle\";\n", "file");
    CHECK(read.games.size() == 2);
    CHECK(read.unread == 1);
}

TEST_CASE("positions as games: an .epd file imported gives a game a position") {
    fcg::test::ScratchDir dir("epd-import");
    const auto file = dir.path() / "suite.epd";
    std::ofstream(file, std::ios::binary) << "8/8/8/4k3/8/8/4P3/4K3 w - - bm e4; id \"one\";\n"
                                             "4k3/8/8/8/8/8/8/4K2R w K - id \"two\";\n";
    ImportOptions options;
    ImportProgress progress;
    std::atomic<bool> cancel{false};
    std::vector<ImportedGame> games;
    const auto report = importGames(file, options, progress, cancel, [&](std::vector<ImportedGame>&& batch) {
        for (auto& g : batch) games.push_back(std::move(g));
    });
    CHECK(report.error.empty());
    CHECK(report.games == 2);
    REQUIRE(games.size() == 2);
    CHECK(games[1].start_fen == "4k3/8/8/8/8/8/8/4K2R w K - 0 1");
}
