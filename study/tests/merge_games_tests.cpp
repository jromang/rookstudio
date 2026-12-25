// Games merged into one (#189, mockup M24, board "Merge", point 13): each game a variation where it leaves the line,
// whole or cut ten plies after its departure, its players at its end; a game that follows a variation and leaves it a
// sub-variation of it; a game that never leaves adds nothing; another start position is left out; two copies of one
// game put together, symbols, arrows, comments (the second after its annotator's name), languages and variations of
// both kept; the summary's counts. The games are invented, their players too.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <string>
#include <vector>

#include <study/game_tree.hpp>
#include <study/merge_games.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>

using namespace fcg;
using namespace fcg::study;

namespace {

GameTree read(const std::string& pgn) {
    const auto r = readPgnGame(pgn);
    REQUIRE(r.tree.has_value());
    REQUIRE(r.error.empty());
    return *r.tree;
}

std::string headers(const std::string& white, const std::string& black, const std::string& date,
                    const std::string& result, const std::string& more = {}) {
    return "[Event \"Club\"]\n[Site \"?\"]\n[Date \"" + date + "\"]\n[Round \"?\"]\n[White \"" + white +
           "\"]\n[Black \"" + black + "\"]\n[Result \"" + result + "\"]\n" + more + "\n";
}

// The base: a French Advance of our own, as the mockup's.
const std::string BASE_MOVES =
    "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 O-O-O 10. h4 Kb8 11. Bh3 "
    "Ne7 12. O-O h6 13. Re1 g5";

GameTree base() { return read(headers("Garcia, Ana", "Martin, Luc", "2024.03.05", "*") + BASE_MOVES + " *\n"); }

// Leaves at 6.Be2, twenty plies after it.
GameTree sorelVidal() {
    return read(headers("Sorel, Anne", "Vidal, Marc", "2019.05.02", "1/2-1/2") +
                "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Be2 cxd4 7. cxd4 Nh6 8. b3 Nf5 9. Bb2 Bb4+ 10. Kf1 "
                "h5 11. g3 Bd7 12. Kg2 Rc8 13. Nc3 Nce7 14. Rc1 Kf8 15. Na4 Qa5 1/2-1/2\n");
}

// Leaves at 11.h5.
GameTree navarroKim() {
    return read(headers("Navarro, Jose", "Kim, Soo", "2023.08.11", "1/2-1/2") +
                "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 O-O-O 10. h4 "
                "Kb8 11. h5 Ne7 12. Bh3 Nc8 13. O-O Be7 14. Re1 h6 1/2-1/2\n");
}

// Follows Navarro – Kim up to 13.O-O, then 13...h6.
GameTree laineOkafor() {
    return read(headers("Laine, Eero", "Okafor, Ada", "2020.01.20", "1-0") +
                "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 O-O-O 10. h4 "
                "Kb8 11. h5 Ne7 12. Bh3 Nc8 13. O-O h6 14. Nh2 Be7 1-0\n");
}

const std::vector<ReplayMove>& movesOf(const GameTree& tree, int line) {
    return line < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(line)].moves;
}

}  // namespace

TEST_CASE("merge: a game leaving the line becomes a variation there, its players, year and result at its end") {
    const auto b = base();
    const std::vector<GameTree> others{sorelVidal()};
    const auto r = mergeGames(b, others);
    REQUIRE(r.games.size() == 1);
    const auto& g = r.games[0];
    CHECK(g.outcome == MergeOutcome::Variation);
    CHECK_FALSE(g.copy);
    CHECK(g.line == -1);
    CHECK(g.ply == 10);  // after 6.Be2's position: the moves before it
    CHECK(g.label == "Sorel – Vidal, 2019, ½-½");
    REQUIRE(r.tree.variations.size() == 1);
    const auto& v = r.tree.variations[0];
    CHECK(v.parent == -1);
    CHECK(v.from == 10);
    CHECK(v.moves.front().san == "Be2");
    CHECK(v.moves.size() == 20);
    CHECK(v.moves.back().notes.after == "Sorel – Vidal, 2019, ½-½");
    CHECK(g.moves == 20);
    CHECK(r.variations == 1);
    CHECK(r.sub_variations == 0);
    CHECK(r.moves == 20);
    // The base's own moves and headers are as they were.
    CHECK(r.tree.main.moves.size() == b.main.moves.size());
    CHECK(r.tree.main.header("White") == "Garcia, Ana");
    // Written and read back: the same tree.
    const auto again = read(writePgnGame(r.tree));
    CHECK(again.variations.size() == 1);
    CHECK(again.variations[0].moves.back().notes.after == "Sorel – Vidal, 2019, ½-½");
}

