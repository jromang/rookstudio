#include <doctest/doctest.hpp>

#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>

#include <chess.hpp>
#include <study/puzzles.hpp>

#include "puzzle_race.hpp"
#include "test_support.hpp"

using namespace fcg;
using fcg::test::ScratchDir;
namespace fs = std::filesystem;

namespace {

// Puzzles of our own, one each `step` rating points from `first`: a few random moves from the start, then two moves.
std::vector<std::string> lines(std::size_t n, int first, int step) {
    std::mt19937 rng(7);
    std::vector<std::string> out;
    for (std::size_t i = 0; out.size() < n; ++i) {
        chess::Board board;
        for (int ply = 0; ply < 6 + static_cast<int>(rng() % 20); ++ply) {
            chess::Movelist moves;
            chess::movegen::legalmoves(moves, board);
            if (moves.empty()) break;
            board.makeMove(moves[static_cast<int>(rng() % static_cast<uint32_t>(moves.size()))]);
        }
        const auto fen = board.getFen();
        std::string moves;
        for (int k = 0; k < 2; ++k) {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (legal.empty()) break;
            const auto m = legal[static_cast<int>(rng() % static_cast<uint32_t>(legal.size()))];
            moves += (moves.empty() ? "" : " ") + chess::uci::moveToUci(m);
            board.makeMove(m);
        }
        if (moves.find(' ') == std::string::npos) continue;
        const auto id = fmt::format("p{:04}", out.size());
        out.push_back(fmt::format("{},{},{},{},75,90,500,fork short,https://lichess.org/abcdefgh#10,,", id, fen, moves,
                                  first + step * static_cast<int>(out.size())));
    }
    return out;
}

fs::path storeOf(const fs::path& folder, const std::vector<std::string>& puzzles) {
    study::PuzzleBuilder builder(folder / "build");
    builder.line("PuzzleId,FEN,Moves,Rating,RatingDeviation,Popularity,NbPlays,Themes,GameUrl,OpeningTags,DailyDate");
    for (const auto& l : puzzles) builder.line(l);
    const auto store = folder / "store.bin";
    REQUIRE(builder.finish(store, "") == "");
    return store;
}

}  // namespace

TEST_CASE("races: Timed's bonus and penalty, No mistakes' one skip, the third error, the clock") {
    auto timed = startRace({RaceKind::Timed, 180});
    CHECK(timed.left == 180);
    for (int i = 0; i < 4; ++i) CHECK(raceRight(timed) == 0);
    CHECK(raceRight(timed) == RACE_BONUS);  // five right in a row
    CHECK(timed.left == 185);
    CHECK(timed.right == 5);
    CHECK(raceRight(timed) == 0);  // the streak starts again
    CHECK(raceWrong(timed) == -RACE_PENALTY);
    CHECK(timed.left == 175);
    CHECK(timed.streak == 0);
    CHECK_FALSE(timed.over());  // a mistake does not end it
    CHECK_FALSE(raceSkip(timed));
    raceTick(timed, 170);
    CHECK_FALSE(timed.over());
    raceTick(timed, 6);
    CHECK(timed.end == RaceState::End::Time);
    CHECK(timed.left == 0);
    CHECK(raceRight(timed) == 0);
    CHECK(timed.right == 6);  // nothing counts once over

    // A penalty that takes the last seconds ends it too.
    auto short_one = startRace({RaceKind::Timed, 180});
    raceTick(short_one, 175);
    raceWrong(short_one);
    CHECK(short_one.end == RaceState::End::Time);

    // No mistakes: no clock whatever was asked, one skip, the first mistake ends it.
    auto streak = startRace({RaceKind::NoMistakes, 300});
    CHECK_FALSE(streak.clock());
    raceTick(streak, 1000);
    CHECK_FALSE(streak.over());
    CHECK(raceSkip(streak));
    CHECK_FALSE(raceSkip(streak));
    for (int i = 0; i < 7; ++i) CHECK(raceRight(streak) == 0);  // no bonus without a clock
    CHECK(raceWrong(streak) == 0);
    CHECK(streak.end == RaceState::End::Mistakes);
    CHECK(streak.right == 7);

    // Three errors, without a clock or with one.
    auto three = startRace({RaceKind::ThreeErrors, 0});
    raceWrong(three);
    raceRight(three);
    raceWrong(three);
    CHECK_FALSE(three.over());
    raceWrong(three);
    CHECK(three.end == RaceState::End::Mistakes);
    auto three_timed = startRace({RaceKind::ThreeErrors, 300});
    CHECK(raceWrong(three_timed) == 0);  // no penalty: the mistakes are the price
    raceTick(three_timed, 300);
    CHECK(three_timed.end == RaceState::End::Time);
}

