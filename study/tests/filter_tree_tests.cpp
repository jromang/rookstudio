// The tree of a list of games (#172): the moves by year and by rating band, the move orders into the position, the
// trends, the main line overtaken.

#include <doctest/doctest.hpp>

#include <numeric>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/filter_tree.hpp>
#include <study/scan_board.hpp>
#include <study/store.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;

namespace {

ScanBoard sicilian() {  // after 1.e4 c5 2.Nf3: Black to move
    ScanBoard b;
    REQUIRE(b.setFen("rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2", false));
    return b;
}

std::string sanOf(const FilterTreeMove& m) {
    chess::Board board("rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");
    ScanBoard scan  = sicilian();
    const auto move = moveOfCode(board, scan, m.code);
    return move ? chess::uci::moveToSan(board, *move) : std::string("end");
}

}  // namespace

TEST_CASE("filter tree: the moves of a list's games, by year and by band, and the orders into the position") {
    std::vector<Spec> specs;
    // 2...Nc6 leads until 2008, 2...d6 since; ratings in two bands.
    for (int year = 2000; year <= 2014; ++year) {
        const auto date = std::to_string(year) + ".06.01";
        const int nc6   = year <= 2008 ? 3 : 1;
        const int d6    = year <= 2008 ? 1 : 3;
        for (int i = 0; i < nc6; ++i) specs.push_back({"1. e4 c5 2. Nf3 Nc6 3. d4", '1', 2450, 2450, date});
        for (int i = 0; i < d6; ++i) specs.push_back({"1. e4 c5 2. Nf3 d6 3. d4", '0', 2650, 2610, date});
    }
    // By another order, a transposition, and a game that ends there.
    specs.push_back({"1. Nf3 c5 2. e4 e6", '=', 0, 0, "2010.01.01"});
    specs.push_back({"1. e4 c5 2. Nf3", '*', 0, 0, "2011.01.01"});
    specs.push_back({"1. d4 d5", '1', 0, 0, "2011.01.01"});  // never there
    const auto db   = database("fcg-filter-tree", make(specs));
    const auto snap = db->snapshot();
    std::vector<GameId> ids(snap->games());
    std::iota(ids.begin(), ids.end(), GameId{0});

    std::atomic<uint64_t> done{0};
    const auto tree = filterTree(*snap, ids, sicilian(), 2, nullptr, &done);
    CHECK(tree.games == snap->games() - 1);
    REQUIRE(tree.moves.size() == 4);
    CHECK(sanOf(tree.moves[0]) == "Nc6");
    CHECK(tree.moves[0].stats().games == 9 * 3 + 6);
    CHECK(sanOf(tree.moves[1]) == "d6");
    CHECK(tree.moves[1].stats().games == 9 + 6 * 3);
    CHECK(tree.moves.back().code == TreeMove::END);
    // The bands: the Nc6 games are 2400 to 2599, the d6 ones 2600 and more.
    CHECK(tree.moves[0].stats(2).games == 33);
    CHECK(tree.moves[0].stats(3).games == 0);
    CHECK(tree.moves[1].stats(3).games == 27);
    // Year by year.
    CHECK(tree.moves[1].byYear().at(2014).games == 3);
    CHECK(tree.moves[1].byYear().at(2000).games == 1);

    // The orders: 1.e4 c5 2.Nf3 first, then 1.Nf3 c5 2.e4.
    REQUIRE(tree.orders.size() == 2);
    CHECK(tree.orders[0].games == snap->games() - 2);
    CHECK(tree.orders[0].ply == 3);
    CHECK(tree.orders[1].games == 1);

    // The trends and the main line overtaken.
    CHECK(trendOf(tree, 1) == Trend::Rising);
    CHECK(trendOf(tree, 0) == Trend::Fading);
    const auto change = mainLineChange(tree, false);
    REQUIRE(change);
    CHECK(change->old_move == 0);
    CHECK(change->new_move == 1);
    CHECK(change->until == 2008);
    CHECK(change->new_score == doctest::Approx(1.0));  // d6 won every game for Black
    CHECK(change->old_score == doctest::Approx(0.0));
    // In one band alone, no change: d6 is all the 2600s played.
    CHECK_FALSE(mainLineChange(tree, false, 3));

    // A list of some games only.
    const std::vector<GameId> some{0, 1, 2};
    const auto small = filterTree(*snap, some, sicilian());
    CHECK(small.games == 3);
    CHECK(trendOf(small, 0) == Trend::Unknown);
}

TEST_CASE("filter tree: the bands of the players' average rating") {
    HeaderNumbers g;
    CHECK(ratingBand(g) == 4);
    g.white_elo = 2100;
    CHECK(ratingBand(g) == 4);  // one rating alone
    g.black_elo = 2250;
    CHECK(ratingBand(g) == 0);  // 2175
    g.black_elo = 2300;
    CHECK(ratingBand(g) == 1);  // 2200
    g.white_elo = g.black_elo = 2599;
    CHECK(ratingBand(g) == 2);
    g.white_elo = 2700;
    CHECK(ratingBand(g) == 3);
}
