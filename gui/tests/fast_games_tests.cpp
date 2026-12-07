// A position judged by fast games (#201): the endgames' kinds, what the games say, a few games played by the mock
// engine against itself.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <thread>

#include "fast_games.hpp"
#include "mock_engines.hpp"

using namespace fcg;

TEST_CASE("fast games: the kind of endgame a position is") {
    CHECK(endingOf(chess::Board(std::string(chess::constants::STARTPOS))) == EndingKind::None);
    CHECK(endingOf(chess::Board("8/5k2/8/8/3P4/8/5K2/8 w - - 0 1")) == EndingKind::Pawn);
    CHECK(endingOf(chess::Board("3r4/5k2/8/8/3P4/8/5K2/3R4 w - - 0 1")) == EndingKind::Rook);
    CHECK(endingOf(chess::Board("2b5/5k2/8/8/3P4/8/5K2/2N5 w - - 0 1")) == EndingKind::Minor);
    CHECK(endingOf(chess::Board("3q4/5k2/8/8/3P4/8/5K2/3Q4 w - - 0 1")) == EndingKind::Queen);
    CHECK(endingOf(chess::Board("2br4/5k2/8/8/3P4/8/5K2/2NR4 w - - 0 1")) == EndingKind::Mixed);
    CHECK(endingOf(chess::Board("2brr3/5k2/8/8/3P4/8/5K2/2NRR3 w - - 0 1")) == EndingKind::None);
}

TEST_CASE("fast games: the score, its margin, the first moves and the endgames") {
    std::vector<FastGame> games;
    const auto add = [&](int result, const char* opening, EndingKind ending, int plies) {
        FastGame g;
        g.result  = result;
        g.opening = opening;
        g.ending  = ending;
        g.plies   = plies;
        games.push_back(g);
    };
    add(1, "8.h4 f5", EndingKind::None, 40);
    add(1, "8.h4 f5", EndingKind::Rook, 60);
    add(0, "8.h4 h6", EndingKind::Rook, 80);
    add(-1, "8.h4 h6", EndingKind::Queen, 100);
    const auto s = summarise(games, 8, true);
    CHECK(s.games == 4);
    CHECK(s.white == 2);
    CHECK(s.draws == 1);
    CHECK(s.black == 1);
    CHECK(s.score == doctest::Approx(0.625));
    CHECK(s.margin > 0.3);
    CHECK(s.endings == 3);
    CHECK(s.kinds[static_cast<std::size_t>(EndingKind::Rook)] == 2);
    CHECK(s.length == doctest::Approx(35));
    CHECK(s.win_move == doctest::Approx(8 + (50 - 1) / 2.0));
    REQUIRE(s.openings.size() == 2);
    CHECK(s.openings[0].games == 2);
    CHECK(s.openings[0].score == doctest::Approx(1.0));
    CHECK(s.openings[1].score == doctest::Approx(0.25));
    CHECK(summarise({}, 1, true).games == 0);
}

TEST_CASE("fast games: the mock engine plays a few games against itself, as PGN") {
#ifdef _WIN32
    _putenv_s("FCG_MOCK_ANALYSIS", "1");
#else
    setenv("FCG_MOCK_ANALYSIS", "1", 1);
#endif
    EngineEntry engine;
    engine.name     = "mover";
    engine.cmd      = test::randomMover();
    engine.protocol = "uci";
    FastGames games;
    FastGames::Setup setup;
    setup.engine    = engine;
    setup.start     = {"8/5k2/8/8/3P4/8/5K2/8 w - - 0 1", {}, false};
    setup.games     = 3;
    setup.at_once   = 2;
    setup.base_ms   = 2000;
    setup.inc_ms    = 10;
    setup.max_plies = 30;
    setup.variety   = 2;
    setup.seed      = 7;
    games.start(setup);
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (games.state().running && std::chrono::steady_clock::now() < end)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto st = games.state();
    CHECK_FALSE(st.running);
    CHECK(st.error.empty());
    REQUIRE(st.done.size() == 3);
    for (const auto& g : st.done) {
        CHECK(g.plies > 0);
        CHECK(g.plies <= 30);
        CHECK(g.ending == EndingKind::Pawn);
        CHECK(g.opening.rfind("1.", 0) == 0);
    }
    const auto pgn = fastGamesPgn(st.done, setup.start, "mover", setup.base_ms, setup.inc_ms);
    CHECK(pgn.find("[FEN \"8/5k2/8/8/3P4/8/5K2/8 w - - 0 1\"]") != std::string::npos);
    CHECK(pgn.find("[Round \"3\"]") != std::string::npos);
}
