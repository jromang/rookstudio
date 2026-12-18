// A tournament of the user's own among engines (#219, play_tournament.hpp): the field proposed around a rating, the
// pairings (round robins of 4 to 7 players, single and double; a Swiss without a pairing twice, its colours and its
// bye), the standings and their tie-breaks by hand, its file written, read back, missing or damaged, the user's next
// game and what a round waits for, the counting rule and the PGN tags of its games, giving it up; and whole
// tournaments played with the mock engines, the user played by the test as the human side, the engines' games in the
// background by the Play page's game loop (a variant's with the variant mock engine, Maia-3 at a rating computed as the
// Play page's human-like opponent), an engine that crashes losing its game, a game on Lichess holding them; a
// tournament begun with Maia 1 going on with Maia-3 at the same ratings.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <set>
#include <thread>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "board_game.hpp"
#include "engine_play.hpp"
#include "maia3_net.hpp"
#include "maia_play.hpp"
#include "mock_engines.hpp"
#include "play_rating.hpp"
#include "play_tournament.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;

namespace {

// An environment variable of the mock engines', set for the test case and unset after it.
struct EnvVar {
    std::string name;
    EnvVar(std::string n, const char* value) : name(std::move(n)) {
#ifdef _WIN32
        _putenv_s(name.c_str(), value);
#else
        setenv(name.c_str(), value, 1);
#endif
    }
    ~EnvVar() {
#ifdef _WIN32
        _putenv_s(name.c_str(), "");
#else
        unsetenv(name.c_str());
#endif
    }
};

TourPlayer you(int rating = 1540) {
    TourPlayer p;
    p.you = true;
    p.elo = rating;
    return p;
}

TourPlayer engineAt(const std::string& name, int elo) {
    TourPlayer p;
    p.engine = name;
    p.elo    = elo;
    return p;
}

TourPlayer maia(int band) {
    TourPlayer p;
    p.band = band;
    return p;
}

PlayTournament tournament(int players, TourForm form = TourForm::RoundRobin) {
    PlayTournament t;
    t.id      = "tournament-test";
    t.name    = "Tournament of December";
    t.form    = form;
    t.started = 1765000000;
    t.players.push_back(you());
    for (int i = 1; i < players; ++i) t.players.push_back(engineAt("Mock " + std::to_string(i), 1400 + 50 * i));
    return t;
}

// The pairs met (smaller first) and how often.
std::map<std::pair<int, int>, int> pairsOf(const std::vector<TourGame>& games) {
    std::map<std::pair<int, int>, int> met;
    for (const auto& g : games)
        if (!g.bye()) ++met[{std::min(g.white, g.black), std::max(g.white, g.black)}];
    return met;
}

std::map<int, int> colourBalance(const std::vector<TourGame>& games) {
    std::map<int, int> balance;  // whites less blacks
    for (const auto& g : games) {
        if (g.bye()) continue;
        ++balance[g.white];
        --balance[g.black];
    }
    return balance;
}

// The mock engine as a seat of the engines' games, its strength applied as a tournament's.
TourEngines::Seat mockSeat(const TourPlayer& p, const std::string& cmd) {
    TourEngines::Seat s;
    s.entry.name     = p.engine;
    s.entry.cmd      = cmd;
    s.entry.protocol = "uci";
    s.entry          = tourEngineEntry(s.entry, p);
    return s;
}

std::shared_ptr<const study::Maia3Net> tinyNet() {
    std::string error;
    auto net = study::Maia3Net::read(fcg::test::maia3Checkpoint(fcg::test::tinyMaia3({})), error);
    REQUIRE_MESSAGE(net, error);
    return std::make_shared<const study::Maia3Net>(std::move(*net));
}

// The user's game `index` played by the test as the human side against the mock engine (`cmd`) by the game loop:
// `moves` of the first legal moves, then resigned. Its finished game.
ReplayGame playUserGame(const PlayTournament& t, std::size_t index, const std::string& cmd, int moves) {
    const auto& g        = t.games[index];
    const bool white     = g.white == 0;
    const auto& opponent = t.players[static_cast<std::size_t>(white ? g.black : g.white)];
    EngineEntry me, engine = mockSeat(opponent, cmd).entry;
    me.name = "Tester";
    BoardMatchSetup setup;
    setup.first        = white ? me.name : engine.name;
    setup.second       = white ? engine.name : me.name;
    setup.first_clock  = t.clock;
    setup.second_clock = t.clock;
    setup.human        = white ? 0 : 1;
    setup.variant      = study::lichessVariant(t.rules) ? t.rules : study::Variant::Standard;
    if (!study::lichessVariant(t.rules)) setup.fen = std::string(chess::constants::STARTPOS);
    setup.event = t.name;
    BoardMatch match;
    std::string error;
    REQUIRE_MESSAGE(match.start(white ? me : engine, white ? engine : me, setup, {}, error), error);
    BoardMatch::State state;
    uint64_t version  = 0;
    int played        = 0;
    const auto colour = white ? chess::Color::WHITE : chess::Color::BLACK;
    const auto until  = std::chrono::steady_clock::now() + 60s;
    bool resigned     = false;
    while (std::chrono::steady_clock::now() < until) {
        match.state(state, version);
        if (!state.running && version > 0) break;
        if (state.thinking == colour) {
            if (played >= moves || study::lichessVariant(t.rules)) {
                if (!resigned) match.resign();
                resigned = true;
            } else {
                chess::Board board;
                board.setFen(setup.fen);
                for (const auto& m : state.current.moves) board.makeMove<true>(m.move);
                chess::Movelist legal;
                chess::movegen::legalmoves(legal, board);
                if (!legal.empty() && static_cast<int>(state.current.moves.size()) / 2 == played) {
                    match.play(chess::uci::moveToUci(legal[0]));
                    ++played;
                }
            }
        }
        std::this_thread::sleep_for(5ms);
    }
    match.reap();
    REQUIRE(state.finished.size() == 1);
    return state.finished.back();
}

// A tournament played to its end: the engines' games by `engines` in the background, polled, while the test plays the
// user's games one after the other. The games that ended, by index, as TourEngines gave them.
std::map<std::size_t, TourEngines::Finished> playThrough(PlayTournament& t, TourEngines& engines,
                                                         const TourEngines::Resolve& resolve, const std::string& cmd,
                                                         int user_moves) {
    std::map<std::size_t, TourEngines::Finished> ended;
    std::mt19937 rng(7);
    const auto until = std::chrono::steady_clock::now() + 240s;
    while (!tourOver(t) && std::chrono::steady_clock::now() < until) {
        for (auto& f : engines.poll({t}, resolve, 8, false)) {
            REQUIRE_MESSAGE(f.error.empty(), f.error);
            recordTourGame(t, f.game, f.result, f.reason, f.fault, 1765000100, rng);
            ended[f.game] = std::move(f);
        }
        if (const auto next = nextUserGame(t)) {
            // The engines' games of the round go on meanwhile, in the background.
            const auto game = playUserGame(t, *next, cmd, user_moves);
            recordTourGame(t, *next, game.result, game.final_comment, false, 1765000100, rng);
        }
        std::this_thread::sleep_for(5ms);
    }
    engines.stopAll();
    return ended;
}

// Each player's points from the games recorded, byes one point.
std::map<int, double> pointsByHand(const PlayTournament& t) {
    std::map<int, double> points;
    for (const auto& g : t.games) {
        if (!g.played()) continue;
        if (g.bye()) {
            points[g.white] += 1;
            continue;
        }
        if (g.result == "1-0") points[g.white] += 1;
        if (g.result == "0-1") points[g.black] += 1;
        if (g.result == "1/2-1/2") {
            points[g.white] += 0.5;
            points[g.black] += 0.5;
        }
    }
    return points;
}

}  // namespace

