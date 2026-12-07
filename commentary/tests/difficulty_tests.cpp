// How hard a position is to play (#202): how many moves hold, how far the evaluation swings.

#include <doctest/doctest.hpp>

#include <commentary/difficulty.hpp>

using namespace fcg::commentary;

TEST_CASE("difficulty: the moves that hold and the swing make four words") {
    // Four moves within 0.5, the evaluation still: calm.
    auto d = difficulty({{40, 30, 10, -5, -80}, {}, {{6, 35}, {12, 40}, {20, 38}}, true, 5});
    CHECK(d.level == Sharpness::Calm);
    CHECK(d.holding == 4);
    CHECK(d.next == 4);
    CHECK(d.next_loss == 120);
    CHECK(d.swing == 5);
    CHECK(d.swing_from == 6);
    CHECK(d.swing_to == 20);

    // Two of them: technical.
    d = difficulty({{40, 0, -100, -200}, {}, {{10, 40}, {20, 40}}, true, 4});
    CHECK(d.level == Sharpness::Technical);
    CHECK(d.holding == 2);

    // One only: sharp; with a swing as well, very sharp.
    d = difficulty({{231, 124, 122}, {}, {{6, 200}, {24, 231}}, false, 41});
    CHECK(d.level == Sharpness::Sharp);
    CHECK(d.holding == 1);
    CHECK(d.next_loss == 107);
    d = difficulty({{231, 124, 122}, {}, {{6, 120}, {24, 231}}, false, 41});
    CHECK(d.level == Sharpness::VerySharp);
    CHECK(d.swing == 111);

    // The swing alone makes it sharp, the moves aside.
    d = difficulty({{20, 15, 10, 5}, {}, {{6, -60}, {9, 20}}, true, 4});
    CHECK(d.level == Sharpness::Sharp);
}

TEST_CASE("difficulty: the lines shown count as at least") {
    // Three lines shown, all holding: at least three hold, maybe more.
    auto d = difficulty({{10, 0, -20}, {}, {}, false, 30});
    CHECK(d.more);
    CHECK(d.level == Sharpness::Calm);
    // Three shown, two holding: technical.
    d = difficulty({{10, 0, -90}, {}, {}, false, 30});
    CHECK_FALSE(d.more);
    CHECK(d.level == Sharpness::Technical);
    // One line says nothing of the others.
    d = difficulty({{10}, {}, {}, false, 30});
    CHECK(d.level == Sharpness::Calm);
    CHECK(d.counted == 1);
}

TEST_CASE("difficulty: a winning evaluation kept holds, and so does the tablebases' verdict") {
    CHECK(holds(800, 350));
    CHECK_FALSE(holds(800, 250));
    CHECK(holds(30, -20));
    CHECK_FALSE(holds(30, -21));
    // Up a rook, any move that keeps the win holds; the swing is clamped.
    auto d = difficulty({{900, 700, 600, 500}, {}, {{6, 500}, {30, 900}}, true, 4});
    CHECK(d.level == Sharpness::Calm);
    CHECK(d.swing == 0);
    // The tables: only one move keeps the win.
    d = difficulty({{10000, 0, 0, -10000}, {1, 0, 0, -1}, {}, true, 4});
    CHECK(d.holding == 1);
    CHECK(d.level == Sharpness::Sharp);
    // A single legal move is not hard to find.
    d = difficulty({{-20}, {}, {}, true, 1});
    CHECK(d.forced);
    CHECK(d.level == Sharpness::Calm);
}
