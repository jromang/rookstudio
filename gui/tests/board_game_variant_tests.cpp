// A variant's game in the game loop (#215, mockup M28, board "Variants", point 10): against the variant mock engine,
// each of Lichess's seven variants played to its own end (the third check, a king in the centre, racing kings' eighth
// rank, the horde destroyed, antichess's last piece, a king exploded, a crazyhouse mate by a drop), the engine told
// the variant, a flag fall drawn when the other side cannot win, the saved PGN read back the same, the user's game
// kept and resumed, an engine that does not play the variant refused; the analysis of a variant's position by the mock
// engine, its lines in SAN with drops; Chess960 from the Play page against the chess mock engine. With
// FCG_FAIRY_STOCKFISH naming a Fairy-Stockfish program, a short game of each variant against it through the loop.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

#include <study/pgn_reader.hpp>
#include <study/variant.hpp>

#include "analysis.hpp"
#include "board_game.hpp"
#include "board_page.hpp"
#include "board_text.hpp"
#include "board_variant.hpp"
#include "engine_play.hpp"
#include "mock_engines.hpp"
#include "play_rules.hpp"
#include "run.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;
using study::Variant;
using study::VariantBoard;

namespace {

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

EngineEntry variantEngine(const std::string& name) {
    EngineEntry e;
    e.name     = name;
    e.cmd      = fcg::test::variantMover();
    e.protocol = "uci";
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

std::string fileText(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// A game between two engines (the variant mock engine unless given) of `variant` from `fen`, to its end.
BoardMatch::State playOut(Variant variant, const std::string& fen, const fs::path& pgn, EngineEntry white = {},
                          EngineEntry black = {}) {
    BoardMatchSetup setup;
    setup.first        = white.name.empty() ? "Alpha" : white.name;
    setup.second       = black.name.empty() ? "Bravo" : black.name;
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.fen          = fen;
    setup.variant      = variant;
    if (white.name.empty()) white = variantEngine("Alpha");
    if (black.name.empty()) black = variantEngine("Bravo");
    BoardMatch match;
    std::string error;
    REQUIRE(match.start(white, black, setup, pgn, error));
    return waitEnd(match);
}

}  // namespace

TEST_CASE("variant game: each of Lichess's seven variants played to its own end against the variant engine") {
    const ScratchDir dir("fcg-variant-game");
    struct Case {
        Variant variant;
        const char* fen;
        const char* result;
        study::EndReason reason;
        const char* last;  // the last move's SAN, when it is known
    };
    const Case cases[] = {
        // White has given two checks: Bb5+ is the third.
        {Variant::ThreeCheck, "rnbqkbnr/ppp2ppp/3p4/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 3 +2+0", "1-0",
         study::EndReason::ThirdCheck, nullptr},
        // A king one step from the centre.
        {Variant::KingOfTheHill, "4k3/8/8/8/8/3K4/8/8 w - - 0 1", "1-0", study::EndReason::KingInCentre, nullptr},
        // White's king a step from the eighth rank, Black's far from it.
        {Variant::RacingKings, "8/6K1/8/8/8/8/k7/8 w - - 0 1", "1-0", study::EndReason::KingReachedGoal, nullptr},
        // The horde's last pawn, taken.
        {Variant::Horde, "r3k3/8/8/8/8/8/P7/8 b - - 0 1", "0-1", study::EndReason::HordeDestroyed, "Rxa2#"},
        // Antichess: Black must take White's last piece, and White, with nothing left, wins.
        {Variant::Antichess, "8/8/8/8/8/8/1p6/R7 b - - 0 1", "1-0", study::EndReason::NoPiecesLeft, nullptr},
        // Atomic: the queen takes beside the king, which explodes.
        {Variant::Atomic, "4k3/3p4/8/8/8/8/8/3QK3 w - - 0 1", "1-0", study::EndReason::KingExploded, "Qxd7#"},
        // Crazyhouse: a queen of the reserve dropped on the back rank mates.
        {Variant::Crazyhouse, "7k/6pp/8/8/8/8/8/K7[Q] w - - 0 1", "1-0", study::EndReason::Checkmate, nullptr},
    };
    for (const auto& c : cases) {
        CAPTURE(study::variantName(c.variant));
        const auto pgn   = dir / (std::string(study::uciVariantName(c.variant)) + ".pgn");
        const auto state = playOut(c.variant, c.fen, pgn);
        CHECK(state.error.empty());
        REQUIRE(state.finished.size() == 1);
        const auto& game = state.finished.front();
        CHECK(game.result == c.result);
        CHECK(game.final_comment == endReasonWords(c.reason));
        CHECK(game.header("Termination") == endReasonWords(c.reason));
        CHECK(game.header("Variant") == study::variantName(c.variant));
        REQUIRE(game.moves.size() == 1);
        if (c.last) CHECK(game.moves.back().san == c.last);
        // Its end by its rules, as the Board says it.
        CHECK(lineEnd(game, c.variant).reason == c.reason);
        if (c.variant == Variant::Crazyhouse) CHECK(study::isDrop(game.moves.back().move));
        // The saved game read back by its rules: the same moves, its Variant tag, its start.
        const auto read = study::readPgnGame(fileText(pgn), true);
        REQUIRE(read.tree);
        CHECK(read.variant == c.variant);
        REQUIRE(read.tree->main.moves.size() == game.moves.size());
        CHECK(read.tree->main.moves.back().move == game.moves.back().move);
        CHECK(read.tree->main.result == game.result);
        CHECK(VariantBoard::fromFen(read.tree->main.start_fen, c.variant) == VariantBoard::fromFen(c.fen, c.variant));
    }
}

TEST_CASE("variant game: from the variant's start to its end, every move legal, the engine told the variant") {
    const ScratchDir dir("fcg-variant-start");
    // Crazyhouse from its start: the mock plays a winning move when it has one, else one drawn by the position.
    const auto state =
        playOut(Variant::Crazyhouse, std::string(study::variantStartFen(Variant::Crazyhouse)), dir / "zh.pgn");
    REQUIRE(state.finished.size() == 1);
    const auto& game = state.finished.front();
    CAPTURE(game.final_comment);
    CHECK((game.result == "1-0" || game.result == "0-1" || game.result == "1/2-1/2"));
    auto board = VariantBoard(Variant::Crazyhouse);
    for (const auto& m : game.moves) {
        REQUIRE(board.isLegal(m.move));
        CHECK(m.san == study::variantSan(board, m.move));
        board.play(m.move);
    }
}

TEST_CASE("variant game: a flag fall is drawn when the other side cannot win; a win otherwise") {
    const ScratchDir dir("fcg-variant-flag");
    setVar("FCG_MOCK_MOVE_MS", "400");
    BoardMatchSetup setup;
    setup.first        = "Slow";
    setup.second       = "Bravo";
    setup.first_clock  = {0.1, 0};
    setup.second_clock = {60, 0};
    setup.variant      = Variant::ThreeCheck;
    // Three-check: Black's lone king gives no check, it cannot win.
    setup.fen = "4k3/8/8/8/8/8/8/3QK3 w - - 0 1 +0+0";
    std::string error;
    {
        BoardMatch match;
        REQUIRE(match.start(variantEngine("Slow"), variantEngine("Bravo"), setup, dir / "drawn.pgn", error));
        const auto state = waitEnd(match);
        REQUIRE(state.finished.size() == 1);
        CHECK(state.finished[0].result == "1/2-1/2");
        CHECK(state.finished[0].final_comment.find("cannot win") != std::string::npos);
    }
    // Black with a rook could give checks: it wins on time.
    setup.fen = "r3k3/8/8/8/8/8/8/3QK3 w - - 0 1 +0+0";
    {
        BoardMatch match;
        REQUIRE(match.start(variantEngine("Slow"), variantEngine("Bravo"), setup, dir / "won.pgn", error));
        const auto state = waitEnd(match);
        REQUIRE(state.finished.size() == 1);
        CHECK(state.finished[0].result == "0-1");
        CHECK(state.finished[0].final_comment.find("on time") != std::string::npos);
    }
    setVar("FCG_MOCK_MOVE_MS", nullptr);
}

TEST_CASE("variant game: an engine whose UCI_Variant does not offer the variant is refused, and said") {
    const ScratchDir dir("fcg-variant-refused");
    setVar("FCG_MOCK_VARIANTS", "chess,3check");
    BoardMatchSetup setup;
    setup.first        = "Alpha";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.variant      = Variant::Atomic;
    setup.fen          = std::string(study::variantStartFen(Variant::Atomic));
    BoardMatch match;
    std::string error;
    REQUIRE(match.start(variantEngine("Alpha"), variantEngine("Bravo"), setup, {}, error));
    const auto state = waitEnd(match);
    setVar("FCG_MOCK_VARIANTS", nullptr);
    CHECK(state.finished.empty());
    CHECK(state.error.find("Alpha does not play atomic") != std::string::npos);
    // The library's view of it: greyed with the same reason, and three-check offered.
    EngineEntry e = variantEngine("Alpha");
    e.uci_options = {{"UCI_Variant", "combo", "chess", "", "", {"chess", "3check"}}};
    CHECK(enginePlays(e, Variant::ThreeCheck));
    CHECK_FALSE(enginePlays(e, Variant::Atomic));
    CHECK(enginePlaysText(e, Variant::Atomic).find("does not play atomic") != std::string::npos);
}

TEST_CASE(
    "variant game: the user's crazyhouse game, a drop played, kept, read back by an older program as none, "
    "resumed") {
    const ScratchDir dir("fcg-variant-kept");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.human        = 0;
    setup.variant      = Variant::Crazyhouse;
    setup.fen          = "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R[Pp] w KQkq - 2 3";
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, variantEngine("Bravo"), setup, {}, error));
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    match.play("P@d4");  // a drop, as the Board sends it
    state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 2; });
    REQUIRE(state.current.moves.size() == 2);
    CHECK(state.current.moves[0].san == "P@d4");
    CHECK(study::isDrop(state.current.moves[0].move));
    match.stop();

    // Kept as play/current.json keeps it: its moves and start apart, none where an older program reads.
    KeptGame kept;
    kept.engine    = "Bravo";
    kept.variant   = Variant::Crazyhouse;
    kept.start_fen = setup.fen;
    auto board     = VariantBoard::fromFen(setup.fen, Variant::Crazyhouse);
    REQUIRE(board);
    for (const auto& m : state.current.moves) {
        kept.moves.push_back(study::variantUci(*board, m.move));
        kept.times.push_back(m.time_ms);
        board->play(m.move);
    }
    kept.clocks_before.assign(kept.moves.size(), {60000, 60000});
    kept.clock_ms = {55000, 58000};
    kept.clocks   = {GameClock{60, 0}, GameClock{60, 0}};
    REQUIRE(writeKeptGame(dir.path(), kept));
    const auto json = nlohmann::json::parse(fileText(dir / "current.json"));
    CHECK(json.at("start_fen").get<std::string>().empty());  // an older program reads no game, and leaves it
    CHECK(json.at("moves").empty());
    CHECK(json.at("variant") == "Crazyhouse");
    const auto back = readKeptGame(dir.path());
    REQUIRE(back);
    CHECK(back->variant == Variant::Crazyhouse);
    CHECK(back->moves == kept.moves);
    CHECK(back->start_fen == setup.fen);
    const auto replay = keptReplay(*back);
    REQUIRE(replay);
    REQUIRE(replay->moves.size() == 2);
    CHECK(replay->moves[0].move == state.current.moves[0].move);

    // Resumed: the game goes on from there, the user's next move taken.
    setup.resume               = *replay;
    setup.resume_clock_ms      = back->clock_ms;
    setup.resume_clocks_before = back->clocks_before;
    BoardMatch again;
    REQUIRE(again.start(you, variantEngine("Bravo"), setup, {}, error));
    state = waitFor(again, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    CHECK(state.current.moves.size() == 2);
    CHECK(state.clock_ms[0] == 55000);
    const auto at  = boardPosition(state.current, Variant::Crazyhouse, 2);
    const auto any = at.legalMoves();
    REQUIRE(!any.empty());
    again.play(study::variantUci(at, any.front()));
    state = waitFor(again, [](const auto& s) { return s.current.moves.size() == 4; });
    CHECK(state.current.moves.size() == 4);
    again.stop();
}

