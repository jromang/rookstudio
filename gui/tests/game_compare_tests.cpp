// Two games compared and games merged, the program's side (#189, mockup M24, board "Merge", points 13 and 14): the
// side-by-side rows aligned by ply and the orange plies, the banner that says where the games part (and that B plays
// A's move a move later), a transposition found at the same ply and at another, the plies F3 and Shift+F3 stop at,
// two copies told by what each has more; the merge's summary in words and a copy's annotator. Games of our own,
// invented players.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <study/merge_games.hpp>
#include <study/pgn_reader.hpp>

#include "game_compare.hpp"

using namespace fcg;

namespace {

GameTree read(const std::string& pgn) {
    const auto r = study::readPgnGame(pgn);
    REQUIRE(r.tree.has_value());
    REQUIRE(r.error.empty());
    return *r.tree;
}

GameTree game(const std::string& white, const std::string& black, const std::string& date, const std::string& moves,
              const std::string& more = {}) {
    return read("[Event \"Club\"]\n[Site \"?\"]\n[Date \"" + date + "\"]\n[Round \"?\"]\n[White \"" + white +
                "\"]\n[Black \"" + black + "\"]\n[Result \"*\"]\n" + more + "\n" + moves + " *\n");
}

const std::string A_MOVES =
    "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 O-O-O 10. h4 Kb8 11. Bh3 "
    "Ne7 12. O-O h6 13. Re1 g5";
const std::string B_MOVES =
    "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 O-O-O 10. h4 Kb8 11. h5 "
    "Ne7 12. Bh3 Nc8 13. O-O Be7 14. Re1 h6";

}  // namespace

TEST_CASE("compare: the two games aligned by ply, the plies after their parting in orange, and the banner") {
    const auto a = game("Garcia, Ana", "Martin, Luc", "2024.03.05", A_MOVES);
    const auto b = game("Navarro, Jose", "Kim, Soo", "2023.08.11", B_MOVES);
    const auto c = compareGames(a, b, false);
    CHECK(c.a_plies == 26);
    CHECK(c.b_plies == 28);
    CHECK(c.shared == 20);
    REQUIRE(c.parting.has_value());
    CHECK(*c.parting == 21);
    CHECK_FALSE(c.meeting.has_value());
    REQUIRE(c.differ.size() == 28);
    for (std::size_t q = 1; q <= 20; ++q) CHECK_FALSE(c.differ[q - 1]);
    for (std::size_t q = 21; q <= 28; ++q) CHECK(c.differ[q - 1]);  // B's last two plies: A has none
    CHECK(compareBanner(c, a.main, b.main, false) ==
          "They part at 11.Bh3 (A) / 11.h5 (B), and do not meet again. B plays Bh3 1 move later.");
    // The rows: a number, White's ply and Black's.
    const auto rows = compareRows(a.main, false, 28);
    REQUIRE(rows.size() == 14);
    CHECK(rows[10].number == 11);
    CHECK(rows[10].white == 21);
    CHECK(rows[10].black == 22);
    CHECK(rows[13].black == 28);
    // From a position where Black moves first: White's half of the first row is empty.
    const auto black_first = game("Sorel, Anne", "Vidal, Marc", "2019.05.02", "12... Kd7 13. Kd2 Ke6",
                                  "[SetUp \"1\"]\n[FEN \"4k3/8/8/8/8/8/4P3/4K3 b - - 0 12\"]\n");
    const auto r2          = compareRows(black_first.main, false, 3);
    REQUIRE(r2.size() == 2);
    CHECK(r2[0].number == 12);
    CHECK(r2[0].white == 0);
    CHECK(r2[0].black == 1);
    CHECK(r2[1].white == 2);
}

