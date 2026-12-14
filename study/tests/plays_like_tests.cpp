// "Plays like" (#175, study/plays_like.hpp): the speed classes from the time control, the natural cubic spline's
// highest point, the calibration and the margin of docs/design/study.md ("'Plays like': the method measured"), set
// seven-number vectors against the values the study's own scripts give (a natural spline and its highest point every 5
// points, numpy's), and a side's log shares read by a network written by the test (tests/support/maia3_net.hpp)
// against its shares as the network's own evaluation gives them. The published 5M is never among the tests' files.

#include <doctest/doctest.hpp>

#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/maia3.hpp>
#include <study/plays_like.hpp>

#include "maia3_net.hpp"

using namespace fcg::study;

namespace {

using Sums = std::array<double, plays_like::GRID.size()>;

Sums parabola(double peak) {
    Sums out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        const double d = plays_like::GRID[i] - peak;
        out[i]         = -d * d / 4000.0 - 900;
    }
    return out;
}

// One side of a game the study's bench read with the 5M (its figures, not its moves): a real shape.
constexpr Sums REAL_SIDE = {-70.5302, -61.2399, -55.3351, -52.2703, -53.7105, -58.4348, -62.7521};

std::vector<chess::Move> movesOf(const std::vector<std::string>& ucis) {
    chess::Board board;
    std::vector<chess::Move> out;
    for (const auto& u : ucis) {
        const auto m = chess::uci::uciToMove(board, u);
        REQUIRE_MESSAGE(m != chess::Move::NO_MOVE, u);
        out.push_back(m);
        board.makeMove<true>(m);
    }
    return out;
}

}  // namespace

TEST_CASE("plays like: the speed classes from the time control, base and 40 increments, Lichess's rule") {
    CHECK(playsLikeClass("180+0") == PlaysLikeClass::Blitz);
    CHECK(playsLikeClass("179") == PlaysLikeClass::Blitz);
    CHECK(playsLikeClass("178") == PlaysLikeClass::None);     // bullet
    CHECK(playsLikeClass("60+2") == PlaysLikeClass::None);    // 140 s
    CHECK(playsLikeClass("120+1") == PlaysLikeClass::None);   // 160 s
    CHECK(playsLikeClass("300+3") == PlaysLikeClass::Blitz);  // 420 s
    CHECK(playsLikeClass("478") == PlaysLikeClass::Blitz);
    CHECK(playsLikeClass("479") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("600+5") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("5400+30") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("40/7200:3600") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("1/259200") == PlaysLikeClass::None);  // correspondence
    // No time control: over the board mostly, slow; the event's words for a blitz or a bullet.
    CHECK(playsLikeClass("-") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("?") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("") == PlaysLikeClass::Slow);
    CHECK(playsLikeClass("", "World Blitz Championship") == PlaysLikeClass::Blitz);
    CHECK(playsLikeClass("", "Bullet Brawl") == PlaysLikeClass::None);
    CHECK(playsLikeClass("600+0", "Blitz night") == PlaysLikeClass::Slow);  // the time control first
}

TEST_CASE("plays like: the natural spline's highest point every 5 points, as the study's scripts find it") {
    // The study's pl.argmax_rating() on the same vectors.
    CHECK(playsLikeRaw(parabola(1800)) == 1800);
    CHECK(playsLikeRaw(REAL_SIDE) == 1875);
    CHECK(playsLikeRaw(Sums{-1012.4, -987.9, -975.2, -971.8, -974.6, -981.3, -990.0}) == 1795);
    CHECK(playsLikeRaw(Sums{-1100, -1050, -1010, -990, -980, -975, -973}) == 3000);  // still rising: the last
    CHECK(playsLikeRaw(Sums{-900, -905, -915, -930, -950, -975, -1000}) == 600);     // falling: the first
    CHECK(playsLikeRaw(Sums{-960, -951, -950.5, -953, -958, -966, -975}) == 1200);
    // Between the knots: near a parabola's peak, where the natural spline puts it (the study's scripts too).
    CHECK(playsLikeRaw(parabola(2140)) == 2145);
    CHECK(playsLikeRaw(parabola(1010)) == 1030);
    // Equal highs: the lowest.
    CHECK(playsLikeRaw(Sums{-1, -1, -1, -1, -1, -1, -1}) == 600);
}

