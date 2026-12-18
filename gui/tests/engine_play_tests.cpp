// Playing against an engine (#83): the handicap given, the strength told to the engine, the openings picked, the
// draw it takes, the games played and their tally, a game kept and read back, the Play page's choice kept; its time
// controls (#218): the chips and their words, the line under the board, the clocks of a fixed time a move, a play.json
// and a game kept before them read the same, a game kept paused, P beginning no typed move.

#include <doctest/doctest.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>

#include <tour/pgn_book.hpp>
#include <tour/polyglot.hpp>

#include "engine_play.hpp"
#include "i18n.hpp"
#include "piece_letters.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using fcg::test::ScratchDir;

namespace {

EngineEntry withOptions(std::vector<UciOptionInfo> options) {
    EngineEntry e;
    e.name        = "Engine";
    e.uci_options = std::move(options);
    return e;
}

chess::Move uciMove(const std::string& fen, const std::string& uci) {
    chess::Board board(fen);
    return chess::uci::uciToMove(board, uci);
}

}  // namespace

TEST_CASE("play: the man the engine gives, from its side") {
    const std::string start(chess::constants::STARTPOS);
    using H = Handicap;
    CHECK(handicapFen(start, H::Pawn, chess::Color::BLACK) ==
          "rnbqkbnr/ppppp1pp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    CHECK(handicapFen(start, H::Pawn, chess::Color::WHITE) ==
          "rnbqkbnr/pppppppp/8/8/8/8/PPPPP1PP/RNBQKBNR w KQkq - 0 1");
    CHECK(handicapFen(start, H::Knight, chess::Color::WHITE) ==
          "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/R1BQKBNR w KQkq - 0 1");
    // The a-rook gone, castling on its side with it.
    CHECK(handicapFen(start, H::Rook, chess::Color::BLACK) ==
          "1nbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQk - 0 1");
    CHECK(handicapFen(start, H::Rook, chess::Color::WHITE) ==
          "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/1NBQKBNR w Kkq - 0 1");
    CHECK(handicapFen(start, H::Queen, chess::Color::BLACK) ==
          "rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // Every one of them makes a position that can be played.
    for (const auto h : {H::Pawn, H::Knight, H::Rook, H::Queen}) {
        for (const auto side : {chess::Color::WHITE, chess::Color::BLACK}) {
            const auto fen = handicapFen(start, h, side);
            REQUIRE(fen);
            chess::Board board;
            CHECK(board.setFen(*fen));
            chess::Movelist moves;
            chess::movegen::legalmoves(moves, board);
            CHECK(moves.size() > 0);
        }
    }
    // The queen elsewhere: the only one it has; two queens, or none: nothing to give.
    const std::string moved = "rnb1kbnr/pppp1ppp/8/4p3/4P2q/8/PPPP1PPP/RNBQKBNR w KQkq - 2 3";
    CHECK(handicapFen(moved, H::Queen, chess::Color::BLACK) ==
          "rnb1kbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 2 3");
    CHECK(handicapTag(moved, H::Queen, chess::Color::BLACK) == "queen h4");
    CHECK_FALSE(handicapFen("4k3/8/8/8/8/8/8/4K3 w - - 0 1", H::Queen, chess::Color::WHITE));
    CHECK_FALSE(handicapFen("4k3/8/8/8/8/8/8/QQ2K3 w - - 0 1", H::Queen, chess::Color::WHITE));
    // A man not where it starts, nothing to give, Chess960, a FEN that is none.
    CHECK_FALSE(
        handicapFen("rnbqkbnr/pppppppp/8/8/8/5P2/PPPPP1PP/RNBQKBNR b KQkq - 0 1", H::Pawn, chess::Color::WHITE));
    CHECK_FALSE(handicapFen(start, H::None, chess::Color::WHITE));
    CHECK_FALSE(handicapFen(start, H::Knight, chess::Color::WHITE, true));
    CHECK_FALSE(handicapFen("not a fen", H::Knight, chess::Color::WHITE));
    // A FEN of four fields gets its move counters.
    CHECK(handicapFen("4k3/8/8/8/8/8/8/1N2K3 w - -", H::Knight, chess::Color::WHITE) ==
          "4k3/8/8/8/8/8/8/4K3 w - - 0 1");
    CHECK(handicapTag(start, H::Pawn, chess::Color::BLACK) == "pawn f7");
    CHECK(handicapTag(start, H::Rook, chess::Color::WHITE) == "rook a1");
    CHECK(handicapTag(start, H::None, chess::Color::WHITE).empty());
}

TEST_CASE("play: the strength told to the engine") {
    const auto elo = withOptions(
        {{"UCI_LimitStrength", "check", "false", "", "", {}}, {"UCI_Elo", "spin", "2640", "580", "2640", {}}});
    const auto plain = withOptions({{"Hash", "spin", "16", "1", "1024", {}}});
    REQUIRE(eloRange(elo));
    CHECK(eloRange(elo)->min == 580);
    CHECK(eloRange(elo)->max == 2640);
    CHECK_FALSE(eloRange(plain));
    CHECK_FALSE(eloRange(withOptions({{"UCI_Elo", "spin", "1500", "x", "y", {}}})));

    PlaySettings s;
    s.elo   = 1800;
    s.nodes = 3000;
    CHECK(strengthFor(s, elo) == Strength{1800, 0});
    CHECK(strengthFor(s, plain) == Strength{0, 3000});
    s.elo = 100;  // under its range
    CHECK(strengthFor(s, elo).elo == 580);
    s.full = true;
    CHECK(strengthFor(s, elo).full());
    CHECK(strengthFor(s, plain).full());
    CHECK(nodeSteps().front() == 1);
    CHECK(nodeSteps().back() == 1000000);

    // Its copy given the options of an Elo; at its full strength, whatever its card limits left aside.
    auto copy = elo;
    applyStrength(copy, {1500, 0});
    REQUIRE(copy.option("UCI_LimitStrength"));
    CHECK(*copy.option("UCI_LimitStrength") == "true");
    CHECK(*copy.option("UCI_Elo") == "1500");
    copy.setOption("UCI_LimitStrength", "true");
    applyStrength(copy, {});
    CHECK(*copy.option("UCI_LimitStrength") == "false");
    auto other = plain;
    applyStrength(other, {0, 1000});
    CHECK(other.options.empty());

    CHECK(strengthTag({1800, 0}) == "UCI_Elo 1800");
    CHECK(strengthTag({0, 1000}) == "nodes 1000");
    CHECK(strengthTag({}) == "full");
    i18n::setLanguage(i18n::Language::English);
    CHECK(strengthText({1800, 0}) == "Elo 1800");
    CHECK(strengthText({0, 1000}) == "1,000 nodes a move");
    CHECK(strengthText({0, 1}) == "1 node a move");
    CHECK(strengthText({}) == "full strength");
}

TEST_CASE("play: a native level is scoped to the selected option and the game copy (#256)") {
    auto e = withOptions({{"UCI_Elo", "spin", "2200", "800", "2700", {}},
                          {"UCI_LimitStrength", "check", "true", "", "", {}},
                          {"Skill Level", "spin", "20", "0", "20", {}},
                          {"Playing ability", "spin", "1", "-5", "5", {}},
                          {"Invalid", "spin", "1", "1", "2x", {}}});
    e.setOption("Skill Level", "12");
    e.setOption("UCI_LimitStrength", "true");
    PlaySettings s;
    CHECK(strengthMode(s, e) == StrengthMode::Elo);
    s.method = StrengthMode::Level;
    CHECK(strengthTag(strengthFor(s, e)) == "option Skill Level 12");
    s.level_engine      = e.name;
    s.level_option      = "Skill Level";
    s.level             = 0;
    const auto selected = strengthFor(s, e);
    CHECK_FALSE(selected.full());
    auto copy = e;
    applyStrength(copy, selected);
    CHECK(*copy.option("Skill Level") == "0");
    CHECK(*copy.option("UCI_LimitStrength") == "false");
    CHECK(*e.option("Skill Level") == "12");
    auto other = e;
    other.name = "Another";
    CHECK(strengthFor(s, other).level == 12);
    e.strength_option = "Playing ability";
    CHECK(strengthFor(s, e).level == 1);
    s.level_option = e.strength_option;
    s.level        = -10;
    CHECK(strengthFor(s, e).level == -5);
    e = nlohmann::json(e).get<EngineEntry>();
    CHECK(e.strength_option == "Playing ability");
    e.strength_option = "Invalid";
    CHECK_FALSE(strengthOption(e));
    CHECK(strengthMode(s, e) == StrengthMode::Elo);
    e.strength_option = "Removed";
    CHECK_FALSE(strengthOption(e));
    s.method = StrengthMode::Library;
    copy     = e;
    applyStrength(copy, strengthFor(s, e));
    CHECK(copy.options == e.options);
    CHECK(strengthTag(strengthFor(s, e)) == "library");
    s.full = true;
    CHECK(strengthFor(s, e).full());
}

TEST_CASE("play: WinBoard limits follow the probe and the external adapter's own options (#256)") {
    auto e     = withOptions({{"Strength (sop)", "spin", "100", "0", "100", {}}});
    e.cmd      = "Wb2Uci.exe";
    e.protocol = "uci";
    PlaySettings s;
    CHECK_FALSE(supportsNodes(e));
    CHECK_FALSE(supportsDepth(e));
    CHECK(strengthMode(s, e) == StrengthMode::Level);
    s.method = StrengthMode::Nodes;
    CHECK(strengthFor(s, e).nodes == 0);
    e.uci_options.clear();
    CHECK(strengthFor(s, e).library);
    e.protocol = "xboard";
    e.cmd      = "engine";
    CHECK(supportsDepth(e));
    CHECK_FALSE(supportsNodes(e));
    e.wb_nps = true;
    e        = nlohmann::json(e).get<EngineEntry>();
    CHECK(strengthFor(s, e).nodes == 1000);
    s.method = StrengthMode::Depth;
    CHECK(strengthTag(strengthFor(s, e)) == "depth 6");
    s.method  = StrengthMode::Time;
    s.move_ms = 500;
    s.clock   = {600, 5};
    CHECK(strengthTag(strengthFor(s, e)) == "movetime 500");
    CHECK(playClocks(s, true)[0].base_s == 600);
    CHECK(playClocks(s, true)[1].move_s == 0.5);
    CHECK(playClocks(s, false)[0].move_s == 0.5);
    s.full = true;
    CHECK(playClocks(s, true)[1].base_s == 600);
    s.full = false;
    s.way  = PlayWay::Human;
    CHECK(playClocks(s, true)[1].base_s == 600);
}

TEST_CASE("play: settings and a resumed game keep the selected method and value (#256)") {
    const ScratchDir dir("fcg-play-method");
    const auto e = withOptions({{"Strength", "spin", "100", "0", "100", {}}});
    KeptGame k;
    k.engine                = e.name;
    k.start_fen             = std::string(chess::constants::STARTPOS);
    k.settings.level_engine = e.name;
    k.settings.level_option = "Strength";
    k.settings.level        = 68;
    k.settings.move_ms      = 450;
    k.settings.depth        = 9;
    for (auto method :
         {StrengthMode::Time, StrengthMode::Level, StrengthMode::Depth, StrengthMode::Library, StrengthMode::Nodes}) {
        k.settings.method = method;
        k.strength        = strengthFor(k.settings, e);
        k.clocks          = playClocks(k.settings, true);
        REQUIRE(writePlaySettings(dir, k.settings));
        CHECK(strengthFor(readPlaySettings(dir), e) == k.strength);
        REQUIRE(writeKeptGame(dir, k));
        const auto read = readKeptGame(dir);
        REQUIRE(read);
        CHECK(read->strength == k.strength);
        CHECK(read->settings.method == method);
    }
}

TEST_CASE("play: the openings picked, at random or the most played, then the engine") {
    const std::string start(chess::constants::STARTPOS);
    const auto e4 = uciMove(start, "e2e4"), d4 = uciMove(start, "d2d4"), c4 = uciMove(start, "c2c4");
    std::mt19937 rng(83);
    // The most played, the main one first.
    CHECK(pickOpening({{e4, 10}, {d4, 30}, {c4, 2}}, false, 5, rng) == d4);
    CHECK(pickOpening({{e4, 10, true}, {d4, 30}}, false, 1, rng) == e4);
    // Nothing played often enough: the engine plays.
    CHECK_FALSE(pickOpening({{e4, 4}, {d4, 3}}, true, 5, rng));
    CHECK_FALSE(pickOpening({}, false, 1, rng));
    // Varying: each move played often enough, as often as it was played.
    std::map<uint16_t, int> picks;
    for (int i = 0; i < 4000; ++i) {
        const auto m = pickOpening({{e4, 30}, {d4, 10}, {c4, 2}}, true, 5, rng);
        REQUIRE(m);
        ++picks[m->move()];
    }
    CHECK(picks.count(c4.move()) == 0);
    CHECK(picks[e4.move()] > 2 * picks[d4.move()]);
    CHECK(picks[d4.move()] > 500);

    // A book: the source's moves that are legal, in UCI, castling as the board writes it.
    const std::string castle = "r3k2r/pppqbppp/2npbn2/4p3/4P3/2NPBN2/PPPQBPPP/R3K2R w KQkq - 6 8";
    OpeningBook book(
        [&](const chess::Board& board) {
            std::vector<OpeningChoice> out;
            if (board.getFen() == castle) {
                chess::Movelist moves;
                chess::movegen::legalmoves(moves, board);
                for (const auto m : moves)
                    if (m.typeOf() == chess::Move::CASTLING && m.to() > m.from()) out.push_back({m, 9});
                out.push_back({uciMove(start, "e2e4"), 50});  // not legal here: left out
            }
            return out;
        },
        false, 1, 7);
    CHECK(book.move(chess::Board(castle)) == "e1g1");
    CHECK_FALSE(book.move(chess::Board(start)));
    CHECK_FALSE(OpeningBook({}, true, 1, 1).move(chess::Board(start)));

    // The draw the engine takes.
    using S = fastchess::Score;
    using T = fastchess::ScoreType;
    CHECK_FALSE(engineAcceptsDraw(std::nullopt, 80));
    CHECK(engineAcceptsDraw(S{T::MATE, -3}, 10));
    CHECK_FALSE(engineAcceptsDraw(S{T::MATE, 3}, 80));
    CHECK(engineAcceptsDraw(S{T::CP, -200}, 4));
    CHECK_FALSE(engineAcceptsDraw(S{T::CP, 0}, 39));
    CHECK(engineAcceptsDraw(S{T::CP, 0}, 40));
    CHECK(engineAcceptsDraw(S{T::CP, 10}, 60));
    CHECK_FALSE(engineAcceptsDraw(S{T::CP, 40}, 60));
}

TEST_CASE("play: the games played, their tally, where they ended") {
    i18n::setLanguage(i18n::Language::English);
    const ScratchDir dir("fcg-play-games");
    CHECK(readPlayedGames(dir).empty());
    const auto game = [](const char* engine, const char* strength, bool white, const char* result, bool aids = false) {
        PlayedGame g;
        g.engine   = engine;
        g.strength = strength;
        g.white    = white;
        g.result   = result;
        g.aids     = aids;
        g.plies    = 60;
        g.at       = 1700000000;
        return g;
    };
    // A game with a losing move held by the warning (#209): apart, as games with aids.
    auto warned     = game("Gaia", "UCI_Elo 1500", true, "1-0");
    warned.warnings = 2;
    auto lost       = game("Gaia", "UCI_Elo 1500", true, "0-1");
    lost.final_fen = "8/5k2/8/3r4/8/2R5/5K2/8 w - - 0 50";
    lost.key       = "abc";
    for (const auto& g :
         {game("Gaia", "UCI_Elo 1500", true, "1-0"), game("Gaia", "UCI_Elo 1500", false, "1-0"),
          game("Gaia", "UCI_Elo 1500", false, "1/2-1/2"), lost, game("Gaia", "UCI_Elo 1500", true, "1-0", true),
          game("Gaia", "UCI_Elo 1500", true, "*"), game("Gaia", "UCI_Elo 1600", true, "1-0"),
          game("Other", "UCI_Elo 1500", true, "1-0"), warned})
        appendPlayedGame(dir, g);
    std::ofstream(dir / "games.jsonl", std::ios::app) << "a line damaged\n";
    const auto read = readPlayedGames(dir);
    REQUIRE(read.size() == 9);
    CHECK(read[8].warnings == 2);
    CHECK(read[3].final_fen == lost.final_fen);
    CHECK(read[3].key == "abc");
    CHECK(userScore(read[0]) == 1);
    CHECK(userScore(read[1]) == -1);
    CHECK(userScore(read[2]) == 0);
    CHECK_FALSE(userScore(read[5]));
    const auto t = playTally(read, "Gaia", "UCI_Elo 1500");
    CHECK(t.games == 4);
    CHECK(t.won == 1);
    CHECK(t.drawn == 1);
    CHECK(t.lost == 2);
    CHECK(t.with_aids == 1);
    CHECK(t.with_warnings == 1);
    REQUIRE(t.last_lost);
    CHECK(t.last_lost->key == "abc");
    CHECK(playTally(read, "Gaia", "nodes 1000").games == 0);

    CHECK(endingOf(std::string(chess::constants::STARTPOS), 10) == "the opening");
    CHECK(endingOf("r1bq1rk1/pp2bppp/2n1pn2/3p4/3P4/2NBPN2/PP3PPP/R1BQ1RK1 w - - 0 10", 40) == "the middlegame");
    CHECK(endingOf(lost.final_fen, 99) == "a rook endgame");
    CHECK(endingOf("8/5k2/8/3p4/8/2P5/5K2/8 w - - 0 50", 99) == "a pawn endgame");
    CHECK(endingOf("8/5k2/8/3q4/8/2Q5/5K2/8 w - - 0 50", 99) == "a queen endgame");
    CHECK(endingOf("8/5k2/2b5/8/8/2N5/5K2/8 w - - 0 50", 99) == "an endgame of minor pieces");
    CHECK(endingOf("8/5k2/2b5/3r4/8/2N1R3/5K2/8 w - - 0 50", 99) == "an endgame");
    fs::remove_all(dir);
}

TEST_CASE("play: a game kept, read back, and its moves played again") {
    const ScratchDir dir("fcg-play-kept");
    CHECK_FALSE(readKeptGame(dir));
    KeptGame k;
    k.settings.engine   = "Gaia";
    k.settings.openings = Openings::Repertoire;
    k.settings.handicap = Handicap::Knight;
    k.engine            = "Gaia";
    k.strength          = {1500, 0};
    k.openings_tag      = "repertoire Najdorf";
    k.openings_text     = "your repertoire “Najdorf”";
    k.white             = false;
    k.start_fen         = std::string(chess::constants::STARTPOS);
    k.headers           = {{"White", "Gaia"}, {"Black", "Tester"}};
    k.moves             = {"e2e4", "c7c5", "g1f3"};
    k.times             = {100, 5000, 200};
    k.clocks_before     = {{60000, 60000}, {59900, 60000}, {59900, 55000}};
    k.clock_ms          = {59700, 55000};
    k.clocks            = {GameClock{60, 1}, GameClock{120, 2}};
    k.takebacks         = 2;
    k.hints_used        = 1;
    k.warnings          = 1;
    k.despite           = {2};
    k.aids              = true;
    k.last_book         = 2;
    k.book_out          = true;
    REQUIRE(writeKeptGame(dir, k));
    const auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->engine == "Gaia");
    CHECK(read->settings.openings == Openings::Repertoire);
    CHECK(read->settings.handicap == Handicap::Knight);
    CHECK(read->strength == k.strength);
    CHECK(read->openings_tag == k.openings_tag);
    CHECK(read->openings_text == k.openings_text);
    CHECK_FALSE(read->white);
    CHECK(read->headers == k.headers);
    CHECK(read->moves == k.moves);
    CHECK(read->times == k.times);
    CHECK(read->clocks_before == k.clocks_before);
    CHECK(read->clock_ms == k.clock_ms);
    CHECK(read->clocks[1].base_s == 120);
    CHECK(read->takebacks == 2);
    CHECK(read->hints_used == 1);
    CHECK(read->warnings == 1);
    CHECK(read->despite == std::vector<int>{2});
    CHECK(read->aids);
    CHECK(read->last_book == 2);
    CHECK(read->book_out);
    const auto game = keptReplay(*read);
    REQUIRE(game);
    REQUIRE(game->moves.size() == 3);
    CHECK(game->moves[2].san == "Nf3");
    CHECK(game->moves[1].mover == chess::Color::BLACK);
    CHECK(game->moves[1].time_ms == 5000);
    CHECK(game->header("Black") == "Tester");
    // A move that cannot be played: nothing to resume.
    auto bad  = *read;
    bad.moves = {"e2e4", "e2e4"};
    CHECK_FALSE(keptReplay(bad));
    removeKeptGame(dir);
    CHECK_FALSE(readKeptGame(dir));
    std::ofstream(dir / "current.json") << "{\"version\": 1}";
    CHECK_FALSE(readKeptGame(dir));
    fs::remove_all(dir);
}

