// A game between two engines of the library from a position of the Board page, played outside fastchess, against
// the mock engine: a pair with the colours reversed, a loss on time, a stop, the PGN file; the user against an
// engine, their clock held while an electronic board follows the game (#132); and the Play page's game (#83): the
// engine's openings, moves taken back, a draw offered, a game resumed. Its time controls (#218): the clock's
// arithmetic with periods, a delay, a fixed time a move or none, what the engine is told, the PGN tags; the pause,
// Move now and pondering, against the mock engine.

#include <doctest/doctest.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <thread>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <tour/pgn_index.hpp>

#include "board_game.hpp"
#include "board_text.hpp"
#include "mock_engines.hpp"
#include "run.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;

namespace {

using fcg::test::randomMover;

void setVar(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

EngineEntry engine(const std::string& name, int threads = 1) {
    EngineEntry e;
    e.name     = name;
    e.cmd      = randomMover();
    e.protocol = "uci";
    if (threads > 1) e.options.emplace_back("Threads", std::to_string(threads));
    return e;
}

BoardMatch::State waitEnd(BoardMatch& match, std::chrono::seconds limit = 60s) {
    BoardMatch::State state;
    uint64_t version = 0;
    const auto until = std::chrono::steady_clock::now() + limit;
    while (std::chrono::steady_clock::now() < until) {
        match.state(state, version);
        if (!state.running) break;
        std::this_thread::sleep_for(10ms);
    }
    match.reap();
    return state;
}

// The state once `done` holds, or the last one after `limit`.
template <typename F>
BoardMatch::State waitFor(BoardMatch& match, F done, std::chrono::seconds limit = 30s) {
    BoardMatch::State state;
    uint64_t version = 0;
    const auto until = std::chrono::steady_clock::now() + limit;
    while (std::chrono::steady_clock::now() < until) {
        match.state(state, version);
        if (done(state)) break;
        std::this_thread::sleep_for(5ms);
    }
    return state;
}

// The lines the mock engine received (FCG_MOCK_LOG).
std::vector<std::string> logLines(const fs::path& file) {
    std::ifstream in(file);
    std::vector<std::string> out;
    for (std::string line; std::getline(in, line);) out.push_back(line);
    return out;
}

// Whether a line starting with `start` came after the `nth` line starting with `after` (0: the first), and before any
// line starting with `before` after it (empty: none looked for).
bool cameAfter(const std::vector<std::string>& lines, const std::string& after, int nth, const std::string& start,
               const std::string& before = {}) {
    int seen = -1;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].rfind(after, 0) != 0 || ++seen != nth) continue;
        for (std::size_t k = i + 1; k < lines.size(); ++k) {
            if (lines[k].rfind(start, 0) == 0) return true;
            if (!before.empty() && lines[k].rfind(before, 0) == 0) return false;
        }
        return false;
    }
    return false;
}

int countStarting(const std::vector<std::string>& lines, const std::string& start) {
    return static_cast<int>(
        std::count_if(lines.begin(), lines.end(), [&](const std::string& l) { return l.rfind(start, 0) == 0; }));
}

// A number after `word` in a line ("btime 59700"), -1 when it is not there.
int64_t valueAfter(const std::string& line, const std::string& word) {
    const auto at = line.find(" " + word + " ");
    if (at == std::string::npos) return -1;
    return std::stoll(line.substr(at + word.size() + 2));
}

// The lines starting with `start`.
std::vector<std::string> linesStarting(const std::vector<std::string>& lines, const std::string& start) {
    std::vector<std::string> out;
    for (const auto& l : lines)
        if (l.rfind(start, 0) == 0) out.push_back(l);
    return out;
}

// A legal move of the game's position, in UCI.
std::string anyMove(const BoardMatch::State& state, const std::string& fen) {
    chess::Board board;
    board.setFen(fen);
    for (const auto& m : state.current.moves) board.makeMove<true>(m.move);
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    return moves.empty() ? std::string() : chess::uci::moveToUci(moves[0]);
}

}  // namespace