TEST_CASE("plays like: the calibration of each class and its margin, as study.md gives them") {
    // The margins of the table, from σp and σg as given, rounded to ten.
    const auto& b = plays_like::BLITZ;
    const auto& s = plays_like::SLOW;
    CHECK(playsLikeMargin(b, 20, 1800) == 390);
    CHECK(playsLikeMargin(b, 50, 1800) == 380);
    CHECK(playsLikeMargin(b, 200, 1800) == 380);
    CHECK(playsLikeMargin(s, 20, 1800) == 250);
    CHECK(playsLikeMargin(s, 30, 1800) == 240);
    CHECK(playsLikeMargin(s, 50, 1800) == 230);
    CHECK(playsLikeMargin(s, 200, 1800) == 220);
    // Under 1 200: one and a half times as wide.
    CHECK(playsLikeMargin(b, 20, 1199) == 580);
    CHECK(playsLikeMargin(s, 20, 1100) == 370);

    // (raw − a) / b, rounded to ten: the study's numbers for these vectors.
    const auto blitz = playsLike(PlaysLikeClass::Blitz, REAL_SIDE, 20);
    REQUIRE(blitz);
    CHECK(blitz->rating == 1800);  // (1875 − 534.5) / 0.7428 = 1 804.66
    CHECK(blitz->margin == 390);
    CHECK(blitz->beyond == 0);
    CHECK(blitz->games == 20);
    const auto slow = playsLike(PlaysLikeClass::Slow, REAL_SIDE, 50);
    REQUIRE(slow);
    CHECK(slow->rating == 1870);  // (1875 − 176.8) / 0.9082 = 1 869.85
    CHECK(slow->margin == 230);
    // Under 1 200, the margin wider.
    const auto low = playsLike(PlaysLikeClass::Slow, Sums{-960, -951, -950.5, -953, -958, -966, -975}, 20);
    REQUIRE(low);
    CHECK(low->rating == 1130);  // (1200 − 176.8) / 0.9082 = 1 126.62
    CHECK(low->margin == 370);
    // Beyond the ratings measured: said by the bound.
    const auto high = playsLike(PlaysLikeClass::Slow, Sums{-1100, -1050, -1010, -990, -980, -975, -973}, 20);
    REQUIRE(high);
    CHECK(high->beyond == 1);
    CHECK(high->rating == 2500);
    const auto under = playsLike(PlaysLikeClass::Blitz, Sums{-900, -905, -915, -930, -950, -975, -1000}, 25);
    REQUIRE(under);
    CHECK(under->beyond == -1);
    CHECK(under->rating == 600);
    // Too few games, or a class not estimated.
    CHECK_FALSE(playsLike(PlaysLikeClass::Slow, REAL_SIDE, 19));
    CHECK_FALSE(playsLike(PlaysLikeClass::None, REAL_SIDE, 100));
}

TEST_CASE("plays like: a side's log shares at each rating, read by a network as its own evaluation gives them") {
    fcg::test::TinyMaia3 spec;
    std::string error;
    const auto net = Maia3Net::read(fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec)), error);
    REQUIRE_MESSAGE(net, error);
    // A short game: White's moves read, Black's left; then Black's.
    const auto moves = movesOf({"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5c6", "d7c6"});
    for (const bool white : {true, false}) {
        CAPTURE(white);
        const auto read = playsLikeSums(*net, moves, white, 1650);
        REQUIRE(read);
        CHECK(read->moves == 4);
        // The reference: each of the side's moves, its share among the legal moves as evaluate() gives it.
        Sums expected{};
        chess::Board board;
        for (std::size_t ply = 0; ply < moves.size(); ++ply) {
            if ((board.sideToMove() == chess::Color::WHITE) == white)
                for (std::size_t r = 0; r < expected.size(); ++r) {
                    const auto eval =
                        net->evaluate(chess::Board(), std::span(moves).first(ply), plays_like::GRID[r], 1650);
                    expected[r] += std::log(static_cast<double>(eval.shareOf(moves[ply])));
                }
            board.makeMove<true>(moves[ply]);
        }
        for (std::size_t r = 0; r < expected.size(); ++r) {
            CAPTURE(r);
            CHECK(read->sums[r] <= 0.0);
            CHECK(read->sums[r] == doctest::Approx(expected[r]).epsilon(1e-4));
        }
    }
    // The opponent's rating is the network's input: another one, other shares.
    const auto other = playsLikeSums(*net, moves, true, 2600);
    REQUIRE(other);
    CHECK(other->sums != playsLikeSums(*net, moves, true, 1650)->sums);
    // Cancelled: none.
    std::atomic<bool> cancel{true};
    CHECK_FALSE(playsLikeSums(*net, moves, true, 1650, &cancel));
}
