// A DGT board followed in the background (#132), on a fake board of the tests' own: it connects and reads the
// board's squares, firmware and battery; it follows each square that changes; it sees the board unplugged and
// connects again when it is back, asking for its squares anew; it says a board left unplugged once; it tells a port
// where nothing answers; it stops at once. A DGT clock plugged into the board: read, driven one command at a time,
// its lever, its times refused out of option 25, a lone "no clock" not believed.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <thread>

#include <eboard/dgt_board.hpp>
#include <eboard/position_match.hpp>

#include <eboard/simulated_board.hpp>
#include "test_support.hpp"

using namespace std::chrono_literals;
using namespace fcg::eboard;
using fcg::test::waitUntil;

namespace {

DgtBoard::Timing fast() {
    DgtBoard::Timing t;
    t.reopen = 20ms;
    t.answer = 300ms;
    t.read   = 10ms;
    return t;
}

int count(const std::vector<BoardEvent>& events, BoardEvent::Kind kind) {
    return int(std::count_if(events.begin(), events.end(), [&](const BoardEvent& e) { return e.kind == kind; }));
}

}  // namespace

TEST_CASE("dgt board: connects, then reads the squares, the firmware and the battery") {
    SimulatedDgt fake;
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] {
        const auto s = board.snapshot();
        return s.connected && s.squares_known && s.battery && !s.version.empty();
    }));
    const auto s = board.snapshot();
    CHECK(s.version == "3.1");
    CHECK(s.serial == "00042");
    CHECK(s.battery->percent == 38);
    CHECK(s.battery->charging);
    CHECK(fromBoard(s.codes, Orientation::Normal) == squaresOf(chess::Board()));
    const auto events = board.takeEvents();
    CHECK(count(events, BoardEvent::Kind::Connected) == 1);
    CHECK(count(events, BoardEvent::Kind::Squares) >= 1);
    // The board was asked to report each change.
    CHECK(fake.with([](SimulatedDgt::State& st) { return st.updating; }));
}

TEST_CASE("dgt board: each square that changes, and a move read from them") {
    SimulatedDgt fake;
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] {
        const auto s = board.snapshot();
        return s.squares_known && fake.with([](SimulatedDgt::State& st) { return st.updating; });
    }));
    fake.move("g1", "f3");
    REQUIRE(waitUntil([&] { return board.snapshot().codes[std::size_t(field("f3"))] == dgt::WKnight; }));
    const auto s = board.snapshot();
    CHECK(s.codes[std::size_t(field("g1"))] == dgt::Empty);
    const auto r = read(chess::Board(), {}, nullptr, fromBoard(s.codes, Orientation::Normal));
    REQUIRE(r.kind == Reading::Kind::Moves);
    CHECK(chess::uci::moveToUci(r.moves[0]) == "g1f3");
}

TEST_CASE("dgt board: unplugged, then plugged in again") {
    SimulatedDgt fake;
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] { return board.snapshot().squares_known; }));
    board.takeEvents();

    fake.unplug();
    REQUIRE(waitUntil([&] { return !board.snapshot().connected; }));
    auto s = board.snapshot();
    REQUIRE(s.error);
    // Lost while open; then not found at each attempt, said once.
    REQUIRE(waitUntil([&] {
        const auto e = board.snapshot().error;
        return e && e->kind == LinkError::Kind::NotFound;
    }));
    const int opened   = fake.with([](SimulatedDgt::State& st) { return st.opened; });
    const int attempts = fake.with([](SimulatedDgt::State& st) { return st.attempts; });
    REQUIRE(waitUntil([&] { return fake.with([](SimulatedDgt::State& st) { return st.attempts; }) >= attempts + 3; }));
    auto events = board.takeEvents();
    CHECK(count(events, BoardEvent::Kind::Disconnected) == 2);
    CHECK(fake.with([](SimulatedDgt::State& st) { return st.opened; }) == opened);

    // A move made while it was unplugged is in the squares it sends when it is back.
    fake.with([](SimulatedDgt::State& st) {
        st.codes[std::size_t(field("e2"))] = dgt::Empty;
        st.codes[std::size_t(field("e4"))] = dgt::WPawn;
        return 0;
    });
    fake.plugIn();
    REQUIRE(waitUntil([&] {
        const auto snap = board.snapshot();
        return snap.connected && snap.squares_known;
    }));
    s = board.snapshot();
    CHECK_FALSE(s.error);
    CHECK(s.codes[std::size_t(field("e4"))] == dgt::WPawn);
    events = board.takeEvents();
    CHECK(count(events, BoardEvent::Kind::Connected) == 1);
}