TEST_CASE("board game: a pair of games with the colours reversed, every move legal, both in the PGN file") {
    const ScratchDir dir("fcg-board-game");
    const auto pgn = dir / "games.pgn";

    BoardMatch match;
    BoardMatchSetup setup;
    setup.first        = "Alpha";
    setup.second       = "Bravo";
    setup.first_clock  = {10, 0.1};
    setup.second_clock = {10, 0.1};
    setup.pair         = true;
    setup.fen          = "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3";
    std::string error;
    const int before = boardThreads();
    REQUIRE(match.start(engine("Alpha", 3), engine("Bravo"), setup, pgn, error));
    CHECK(boardThreads() == before + 3);  // the larger of the two: they take turns
    const auto state = waitEnd(match);
    CHECK(boardThreads() == before);
    CHECK(state.error.empty());
    REQUIRE(state.finished.size() == 2);
    CHECK(state.finished[0].header("White") == "Alpha");
    CHECK(state.finished[0].header("Black") == "Bravo");
    CHECK(state.finished[1].header("White") == "Bravo");
    CHECK(state.finished[1].header("Round") == "2");
    CHECK(state.finished[0].header("TimeControl") == "10+0.1");
    for (const auto& g : state.finished) {
        CAPTURE(g.final_comment);
        CHECK((g.result == "1-0" || g.result == "0-1" || g.result == "1/2-1/2"));
        CHECK(!g.final_comment.empty());
        CHECK(g.start_fen == setup.fen);
        REQUIRE(!g.moves.empty());
        CHECK(g.moves[0].mover == chess::Color::WHITE);
        CHECK(g.moves[0].time_ms >= 0);
    }

    // Both games in the file, read back move for move.
    std::ifstream in(pgn, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();  // Windows removes no file still open
    std::istringstream stream(text);
    const auto index = tour::indexPgn(stream);
    REQUIRE(index.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& span = index.games[i].span;
        std::string read_error;
        const auto game = readPgnGame(text.substr(span.offset, span.length), read_error);
        REQUIRE(game);
        CHECK(game->moves.size() == state.finished[i].moves.size());
        CHECK(game->result == state.finished[i].result);
        CHECK(game->header("Termination") == state.finished[i].final_comment);
    }
    fs::remove_all(dir);
}

TEST_CASE("board game: an engine that thinks past its clock loses on time; a stop ends the game without a result") {
    const ScratchDir dir("fcg-board-game-time");
    BoardMatchSetup setup;
    setup.first        = "Slow";
    setup.second       = "Bravo";
    setup.first_clock  = {0.1, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    std::string error;
    {
        setVar("FCG_MOCK_MOVE_MS", "400");
        BoardMatch match;
        REQUIRE(match.start(engine("Slow"), engine("Bravo"), setup, dir / "time.pgn", error));
        const auto state = waitEnd(match);
        setVar("FCG_MOCK_MOVE_MS", nullptr);
        REQUIRE(state.finished.size() == 1);
        CHECK(state.finished[0].result == "0-1");
        CHECK(state.finished[0].final_comment.find("Slow") != std::string::npos);
        CHECK(state.finished[0].moves.empty());
    }
    {
        setVar("FCG_MOCK_MOVE_MS", "200");
        setup.first_clock = {60, 0};
        BoardMatch match;
        REQUIRE(match.start(engine("Slow"), engine("Bravo"), setup, dir / "stop.pgn", error));
        std::this_thread::sleep_for(700ms);
        const auto asked = std::chrono::steady_clock::now();
        match.stop();
        setVar("FCG_MOCK_MOVE_MS", nullptr);
        CHECK(std::chrono::steady_clock::now() - asked < 5s);
        CHECK_FALSE(match.running());
        BoardMatch::State state;
        uint64_t version = 0;
        match.state(state, version);
        REQUIRE(state.finished.size() == 1);
        CHECK(state.finished[0].result == "*");
    }
    // An engine without its program.
    {
        BoardMatch match;
        auto missing = engine("Gone");
        missing.cmd  = (dir / "no-such-engine").string();
        CHECK_FALSE(match.start(missing, engine("Bravo"), setup, dir / "x.pgn", error));
        CHECK(error.find("no-such-engine") != std::string::npos);
    }
    CHECK(clockText({60, 0.6}) == "1+0.6");
    CHECK(clockText({2400, 0}) == "40+0");
    CHECK(clockText({30, 0.2}) == "0:30+0.2");
    CHECK(clockText({90, 1}) == "1:30+1");
    fs::remove_all(dir);
}

TEST_CASE("board game: the user against an engine, their moves at their turn only, the engine's scores kept back") {
    const ScratchDir dir("fcg-board-game-human");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";  // no program: the user
    std::string error;

    setVar("FCG_MOCK_MOVE_MS", "300");
    BoardMatch match;
    const int before = boardThreads();
    REQUIRE(match.start(you, engine("Bravo", 2), setup, dir / "human.pgn", error));
    CHECK(boardThreads() == before + 2);  // the engine's threads only

    // Their turn: the move is taken.
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    REQUIRE(state.you == chess::Color::WHITE);
    match.play("e2e4");
    // The engine's turn: a move given now is not taken.
    state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::BLACK; });
    REQUIRE(state.current.moves.size() == 1);
    CHECK(state.current.moves[0].san == "e4");
    match.play("d2d4");
    state =
        waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE && s.current.moves.size() == 2; });
    REQUIRE(state.current.moves.size() == 2);
    CHECK(state.current.moves[1].mover == chess::Color::BLACK);
    // The engine's score and depth are not shown while the user plays.
    CHECK_FALSE(state.current.moves[1].score.has_value());
    CHECK(state.current.moves[1].depth == 0);
    CHECK(state.info.empty());

    // Resigned while the engine thinks: the user's side loses at once, the engine stopped.
    match.play(anyMove(state, setup.fen));
    state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::BLACK; });
    match.resign();
    state = waitEnd(match);
    setVar("FCG_MOCK_MOVE_MS", nullptr);
    CHECK(boardThreads() == before);
    REQUIRE(state.finished.size() == 1);
    const auto& game = state.finished[0];
    CHECK(game.result == "0-1");
    CHECK(game.final_comment.find("You") != std::string::npos);
    CHECK(game.header("White") == "You");
    REQUIRE(game.moves.size() >= 3);
    CHECK(game.moves[1].score.has_value());  // the finished game has them

    // A pair: the user has Black, then White; their clock runs out in the first game.
    setup.human        = 1;
    setup.first        = "Bravo";
    setup.second       = "You";
    setup.second_clock = {0.3, 0};
    setup.pair         = true;
    BoardMatch pair;
    REQUIRE(pair.start(engine("Bravo"), you, setup, dir / "pair.pgn", error));
    state = waitFor(pair, [](const auto& s) { return s.you.has_value(); });
    CHECK(state.you == chess::Color::BLACK);
    state = waitFor(pair, [](const auto& s) { return s.game == 1 && s.you == chess::Color::WHITE; });
    REQUIRE(state.game == 1);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].result == "1-0");
    CHECK(state.finished[0].final_comment.find("on time") != std::string::npos);
    pair.stop();
    fs::remove_all(dir);
}

TEST_CASE(
    "board game: an electronic board following the game holds the user's clock until the engine's move is on it") {
    const ScratchDir dir("fcg-board-game-held");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    match.followedByBoard(true);
    REQUIRE(match.start(you, engine("Bravo"), setup, dir / "held.pgn", error));

    // The first turn: held, the clock not running, until the board says it stands as the game.
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE && s.held; });
    REQUIRE(state.held);
    CHECK(state.clockNow(0, std::chrono::steady_clock::now() + 10s) == 60000);
    match.releaseClock(0);
    state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE && !s.held; });
    REQUIRE_FALSE(state.held);
    CHECK(state.clockNow(0, state.think_start + 1s) == 59000);
    // Time must pass on the running clock: a move given within the millisecond of the release costs nothing.
    std::this_thread::sleep_for(20ms);
    match.play("e2e4");
    state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 2 && s.held; });
    REQUIRE(state.held);
    const auto after_first = state.clock_ms[0];
    CHECK(after_first < 60000);

    // A release for another turn frees nothing.
    match.releaseClock(0);
    std::this_thread::sleep_for(100ms);
    state = waitFor(match, [](const auto&) { return true; });
    CHECK(state.held);
    // A move given while held (a click) takes no time.
    match.play(anyMove(state, setup.fen));
    state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 4 && s.held; });
    REQUIRE(state.current.moves.size() == 4);
    CHECK(state.clock_ms[0] == after_first);

    // The board no longer following: the clock runs.
    match.followedByBoard(false);
    state = waitFor(match, [](const auto& s) { return !s.held && s.thinking == chess::Color::WHITE; });
    CHECK_FALSE(state.held);
    match.stop();
    fs::remove_all(dir);
}

TEST_CASE("board game: against the engine of the Play page, its openings first, moves taken back, a draw declined") {
    const ScratchDir dir("fcg-board-game-play");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    setup.event        = "RookStudio game against an engine";
    setup.tags         = {{"Strength", "UCI_Elo 1500"}};
    // Its openings: c5 after e4, d6 after Nf3, nothing else.
    setup.book = [](const chess::Board& board) -> std::optional<std::string> {
        const auto fen = board.getFen();
        if (fen.rfind("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b", 0) == 0) return "c7c5";
        if (fen.rfind("rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b", 0) == 0) return "d7d6";
        return std::nullopt;
    };
    EngineEntry you;
    you.name = "You";
    std::string error;
    setVar("FCG_MOCK_MOVE_MS", "300");  // its own moves take a while: one is taken back while it thinks
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
    const auto your_turn = [](std::size_t moves) {
        return [moves](const BoardMatch::State& s) {
            return s.current.moves.size() == moves && s.thinking == chess::Color::WHITE;
        };
    };
    auto state = waitFor(match, your_turn(0));
    CHECK(state.current.header("Event") == "RookStudio game against an engine");
    CHECK(state.current.header("Strength") == "UCI_Elo 1500");
    match.play("e2e4");
    state = waitFor(match, your_turn(2));
    REQUIRE(state.current.moves.size() == 2);
    CHECK(state.current.moves[1].san == "c5");
    CHECK(state.current.moves[1].time_ms == 0);  // from its openings: at once, taking nothing from its clock
    CHECK(state.clock_ms[1] == 60000);
    CHECK(state.last_book == 1);
    CHECK_FALSE(state.book_out);
    match.play("g1f3");
    state = waitFor(match, your_turn(4));
    REQUIRE(state.current.moves.size() == 4);
    CHECK(state.current.moves[3].san == "d6");
    CHECK(state.last_book == 3);
    // Out of its openings: the engine plays.
    match.play("d2d4");
    state = waitFor(match, your_turn(6));
    REQUIRE(state.current.moves.size() == 6);
    CHECK(state.book_out);
    CHECK(state.last_book == 3);
    REQUIRE(state.clocks_before.size() == 6);

    // Taken back at the user's turn: their move and the engine's answer, the clocks as before it, its openings asked
    // again.
    const auto before = state.clocks_before[4];
    match.takeBack();
    state = waitFor(match,
                    [](const BoardMatch::State& s) { return s.takebacks == 1 && s.thinking == chess::Color::WHITE; });
    CHECK(state.current.moves.size() == 4);
    CHECK(state.clock_ms == before);
    CHECK(state.clocks_before.size() == 4);
    CHECK_FALSE(state.book_out);

    // A draw offered so early: declined with its move.
    match.offerDraw();
    state = waitFor(match, [](const BoardMatch::State& s) { return s.draw_offered; });
    CHECK(state.draw_offered);
    match.play("d2d4");
    state = waitFor(match, your_turn(6));
    REQUIRE(state.current.moves.size() == 6);
    CHECK_FALSE(state.draw_offered);
    CHECK(state.draw_declined == 5);

    // Taken back while the engine thinks: the user's move alone, the engine's search stopped.
    match.play(anyMove(state, setup.fen));
    state = waitFor(match, [](const BoardMatch::State& s) {
        return s.current.moves.size() == 7 && s.thinking == chess::Color::BLACK;
    });
    match.takeBack();
    state = waitFor(match,
                    [](const BoardMatch::State& s) { return s.takebacks == 2 && s.thinking == chess::Color::WHITE; });
    CHECK(state.current.moves.size() == 6);
    match.stop();
    setVar("FCG_MOCK_MOVE_MS", nullptr);
    uint64_t version = 0;
    match.state(state, version);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].result == "*");
    CHECK(state.finished[0].header("Strength") == "UCI_Elo 1500");
    // No PGN file asked for: none written.
    CHECK(fs::is_empty(dir));
    fs::remove_all(dir);
}