TEST_CASE("play tournament: the field proposed around a rating, Maia-3 and engines mixed, an engine twice") {
    const std::vector<FieldEngine> engines = {{"Gaia 4.5.1", 580, 2640}, {"Stockfish", 1320, 3190}};
    auto field                             = proposeField(1540, engines, true);
    REQUIRE(field.size() == 5);
    int maias = 0, set = 0;
    std::set<std::pair<std::string, int>> distinct;
    for (std::size_t i = 0; i < field.size(); ++i) {
        const auto& p = field[i];
        CHECK_FALSE(p.you);
        CHECK(std::abs(declaredStrength(p) - 1540) <= TOUR_SPREAD + 25);
        if (p.band > 0) {
            ++maias;
            CHECK(p.band % 50 == 0);  // Maia-3 at any rating, by 50
            CHECK(std::abs(p.band - 1540) <= TOUR_SPREAD + 25);
        } else {
            ++set;
            CHECK(p.elo % 50 == 0);
        }
        CHECK(distinct.insert({p.engine, declaredStrength(p)}).second);
        if (i > 0) CHECK(declaredStrength(field[i - 1]) <= declaredStrength(p));  // the weakest first
    }
    CHECK(maias >= 2);
    CHECK(set >= 2);
    // The spread: from about -150 to about +150.
    CHECK(declaredStrength(field.front()) <= 1540 - 100);
    CHECK(declaredStrength(field.back()) >= 1540 + 100);

    // One engine and no Maia-3: the engine at five strengths, so twice and more.
    field = proposeField(1540, std::span(engines).first(1), false);
    REQUIRE(field.size() == 5);
    std::set<int> elos;
    for (const auto& p : field) {
        CHECK(p.engine == "Gaia 4.5.1");
        elos.insert(p.elo);
    }
    CHECK(elos.size() == 5);

    // Maia-3 alone: at the five strengths of the spread, each once (#252: no longer the bands in the profile).
    field = proposeField(1540, {}, true);
    REQUIRE(field.size() == 5);
    CHECK(field[0].band == 1400);  // 1390
    CHECK(field[1].band == 1450);  // 1465
    CHECK(field[2].band == 1550);  // 1540
    CHECK(field[3].band == 1600);  // 1615
    CHECK(field[4].band == 1700);  // 1690
    // At the ends of its ratings: held there, each once; nothing far from the rating.
    field = proposeField(700, {}, true);
    for (const auto& p : field) CHECK(p.band >= 600);
    CHECK(field.front().band == 600);
    CHECK(proposeField(3000, {}, true).empty());

    // An engine's range bounds it; nothing far from the rating.
    const std::vector<FieldEngine> narrow = {{"Weak", 800, 1200}};
    field                                 = proposeField(1540, narrow, false);
    for (const auto& p : field) CHECK(std::abs(p.elo - 1540) <= TOUR_SPREAD + 50);
    CHECK(proposeField(2900, narrow, true).empty());

    // The players' bounds, and the rounds they give.
    CHECK(TOUR_MIN_PLAYERS == 3);
    CHECK(TOUR_MAX_PLAYERS == 12);
    auto t = tournament(TOUR_MIN_PLAYERS);
    CHECK(plannedRounds(t) == 3);  // odd: each rests once
    CHECK(userGames(t) == 2);
    t = tournament(TOUR_MAX_PLAYERS, TourForm::Double);
    CHECK(plannedRounds(t) == 22);
    CHECK(userGames(t) == 22);
    CHECK(proposedSwissRounds(6) == 5);
    CHECK(maxSwissRounds(6) == 5);
    CHECK(maxSwissRounds(5) == 5);
    CHECK(proposedSwissRounds(4) == 3);

    // The proposed name says the month.
    CHECK(proposedTourName(1765300000).find("December") != std::string::npos);  // 2025-12-09
}

