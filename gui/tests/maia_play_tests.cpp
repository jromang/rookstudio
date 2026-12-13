// The human-like opponent (#129; Maia-3 in place of Maia 1 since #252, maia_play.hpp): the rating proposed from the
// user's ratings and the one told of its opponent; the way of playing and the rating kept in play.json (a band of
// Maia 1 read as that rating, an older file read the same); the strength's words, tag and name, the model said; a game
// kept and read back, games.jsonl's lines; the catalogue's Maia-3 models and their Hugging Face addresses, and the
// catalogue read the way preview 15 reads it (Maia 1's networks found there, Maia-3's left out); a model's download
// checked against the catalogue's SHA-256, the largest one playing; Maia 1's networks found and moved to the trash; the
// thinking time's rule; the draw it takes, its move drawn as players of its rating play (#252) from a seed of the
// game's, how sure it is; and games against it played by the game loop to their end, with networks the test writes
// itself (the published ones are never needed).

#include <doctest/doctest.hpp>

#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <regex>
#include <thread>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "board_game.hpp"
#include "engine_catalogue.hpp"
#include "engine_play.hpp"
#include "machines.hpp"
#include "maia3_net.hpp"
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

// A network of Maia-3's model, written by the test.
std::string tinyFile(int layers = 2, uint32_t seed = 1) {
    fcg::test::TinyMaia3 spec;
    spec.layers = layers;
    spec.seed   = seed;
    return fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec));
}

std::shared_ptr<const study::Maia3Net> tinyNet() {
    std::string error;
    auto net = study::Maia3Net::read(tinyFile(), error);
    REQUIRE_MESSAGE(net, error);
    return std::make_shared<const study::Maia3Net>(std::move(*net));
}

// The catalogue's networks as preview 15 (v0.7.0-preview.15, gui/src/engine_catalogue.cpp, networkSetOf()) reads
// them: a set needs an id, a name, a repository "owner/name", a licence, a release's tag; each file a band (a number
// above 0, each once), a file name, a size and a SHA-256; a set that misses any is left out, the engines kept; the
// first set of an id kept. Its sets' ids and their bands, as its maiaSet() finds the one called "maia".
std::map<std::string, std::vector<int>> preview15Networks(const nlohmann::json& j) {
    const auto text = [](const nlohmann::json& o, const char* key) {
        const auto it = o.find(key);
        return it != o.end() && it->is_string() ? it->get<std::string>() : std::string();
    };
    const auto number = [](const nlohmann::json& o, const char* key) -> uint64_t {
        const auto it = o.find(key);
        return it != o.end() && it->is_number_unsigned() ? it->get<uint64_t>() : 0;
    };
    const std::regex id("[a-z0-9-]{1,40}"), repo("[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+"), asset("[A-Za-z0-9_.-]{1,100}"),
        hex("[0-9a-f]{64}");
    std::map<std::string, std::vector<int>> out;
    const auto networks = j.find("networks");
    if (networks == j.end() || !networks->is_array()) return out;
    for (const auto& n : *networks) {
        if (!n.is_object()) continue;
        const auto set_id = text(n, "id");
        if (!std::regex_match(set_id, id) || text(n, "name").empty() || !std::regex_match(text(n, "repo"), repo) ||
            text(n, "repo").find("..") != std::string::npos || text(n, "licence").empty() ||
            !std::regex_match(text(n, "tag"), asset))
            continue;
        const auto files = n.find("files");
        if (files == n.end() || !files->is_array() || files->empty()) continue;
        std::vector<int> bands;
        bool whole = true;
        for (const auto& f : *files) {
            const auto band = f.is_object() ? f.find("band") : f.end();
            if (!f.is_object() || band == f.end() || !band->is_number_unsigned() || band->get<uint64_t>() == 0 ||
                !std::regex_match(text(f, "asset"), asset) || number(f, "size") == 0 ||
                !std::regex_match(text(f, "sha256"), hex) ||
                std::find(bands.begin(), bands.end(), band->get<int>()) != bands.end()) {
                whole = false;
                break;
            }
            bands.push_back(band->get<int>());
        }
        if (whole && !out.contains(set_id)) out[set_id] = bands;
    }
    return out;
}

}  // namespace

