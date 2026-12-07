// How hard a game was to play for each side (#202): its positions' lines kept and read back, each side's figures, the
// sentence, and the short pass run on the mock engine.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <thread>

#include "board_text.hpp"
#include "game_difficulty.hpp"
#include "mock_engines.hpp"
#include "test_support.hpp"

using namespace fcg;

namespace {

struct ScopedEnv {
    const char* name;
    ScopedEnv(const char* n, const char* value) : name(n) {
#ifdef _WIN32
        _putenv_s(n, value);
#else
        setenv(n, value, 1);
#endif
    }
    ~ScopedEnv() {
#ifdef _WIN32
        _putenv_s(name, "");
#else
        unsetenv(name);
#endif
    }
};

ReplayGame gameOf(const char* pgn) {
    std::string error;
    auto game = readPgnGame(pgn, error);
    REQUIRE(game);
    return *game;
}

PositionLines linesOf(std::vector<std::string> moves, std::vector<int> scores, int legal) {
    PositionLines l;
    l.moves  = std::move(moves);
    l.scores = std::move(scores);
    l.legal  = legal;
    l.depths = {{6, l.scores.front()}, {12, l.scores.front()}};
    return l;
}

fastchess::Score cp(int64_t v) { return {fastchess::ScoreType::CP, v}; }

}  // namespace

TEST_CASE("game difficulty: each side's sharp positions, its accuracy and its stretch") {
    const auto game = gameOf("1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 *");
    GameDifficulty d;
    d.engine = "mock";
    d.nodes  = DIFFICULTY_NODES;
    d.first  = 2;  // 1.e4 e5 theory
    d.positions.resize(7);
    // 2.Nf3: one move holds, and it is played; 2…Nc6: calm.
    d.positions[2] = linesOf({"g1f3", "d2d4", "b1c3"}, {40, -30, -40}, 30);
    d.positions[3] = linesOf({"b8c6", "g8f6", "d7d6", "f8c5"}, {-20, -25, -30, -40}, 27);
    // 3.Bb5: one holds, another played; 3…a6: one holds, played.
    d.positions[4] = linesOf({"f1c4", "f1b5", "d2d4"}, {60, -10, -20}, 33);
    d.positions[5] = linesOf({"a7a6", "g8f6", "d7d6"}, {-30, -120, -130}, 26);

    GameReview review;
    for (int i = 0; i < 7; ++i) review.positions.push_back({cp(i % 2 == 0 ? 30 : -30)});

    const auto sides = sideDifficulty(game, false, d, review);
    CHECK(sides[0].positions == 2);
    CHECK(sides[0].sharp == 2);
    CHECK(sides[0].found == 1);
    CHECK(sides[0].stretch == 2);
    CHECK(sides[0].stretch_from == 2);
    CHECK(sides[0].stretch_to == 4);
    CHECK(sides[0].demanding());
    REQUIRE(sides[0].accuracy);
    CHECK(sides[1].positions == 2);
    CHECK(sides[1].sharp == 1);
    CHECK(sides[1].found == 1);
    CHECK(sides[1].stretch == 1);
    CHECK(difficultySentence(game, false, sides) ==
          "White had the harder game to play: 2 sharp positions, 2 in a row from 2.Nf3; a move that held was found 1 "
          "time.");

    const auto levels = difficulties(d);
    REQUIRE(levels[3]);
    CHECK(levels[3]->level == commentary::Sharpness::Calm);
    CHECK_FALSE(levels[0]);
}

TEST_CASE("game difficulty: kept with its game, read back, another game's not read") {
    test::ScratchDir dir("difficulty");
    const auto game = gameOf("1. d4 d5 2. c4 *");
    GameDifficulty d;
    d.engine = "mock";
    d.nodes  = 1000;
    d.first  = 1;
    d.positions.resize(4);
    d.positions[1] = linesOf({"d7d5", "g8f6"}, {-10, -15}, 20);
    REQUIRE(saveDifficulty(dir.path(), game, d));
    const auto back = loadDifficulty(dir.path(), game);
    REQUIRE(back);
    CHECK(back->engine == "mock");
    CHECK(back->first == 1);
    CHECK(back->complete(3));
    REQUIRE(back->positions[1]);
    CHECK(back->positions[1]->moves == d.positions[1]->moves);
    CHECK(back->positions[1]->depths == d.positions[1]->depths);
    CHECK_FALSE(loadDifficulty(dir.path(), gameOf("1. e4 *")));
}

TEST_CASE("game difficulty: the short pass searches each position out of theory with several lines") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    EngineEntry engine;
    engine.name     = "mover";
    engine.cmd      = test::randomMover();
    engine.protocol = "uci";
    DifficultyRunner runner;
    DifficultyRunner::Setup setup;
    setup.engine = engine;
    setup.game   = gameOf("1. e4 e5 2. Nf3 Nc6 *");
    setup.first  = 1;
    setup.nodes  = 1000;
    runner.start(setup);
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while (runner.state().running && std::chrono::steady_clock::now() < end)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto st = runner.state();
    REQUIRE_FALSE(st.running);
    CHECK(st.error.empty());
    CHECK(st.done == 3);
    REQUIRE(st.result.complete(4));
    CHECK_FALSE(st.result.positions[0]);  // theory
    REQUIRE(st.result.positions[1]);
    CHECK(st.result.positions[1]->scores.size() == DIFFICULTY_LINES);
    CHECK(st.result.positions[1]->moves.front() == "a7a6");  // the mock's first legal move
    CHECK(st.result.positions[1]->depths.back().first == 8);
    CHECK_FALSE(st.result.positions[4]);  // the game's end: nothing searched after its last move
}