TEST_CASE("play: the Play page's choice kept") {
    const ScratchDir dir("fcg-play-settings");
    const auto none = readPlaySettings(dir);
    CHECK(none.engine.empty());
    CHECK(none.takebacks);
    CHECK_FALSE(none.hints);
    CHECK_FALSE(none.warn);  // the warning before a losing move: off unless chosen (#209)
    PlaySettings s;
    s.engine       = "Gaia 4.4.3";
    s.elo          = 1800;
    s.openings     = Openings::Book;
    s.book         = "/books/Human.bin";
    s.vary         = false;
    s.colour       = 2;
    s.clock        = {300, 3};
    s.same_clock   = false;
    s.engine_clock = {60, 0};
    s.from_board   = true;
    s.handicap     = Handicap::Queen;
    s.hints        = true;
    s.warn         = true;
    s.games_folder = "/profile/databases/Mine.fcgdb";
    REQUIRE(writePlaySettings(dir, s));
    const auto read = readPlaySettings(dir);
    CHECK(read.engine == s.engine);
    CHECK(read.elo == 1800);
    CHECK(read.openings == Openings::Book);
    CHECK(read.book == s.book);
    CHECK_FALSE(read.vary);
    CHECK(read.colour == 2);
    CHECK(read.clock.base_s == 300);
    CHECK_FALSE(read.same_clock);
    CHECK(read.engine_clock.base_s == 60);
    CHECK(read.from_board);
    CHECK(read.handicap == Handicap::Queen);
    CHECK(read.hints);
    CHECK(read.warn);
    CHECK(read.games_folder == s.games_folder);
    std::ofstream(dir / "play.json") << "[1, 2";
    CHECK(readPlaySettings(dir).engine.empty());
    fs::remove_all(dir);
}