TEST_CASE("board game: a game resumed where it was left; a draw taken once 20 moves are played") {
    const ScratchDir dir("fcg-board-game-resume");
    // 40 plies played at random from the start, none ending the game.
    ReplayGame so_far;
    so_far.start_fen = std::string(chess::constants::STARTPOS);
    so_far.headers   = {{"Event", "Resumed"}, {"White", "You"}, {"Black", "Bravo"}};
    chess::Board board;
    std::mt19937 rng(83);
    while (so_far.moves.size() < 40) {
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        REQUIRE(legal.size() > 0);
        const auto move = legal[static_cast<int>(rng() % legal.size())];
        auto after      = board;
        after.makeMove<true>(move);
        if (after.isGameOver().second != chess::GameResult::NONE) continue;
        ReplayMove m;
        m.move    = move;
        m.mover   = board.sideToMove();
        m.san     = chess::uci::moveToSan(board, move);
        m.time_ms = 100;
        so_far.moves.push_back(m);
        board = after;
    }
    BoardMatchSetup setup;
    setup.first                = "You";
    setup.second               = "Bravo";
    setup.first_clock          = {60, 0};
    setup.second_clock         = {60, 0};
    setup.fen                  = so_far.start_fen;
    setup.human                = 0;
    setup.resume               = so_far;
    setup.resume_clock_ms      = {50000, 40000};
    setup.resume_clocks_before = std::vector<std::array<int64_t, 2>>(40, {60000, 60000});
    setup.resume_takebacks     = 3;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, dir / "resumed.pgn", error));
    auto state = waitFor(match, [](const BoardMatch::State& s) { return s.thinking == chess::Color::WHITE; });
    CHECK(state.current.moves.size() == 40);
    CHECK(state.current.header("Event") == "Resumed");
    CHECK(state.clock_ms == std::array<int64_t, 2>{50000, 40000});
    CHECK(state.takebacks == 3);
    // The mock engine says 0.00 from its side: after move 20, it takes the draw.
    match.offerDraw();
    match.play(anyMove(state, setup.fen));
    state = waitEnd(match);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].result == "1/2-1/2");
    CHECK(state.finished[0].final_comment.find("agreement") != std::string::npos);
    CHECK(state.finished[0].moves.size() == 41);
    CHECK(fs::is_regular_file(dir / "resumed.pgn"));
    fs::remove_all(dir);
}

TEST_CASE("board game: the clock with periods, a delay, a fixed time a move or none, as it counts") {
    GameClock classical{5400, 0};
    classical.moves = 40;
    classical.more  = {{0, 1800, 30}};
    CHECK(clockStartMs(classical) == 5400000);
    CHECK(clockPeriodAt(classical, 0) == PeriodAt{0, 40});
    CHECK(clockPeriodAt(classical, 11) == PeriodAt{0, 29});
    CHECK(clockPeriodAt(classical, 39) == PeriodAt{0, 1});
    CHECK(clockPeriodAt(classical, 40) == PeriodAt{1, 0});
    CHECK(clockPeriodAt(classical, 120) == PeriodAt{1, 0});
    CHECK(clockAfterMove(classical, 0, 5400000, 3000) == 5397000);
    // The 40th move: what is left carried over, the next period's 30 minutes added; then its increment.
    CHECK(clockAfterMove(classical, 39, 1000000, 5000) == 2795000);
    CHECK(clockAfterMove(classical, 40, 2795000, 10000) == 2815000);
    CHECK(clockIncMs(classical, 39) == 0);
    CHECK(clockIncMs(classical, 40) == 30000);

    // Three periods, the moves counted per side: 40, then 20, then the rest with 30 s a move.
    GameClock three{7200, 0};
    three.moves = 40;
    three.more  = {{20, 3600, 0}, {0, 900, 30}};
    CHECK(clockPeriodAt(three, 40) == PeriodAt{1, 20});
    CHECK(clockPeriodAt(three, 59) == PeriodAt{1, 1});
    CHECK(clockPeriodAt(three, 60) == PeriodAt{2, 0});
    CHECK(clockAfterMove(three, 59, 100000, 1000) == 99000 + 900000);
    CHECK(clockIncMs(three, 60) == 30000);
    // A last period that counts moves repeats: 20 moves in 10 min, again and again.
    GameClock repeat{600, 0};
    repeat.moves = 20;
    CHECK(clockPeriodAt(repeat, 19) == PeriodAt{0, 1});
    CHECK(clockPeriodAt(repeat, 20) == PeriodAt{0, 20});
    CHECK(clockPeriodAt(repeat, 45) == PeriodAt{0, 15});
    CHECK(clockAfterMove(repeat, 39, 5000, 1000) == 604000);

    // A simple delay: the clock waits, the time not used is not gained.
    GameClock delay{300, 5};
    delay.delay = true;
    CHECK(clockDelayMs(delay, 0) == 5000);
    CHECK(clockIncMs(delay, 0) == 0);
    CHECK(clockAfterMove(delay, 0, 300000, 3000) == 300000);
    CHECK(clockAfterMove(delay, 0, 300000, 8000) == 297000);
    CHECK(clockRunning(delay, 0, 300000, 4000) == 300000);
    CHECK(clockRunning(delay, 0, 300000, 7000) == 298000);
    CHECK(clockAllowance(delay, 0, 1000) == 6000);
    CHECK_FALSE(clockLost(delay, 0, 1000, 6000 + CLOCK_MARGIN.count()));
    CHECK(clockLost(delay, 0, 1000, 6001 + CLOCK_MARGIN.count()));

    // A fixed time a move: that time again at each move, lost past it and the margin.
    const auto fixed = fixedClock(10);
    CHECK(clockStartMs(fixed) == 10000);
    CHECK(clockAfterMove(fixed, 3, 10000, 7000) == 10000);
    CHECK(clockAllowance(fixed, 3, 10000) == 10000);
    CHECK(clockPeriodAt(fixed, 5) == PeriodAt{});
    CHECK_FALSE(clockLost(fixed, 0, 10000, 10000 + CLOCK_MARGIN.count()));
    CHECK(clockLost(fixed, 0, 10000, 10001 + CLOCK_MARGIN.count()));
    // No clock: never lost.
    const auto none = noClock();
    CHECK_FALSE(clockAllowance(none, 0, 0));
    CHECK_FALSE(clockLost(none, 0, 0, 3600000));
    CHECK(clockAfterMove(none, 0, 0, 5000) == 0);

    // A clock as before counts as before.
    const GameClock plain{60, 0.6};
    CHECK(plainClock(plain));
    CHECK_FALSE(plainClock(classical));
    CHECK(clockAfterMove(plain, 0, 60000, 1000) == 59600);
    CHECK(clockRunning(plain, 0, 60000, 1000) == 59000);
    CHECK_FALSE(clockLost(plain, 0, 1000, 1000 + CLOCK_MARGIN.count()));
    CHECK(clockLost(plain, 0, 1000, 1001 + CLOCK_MARGIN.count()));
}

