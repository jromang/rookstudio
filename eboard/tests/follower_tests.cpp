// The game on the screen following an electronic board (#132, mockup M25): a move taken once the pieces stood still
// for the delay; nothing taken while the boards differ after the screen changed by other means, until the board is
// set as the screen; a step the game would not take leaves the board waiting; take-backs; the board turned round.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <eboard/follower.hpp>
#include <eboard/simulated_board.hpp>

using namespace std::chrono_literals;
using namespace fcg::eboard;

namespace {

using Clock = Follower::Clock;

// The game on the screen: its line of positions and the ply shown.
struct Screen {
    std::vector<std::string> fens{std::string(chess::constants::STARTPOS)};
    std::size_t ply = 0;

    chess::Board board() const { return chess::Board(fens[ply]); }
    void play(const chess::Move move) {
        auto b = board();
        b.makeMove(move);
        fens.resize(ply + 1);
        fens.push_back(b.getFen());
        ++ply;
    }
    void apply(const Follower::Step& step) {
        ply -= std::size_t(step.take_back);
        for (const auto m : step.moves) play(m);
    }
    Follower::Step update(Follower& follower, const BoardSnapshot& snap, Clock::time_point now) const {
        std::vector<Squares> before;
        for (std::size_t i = 0; i < ply; ++i) before.push_back(squaresOf(chess::Board(fens[i])));
        const chess::Board previous(fens[ply ? ply - 1 : 0]);
        return follower.update(snap, board(), before, ply ? &previous : nullptr, now);
    }
};

struct Hands {
    BoardSnapshot snap;
    Hands() {
        snap.squares_known = true;
        snap.codes         = startCodes();
    }
    void move(const char* from, const char* to, Clock::time_point at) {
        snap.codes[std::size_t(field(to))]   = snap.codes[std::size_t(field(from))];
        snap.codes[std::size_t(field(from))] = dgt::Empty;
        snap.changed                         = at;
    }
};

}  // namespace

TEST_CASE("follower: a move is taken once the pieces have stood still for the delay") {
    Follower follower;
    Screen screen;
    Hands hands;
    const auto t0 = Clock::now();
    CHECK(screen.update(follower, hands.snap, t0).kind == Follower::Step::Kind::None);
    CHECK(follower.state().in_step);

    hands.move("e2", "e4", t0 + 1s);
    CHECK(screen.update(follower, hands.snap, t0 + 1s + 100ms).kind == Follower::Step::Kind::None);
    CHECK_FALSE(follower.state().settled);
    const auto step = screen.update(follower, hands.snap, t0 + 1s + 300ms);
    REQUIRE(step.kind == Follower::Step::Kind::Moves);
    CHECK(chess::uci::moveToUci(step.moves.at(0)) == "e2e4");
    screen.apply(step);
    CHECK(screen.update(follower, hands.snap, t0 + 2s).kind == Follower::Step::Kind::None);
    CHECK(follower.state().in_step);

    // Put back: the move is gone back to.
    hands.move("e4", "e2", t0 + 3s);
    const auto back = screen.update(follower, hands.snap, t0 + 4s);
    REQUIRE(back.kind == Follower::Step::Kind::TakeBack);
    CHECK(back.take_back == 1);
}

TEST_CASE("follower: after the screen changes by other means, nothing is taken until the board is set again") {
    Follower follower;
    Screen screen;
    Hands hands;
    const auto t0 = Clock::now();
    screen.update(follower, hands.snap, t0);
    hands.move("e2", "e4", t0);
    screen.apply(screen.update(follower, hands.snap, t0 + 1s));
    REQUIRE(screen.ply == 1);
    screen.update(follower, hands.snap, t0 + 1s);

    // The move gone back to on the screen: the board's e4 would be that move again, but it is not taken.
    screen.ply = 0;
    CHECK(screen.update(follower, hands.snap, t0 + 2s).kind == Follower::Step::Kind::None);
    CHECK(follower.state().waiting);
    REQUIRE(follower.state().differences.size() == 2);
    CHECK(screen.update(follower, hands.snap, t0 + 3s).kind == Follower::Step::Kind::None);

    // The board set as the screen, then a move made: taken.
    hands.move("e4", "e2", t0 + 4s);
    screen.update(follower, hands.snap, t0 + 5s);
    CHECK(follower.state().in_step);
    hands.move("d2", "d4", t0 + 6s);
    const auto step = screen.update(follower, hands.snap, t0 + 7s);
    REQUIRE(step.kind == Follower::Step::Kind::Moves);
    CHECK(chess::uci::moveToUci(step.moves.at(0)) == "d2d4");
}

TEST_CASE("follower: a step the game does not take leaves the board waiting") {
    Follower follower;
    Screen screen;
    Hands hands;
    const auto t0 = Clock::now();
    screen.update(follower, hands.snap, t0);
    hands.move("g1", "f3", t0);
    CHECK(screen.update(follower, hands.snap, t0 + 1s).kind == Follower::Step::Kind::Moves);
    // Not applied (a game where the board's moves are not taken).
    CHECK(screen.update(follower, hands.snap, t0 + 2s).kind == Follower::Step::Kind::None);
    CHECK(follower.state().waiting);
}

TEST_CASE("follower: the board turned round is read so, and turned by hand") {
    Follower follower;
    Screen screen;
    Hands hands;
    std::reverse(hands.snap.codes.begin(), hands.snap.codes.end());
    const auto t0 = Clock::now();
    screen.update(follower, hands.snap, t0);
    CHECK(follower.state().orientation_known);
    CHECK(follower.state().orientation == Orientation::Rotated);
    CHECK(follower.state().in_step);

    follower.flip();
    screen.update(follower, hands.snap, t0 + 1s);
    CHECK(follower.state().orientation == Orientation::Normal);
    CHECK_FALSE(follower.state().in_step);

    Follower fixed;
    fixed.setOrientation(OrientationChoice::Normal);
    screen.update(fixed, hands.snap, t0);
    CHECK(fixed.state().orientation == Orientation::Normal);
    CHECK_FALSE(fixed.state().in_step);
}
