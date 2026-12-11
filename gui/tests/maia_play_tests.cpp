// The human-like opponent (#129, maia_play.hpp): the band proposed from the user's ratings, the way of playing and the
// band kept in play.json (an older file read the same), the strength's words and tag, a game kept and read back, the
// catalogue's networks (read by this program, and left aside the way an earlier one reads the catalogue), their
// download checked against the catalogue's SHA-256, the draw it takes, its pause; and games against it played by the
// game loop to their end, with a network the test writes itself (the published ones are never needed).

#include <doctest/doctest.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "board_game.hpp"
#include "engine_catalogue.hpp"
#include "engine_play.hpp"
#include "machines.hpp"
#include "maia_net.hpp"
#include "maia_play.hpp"
#include "net.hpp"
#include "run.hpp"
#include "scripted_server.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;
using fcg::test::ScriptedServer;

namespace {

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

std::shared_ptr<const study::MaiaNet> tinyNet() {
    std::string error;
    auto net = study::MaiaNet::read(fcg::test::tinyMaiaNet({}), error);
    REQUIRE_MESSAGE(net, error);
    return std::make_shared<const study::MaiaNet>(std::move(*net));
}

}  // namespace

TEST_CASE("maia play: the band proposed, from the rating against engines, else Lichess's rapid, else 1500") {
    CHECK(nearestBand(1540) == 1500);
    CHECK(nearestBand(1550) == 1500);  // as near as 1600: the lower
    CHECK(nearestBand(1551) == 1600);
    CHECK(nearestBand(800) == 1100);
    CHECK(nearestBand(2450) == 1900);
    CHECK_FALSE(ratingAgainstEngines());  // #217 gives it
    CHECK(proposedBand(std::nullopt, std::nullopt) == 1500);
    CHECK(proposedBand(std::nullopt, 1712) == 1700);
    CHECK(proposedBand(1180, 1712) == 1200);
    CHECK(proposedBand(0, 1312) == 1300);               // a rating of 0 is none
    CHECK(playBand(1300, std::nullopt, 1850) == 1300);  // a chip's choice stands
    CHECK(playBand(0, std::nullopt, 1850) == 1800);
    CHECK(playBand(1234, std::nullopt, std::nullopt) == 1500);  // no band of Maia's: the one proposed
}

TEST_CASE("maia play: the way of playing and the band kept in play.json; an older file reads as an engine") {
    const ScratchDir dir("fcg-maia-play");
    // As the Play page wrote it before #129.
    std::ofstream(dir / "play.json") << R"({"engine": "Gaia 4.5.1", "elo": 1800, "colour": 1})";
    auto read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Engine);
    CHECK(read.band == 0);
    CHECK(read.elo == 1800);
    PlaySettings s;
    s.way  = PlayWay::Human;
    s.band = 1300;
    REQUIRE(writePlaySettings(dir, s));
    {
        std::ifstream in(dir / "play.json");
        const auto j = nlohmann::json::parse(in);
        CHECK(j.at("way") == "human");
        CHECK(j.at("band") == 1300);
    }
    read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Human);
    CHECK(read.band == 1300);

    // The ways' chips, in order, each with its text; the human-like one names its band.
    const auto ways = playWays();
    REQUIRE(ways.size() == 4);  // the fourth, leaving tactics (#216): engine_play_tests
    CHECK(ways[0].way == PlayWay::Engine);
    CHECK(std::string(ways[0].label) == "An engine");
    CHECK(ways[1].way == PlayWay::Human);
    CHECK(std::string(ways[1].label) == "Like a human");
    CHECK(std::string(playWayInfo(PlayWay::Human).text).find("Maia {0}") != std::string::npos);
    CHECK(ways[2].way == PlayWay::Practical);  // the practical chances (#129, part 2)
    CHECK(std::string(ways[2].label) == "For practical chances");
}