TEST_CASE("compare: a transposition found, at the same ply and at another") {
    // 1.Nf3 Nf6 2.Nc3 and 1.Nc3 Nf6 2.Nf3: the same position after the third ply of each.
    const auto a = game("Oduya, Kofi", "Berg, Lena", "2022.02.02", "1. Nf3 Nf6 2. Nc3 Nc6 3. e4");
    const auto b = game("Ito, Ken", "Lund, Per", "2021.04.04", "1. Nc3 Nf6 2. Nf3 Nc6 3. d4");
    const auto c = compareGames(a, b, false);
    REQUIRE(c.parting.has_value());
    CHECK(*c.parting == 1);
    REQUIRE(c.meeting.has_value());
    CHECK(c.meeting->a == 3);
    CHECK(c.meeting->b == 3);
    CHECK(c.differ[0]);
    CHECK(c.differ[1]);
    CHECK_FALSE(c.differ[2]);  // they meet again: not orange there
    CHECK_FALSE(c.differ[3]);
    CHECK(c.differ[4]);  // and part again at 3.e4 / 3.d4
    CHECK(compareBanner(c, a.main, b.main, false) ==
          "They part at 1.Nf3 (A) / 1.Nc3 (B), and meet again after 2.Nc3 (A) / 2.Nf3 (B): the same position by "
          "another order of moves.");

    // A goes back and forth before 3.e4: the position after B's first move, four plies later in A.
    const auto slow = game("Oduya, Kofi", "Berg, Lena", "2022.02.02", "1. Nf3 Nf6 2. Ng1 Ng8 3. e4 e5");
    const auto fast = game("Ito, Ken", "Lund, Per", "2021.04.04", "1. e4 e5");
    const auto t    = compareGames(slow, fast, false);
    REQUIRE(t.meeting.has_value());
    CHECK(t.meeting->a == 5);
    CHECK(t.meeting->b == 1);
    CHECK(compareBanner(t, slow.main, fast.main, false) ==
          "They part at 1.Nf3 (A) / 1.e4 (B), and meet again after 3.e4 (A) / 1.e4 (B): the same position by another "
          "order of moves.");
}

TEST_CASE("compare: F3 and Shift+F3 stop where the games part, where one goes on alone, and at notes one lacks") {
    const auto a = game("Garcia, Ana", "Martin, Luc", "2024.03.05", A_MOVES);
    // B with a comment on 3.e5 that A lacks.
    auto b_moves = B_MOVES;
    b_moves.replace(b_moves.find("3. e5"), 5, "3. e5 {The advance.}");
    const auto b = game("Navarro, Jose", "Kim, Soo", "2023.08.11", b_moves);
    const auto c = compareGames(a, b, false);
    CHECK(c.b_more[4].comments == 1);
    CHECK_FALSE(c.a_more[4].any());
    const auto stops = differenceStops(c);
    CHECK(stops == std::vector<std::size_t>{5, 21});
    CHECK(nextDifference(stops, 0, true) == std::optional<std::size_t>{5});
    CHECK(nextDifference(stops, 5, true) == std::optional<std::size_t>{21});
    CHECK(nextDifference(stops, 21, true) == std::optional<std::size_t>{5});  // round to the first
    CHECK(nextDifference(stops, 21, false) == std::optional<std::size_t>{5});
    CHECK(nextDifference(stops, 5, false) == std::optional<std::size_t>{21});  // round to the last
    CHECK(nextDifference(stops, 12, false) == std::optional<std::size_t>{5});
    CHECK_FALSE(nextDifference({}, 3, true).has_value());

    // B the first sixteen plies of A: it stops at A's seventeenth, where A goes on alone.
    const auto longer  = game("Garcia, Ana", "Martin, Luc", "2024.03.05", A_MOVES);
    const auto shorter = game("Garcia, Ana", "Martin, Luc", "2024.03.05",
                              "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7");
    const auto p       = compareGames(longer, shorter, false);
    CHECK_FALSE(p.parting.has_value());
    CHECK(differenceStops(p) == std::vector<std::size_t>{17});
    CHECK(compareBanner(p, longer.main, shorter.main, false) ==
          "The same moves up to 8…Bd7, where B ends, and the same notes.");
}

