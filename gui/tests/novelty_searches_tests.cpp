// Novelties looked for along a line (#179, mockup M23, board 6): a search's positions searched one after the other
// with their best moves (MultiPV), kept in the analyses' store and in the profile, gone on with after a restart; a
// candidate searched longer; nothing searched during a live game nor while a game in progress is at one of its
// positions; Lichess's explorer asked only when the search counts its games; an engine that is not in the library.

#include <doctest/doctest.hpp>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <sstream>
#include <thread>

#include <study/analysis_store.hpp>
#include <study/novelties.hpp>

#include "mock_engines.hpp"
#include "novelty_searches.hpp"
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

std::vector<chess::Move> movesOf(const std::string& text) {
    chess::Board board;
    std::istringstream in(text);
    std::vector<chess::Move> moves;
    for (std::string san; in >> san;) {
        moves.push_back(chess::uci::parseSan(board, san));
        board.makeMove<false>(moves.back());
    }
    return moves;
}

// The mockup's line, White's positions from its fourth move: three.
NoveltySearch advance(std::string engine = "mover") {
    NoveltySearch s;
    s.name           = "French Defense: Advance Variation, White";
    s.side           = chess::Color::WHITE;
    const auto moves = movesOf("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6");
    chess::Board b;
    for (const auto& m : moves) {
        s.line.push_back(chess::uci::moveToUci(m));
        b.makeMove<false>(m);
    }
    s.positions = waitingPositions(study::lineSpots(chess::Board(), moves, chess::Color::WHITE, 4), chess::Board());
    s.engine    = std::move(engine);
    s.depth     = 8;  // the mock's deepest
    return s;
}

struct Fixture {
    ScopedEnv env{"FCG_MOCK_ANALYSIS", "1"};
    ScratchDir profile{"novelties"};
    std::unique_ptr<study::AnalysisStore> store;
    std::atomic<int> explorer_calls{0};
    std::atomic<bool> linked{false};

    Fixture() { store = std::make_unique<study::AnalysisStore>(profile.path() / "kept-analyses"); }

    NoveltySearches::Hooks hooks() {
        NoveltySearches::Hooks h;
        h.engine = [](const std::string& name) -> std::optional<EngineEntry> {
            if (name != "mover") return std::nullopt;
            EngineEntry e;
            e.name     = name;
            e.cmd      = fcg::test::randomMover();
            e.protocol = "uci";
            return e;
        };
        h.store    = [this] { return store.get(); };
        h.linked   = [this] { return linked.load(); };
        h.explorer = [this](const chess::Board& board, std::string&) -> std::optional<study::HumanMoves> {
            ++explorer_calls;
            // Lichess's players played the engine's first move 7 times there, its second never.
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            study::HumanMoves h;
            h.games = 7;
            h.moves = {{legal[0].move(), 7}};
            return h;
        };
        return h;
    }
    [[nodiscard]] std::filesystem::path folder() const { return profile.path() / "analysis-novelties"; }
};

template <class F>
bool stepUntil(NoveltySearches& m, F&& done) {
    return fcg::test::waitUntil([&] {
        m.step();
        return done();
    });
}

}  // namespace

TEST_CASE("novelty searches: each position's best moves searched, kept in the store and the profile, resumed") {
    Fixture f;
    std::string id;
    {
        NoveltySearches m(f.folder(), f.hooks());
        id = m.add(advance(), 1000);
        m.setAllowance(2);
        REQUIRE(stepUntil(m, [&] { return m.find(id)->positions[0].state == NoveltyPosition::State::Done; }));
        const auto s = *m.find(id);
        CHECK(s.running);
        const auto& p = s.positions[0];
        // The mock's six first moves, 15 centipawns apart, the best first.
        REQUIRE(p.moves.size() == 6);
        for (std::size_t i = 1; i < p.moves.size(); ++i) CHECK(p.moves[i].cp == p.moves[i - 1].cp - 15);
        CHECK(p.moves[0].depth == 8);
        CHECK_FALSE(p.moves[0].pv.empty());
        // No database: every move is rare; within 0.30, three candidates; two kept for reference.
        const auto candidates = positionCandidates(s, p);
        REQUIRE(candidates.size() == 5);
        CHECK(std::count_if(candidates.begin(), candidates.end(), [](const auto& c) { return c.in_window; }) == 3);
        CHECK(candidates[0].best);
        // In the analyses' store: the position's search, each move with its own.
        const auto board = positionBoard(s, p);
        const auto node  = f.store->node(board);
        REQUIRE(node);
        REQUIRE(node->best());
        CHECK(node->best()->depth == 8);
        CHECK(node->edges.size() == 6);
        for (const auto& e : node->edges) CHECK(e.search);
        CHECK(noveltyCounts(s).done >= 1);
        // The window's live state of the search under way.
        CHECK(m.live(id).threads == 2);
    }
    // After a restart: the positions done kept, the others searched; once all are, the search stops by itself.
    NoveltySearches again(f.folder(), f.hooks());
    const auto kept = again.find(id);
    REQUIRE(kept);
    CHECK(kept->running);
    CHECK(kept->name == "French Defense: Advance Variation, White");
    REQUIRE(kept->positions.size() == 3);
    CHECK(kept->positions[0].state == NoveltyPosition::State::Done);
    CHECK(kept->positions[0].moves.size() == 6);
    again.setAllowance(1);
    REQUIRE(stepUntil(again, [&] { return !again.find(id)->running; }));
    const auto c = noveltyCounts(*again.find(id));
    CHECK(c.done == 3);
    CHECK(c.waiting == 0);
    CHECK(c.candidates == 9);
    CHECK(noveltySecondsLeft(*again.find(id)) == 0);
    again.step();
    CHECK(again.threadsUsed() == 0);
}