TEST_CASE("play tournament: round robins of 4 to 7 players, single and double, every pair met, colours balanced") {
    for (int n = 4; n <= 7; ++n) {
        for (const bool twice : {false, true}) {
            CAPTURE(n);
            CAPTURE(twice);
            const auto games = roundRobinGames(n, twice);
            const int cycle  = n % 2 == 0 ? n - 1 : n;
            CHECK(static_cast<int>(games.size()) == (twice ? 2 : 1) * n * (n - 1) / 2);
            // Every pair once, or twice with the colours reversed.
            const auto met = pairsOf(games);
            CHECK(static_cast<int>(met.size()) == n * (n - 1) / 2);
            for (const auto& [pair, count] : met) CHECK(count == (twice ? 2 : 1));
            if (twice) {
                std::set<std::pair<int, int>> coloured;
                for (const auto& g : games) CHECK(coloured.insert({g.white, g.black}).second);
            }
            // A player once a round at most; the rounds as planned.
            std::map<std::pair<int, int>, int> in_round;
            int last_round = 0;
            for (const auto& g : games) {
                CHECK(++in_round[{g.round, g.white}] == 1);
                CHECK(++in_round[{g.round, g.black}] == 1);
                last_round = std::max(last_round, g.round);
            }
            CHECK(last_round == (twice ? 2 : 1) * cycle);
            auto t = tournament(n, twice ? TourForm::Double : TourForm::RoundRobin);
            CHECK(plannedRounds(t) == last_round);
            // Colours balanced: one White more than Black at most; as many of each over the two cycles.
            for (const auto& [player, balance] : colourBalance(games)) CHECK(std::abs(balance) <= (twice ? 0 : 1));
        }
    }
}

TEST_CASE("play tournament: a Swiss, no pairing twice while it can be helped, colours allocated, the bye") {
    // Colours: the one with more Whites gets Black; equal, the colour other than their last; the first round's boards
    // alternate.
    std::vector<TourGame> past;
    TourGame g;
    g.round = 1, g.white = 0, g.black = 2, g.result = "1-0";
    past.push_back(g);
    g.round = 1, g.white = 3, g.black = 1, g.result = "1-0";
    past.push_back(g);
    auto coloured = swissColours({{0, 3}, {1, 2}}, 2, past);
    REQUIRE(coloured.size() == 2);
    // Both had White and want Black as strongly: the higher placed (0) has its own.
    CHECK(coloured[0].white == 3);
    CHECK(coloured[0].black == 0);
    coloured = swissColours({{0, 1}, {2, 3}}, 2, past);
    CHECK(coloured[0].white == 1);  // 0 had White, 1 Black: both granted
    CHECK(coloured[0].black == 0);
    CHECK(coloured[1].white == 2);
    CHECK(coloured[1].black == 3);
    coloured = swissColours({{0, 1}, {2, 3}, {4, 5}}, 1, {});
    CHECK(coloured[0].white == 0);
    CHECK(coloured[1].white == 3);  // the second board: the higher placed has Black
    CHECK(coloured[2].white == 4);

    // Six players, five rounds, the higher seed winning: no pair twice, each once a round, the colours balanced.
    std::mt19937 rng(3);
    auto t         = tournament(6, TourForm::Swiss);
    t.swiss_rounds = 5;
    pairStart(t, rng);
    for (int round = 1; round <= 5; ++round) {
        CAPTURE(round);
        std::vector<std::size_t> of_round;
        for (std::size_t i = 0; i < t.games.size(); ++i)
            if (t.games[i].round == round) of_round.push_back(i);
        REQUIRE(of_round.size() == 3);
        for (const auto i : of_round) {
            const auto& game = t.games[i];
            const bool white = declaredStrength(t.players[static_cast<std::size_t>(game.white)]) >=
                               declaredStrength(t.players[static_cast<std::size_t>(game.black)]);
            recordTourGame(t, i, white ? "1-0" : "0-1", "checkmate", false, 1765000100, rng);
        }
    }
    CHECK(tourOver(t));
    CHECK(t.ended == 1765000100);
    for (const auto& [pair, count] : pairsOf(t.games)) CHECK(count == 1);
    for (const auto& [player, balance] : colourBalance(t.games)) CHECK(std::abs(balance) <= 1);
    CHECK_FALSE(pairNext(t, rng));  // no sixth round

    // Five players: a bye a round, one point, never twice to the same player.
    t              = tournament(5, TourForm::Swiss);
    t.swiss_rounds = 5;
    pairStart(t, rng);
    std::set<int> byes;
    for (int round = 1; round <= 5; ++round) {
        for (std::size_t i = 0; i < t.games.size(); ++i) {
            if (t.games[i].round != round) continue;
            if (t.games[i].bye()) {
                CHECK(t.games[i].result == "bye");
                CHECK(byes.insert(t.games[i].white).second);
                continue;
            }
            recordTourGame(t, i, "1/2-1/2", "draw by agreement", false, 1765000100, rng);
        }
    }
    CHECK(byes.size() == 5);
    for (const auto& [pair, count] : pairsOf(t.games)) CHECK(count == 1);
    const auto table = tourTable(t);
    for (const auto& row : table.rows) {
        CHECK(row.points == doctest::Approx(1 + 0.5 * 4));  // a bye and four draws
        CHECK(row.byes == 1);
    }
}

