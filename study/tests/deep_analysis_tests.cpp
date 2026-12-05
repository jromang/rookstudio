#include <doctest/doctest.hpp>

#include <algorithm>
#include <string>

#include <study/deep_analysis.hpp>

#include "test_support.hpp"

using namespace fcg::study;
using fcg::test::ScratchDir;

namespace {

chess::Board after(std::initializer_list<const char*> moves, chess::Board b = chess::Board()) {
    for (const auto* m : moves) b.makeMove(chess::uci::uciToMove(b, m));
    return b;
}

chess::Move mv(const chess::Board& b, const char* uci) { return chess::uci::uciToMove(b, uci); }

// A search whose score is `cp` for the side to move, its line starting with `best`.
EngineSearch search(const chess::Board& b, int cp, const char* best = nullptr, uint16_t engine = 1,
                    uint16_t depth = 20) {
    EngineSearch s;
    s.engine = engine;
    s.depth  = depth;
    s.cp     = cp;
    s.at     = 1;
    if (best) s.pv.push_back(mv(b, best).move());
    return s;
}

// A position analysed (its best move in the graph), and one of its moves' children analysed too.
void analysed(AnalysisStore& store, const chess::Board& b, int cp, const char* best) {
    REQUIRE(store.addSearch(b, search(b, cp, best)));
    REQUIRE(store.addEdge(b, mv(b, best), EdgeOrigin::Best));
}

}  // namespace

TEST_CASE("deep analysis: the minimax takes each position's best move, through the children analysed") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    const chess::Board start;
    analysed(store, start, 30, "e2e4");
    auto alt = search(start, 20, "d2d4");
    REQUIRE(store.addEdge(start, mv(start, "d2d4"), EdgeOrigin::Alternative, &alt));
    {
        auto held        = store.lock();
        const auto v     = minimax(store, {analysisKey(start)});
        const auto& root = v.at(analysisKey(start));
        CHECK(root.known);
        CHECK(root.best_move == mv(start, "e2e4").move());  // 30 against 20, neither child analysed yet
        CHECK(root.cp == 30);
        CHECK(root.positions == 1);
    }
    // 1.e4 analysed deeper turns out worse for White (Black to move, +60 for Black): 1.d4 becomes the best.
    analysed(store, after({"e2e4"}), 60, "c7c5");
    {
        auto held        = store.lock();
        const auto v     = minimax(store, {analysisKey(start)});
        const auto& root = v.at(analysisKey(start));
        CHECK(root.best_move == mv(start, "d2d4").move());
        CHECK(root.cp == 20);
        CHECK(root.positions == 2);
        const auto line = bestLine(store, v, start, 10);
        REQUIRE(line.size() == 1);
        CHECK(line[0] == mv(start, "d2d4"));
    }
}

TEST_CASE("deep analysis: a move back to a position of the line is a draw by repetition, and the minimax ends") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    // The knights out and back: a cycle of four plies through the starting position.
    const chess::Board start;
    const auto b1 = after({"g1f3"});
    const auto b2 = after({"g1f3", "g8f6"});
    const auto b3 = after({"g1f3", "g8f6", "f3g1"});
    REQUIRE(store.addSearch(start, search(start, 20, "g1f3")));
    REQUIRE(store.addEdge(start, mv(start, "g1f3"), EdgeOrigin::Best));
    REQUIRE(store.addSearch(b1, search(b1, -15, "g8f6")));
    REQUIRE(store.addEdge(b1, mv(b1, "g8f6"), EdgeOrigin::Best));
    REQUIRE(store.addSearch(b2, search(b2, 15, "f3g1")));
    REQUIRE(store.addEdge(b2, mv(b2, "f3g1"), EdgeOrigin::Best));
    REQUIRE(store.addSearch(b3, search(b3, -20, "f6g8")));
    REQUIRE(store.addEdge(b3, mv(b3, "f6g8"), EdgeOrigin::Best));  // back to the start
    auto held     = store.lock();
    const auto v  = minimax(store, {analysisKey(start)});
    const auto r3 = v.at(analysisKey(b3));
    CHECK(r3.score == doctest::Approx(0.5));  // Black's only move repeats the start
    CHECK(r3.cp == 0);
    CHECK(v.at(analysisKey(start)).score == doctest::Approx(0.5));
}

