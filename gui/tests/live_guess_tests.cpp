// Guessing a live game's next move (#210): the guess kept apart from the game and changeable until the game's next move
// arrives, scored then by the analysis engine (the library's mock) with the scale of guessing the moves, or at once
// when it was the move played; the counts of the game and of the round kept in the profile and read back; a correction
// of the game drops the guess; moves faster than the engine queued, four at most; without an engine nothing counted.
#include <doctest/doctest.hpp>

#include <cstdlib>
#include <filesystem>
#include <string>

#include <chess.hpp>
#include <study/game_tree.hpp>

#include "analysis.hpp"
#include "board_text.hpp"
#include "live_guess.hpp"
#include "mistakes.hpp"
#include "mock_engines.hpp"
#include "model.hpp"
#include "test_support.hpp"

using namespace fcg;
using namespace fcg::test;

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

// A game of our own, followed move by move.
constexpr const char* GAME_PGN =
    "[Event \"Open tournament\"]\n[White \"Player_A\"]\n[Black \"Player_B\"]\n[Result \"*\"]\n\n"
    "1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 4. Ba4 Nf6 5. O-O Be7 6. Re1 b5 7. Bb3 d6 8. c3 O-O *\n\n";

ReplayGame fullGame() {
    std::string error;
    auto game = readPgnGame(GAME_PGN, error);
    REQUIRE_MESSAGE(game, error);
    return *game;
}

// The game as received so far: its first `plies` moves.
ReplayGame upTo(int plies) {
    auto game = fullGame();
    game.moves.resize(static_cast<std::size_t>(plies));
    return game;
}

chess::Move moveAt(int plies, const std::string& uci) {
    return chess::uci::uciToMove(boardAt(upTo(plies), false, plies), uci);
}

EngineEntry mockEngine() {
    EngineEntry e;
    e.name     = "Mock";
    e.cmd      = randomMover();
    e.protocol = "uci";
    return e;
}

}  // namespace

TEST_CASE("live guess: kept apart until the move arrives, scored then, counted for the game and the round") {
    ScopedEnv analysis("FCG_MOCK_ANALYSIS", "1");
    ScratchDir dir("live-guess");
    const auto file = dir.path() / "guess" / "live.json";
    LiveCounts counts(file);
    const auto engine = mockEngine();
    LiveGuesser live;

    // Off: no guess.
    live.follow("round-1", "game-1", upTo(4), false);
    CHECK_FALSE(live.guess(4, moveAt(4, "f1b5")));
    live.setOn(true);
    // At another position than the game's last: refused; at its last, kept and changeable.
    CHECK_FALSE(live.guess(3, moveAt(3, "b8c6")));
    REQUIRE(live.guess(4, moveAt(4, "f1b5")));
    CHECK(live.guessText() == "3.Bb5");
    REQUIRE(live.guess(4, moveAt(4, "f1c4")));
    CHECK(live.guessText() == "3.Bc4");
    CHECK(live.guessPly() == 4);

    // 3.Bb5 arrives: the guess scored by the engine, a second on the position after each move.
    live.follow("round-1", "game-1", upTo(5), false);
    CHECK_FALSE(live.guessMove());
    CHECK(live.queued() == 1);
    REQUIRE(waitUntil(
        [&] {
            live.poll(&engine, 16, counts);
            return live.last().has_value();
        },
        60s));
    const auto first = *live.last();
    CHECK(first.played == "f1b5");
    CHECK(first.guess == "f1c4");
    CHECK(first.played_text == "3.Bb5");
    CHECK(first.guess_text == "3.Bc4");
    CHECK_FALSE(first.same);
    CHECK(first.scored);
    CHECK(first.points == guessPoints(false, first.played_pawns, first.guess_pawns));
    CHECK(first.ply == 4);
    CHECK(live.queued() == 0);
    CHECK(counts.game("round-1", "game-1") == LiveCount{1, 0, first.points});

    // 4.Ba4 guessed as it is played: 3 points, no engine needed.
    live.follow("round-1", "game-1", upTo(6), false);
    REQUIRE(live.guess(6, moveAt(6, "b5a4")));
    live.follow("round-1", "game-1", upTo(7), false);
    live.poll(nullptr, 16, counts);
    REQUIRE(live.last());
    CHECK(live.last()->same);
    CHECK(live.last()->points == 3);
    CHECK(counts.game("round-1", "game-1") == LiveCount{2, 1, first.points + 3});

    // Another game of the round: its own count, the round's adding both.
    live.follow("round-1", "game-2", upTo(2), false);
    CHECK_FALSE(live.last());  // another game: its last guess none yet
    REQUIRE(live.guess(2, moveAt(2, "g1f3")));
    live.follow("round-1", "game-2", upTo(3), false);
    live.poll(nullptr, 16, counts);
    CHECK(counts.game("round-1", "game-2") == LiveCount{1, 1, 3});
    CHECK(counts.round("round-1") == LiveCount{3, 2, first.points + 6});
    CHECK(counts.round("round-2") == LiveCount{});

    // Kept in the profile: read back.
    LiveCounts again(file);
    CHECK(again.game("round-1", "game-1") == LiveCount{2, 1, first.points + 3});
    CHECK(again.round("round-1") == LiveCount{3, 2, first.points + 6});

    // A correction (a move taken back by the broadcast): the guess dropped, nothing scored.
    REQUIRE(live.guess(3, moveAt(3, "b8c6")));
    live.follow("round-1", "game-2", upTo(2), false);
    CHECK_FALSE(live.guessMove());
    CHECK(live.queued() == 0);

    // Without an engine, a guess other than the move: not scored, not counted.
    REQUIRE(live.guess(2, moveAt(2, "d2d4")));
    live.follow("round-1", "game-2", upTo(3), false);
    live.poll(nullptr, 16, counts);
    REQUIRE(live.last());
    CHECK_FALSE(live.last()->scored);
    CHECK(counts.game("round-1", "game-2") == LiveCount{1, 1, 3});

    // Off: the guess forgotten.
    REQUIRE(live.guess(3, moveAt(3, "b8c6")));
    live.setOn(false);
    CHECK_FALSE(live.guessMove());
    CHECK_FALSE(live.guess(3, moveAt(3, "b8c6")));
}

TEST_CASE("live guess: moves faster than the engine queued, four at most, the oldest left out") {
    ScratchDir dir("live-guess-queue");
    LiveCounts counts(dir.path() / "guess" / "live.json", true);  // scripted: nothing written
    LiveGuesser live;
    live.setOn(true);
    live.follow("round", "game", upTo(2), false);
    // Six guesses, each other than the move that came, no poll between them: four wait, two left out.
    const char* wrong[] = {"d2d4", "b8a6", "b1c3", "a7a5", "b1a3", "h7h6"};
    for (int plies = 2; plies < 8; ++plies) {
        REQUIRE(live.guess(plies, moveAt(plies, wrong[plies - 2])));
        live.follow("round", "game", upTo(plies + 1), false);
    }
    CHECK(live.queued() == LiveGuesser::MOST_QUEUED);
    CHECK(live.skipped() == 2);
    // Without an engine they are said unscored, and counted nowhere; nothing written in a scripted run.
    live.poll(nullptr, 16, counts);
    CHECK(live.queued() == 0);
    CHECK(counts.round("round") == LiveCount{});
    CHECK_FALSE(std::filesystem::exists(dir.path() / "guess" / "live.json"));
}