TEST_CASE("maia play: the practical chances' way in play.json, its strength's words and tag, a game kept with it") {
    const ScratchDir dir("fcg-practical-play");
    PlaySettings s;
    s.engine = "Gaia 4.5.1";
    s.way    = PlayWay::Practical;
    REQUIRE(writePlaySettings(dir, s));
    {
        std::ifstream in(dir / "play.json");
        CHECK(nlohmann::json::parse(in).at("way") == "practical");
    }
    CHECK(readPlaySettings(dir).way == PlayWay::Practical);
    // An engine's way, as before, and a human-like one's are written as before.
    s.way = PlayWay::Human;
    REQUIRE(writePlaySettings(dir, s));
    CHECK(readPlaySettings(dir).way == PlayWay::Human);

    // At full strength, its way said in the Strength tag: the record keeps its games apart from "full".
    const Strength practical{0, 0, 0, true};
    CHECK(practical.full());
    CHECK(strengthTag(practical) == "full, practical chances");
    CHECK(strengthText(practical) == "full strength, for practical chances");
    CHECK(strengthTag(Strength{}) == "full");  // as before

    // A game kept against it comes back with its way; one kept against an engine has no "practical", as before.
    KeptGame g;
    g.settings.way = PlayWay::Practical;
    g.engine       = "Gaia 4.5.1";
    g.strength     = practical;
    g.start_fen    = std::string(chess::constants::STARTPOS);
    g.moves        = {"e2e4"};
    g.clocks       = {GameClock{900, 10}, GameClock{900, 10}};
    REQUIRE(writeKeptGame(dir, g));
    auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength == practical);
    CHECK(read->settings.way == PlayWay::Practical);
    g.strength = {};
    REQUIRE(writeKeptGame(dir, g));
    {
        std::ifstream in(dir / "current.json");
        CHECK_FALSE(nlohmann::json::parse(in).contains("practical"));
    }
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK_FALSE(read->strength.practical);
}

TEST_CASE("maia play: its strength's words and tag, a game against it kept and read back") {
    const Strength maia{0, 0, 1500};
    CHECK_FALSE(maia.full());
    CHECK(strengthTag(maia) == "Maia 1500");
    CHECK(strengthText(maia).find("1500") != std::string::npos);
    CHECK(strengthTag(Strength{1800, 0}) == "UCI_Elo 1800");  // as before
    CHECK(Strength{}.full());

    const ScratchDir dir("fcg-maia-kept");
    KeptGame g;
    g.settings.way  = PlayWay::Human;
    g.settings.band = 1500;
    g.engine        = "Maia 1500";
    g.strength      = maia;
    g.start_fen     = std::string(chess::constants::STARTPOS);
    g.moves         = {"e2e4", "e7e5"};
    g.clocks        = {GameClock{300, 3}, GameClock{300, 3}};
    REQUIRE(writeKeptGame(dir, g));
    auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength == maia);
    CHECK(read->engine == "Maia 1500");
    CHECK(read->settings.way == PlayWay::Human);
    // A game kept against an engine has no band, as before.
    g.strength = {1800, 0};
    REQUIRE(writeKeptGame(dir, g));
    {
        std::ifstream in(dir / "current.json");
        CHECK_FALSE(nlohmann::json::parse(in).contains("maia"));
    }
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength.maia == 0);
}