TEST_CASE("deep analysis: the rules end a game exactly, a mate counted in moves up the line") {
    // Before the fool's mate: 1.f3 e5 2.g4, Black mates with Qh4.
    const auto before = after({"f2f3", "e7e5", "g2g4"});
    const auto mated  = after({"d8h4"}, before);
    const auto exact  = rulesResult(mated);
    REQUIRE(exact);
    CHECK(exact->cp == MATED_CP);
    CHECK_FALSE(rulesResult(before));
    CHECK(rulesResult(chess::Board("8/8/8/4k3/8/8/8/4K3 w - - 0 1")));  // two kings: a draw by material
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    REQUIRE(store.addSearch(mated, *exact));
    REQUIRE(store.addSearch(before, search(before, 50, "d8h4")));
    REQUIRE(store.addEdge(before, mv(before, "d8h4"), EdgeOrigin::Best));
    auto held     = store.lock();
    const auto v  = minimax(store, {analysisKey(before)});
    const auto& r = v.at(analysisKey(before));
    CHECK(r.mate == 1);
    CHECK(r.score == 1.0);
    CHECK(r.exact);
}

TEST_CASE("deep analysis: the tasks, the root first, then its best move's position and an alternative") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    const chess::Board start;
    WishOptions opt;
    {
        auto held       = store.lock();
        const auto wish = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
        REQUIRE(wish.size() == 1);
        CHECK(wish[0].kind == TaskKind::Analyse);
        CHECK(wish[0].key == analysisKey(start));
        CHECK(wish[0].path.empty());
    }
    analysed(store, start, 25, "e2e4");
    {
        auto held       = store.lock();
        const auto wish = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
        REQUIRE(wish.size() == 2);
        CHECK(wish[0].kind == TaskKind::Analyse);  // 1.e4's position, on the best line
        CHECK(wish[0].key == analysisKey(after({"e2e4"})));
        REQUIRE(wish[0].path.size() == 1);
        CHECK(wish[1].kind == TaskKind::Alternative);
        CHECK(wish[1].key == analysisKey(start));
        CHECK(wish[1].exclude == std::vector<uint16_t>{mv(start, "e2e4").move()});
        // Pending positions are not wished again.
        const std::unordered_set<uint64_t> pending{analysisKey(after({"e2e4"})), alternativeKey(analysisKey(start))};
        opt.pending = &pending;
        CHECK(wishes(store, {start}, minimax(store, {analysisKey(start)}), opt).empty());
        opt.pending = nullptr;
    }
    // White preferred: its first alternatives are still looked for (its best is not known from one move), its third
    // costs four times as much and goes over a narrow width.
    opt.shape.preferred = PreferredSide::White;
    opt.shape.width     = 0.05;
    {
        auto held       = store.lock();
        const auto wish = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
        CHECK(std::count_if(wish.begin(), wish.end(),
                            [](const TaskWish& t) { return t.kind == TaskKind::Alternative; }) == 1);
    }
    for (const char* uci : {"d2d4", "c2c4"}) {
        auto alt2 = search(start, 24, uci);
        REQUIRE(store.addEdge(start, mv(start, uci), EdgeOrigin::Alternative, &alt2));
    }
    {
        auto held       = store.lock();
        const auto wish = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
        CHECK(
            std::none_of(wish.begin(), wish.end(), [](const TaskWish& t) { return t.kind == TaskKind::Alternative; }));
    }
}

TEST_CASE("deep analysis: a move followed alone, a move excluded, the bounds, the length, the thematic moves") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    const chess::Board start;
    analysed(store, start, 25, "e2e4");
    auto alt = search(start, 20, "d2d4");
    REQUIRE(store.addEdge(start, mv(start, "d2d4"), EdgeOrigin::Alternative, &alt));
    WishOptions opt;
    const auto keys = [&](const std::vector<TaskWish>& w) {
        std::vector<uint64_t> out;
        for (const auto& t : w) out.push_back(t.kind == TaskKind::Alternative ? alternativeKey(t.key) : t.key);
        return out;
    };
    const auto e4 = analysisKey(after({"e2e4"}));
    const auto d4 = analysisKey(after({"d2d4"}));
    auto held     = store.lock();
    auto values   = minimax(store, {analysisKey(start)});
    auto w        = keys(wishes(store, {start}, values, opt));
    CHECK(std::count(w.begin(), w.end(), e4) == 1);
    CHECK(std::count(w.begin(), w.end(), d4) == 1);
    held.unlock();

    REQUIRE(store.markEdge(start, mv(start, "d2d4"), EdgeMark::Follow));
    held.lock();
    w = keys(wishes(store, {start}, minimax(store, {analysisKey(start)}), opt));
    CHECK(w == std::vector<uint64_t>{d4});  // only 1.d4, and no new alternative
    held.unlock();

    REQUIRE(store.markEdge(start, mv(start, "d2d4"), EdgeMark::Exclude));
    held.lock();
    w = keys(wishes(store, {start}, minimax(store, {analysisKey(start)}), opt));
    CHECK(std::count(w.begin(), w.end(), d4) == 0);
    CHECK(std::count(w.begin(), w.end(), e4) == 1);

    // Out of the bounds (+0.25 over +0.20): won, not dug further.
    auto bounded           = opt;
    bounded.shape.upper_cp = 20;
    CHECK(wishes(store, {start}, minimax(store, {analysisKey(start)}), bounded).empty());
    // No ply allowed beyond the root.
    auto shallow            = opt;
    shallow.shape.max_plies = 0;
    CHECK(wishes(store, {start}, minimax(store, {analysisKey(start)}), shallow).empty());
    // A thematic move tried where the graph does not have it.
    auto thematic           = opt;
    thematic.shape.thematic = {"c4", "Nf3"};
    const auto t            = wishes(store, {start}, minimax(store, {analysisKey(start)}), thematic);
    const auto c4 =
        std::find_if(t.begin(), t.end(), [&](const TaskWish& x) { return x.key == analysisKey(after({"c2c4"})); });
    REQUIRE(c4 != t.end());
    CHECK(c4->via == EdgeOrigin::Thematic);
    CHECK(parseThematic(start, "e2e4") == mv(start, "e2e4"));
    CHECK_FALSE(parseThematic(start, "Qh5"));
}