TEST_CASE("compare: two copies, what each has that the other lacks") {
    const auto a =
        game("Garcia, Ana", "Martin, Luc", "2024.03.05",
             "1. e4 e6 2. d4 {Central.} d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4", "[Annotator \"Roux\"]\n");
    const auto b = game("Garcia, Ana", "Martin, Luc", "2024.03.05",
                        "1. e4 e6 2. d4 d5 3. e5 {The advance.} c5 4. c3 $1 {[%cal Gf1d3] Solid.} Nc6 5. Nf3 Qb6 6. a3 "
                        "(6. Be2 cxd4) c4",
                        "[Annotator \"Moreau\"]\n");
    const auto c = compareGames(a, b, false);
    CHECK_FALSE(c.parting.has_value());
    CHECK(c.b_total.comments == 2);
    CHECK(c.b_total.variations == 1);
    CHECK(c.b_total.symbols == 1);
    CHECK(c.b_total.marks == 1);
    CHECK(c.a_total.comments == 1);
    CHECK(c.b_more[10].variations == 1);  // 6.Be2 in place of 6.a3
    CHECK(compareBanner(c, a.main, b.main, false) ==
          "The same moves: B has 2 comments, 1 variation, 1 symbol and 1 arrow or square that A lacks; A has 1 "
          "comment that B lacks.");
    CHECK(differenceStops(c) == std::vector<std::size_t>{3, 5, 7, 11});
    const auto same = compareGames(a, a, false);
    CHECK(compareBanner(same, a.main, a.main, false) == "The same moves, and the same notes.");
    CHECK(differenceStops(same).empty());
}

TEST_CASE("merge in words: the summary, what became of each game, a copy's annotator") {
    const auto base    = game("Garcia, Ana", "Martin, Luc", "2024.03.05", A_MOVES);
    const auto nk      = game("Navarro, Jose", "Kim, Soo", "2023.08.11", B_MOVES);
    const auto lo      = game("Laine, Eero", "Okafor, Ada", "2020.01.20",
                              "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 "
                              "O-O-O 10. h4 Kb8 11. h5 Ne7 12. Bh3 Nc8 13. O-O h6 14. Nh2 Be7");
    const auto sv      = game("Sorel, Anne", "Vidal, Marc", "2019.05.02",
                              "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Be2 cxd4 7. cxd4 Nh6");
    const auto shorter = game("Oduya, Kofi", "Berg, Lena", "2022.02.02", "1. e4 e6 2. d4 d5");
    const std::vector<GameTree> games{sv, nk, lo, shorter};
    const auto r = study::mergeGames(base, games);
    std::vector<std::string> names;
    for (const auto& g : games) names.push_back(mergeName(g.main, "?"));
    CHECK(names[2] == "Laine – Okafor, 2020");
    CHECK(mergeHeadline(r) == "4 games: 2 new variations and 1 sub-variation, 15 moves added");
    CHECK(mergeGameLine(r, 0, false, names) ==
          "Sorel – Vidal, 2019 leaves the game at 6.Be2: a new variation there, its players at its end.");
    CHECK(mergeGameLine(r, 2, false, names) ==
          "Laine – Okafor, 2020 follows the variation of Navarro – Kim, 2023 up to 13.O-O, then leaves it: it is "
          "added there as a sub-variation, its players at its end.");
    CHECK(mergeGameLine(r, 3, false, names) ==
          "Oduya – Berg, 2022 is a copy of the game: it has no note the game lacks.");
    CHECK(mergeDone(r) == "2 new variations and 1 sub-variation");

    // A game that follows a variation to its end, by other players: it adds nothing, and says so.
    const auto within =
        game("Ito, Ken", "Lund, Per", "2021.04.04", "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Be2 cxd4");
    const std::vector<GameTree> more{within};
    const auto again = study::mergeGames(r.tree, more);
    CHECK(mergeGameLine(again, 0, false, {"Ito – Lund, 2021"}) ==
          "Ito – Lund, 2021 follows the variation 6.Be2 up to 6…cxd4 and stops there: it adds nothing.");
    CHECK(mergeHeadline(again) == "1 game: nothing to add");

    // A copy's annotator: its tag, else its database and number, else "Copy N".
    CHECK(copyAnnotator(game("A", "B", "2024.01.01", "1. e4", "[Annotator \"Moreau\"]\n").main, "Club", 11, 2) ==
          "Moreau");
    CHECK(copyAnnotator(base.main, "Club 2024", 11, 2) == "Club 2024 #12");
    CHECK(copyAnnotator(base.main, "", std::nullopt, 3) == "Copy 3");
}