TEST_CASE("maia play: the rating proposed, by 50 from 600 to 2600, from the user's ratings; its opponent's") {
    CHECK(maiaRating(1540) == 1550);
    CHECK(maiaRating(1524) == 1500);
    CHECK(maiaRating(1525) == 1550);  // half way: up
    CHECK(maiaRating(400) == 600);
    CHECK(maiaRating(3100) == 2600);
    CHECK(proposedMaiaRating(std::nullopt, std::nullopt) == 1500);
    CHECK(proposedMaiaRating(std::nullopt, 1712) == 1700);
    CHECK(proposedMaiaRating(1180, 1712) == 1200);
    CHECK(proposedMaiaRating(0, 1312) == 1300);  // a rating of 0 is none
    CHECK(proposedMaiaRating(450, std::nullopt) == 600);
    // The one chosen stands; 0 is none chosen. A band of Maia 1 chosen before reads as that rating.
    CHECK(playMaiaRating(1300, std::nullopt, 1850) == 1300);
    CHECK(playMaiaRating(2250, std::nullopt, 1850) == 2250);
    CHECK(playMaiaRating(0, std::nullopt, 1850) == 1850);
    CHECK(playMaiaRating(1234, std::nullopt, std::nullopt) == 1250);
    // Its opponent's (point 5): the user's rating against engines, else Lichess rapid, else its own; as it is.
    CHECK(maiaOpponentRating(1544, 1712, 1500) == 1544);
    CHECK(maiaOpponentRating(std::nullopt, 1712, 1500) == 1712);
    CHECK(maiaOpponentRating(std::nullopt, std::nullopt, 1450) == 1450);
    CHECK(maiaOpponentRating(0, 0, 1450) == 1450);
}

TEST_CASE("maia play: the way of playing and the rating kept in play.json; a band of Maia 1 read as that rating") {
    const ScratchDir dir("fcg-maia-play");
    // As the Play page wrote it before #129.
    std::ofstream(dir / "play.json") << R"({"engine": "Gaia 4.5.1", "elo": 1800, "colour": 1})";
    auto read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Engine);
    CHECK(read.band == 0);
    CHECK(read.elo == 1800);
    // As it wrote it with Maia 1 (#129): the band chosen is the rating Maia-3 plays at.
    std::ofstream(dir / "play.json") << R"({"engine": "Gaia 4.5.1", "way": "human", "band": 1400})";
    read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Human);
    CHECK(read.band == 1400);
    CHECK(playMaiaRating(read.band, 1620, std::nullopt) == 1400);
    // A rating of Maia-3's, kept under the same key.
    PlaySettings s;
    s.way  = PlayWay::Human;
    s.band = 2350;
    REQUIRE(writePlaySettings(dir, s));
    {
        std::ifstream in(dir / "play.json");
        const auto j = nlohmann::json::parse(in);
        CHECK(j.at("way") == "human");
        CHECK(j.at("band") == 2350);
    }
    read = readPlaySettings(dir);
    CHECK(read.way == PlayWay::Human);
    CHECK(read.band == 2350);

    // The ways' chips, in order, each with its text; the human-like one names Maia-3.
    const auto ways = playWays();
    REQUIRE(ways.size() == 4);  // the fourth, leaving tactics (#216): engine_play_tests
    CHECK(ways[0].way == PlayWay::Engine);
    CHECK(std::string(ways[0].label) == "An engine");
    CHECK(ways[1].way == PlayWay::Human);
    CHECK(std::string(ways[1].label) == "Like a human");
    CHECK(std::string(playWayInfo(PlayWay::Human).text).find("Maia-3") != std::string::npos);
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

TEST_CASE("maia play: its strength's words, tag and name, the model said; a game kept, one of Maia 1 read as before") {
    const Strength maia{0, 0, 1500, false, "5M"};
    CHECK_FALSE(maia.full());
    CHECK(strengthTag(maia) == "Maia-3 5M 1500");
    CHECK(strengthTag(Strength{0, 0, 2250, false, "23M"}) == "Maia-3 23M 2250");
    CHECK(strengthTag(Strength{0, 0, 1500}) == "Maia-3 1500");  // no model known
    CHECK(strengthText(maia).find("1500") != std::string::npos);
    CHECK(maiaName(1500) == "Maia-3 1500");
    CHECK(strengthTag(Strength{1800, 0}) == "UCI_Elo 1800");  // as before
    CHECK(Strength{}.full());
    // The tally's key: a rating's games together whichever model played them; Maia 1's apart.
    CHECK(levelKey("Maia-3 5M 1500") == "Maia-3 1500");
    CHECK(levelKey("Maia-3 23M 1500") == "Maia-3 1500");
    CHECK(levelKey("Maia-3 1500") == "Maia-3 1500");
    CHECK(levelKey("Maia 1500") == "Maia 1500");
    CHECK(levelKey("UCI_Elo 1800") == "UCI_Elo 1800");

    const ScratchDir dir("fcg-maia-kept");
    KeptGame g;
    g.settings.way  = PlayWay::Human;
    g.settings.band = 1500;
    g.engine        = "Maia-3 1500";
    g.strength      = maia;
    g.start_fen     = std::string(chess::constants::STARTPOS);
    g.moves         = {"e2e4", "e7e5"};
    g.clocks        = {GameClock{300, 3}, GameClock{300, 3}};
    REQUIRE(writeKeptGame(dir, g));
    {
        std::ifstream in(dir / "current.json");
        const auto j = nlohmann::json::parse(in);
        CHECK(j.at("maia") == 1500);
        CHECK(j.at("maia_model") == "5M");
    }
    auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength == maia);
    CHECK(read->engine == "Maia-3 1500");
    CHECK(read->settings.way == PlayWay::Human);
    // A game kept against Maia 1 (#129): its band, no model; it goes on with Maia-3 at that rating.
    {
        std::ifstream in(dir / "current.json");
        auto j = nlohmann::json::parse(in);
        j.erase("maia_model");
        j["engine"] = "Maia 1500";
        std::ofstream(dir / "current.json") << j.dump();
    }
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength.maia == 1500);
    CHECK(read->strength.maia_model.empty());
    CHECK(read->engine == "Maia 1500");
    // A game kept against an engine has neither, as before.
    g.strength = {1800, 0};
    REQUIRE(writeKeptGame(dir, g));
    {
        std::ifstream in(dir / "current.json");
        const auto j = nlohmann::json::parse(in);
        CHECK_FALSE(j.contains("maia"));
        CHECK_FALSE(j.contains("maia_model"));
    }
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength.maia == 0);
}