TEST_CASE("maia play: the catalogue's networks, and the catalogue read the way an earlier version reads it") {
    const auto& c   = catalogue::builtInCatalogue();
    const auto* set = c.network("maia");
    REQUIRE(set);
    CHECK(set->repo == "CSSLab/maia-chess");
    CHECK(set->tag == "v1.0");
    CHECK(set->licence == "GPL-3.0");
    REQUIRE(set->files.size() == 9);
    CHECK(set->files.front().band == 1100);
    CHECK(set->files.back().band == 1900);
    CHECK(set->bytes() == 11573815);
    REQUIRE(set->band(1500));
    CHECK(set->band(1500)->size == 1258199);
    CHECK(set->band(1500)->sha256 == "35ab6f20421d59e1df3b17c5a5016947af4c6761368ef84044a9a9c7619a9a00");
    CHECK(set->url(*set->band(1500)) == "https://github.com/CSSLab/maia-chess/releases/download/v1.0/maia-1500.pb.gz");
    CHECK(maiaSet(c) == set);

    // The file as the repository has it, read again: its format is still 1, which an earlier version reads; the
    // networks are in a key of their own, which the engines' reading (unchanged since then) never looks at: the same
    // engines with the key and without it.
    std::ifstream in(test::sourcePath() / "gui" / "assets" / "engines.json", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = nlohmann::json::parse(text);
    CHECK(j.at("format") == 1);
    REQUIRE(j.contains("networks"));
    j.erase("networks");
    j.erase("networks_about");
    const auto without = catalogue::parseCatalogue(j.dump());
    const auto with    = catalogue::parseCatalogue(text);
    REQUIRE(without);
    REQUIRE(with);
    REQUIRE(without->engines.size() == with->engines.size());
    for (std::size_t i = 0; i < with->engines.size(); ++i) {
        CHECK(with->engines[i].id == without->engines[i].id);
        CHECK(with->engines[i].name == without->engines[i].name);
        CHECK(with->engines[i].files.size() == without->engines[i].files.size());
    }
    CHECK(without->networks.empty());
    CHECK(with->networks.size() == 1);

    // A set that cannot be read is left out, the engines read all the same.
    j                                      = nlohmann::json::parse(text);
    j["networks"][0]["files"][0]["sha256"] = "not a hash";
    const auto damaged                     = catalogue::parseCatalogue(j.dump());
    REQUIRE(damaged);
    CHECK(damaged->engines.size() == with->engines.size());
    CHECK(damaged->networks.empty());
    j                        = nlohmann::json::parse(text);
    j["networks"][0]["repo"] = "../../x";
    CHECK(catalogue::parseCatalogue(j.dump())->networks.empty());
    j                                     = nlohmann::json::parse(text);
    j["networks"][0]["files"][1]["asset"] = "../maia.pb.gz";
    CHECK(catalogue::parseCatalogue(j.dump())->networks.empty());
}

TEST_CASE("maia play: the networks downloaded, each checked against the catalogue's SHA-256, kept in the profile") {
    const ScratchDir profile("fcg-maia-download");
    const std::string good = "the network of 1100", other = "the network of 1200";
    const auto hash = [](const std::string& bytes) { return sha256Hex(bytes); };
    std::atomic<int> asked{0};
    ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        ++asked;
        const auto& body = head.find("1100") != std::string::npos ? good : other;
        c.sendAll(fmt::format("HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}", body.size(), body));
    });
    REQUIRE(server.ok());
    catalogue::NetworkSet set;
    set.id    = "maia";
    set.repo  = "CSSLab/maia-chess";
    set.tag   = "v1.0";
    set.files = {{1100, "maia-1100.pb.gz", good.size(), hash(good)},
                 {1200, "maia-1200.pb.gz", other.size(), std::string(64, '0')}};  // a hash the file does not have
    const auto url_of = [&](const catalogue::NetworkFile& f) {
        return fmt::format("http://127.0.0.1:{}/{}", server.port(), f.asset);
    };
    NetworksProgress progress;
    const std::array<int, 2> both = {1100, 1200};
    auto got                      = downloadMaia(profile, set, both, &progress, nullptr, url_of);
    CHECK_FALSE(got.ok);  // the second differs from its hash: removed
    CHECK(got.bands == std::vector<int>{1100});
    CHECK(fs::exists(maiaFile(profile, 1100)));
    CHECK_FALSE(fs::exists(maiaFile(profile, 1200)));
    CHECK(maiaBands(profile) == std::vector<int>{1100});
    CHECK(maiaPresent(profile, 1100));
    CHECK(maiaBytes(profile) == good.size());
    CHECK(progress.total == good.size() + other.size());
    // Its right hash: the one missing asked alone.
    set.files[1].sha256 = hash(other);
    asked               = 0;
    got                 = downloadMaia(profile, set, both, &progress, nullptr, url_of);
    CHECK(got.ok);
    CHECK(got.bands == std::vector<int>{1100, 1200});
    CHECK(asked == 1);
    CHECK(maiaBands(profile) == std::vector<int>{1100, 1200});
    // A band the catalogue has not: nothing asked.
    const std::array<int, 1> none = {1500};
    got                           = downloadMaia(profile, set, none, nullptr, nullptr, url_of);
    CHECK_FALSE(got.ok);
    CHECK(got.error.find("1500") != std::string::npos);
    // Removed, as the picker's card does it.
    std::string error;
    REQUIRE(removeMaiaNetworks(profile, error));
    CHECK(maiaBands(profile).empty());
    CHECK_FALSE(maiaNetwork(profile, 1100, &error));
    CHECK(error.find("not in the profile") != std::string::npos);
}