TEST_CASE("merge: a game that follows a merged variation and leaves it becomes its sub-variation") {
    const auto b = base();
    const std::vector<GameTree> others{navarroKim(), laineOkafor()};
    const auto r = mergeGames(b, others);
    REQUIRE(r.games.size() == 2);
    CHECK(r.games[0].outcome == MergeOutcome::Variation);
    CHECK(r.games[0].ply == 20);  // 11.h5 in place of 11.Bh3
    const auto& lo = r.games[1];
    CHECK(lo.outcome == MergeOutcome::SubVariation);
    CHECK(lo.line == r.games[0].added);  // Navarro – Kim's variation
    CHECK(lo.ply == 25);                 // up to 13.O-O
    CHECK(lo.followed == 0);             // made by the first game of the merge
    CHECK(movesOf(r.tree, lo.line)[static_cast<std::size_t>(lo.ply - 1 - 20)].san == "O-O");
    REQUIRE(r.tree.variations.size() == 2);
    const auto& sub = r.tree.variations[static_cast<std::size_t>(lo.added)];
    CHECK(sub.parent == lo.line);
    CHECK(sub.from == 25);
    CHECK(sub.moves.front().san == "h6");
    CHECK(sub.moves.back().notes.after == "Laine – Okafor, 2020, 1-0");
    CHECK(r.variations == 1);
    CHECK(r.sub_variations == 1);

    // The same when Navarro – Kim was merged before, by another merge: a variation of the base then.
    const std::vector<GameTree> first{navarroKim()};
    const auto earlier = mergeGames(b, first);
    const std::vector<GameTree> second{laineOkafor()};
    const auto later = mergeGames(earlier.tree, second);
    CHECK(later.games[0].outcome == MergeOutcome::SubVariation);
    CHECK(later.games[0].line == 0);
    CHECK(later.games[0].followed == -1);  // a line of the base: no game of this merge made it
    CHECK(later.base_lines == 1);
    CHECK(later.sub_variations == 1);
}

TEST_CASE("merge: a game that never leaves the line adds nothing") {
    auto b = base();
    // Its first twelve plies, by other players: it follows the game and stops before its end.
    const auto shorter = read(headers("Oduya, Kofi", "Berg, Lena", "2022.02.02", "1/2-1/2") +
                              "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 1/2-1/2\n");
    // And one that follows a variation of the base to its end.
    b.variations.push_back({-1, 20, {}, {}, false});
    {
        const auto nk = navarroKim();
        b.variations.back().moves.assign(nk.main.moves.begin() + 20, nk.main.moves.end());
    }
    const auto within = read(headers("Ito, Ken", "Lund, Per", "2021.04.04", "0-1") +
                             "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 "
                             "O-O-O 10. h4 Kb8 11. h5 Ne7 12. Bh3 Nc8 0-1\n");
    const std::vector<GameTree> others{shorter, within};
    const auto r = mergeGames(b, others);
    CHECK(r.games[0].outcome == MergeOutcome::Nothing);
    CHECK(r.games[0].line == -1);
    CHECK(r.games[0].ply == 12);
    CHECK(r.games[1].outcome == MergeOutcome::Nothing);
    CHECK(r.games[1].line == 0);
    CHECK(r.games[1].ply == 24);
    CHECK(r.nothing == 2);
    CHECK(r.moves == 0);
    CHECK_FALSE(r.any());
    CHECK(r.tree.variations.size() == 1);
}