TEST_CASE("maia play: games.jsonl gets the model; Maia 1's lines read the same; a rating's games tallied together") {
    const ScratchDir dir("fcg-maia-record");
    // A line of Maia 1's (#129), as it was written.
    {
        std::ofstream out(dir / "games.jsonl");
        out << R"({"at":1765000000,"engine":"Maia 1500","strength":"Maia 1500","openings":"own","white":true,)"
            << R"("result":"1-0","termination":"checkmate","plies":41,"takebacks":0,"hints":0,"aids":false,)"
            << R"("handicap":"","key":"k1","final_fen":"","database":""})" << '\n';
    }
    PlayedGame g;
    g.at       = 1766000000;
    g.engine   = maiaName(1500);
    g.strength = strengthTag(Strength{0, 0, 1500, false, "5M"});
    g.model    = "5M";
    g.white    = false;
    g.result   = "1-0";
    appendPlayedGame(dir, g);
    g.at       = 1766000100;
    g.strength = strengthTag(Strength{0, 0, 1500, false, "23M"});
    g.model    = "23M";
    g.result   = "0-1";
    appendPlayedGame(dir, g);
    // The lines: the model only on Maia-3's.
    std::ifstream in(dir / "games.jsonl");
    std::vector<nlohmann::json> lines;
    for (std::string line; std::getline(in, line);) lines.push_back(nlohmann::json::parse(line));
    REQUIRE(lines.size() == 3);
    CHECK_FALSE(lines[0].contains("model"));
    CHECK(lines[1].at("model") == "5M");
    CHECK(lines[1].at("strength") == "Maia-3 5M 1500");
    CHECK(lines[2].at("model") == "23M");
    const auto games = readPlayedGames(dir);
    REQUIRE(games.size() == 3);
    CHECK(games[0].engine == "Maia 1500");
    CHECK(games[0].strength == "Maia 1500");
    CHECK(games[0].model.empty());
    CHECK(games[1].model == "5M");
    // Against Maia-3 at 1500: both models' games; Maia 1's apart.
    const auto three = playTally(games, maiaName(1500), strengthTag(Strength{0, 0, 1500, false, "5M"}));
    CHECK(three.games == 2);
    CHECK(three.won == 1);
    CHECK(three.lost == 1);
    const auto one = playTally(games, "Maia 1500", "Maia 1500");
    CHECK(one.games == 1);
}