TEST_CASE("maia play: the draw it takes, the pause before its move, its move and outcome from a network") {
    // Clearly worse for a player of its band, or not better once 20 moves are played.
    CHECK(maiaAcceptsDraw(0.20f, 0.20f, 0.60f, 10));
    CHECK_FALSE(maiaAcceptsDraw(0.40f, 0.20f, 0.40f, 10));
    CHECK(maiaAcceptsDraw(0.40f, 0.20f, 0.40f, 40));
    CHECK(maiaAcceptsDraw(0.42f, 0.20f, 0.38f, 40));
    CHECK_FALSE(maiaAcceptsDraw(0.50f, 0.20f, 0.30f, 40));
    // A second, a fortieth of its time when that is less.
    CHECK(inProcessPause(std::nullopt) == 1000ms);
    CHECK(inProcessPause(60000) == 1000ms);
    CHECK(inProcessPause(10000) == 250ms);
    CHECK(inProcessPause(0) == 0ms);
    CHECK(inProcessPause(-50) == 0ms);

    const auto net = tinyNet();
    const chess::Board start;
    const auto move = maiaMove(*net, start, {});
    REQUIRE(move);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, start);
    CHECK(std::find(legal.begin(), legal.end(), chess::uci::uciToMove(start, move->uci)) != legal.end());
    REQUIRE(move->wdl);
    CHECK((*move->wdl)[0] + (*move->wdl)[1] + (*move->wdl)[2] == doctest::Approx(1000).epsilon(0.01));
    CHECK(maiaMove(*net, start, {})->uci == move->uci);  // the same every time
    // No move in a position that has none.
    CHECK_FALSE(maiaMove(*net, chess::Board("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"), {}));
}

TEST_CASE("maia play: a game against it played by the game loop to its end, its move after its pause, its tags") {
    // Black (the network) has one move, 1…h6; then the user mates: 2.Rg8#.
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Maia 1500";
    setup.first_clock  = {10, 0};
    setup.second_clock = {10, 0};
    setup.fen          = "7k/5K1p/8/7P/8/8/2B5/6R1 b - - 0 1";
    setup.human        = 0;
    setup.tags         = {{"Strength", strengthTag(Strength{0, 0, 1500})}};
    const auto net     = tinyNet();
    setup.in_process   = [net](const chess::Board& start, std::span<const chess::Move> moves) {
        return maiaMove(*net, start, moves);
    };
    EngineEntry you, maia;
    you.name  = "You";
    maia.name = "Maia 1500";  // no program: computed in the program
    std::string error;
    BoardMatch match;
    const int before = boardThreads();
    REQUIRE_MESSAGE(match.start(you, maia, setup, {}, error), error);
    CHECK(boardThreads() == before + 1);  // one thread
    auto state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    REQUIRE(state.current.moves.size() == 1);
    CHECK(state.current.moves[0].san == "h6");
    CHECK_FALSE(state.current.moves[0].wdl);  // kept back while the user plays
    match.play("g1g8");
    state = waitFor(match, [](const auto& s) { return !s.running; });
    match.reap();
    CHECK(boardThreads() == before);
    REQUIRE(state.finished.size() == 1);
    const auto& game = state.finished[0];
    CHECK(game.result == "1-0");
    CHECK(game.final_comment == "checkmate");
    CHECK(game.header("Black") == "Maia 1500");
    CHECK(game.header("Strength") == "Maia 1500");
    REQUIRE(game.moves.size() == 2);
    CHECK(game.moves[0].wdl.has_value());  // the finished game has its outcome
    // Its clock charged for what it took, its pause (a fortieth of its 10 s) included.
    CHECK(game.moves[0].time_ms >= 200);
    CHECK(game.moves[0].time_ms < 5000);

    // A draw offered: it answers with its move, as the network's outcome says (here, a stand-in that takes it).
    setup.fen        = std::string(chess::constants::STARTPOS);
    setup.in_process = [](const chess::Board& start, std::span<const chess::Move> moves) {
        chess::Board board = start;
        for (const auto& m : moves) board.makeMove<true>(m);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        BoardMatchSetup::InProcessMove out;
        out.uci        = chess::uci::moveToUci(legal[0]);
        out.takes_draw = true;
        return std::optional<BoardMatchSetup::InProcessMove>(out);
    };
    BoardMatch draw;
    REQUIRE_MESSAGE(draw.start(you, maia, setup, {}, error), error);
    state = waitFor(draw, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    draw.offerDraw();
    draw.play("e2e4");
    state = waitFor(draw, [](const auto& s) { return !s.running; });
    draw.reap();
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].result == "1/2-1/2");
    CHECK(state.finished[0].final_comment == "draw by agreement");
    CHECK(state.finished[0].moves.size() == 1);
}