TEST_CASE("play tournament: the standings and their tie-breaks, a small tournament by hand") {
    std::mt19937 rng(1);
    auto t = tournament(4);
    pairStart(t, rng);
    // 0 beats 1, draws 2, loses to 3; 1 beats 2 and 3; 2 and 3 draw.
    const auto scoreOf = [](int a, int b) {
        const std::map<std::pair<int, int>, double> s = {{{0, 1}, 1}, {{0, 2}, 0.5}, {{0, 3}, 0},
                                                         {{1, 2}, 1}, {{1, 3}, 1},   {{2, 3}, 0.5}};
        return a < b ? s.at({a, b}) : 1 - s.at({b, a});
    };
    for (std::size_t i = 0; i < t.games.size(); ++i) {
        const auto& g   = t.games[i];
        const double sw = scoreOf(g.white, g.black);
        recordTourGame(t, i, sw == 1 ? "1-0" : sw == 0 ? "0-1" : "1/2-1/2", "", false, 1765000100, rng);
    }
    const auto table = tourTable(t);
    REQUIRE(table.rows.size() == 4);
    // 1 with 2; then 0 and 3 with 1½, 0 ahead on Sonneborn-Berger (2.5 against 2); 2 last with 1.
    CHECK(table.rows[0].id == 1);
    CHECK(table.rows[1].id == 0);
    CHECK(table.rows[2].id == 3);
    CHECK(table.rows[3].id == 2);
    CHECK(table.rows[0].points == 2);
    CHECK(table.rows[1].points == 1.5);
    CHECK(table.rows[1].sb == doctest::Approx(2.5));
    CHECK(table.rows[2].sb == doctest::Approx(2.0));
    CHECK(table.rows[0].sb == doctest::Approx(2.5));
    CHECK(table.rows[3].sb == doctest::Approx(1.5));
    CHECK(table.rows[1].name == "You");
    CHECK(placeOf(table, 0) == 2);
    CHECK(resultFor(t.games[0], t.games[0].white) != "");

    // A Swiss: Buchholz first. 0 beats 1, 2 beats 3; then 0 and 2 draw, 3 beats 1: 0 and 2 have 1½, 2 ahead on
    // Buchholz (2½ against 1½).
    auto s         = tournament(4, TourForm::Swiss);
    s.swiss_rounds = 2;
    TourGame g;
    g.round = 1, g.white = 0, g.black = 1, g.result = "1-0";
    s.games.push_back(g);
    g.round = 1, g.white = 2, g.black = 3, g.result = "1-0";
    s.games.push_back(g);
    g.round = 2, g.white = 0, g.black = 2, g.result = "1/2-1/2";
    s.games.push_back(g);
    g.round = 2, g.white = 3, g.black = 1, g.result = "1-0";
    s.games.push_back(g);
    const auto swiss = tourTable(s);
    CHECK(swiss.rows[0].id == 2);
    CHECK(swiss.rows[1].id == 0);
    CHECK(swiss.rows[0].buchholz == doctest::Approx(2.5));
    CHECK(swiss.rows[1].buchholz == doctest::Approx(1.5));
}

TEST_CASE("play tournament: its file written and read back; an old profile without it; a damaged one set aside") {
    const ScratchDir dir("fcg-play-tournament-file");
    const auto play = dir / "play";
    // A profile before #219: nothing, and nothing made.
    auto read = readPlayTournaments(play);
    CHECK(read.tournaments.empty());
    CHECK(read.set_aside.empty());
    CHECK_FALSE(fs::exists(tournamentsFolder(play)));

    std::mt19937 rng(5);
    auto t       = tournament(6);
    t.id         = newTournamentId(play, 1765300000);
    t.clock      = GameClock{900, 10};
    t.rules      = study::Variant::Chess960;
    t.players[2] = maia(1600);
    pairStart(t, rng);
    recordTourGame(t, 1, "1-0", "checkmate", false, 1765300100, rng);
    t.games[1].database = "My games against engines";
    t.games[1].id       = 12;
    REQUIRE(writePlayTournament(play, t));
    CHECK(fs::exists(tournamentsFolder(play) / (t.id + ".json")));
    // Its id is new: a second one at the same second gets another.
    CHECK(newTournamentId(play, 1765300000) != t.id);

    read = readPlayTournaments(play);
    REQUIRE(read.tournaments.size() == 1);
    const auto& back = read.tournaments[0];
    CHECK(back.name == t.name);
    CHECK(back.players == t.players);
    CHECK(back.games == t.games);
    CHECK(back.clock == t.clock);
    CHECK(back.rules == study::Variant::Chess960);
    for (const auto& g : back.games) CHECK((g.chess960 >= 0 && g.chess960 < 960));
    CHECK(nlohmann::json(back) == nlohmann::json(t));

    // A damaged file: set aside, said, never read again; the good one still read.
    {
        std::ofstream out(tournamentsFolder(play) / "tournament-broken.json");
        out << "{\"id\": \"tournament-broken\", \"players\": [";
    }
    {
        // Players that do not hold together: no user among them.
        std::ofstream out(tournamentsFolder(play) / "tournament-nouser.json");
        out << R"({"id":"tournament-nouser","players":[{"engine":"A"},{"engine":"B"}]})";
    }
    {
        // A version to come: left as it is, not read.
        std::ofstream out(tournamentsFolder(play) / "tournament-future.json");
        out << R"({"version":2,"id":"tournament-future"})";
    }
    read = readPlayTournaments(play);
    CHECK(read.tournaments.size() == 1);
    REQUIRE(read.set_aside.size() == 2);
    for (const auto& file : read.set_aside) {
        CHECK(fs::exists(file));
        CHECK(file.string().find(".unreadable") != std::string::npos);
    }
    CHECK(fs::exists(tournamentsFolder(play) / "tournament-future.json"));
    read = readPlayTournaments(play);
    CHECK(read.tournaments.size() == 1);
    CHECK(read.set_aside.empty());

    // A game kept in play/current.json remembers its tournament; a game of the Play page has none.
    KeptGame kept;
    kept.engine           = "Gaia 4.5.1";
    kept.start_fen        = std::string(chess::constants::STARTPOS);
    kept.moves            = {"e2e4"};
    kept.times            = {1000};
    kept.clocks_before    = {{900000, 900000}};
    kept.tournament       = t.id;
    kept.tournament_name  = t.name;
    kept.tournament_game  = 4;
    kept.tournament_round = 2;
    REQUIRE(writeKeptGame(play, kept));
    auto again = readKeptGame(play);
    REQUIRE(again);
    CHECK(again->tournament == t.id);
    CHECK(again->tournament_name == t.name);
    CHECK(again->tournament_game == 4);
    CHECK(again->tournament_round == 2);
    kept.tournament.clear();
    REQUIRE(writeKeptGame(play, kept));
    {
        std::ifstream in(play / "current.json");
        CHECK(nlohmann::json::parse(in).count("tournament") == 0);
    }
    again = readKeptGame(play);
    REQUIRE(again);
    CHECK(again->tournament.empty());
    CHECK(again->tournament_game == -1);
}