TEST_CASE("maia play: the catalogue's Maia-3 models and their Hugging Face addresses; Maia 1's set left out here") {
    const auto& c   = catalogue::builtInCatalogue();
    const auto* set = c.network("maia3");
    REQUIRE(set);
    CHECK(set->name == "Maia-3");
    CHECK(set->host == "huggingface");
    CHECK(set->licence == "AGPL-3.0");
    CHECK(set->authors == "CSSLab, University of Toronto");
    REQUIRE(set->files.size() == 2);
    const auto* five = set->model("5M");
    REQUIRE(five);
    CHECK(&set->files.front() == five);  // the smallest first: the one offered
    CHECK(maia3Default(*set) == five);
    CHECK(five->asset == "maia3-5m.pt");
    CHECK(five->size == 20968049);
    CHECK(five->sha256 == "ba14208b2992d85502f5fb501934abf6aaaeb355e9f3fdf90e326911f562524f");
    CHECK(five->repo == "UofTCSSLab/Maia3-5M");
    CHECK(five->revision == "b6559de2398d7140b985f28fd2c19fb5e47ddabe");
    CHECK(set->url(*five) ==
          "https://huggingface.co/UofTCSSLab/Maia3-5M/resolve/b6559de2398d7140b985f28fd2c19fb5e47ddabe/maia3-5m.pt");
    const auto* big = set->model("23M");
    REQUIRE(big);
    CHECK(big->size == 91799307);
    CHECK(big->sha256 == "bce6cd1af5f0399ac7eed33fabb7a6a2ef6193662c2740f262bf93af7bfb3569");
    CHECK(set->url(*big) ==
          "https://huggingface.co/UofTCSSLab/Maia3-23M/resolve/51a0145a8178046f7de23119160b136672deeb2b/maia3-23m.pt");
    CHECK(set->source() == "huggingface.co/UofTCSSLab");
    CHECK_FALSE(set->band(0));  // no band: a model
    CHECK(maia3Set(c) == set);
    // Maia 1's set stays in the file for the programs before, marked: this one leaves it out.
    CHECK_FALSE(c.network("maia"));
    // An empty catalogue (the profile's, not read yet): the program's own.
    CHECK(maia3Set(catalogue::Catalogue{}) == set);

    // A set that cannot be read is left out, the engines read all the same.
    std::ifstream in(test::sourcePath() / "gui" / "assets" / "engines.json", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto with = catalogue::parseCatalogue(text);
    REQUIRE(with);
    CHECK(with->networks.size() == 1);
    const auto damaged = [&](const std::function<void(nlohmann::json&)>& change) {
        auto j = nlohmann::json::parse(text);
        for (auto& n : j["networks"])
            if (n.at("id") == "maia3") change(n);
        const auto c2 = catalogue::parseCatalogue(j.dump());
        REQUIRE(c2);
        CHECK(c2->engines.size() == with->engines.size());
        return c2->network("maia3") == nullptr;
    };
    CHECK(damaged([](nlohmann::json& n) { n["files"][0]["sha256"] = "not a hash"; }));
    CHECK(damaged([](nlohmann::json& n) { n["files"][0]["revision"] = "main"; }));  // a commit, not a branch
    CHECK(damaged([](nlohmann::json& n) { n["files"][1]["repo"] = "../../x"; }));
    CHECK(damaged([](nlohmann::json& n) { n["files"][1]["asset"] = "../maia3.pt"; }));
    CHECK(damaged([](nlohmann::json& n) { n["files"][1]["model"] = "5M"; }));  // twice
    CHECK(damaged([](nlohmann::json& n) { n["host"] = "example.com"; }));
    CHECK_FALSE(damaged([](nlohmann::json& n) { n["authors"] = 3; }));  // its authors unsaid: read all the same
}

TEST_CASE("maia play: the catalogue as preview 15 reads it: Maia 1's networks found, Maia-3's left out cleanly") {
    // The file as the repository has it, which preview 15 reads from main (CATALOGUE_URL): its format is still 1, its
    // engines unchanged, the networks in a key of their own.
    std::ifstream in(test::sourcePath() / "gui" / "assets" / "engines.json", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = nlohmann::json::parse(text);
    CHECK(j.at("format") == 1);
    // Preview 15's reading of the networks: Maia 1's set whole, under the id it looks for; Maia-3's set, which it
    // cannot read (no repository, no band), left out alone.
    const auto seen = preview15Networks(j);
    REQUIRE(seen.contains("maia"));
    CHECK(seen.at("maia") == std::vector<int>{1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800, 1900});
    CHECK_FALSE(seen.contains("maia3"));
    CHECK(seen.size() == 1);
    // Maia 1's files as they were: GitHub's release, the same sizes and hashes.
    const nlohmann::json* maia1 = nullptr;
    for (const auto& n : j.at("networks"))
        if (n.at("id") == "maia") maia1 = &n;
    REQUIRE(maia1);
    CHECK(maia1->at("repo") == "CSSLab/maia-chess");
    CHECK(maia1->at("tag") == "v1.0");
    CHECK(maia1->at("replaced_by") == "maia3");
    CHECK(maia1->at("files").size() == 9);
    CHECK(maia1->at("files")[4].at("asset") == "maia-1500.pb.gz");
    CHECK(maia1->at("files")[4].at("sha256") == "35ab6f20421d59e1df3b17c5a5016947af4c6761368ef84044a9a9c7619a9a00");
    // The engines read the same with the networks and without them.
    j.erase("networks");
    j.erase("networks_about");
    const auto without = catalogue::parseCatalogue(j.dump());
    const auto with    = catalogue::parseCatalogue(text);
    REQUIRE(without);
    REQUIRE(with);
    REQUIRE(without->engines.size() == with->engines.size());
    for (std::size_t i = 0; i < with->engines.size(); ++i) CHECK(with->engines[i].id == without->engines[i].id);
    CHECK(without->networks.empty());
}

TEST_CASE(
    "maia play: a model downloaded, checked against the catalogue's SHA-256, kept in the profile; the largest plays") {
    const ScratchDir profile("fcg-maia-download");
    const std::string small = tinyFile(2), large = tinyFile(3, 7);
    REQUIRE(large.size() > small.size());
    std::atomic<int> asked{0};
    std::string asked_for;
    std::mutex mutex;
    ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        ++asked;
        {
            std::lock_guard lock(mutex);
            asked_for = head.substr(0, head.find("\r\n"));
        }
        const auto& body = head.find("small.pt") != std::string::npos ? small : large;
        c.sendAll(fmt::format("HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}", body.size(), body));
    });
    REQUIRE(server.ok());
    catalogue::NetworkSet set;
    set.id      = "maia3";
    set.name    = "Maia-3";
    set.host    = "huggingface";
    set.licence = "AGPL-3.0";
    set.files   = {
        {0, "small.pt", small.size(), sha256Hex(small), "5M", "UofTCSSLab/Maia3-5M", std::string(40, 'a')},
        {0, "large.pt", large.size(), std::string(64, '0'), "23M", "UofTCSSLab/Maia3-23M", std::string(40, 'b')}};
    const auto url_of = [&](const catalogue::NetworkFile& f) {
        return fmt::format("http://127.0.0.1:{}/{}/resolve/{}/{}", server.port(), f.repo, f.revision, f.asset);
    };
    // None yet: said, nothing to play.
    std::string error;
    CHECK_FALSE(maia3Used(profile));
    CHECK_FALSE(maia3Network(profile, &error));
    CHECK(error.find("not in the profile") != std::string::npos);
    // The smaller one.
    DownloadProgress progress;
    auto got = downloadMaia3(profile, set, set.files[0], &progress, nullptr, url_of);
    CHECK_MESSAGE(got.ok, got.error);
    CHECK(got.model == "5M");
    {
        std::lock_guard lock(mutex);
        CHECK(asked_for.find("/UofTCSSLab/Maia3-5M/resolve/" + std::string(40, 'a') + "/small.pt") !=
              std::string::npos);
    }
    CHECK(fs::file_size(maia3File(profile, set.files[0])) == small.size());
    REQUIRE(maia3Models(profile, set).size() == 1);
    CHECK(maia3Models(profile, set).front()->model == "5M");
    REQUIRE(maia3Used(profile));
    CHECK(maia3Used(profile)->filename() == "small.pt");
    const auto first = maia3Network(profile);
    REQUIRE(first);
    CHECK(first->layers() == 2);
    CHECK(maia3Network(profile) == first);  // read once
    // Asked again: there already, nothing asked.
    asked = 0;
    got   = downloadMaia3(profile, set, set.files[0], nullptr, nullptr, url_of);
    CHECK(got.ok);
    CHECK(asked == 0);
    // The larger one, its file differing from its hash: removed, the smaller one still plays.
    got = downloadMaia3(profile, set, set.files[1], nullptr, nullptr, url_of);
    CHECK_FALSE(got.ok);
    CHECK_FALSE(fs::exists(maia3File(profile, set.files[1])));
    CHECK(maia3Used(profile)->filename() == "small.pt");
    // Its right hash: the largest downloaded plays.
    set.files[1].sha256 = sha256Hex(large);
    got                 = downloadMaia3(profile, set, set.files[1], nullptr, nullptr, url_of);
    CHECK_MESSAGE(got.ok, got.error);
    CHECK(maia3Models(profile, set).size() == 2);
    CHECK(maia3Used(profile)->filename() == "large.pt");
    const auto second = maia3Network(profile);
    REQUIRE(second);
    CHECK(second->layers() == 3);
    // What a download left half done is not a network.
    std::ofstream(maia3Folder(profile) / "huge.pt.part", std::ios::binary) << std::string(1 << 20, 'x');
    CHECK(maia3Used(profile)->filename() == "large.pt");
}