TEST_CASE("variant game: the user's move taken back, the variant's board as it was; another move played") {
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = {60, 0};
    setup.second_clock = {60, 0};
    setup.human        = 0;
    setup.variant      = Variant::Crazyhouse;
    setup.fen          = std::string(study::variantStartFen(Variant::Crazyhouse));
    EngineEntry you;
    you.name = "You";
    std::string error;
    BoardMatch match;
    REQUIRE(match.start(you, variantEngine("Bravo"), setup, {}, error));
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    match.play("e2e4");
    state =
        waitFor(match, [](const auto& s) { return s.current.moves.size() == 2 && s.thinking == chess::Color::WHITE; });
    REQUIRE(state.current.moves.size() == 2);
    match.takeBack();
    state = waitFor(match, [](const auto& s) { return s.takebacks == 1 && s.thinking == chess::Color::WHITE; });
    CHECK(state.current.moves.empty());
    CHECK(state.takebacks == 1);
    // The board is the start again: a move of the start is taken, its reply given by the variant's rules.
    match.play("d2d4");
    state = waitFor(match, [](const auto& s) { return s.current.moves.size() == 2; });
    REQUIRE(state.current.moves.size() == 2);
    CHECK(state.current.moves[0].san == "d4");
    CHECK(boardPosition(state.current, Variant::Crazyhouse, 0).isLegal(state.current.moves[0].move));
    CHECK(boardPosition(state.current, Variant::Crazyhouse, 1).isLegal(state.current.moves[1].move));
    match.stop();
}