TEST_CASE("play: the engine's book that learns, taught by a game against it, plays what it learnt in the next") {
    const ScratchDir dir("play-book-learning");
    const auto book = dir / "book.bin";
    // White: 1. e4 or 1. d4 (10 each); after 1. e4 e5, 2. Nf3 (10).
    {
        std::vector<tour::PolyglotEntry> entries;
        chess::Board start;
        const auto e4 = chess::uci::uciToMove(start, "e2e4");
        const auto d4 = chess::uci::uciToMove(start, "d2d4");
        entries.push_back({start.hash(), tour::polyglotMove(e4), 10});
        entries.push_back({start.hash(), tour::polyglotMove(d4), 10});
        chess::Board after = start;
        after.makeMove(e4);
        after.makeMove(chess::uci::uciToMove(after, "e7e5"));
        entries.push_back({after.hash(), tour::polyglotMove(chess::uci::uciToMove(after, "g1f3")), 10});
        tour::writePolyglotBook(book, entries);
    }
    // The engine had White and its openings gave 1. e4 and 2. Nf3 (its last book move at ply 2); the user won.
    ReplayGame game;
    game.start_fen = std::string(chess::constants::STARTPOS);
    chess::Board board;
    for (const auto* uci : {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4"}) {
        ReplayMove m;
        m.move  = chess::uci::uciToMove(board, uci);
        m.mover = board.sideToMove();
        game.moves.push_back(m);
        board.makeMove(m.move);
    }
    game.result       = "0-1";
    const auto learnt = bookGameOf(game, true, 2, false);
    REQUIRE(learnt);
    CHECK(learnt->score == -1);
    CHECK(learnt->by_book == std::vector<bool>{true, false, true, false, false});
    CHECK(learnt->moves.front() == "e2e4");
    // The same game seen from Black, an engine with no book move, a game without a result: nothing to learn.
    CHECK(bookGameOf(game, false, 2, false)->by_book == std::vector<bool>{false, true, false, false, false});
    CHECK_FALSE(bookGameOf(game, true, -1, false));
    game.result = "*";
    CHECK_FALSE(bookGameOf(game, true, 2, false));

    const auto record = dir / "book.json";
    CHECK(tour::learnFromGame(record, book, *learnt) == 2);
    const auto read = tour::readBookLearning(record);
    REQUIRE(read);
    CHECK(read->moves.size() == 2);
    for (const auto& m : read->moves) {
        CHECK(m.losses == 1);
        CHECK(tour::playedWeight(m.now) == 9);
    }
    // In the next game the openings play the weights it learnt: 1. d4 (10) over 1. e4 (9), the most played.
    tour::PolyglotBook polyglot(book);
    polyglot.setLearnt(tour::learntWeights(record));
    std::vector<OpeningChoice> choices;
    for (const auto& c : polyglot.moves(chess::Board())) choices.push_back({c.move, c.weight, false});
    std::mt19937 rng(1);
    const auto picked = pickOpening(choices, false, 1, rng);
    REQUIRE(picked);
    CHECK(chess::uci::moveToUci(*picked) == "d2d4");
}

TEST_CASE("play: the time controls' chips, their words, and the line under the board") {
    const auto& presets = clockPresets();
    REQUIRE(presets.size() == 6);
    std::vector<std::string> words;
    for (const auto& c : presets) words.push_back(timeControlText(c));
    CHECK(words == std::vector<std::string>{"3 + 2", "5 + 3", "15 + 10", "90 + 30",
                                            "40 moves in 90 min, then 30 min + 30 s", "10 s a move"});
    // The game's card says a clock as before as before.
    CHECK(playClockText(GameClock{900, 10}) == "15+10");
    CHECK(playClockText(presets[4]) == "40 moves in 90 min, then 30 min + 30 s");
    CHECK(timeControlText(noClock()) == "no clock");
    GameClock delay{900, 5};
    delay.delay = true;
    CHECK(timeControlText(delay) == "15 min · delay 5 s");
    CHECK(timeControlText(GameClock{30, 1}) == "0:30 + 1");

    // Under the board: the period, the moves to go, what comes after.
    const auto& classical = presets[4];
    CHECK(periodLine(classical, 11, 12) ==
          "Period 1: 40 moves in 1 h 30 · move 12, 29 moves to go · then 30 min + 30 s a move");
    CHECK(periodLine(classical, 39, 40) ==
          "Period 1: 40 moves in 1 h 30 · move 40, 1 move to go · then 30 min + 30 s a move");
    CHECK(periodLine(classical, 40, 41) == "Period 2: 30 min + 30 s");
    GameClock repeat{600, 0};
    repeat.moves = 20;
    CHECK(periodLine(repeat, 25, 26) == "Period 1: 20 moves in 10 min · move 26, 15 moves to go · then the same again");
    CHECK(periodLine(delay, 3, 4) == "15 min · delay 5 s: the clock waits that long each move before it counts");
    // Nothing new for a plain time control, a fixed time a move, or none.
    CHECK(periodLine(GameClock{900, 10}, 5, 6).empty());
    CHECK(periodLine(fixedClock(10), 5, 6).empty());
    CHECK(periodLine(noClock(), 5, 6).empty());
}

TEST_CASE("play: the clocks of a game, a fixed time a move with the user's clock or without") {
    PlaySettings s;
    s.clock = GameClock{900, 10};
    auto c  = playClocks(s, true);
    CHECK(c[0] == GameClock{900, 10});
    CHECK(c[1] == GameClock{900, 10});
    s.same_clock   = false;
    s.engine_clock = GameClock{300, 0};
    c              = playClocks(s, false);
    CHECK(c[0] == GameClock{300, 0});  // the engine has White
    CHECK(c[1] == GameClock{900, 10});
    // 10 s a move, the same for both: the user without a clock, or 10 s too.
    s.same_clock = true;
    s.clock      = fixedClock(10);
    c            = playClocks(s, true);
    CHECK(c[0].none);
    CHECK(c[1] == fixedClock(10));
    s.fixed_too = true;
    c           = playClocks(s, true);
    CHECK(c[0] == fixedClock(10));
}

TEST_CASE("play: a play.json written before the time controls reads the same; the new ones kept") {
    const ScratchDir dir("fcg-play-clock");
    // As the Play page wrote it before #218.
    std::ofstream(dir / "play.json") << R"({"clock": {"base_s": 300.0, "inc_s": 3.0}, "engine": "Gaia 4.5.1",
        "engine_clock": {"base_s": 60.0, "inc_s": 0.0}, "same_clock": false, "colour": 1})";
    auto read = readPlaySettings(dir);
    CHECK(read.clock == GameClock{300, 3});
    CHECK(read.engine_clock == GameClock{60, 0});
    CHECK_FALSE(read.same_clock);
    CHECK_FALSE(read.ponder);
    CHECK_FALSE(read.fixed_too);
    CHECK(read.other.empty());
    // Written again: the clocks as before, base and increment alone.
    REQUIRE(writePlaySettings(dir, read));
    {
        std::ifstream in(dir / "play.json");
        const auto j = nlohmann::json::parse(in);
        CHECK(j.at("clock") == nlohmann::json({{"base_s", 300.0}, {"inc_s", 3.0}}));
        CHECK(j.at("engine_clock") == nlohmann::json({{"base_s", 60.0}, {"inc_s", 0.0}}));
    }
    // Periods, a delay, the one of "Other…", pondering: kept.
    PlaySettings s;
    s.clock = clockPresets()[4];
    GameClock other{600, 5};
    other.delay = true;
    other.moves = 30;
    other.more  = {{0, 300, 5}};
    s.other     = {other};
    s.ponder    = true;
    s.fixed_too = true;
    REQUIRE(writePlaySettings(dir, s));
    read = readPlaySettings(dir);
    CHECK(read.clock == clockPresets()[4]);
    REQUIRE(read.other.size() == 1);
    CHECK(read.other[0] == other);
    CHECK(read.ponder);
    CHECK(read.fixed_too);
    fs::remove_all(dir);
}

