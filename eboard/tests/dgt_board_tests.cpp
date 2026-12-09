// A DGT board followed in the background (#132), on a fake board of the tests' own: it connects and reads the
// board's squares, firmware and battery; it follows each square that changes; it sees the board unplugged and
// connects again when it is back, asking for its squares anew; it says a board left unplugged once; it tells a port
// where nothing answers; it stops at once.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>

#include <eboard/dgt_board.hpp>
#include <eboard/position_match.hpp>

#include "fake_dgt.hpp"
#include "test_support.hpp"

using namespace std::chrono_literals;
using namespace fcg::eboard;
using namespace fcg::eboard::test;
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
    FakeDgt fake;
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
    CHECK(fake.with([](FakeDgt::State& st) { return st.updating; }));
}

TEST_CASE("dgt board: each square that changes, and a move read from them") {
    FakeDgt fake;
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] {
        const auto s = board.snapshot();
        return s.squares_known && fake.with([](FakeDgt::State& st) { return st.updating; });
    }));
    fake.move("g1", "f3");
    REQUIRE(waitUntil([&] { return board.snapshot().codes[std::size_t(field("f3"))] == dgt::WKnight; }));
    const auto s = board.snapshot();
    CHECK(s.codes[std::size_t(field("g1"))] == dgt::Empty);
    const auto r = read(chess::Board(), {}, fromBoard(s.codes, Orientation::Normal));
    REQUIRE(r.kind == Reading::Kind::Moves);
    CHECK(chess::uci::moveToUci(r.moves[0]) == "g1f3");
}

TEST_CASE("dgt board: unplugged, then plugged in again") {
    FakeDgt fake;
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
    const int opened   = fake.with([](FakeDgt::State& st) { return st.opened; });
    const int attempts = fake.with([](FakeDgt::State& st) { return st.attempts; });
    REQUIRE(waitUntil([&] { return fake.with([](FakeDgt::State& st) { return st.attempts; }) >= attempts + 3; }));
    auto events = board.takeEvents();
    CHECK(count(events, BoardEvent::Kind::Disconnected) == 2);
    CHECK(fake.with([](FakeDgt::State& st) { return st.opened; }) == opened);

    // A move made while it was unplugged is in the squares it sends when it is back.
    fake.with([](FakeDgt::State& st) {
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
    FakeDgt fake;
    fake.with([](FakeDgt::State& st) {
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
    FakeDgt fake;
    DgtBoard board(fake.opener(), fast());
    REQUIRE(waitUntil([&] { return board.snapshot().battery.has_value(); }));
    fake.with([](FakeDgt::State& st) {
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