TEST_CASE("deep analysis: a position of the best lines searched by one engine is asked of the project's others") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    const chess::Board start;
    analysed(store, start, 25, "e2e4");
    WishOptions opt;
    opt.engines       = {1, 2};
    auto held         = store.lock();
    const auto w      = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
    const auto second = std::find_if(w.begin(), w.end(), [&](const TaskWish& t) { return t.engine == 2; });
    REQUIRE(second != w.end());
    CHECK(second->key == analysisKey(start));
    CHECK(second->kind == TaskKind::Analyse);
}

TEST_CASE("deep analysis: a tree whose moves are all worth the same grows wide and stays quick") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    const chess::Board start;
    WishOptions opt;
    opt.shape.width     = 0.5;
    opt.shape.max_plies = 40;
    opt.limit           = 8;
    // As the mock engine answers: every position worth +48, its first legal move the best (the first of those asked
    // for an alternative).
    for (int round = 0; round < 60; ++round) {
        std::vector<TaskWish> w;
        {
            auto held = store.lock();
            w         = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
        }
        if (w.empty()) break;
        for (const auto& t : w) {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, t.board);
            if (legal.empty()) continue;
            chess::Move best = legal[0];
            if (t.kind == TaskKind::Alternative) {
                bool found = false;
                for (const auto& m : legal) {
                    if (std::find(t.exclude.begin(), t.exclude.end(), m.move()) == t.exclude.end()) {
                        best  = m;
                        found = true;
                        break;
                    }
                }
                if (!found) continue;
                auto s = search(t.board, 48);
                s.pv   = {best.move()};
                REQUIRE(store.addEdge(t.board, best, EdgeOrigin::Alternative, &s));
            } else {
                chess::Board b = start;
                for (const auto& m : t.path) {
                    REQUIRE(store.addEdge(b, m, EdgeOrigin::Line));
                    b.makeMove(m);
                }
                auto s = search(t.board, 48);
                s.pv   = {best.move()};
                REQUIRE(store.addSearch(t.board, s));
                REQUIRE(store.addEdge(t.board, best, EdgeOrigin::Best));
            }
        }
    }
    CHECK(store.size() > 20);
}

TEST_CASE("deep analysis: the moves people play are looked at before the databases' moves, both after the engine's") {
    ScratchDir dir("deep");
    AnalysisStore store(dir.path());
    const chess::Board start;
    analysed(store, start, 25, "e2e4");
    REQUIRE(store.addEdge(start, mv(start, "d2d4"), EdgeOrigin::Database));
    REQUIRE(store.addEdge(start, mv(start, "c2c4"), EdgeOrigin::Humans));
    WishOptions opt;
    auto held       = store.lock();
    const auto wish = wishes(store, {start}, minimax(store, {analysisKey(start)}), opt);
    const auto at   = [&](const char* uci) {
        const auto key = analysisKey(after({uci}));
        return std::find_if(wish.begin(), wish.end(), [&](const TaskWish& t) { return t.key == key; }) - wish.begin();
    };
    REQUIRE(at("e2e4") < static_cast<std::ptrdiff_t>(wish.size()));
    REQUIRE(at("c2c4") < static_cast<std::ptrdiff_t>(wish.size()));
    REQUIRE(at("d2d4") < static_cast<std::ptrdiff_t>(wish.size()));
    CHECK(at("e2e4") < at("c2c4"));
    CHECK(at("c2c4") < at("d2d4"));
    CHECK(wish[static_cast<std::size_t>(at("c2c4"))].cost < wish[static_cast<std::size_t>(at("d2d4"))].cost);
}