TEST_CASE("play: a game kept paused comes back paused, with its pauses; a counted one hides its board") {
    const ScratchDir dir("fcg-play-paused");
    KeptGame k;
    k.settings.engine = "Gaia";
    k.engine          = "Gaia";
    k.start_fen       = std::string(chess::constants::STARTPOS);
    k.moves           = {"e2e4", "e7e5"};
    k.clock_ms        = {5390000, 5398000};
    k.clocks          = {clockPresets()[4], clockPresets()[4]};
    REQUIRE(writeKeptGame(dir, k));
    {
        // Without a pause, the file as before.
        std::ifstream in(dir / "current.json");
        const auto j = nlohmann::json::parse(in);
        CHECK_FALSE(j.contains("paused"));
        CHECK_FALSE(j.contains("pauses"));
        CHECK_FALSE(j.contains("counted"));
    }
    auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK_FALSE(read->paused);
    CHECK(read->pauses == 0);
    CHECK(read->clocks[0] == clockPresets()[4]);  // its periods kept
    k.paused = true;
    k.pauses = 2;
    REQUIRE(writeKeptGame(dir, k));
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->paused);
    CHECK(read->pauses == 2);
    CHECK(read->clock_ms == k.clock_ms);
    // The board hidden during the pause of a counted game only (#217 sets it).
    CHECK_FALSE(pauseHidesBoard(*read, true));
    k.counted = true;
    CHECK(pauseHidesBoard(k, true));
    CHECK_FALSE(pauseHidesBoard(k, false));
    REQUIRE(writeKeptGame(dir, k));
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->counted);
    fs::remove_all(dir);
}

