#include <doctest/doctest.hpp>

#include <filesystem>
#include <string>

#include <study/analysis_store.hpp>

#include "test_support.hpp"

using namespace fcg::study;
using fcg::test::ScratchDir;

namespace {

chess::Board after(std::initializer_list<const char*> moves) {
    chess::Board b;
    for (const auto* m : moves) b.makeMove(chess::uci::uciToMove(b, m));
    return b;
}

EngineSearch search(uint16_t engine, uint16_t depth, int cp, std::vector<uint16_t> pv = {}, int64_t at = 1000) {
    EngineSearch s;
    s.engine = engine;
    s.depth  = depth;
    s.cp     = cp;
    s.pv     = std::move(pv);
    s.at     = at;
    return s;
}

uint16_t code(const chess::Board& b, const char* uci) { return chess::uci::uciToMove(b, uci).move(); }

}  // namespace

TEST_CASE("analysis store: searches, moves and marks read back after reopening, a deeper search replacing another") {
    ScratchDir dir("analyses");
    const chess::Board start;
    {
        AnalysisStore store(dir.path());
        const auto sf = store.engineId("Stockfish 18");
        CHECK(sf == 1);
        CHECK(store.engineId("Stockfish 18") == sf);
        CHECK(store.engineId("Lc0") == 2);
        REQUIRE(store.addSearch(start, search(sf, 20, 25, {code(start, "e2e4"), code(after({"e2e4"}), "e7e5")})));
        CHECK(store.addSearch(start, search(sf, 18, 40)));  // shallower: kept out
        REQUIRE(store.addSearch(start, search(sf, 22, 30, {code(start, "e2e4")}, 2000)));
        REQUIRE(store.addEdge(start, chess::uci::uciToMove(start, "e2e4"), EdgeOrigin::Best));
        auto alt = search(sf, 21, 18, {code(start, "d2d4")});
        REQUIRE(store.addEdge(start, chess::uci::uciToMove(start, "d2d4"), EdgeOrigin::Alternative, &alt));
        REQUIRE(store.markEdge(start, chess::uci::uciToMove(start, "d2d4"), EdgeMark::Exclude));
        CHECK_FALSE(store.markEdge(start, chess::uci::uciToMove(start, "c2c4"), EdgeMark::Follow));  // not a move of it
        REQUIRE(store.markPosition(after({"e2e4"}), PositionMark::Critical, "the sharp line"));
        CHECK(store.size() == 2);
    }
    AnalysisStore store(dir.path());
    CHECK(store.engineName(1) == "Stockfish 18");
    CHECK(store.engineName(2) == "Lc0");
    const auto node = store.node(start);
    REQUIRE(node);
    REQUIRE(node->searches.size() == 1);
    CHECK(node->searches[0].depth == 22);
    CHECK(node->searches[0].cp == 30);
    CHECK(node->best()->at == 2000);
    REQUIRE(node->edges.size() == 2);
    const auto* d4 = node->edge(code(start, "d2d4"));
    REQUIRE(d4);
    CHECK(d4->origin == EdgeOrigin::Alternative);
    CHECK(d4->mark == EdgeMark::Exclude);
    REQUIRE(d4->search);
    CHECK(d4->search->cp == 18);
    CHECK(d4->child == analysisKey(after({"d2d4"})));
    const auto marked = store.node(after({"e2e4"}));
    REQUIRE(marked);
    CHECK(marked->mark == PositionMark::Critical);
    CHECK(marked->note == "the sharp line");
}

TEST_CASE("analysis store: one position by two move orders, the en passant square counted when a pawn can take") {
    CHECK(analysisKey(after({"e2e4", "e7e6", "d2d4"})) == analysisKey(after({"d2d4", "e7e6", "e2e4"})));
    // After 1.e4 no black pawn can take on e3: the same position as the FEN without its square.
    chess::Board fen("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");
    CHECK(analysisKey(after({"e2e4"})) == analysisKey(fen));
    // After 1.e4 d5 2.e5 f5 White can take on f6: another position than without the square.
    const auto ep = after({"e2e4", "d7d5", "e4e5", "f7f5"});
    chess::Board no_ep("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0 3");
    CHECK(analysisKey(ep) != analysisKey(no_ep));
    CHECK(analysisKey(chess::Board()) == chess::Board().hash());  // the Polyglot key otherwise
}