TEST_CASE("races: the puzzles get harder, never twice the same, those raced this month last") {
    // The ramp: 400 below the user's rating, then 30 more each.
    CHECK(raceRating(1742, 0) == 1342);
    CHECK(raceRating(1742, 13) == 1732);  // the 14th about at the user's rating
    CHECK(raceRating(1742, 29) == 2212);

    const ScratchDir dir("races-pick");
    const study::PuzzleStore store(storeOf(dir.path(), lines(400, 800, 5)));  // 800 to 2795
    const auto picked = pickRacePuzzles(store, -1, 1500, 30, {}, 11);
    REQUIRE(picked.size() == 30);
    std::set<std::string> ids;
    for (std::size_t i = 0; i < picked.size(); ++i) {
        const auto p = store.puzzle(picked[i]);
        ids.insert(p.id);
        CHECK(std::abs(p.rating - raceRating(1500, i)) <= 100);
    }
    CHECK(ids.size() == picked.size());

    // The puzzles raced recently left for when nothing else is near: here everything near is recent.
    const std::set<std::string> recent(ids.begin(), ids.end());
    const auto again =
        pickRacePuzzles(store, -1, 1500, 30, [&](const std::string& id) { return recent.count(id) > 0; }, 11);
    REQUIRE(again.size() == 30);
    std::size_t reused = 0;
    for (const auto k : again) reused += recent.count(store.puzzle(k).id);
    CHECK(reused < 5);

    // A list that runs out: as many as it has.
    const ScratchDir small_dir("races-pick-small");
    const study::PuzzleStore small(storeOf(small_dir.path(), lines(12, 1400, 20)));
    CHECK(pickRacePuzzles(small, -1, 1500, 30, {}, 3).size() == 12);
}

TEST_CASE("races: the results kept, the records of a mode, clock and scope; a line of another type left out") {
    const ScratchDir dir("races-records");
    const int64_t now = 1'800'000'000;
    const int64_t day = now - 3600;  // the training day began an hour ago
    appendRaceResult(dir.path(), {"timed", 180, "", 31, now - 10 * 24 * 3600, {"a", "b"}});
    appendRaceResult(dir.path(), {"timed", 180, "", 29, now - 3 * 24 * 3600, {"c"}});
    appendRaceResult(dir.path(), {"timed", 180, "", 24, now - 600, {"d", "e"}});
    appendRaceResult(dir.path(), {"timed", 300, "", 40, now - 600, {}});
    appendRaceResult(dir.path(), {"timed", 180, "fork", 12, now - 600, {}});
    appendRaceResult(dir.path(), {"no-mistakes", 0, "", 17, now - 60, {"f"}});
    {
        std::ofstream(dir.path() / "races.jsonl", std::ios::app) << "{\"mode\":\"timed\",\"score\":\"many\"}\n";
    }
    appendRaceResult(dir.path(), {"three-errors", 300, "collection:club", 9, now - 30, {}});

    const auto results = readRaceResults(dir.path());
    REQUIRE(results.size() == 7);
    CHECK(results[6] == RaceResult{"three-errors", 300, "collection:club", 9, now - 30, {}});

    const auto three_min = raceRecords(results, "timed", 180, "", day, now);
    CHECK(three_min.ever == 31);
    CHECK(three_min.week == 29);
    CHECK(three_min.today == 24);
    CHECK(raceRecords(results, "timed", 300, "", day, now).ever == 40);
    CHECK(raceRecords(results, "timed", 180, "fork", day, now).ever == 12);
    CHECK_FALSE(raceRecords(results, "timed", 180, "pin", day, now).ever);
    CHECK(raceRecords(results, "no-mistakes", 0, "", day, now).today == 17);

    CHECK(racedSince(results, now - 30 * 24 * 3600) == std::set<std::string>{"a", "b", "c", "d", "e", "f"});
    CHECK(racedSince(results, now - 24 * 3600) == std::set<std::string>{"d", "e", "f"});
}