TEST_CASE("play: P, the pause's key, begins no move typed, in any language the move field reads") {
    for (const auto language :
         {i18n::Language::English, i18n::Language::French, i18n::Language::German, i18n::Language::Spanish,
          i18n::Language::Italian, i18n::Language::Portuguese, i18n::Language::Russian, i18n::Language::Chinese}) {
        CAPTURE(static_cast<int>(language));
        CHECK_FALSE(beginsMove(U'P', language));
        CHECK_FALSE(beginsMove(U'p', language));
        CHECK_FALSE(beginsMove(U'з', language));  // what the key P types on a Russian keyboard
    }
}

TEST_CASE("play: leaving you tactics, the fourth way and its chips kept; a play.json written before reads the same") {
    i18n::setLanguage(i18n::Language::English);
    // The fourth chip, after the other three.
    const auto ways = playWays();
    REQUIRE(ways.size() == 4);
    CHECK(ways[3].way == PlayWay::Tactics);
    CHECK(std::string(ways[3].label) == "Leaving you tactics");
    CHECK(&playWayInfo(PlayWay::Tactics) == &ways[3]);
    const ScratchDir dir("fcg-play-tactics");
    // As the Play page wrote it before #216: an engine, medium, at most one a game.
    std::ofstream(dir / "play.json") << R"({"engine": "Gaia 4.5.1", "elo": 1600, "way": "practical", "band": 1500})";
    auto read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Practical);
    CHECK(read.tactics_kind == TacticKind::Medium);
    CHECK_FALSE(read.tactics_often);
    PlaySettings s;
    s.way           = PlayWay::Tactics;
    s.elo           = 1700;
    s.tactics_kind  = TacticKind::Hard;
    s.tactics_often = true;
    REQUIRE(writePlaySettings(dir, s));
    {
        std::ifstream in(dir / "play.json");
        const auto j = nlohmann::json::parse(in);
        CHECK(j.at("way") == "tactics");
        CHECK(j.at("tactics_kind") == "hard");
        CHECK(j.at("tactics_often") == true);
    }
    read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Tactics);
    CHECK(read.elo == 1700);
    CHECK(read.tactics_kind == TacticKind::Hard);
    CHECK(read.tactics_often);
    fs::remove_all(dir);
}