TEST_CASE("analysis store: what is committed is there for a program that ends without closing it") {
    ScratchDir dir("analyses");
    ScratchDir copy("analyses-copy");
    const chess::Board start;
    AnalysisStore store(dir.path());
    const auto sf = store.engineId("Stockfish 18");
    REQUIRE(store.addSearch(start, search(sf, 25, 12, {code(start, "c2c4")})));
    // Its files as a program that ended now leaves them, the store still open.
    for (const char* name : {"analyses.db", "analyses.db-wal"}) {
        std::error_code ec;
        std::filesystem::copy_file(dir / name, copy / name, ec);
    }
    AnalysisStore reopened(copy.path());
    const auto node = reopened.node(start);
    REQUIRE(node);
    CHECK(node->best()->depth == 25);
    CHECK(node->best()->pv == std::vector<uint16_t>{code(start, "c2c4")});
}

TEST_CASE("analysis store: a score from the WDL when given, else from the centipawns; a mate is won or lost") {
    EngineSearch s;
    s.cp = 0;
    CHECK(expectedScore(s) == doctest::Approx(0.5));
    s.cp = 100;
    CHECK(expectedScore(s) > 0.55);
    CHECK(cpOfScore(scoreOfCp(100)) == 100);
    CHECK(cpOfScore(scoreOfCp(-350)) == -350);
    s.wdl = {200, 700, 100};
    CHECK(expectedScore(s) == doctest::Approx(0.55));
    s.mate = 3;
    CHECK(expectedScore(s) == 1.0);
    s.mate = -2;
    CHECK(expectedScore(s) == 0.0);
}

TEST_CASE("analysis store: what people play in a position, kept and read back, replaced by a newer answer") {
    ScratchDir dir("analyses");
    const auto e4 = after({"e2e4"});
    HumanMoves h;
    h.at    = 1700000000;
    h.games = 5000000000ULL;  // more than 32 bits hold
    h.moves = {{code(e4, "c7c5"), 2100000000ULL}, {code(e4, "e7e5"), 1900000000ULL}};
    {
        AnalysisStore store(dir.path());
        CHECK_FALSE(store.humans(analysisKey(e4)));
        REQUIRE(store.keepHumans(e4, h));
        CHECK(store.size() == 0);  // the graph does not need the position
    }
    {
        AnalysisStore store(dir.path());
        CHECK(store.humansKept() == 1);
        const auto read = store.humans(analysisKey(e4));
        REQUIRE(read);
        CHECK(*read == h);
        HumanMoves later;
        later.at    = 1700000100;
        later.games = 1000;
        later.moves = {{code(e4, "c7c5"), 600}};
        REQUIRE(store.keepHumans(e4, later));
        CHECK(store.humans(analysisKey(e4))->games == 1000);
    }
    {
        // A position no one played: kept too, so that it is not asked again.
        AnalysisStore store(dir.path());
        HumanMoves none;
        none.at = 1700000200;
        REQUIRE(store.keepHumans(after({"h2h4", "h7h5", "h1h3"}), none));
    }
    AnalysisStore store(dir.path());
    const auto nobody = store.humans(analysisKey(after({"h2h4", "h7h5", "h1h3"})));
    REQUIRE(nobody);
    CHECK(nobody->games == 0);
    CHECK(nobody->moves.empty());
    const auto read = store.humans(analysisKey(e4));
    REQUIRE(read);
    CHECK(read->at == 1700000100);
    CHECK(read->games == 1000);
    REQUIRE(read->moves.size() == 1);
    CHECK(read->moves[0].second == 600);
}