TEST_CASE("variant game: the analysis of a crazyhouse position by an engine that knows it, its lines in SAN") {
    Analyser a;
    AnalysisSettings settings;
    settings.engine  = "Variant mover";
    settings.multipv = 3;
    a.start(variantEngine("Variant mover"), settings);
    // The crazyhouse mate by a drop: its best line is the drop.
    const auto board = *VariantBoard::fromFen("7k/6pp/8/8/8/8/8/K7[Q] w - - 0 1", Variant::Crazyhouse);
    AnalysisPosition position;
    position.fen     = board.fen(study::FenForm::Standard);
    position.variant = "crazyhouse";
    a.analyse(position);
    REQUIRE(fcg::test::waitUntil(
        [&] {
            a.poll();
            return a.position() == position && a.lines().size() == 3;
        },
        10s));
    const auto& best = a.lines().front();
    REQUIRE(!best.pv.empty());
    CHECK(best.score->type == fastchess::ScoreType::MATE);
    const auto san = variantLineSan(board, best.pv, 8);
    REQUIRE(!san.empty());
    CHECK(san.front().rfind("Q@", 0) == 0);
    CHECK(san.front().back() == '#');
    // Every line read by the variant's rules; a line from another variant's position is not.
    for (const auto& line : a.lines()) CHECK(variantLineSan(board, line.pv, 8).size() == line.pv.size());
    CHECK(variantLineSan(VariantBoard(Variant::Standard), {"Q@e8"}, 8).empty());

    // A three-check position in the standard's form, its checks counted.
    const auto three = *VariantBoard::fromFen("rnbqkbnr/ppp2ppp/3p4/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 3 +2+0",
                                              Variant::ThreeCheck);
    position.fen     = three.fen(study::FenForm::Standard);
    position.variant = "3check";
    a.analyse(position);
    REQUIRE(fcg::test::waitUntil(
        [&] {
            a.poll();
            return a.position() == position && !a.lines().empty();
        },
        10s));
    CHECK(variantLineSan(three, a.lines().front().pv, 1) == std::vector<std::string>{"Bb5#"});
    a.stop();
}

