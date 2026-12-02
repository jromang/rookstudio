#include <doctest/doctest.hpp>

#include <algorithm>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "test_support.hpp"
#include "woodpecker.hpp"

using namespace fcg;
using fcg::test::ScratchDir;

namespace {

// A set of `n` puzzles of our own: the positions do not matter to the cycles.
WoodpeckerSet setOf(std::size_t n) {
    WoodpeckerSet set;
    set.id      = "forks";
    set.name    = "Forks";
    set.source  = "puzzles";
    set.created = 1'800'000'000;
    for (std::size_t i = 0; i < n; ++i) {
        study::Puzzle p;
        p.id     = "p" + std::to_string(i);
        p.fen    = "4k3/8/8/8/8/8/8/4K2R w K - 0 1";
        p.moves  = {"e8d8", "h1h8"};
        p.rating = 1500 + static_cast<int>(i);
        set.puzzles.push_back(p);
    }
    return set;
}

}  // namespace

TEST_CASE("woodpecker: the first cycle measures, the next aim at half its time, never under 10 s a puzzle") {
    auto set = setOf(20);
    CHECK_FALSE(set.current());
    CHECK(nextTarget(set) == 0);
    const int64_t day = 24 * 3600;

    // Cycle 1: no target; each place once, in an order of its own.
    auto& first = beginCycle(set, 1'800'000'000, 1);
    CHECK(first.target == 0);
    CHECK(std::set<std::size_t>(first.order.begin(), first.order.end()).size() == 20);
    CHECK_FALSE(cyclePace(set));  // nothing to keep pace with
    for (int i = 0; i < 20; ++i) CHECK(answerCycle(set, i != 3, 30, 1'800'003'000));
    CHECK_FALSE(set.current());
    CHECK(set.cycles[0].finished == 1'800'003'000);
    CHECK(set.cycles[0].seconds == 600);
    CHECK(set.cycles[0].rightCount() == 19);
    CHECK_FALSE(set.done);  // the first has no target to hold
    CHECK(nextCycleReady(set) == 1'800'003'000 + 2 * day);
    CHECK_FALSE(answerCycle(set, true, 1, 0));  // none under way

    // Cycle 2: half of 600 s; mixed again; ahead of its pace after half the set in a third of its time.
    auto& second = beginCycle(set, 1'800'200'000, 2);
    CHECK(second.target == 300);
    CHECK(second.order != set.cycles[0].order);
    CHECK(nextCycleReady(set) == 0);  // under way
    for (int i = 0; i < 10; ++i) answerCycle(set, true, 10, 1'800'200'100);
    const auto pace = cyclePace(set);
    REQUIRE(pace);
    CHECK(pace->first == doctest::Approx(0.5));
    CHECK(pace->second == doctest::Approx(100.0 / 300));
    // Held, but 90 % right only: the set goes on.
    for (int i = 0; i < 10; ++i) answerCycle(set, i >= 2, 10, 1'800'200'300);
    CHECK(set.cycles[1].held());
    CHECK_FALSE(set.done);

    // Cycle 3: half of 200 s is under the floor of 10 s a puzzle: 200 s. Held with every one right: the set is done.
    auto& third = beginCycle(set, 1'800'400'000, 3);
    CHECK(third.target == 200);
    for (int i = 0; i < 20; ++i) answerCycle(set, true, 9, 1'800'400'500);
    CHECK(set.done);
    CHECK(nextCycleReady(set) == 0);
}

TEST_CASE("woodpecker: sets kept in the profile with their cycles, the most recent first, one unreadable left out") {
    const ScratchDir dir("woodpecker");
    auto forks = setOf(5);
    beginCycle(forks, 1'800'000'000, 7);
    answerCycle(forks, true, 12.5, 1'800'000'100);
    answerCycle(forks, false, 30, 1'800'000'200);
    forks.cycles[0].sessions = 2;
    WoodpeckerSet book;
    book.id      = "book";
    book.name    = "My book, 1 to 2";
    book.source  = "collection:book";
    book.created = 1'800'100'000;
    book.exercises.push_back(Exercise{.fen = "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1", .best = {"a1a8"}});
    book.exercises.push_back(Exercise{.fen = "4k3/8/8/8/8/8/8/3nK3 w - - 0 1"});
    REQUIRE(writeWoodpeckerSet(dir.path(), forks));
    REQUIRE(writeWoodpeckerSet(dir.path(), book));
    std::ofstream(dir / "broken.json") << "{ not json";

    const auto kept = readWoodpeckerSets(dir.path());
    REQUIRE(kept.size() == 2);
    CHECK(kept[0] == book);  // the most recent first
    CHECK(kept[1] == forks);
    CHECK(kept[1].current()->done == 2);
    CHECK(kept[0].size() == 2);

    CHECK(removeWoodpeckerSet(dir.path(), "forks"));
    CHECK(readWoodpeckerSets(dir.path()).size() == 1);
}