TEST_CASE("novelty searches: a candidate searched longer, alone, with its continuation") {
    Fixture f;
    NoveltySearches m(f.folder(), f.hooks());
    auto s = advance();
    s.positions.resize(1);
    const auto id = m.add(s, 1000);
    m.setAllowance(1);
    REQUIRE(stepUntil(m, [&] { return !m.find(id)->running; }));
    const auto third = m.find(id)->positions[0].moves.at(2).uci;
    m.deepen(id, 0, third);
    CHECK(m.find(id)->running);
    REQUIRE(stepUntil(m, [&] { return !m.find(id)->running; }));
    const auto found = *m.find(id);
    const auto& p    = found.positions[0];
    CHECK(p.deepen.empty());
    REQUIRE(p.deeper.size() == 1);
    CHECK(p.deeper[0].uci == third);
    CHECK(p.deeper[0].pv.size() >= 2);
    // Its search kept with the move.
    const auto node = f.store->node(positionBoard(*m.find(id), p));
    REQUIRE(node);
    const auto* edge = node->edge(chess::uci::uciToMove(positionBoard(*m.find(id), p), third).move());
    REQUIRE(edge);
    CHECK(edge->search);
}

TEST_CASE("novelty searches: nothing searched during a live game, nor while a game in progress is at a position") {
    Fixture f;
    NoveltySearches m(f.folder(), f.hooks());
    const auto id = m.add(advance(), 1000);
    m.setAllowance(1);
    m.setHold(true, {});
    const auto quiet = [&] {
        const auto until = std::chrono::steady_clock::now() + 400ms;
        while (std::chrono::steady_clock::now() < until) {
            m.step();
            std::this_thread::sleep_for(20ms);
        }
    };
    quiet();
    CHECK(m.live(id).hold == study::NoveltyHold::LiveGame);
    CHECK_FALSE(m.live(id).searching);
    CHECK(noveltyCounts(*m.find(id)).done == 0);
    CHECK(m.threadsUsed() == 0);

    // A correspondence game at the search's second position.
    const auto s = *m.find(id);
    m.setHold(false, {study::analysisKey(positionBoard(s, s.positions[1]))});
    quiet();
    CHECK(m.live(id).hold == study::NoveltyHold::GameInProgress);
    CHECK(noveltyCounts(*m.find(id)).done == 0);

    // Over: it goes on.
    m.setHold(false, {});
    REQUIRE(stepUntil(m, [&] { return noveltyCounts(*m.find(id)).done >= 1; }));
    CHECK(m.live(id).hold == study::NoveltyHold::None);
    CHECK(f.explorer_calls == 0);  // its games are the databases' alone
}

TEST_CASE("novelty searches: Lichess's explorer asked when the search counts its games, and the account is linked") {
    Fixture f;
    NoveltySearches m(f.folder(), f.hooks());
    auto s    = advance();
    s.lichess = true;
    s.positions.resize(1);
    const auto id = m.add(s, 1000);
    m.setAllowance(1);
    // Not linked: not asked, the position counts the databases' games alone.
    REQUIRE(stepUntil(m, [&] { return !m.find(id)->running; }));
    CHECK(f.explorer_calls == 0);
    CHECK_FALSE(m.find(id)->positions[0].lichess);
    CHECK(positionCandidates(*m.find(id), m.find(id)->positions[0]).front().best);
    // Linked: resumed, it asks for the positions searched before; their games kept with them. The engine's first move,
    // played 7 times there, is no longer rare.
    f.linked = true;
    m.setRunning(id, true);
    REQUIRE(stepUntil(m, [&] { return !m.find(id)->running; }));
    CHECK(f.explorer_calls == 1);
    const auto found = *m.find(id);
    const auto& p    = found.positions[0];
    CHECK(p.lichess);
    CHECK(p.lichess_games == 7);
    REQUIRE(p.lichess_played.size() == 1);
    const auto candidates = positionCandidates(*m.find(id), p);
    REQUIRE_FALSE(candidates.empty());
    CHECK_FALSE(candidates.front().best);
    REQUIRE(candidates.front().lichess);
    CHECK(*candidates.front().lichess == 0);
}

TEST_CASE("novelty searches: an engine that is not in the library pauses the search and says so") {
    Fixture f;
    NoveltySearches m(f.folder(), f.hooks());
    const auto id = m.add(advance("gone"), 1000);
    m.setAllowance(1);
    REQUIRE(stepUntil(m, [&] { return !m.find(id)->running; }));
    CHECK(m.live(id).error.find("gone") != std::string::npos);
    CHECK(noveltyCounts(*m.find(id)).waiting == 3);
    m.setRunning(id, true);
    CHECK(m.live(id).error.empty());
    m.remove(id);
    CHECK_FALSE(m.find(id));
    CHECK_FALSE(std::filesystem::exists(f.folder() / (id + ".json")));
}

TEST_CASE("novelty searches: a night shared between the positions left, kept in the profile") {
    auto s  = advance();
    s.night = true;
    startNight(s, 1000);
    CHECK(s.seconds == study::NIGHT_MOST);
    CHECK(s.until == 1000 + study::NIGHT_SECONDS);
    nlohmann::json j = s;
    const auto back  = j.get<NoveltySearch>();
    CHECK(back.night);
    CHECK(back.seconds == study::NIGHT_MOST);
    CHECK(back.until == s.until);
    CHECK(back.line == s.line);
    CHECK(back.positions.size() == 3);
    CHECK(back.positions[2].path == s.line);
    CHECK(noveltySecondsLeft(back) == doctest::Approx(3.0 * study::NIGHT_MOST));
}
