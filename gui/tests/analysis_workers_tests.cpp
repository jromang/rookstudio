#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <thread>

#include "analysis_workers.hpp"
#include "mock_engines.hpp"
#include "test_support.hpp"

using namespace fcg;
using namespace std::chrono_literals;

namespace {

void setEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

struct ScopedEnv {
    const char* name;
    ScopedEnv(const char* n, const char* value) : name(n) { setEnv(n, value); }
    ~ScopedEnv() { setEnv(name, nullptr); }
};

ProjectEngineSpec mover(const char* name, int copies) {
    ProjectEngineSpec s;
    s.entry.name     = name;
    s.entry.cmd      = fcg::test::randomMover();
    s.entry.protocol = "uci";
    s.copies         = copies;
    s.threads        = 1;
    s.hash           = 16;
    return s;
}

EngineTask task(uint64_t id, std::vector<std::string> only = {}, int spec = -1) {
    EngineTask t;
    t.id          = id;
    t.fen         = chess::constants::STARTPOS;
    t.searchmoves = std::move(only);
    t.spec        = spec;
    t.seconds     = 1;
    t.next_depth  = false;
    t.cost        = static_cast<double>(id);
    return t;
}

std::vector<EngineAnswer> answers(EngineWorkers& w, std::size_t count) {
    std::vector<EngineAnswer> out;
    (void)fcg::test::waitUntil([&] {
        for (auto& a : w.take()) out.push_back(std::move(a));
        return out.size() >= count;
    });
    return out;
}

}  // namespace

TEST_CASE("analysis projects' engines: copies search the queue's positions, the moves asked alone, within the allowance") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    EngineWorkers workers({mover("mover", 2)});
    workers.submit(task(1));
    workers.submit(task(2, {"d2d4", "g1f3"}));
    std::this_thread::sleep_for(300ms);
    CHECK(workers.queued() == 2);  // no allowance yet: nothing taken
    CHECK(workers.take().empty());
    workers.setAllowance(2);
    const auto got = answers(workers, 2);
    REQUIRE(got.size() == 2);
    for (const auto& a : got) {
        CHECK(a.ok);
        CHECK(a.engine == "mover");
        REQUIRE_FALSE(a.line.pv.empty());
        if (a.task == 2) CHECK((a.line.pv[0] == "d2d4" || a.line.pv[0] == "g1f3"));
        const auto s = searchOf(a, chess::Board());
        CHECK(s.ok);
        CHECK(s.depth == 8);
        CHECK(chess::uci::moveToUci(s.pv.front()) == a.line.pv.front());
    }
    CHECK(workers.queued() == 0);
}

TEST_CASE("analysis projects' engines: a task for one engine, an infinite search finished, a task taken out") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    EngineWorkers workers({mover("first", 1), mover("second", 1)});
    workers.setAllowance(2);
    workers.submit(task(1, {}, 1));  // the second engine only
    auto got = answers(workers, 1);
    REQUIRE(got.size() == 1);
    CHECK(got[0].engine == "second");

    auto endless     = task(2);
    endless.infinite = true;
    workers.submit(endless);
    REQUIRE(fcg::test::waitUntil([&] {
        for (const auto& s : workers.states())
            if (s.task == 2) return true;
        return false;
    }));
    workers.finish(2);
    got = answers(workers, 1);
    REQUIRE(got.size() == 1);
    CHECK(got[0].task == 2);
    CHECK(got[0].ok);

    workers.setAllowance(0);
    std::this_thread::sleep_for(100ms);
    workers.submit(task(3));
    workers.remove(3);
    CHECK(workers.queued() == 0);
}

TEST_CASE("analysis projects' engines: several best moves searched at once, each rank's line in the answer (#179)") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    EngineWorkers workers({mover("mover", 1)});
    workers.setAllowance(1);
    auto three    = task(1);
    three.multipv = 3;
    three.depth   = 8;
    three.seconds = 0;
    workers.submit(three);
    auto got = answers(workers, 1);
    REQUIRE(got.size() == 1);
    REQUIRE(got[0].ok);
    REQUIRE(got[0].lines.size() == 3);
    for (std::size_t r = 0; r < 3; ++r) {
        CAPTURE(r);
        const auto& l = got[0].lines[r];
        CHECK(l.multipv == static_cast<int>(r + 1));
        CHECK(l.depth == 8);
        REQUIRE(l.score);
        CHECK(l.score->value == 48 - 15 * static_cast<int>(r));  // the mock's ranks, 15 centipawns apart
        REQUIRE_FALSE(l.pv.empty());
        if (r > 0) CHECK(l.pv.front() != got[0].lines[r - 1].pv.front());
    }
    CHECK(got[0].line.pv == got[0].lines[0].pv);
    // The next task alone again: one line.
    workers.submit(task(2));
    got = answers(workers, 1);
    REQUIRE(got.size() == 1);
    CHECK(got[0].ok);
    CHECK(got[0].lines.empty());
}