TEST_CASE("play tournament: one begun with Maia 1 goes on with Maia-3 at the same ratings, said on its card") {
    const ScratchDir dir("fcg-play-tournament-maia1");
    const auto play = dir / "play";
    std::mt19937 rng(9);
    auto t       = tournament(4);
    t.id         = newTournamentId(play, 1765300000);
    t.players[1] = maia(1400);
    t.players[3] = maia(1700);
    pairStart(t, rng);
    REQUIRE(writePlayTournament(play, t));
    // As preview 15 wrote it: its Maia players' bands under "band", no "maia3".
    const auto file = tournamentsFolder(play) / (t.id + ".json");
    {
        std::ifstream in(file);
        auto j = nlohmann::json::parse(in);
        j.erase("maia3");
        CHECK(j.at("players")[1].at("band") == 1400);
        std::ofstream(file) << j.dump();
    }
    auto read = readPlayTournaments(play);
    REQUIRE(read.tournaments.size() == 1);
    auto back = read.tournaments[0];
    CHECK_FALSE(back.maia3);
    CHECK(maiaNowMaia3(back));  // said once on its card
    // Its players: Maia-3 at the bands' ratings, in its tables, its games' names, its Elo tags and the loop's
    // strength.
    CHECK(playerText(back.players[1]) == "Maia-3 1400");
    CHECK(declaredStrength(back.players[3]) == 1700);
    CHECK(tourStrength(back.players[3]).maia == 1700);
    for (const auto& g : back.games) {
        if (!g.has(0) || !(g.has(1) || g.has(3))) continue;
        const auto s = tourPlaySettings(back, g, PlaySettings{});
        CHECK(s.way == PlayWay::Human);
        CHECK(playMaiaRating(s.band, std::nullopt, std::nullopt) == (g.has(1) ? 1400 : 1700));
    }
    // Over, or given up: nothing more to say. Begun with Maia-3, or without Maia: nothing either.
    back.ended = 1765400000;
    CHECK_FALSE(maiaNowMaia3(back));
    back.ended    = 0;
    back.given_up = true;
    CHECK_FALSE(maiaNowMaia3(back));
    t.maia3 = true;
    CHECK_FALSE(maiaNowMaia3(t));
    REQUIRE(writePlayTournament(play, t));
    {
        std::ifstream in(file);
        CHECK(nlohmann::json::parse(in).at("maia3") == true);
    }
    CHECK(readPlayTournaments(play).tournaments.at(0).maia3);
    auto engines_only = tournament(4);
    CHECK_FALSE(maiaNowMaia3(engines_only));
}

TEST_CASE("play tournament: the user's next game, the round shown, what a round waits for") {
    std::mt19937 rng(2);
    auto t = tournament(4);
    pairStart(t, rng);
    // Round 1: the user's game first; the engines may play rounds 1 and 2.
    auto next = nextUserGame(t);
    REQUIRE(next);
    CHECK(t.games[*next].round == 1);
    CHECK(currentRound(t) == 1);
    auto due = engineGamesDue(t);
    REQUIRE(due.size() == 2);
    CHECK(t.games[due[0]].round == 1);
    CHECK(t.games[due[1]].round == 2);
    const std::size_t other = due[0];
    CHECK(roundWaitText(t, 1, [&](std::size_t i) { return i == other; }) ==
          "1 other game of the round: 1 being played");
    CHECK(roundWaitText(t, 1, {}) == "1 other game of the round: 1 waiting for a free core");
    // The engines' game of round 2 played ahead: its result waits until the round starts.
    recordTourGame(t, due[1], "0-1", "checkmate", false, 1765000100, rng);
    CHECK_FALSE(shownGame(t, t.games[due[1]]));
    CHECK(tourTable(t).rows[0].games == 0);
    recordTourGame(t, other, "1/2-1/2", "stalemate", false, 1765000100, rng);
    CHECK(roundWaitText(t, 1, {}) == "1 other game of the round is finished (½-½)");
    // The user's game ends: round 2 starts, its game played ahead shown.
    recordTourGame(t, *next, "1-0", "checkmate", false, 1765000100, rng);
    CHECK(currentRound(t) == 2);
    CHECK(shownGame(t, t.games[due[1]]));
    next = nextUserGame(t);
    REQUIRE(next);
    CHECK(t.games[*next].round == 2);
    CHECK(roundWaitText(t, 2, {}) == "1 other game of the round is finished (0-1)");
    int games = 0;
    for (const auto& row : tourTable(t).rows) games += row.games;
    CHECK(games == 6);  // three games, two players each

    // A round robin of 5: the user rests once; their next game skips that round.
    auto five = tournament(5);
    pairStart(five, rng);
    std::set<int> rounds_of_user;
    for (const auto& g : five.games)
        if (g.has(0)) rounds_of_user.insert(g.round);
    CHECK(rounds_of_user.size() == 4);
    CHECK(plannedRounds(five) == 5);

    // A Swiss: the next round is paired once the last one is over, the user's game included.
    auto s         = tournament(4, TourForm::Swiss);
    s.swiss_rounds = 3;
    pairStart(s, rng);
    CHECK(engineGamesDue(s).size() == 1);
    for (std::size_t i = 0; i < s.games.size(); ++i)
        if (!s.games[i].has(0)) recordTourGame(s, i, "1-0", "", false, 1765000100, rng);
    CHECK(s.games.size() == 2);  // round 2 waits for the user's game
    CHECK(engineGamesDue(s).empty());
    recordTourGame(s, *nextUserGame(s), "0-1", "", false, 1765000100, rng);
    CHECK(s.games.size() == 4);
    CHECK(currentRound(s) == 2);
    CHECK(engineGamesDue(s).size() == 1);
}

