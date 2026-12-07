// The hunt for striking games (#170) with the random mover, which says every position is level: the sacrifices that
// do not lose are confirmed, the combinations (which must win) are not.

#include <doctest/doctest.hpp>

#include <sstream>
#include <thread>

#include <chess.hpp>
#include <study/imported_game.hpp>
#include <study/store.hpp>

#include "mock_engines.hpp"
#include "striking_hunt.hpp"
#include "test_support.hpp"

using namespace fcg;

namespace {

constexpr const char* LEGAL = "1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nd5#";

std::vector<chess::Move> moves(const std::string& sans) {
    chess::Board b;
    std::vector<chess::Move> out;
    std::istringstream in(sans);
    for (std::string san; in >> san;) {
        if (san.find('.') != std::string::npos) continue;
        const auto m = chess::uci::parseSan(b, san);
        REQUIRE(m != chess::Move::NO_MOVE);
        out.push_back(m);
        b.makeMove(m);
    }
    return out;
}

EngineLaunch mover() {
    EngineLaunch e;
    e.name    = "Random mover";
    e.program = test::randomMover();
    return e;
}

}  // namespace

TEST_CASE("striking hunt: one game's sacrifice confirmed by the engine") {
    StrikingHunt hunt(mover(), StrikingHunt::Game{chess::Board(), moves(LEGAL)}, 50);
    REQUIRE(test::waitUntil([&] { return hunt.done(); }, std::chrono::seconds(30)));
    CHECK(hunt.error().empty());
    const auto found = hunt.found();
    REQUIRE(found.size() == 1);
    CHECK(found[0].striking.ply == 8);
    CHECK(found[0].move == "5.Nxe5");
    CHECK(found[0].score > 50);
    CHECK(hunt.looked() == 1);
}

TEST_CASE("striking hunt: the games of a database, and an engine that cannot start") {
    const test::ScratchDir scratch("striking-db");
    const auto dir = scratch.path() / "db";
    auto db        = study::Database::create(dir);
    std::vector<study::ImportedGame> games(2);
    REQUIRE(study::readImportedGame(std::string("[Result \"1-0\"]\n\n") + LEGAL + " 1-0\n", games[0]));
    REQUIRE(study::readImportedGame("[Result \"*\"]\n\n1. d4 d5 2. c4 e6 *\n", games[1]));
    db->append(std::move(games), true);
    StrikingHunt hunt(mover(), db->snapshot(), {0, 1}, 50);
    REQUIRE(test::waitUntil([&] { return hunt.done(); }, std::chrono::seconds(30)));
    const auto found = hunt.found();
    REQUIRE(found.size() == 1);
    CHECK(found[0].id == 0);
    CHECK(hunt.looked() == 2);

    EngineLaunch nowhere;
    nowhere.name    = "Nowhere";
    nowhere.program = (dir / "no-such-engine").string();
    StrikingHunt failed(nowhere, StrikingHunt::Game{chess::Board(), moves(LEGAL)}, 50);
    REQUIRE(test::waitUntil([&] { return failed.done(); }, std::chrono::seconds(30)));
    CHECK_FALSE(failed.error().empty());
    CHECK(failed.found().empty());
}
