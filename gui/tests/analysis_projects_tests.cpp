#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>

#include <algorithm>

#include <study/scan_board.hpp>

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

namespace {

chess::Board played(std::initializer_list<const char*> moves) {
    chess::Board b;
    for (const auto* m : moves) b.makeMove(chess::uci::uciToMove(b, m));
    return b;
}

uint16_t code(const chess::Board& b, const char* uci) { return chess::uci::uciToMove(b, uci).move(); }

// A database tree's code of a move, found among the position's codes.
int treeCode(const chess::Board& b, const char* uci) {
    study::ScanBoard scan;
    REQUIRE(scan.setFen(b.getFen(), false));
    const auto want = chess::uci::uciToMove(b, uci);
    for (int c = 0; c < 1024; ++c)
        if (const auto m = study::moveOfCode(b, scan, c); m && *m == want) return c;
    FAIL("no code for ", uci);
    return -1;
}

study::TreeMove treeMove(const chess::Board& b, const char* uci, uint64_t games, uint64_t black_rating) {
    study::TreeMove m;
    m.code              = treeCode(b, uci);
    m.stats.games       = games;
    m.stats.black_rated = games;
    m.stats.black_elo   = games * black_rating;
    return m;
}

}  // namespace

TEST_CASE("analysis projects: the moves people play and the databases' moves a tree takes in a position") {
    const auto e4 = played({"e2e4"});
    study::HumanMoves h;
    h.games           = 1000;
    h.moves           = {{code(e4, "e7e6"), 60},               // 6 %: taken
                         {code(e4, "c7c5"), 600},              // the most played first
                         {code(e4, "d7d6"), 30},               // 3 %: left out
                         {code(chess::Board(), "e2e4"), 200},  // not a move of this position
                         {code(e4, "e7e5"), 300}};
    const auto humans = humanSeeds(h, e4);
    REQUIRE(humans.size() == 3);
    CHECK(humans[0].move() == code(e4, "c7c5"));
    CHECK(humans[1].move() == code(e4, "e7e5"));
    CHECK(humans[2].move() == code(e4, "e7e6"));
    h.games = 100000;  // 600 games are no longer 5 %
    CHECK(humanSeeds(h, e4).empty());

    study::TreeAnswer answer;
    answer.total.games = 100;
    answer.moves       = {treeMove(e4, "c7c5", 50, 2400), treeMove(e4, "e7e5", 40, 2000),
                          treeMove(e4, "e7e6", 4, 2800),  // 4 %: left out
                          treeMove(e4, "d7d6", 6, 2700)};
    const auto db      = databaseSeeds(answer, e4);
    REQUIRE(db.size() == 3);
    CHECK(db[0].move() == code(e4, "d7d6"));  // the strongest players' first
    CHECK(db[1].move() == code(e4, "c7c5"));
    CHECK(db[2].move() == code(e4, "e7e5"));
}

TEST_CASE(
    "analysis projects: the explorer's positions to ask, its answer's moves in the tree, a game in progress kept out") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    ScratchDir profile("projects");
    AnalysisProjects m(profile.path(), hooks());
    auto p                = quick("humans");
    p.roots.front().moves = {"e2e4"};
    p.seeds.explorer      = true;
    const auto id         = m.create(p);
    CHECK_FALSE(m.wantsHumans());  // not running
    m.setRunning(id, true);
    CHECK(m.wantsHumans());
    m.step();
    REQUIRE(m.store());
    const auto e4   = played({"e2e4"});
    const auto gaps = m.humanGaps(8);
    REQUIRE(gaps.size() == 1);
    CHECK(study::analysisKey(gaps[0]) == study::analysisKey(e4));

    study::HumanMoves h;
    h.at    = 1;
    h.games = 1000;
    h.moves = {{code(e4, "c7c5"), 600}, {code(e4, "e7e5"), 350}, {code(e4, "a7a6"), 2}};
    m.keepHumans(e4, h);
    CHECK(m.humanGaps(8).empty());  // the answer's moves' positions not reached yet
    m.setAllowance(2);
    // The root's first search takes the moves people play; the tree reaches their positions, then asked in turn.
    const auto c5 = played({"e2e4", "c7c5"});
    REQUIRE(stepUntil(m, [&] {
        const auto g = m.humanGaps(8);
        return std::any_of(g.begin(), g.end(),
                           [&](const chess::Board& b) { return study::analysisKey(b) == study::analysisKey(c5); });
    }));
    {
        const auto node = m.store()->node(e4);
        REQUIRE(node);
        const auto* edge = node->edge(code(e4, "c7c5"));
        REQUIRE(edge);
        CHECK(edge->origin == study::EdgeOrigin::Humans);
        // Too few games: not a move people play (the mock engine may still play it).
        const auto* a6 = node->edge(code(e4, "a7a6"));
        CHECK((a6 == nullptr || a6->origin != study::EdgeOrigin::Humans));
    }
    m.setLocked({c5});  // fair play: a game in progress reaches it
    const auto g = m.humanGaps(8);
    CHECK(std::none_of(g.begin(), g.end(),
                       [&](const chess::Board& b) { return study::analysisKey(b) == study::analysisKey(c5); }));
    m.setRunning(id, false);
    m.step();
    CHECK_FALSE(m.wantsHumans());
}