TEST_CASE("merge: each variation cut ten plies after its departure, the game named after the cut") {
    const auto b = base();
    const std::vector<GameTree> others{sorelVidal(), navarroKim()};
    MergeOptions options;
    options.cut  = 10;
    const auto r = mergeGames(b, others, options);
    REQUIRE(r.tree.variations.size() == 2);
    CHECK(r.tree.variations[0].moves.size() == 10);
    CHECK(r.tree.variations[0].moves.back().san == "h5");  // 10...h5, the tenth ply from 6.Be2
    CHECK(r.tree.variations[0].moves.back().notes.after == "… Sorel – Vidal, 2019, ½-½");
    CHECK(r.games[0].cut);
    // Navarro – Kim has eight plies after its departure: whole, without "…".
    CHECK(r.tree.variations[1].moves.size() == 8);
    CHECK(r.tree.variations[1].moves.back().notes.after == "Navarro – Kim, 2023, ½-½");
    CHECK_FALSE(r.games[1].cut);
    CHECK(r.moves == 18);
}

TEST_CASE("merge: a game from another start position is left out, and said so") {
    const auto b     = base();
    const auto other = read(headers("Sorel, Anne", "Vidal, Marc", "2019.05.02", "*",
                                    "[SetUp \"1\"]\n[FEN \"4k3/8/8/8/8/8/4P3/4K3 w - - 0 1\"]\n") +
                            "1. e4 Kd7 *\n");
    const std::vector<GameTree> others{other};
    const auto r = mergeGames(b, others);
    CHECK(r.games[0].outcome == MergeOutcome::OtherStart);
    CHECK(r.other_start == 1);
    CHECK(r.nothing == 0);
    CHECK(r.tree.variations.empty());
    CHECK(r.tree.main.moves.size() == b.main.moves.size());
    CHECK_FALSE(sameStart(b.main, other.main));
}