TEST_CASE("maia play: Maia 1's networks found and listed for removal, then moved to the trash") {
    const ScratchDir profile("fcg-maia1-networks");
    CHECK(maia1Networks(profile).empty());
    std::string error;
    CHECK(removeMaia1Networks(profile, error, [](const fs::path&, std::string&) { return false; }));  // nothing
    fs::create_directories(maia1Folder(profile));
    std::ofstream(maia1Folder(profile) / "maia-1500.pb.gz", std::ios::binary) << std::string(1258, 'm');
    std::ofstream(maia1Folder(profile) / "maia-1100.pb.gz", std::ios::binary) << std::string(1313, 'm');
    std::ofstream(maia1Folder(profile) / "maia-1900.pb.gz.part", std::ios::binary) << std::string(40, 'm');
    const auto found = maia1Networks(profile);
    REQUIRE(found.size() == 3);
    CHECK(found[0].file.filename() == "maia-1100.pb.gz");
    CHECK(found[0].bytes == 1313);
    CHECK(found[1].file.filename() == "maia-1500.pb.gz");
    CHECK(found[2].file.filename() == "maia-1900.pb.gz.part");
    CHECK(found[2].bytes == 40);
    // The trash refusing: they stay, and why is said with the folder.
    CHECK_FALSE(removeMaia1Networks(profile, error, [](const fs::path&, std::string& why) {
        why = "no trash here";
        return false;
    }));
    CHECK(error.find("no trash here") != std::string::npos);
    CHECK(error.find(maia1Folder(profile).string()) != std::string::npos);
    CHECK(maia1Networks(profile).size() == 3);
    // Taken: the folder goes there whole, Maia-3's folder untouched.
    fs::create_directories(maia3Folder(profile));
    std::ofstream(maia3Folder(profile) / "maia3-5m.pt", std::ios::binary) << tinyFile();
    const auto trash = profile / "trash";
    fs::create_directories(trash);
    REQUIRE(removeMaia1Networks(profile, error, [&](const fs::path& p, std::string& why) {
        std::error_code ec;
        fs::rename(p, trash / p.filename(), ec);
        why = ec.message();
        return !ec;
    }));
    CHECK(maia1Networks(profile).empty());
    CHECK_FALSE(fs::exists(maia1Folder(profile)));
    CHECK(fs::exists(trash / "maia" / "maia-1500.pb.gz"));
    CHECK(fs::exists(maia3Folder(profile) / "maia3-5m.pt"));
}