TEST_CASE("dgt board: a port where nothing answers") {
    SimulatedDgt fake;
    fake.with([](SimulatedDgt::State& st) {
        st.mute = true;
        return 0;
    });
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] {
        const auto e = board.snapshot().error;
        return e && e->kind == LinkError::Kind::NoAnswer;
    }));
    CHECK_FALSE(board.snapshot().connected);
}

TEST_CASE("dgt board: the battery read again when asked, and stopping at once") {
    SimulatedDgt fake;
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] { return board.snapshot().battery.has_value(); }));
    fake.with([](SimulatedDgt::State& st) {
        st.battery  = 99;
        st.charging = false;
        return 0;
    });
    board.askBattery();
    REQUIRE(waitUntil([&] { return board.snapshot().battery->percent == 99; }));
    CHECK_FALSE(board.snapshot().battery->charging);

    const auto start = std::chrono::steady_clock::now();
    board.stop();
    CHECK(std::chrono::steady_clock::now() - start < 2s);
}

TEST_CASE("dgt board: a DGT clock plugged in, its version, its times set, its lever, refused out of option 25") {
    SimulatedDgt fake;
    fake.with([](SimulatedDgt::State& st) {
        st.clock       = true;
        st.clock_left  = 300;
        st.clock_right = 180;
        return 0;
    });
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] {
        const auto s = board.snapshot();
        return s.clock && s.clock_version == "2.0";
    }));
    auto s = board.snapshot();
    CHECK(s.clock->left_seconds == 300);
    CHECK(s.clock_generation == 1);

    // Two commands of the same kind waiting: the last one goes.
    board.sendClock(dgt::clockText("e5", true));
    board.sendClock(dgt::clockSetAndRun(600, 590, dgt::ClockRun::Left));
    board.sendClock(dgt::clockSetAndRun(500, 490, dgt::ClockRun::Right));
    REQUIRE(waitUntil([&] { return board.snapshot().clock->left_seconds == 500; }));
    CHECK(board.snapshot().clock->running);
    CHECK_FALSE(board.snapshot().clock_refused);
    CHECK(fake.with([](SimulatedDgt::State& st) { return st.clock_text; }) == "e5      ");
    board.sendClock(dgt::clockShowTimes());
    REQUIRE(waitUntil([&] { return fake.with([](SimulatedDgt::State& st) { return st.clock_text.empty(); }); }));

    board.takeEvents();
    fake.pressLever();
    REQUIRE(waitUntil([&] { return count(board.takeEvents(), BoardEvent::Kind::Lever) == 1; }));

    fake.with([](SimulatedDgt::State& st) {
        st.clock_option25 = false;
        return 0;
    });
    board.sendClock(dgt::clockSetAndRun(60, 60, dgt::ClockRun::None));
    REQUIRE(waitUntil([&] { return board.snapshot().clock_refused; }));
    CHECK(board.snapshot().clock->left_seconds == 500);
}

TEST_CASE("dgt board: a lone reading saying no clock is not believed; the clock taken away is, the board asked again") {
    SimulatedDgt fake;
    fake.with([](SimulatedDgt::State& st) {
        st.clock = true;
        return 0;
    });
    auto timing       = fast();
    timing.clock_ask  = 30ms;
    timing.clock_gone = 200ms;
    DgtBoard board(fake.opener(), timing);
    REQUIRE(waitUntil([&] { return board.snapshot().clock.has_value(); }));
    // "No clock", then a good reading at once (the lever): still there.
    fake.plugClock(false);
    fake.plugClock(true);
    fake.pressLever();
    REQUIRE(waitUntil([&] { return board.snapshot().clock->lever; }));
    const auto until = std::chrono::steady_clock::now() + 400ms;
    while (std::chrono::steady_clock::now() < until) {
        CHECK(board.snapshot().clock.has_value());
        std::this_thread::sleep_for(20ms);
    }
    CHECK(board.snapshot().clock_generation == 1);
    // Taken away: gone once no good reading came.
    fake.plugClock(false);
    REQUIRE(waitUntil([&] { return !board.snapshot().clock; }));
    board.sendClock(dgt::clockShowTimes());  // dropped: no clock
    fake.plugClock(true);
    REQUIRE(waitUntil([&] { return board.snapshot().clock_generation == 2; }));
}