TEST_CASE("variant game: Chess960 from the Play page against the chess mock engine") {
    const ScratchDir dir("fcg-variant-960");
    PlaySettings s;
    s.rules           = Variant::Chess960;
    s.chess960_number = 0;
    const auto fen    = rulesStartFen(s.rules, s.chess960_number);
    CHECK(fen == chess960Fen(0));
    BoardMatchSetup setup;
    setup.first        = "Alpha";
    setup.second       = "Bravo";
    setup.first_clock  = {10, 0.1};
    setup.second_clock = {10, 0.1};
    setup.fen          = fen;
    setup.chess960     = true;
    setVar("FCG_MOCK_CHESS960", "1");
    EngineEntry e;
    e.cmd      = fcg::test::randomMover();
    e.protocol = "uci";
    e.name     = "Alpha";
    auto f     = e;
    f.name     = "Bravo";
    BoardMatch match;
    std::string error;
    REQUIRE(match.start(e, f, setup, dir / "960.pgn", error));
    const auto state = waitEnd(match);
    setVar("FCG_MOCK_CHESS960", nullptr);
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].start_fen == fen);
    CHECK(state.finished[0].header("Variant").empty());  // the tag is the PGN writer's: Chess960
    CHECK(fileText(dir / "960.pgn").find("[Variant \"Chess960\"]") != std::string::npos);
}