TEST_CASE("board game: what the engine is told of the clocks, movestogo and movetime") {
    const GameClock plain{60, 0.6};
    // As before for a clock as before.
    CHECK(clockGo({plain, plain}, {59000, 58000}, {3, 3}, 0) == "go wtime 59000 btime 58000 winc 600 binc 600");
    CHECK(clockGo({GameClock{60, 0}, GameClock{60, 0}}, {60000, 60000}, {0, 0}, 0, 5000) ==
          "go wtime 55000 btime 60000 winc 0 binc 0");
    // Periods: the moves left until the control, for the side to move.
    GameClock classical{5400, 0};
    classical.moves = 40;
    classical.more  = {{0, 1800, 30}};
    CHECK(clockGo({classical, classical}, {4000000, 4100000}, {11, 11}, 0) ==
          "go wtime 4000000 btime 4100000 winc 0 binc 0 movestogo 29");
    CHECK(clockGo({classical, classical}, {4000000, 4100000}, {40, 39}, 1) ==
          "go wtime 4000000 btime 4100000 winc 30000 binc 0 movestogo 1");
    CHECK(clockGo({classical, classical}, {4000000, 4100000}, {41, 40}, 1) ==
          "go wtime 4000000 btime 4100000 winc 30000 binc 30000");
    // A delay: what is left and the delay, no increment promised.
    GameClock delay{300, 5};
    delay.delay = true;
    CHECK(clockGo({delay, delay}, {300000, 200000}, {0, 0}, 1) == "go wtime 305000 btime 205000 winc 0 binc 0");
    // A fixed time a move: movetime, what a pause took before taken off.
    CHECK(clockGo({noClock(), fixedClock(10)}, {0, 10000}, {0, 0}, 1) == "go movetime 10000");
    CHECK(clockGo({noClock(), fixedClock(10)}, {0, 10000}, {0, 0}, 1, 3000) == "go movetime 7000");
    // The engine on a clock, the user at a fixed time a move, or without a clock.
    CHECK(clockGo({fixedClock(10), GameClock{900, 10}}, {10000, 900000}, {2, 2}, 1) ==
          "go wtime 10000 btime 900000 winc 0 binc 10000");
    CHECK(clockGo({noClock(), GameClock{900, 10}}, {0, 900000}, {0, 0}, 1) == "go btime 900000 binc 10000");
}

TEST_CASE("board game: the PGN TimeControl and TimeDelay of each time control, read back; those written before") {
    GameClock classical{5400, 0};
    classical.moves = 40;
    classical.more  = {{0, 1800, 30}};
    GameClock delay{300, 5};
    delay.delay = true;
    GameClock delays{5400, 0};
    delays.moves = 40;
    delays.more  = {{0, 1800, 30}};
    delays.delay = true;
    GameClock repeat{600, 0};
    repeat.moves = 20;
    // A clock as before, written as before.
    CHECK(pgnTimeControl(GameClock{60, 0.6}) == "60+0.6");
    CHECK(pgnTimeControl(GameClock{900, 10}) == "900+10");
    CHECK(pgnTimeControl(GameClock{10, 0.1}) == "10+0.1");
    CHECK(pgnTimeDelay(GameClock{900, 10}).empty());
    CHECK(pgnTimeControl(classical) == "40/5400:1800+30");
    CHECK(pgnTimeDelay(classical).empty());
    CHECK(pgnTimeControl(fixedClock(10)) == "1/10");
    CHECK(pgnTimeControl(noClock()) == "-");
    CHECK(pgnTimeControl(delay) == "300");
    CHECK(pgnTimeDelay(delay) == "5");
    CHECK(pgnTimeControl(delays) == "40/5400:1800");
    CHECK(pgnTimeDelay(delays) == "0:30");
    CHECK(pgnTimeControl(repeat) == "20/600");
    for (const auto& c : {GameClock{60, 0.6}, GameClock{900, 10}, classical, delay, delays, repeat, fixedClock(10),
                          fixedClock(0.5), noClock()}) {
        CAPTURE(pgnTimeControl(c));
        const auto read = parseTimeControl(pgnTimeControl(c), pgnTimeDelay(c));
        REQUIRE(read);
        CHECK(*read == c);
    }
    // The games written before read back the same; what is not a time control reads as none.
    CHECK(parseTimeControl("60+0.6") == GameClock{60, 0.6});
    CHECK(parseTimeControl("900+10") == GameClock{900, 10});
    CHECK(parseTimeControl("600") == GameClock{600, 0});
    CHECK_FALSE(parseTimeControl("?"));
    CHECK_FALSE(parseTimeControl(""));
    CHECK_FALSE(parseTimeControl("*180"));
    CHECK_FALSE(parseTimeControl("abc"));
    const auto standard = parseTimeControl("40/9000:3600");
    REQUIRE(standard);
    CHECK(standard->moves == 40);
    CHECK(standard->more == std::vector<ClockPeriod>{{0, 3600, 0}});

    // In JSON (board.json, play.json): a clock as before written as before, base and increment alone.
    CHECK(nlohmann::json(GameClock{60, 0.6}).dump() == R"({"base_s":60.0,"inc_s":0.6})");
    CHECK(nlohmann::json::parse(R"({"base_s":900.0,"inc_s":10.0})").get<GameClock>() == GameClock{900, 10});
    CHECK(nlohmann::json::parse("{}").get<GameClock>() == GameClock{});
    for (const auto& c : {classical, delay, delays, fixedClock(10), noClock()})
        CHECK(nlohmann::json(c).get<GameClock>() == c);
}