TEST_CASE("play: the tactics an engine left, kept with the game and in its line; counted apart") {
    const ScratchDir dir("fcg-play-tactics-kept");
    KeptGame k;
    k.settings.engine = "Gaia";
    k.settings.way    = PlayWay::Tactics;
    k.engine          = "Gaia";
    k.strength        = {1500, 0};
    k.start_fen       = std::string(chess::constants::STARTPOS);
    k.moves           = {"e2e4", "e7e5"};
    k.clocks          = {GameClock{900, 10}, GameClock{900, 10}};
    REQUIRE(writeKeptGame(dir, k));
    {
        // None left yet: the file as before.
        std::ifstream in(dir / "current.json");
        CHECK_FALSE(nlohmann::json::parse(in).contains("tactics"));
    }
    TacticLeft t;
    t.ply     = 20;
    t.number  = 11;
    t.move    = "e1g1";
    t.win     = "c5c4";
    t.kind    = TacticKind::Hard;
    t.best    = 416;
    t.next    = 11;
    t.line    = {"c5c4", "d3c4"};
    k.tactics = {t};
    REQUIRE(writeKeptGame(dir, k));
    const auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->settings.way == PlayWay::Tactics);
    REQUIRE(read->tactics.size() == 1);
    CHECK(read->tactics[0] == t);

    // The games' lines: a game against it says what it left and found; the others stay as they were.
    PlayedGame plain;
    plain.engine    = "Gaia";
    plain.strength  = "UCI_Elo 1500";
    plain.result    = "1-0";
    auto tactics    = plain;
    tactics.result  = "0-1";
    tactics.tactics = {true, TacticKind::Hard, true, 2, 1};
    auto stopped    = tactics;
    stopped.result  = "*";
    appendPlayedGame(dir, plain);
    appendPlayedGame(dir, tactics);
    appendPlayedGame(dir, stopped);
    {
        std::ifstream in(dir / "games.jsonl");
        std::string first;
        std::getline(in, first);
        CHECK(first.find("tactics") == std::string::npos);
    }
    const auto games = readPlayedGames(dir);
    REQUIRE(games.size() == 3);
    CHECK_FALSE(games[0].tactics.on);
    CHECK(games[1].tactics == tactics.tactics);
    // Apart, as the positions played with a goal; a game without a result not at all.
    const auto tally = playTally(games, "Gaia", "UCI_Elo 1500");
    CHECK(tally.games == 1);
    CHECK(tally.won == 1);
    CHECK(tally.lost == 0);
    CHECK(tally.with_tactics == 1);
    CHECK(tally.tactics_left == 2);
    CHECK(tally.tactics_found == 1);
    fs::remove_all(dir);
}