TEST_CASE("play tournament: the counting rule for a tournament game") {
    std::mt19937 rng(4);
    auto t       = tournament(4);
    t.players[1] = maia(1500);
    t.players[2] = engineAt("Gaia 4.5.1", 1450);
    t.players[3] = engineAt("Gaia 4.5.1", 0);  // without UCI_Elo: full strength
    pairStart(t, rng);
    const auto gameWith = [&](int opponent) {
        for (const auto& g : t.games)
            if (g.has(0) && g.has(opponent)) return g;
        FAIL("no game");
        return TourGame{};
    };
    // Maia-3 (#253): counted at its strength measured against engines, by the model that plays; not a model not
    // measured.
    CHECK(tourCountWhy(t, gameWith(1)) == NotCounted::None);
    CHECK(tourCountWhy(t, gameWith(1), "5M") == NotCounted::None);
    CHECK(tourCountWhy(t, gameWith(1), "23M") == NotCounted::None);
    CHECK(tourCountWhy(t, gameWith(1), "79M") == NotCounted::Human);
    CHECK(tourStrength(t.players[1], "23M").maia_model == "23M");
    CHECK(countedStrength(tourStrength(t.players[1], "5M")) == 1330);
    CHECK(tourCountWhy(t, gameWith(2)) == NotCounted::None);
    CHECK(tourCountWhy(t, gameWith(3)) == NotCounted::FullStrength);
    // The settings the Play page starts it with: the tournament's opponent, colour, time control and rules; the Play
    // page's aids; the engine's own openings.
    PlaySettings play;
    play.takebacks = false;
    play.hints     = true;
    play.openings  = Openings::Book;
    play.handicap  = Handicap::Queen;
    play.clock     = GameClock{180, 2};
    play.method    = StrengthMode::Time;
    play.move_ms   = 500;
    const auto g   = gameWith(2);
    auto s         = tourPlaySettings(t, g, play);
    CHECK(s.way == PlayWay::Engine);
    CHECK(s.engine == "Gaia 4.5.1");
    CHECK(s.elo == 1450);
    CHECK(s.method == StrengthMode::Elo);
    CHECK(playClocks(s, true)[1] == t.clock);
    CHECK_FALSE(s.full);
    CHECK(s.colour == (g.white == 0 ? 0 : 1));
    CHECK(s.clock == t.clock);
    CHECK(s.same_clock);
    CHECK(s.openings == Openings::Own);
    CHECK(s.handicap == Handicap::None);
    CHECK_FALSE(s.takebacks);
    CHECK(s.hints);
    CHECK(s.count);
    s = tourPlaySettings(t, gameWith(1), play);
    CHECK(s.way == PlayWay::Human);
    CHECK(s.band == 1500);
    s = tourPlaySettings(t, gameWith(3), play);
    CHECK(s.full);
    // A short time control, a variant, Chess960: not counted.
    t.clock = GameClock{60, 0};
    CHECK(tourCountWhy(t, gameWith(2)) == NotCounted::Short);
    t.clock = GameClock{900, 10};
    t.rules = study::Variant::ThreeCheck;
    CHECK(tourCountWhy(t, gameWith(2)) == NotCounted::Variant);
    t.rules = study::Variant::Chess960;
    CHECK(tourCountWhy(t, gameWith(2)) == NotCounted::Position);
    // Unticked: the rule still says it could; the game is then not counted (countGame()).
    t.rules = study::Variant::Standard;
    t.count = false;
    KeptGame kept;
    kept.settings  = tourPlaySettings(t, gameWith(2), play);
    kept.strength  = tourStrength(t.players[2]);
    kept.clocks    = playClocks(kept.settings, true);
    kept.start_fen = std::string(chess::constants::STARTPOS);
    CHECK(countGame(kept, kept.settings.count) == NotCounted::Unchecked);
    CHECK_FALSE(kept.counted);
    t.count       = true;
    kept.settings = tourPlaySettings(t, gameWith(2), play);
    CHECK(countGame(kept, kept.settings.count) == NotCounted::None);
    CHECK(kept.counted);
    CHECK_FALSE(kept.settings.takebacks);  // its aids locked
    CHECK_FALSE(kept.settings.hints);
}

TEST_CASE("play tournament: the PGN tags of a tournament game") {
    std::mt19937 rng(6);
    auto t       = tournament(4);
    t.players[1] = maia(1400);
    t.players[3] = engineAt("Gaia 4.5.1", 0);
    pairStart(t, rng);
    for (const auto& g : t.games) {
        ReplayGame game;
        game.headers = {{"Event", "RookStudio game against an engine"}, {"Round", "1"}, {"WhiteElo", "2000"}};
        setTourTags(game, t, g, 1540);
        CHECK(game.header("Event") == "Tournament of December");
        CHECK(game.header("Round") == std::to_string(g.round));
        const auto elo = [&](int p) {
            const auto& player = t.players[static_cast<std::size_t>(p)];
            return player.you                     ? std::string("1540")
                   : declaredStrength(player) > 0 ? std::to_string(declaredStrength(player))
                                                  : std::string();
        };
        CHECK(game.header("WhiteElo") == elo(g.white));
        CHECK(game.header("BlackElo") == elo(g.black));
        CHECK(std::count_if(game.headers.begin(), game.headers.end(),
                            [](const auto& h) { return h.first == "Round"; }) == 1);
        // Without a rating, the user's Elo is left out.
        setTourTags(game, t, g, std::nullopt);
        if (g.white == 0) CHECK(game.header("WhiteElo").empty());
    }
    CHECK(playerPgnName(t.players[1], "Tester") == "Maia-3 1400");
    CHECK(playerText(t.players[1]) == "Maia-3 1400");
    CHECK(playerShort(t.players[1]) == "Maia-3 1400");
    CHECK(playerPgnName(t.players[0], "Tester") == "Tester");
    CHECK(playerPgnName(t.players[2], "Tester") == "Mock 2");
    CHECK(playerText(t.players[2]) == "Mock 2 at 1500");
    CHECK(playerText(t.players[3]) == "Gaia 4.5.1 at full strength");
    CHECK(playerShort(engineAt("Gaia 4.5.1", 1450)) == "Gaia 1450");
    CHECK(roundOrdinal(3) == "3rd");
    CHECK(roundOrdinal(11) == "11th");
    CHECK(roundOrdinal(22) == "22nd");
}