TEST_CASE("board game: the Board page's engine match keeps its clock, its tag and what its engines are told") {
    const ScratchDir dir("fcg-board-game-plain");
    setVar("FCG_MOCK_LOG", (dir / "engine.log").string().c_str());
    BoardMatchSetup setup;
    setup.first        = "Alpha";
    setup.second       = "Bravo";
    setup.first_clock  = {10, 0.1};
    setup.second_clock = {10, 0.1};
    setup.fen          = std::string(chess::constants::STARTPOS);
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(engine("Alpha"), engine("Bravo"), setup, dir / "games.pgn", error));
    auto state = waitFor(match, [](const auto& s) { return s.current.moves.size() >= 4; });
    match.stop();
    setVar("FCG_MOCK_LOG", nullptr);
    const auto lines = logLines(dir / "engine.log");
    const auto goes  = linesStarting(lines, "go");
    REQUIRE(goes.size() >= 2);
    CHECK(goes[0] == "go wtime 10000 btime 10000 winc 100 binc 100");
    for (const auto& go : goes) {
        CHECK(go.find("movestogo") == std::string::npos);
        CHECK(go.find("ponder") == std::string::npos);
    }
    CHECK(countStarting(lines, "setoption name Ponder") == 0);
    state = waitEnd(match);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].header("TimeControl") == "10+0.1");
    CHECK(state.finished[0].header("TimeDelay").empty());
    for (const auto& m : state.finished[0].moves) CHECK_FALSE(m.clock_ms.has_value());  // no [%clk], as before
    CHECK(state.finished[0].header("Pauses").empty());
    fs::remove_all(dir);
}

TEST_CASE("board game: a depth and a node limit reach the right sides alongside the clock (#256)") {
    const ScratchDir dir("fcg-board-limits");
    setVar("FCG_MOCK_LOG", (dir / "engine.log").string().c_str());
    BoardMatchSetup setup;
    setup.first       = "Depth";
    setup.second      = "Nodes";
    setup.first_clock = setup.second_clock = {60, 0};
    setup.depth[0]                         = 6;
    setup.nodes[1]                         = 3000;
    setup.fen                              = std::string(chess::constants::STARTPOS);
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(engine("Depth"), engine("Nodes"), setup, dir / "games.pgn", error));
    waitFor(match, [](const auto& s) { return s.current.moves.size() >= 2; });
    match.stop();
    setVar("FCG_MOCK_LOG", nullptr);
    const auto goes = linesStarting(logLines(dir / "engine.log"), "go");
    REQUIRE(goes.size() >= 2);
    CHECK(goes[0].starts_with("go wtime "));
    CHECK(goes[0].ends_with(" depth 6"));
    CHECK(goes[1].starts_with("go wtime "));
    CHECK(goes[1].ends_with(" nodes 3000"));
}

TEST_CASE("board game: periods, the engine told the moves to go, the next period's time after the control") {
    const ScratchDir dir("fcg-board-game-periods");
    setVar("FCG_MOCK_LOG", (dir / "engine.log").string().c_str());
    // Two moves in 10 s, then 20 s and 1 s a move.
    GameClock clock{10, 0};
    clock.moves = 2;
    clock.more  = {{0, 20, 1}};
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = clock;
    setup.second_clock = clock;
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
    const auto your_turn = [](std::size_t moves) {
        return [moves](const BoardMatch::State& s) {
            return s.current.moves.size() == moves && s.thinking == chess::Color::WHITE;
        };
    };
    auto state = waitFor(match, your_turn(0));
    CHECK(state.controls[0] == clock);
    for (std::size_t ply = 0; ply < 6; ply += 2) {
        state = waitFor(match, your_turn(ply));
        REQUIRE(state.current.moves.size() == ply);
        match.play(anyMove(state, setup.fen));
    }
    state = waitFor(match, your_turn(6));
    // Each move's clock after it, written with it ([%clk]) for periods.
    REQUIRE(state.current.moves.size() == 6);
    REQUIRE(state.current.moves[0].clock_ms.has_value());
    REQUIRE(state.current.moves[2].clock_ms.has_value());
    CHECK(*state.current.moves[0].clock_ms <= 10000);
    CHECK(*state.current.moves[2].clock_ms > 20000);
    // The user's second move made the control: 20 s came on what was left.
    CHECK(state.clock_ms[0] > 20000);
    CHECK(state.clock_ms[0] <= 30000 + 1000);
    CHECK(state.clock_ms[1] > 20000);
    match.stop();
    setVar("FCG_MOCK_LOG", nullptr);
    const auto goes = linesStarting(logLines(dir / "engine.log"), "go");
    REQUIRE(goes.size() >= 3);
    CHECK(valueAfter(goes[0], "movestogo") == 2);
    CHECK(valueAfter(goes[1], "movestogo") == 1);
    CHECK(valueAfter(goes[2], "movestogo") == -1);  // the rest of the game
    CHECK(valueAfter(goes[2], "binc") == 1000);
    CHECK(valueAfter(goes[2], "btime") > 20000);
    state = waitEnd(match);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].header("TimeControl") == "2/10:20+1");
    fs::remove_all(dir);
}

TEST_CASE("board game: a fixed time a move, the engine told movetime, the user without a clock or with it") {
    const ScratchDir dir("fcg-board-game-fixed");
    setVar("FCG_MOCK_LOG", (dir / "engine.log").string().c_str());
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = noClock();
    setup.second_clock = fixedClock(0.5);
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    std::string error;
    {
        BoardMatch match;
        REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
        auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
        CHECK_FALSE(state.timed(0));
        CHECK(state.timed(1));
        // Without a clock, the user takes their time: nothing is lost.
        std::this_thread::sleep_for(800ms);
        match.play("e2e4");
        state = waitFor(match,
                        [](const auto& s) { return s.current.moves.size() == 2 && s.thinking == chess::Color::WHITE; });
        REQUIRE(state.current.moves.size() == 2);
        CHECK(state.clock_ms[1] == 500);  // its time again for its next move
        match.stop();
        state = waitEnd(match);
        REQUIRE(state.finished.size() == 1);
        CHECK(state.finished[0].header("WhiteTimeControl") == "-");
        CHECK(state.finished[0].header("BlackTimeControl") == "1/0.5");
    }
    setVar("FCG_MOCK_LOG", nullptr);
    const auto goes = linesStarting(logLines(dir / "engine.log"), "go");
    REQUIRE(!goes.empty());
    CHECK(goes[0] == "go movetime 500");
    // The user with that time too: past it, lost on time.
    setup.first_clock = fixedClock(0.3);
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
    const auto state = waitEnd(match, 20s);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].result == "0-1");
    CHECK(state.finished[0].final_comment.find("on time") != std::string::npos);
    CHECK(state.finished[0].header("WhiteTimeControl") == "1/0.3");
    fs::remove_all(dir);
}