TEST_CASE("maia play: its thinking time, budget by difficulty by spread, at most a quarter of its clock") {
    // The difficulty: 0.1 sure of its move, 1.7 when nothing stands out; 0.4 times that in the first six moves.
    CHECK(humanThinkDifficulty(1.0, 10) == doctest::Approx(0.1));
    CHECK(humanThinkDifficulty(0.0, 10) == doctest::Approx(1.7));
    CHECK(humanThinkDifficulty(0.75, 10) == doctest::Approx(0.3));  // 0.1 + 1.6 x 0.25^1.5
    CHECK(humanThinkDifficulty(0.0, 6) == doctest::Approx(0.68));
    CHECK(humanThinkDifficulty(0.0, 7) == doctest::Approx(1.7));
    CHECK(humanThinkDifficulty(1.5, 10) == doctest::Approx(0.1));  // held to 0..1
    CHECK(humanThinkDifficulty(-1.0, 10) == doctest::Approx(1.7));
    // 15 + 10 at its start: the time over 30 moves and 0.8 of the increment, 38 s, times the difficulty and spread.
    const GameClock rapid{900, 10};
    CHECK(humanThinkMs(rapid, 0, 900000, 1.0, 10, 1.0) == 3800);
    CHECK(humanThinkMs(rapid, 0, 900000, 0.0, 10, 1.0) == 64600);
    CHECK(humanThinkMs(rapid, 0, 900000, 0.75, 10, 1.0) == 11400);
    CHECK(humanThinkMs(rapid, 0, 900000, 0.0, 3, 1.0) == 25840);   // the opening
    CHECK(humanThinkMs(rapid, 0, 900000, 0.0, 10, 0.5) == 32300);  // the spread, both ways
    CHECK(humanThinkMs(rapid, 0, 900000, 0.0, 10, 1.5) == 96900);
    // Short of time: a quarter of its clock at most.
    CHECK(humanThinkMs(rapid, 30, 20000, 0.0, 40, 1.5) == 5000);
    CHECK(humanThinkMs(rapid, 30, 20000, 1.0, 40, 1.0) == 866);  // (20000 / 30 + 8000) x 0.1
    CHECK(humanThinkMs(rapid, 30, 0, 0.0, 40, 1.0) == 0);
    CHECK(humanThinkMs(rapid, 30, -500, 0.0, 40, 1.0) == 0);
    // Periods: the moves to go in the period; the last moves of one, a quarter of the clock again.
    GameClock classical{5400, 0};
    classical.moves = 40;
    classical.more  = {{0, 1800, 30}};
    CHECK(humanThinkMs(classical, 0, 5400000, 1.0, 10, 1.0) == 13500);   // 5400 s / 40 x 0.1
    CHECK(humanThinkMs(classical, 38, 600000, 0.0, 39, 1.0) == 150000);  // 600 s / 2 x 1.7, held to 150 s
    CHECK(humanThinkMs(classical, 40, 1800000, 1.0, 41, 1.0) == 8400);   // (1800 s / 30 + 24 s) x 0.1
    // A delay counts as an increment.
    GameClock delay{300, 5};
    delay.delay = true;
    CHECK(humanThinkMs(delay, 0, 300000, 1.0, 10, 1.0) == 1400);  // (300 s / 30 + 4 s) x 0.1
    // A fixed time a move: 0.6 of it, never more than it.
    CHECK(humanThinkMs(fixedClock(10), 5, 10000, 1.0, 10, 1.0) == 600);
    CHECK(humanThinkMs(fixedClock(10), 5, 10000, 0.0, 10, 1.0) == 10000);  // 6 s x 1.7, held to 10 s
    // No clock: a budget of 3 s, 20 s at most.
    CHECK(humanThinkMs(noClock(), 0, 0, 1.0, 10, 1.0) == 300);
    CHECK(humanThinkMs(noClock(), 0, 0, 0.0, 10, 1.5) == 7650);
    CHECK(humanThinkMs(noClock(), 0, 0, 0.0, 10, 5.0) == 20000);
}

