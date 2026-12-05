#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>

#include "analysis_projects.hpp"
#include "mock_engines.hpp"
#include "test_support.hpp"

using namespace fcg;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;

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

AnalysisProjects::Hooks hooks() {
    AnalysisProjects::Hooks h;
    h.engine = [](const std::string& name) -> std::optional<EngineEntry> {
        if (name != "mover") return std::nullopt;
        EngineEntry e;
        e.name     = name;
        e.cmd      = fcg::test::randomMover();
        e.protocol = "uci";
        return e;
    };
    return h;
}

AnalysisProject quick(std::string name) {
    AnalysisProject p;
    p.name = std::move(name);
    p.roots.push_back(ProjectRoot{});
    p.engines.push_back(ProjectEngine{"mover", 2, 1, 16});
    applyPreset(p, ProjectPreset::Correspondence, 0);
    p.seconds     = 1;
    p.depth       = 0;
    p.next_depth  = false;
    p.shape.width = 0.5;  // the mock's scores are far apart: a wide tree still grows
    return p;
}

// Steps the manager until `done`, within the test's limit.
template <class F>
bool stepUntil(AnalysisProjects& m, F&& done) {
    return fcg::test::waitUntil([&] {
        m.step();
        return done();
    });
}

}  // namespace

TEST_CASE("analysis projects: a project's tree grows from its root, kept in the store, its project in the profile") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    ScratchDir profile("projects");
    std::string id;
    {
        AnalysisProjects m(profile.path(), hooks());
        id = m.create(quick("start"));
        m.setRunning(id, true);
        m.setAllowance(2);
        REQUIRE(stepUntil(m, [&] { return m.store() && m.store()->size() >= 6; }));
        // The values come once the minimax ran on the positions found.
        REQUIRE(stepUntil(m, [&] { return m.view(id, 0, {}).known; }));
        const auto v = m.view(id, 0, {});
        CHECK(v.running);
        CHECK_FALSE(v.locked);
        CHECK(v.positions >= 2);
        REQUIRE_FALSE(v.moves.empty());
        CHECK(v.moves.front().best);
        CHECK_FALSE(v.best_line.empty());
        CHECK(v.stage >= 1);
        CHECK(m.project(id)->tasks_done > 0);
        m.setRunning(id, false);
        m.step();
        CHECK(m.view(id, 0, {}).workers.empty());
    }
    AnalysisProjects again(profile.path(), hooks());
    const auto p = again.project(id);
    REQUIRE(p);
    CHECK(p->name == "start");
    CHECK_FALSE(p->running);
    CHECK(p->engines.size() == 1);
    CHECK(p->shape.width == doctest::Approx(0.5));
}

TEST_CASE("analysis projects: a line asked is analysed first; a game in progress the tree reaches holds the project") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    ScratchDir profile("projects");
    AnalysisProjects m(profile.path(), hooks());
    auto p            = quick("asked");
    p.shape.max_plies = 1;  // the tree alone stays near the root
    const auto id     = m.create(p);
    m.setRunning(id, true);
    m.setAllowance(2);
    chess::Board start;
    const auto e4 = chess::uci::uciToMove(start, "e2e4");
    chess::Board after_e4 = start;
    after_e4.makeMove(e4);
    const auto c5 = chess::uci::uciToMove(after_e4, "c7c5");
    m.analyse(id, 0, {e4, c5});
    chess::Board sicilian = after_e4;
    sicilian.makeMove(c5);
    REQUIRE(stepUntil(m, [&] {
        if (!m.store()) return false;
        const auto n = m.store()->node(sicilian);
        return n && n->best();
    }));
    // Its moves joined the graph, from the root.
    const auto root = m.store()->node(start);
    REQUIRE(root);
    CHECK(root->edge(e4.move()));

    m.setLocked({start});
    m.step();
    CHECK(m.view(id, 0, {}).locked);
    m.setLocked({});
    m.step();
    CHECK_FALSE(m.view(id, 0, {}).locked);
}

TEST_CASE("analysis projects: a project of positions alone analyses each once, without a tree") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    ScratchDir profile("projects");
    AnalysisProjects m(profile.path(), hooks());
    auto p = quick("positions");
    p.roots.clear();
    p.positions_only = true;
    p.positions      = {"r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3",
                        "rnbqkb1r/pppp1ppp/5n2/4p3/2B1P3/8/PPPP1PPP/RNBQK1NR w KQkq - 2 3"};
    const auto id    = m.create(p);
    m.setRunning(id, true);
    m.setAllowance(2);
    REQUIRE(stepUntil(m, [&] {
        if (!m.store()) return false;
        for (const auto& fen : p.positions) {
            const auto n = m.store()->node(chess::Board(fen));
            if (!n || !n->best()) return false;
        }
        return true;
    }));
    for (int i = 0; i < 5; ++i) m.step();
    // Only the two positions were searched (their best moves are in the graph, not analysed).
    CHECK(m.store()->size() == 2);
}