TEST_CASE("board game: the pause stops both clocks and the engine's search, searched again after; its count kept") {
    const ScratchDir dir("fcg-board-game-pause");
    const auto log = dir / "engine.log";
    setVar("FCG_MOCK_LOG", log.string().c_str());
    setVar("FCG_MOCK_CUT", "1");
    setVar("FCG_MOCK_MOVE_MS", "4000");  // a long search, which a stop cuts
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    match.play("e2e4");
    state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::BLACK; });
    REQUIRE(state.thinking == chess::Color::BLACK);
    CHECK(fcg::test::waitUntil([&] { return countStarting(logLines(log), "go wtime") == 1; }));
    std::this_thread::sleep_for(300ms);

    // Paused while it searches: its search stopped, both clocks stopped.
    match.pause(true);
    CHECK(match.pauseAsked());
    state = waitFor(match, [](const auto& s) { return s.paused; });
    REQUIRE(state.paused);
    CHECK(state.pauses == 1);
    CHECK(state.thinking == chess::Color::BLACK);
    CHECK(fcg::test::waitUntil([&] { return cameAfter(logLines(log), "go wtime", 0, "stop"); }));
    const auto frozen = state.clockNow(1, std::chrono::steady_clock::now());
    CHECK(frozen < 60000);
    CHECK(frozen > 55000);
    CHECK(state.clockNow(1, std::chrono::steady_clock::now() + 5s) == frozen);
    CHECK(state.clockNow(0, std::chrono::steady_clock::now() + 5s) == state.clock_ms[0]);
    // Nothing is played meanwhile.
    std::this_thread::sleep_for(300ms);
    state = waitFor(match, [](const auto&) { return true; });
    CHECK(state.current.moves.size() == 1);
    CHECK(countStarting(logLines(log), "go wtime") == 1);

    // Resumed: it searches the same position again, its clock as the pause found it.
    match.pause(false);
    state = waitFor(match, [](const auto& s) { return !s.paused; });
    CHECK_FALSE(state.paused);
    CHECK(fcg::test::waitUntil([&] { return countStarting(logLines(log), "go wtime") == 2; }));
    const auto goes = linesStarting(logLines(log), "go wtime");
    REQUIRE(goes.size() == 2);
    CHECK(valueAfter(goes[1], "btime") < 60000);
    CHECK(valueAfter(goes[1], "btime") >= frozen - 50);
    const auto positions = linesStarting(logLines(log), "position");
    REQUIRE(positions.size() >= 2);
    CHECK(positions[positions.size() - 1] == positions[positions.size() - 2]);
    match.moveNow();  // not to wait for it
    state =
        waitFor(match, [](const auto& s) { return s.current.moves.size() == 2 && s.thinking == chess::Color::WHITE; });
    REQUIRE(state.current.moves.size() == 2);
    // Its move's time: before the pause and after it, not the pause.
    CHECK(state.current.moves[1].time_ms >= 300);
    CHECK(state.current.moves[1].time_ms < 2000);

    // Paused at the user's turn: their clock stopped, their move not taken meanwhile.
    std::this_thread::sleep_for(100ms);
    match.pause(true);
    state = waitFor(match, [](const auto& s) { return s.paused; });
    REQUIRE(state.paused);
    CHECK(state.pauses == 2);
    const auto mine = state.clockNow(0, std::chrono::steady_clock::now());
    CHECK(state.clockNow(0, std::chrono::steady_clock::now() + 5s) == mine);
    match.play(anyMove(state, setup.fen));
    std::this_thread::sleep_for(200ms);
    state = waitFor(match, [](const auto&) { return true; });
    CHECK(state.current.moves.size() == 2);
    match.pause(false);
    state = waitFor(match, [](const auto& s) { return !s.paused && s.thinking == chess::Color::WHITE; });
    match.stop();
    setVar("FCG_MOCK_MOVE_MS", nullptr);
    setVar("FCG_MOCK_CUT", nullptr);
    setVar("FCG_MOCK_LOG", nullptr);
    state = waitEnd(match);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].header("Pauses") == "2");
    fs::remove_all(dir);
}

TEST_CASE("board game: Move now stops a long search, its move played, its time charged") {
    const ScratchDir dir("fcg-board-game-move-now");
    setVar("FCG_MOCK_CUT", "1");
    setVar("FCG_MOCK_MOVE_MS", "30000");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    match.moveNow();  // at the user's turn: nothing
    match.play("e2e4");
    state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::BLACK; });
    REQUIRE(state.thinking == chess::Color::BLACK);
    std::this_thread::sleep_for(500ms);
    const auto asked = std::chrono::steady_clock::now();
    match.moveNow();
    state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 2; }, 10s);
    REQUIRE(state.current.moves.size() == 2);
    CHECK(std::chrono::steady_clock::now() - asked < 5s);
    CHECK(state.current.moves[1].time_ms >= 500);
    CHECK(state.clock_ms[1] <= 60000 - 500);  // its time not given back
    match.stop();
    setVar("FCG_MOCK_MOVE_MS", nullptr);
    setVar("FCG_MOCK_CUT", nullptr);
    fs::remove_all(dir);
}

TEST_CASE("board game: a bestmove later than the takeback wait cannot answer the next search (#260)") {
    const std::atomic<bool> stop{false};
    bool interrupt = false;
    EnginePlayer player(engine("Slow"), stop, [&] { return interrupt; });
    // This mover finishes its search before reading stop. Interrupt as soon as it reports its PV.
    setVar("FCG_MOCK_MOVE_MS", "2300");
    std::string error;
    const bool started = player.start(false, error);
    setVar("FCG_MOCK_MOVE_MS", nullptr);
    REQUIRE_MESSAGE(started, error);
    REQUIRE(player.newGame());
    const auto cancelled = player.go("position startpos moves e2e4", "go wtime 60000 btime 60000", 6s,
                                     [&](const std::string&) { interrupt = true; });
    REQUIRE(interrupt);
    CHECK_FALSE(cancelled);
    interrupt       = false;
    const auto next = player.go("position startpos", "go wtime 60000 btime 60000", 6s, [](const std::string&) {});
    REQUIRE(next);
    REQUIRE(next->size() >= 4);
    // White to move again. A late move of Black would start on rank seven or eight.
    CHECK((next->at(1) == '1' || next->at(1) == '2'));
}

TEST_CASE("board game: an engine deaf to stop after a takeback is started again, the game goes on (#261)") {
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Deaf";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    std::string error;
    setVar("FCG_MOCK_MOVE_MS", "600000");  // reads nothing while it "thinks"
    BoardMatch match;
    const bool started = match.start(you, engine("Deaf"), setup, {}, error);
    // Its process has started, with that time, once the first move is awaited; the next one will answer at once.
    auto state = waitFor(match, [](const BoardMatch::State& s) { return s.thinking == chess::Color::WHITE; });
    setVar("FCG_MOCK_MOVE_MS", nullptr);
    REQUIRE_MESSAGE(started, error);
    REQUIRE(state.thinking == chess::Color::WHITE);
    match.play("e2e4");
    state = waitFor(match, [](const BoardMatch::State& s) { return s.thinking == chess::Color::BLACK; });
    REQUIRE(state.thinking == chess::Color::BLACK);
    match.takeBack();
    state = waitFor(match,
                    [](const BoardMatch::State& s) { return s.takebacks == 1 && s.thinking == chess::Color::WHITE; });
    REQUIRE(state.takebacks == 1);
    match.play("d2d4");
    state = waitFor(match, [](const BoardMatch::State& s) {
        return !s.finished.empty() || (s.current.moves.size() == 2 && s.thinking == chess::Color::WHITE);
    });
    CHECK(state.finished.empty());
    REQUIRE(state.current.moves.size() == 2);
    CHECK(state.current.moves[0].san == "d4");
    // The wait and the new start are not taken from its clock.
    CHECK(state.current.moves[1].time_ms < 2000);
    match.stop();
}