TEST_CASE("variant game: a short game of each variant against Fairy-Stockfish, when FCG_FAIRY_STOCKFISH names it") {
    const char* program = std::getenv("FCG_FAIRY_STOCKFISH");
    if (!program || !*program) return;  // a downloaded engine: by hand only
    const ScratchDir dir("fcg-variant-fsf");
    EngineEntry fsf;
    fsf.name     = "Fairy-Stockfish";
    fsf.cmd      = program;
    fsf.protocol = "uci";
    for (const auto variant : {Variant::ThreeCheck, Variant::KingOfTheHill, Variant::RacingKings, Variant::Horde,
                               Variant::Antichess, Variant::Atomic, Variant::Crazyhouse}) {
        CAPTURE(study::variantName(variant));
        // Fairy-Stockfish at 1 s a move against the variant mock engine, from the variant's start.
        BoardMatchSetup setup;
        setup.first        = "Fairy-Stockfish";
        setup.second       = "Mover";
        setup.first_clock  = fixedClock(1);
        setup.second_clock = {300, 0};
        setup.variant      = variant;
        setup.fen          = std::string(study::variantStartFen(variant));
        BoardMatch match;
        std::string error;
        REQUIRE(match.start(fsf, variantEngine("Mover"), setup, dir / "fsf.pgn", error));
        const auto state = waitEnd(match, 600s);
        CHECK(state.error.empty());
        REQUIRE(state.finished.size() == 1);
        const auto& game = state.finished.front();
        MESSAGE(study::variantName(variant), ": ", game.result, " in ", game.moves.size(), " plies, ",
                game.final_comment);
        CHECK(game.final_comment.find("illegal") == std::string::npos);
        CHECK(lineEnd(game, variant).over());
    }
    const auto text = fileText(dir / "fsf.pgn");
    MESSAGE(text);
}
