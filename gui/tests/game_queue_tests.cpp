// A queue of games for a night (#199): its budgets, its games' states, kept and read back.

#include <doctest/doctest.hpp>

#include "game_analysis.hpp"
#include "game_queue.hpp"
#include "review_runner.hpp"
#include "test_support.hpp"

using namespace fcg;

namespace {

QueueGame game(std::string title, int plies, QueueGame::State state = QueueGame::State::Waiting) {
    QueueGame g;
    g.title  = std::move(title);
    g.plies  = plies;
    g.folder = "/somewhere/base.fcgdb";
    g.id     = static_cast<uint32_t>(plies);
    g.state  = state;
    return g;
}

}  // namespace

TEST_CASE("game queue: the budgets are the review's passes") {
    CHECK(queuePasses(0) == 3);
    CHECK(queueNodes(0) == 320000);
    CHECK(queueNodes(1) == 1280000);
    CHECK(queueNodes(3) == 20480000);
    CHECK(queueCeiling(1) == passTime(3));
    CHECK(reviewPasses(queueCeiling(2)) == queuePasses(2));

    GameQueue q;
    q.budget = 0;
    q.games  = {game("a", 39), game("b", 59, QueueGame::State::Done)};
    // 40 positions, 20 + 80 + 320 ms each, on 2 processes.
    CHECK(queueSecondsLeft(q, 1, 2) == doctest::Approx(40 * 0.42 / 2));
    CHECK(queueSecondsLeft(q, 4, 2) == doctest::Approx(40 * 0.42 / 2));  // one game left: one at a time
}

TEST_CASE("game queue: the next game, a game skipped then restarted at the head") {
    GameQueue q;
    q.games = {game("a", 10, QueueGame::State::Done), game("b", 20), game("c", 30), game("d", 40)};
    REQUIRE(nextQueueGame(q));
    CHECK(*nextQueueGame(q) == 1);
    q.games[1].state = QueueGame::State::Running;
    skipQueueGame(q, 1);
    CHECK(q.games[1].state == QueueGame::State::Skipped);
    CHECK(*nextQueueGame(q) == 2);
    restartQueueGame(q, 1);
    CHECK(q.games[1].title == "b");
    CHECK(q.games[1].state == QueueGame::State::Waiting);
    // A game restarted from the end goes before the others waiting.
    q.games[3].state = QueueGame::State::Failed;
    restartQueueGame(q, 3);
    CHECK(q.games[1].title == "d");
    const auto c = queueCounts(q);
    CHECK(c.done == 1);
    CHECK(c.waiting == 3);
}

TEST_CASE("game queue: kept in the profile, a game under way read back as waiting") {
    test::ScratchDir dir("queues");
    std::string id;
    {
        GameQueues queues(dir.path());
        GameQueue q;
        q.name             = "Club 2026 · 2 games";
        q.budget           = 2;
        q.write            = true;
        q.games            = {game("a", 10, QueueGame::State::Running), game("b", 20, QueueGame::State::Done)};
        q.games[1].white   = 91.0;
        q.games[1].written = true;
        QueueGame board;
        board.title = "From the Board";
        board.pgn   = "1. e4 *";
        q.games.push_back(board);
        id = queues.add(q, 1000);
    }
    GameQueues again(dir.path());
    REQUIRE(again.all().size() == 1);
    const auto* q = again.find(id);
    REQUIRE(q);
    CHECK(q->name == "Club 2026 · 2 games");
    CHECK(q->budget == 2);
    CHECK(q->write);
    REQUIRE(q->games.size() == 3);
    CHECK(q->games[0].state == QueueGame::State::Waiting);
    CHECK(q->games[1].state == QueueGame::State::Done);
    CHECK(q->games[1].white == 91.0);
    CHECK(q->games[1].written);
    CHECK(q->games[1].folder == "/somewhere/base.fcgdb");
    CHECK(q->games[2].pgn == "1. e4 *");
    again.remove(id);
    CHECK(GameQueues(dir.path()).all().empty());
}