TEST_CASE("board game: pondering, go ponder on the reply it expects, ponderhit when it comes, stop otherwise") {
    const ScratchDir dir("fcg-board-game-ponder");
    const auto log = dir / "engine.log";
    setVar("FCG_MOCK_LOG", log.string().c_str());
    setVar("FCG_MOCK_PONDER", "1");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    setup.ponder       = true;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, engine("Bravo"), setup, {}, error));
    const auto your_turn = [](std::size_t moves) {
        return [moves](const BoardMatch::State& s) {
            return s.current.moves.size() == moves && s.thinking == chess::Color::WHITE;
        };
    };
    auto state = waitFor(match, your_turn(0));
    CHECK_FALSE(state.pondering);  // it has not moved yet
    match.play("e2e4");
    state = waitFor(match, your_turn(2));
    REQUIRE(state.current.moves.size() == 2);
    CHECK(state.pondering);
    CHECK(fcg::test::waitUntil([&] { return countStarting(logLines(log), "go ponder") == 1; }));
    auto lines = logLines(log);
    CHECK(countStarting(lines, "setoption name Ponder value true") == 1);
    // The reply it expects: the last move of the position it ponders on.
    const auto ponderingOn = [](const std::vector<std::string>& l) {
        std::string position;
        for (std::size_t i = 1; i < l.size(); ++i)
            if (l[i].rfind("go ponder", 0) == 0) position = l[i - 1];
        return position.substr(position.rfind(' ') + 1);
    };
    const auto expected = ponderingOn(lines);
    CHECK(linesStarting(lines, "go ponder")[0].find("wtime") != std::string::npos);
    // Nothing of it reaches what the window shows: no line, no score, nothing of the move it expects.
    CHECK(state.info.empty());
    CHECK_FALSE(state.current.moves[1].score.has_value());

    // The reply it expected: ponderhit, its search going on, no stop.
    match.play(expected);
    state = waitFor(match, your_turn(4));
    REQUIRE(state.current.moves.size() == 4);
    lines = logLines(log);
    CHECK(cameAfter(lines, "go ponder", 0, "ponderhit", "go"));
    CHECK_FALSE(cameAfter(lines, "go ponder", 0, "stop", "go"));
    CHECK(countStarting(lines, "go wtime") == 1);  // its first move only: the second came from its pondering
    CHECK(fcg::test::waitUntil([&] { return countStarting(logLines(log), "go ponder") == 2; }));

    // Another reply: its pondering stopped, a new search on the move played.
    const auto second = ponderingOn(logLines(log));
    chess::Board board;
    for (const auto& m : state.current.moves) board.makeMove<true>(m.move);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::string other;
    for (const auto& m : legal)
        if (chess::uci::moveToUci(m) != second) {
            other = chess::uci::moveToUci(m);
            break;
        }
    match.play(other);
    state = waitFor(match, your_turn(6));
    REQUIRE(state.current.moves.size() == 6);
    lines = logLines(log);
    CHECK(cameAfter(lines, "go ponder", 1, "stop", "go"));
    CHECK_FALSE(cameAfter(lines, "go ponder", 1, "ponderhit", "go"));
    CHECK(countStarting(lines, "go wtime") == 2);
    CHECK(state.info.empty());
    match.stop();
    setVar("FCG_MOCK_PONDER", nullptr);
    setVar("FCG_MOCK_LOG", nullptr);
    state = waitEnd(match);
    REQUIRE(state.finished.size() == 1);
    CHECK_FALSE(state.pondering);
    // The finished game: the engine's moves have their scores, as before.
    CHECK(state.finished[0].moves[1].score.has_value());
    fs::remove_all(dir);
}

TEST_CASE("board game: practical chances, the engine's lines, the user's replies to each, the rule's move") {
    // The mock engine searching as an analysis engine (MultiPV), its lines 3 centipawns apart: its first four moves
    // within 0.10 of its best, each of the user's replies 3 behind the one before, those 100 behind or more losing.
    const ScratchDir dir("fcg-board-game-chances");
    const auto log = dir / "engine.log";
    setVar("FCG_MOCK_LOG", log.string().c_str());
    setVar("FCG_MOCK_ANALYSIS", "1");
    setVar("FCG_MOCK_STEP", "3");
    // Black, the engine, to move in an open middlegame where White's replies are many.
    const std::string fen = "r2q1rk1/pp2bppp/2n1bn2/3p4/3P4/2NBBN2/PP2QPPP/R4RK1 b - - 0 10";
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = fen;
    setup.human        = 0;
    setup.chances.on   = true;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE_MESSAGE(match.start(you, engine("Bravo"), setup, {}, error), error);
    auto state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 1; });
    match.stop();
    state = waitEnd(match);
    setVar("FCG_MOCK_STEP", nullptr);
    setVar("FCG_MOCK_ANALYSIS", nullptr);
    setVar("FCG_MOCK_LOG", nullptr);
    REQUIRE(state.finished.size() == 1);
    REQUIRE(!state.finished[0].moves.empty());

    // The rule, from the mock's lines: its first ten moves (MultiPV 10) as it orders them, the user's replies to each.
    const chess::Board board(fen);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::vector<ChanceMove> moves;
    for (int i = 0; i < std::min<int>(10, legal.size()); ++i) {
        ChanceMove m;
        m.uci      = chess::uci::moveToUci(legal[i]);
        m.cp       = -3 * i;
        m.material = materialAfter(board, legal[i]);
        auto after = board;
        after.makeMove<true>(legal[i]);
        m.key = after.hash();
        chess::Movelist replies;
        chess::movegen::legalmoves(replies, after);
        for (int j = 0; j < replies.size(); ++j) m.replies.push_back({std::to_string(j), -3 * j, std::nullopt, -1.0f});
        moves.push_back(std::move(m));
    }
    auto choice = chanceCandidates(moves, positionKeys(board, {}));
    REQUIRE(choice.why == ChanceWhy::Chances);
    for (const auto i : choice.candidates) moves[i].weighed = true;
    chooseChance(moves, choice);
    const auto& played = state.finished[0].moves[0];
    CHECK(chess::uci::moveToUci(played.move) == moves[choice.index].uci);
    CHECK(played.score.has_value());  // the chosen line's score, with the finished game
    MESSAGE("candidates ", choice.candidates.size(), ", played ", moves[choice.index].uci, " (", choice.losing_replies,
            " losing replies of ", choice.replies, ")");

    // What the engine was told: its ten lines, each candidate's replies all searched, its MultiPV given back.
    const auto lines = logLines(log);
    CHECK(countStarting(lines, "setoption name MultiPV value 10") == 1);
    const auto goes = linesStarting(lines, "go");
    REQUIRE(goes.size() == choice.candidates.size() + 1);
    for (const auto& go : goes) CHECK(go.rfind("go movetime ", 0) == 0);
    // Its lines over a third of its time (a fortieth of a minute, nine tenths of it), the rest shared.
    CHECK(valueAfter(goes[0] + " ", "movetime") == 60000 / 40 * 9 / 10 * 35 / 100);
    const auto positions = linesStarting(lines, "position fen");
    REQUIRE(positions.size() == choice.candidates.size() + 1);
    for (std::size_t c = 0; c < choice.candidates.size(); ++c)
        CHECK(positions[c + 1] == "position fen " + fen + " moves " + moves[choice.candidates[c]].uci);
    const auto options = linesStarting(lines, "setoption name MultiPV");
    REQUIRE(!options.empty());
    CHECK(options.back() == "setoption name MultiPV value 1");
    CHECK(countStarting(lines, "go wtime") == 0);
    CHECK(countStarting(lines, "setoption name Ponder") == 0);
    fs::remove_all(dir);
}