TEST_CASE("merge: two copies of one game, the notes of both kept") {
    const auto a = read(headers("Garcia, Ana", "Martin, Luc", "2024.03.05", "1/2-1/2", "[Annotator \"Roux\"]\n") +
                        "1. e4 e6 2. d4 d5 3. e5 {The advance.} c5 4. c3 $1 Nc6 5. Nf3 {[%lang fr] Le plan.} Qb6 6. a3 "
                        "c4 (6... a5 7. Bd3) 7. Nbd2 Na5 8. Rb1 {Planning b4.} Bd7 9. g3 1/2-1/2\n");
    const auto b = read(headers("Garcia, Ana", "Martin, Luc", "2024.03.05", "1/2-1/2", "[Annotator \"Moreau\"]\n") +
                        "1. e4 e6 2. d4 d5 3. e5 {The advance.} c5 4. c3 $1 $14 {[%csl Gd4][%cal Gf1d3] A solid "
                        "choice.} Nc6 5. Nf3 {[%lang fr] Un plan.} {[%lang de] Der Plan.} Qb6 6. a3 {Prevents Bb4.} c4 "
                        "(6... a5 7. Bd3 {Natural.}) (6... cxd4 7. cxd4) 7. Nbd2 Na5 8. Rb1 {Preparing b4.} Bd7 9. Bd3 "
                        "1/2-1/2\n");
    CHECK(isCopyOf(a.main, b.main));
    const std::vector<GameTree> others{b};
    const auto r  = mergeGames(a, others);
    const auto& g = r.games[0];
    CHECK(g.copy);
    CHECK(g.annotator == "Moreau");
    const auto& m = r.tree.main.moves;
    // An identical comment, once.
    CHECK(m[4].notes.after == "The advance.");
    // Symbols joined without duplicates, arrows and squares joined, a comment only the copy has kept as it is.
    CHECK(m[6].notes.nags == std::vector<uint8_t>{1, 14});
    REQUIRE(m[6].notes.arrows.size() == 1);
    CHECK(m[6].notes.arrows[0].colour == 'G');
    REQUIRE(m[6].notes.squares.size() == 1);
    CHECK(m[6].notes.after == "A solid choice.");
    // Each language alike: a different text after the annotator's name in its language, a new language added.
    REQUIRE(m[8].notes.after_langs.size() == 2);
    CHECK(m[8].notes.after_langs[0].lang == "fr");
    CHECK(m[8].notes.after_langs[0].text == "Le plan. Moreau: Un plan.");
    CHECK(m[8].notes.after_langs[1].lang == "de");
    CHECK(m[8].notes.after_langs[1].text == "Der Plan.");
    CHECK(m[10].notes.after == "Prevents Bb4.");
    // Two different comments: the base's, then the copy's after its annotator's name.
    CHECK(m[14].notes.after == "Planning b4. Moreau: Preparing b4.");
    // The copy's variations at their branch points: the one the base has gets its comment, the other is added.
    REQUIRE(r.tree.variations.size() == 3);
    CHECK(r.tree.variations[0].moves.back().notes.after == "Natural.");
    const auto& cxd4 = r.tree.variations[2];
    CHECK(cxd4.parent == -1);
    CHECK(cxd4.from == 11);
    CHECK(cxd4.moves.front().san == "cxd4");
    CHECK(cxd4.moves.back().notes.after.empty());  // the copy's own analysis: no game named
    // A different ending is a departure.
    const auto& end = r.tree.variations[1];
    CHECK(end.from == 16);
    CHECK(end.moves.front().san == "Bd3");
    CHECK(end.moves.back().notes.after == "Garcia – Martin, 2024, ½-½");
    CHECK(g.outcome == MergeOutcome::Variation);
    CHECK(g.comments == 6);
    CHECK(g.symbols == 1);
    CHECK(g.marks == 2);
    CHECK(r.comments == 6);
    CHECK(r.variations == 2);
    CHECK(r.noted.size() == 5);
    // The base's headers kept.
    CHECK(r.tree.main.header("Annotator") == "Roux");

    // Merged once more: nothing new.
    const auto twice = mergeGames(r.tree, others);
    CHECK(twice.games[0].comments == 0);
    CHECK(twice.games[0].symbols == 0);
    CHECK(twice.games[0].marks == 0);
    CHECK(twice.moves == 0);
    CHECK(twice.nothing == 1);

    // Without an Annotator tag: the name given, else "Copy 2".
    auto unnamed = b;
    unnamed.main.headers.erase(std::remove_if(unnamed.main.headers.begin(), unnamed.main.headers.end(),
                                              [](const auto& h) { return h.first == "Annotator"; }),
                               unnamed.main.headers.end());
    const std::vector<GameTree> plain{unnamed};
    CHECK(mergeGames(a, plain).tree.main.moves[14].notes.after == "Planning b4. Copy 2: Preparing b4.");
    MergeOptions named;
    named.annotators = {"Club 2024 #12"};
    CHECK(mergeGames(a, plain, named).tree.main.moves[14].notes.after == "Planning b4. Club 2024 #12: Preparing b4.");
}

TEST_CASE("merge: notes joined, mark by mark and comment by comment") {
    MoveNotes into, from;
    into.arrows.push_back({'G', 12, 28});
    from.arrows.push_back({'R', 12, 28});  // the same squares in another colour: the base's kept
    from.arrows.push_back({'Y', 6, 21});
    from.squares.push_back({'B', 27, -1});
    into.nags         = {14};
    from.nags         = {14, 2};  // ? before the position's symbol
    const auto joined = mergeNotes(into, from, "Moreau");
    CHECK(joined.marks == 2);
    CHECK(joined.symbols == 1);
    CHECK(into.arrows.size() == 2);
    CHECK(into.arrows[0].colour == 'G');
    CHECK(into.nags == std::vector<uint8_t>{2, 14});

    std::string text = "Good.";
    CHECK_FALSE(joinComment(text, " Good. ", "Moreau"));
    CHECK(joinComment(text, "Better.", "Moreau"));
    CHECK(text == "Good. Moreau: Better.");
    CHECK_FALSE(joinComment(text, "Better.", "Moreau"));  // joined so before
    std::string empty;
    CHECK(joinComment(empty, "Only here.", "Moreau"));
    CHECK(empty == "Only here.");
}