TEST_CASE("maia play: the draw it takes, its move, how sure it is and its outcome from a network") {
    // Clearly worse for a player of its rating, or not better once 20 moves are played.
    CHECK(maiaAcceptsDraw(0.20f, 0.20f, 0.60f, 10));
    CHECK_FALSE(maiaAcceptsDraw(0.40f, 0.20f, 0.40f, 10));
    CHECK(maiaAcceptsDraw(0.40f, 0.20f, 0.40f, 40));
    CHECK(maiaAcceptsDraw(0.42f, 0.20f, 0.38f, 40));
    CHECK_FALSE(maiaAcceptsDraw(0.50f, 0.20f, 0.30f, 40));

    const auto net = tinyNet();
    const chess::Board start;
    const auto eval = net->evaluate(start, {}, 1500, 1620);
    REQUIRE(eval.moves.size() == 20);
    // Its move drawn with the uniform given, at temperature 1: 0 its most probable move, just under 1 its least.
    const auto move = maiaMove(*net, start, {}, 1500, 1620, 0.0);
    REQUIRE(move);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, start);
    const auto played = chess::uci::uciToMove(start, move->uci);
    CHECK(std::find(legal.begin(), legal.end(), played) != legal.end());
    CHECK(played == eval.best());
    const auto least = maiaMove(*net, start, {}, 1500, 1620, std::nextafter(1.0, 0.0));
    REQUIRE(least);
    CHECK(chess::uci::uciToMove(start, least->uci) == eval.moves.back().move);
    // Between, the move where the uniform falls in the running sum of the shares.
    const double past_first = eval.moves[0].share + eval.moves[1].share / 2;
    CHECK(chess::uci::uciToMove(start, maiaMove(*net, start, {}, 1500, 1620, past_first)->uci) == eval.moves[1].move);
    CHECK(MAIA_TEMPERATURE == 1.0);
    // How sure it is: its most probable move's share, whichever move is drawn (its thinking time reads it).
    CHECK(move->share == doctest::Approx(eval.moves.front().share));
    CHECK(least->share == doctest::Approx(eval.moves.front().share));
    CHECK(least->share > eval.moves.back().share);
    CHECK(move->share > 0.0f);
    CHECK(move->share <= 1.0f);
    REQUIRE(move->wdl);
    CHECK((*move->wdl)[0] + (*move->wdl)[1] + (*move->wdl)[2] == doctest::Approx(1000).epsilon(0.01));
    CHECK(least->wdl == move->wdl);
    CHECK(maiaMove(*net, start, {}, 1500, 1620, 0.37)->uci == maiaMove(*net, start, {}, 1500, 1620, 0.37)->uci);
    // The game's history given: the moves before the position.
    chess::Board board = start;
    std::vector<chess::Move> line;
    for (const char* u : {"e2e4", "e7e5", "g1f3"}) {
        line.push_back(chess::uci::uciToMove(board, u));
        board.makeMove<true>(line.back());
    }
    const auto later = maiaMove(*net, start, line, 2200, 2200, 0.0);
    REQUIRE(later);
    CHECK(chess::uci::uciToMove(board, later->uci) == net->evaluate(start, line, 2200, 2200).best());
    // No move in a position that has none.
    CHECK_FALSE(maiaMove(*net, chess::Board("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"), {}, 1500, 1500, 0.5));
}

TEST_CASE("maia play: its moves drawn from a seed of the game's, the same again; over 1 000 draws, as its shares say") {
    const auto net = tinyNet();
    const chess::Board start;
    const auto eval = net->evaluate(start, {}, 1500, 1500);
    // A game's player, seeded: the same seed draws the same moves, each from the generator's next uniform.
    constexpr int DRAWS = 1000;
    const uint64_t seed = 252;
    auto first = maiaPlayer(net, 1500, 1500, seed), again = maiaPlayer(net, 1500, 1500, seed);
    std::mt19937_64 generator(seed);
    std::vector<std::string> moves, repeated;
    std::map<std::string, int> counts;
    for (int i = 0; i < DRAWS; ++i) {
        const auto a = first(start, {});
        const auto b = again(start, {});
        REQUIRE(a);
        REQUIRE(b);
        REQUIRE(a->share == eval.moves.front().share);  // how sure it is, whichever move is drawn
        moves.push_back(a->uci);
        repeated.push_back(b->uci);
        ++counts[a->uci];
        REQUIRE(a->uci == chess::uci::moveToUci(eval.drawn(MAIA_TEMPERATURE, study::maiaUniform(generator))));
    }
    CHECK(moves == repeated);
    // Another seed, other moves.
    auto other = maiaPlayer(net, 1500, 1500, seed + 1);
    std::vector<std::string> others;
    for (int i = 0; i < 50; ++i) others.push_back(other(start, {})->uci);
    CHECK(others != std::vector<std::string>(moves.begin(), moves.begin() + 50));
    // Each move as often as its share: within four standard deviations of a binomial's over the draws, plus one draw
    // (the seed is fixed: the same counts on every system).
    CHECK(counts.size() > 1);
    for (const auto& m : eval.moves) {
        const auto uci = chess::uci::moveToUci(m.move);
        CAPTURE(uci);
        const double p    = m.share;
        const double seen = static_cast<double>(counts[uci]) / DRAWS;
        CHECK(std::abs(seen - p) <= 4 * std::sqrt(p * (1 - p) / DRAWS) + 1.0 / DRAWS);
    }
}