TEST_CASE("board game: an engine playing for practical chances without MultiPV plays as any engine") {
    const ScratchDir dir("fcg-board-game-chances-plain");
    const auto log = dir / "engine.log";
    setVar("FCG_MOCK_LOG", log.string().c_str());
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = "r2q1rk1/pp2bppp/2n1bn2/3p4/3P4/2NBBN2/PP2QPPP/R4RK1 b - - 0 10";
    setup.human        = 0;
    setup.chances.on   = true;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE_MESSAGE(match.start(you, engine("Bravo"), setup, {}, error), error);
    auto state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 1; });
    match.stop();
    state = waitEnd(match);
    setVar("FCG_MOCK_LOG", nullptr);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].moves.size() == 1);
    const auto lines = logLines(log);
    CHECK(countStarting(lines, "setoption name MultiPV") == 0);
    REQUIRE(countStarting(lines, "go") == 1);
    CHECK(linesStarting(lines, "go").front() == "go wtime 60000 btime 60000 winc 0 binc 0");
    fs::remove_all(dir);
}

namespace {

// The mockup's position of #216 (a Lichess game of January 2013, CC0): White, the engine, to move at move 11.
const char* const TACTICS_FEN = "rnb2rk1/pp2b1pp/1q2p3/2ppPp2/3P4/2NB1NQ1/PPP2PPP/R3K2R w KQ - 2 11";

// The squares, side, castling and en passant of a FEN, as FCG_MOCK_LINES names a position.
std::string fenKey(const std::string& fen) {
    std::string out;
    int spaces = 0;
    for (const char c : fen) {
        if (c == ' ' && ++spaces == 4) break;
        out += c;
    }
    return out;
}

// A checker: the mock engine searching as an analysis engine.
EngineEntry checkerEngine() {
    auto e = engine("Checker");
    return e;
}

}  // namespace

TEST_CASE("board game: an engine leaving tactics, a chance of the kind chosen played, the user's reply judged") {
    // The mock engine's first look orders the legal moves as its move generator does, 15 centipawns apart: the first
    // seven within a pawn. After its second, the check finds a capture winning alone (medium); after its third, a quiet
    // move (hard). Hard asked: the third is played, and nothing the user sees says so.
    const ScratchDir dir("fcg-board-game-tactics");
    const chess::Board board(TACTICS_FEN);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    REQUIRE(legal.size() > 7);
    const auto after = [&](int i) {
        auto b = board;
        b.makeMove<true>(legal[i]);
        return b;
    };
    REQUIRE_FALSE(after(1).inCheck());
    REQUIRE_FALSE(after(2).inCheck());
    // After the second, a capture of Black's that takes nothing just taken.
    std::string capture;
    {
        const auto b = after(1);
        chess::Movelist replies;
        chess::movegen::legalmoves(replies, b);
        for (const auto m : replies)
            if (b.isCapture(m) && m.to() != legal[1].to()) {
                capture = chess::uci::moveToUci(m);
                break;
            }
    }
    REQUIRE(!capture.empty());
    const auto script = dir / "lines.txt";
    {
        std::ofstream out(script);
        out << fenKey(after(1).getFen()) << "|" << capture << " 400|b8d7 10\n";
        out << fenKey(after(2).getFen()) << "|a7a6 380|b8d7 20\n";
    }
    const auto log = dir / "engine.log";
    setVar("FCG_MOCK_LOG", log.string().c_str());
    setVar("FCG_MOCK_ANALYSIS", "1");
    setVar("FCG_MOCK_LINES", script.string().c_str());
    BoardMatchSetup setup;
    setup.first           = "Bravo";
    setup.second          = "You";
    setup.first_clock     = {60, 0};
    setup.second_clock    = {60, 0};
    setup.fen             = TACTICS_FEN;
    setup.human           = 1;
    setup.tactics.on      = true;
    setup.tactics.checker = checkerEngine();
    setup.tactics.kind    = TacticKind::Hard;
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE_MESSAGE(match.start(engine("Bravo"), you, setup, {}, error), error);
    const auto your_turn = [](std::size_t n) {
        return [n](const BoardMatch::State& s) {
            return s.current.moves.size() == n && s.thinking == chess::Color::BLACK;
        };
    };
    auto state = waitFor(match, your_turn(1));
    REQUIRE(state.current.moves.size() == 1);
    const auto left_move = chess::uci::moveToUci(legal[2]);
    CHECK(chess::uci::moveToUci(state.current.moves[0].move) == left_move);
    // Nothing shown: no score, no line, no info.
    CHECK_FALSE(state.current.moves[0].score);
    CHECK(state.info.empty());
    CHECK(state.tactics_error.empty());
    REQUIRE(state.tactics.size() == 1);
    CHECK(state.tactics[0].ply == 0);
    CHECK(state.tactics[0].move == left_move);
    CHECK(state.tactics[0].win == "a7a6");
    CHECK(state.tactics[0].kind == TacticKind::Hard);
    CHECK(state.tactics[0].best == 380);
    // The user misses it; the engine's next turn judges the reply, then plays as any engine (once a game).
    match.play("b8d7");
    state = waitFor(match, your_turn(3));
    REQUIRE(state.current.moves.size() == 3);
    REQUIRE(state.tactics.size() == 1);
    CHECK(state.tactics[0].reply_cp.has_value());
    match.stop();
    state = waitEnd(match);
    setVar("FCG_MOCK_LINES", nullptr);
    setVar("FCG_MOCK_ANALYSIS", nullptr);
    setVar("FCG_MOCK_LOG", nullptr);
    REQUIRE(state.finished.size() == 1);
    const auto& game = state.finished[0];
    // The finished game: the move left has the check's score, from the engine's side.
    REQUIRE(game.moves[0].score);
    CHECK(game.moves[0].score->value == -380);
    const auto outcomes = tacticOutcomes(game, false, state.tactics);
    REQUIRE(outcomes.size() == 1);
    CHECK_FALSE(outcomes[0].found);
    CHECK(outcomes[0].reply == "b8d7");

    // What the checker was told: one thread, its lines at depth 1 over every legal move, the checks at 100,000 nodes
    // with two lines (the position's evaluation, three candidates, then the reply judged), its own engine searching
    // only its second move.
    const auto lines = logLines(log);
    CHECK(countStarting(lines, "setoption name Threads value 1") >= 1);
    CHECK(countStarting(lines, "go depth 1") == 1);
    CHECK(countStarting(lines, fmt::format("setoption name MultiPV value {}", legal.size())) == 1);
    CHECK(countStarting(lines, "go nodes 100000") == 5);
    CHECK(countStarting(lines, "go wtime") == 1);
    fs::remove_all(dir);
}

TEST_CASE("board game: an engine leaving tactics whose checker cannot weigh moves plays as any, and says why") {
    const ScratchDir dir("fcg-board-game-tactics-plain");
    BoardMatchSetup setup;
    setup.first           = "Bravo";
    setup.second          = "You";
    setup.first_clock     = {60, 0};
    setup.second_clock    = {60, 0};
    setup.fen             = TACTICS_FEN;
    setup.human           = 1;
    setup.tactics.on      = true;
    setup.tactics.checker = checkerEngine();  // without FCG_MOCK_ANALYSIS: no MultiPV
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE_MESSAGE(match.start(engine("Bravo"), you, setup, {}, error), error);
    auto state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 1; });
    match.stop();
    state = waitEnd(match);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].moves.size() == 1);
    CHECK(state.tactics.empty());
    CHECK(state.tactics_error.find("MultiPV") != std::string::npos);
    fs::remove_all(dir);
}