TEST_CASE("merge: the summary's counts come from the result") {
    const auto b     = base();
    const auto other = read(headers("Sorel, Anne", "Vidal, Marc", "2019.05.02", "*",
                                    "[SetUp \"1\"]\n[FEN \"4k3/8/8/8/8/8/4P3/4K3 w - - 0 1\"]\n") +
                            "1. e4 Kd7 *\n");
    const auto shorter =
        read(headers("Oduya, Kofi", "Berg, Lena", "2022.02.02", "1/2-1/2") + "1. e4 e6 2. d4 d5 1/2-1/2\n");
    // Laine – Okafor with a variation of its own on a move it adds: kept, as a sub-variation.
    auto lo = laineOkafor();
    {
        const auto with = read(headers("Laine, Eero", "Okafor, Ada", "2020.01.20", "1-0") +
                               "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 c4 7. Nbd2 Na5 8. Rb1 Bd7 9. g3 "
                               "O-O-O 10. h4 Kb8 11. h5 Ne7 12. Bh3 Nc8 13. O-O h6 (13... Be7 14. Re1) 14. Nh2 {With "
                               "f4 next.} Be7 1-0\n");
        lo              = with;
    }
    std::atomic<std::size_t> done{0};
    MergeOptions options;
    options.done = &done;
    const std::vector<GameTree> others{sorelVidal(), navarroKim(), lo, shorter, other};
    const auto r = mergeGames(b, others, options);
    CHECK(done.load() == 5);
    CHECK(r.games.size() == 5);
    CHECK(r.variations == 2);
    // Laine – Okafor's departure; its own 13...Be7, an alternative to that departure, is Navarro – Kim's line.
    CHECK(r.sub_variations == 1);
    CHECK(r.moves == 20 + 8 + 3);
    CHECK(r.nothing == 1);  // the shorter game
    CHECK(r.other_start == 1);
    CHECK(r.games[2].lines == 1);
    CHECK(r.tree.variations[2].moves[1].notes.after == "With f4 next.");
    CHECK(r.base_lines == 0);
}

TEST_CASE("merge: a game that follows a line to its end and goes on is added after it") {
    const auto b = read(headers("Garcia, Ana", "Martin, Luc", "2024.03.05", "*") + "1. e4 e6 2. d4 d5 *\n");
    const auto more =
        read(headers("Sorel, Anne", "Vidal, Marc", "2019.05.02", "1-0") + "1. e4 e6 2. d4 d5 3. e5 c5 1-0\n");
    const std::vector<GameTree> others{more};
    const auto r = mergeGames(b, others);
    // A copy by its moves (the base's are its first ones): the line grows, the game named at the end.
    CHECK(r.games[0].outcome == MergeOutcome::Extended);
    CHECK(r.tree.main.moves.size() == 6);
    CHECK(r.tree.main.moves.back().notes.after == "Sorel – Vidal, 2019, 1-0");
    CHECK(r.moves == 2);
    REQUIRE(r.extended.size() == 1);
    CHECK(r.extended[0] == std::pair<int, int>{-1, 4});
}

TEST_CASE("merge: a game's label and a copy told apart from another game") {
    CHECK(gameLabel("Sorel, Anne", "Vidal, Marc", 2019, '=') == "Sorel – Vidal, 2019, ½-½");
    CHECK(gameLabel("Sorel", "?", 0, '*') == "Sorel – ?");
    ReplayGame lichess;
    lichess.headers = {{"White", "Sorel"}, {"Black", "Vidal"}, {"Date", "????.??.??"}, {"UTCDate", "2019.03.04"}};
    CHECK(gameDate(lichess) == "2019.03.04");
    CHECK(gameLabel(lichess).find("2019") != std::string::npos);
    CHECK(gameLabel("?", "", 0, '1').empty());
    CHECK(yearOf("2019.??.??") == 2019);
    CHECK(yearOf("????.??.??") == 0);
    const auto a = base();
    // The same players and date, another game of theirs that parts early: not a copy.
    const auto early = read(headers("Garcia, Ana", "Martin, Luc", "2024.03.05", "*") + "1. e4 c5 2. Nf3 d6 *\n");
    CHECK_FALSE(isCopyOf(a.main, early.main));
    // Other players, other moves at the end: not a copy.
    CHECK_FALSE(isCopyOf(a.main, navarroKim().main));
}