TEST_CASE("maia play: a game against Maia-3 played by the game loop to its end, its thinking time within its clock") {
    // The user (White) plays the first legal move each time, then resigns; Maia-3 (Black) at 1 s + 2 s: its budget
    // (1 s / 30 + 1.6 s) would often be more than a quarter of its clock, which holds it.
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = maiaName(1500);
    setup.first_clock  = {60, 0};
    setup.second_clock = {1, 2};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    setup.tags         = {{"Strength", strengthTag(Strength{0, 0, 1500, false, "5M"})}};
    const auto net     = tinyNet();
    setup.in_process   = maiaPlayer(net, 1500, 1500, 252);  // its moves drawn, from a seed of the test's
    EngineEntry you, maia;
    you.name  = "You";
    maia.name = maiaName(1500);  // no program: computed in the program
    std::string error;
    BoardMatch match;
    const int before = boardThreads();
    REQUIRE_MESSAGE(match.start(you, maia, setup, {}, error), error);
    CHECK(boardThreads() == before + 1);  // one thread
    BoardMatch::State state;
    std::vector<std::array<int64_t, 2>> clocks;
    for (int i = 0; i < 8; ++i) {
        state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE || !s.running; });
        REQUIRE(state.running);
        clocks = state.clocks_before;
        chess::Board board(state.current.start_fen.empty() ? std::string(chess::constants::STARTPOS)
                                                           : state.current.start_fen);
        for (const auto& m : state.current.moves) board.makeMove<true>(m.move);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        REQUIRE(legal.size() > 0);
        const auto size = state.current.moves.size();
        match.play(chess::uci::moveToUci(legal[0]));
        state = waitFor(match, [&](const auto& s) { return s.current.moves.size() > size || !s.running; });
    }
    state = waitFor(match, [](const auto& s) { return s.thinking == chess::Color::WHITE || !s.running; });
    REQUIRE(state.running);
    clocks = state.clocks_before;
    match.resign();
    state = waitFor(match, [](const auto& s) { return !s.running; });
    match.reap();
    CHECK(boardThreads() == before);
    REQUIRE(state.finished.size() == 1);
    const auto& game = state.finished[0];
    CHECK(game.result == "0-1");
    CHECK(game.header("Black") == "Maia-3 1500");
    CHECK(game.header("Strength") == "Maia-3 5M 1500");
    REQUIRE(game.moves.size() == 16);
    REQUIRE(clocks.size() >= game.moves.size());
    // Each of its moves held by its clock, never lost on time; the finished game has its outcome. The quarter itself
    // is the pure function's (above): measured here, a loaded machine wakes the wait late (a macOS runner, six test
    // programs at once, played moves 40 to 150 ms past a quarter), so half its clock bounds what it waited, which its
    // budget alone (up to 4 s here) would pass.
    for (std::size_t i = 1; i < game.moves.size(); i += 2) {
        CAPTURE(i);
        const int64_t left = clocks[i][1];
        CHECK(left > 0);
        CHECK(game.moves[i].time_ms < left);
        CHECK(game.moves[i].time_ms <= left / 2);
        CHECK(game.moves[i].wdl.has_value());
    }

    // Move now: it plays at once, long before the least of its thinking times (a fixed 10 minutes a move: 0.6 of it,
    // times 0.04 at least, times 0.5 at least: 7.2 s).
    setup.first_clock  = {600, 0};
    setup.second_clock = fixedClock(600);
    BoardMatch now;
    REQUIRE_MESSAGE(now.start(you, maia, setup, {}, error), error);
    state = waitFor(now, [](const auto& s) { return s.thinking == chess::Color::WHITE; });
    now.play("e2e4");
    state            = waitFor(now, [](const auto& s) { return s.thinking == chess::Color::BLACK; });
    const auto asked = std::chrono::steady_clock::now();
    now.moveNow();
    state = waitFor(now, [](const auto& s) { return s.current.moves.size() == 2; });
    CHECK(state.current.moves.size() == 2);
    CHECK(std::chrono::steady_clock::now() - asked < 7s);
    now.resign();
    state = waitFor(now, [](const auto& s) { return !s.running; });
    now.reap();
    REQUIRE(state.finished.size() == 1);
    CHECK(state.finished[0].result == "0-1");

    // A draw offered: it answers with its move, as the network's outcome says (here, a stand-in that takes it).
    setup.first_clock  = {10, 0};
    setup.second_clock = {10, 0};
    setup.in_process   = [](const chess::Board& start, std::span<const chess::Move> moves) {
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