TEST_CASE("play tournament: giving it up, the preview, the user's games lost, the engines' left unplayed") {
    std::mt19937 rng(8);
    auto t = tournament(4);
    pairStart(t, rng);
    // Round 1 over, the engines' game of round 2 played ahead.
    for (const auto i : engineGamesDue(t)) recordTourGame(t, i, "1-0", "", false, 1765000100, rng);
    recordTourGame(t, *nextUserGame(t), "1/2-1/2", "", false, 1765000100, rng);
    const auto preview = giveUpPreview(t);
    CHECK(preview.lost.size() == 2);      // rounds 2 and 3
    CHECK(preview.unplayed.size() == 1);  // the engines' game of round 3
    CHECK(preview.unpaired == 0);
    CHECK_FALSE(t.given_up);  // the preview changes nothing
    giveUp(t, 1765000200);
    CHECK(t.given_up);
    CHECK(tourOver(t));
    CHECK(t.ended == 1765000200);
    CHECK_FALSE(nextUserGame(t));
    CHECK(engineGamesDue(t).empty());
    for (const auto i : preview.lost) {
        const auto& g = t.games[i];
        CHECK(g.forfeit);
        CHECK(g.reason == "given up");
        CHECK(resultFor(g, 0) == "0");
    }
    CHECK_FALSE(t.games[preview.unplayed[0]].played());
    const auto table = tourTable(t);
    REQUIRE(table.rows.size() == preview.after.rows.size());
    for (std::size_t i = 0; i < table.rows.size(); ++i) {
        CHECK(table.rows[i].id == preview.after.rows[i].id);
        CHECK(table.rows[i].points == preview.after.rows[i].points);
    }
    CHECK(table.rows[static_cast<std::size_t>(placeOf(table, 0) - 1)].points == 0.5);

    // A Swiss given up: the rounds not paired are not played.
    auto s         = tournament(4, TourForm::Swiss);
    s.swiss_rounds = 3;
    pairStart(s, rng);
    CHECK(giveUpPreview(s).unpaired == 2);
}

TEST_CASE("play tournament: a whole tournament of four, the engines' games in the background, the standings right") {
    const auto cmd = fcg::test::randomMover();
    std::mt19937 rng(9);
    auto t       = tournament(4);
    t.clock      = GameClock{60, 0};
    t.players[2] = engineAt("Mock 2", 0);  // at full strength
    pairStart(t, rng);
    TourEngines engines;
    const int before = boardThreads();
    std::set<int> threads_seen;
    const auto resolve = [&](const PlayTournament&, const TourPlayer& p) { return mockSeat(p, cmd); };
    const auto ended   = playThrough(t, engines, resolve, cmd, 2);
    REQUIRE(tourOver(t));
    CHECK(boardThreads() == before);  // their threads given back
    // Three games of the engines', each with its tags, its moves legal, played at 1 + 1.
    CHECK(ended.size() == 3);
    for (const auto& [i, f] : ended) {
        CHECK(f.pgn.header("Event") == t.name);
        CHECK(f.pgn.header("Round") == std::to_string(t.games[i].round));
        CHECK(f.pgn.header("TimeControl") == "60+1");
        CHECK(f.pgn.header("White") == t.players[static_cast<std::size_t>(t.games[i].white)].engine);
        CHECK_FALSE(f.fault);
        CHECK_FALSE(f.pgn.moves.empty());
        const auto& white = t.players[static_cast<std::size_t>(t.games[i].white)];
        CHECK(f.pgn.header("WhiteElo") == (white.elo > 0 ? std::to_string(white.elo) : std::string()));
    }
    // The standings: each player's points as recorded, every game shown once it is over.
    const auto table  = tourTable(t);
    const auto points = pointsByHand(t);
    int games         = 0;
    for (const auto& row : table.rows) {
        CHECK(row.points == doctest::Approx(points.count(row.id) ? points.at(row.id) : 0.0));
        CHECK(row.games == 3);
        games += row.games;
    }
    CHECK(games == 12);
    // The user resigned each game.
    CHECK(table.rows.back().id == 0);
    CHECK(table.rows.back().points == 0);
    (void)threads_seen;
}

TEST_CASE("play tournament: a variant tournament played by the variant mock engine") {
    const auto cmd = fcg::test::variantMover();
    std::mt19937 rng(10);
    auto t  = tournament(4);
    t.rules = study::Variant::ThreeCheck;
    t.clock = GameClock{60, 0};
    pairStart(t, rng);
    TourEngines engines;
    const auto resolve = [&](const PlayTournament&, const TourPlayer& p) { return mockSeat(p, cmd); };
    const auto ended   = playThrough(t, engines, resolve, cmd, 0);
    REQUIRE(tourOver(t));
    CHECK(ended.size() == 3);
    for (const auto& [i, f] : ended) {
        CHECK(f.pgn.header("Variant") == "Three-check");
        CHECK_FALSE(f.fault);
        CHECK((f.result == "1-0" || f.result == "0-1" || f.result == "1/2-1/2"));
    }
    // An engine that does not play the variant loses its game, said.
    EnvVar only("FCG_MOCK_VARIANTS", "crazyhouse");
    auto u  = tournament(3);
    u.rules = study::Variant::ThreeCheck;
    pairStart(u, rng);
    TourEngines more;
    std::vector<TourEngines::Finished> got;
    REQUIRE(fcg::test::waitUntil(
        [&] {
            for (auto& f : more.poll({u}, resolve, 8, false)) got.push_back(std::move(f));
            return !got.empty();
        },
        30s));
    CHECK(got[0].fault);
    CHECK(got[0].result == "0-1");  // White's checked first
    CHECK(got[0].reason.find("does not play") != std::string::npos);
}

TEST_CASE("play tournament: an engine that crashes loses its game, the tournament goes on") {
    const auto cmd = fcg::test::randomMover();
    std::mt19937 rng(11);
    auto t = tournament(5);
    pairStart(t, rng);
    {
        // Every mock engine ends at its third "go": White's comes first, White loses.
        EnvVar crash("FCG_MOCK_CRASH_AFTER", "3");
        TourEngines engines;
        const auto resolve = [&](const PlayTournament&, const TourPlayer& p) { return mockSeat(p, cmd); };
        std::vector<TourEngines::Finished> got;
        REQUIRE(fcg::test::waitUntil(
            [&] {
                for (auto& f : engines.poll({t}, resolve, 8, false)) {
                    recordTourGame(t, f.game, f.result, f.reason, f.fault, 1765000100, rng);
                    got.push_back(std::move(f));
                }
                return got.size() >= 2;
            },
            60s));
        engines.stopAll();
        for (const auto& f : got) {
            CHECK(f.fault);
            CHECK(f.result == "0-1");
            CHECK(f.reason.find("engine stopped") != std::string::npos);
            CHECK(t.games[f.game].fault);
            CHECK(t.games[f.game].played());
        }
    }
    // The tournament goes on: the user's games played, other games due, the program of one missing losing its game
    // at once.
    while (engineGamesDue(t).empty() && nextUserGame(t))
        recordTourGame(t, *nextUserGame(t), "1-0", "checkmate", false, 1765000100, rng);
    auto due = engineGamesDue(t);
    REQUIRE_FALSE(due.empty());
    TourEngines engines;
    const auto missing = [&](const PlayTournament&, const TourPlayer& p) {
        return mockSeat(p, p.engine == t.players[static_cast<std::size_t>(t.games[due[0]].black)].engine
                               ? (fs::temp_directory_path() / "no-such-engine").string()
                               : cmd);
    };
    std::vector<TourEngines::Finished> got;
    REQUIRE(fcg::test::waitUntil(
        [&] {
            for (auto& f : engines.poll({t}, missing, 1, false)) got.push_back(std::move(f));
            return !got.empty();
        },
        30s));
    engines.stopAll();
    CHECK(got[0].game == due[0]);
    CHECK(got[0].fault);
    CHECK(got[0].result == "1-0");  // Black's program is missing
}

TEST_CASE("play tournament: Maia-3 at a rating plays the engines' games as the Play page's human-like opponent") {
    const auto cmd = fcg::test::randomMover();
    const auto net = tinyNet();
    std::mt19937 rng(12);
    auto t       = tournament(3);
    t.players[1] = maia(1500);
    pairStart(t, rng);
    const auto due = engineGamesDue(t);
    REQUIRE(due.size() == 1);
    const auto resolve = [&](const PlayTournament&, const TourPlayer& p) {
        if (p.band <= 0) return mockSeat(p, cmd);
        TourEngines::Seat s;
        s.entry.name = maiaName(p.band);  // no program: computed in the program
        s.computed   = maiaPlayer(net, p.band, p.band, 7);  // its moves drawn, from a seed of the test's
        return s;
    };
    TourEngines engines;
    const int before = boardThreads();
    (void)engines.poll({t}, resolve, 8, false);
    CHECK(engines.playingCount() == 1);
    CHECK(boardThreads() == before + 1);  // one thread
    std::vector<TourEngines::Finished> got;
    REQUIRE(fcg::test::waitUntil(
        [&] {
            for (auto& f : engines.poll({t}, resolve, 8, false)) got.push_back(std::move(f));
            return !got.empty();
        },
        120s));
    REQUIRE(got.size() == 1);
    CHECK(engines.playingCount() == 0);  // not started again before its result is recorded
    const auto& f = got[0];
    CHECK_FALSE(f.fault);
    CHECK(f.error.empty());
    CHECK_FALSE(f.pgn.moves.empty());
    const bool maia_white = t.players[static_cast<std::size_t>(t.games[due[0]].white)].band > 0;
    CHECK(f.pgn.header(maia_white ? "White" : "Black") == "Maia-3 1500");
    CHECK(f.pgn.header(maia_white ? "WhiteElo" : "BlackElo") == "1500");
    // Its moves carry its outcome (win, draw, loss), as the human-like opponent's do.
    const auto maia_colour = maia_white ? chess::Color::WHITE : chess::Color::BLACK;
    for (const auto& m : f.pgn.moves)
        if (m.mover == maia_colour) CHECK(m.wdl.has_value());
    CHECK(boardThreads() == before);
}

TEST_CASE("play tournament: a game on Lichess holds the engines' games, played again from the start after it") {
    const auto cmd = fcg::test::randomMover();
    EnvVar slow("FCG_MOCK_MOVE_MS", "30");
    std::mt19937 rng(13);
    auto t = tournament(4);
    pairStart(t, rng);
    TourEngines engines;
    const auto resolve = [&](const PlayTournament&, const TourPlayer& p) { return mockSeat(p, cmd); };
    CHECK(engines.poll({t}, resolve, 8, false).empty());
    CHECK(engines.playingCount() == 2);  // rounds 1 and 2
    // The core budget: one free thread, one game more at most; the others said waiting.
    TourEngines budget;
    (void)budget.poll({t}, resolve, 1, false);
    CHECK(budget.playingCount() == 1);
    CHECK(budget.waitingCount(t.id) == 1);
    budget.stopAll();
    // A game on Lichess: those being played stopped, none started. A game that ended by itself before it (a slow
    // machine gives the random movers time to finish one) still comes with its result; one stopped never comes.
    const int before = boardThreads();
    for (const auto& f : engines.poll({t}, resolve, 8, true)) {
        CHECK_FALSE(f.result.empty());
        CHECK(f.error.empty());
    }
    CHECK(engines.held());
    CHECK(engines.playingCount() == 0);
    CHECK(boardThreads() < before);
    for (const auto& g : t.games) CHECK_FALSE(g.played());
    // After it: played again.
    (void)engines.poll({t}, resolve, 8, false);
    CHECK_FALSE(engines.held());
    CHECK(engines.playingCount() == 2);
    engines.stopAll();
}
