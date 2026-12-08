// A repertoire and the games played (#178, mockup M23, board 5): a game put into a repertoire up to a move (the side's
// moves the user's, the opponent's prepared replies, a move of the user's that differs kept and said), where a game
// leaves the databases' theory, the new games grouped by the line they leave the repertoire in and how, and the
// positions followed in live games.

#include <doctest/doctest.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/pgn_reader.hpp>
#include <study/repertoire.hpp>
#include <study/repertoire_games.hpp>
#include <study/repertoire_tree.hpp>
#include <study/scan_board.hpp>
#include <study/tree.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;
using fcg::GameTree;

namespace {

GameTree linesOf(const std::string& movetext) {
    const auto read = readPgnGame("[Event \"Repertoire\"]\n\n" + movetext + "\n");
    REQUIRE(read.tree);
    REQUIRE_MESSAGE(read.error.empty(), read.error);
    return *read.tree;
}

std::vector<std::string> sans(const std::string& text) {
    std::istringstream in(text);
    std::vector<std::string> out;
    for (std::string s; in >> s;) out.push_back(s);
    return out;
}

std::vector<chess::Move> movesOf(const std::string& text) {
    chess::Board board;
    std::vector<chess::Move> moves;
    for (const auto& san : sans(text)) {
        moves.push_back(chess::uci::parseSan(board, san));
        board.makeMove<false>(moves.back());
    }
    return moves;
}

uint64_t keyAfter(const std::string& text) {
    chess::Board board;
    for (const auto& m : movesOf(text)) board.makeMove<false>(m);
    ScanBoard scan;
    REQUIRE(scan.set(board));
    return scan.key();
}

std::vector<std::string> sansOf(const Addition& plan) {
    std::vector<std::string> out;
    for (const auto& m : plan.moves) out.push_back(m.san);
    return out;
}

void repeat(std::vector<Spec>& specs, int times, const std::string& moves, char result = '1') {
    for (int i = 0; i < times; ++i) specs.push_back({moves, result});
}

// The game of the mockup, Black's French: the Advance, then 6. Be2 where the repertoire stops.
const char* GAME = "e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6 Be2 cxd4 cxd4 Nh6 Nc3 Nf5 Nb5";

}  // namespace

TEST_CASE("repertoire games: a game added up to a move, the side's moves the user's, the opponent's prepared") {
    const auto lines = linesOf("1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 *");
    const Repertoire rep(lines, chess::Color::BLACK);
    const auto game = movesOf(GAME);

    // Up to 5... Qb6: nothing new.
    auto plan = planAddition(rep, game, 10);
    CHECK(plan.upto == 10);
    CHECK(plan.empty());
    CHECK_FALSE(plan.kept);
    CHECK(plan.positions == 0);

    // Up to 6. Be2: one more reply prepared, the user's move after it missing (a gap).
    plan = planAddition(rep, game, 11);
    REQUIRE(plan.moves.size() == 1);
    CHECK(plan.moves[0].ply == 10);
    CHECK(plan.moves[0].san == "Be2");
    CHECK_FALSE(plan.moves[0].own);
    CHECK(plan.positions == 1);
    CHECK(plan.ends_on_reply);

    // Up to 7... Nh6: 6... cxd4 and 7... Nh6 the user's, the line ending on the user's move.
    plan = planAddition(rep, game, 14);
    CHECK(sansOf(plan) == sans("Be2 cxd4 cxd4 Nh6"));
    CHECK(plan.own() == 2);
    CHECK(plan.moves[1].own);
    CHECK(plan.moves[1].ply == 11);
    CHECK(plan.positions == 4);
    CHECK_FALSE(plan.ends_on_reply);

    // Up to 8. Nc3, the mockup's default: five moves, five positions, a gap at the end.
    plan = planAddition(rep, game, 15);
    CHECK(sansOf(plan) == sans("Be2 cxd4 cxd4 Nh6 Nc3"));
    CHECK(plan.own() == 2);
    CHECK(plan.positions == 5);
    CHECK(plan.ends_on_reply);

    // Past the game's end: its moves.
    CHECK(planAddition(rep, game, 100).upto == game.size());

    // Added: the lines read back with them, the repertoire five positions larger, 6. Be2 answered by 6... cxd4.
    auto added = lines;
    CHECK(applyAddition(added, game, plan) == 5);
    const Repertoire after(added, chess::Color::BLACK);
    CHECK(after.size() == rep.size() + 5);
    const auto* be2 = after.at(keyAfter("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6 Be2"));
    REQUIRE(be2);
    CHECK(be2->own);
    REQUIRE(be2->moves.size() == 1);
    CHECK(be2->moves[0].san == "cxd4");
    // Planned again on the lines as they are: nothing new.
    CHECK(planAddition(after, game, 15).empty());
}

TEST_CASE("repertoire games: the user's own move that differs stays, and is said; an opponent's other reply is added") {
    const auto game = movesOf(GAME);
    // The repertoire answers 6. Be2 with 6... Nh6: the game's 6... cxd4 and what follows are not taken.
    const auto lines = linesOf("1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Be2 Nh6 *");
    const Repertoire rep(lines, chess::Color::BLACK);
    auto plan = planAddition(rep, game, 15);
    CHECK(plan.empty());
    REQUIRE(plan.kept);
    CHECK(plan.kept->ply == 11);
    CHECK(plan.kept->game_move == "cxd4");
    CHECK(plan.kept->yours == sans("Nh6"));
    CHECK_FALSE(plan.ends_on_reply);
    auto same = lines;
    CHECK(applyAddition(same, game, plan) == 0);
    CHECK(Repertoire(same, chess::Color::BLACK).size() == rep.size());

    // The Winawer answered by 4... Ne7: the game's 4... c5 is not taken.
    const auto winawer = linesOf("1. e4 e6 2. d4 d5 3. e5 (3. Nc3 Bb4 4. e5 Ne7) 3... c5 *");
    const Repertoire w(winawer, chess::Color::BLACK);
    const auto other = movesOf("e4 e6 d4 d5 Nc3 Bb4 e5 c5 a3");
    plan             = planAddition(w, other, 9);
    CHECK(plan.empty());
    REQUIRE(plan.kept);
    CHECK(plan.kept->ply == 7);
    CHECK(plan.kept->yours == sans("Ne7"));

    // An opponent's reply the repertoire does not have: added beside the others, with the user's move after it.
    const auto tarrasch = movesOf("e4 e6 d4 d5 Nd2 c5");
    plan                = planAddition(w, tarrasch, 6);
    CHECK(sansOf(plan) == sans("Nd2 c5"));
    CHECK_FALSE(plan.moves[0].own);
    CHECK(plan.moves[1].own);
    CHECK(plan.positions == 2);
    CHECK_FALSE(plan.ends_on_reply);
    auto more = winawer;
    CHECK(applyAddition(more, tarrasch, plan) == 2);
    const Repertoire grown(more, chess::Color::BLACK);
    const auto* branching = grown.at(keyAfter("e4 e6 d4 d5"));
    REQUIRE(branching);
    CHECK(branching->moves.size() == 3);

    // By another move order: the moves up to the lines' position added as a variation, those after it found there.
    const auto order = movesOf("d4 e6 e4 d5 Nc3 Bb4 e5 Ne7 a3");
    plan             = planAddition(w, order, 9);
    CHECK(sansOf(plan) == sans("d4 e6 e4 a3"));
    CHECK(plan.positions == 3);  // after 1. d4, after 1... e6, after 5. a3: 2. e4 comes to the lines' position
    CHECK(plan.ends_on_reply);
    auto transposed = winawer;
    CHECK(applyAddition(transposed, order, plan) == 4);
    const Repertoire t(transposed, chess::Color::BLACK);
    CHECK(t.size() == w.size() + 3);
    CHECK(t.has(keyAfter("e4 e6 d4 d5 Nc3 Bb4 e5 Ne7"), [&] {
        ScanBoard scan;
        chess::Board board;
        for (const auto& m : movesOf("e4 e6 d4 d5 Nc3 Bb4 e5 Ne7")) board.makeMove<false>(m);
        REQUIRE(scan.set(board));
        return scan.encode(codedMove(chess::uci::parseSan(board, "a3")));
    }()));
}

TEST_CASE("repertoire games: where a game leaves the databases' theory") {
    std::vector<Spec> a, b;
    repeat(a, 30, "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6");
    repeat(a, 6, "1. e4 e6 2. d4 d5 3. e5 c5 4. Nf3 cxd4");
    repeat(b, 6, "1. e4 e6 2. d4 d5 3. e5 c5 4. Nf3 Nc6");
    const auto first  = database("repertoire_games_theory_a", make(a));
    const auto second = database("repertoire_games_theory_b", make(b));
    std::vector<TreeBase> bases;
    for (const auto& db : {first, second}) {
        TreeProgress progress;
        std::atomic<bool> cancel{false};
        REQUIRE(buildTree(*db, *db->snapshot(), {}, progress, cancel).error.empty());
        bases.push_back({db->snapshot(), Tree::open(db->folder())});
    }
    const auto game = movesOf("e4 e6 d4 d5 e5 c5 Nf3 cxd4 Nxd4");
    // 4. Nf3 in 12 games of the two databases together: theory; 4... cxd4 in 6, under 10: the game leaves it there.
    CHECK(theoryEnd(treeMoves(bases), game) == 7);
    // One database alone: 4. Nf3 in 6 games.
    CHECK(theoryEnd(treeMoves({bases[0]}), game) == 6);
    // A higher bar, a lower one.
    CHECK(theoryEnd(treeMoves(bases), game, 13) == 6);
    CHECK(theoryEnd(treeMoves(bases), game, 6) == 8);
    // Every move played often enough: none; no tree at all: its first move.
    CHECK_FALSE(theoryEnd(treeMoves(bases), movesOf("e4 e6 d4 d5 e5 c5 c3")));
    CHECK(theoryEnd(MovesAt{}, game) == 0);
    CHECK_FALSE(theoryEnd(treeMoves(bases), {}));
}

TEST_CASE("repertoire games: the new games grouped by the line they leave the repertoire in, and how") {
    const auto lines =
        linesOf("1. e4 e6 2. d4 d5 3. e5 (3. Nc3 Bb4 4. e5 c5) (3. exd5 exd5) 3... c5 4. c3 Nc6 5. Nf3 Qb6 *");
    const Repertoire rep(lines, chess::Color::BLACK);
    const auto rows = repertoireRows(rep);
    // The top row, then the Advance, the Winawer, the Exchange.
    REQUIRE(rows.size() == 4);
    CHECK(rows[0].line() == sans("e4 e6 d4 d5"));
    CHECK(rows[1].line() == sans("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6"));
    CHECK(rows[2].line() == sans("e4 e6 d4 d5 Nc3 Bb4 e5 c5"));
    CHECK(rows[3].line() == sans("e4 e6 d4 d5 exd5 exd5"));

    std::vector<Spec> old, specs;
    repeat(old, 7, "1. e4 e6 2. d4 d5 3. e5 c5 4. Nf3 Nc6");                          // before the last visit: not new
    repeat(specs, 5, "1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Be2 cxd4");  // to the line's end
    repeat(specs, 4, "1. e4 e6 2. d4 d5 3. e5 c5 4. Nf3 cxd4", '0');                  // a gap: 4. Nf3
    repeat(specs, 3, "1. e4 e6 2. d4 d5 3. Nc3 Bb4 4. e5 b6");  // 4. e5 prepared, Black went another way
    repeat(specs, 2, "1. e4 e6 2. d4 d5 3. Nd2 c5", '=');       // a gap where the opponent has replies ready
    repeat(specs, 2, "1. e4 e6 2. d4 d5 3. exd5 exd5");         // ended in the lines
    repeat(specs, 2, "1. e4 c5 2. Nf3 d6");                     // Black never in the lines
    repeat(specs, 1, "1. d4 d5 2. c4 e6");                      // nor here
    Spec fen;
    fen.moves = "2. d4 d5 3. e5 c5";
    fen.fen   = "rnbqkbnr/pppp1ppp/4p3/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2";
    specs.push_back(fen);  // a start of its own: left out
    auto games = make(old);
    for (auto& g : make(specs)) games.push_back(std::move(g));
    const auto db       = database("repertoire_games_lines", std::move(games));
    const auto snapshot = db->snapshot();
    REQUIRE(snapshot->games() == 7 + specs.size());

    // One passage, as the measure reads it.
    const auto p = passage(rep, *snapshot, 7 + 5);
    CHECK(p.leaves == Leaves::Gap);
    CHECK(p.at == keyAfter("e4 e6 d4 d5 e5 c5"));
    CHECK(p.plies == 6);
    CHECK(p.own == 3);
    CHECK_FALSE(passage(rep, *snapshot, 7 + 16).inLines());  // 1. e4 c5
    CHECK_FALSE(passage(rep, *snapshot, 7 + 19).inLines());  // its own start

    std::atomic<bool> cancel{false};
    JobProgress progress;
    const auto measure = measureLines(rep, rows, {{snapshot, 7}}, cancel, &progress);
    CHECK_FALSE(measure.cancelled);
    CHECK(measure.read == std::vector<uint64_t>{specs.size()});
    CHECK(measure.in_lines == std::vector<uint64_t>{16});
    CHECK(progress.done == specs.size());
    CHECK(progress.total == specs.size());
    const auto& groups = measure.all;
    REQUIRE(groups.size() == 4);

    // The top row: 3. Nd2, a gap where the opponent has three replies ready.
    CHECK(groups[0].row == 0);
    CHECK(groups[0].games == 2);
    REQUIRE(groups[0].exits.size() == 1);
    CHECK(groups[0].exits[0].leaves == Leaves::Gap);
    CHECK(groups[0].exits[0].san == "Nd2");
    CHECK(groups[0].exits[0].line == sans("e4 e6 d4 d5"));

    // The Advance: 5 to its end, 4 by 4. Nf3, a gap.
    CHECK(groups[1].row == 1);
    CHECK(groups[1].line == rows[1].line());
    CHECK(groups[1].games == 9);
    REQUIRE(groups[1].exits.size() == 2);
    CHECK(groups[1].exits[0].leaves == Leaves::LineEnd);
    CHECK(groups[1].exits[0].games == 5);
    CHECK(groups[1].exits[0].san.empty());
    CHECK(groups[1].exits[0].line == rows[1].line());
    CHECK(groups[1].exits[1].leaves == Leaves::Gap);
    CHECK(groups[1].exits[1].games == 4);
    CHECK(groups[1].exits[1].san == "Nf3");
    CHECK(groups[1].exits[1].line == sans("e4 e6 d4 d5 e5 c5"));
    CHECK(groups[1].games_of.size() == 9);
    for (const auto& ref : groups[1].games_of) {
        CHECK(ref.source == 0);
        CHECK(ref.id >= 7);
        CHECK(ref.id < 16);
    }

    // The Winawer: 4. e5 prepared, Black's 4... b6 not the user's.
    CHECK(groups[2].row == 2);
    CHECK(groups[2].games == 3);
    REQUIRE(groups[2].exits.size() == 1);
    CHECK(groups[2].exits[0].leaves == Leaves::Other);
    CHECK(groups[2].exits[0].san == "e5");
    CHECK(groups[2].exits[0].line == sans("e4 e6 d4 d5 Nc3 Bb4 e5"));

    // The Exchange: the games ended in the lines.
    CHECK(groups[3].row == 3);
    CHECK(groups[3].games == 2);
    REQUIRE(groups[3].exits.size() == 1);
    CHECK(groups[3].exits[0].leaves == Leaves::Ended);

    // From the start of the database: the 7 games before the visit too, by 4. Nf3.
    const auto whole = measureLines(rep, rows, {{snapshot, 0}}, cancel);
    CHECK(whole.in_lines == std::vector<uint64_t>{23});
    CHECK(whole.all[1].games == 16);
    CHECK(whole.all[1].exits[0].leaves == Leaves::Gap);
    CHECK(whole.all[1].exits[0].games == 11);

    // Two sources: each its groups, and all of them together as the groups merged.
    const auto two = measureLines(rep, rows, {{snapshot, 7}, {snapshot, 0}}, cancel);
    REQUIRE(two.by_source.size() == 2);
    CHECK(two.in_lines == std::vector<uint64_t>{16, 23});
    auto merged = two.by_source[0];
    mergeGroups(merged, two.by_source[1]);
    REQUIRE(merged.size() == two.all.size());
    for (std::size_t i = 0; i < merged.size(); ++i) {
        CHECK(merged[i].row == two.all[i].row);
        CHECK(merged[i].games == two.all[i].games);
        REQUIRE(merged[i].exits.size() == two.all[i].exits.size());
        for (std::size_t e = 0; e < merged[i].exits.size(); ++e) {
            CHECK(merged[i].exits[e].games == two.all[i].exits[e].games);
            CHECK(merged[i].exits[e].san == two.all[i].exits[e].san);
        }
        CHECK(merged[i].games_of.size() == two.all[i].games_of.size());
    }
    // Merged into nothing: the same groups.
    std::vector<LineGroup> none;
    mergeGroups(none, measure.all);
    CHECK(none.size() == measure.all.size());

    // Cancelled: nothing grouped.
    std::atomic<bool> stop{true};
    CHECK(measureLines(rep, rows, {{snapshot, 0}}, stop).cancelled);
}

TEST_CASE("repertoire games: a line that ends on the opponent's move, the user's move missing there") {
    const auto lines = linesOf("1. e4 e6 2. d4 d5 3. e5 c5 4. c3 *");
    const Repertoire rep(lines, chess::Color::BLACK);
    const auto rows = repertoireRows(rep);
    const std::vector<GamePassage> games{
        {{0, 1}, passage(rep, movesOf("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3"))},
        {{0, 2}, passage(rep, movesOf("e4 e6 d4 d5 e5 c5 c3 Qb6"))},
        {{1, 0}, passage(rep, movesOf("e4 e6 d4 d5 e5 c5"))},
    };
    CHECK(games[0].passage.leaves == Leaves::Missing);
    CHECK(games[0].passage.plies == 7);
    CHECK(games[2].passage.leaves == Leaves::Ended);
    const auto groups = groupByLine(rep, rows, games);
    REQUIRE(groups.size() == 1);
    CHECK(groups[0].games == 3);
    REQUIRE(groups[0].exits.size() == 2);
    // The two games where the user's move is missing after 4. c3, whatever they played: one exit.
    CHECK(groups[0].exits[0].leaves == Leaves::Missing);
    CHECK(groups[0].exits[0].games == 2);
    CHECK(groups[0].exits[0].san == "c3");
    CHECK(groups[0].exits[0].line == sans("e4 e6 d4 d5 e5 c5 c3"));
    CHECK(groups[0].exits[1].leaves == Leaves::Ended);
}

TEST_CASE("repertoire games: a followed position matched by a live game's moves, once, whatever the move order") {
    const auto followed = keyAfter("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6 Be2");
    PositionWatch watch({followed});
    const auto game  = movesOf(GAME);
    const auto first = [&](std::size_t n) { return std::span<const chess::Move>(game).first(n); };
    // Seen first before it: nothing; then the move that reaches it, once.
    CHECK(watch.update("round/1", first(4)).empty());
    CHECK(watch.update("round/1", first(10)).empty());
    auto events = watch.update("round/1", first(11));
    REQUIRE(events.size() == 1);
    CHECK(events[0].ply == 10);
    CHECK(events[0].san == "Be2");
    CHECK(events[0].key == followed);
    CHECK_FALSE(events[0].left);
    CHECK(watch.update("round/1", first(13)).empty());
    // Sent again as it was: nothing.
    CHECK(watch.update("round/1", first(13)).empty());

    // A game seen first past it: what it played before was not live here.
    CHECK(watch.update("round/2", first(12)).empty());
    CHECK(watch.update("round/2", first(15)).empty());

    // Two moves at once (a stream's pause): the one that reached it.
    CHECK(watch.update("round/3", first(9)).empty());
    events = watch.update("round/3", first(12));
    REQUIRE(events.size() == 1);
    CHECK(events[0].ply == 10);

    // Another move order to the same position.
    const auto order = movesOf("e4 e6 d4 d5 e5 c5 Nf3 Nc6 c3 Qb6 Be2");
    CHECK(watch.update("round/4", std::span<const chess::Move>(order).first(2)).empty());
    events = watch.update("round/4", order);
    REQUIRE(events.size() == 1);
    CHECK(events[0].ply == 10);
    CHECK(events[0].san == "Be2");
    CHECK(watch.games() == 4);
}

TEST_CASE("repertoire games: a repertoire followed whole tells when a live game leaves its lines") {
    const auto rep = std::make_shared<const Repertoire>(linesOf("1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 *"),
                                                        chess::Color::BLACK);
    PositionWatch watch(rep);
    const auto game  = movesOf(GAME);
    const auto first = [&](std::size_t n) { return std::span<const chess::Move>(game).first(n); };
    CHECK(watch.update("a", first(2)).empty());
    // In the lines to their end, so far: nothing.
    CHECK(watch.update("a", first(10)).empty());
    // 6. Be2 goes on past the line's end.
    auto events = watch.update("a", first(11));
    REQUIRE(events.size() == 1);
    CHECK(events[0].left);
    CHECK(events[0].leaves == Leaves::LineEnd);
    CHECK(events[0].ply == 10);
    CHECK(events[0].san == "Be2");
    CHECK(events[0].key == keyAfter("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6"));
    CHECK(watch.update("a", first(14)).empty());

    // 4. Nf3, a gap.
    const auto gap = movesOf("e4 e6 d4 d5 e5 c5 Nf3 Nc6");
    CHECK(watch.update("b", std::span<const chess::Move>(gap).first(5)).empty());
    events = watch.update("b", gap);
    REQUIRE(events.size() == 1);
    CHECK(events[0].leaves == Leaves::Gap);
    CHECK(events[0].san == "Nf3");
    CHECK(events[0].ply == 6);

    // A game that never came into the lines, and one first seen out of them: nothing.
    const auto sicilian = movesOf("e4 c5 Nf3 d6");
    CHECK(watch.update("c", std::span<const chess::Move>(sicilian).first(1)).empty());
    CHECK(watch.update("c", sicilian).empty());
    CHECK(watch.update("d", gap).empty());
    CHECK(watch.update("d", movesOf("e4 e6 d4 d5 e5 c5 Nf3 Nc6 Be2")).empty());
}

TEST_CASE("repertoire games: where games leave a line is said along that line, whatever order reached it first") {
    // The Exchange's position after 4. Nf3 is first reached by 2. Nf3 ... 4. d4 (a variation read before), and shown
    // in the tree in the row of 3. exd5 under 2. d4.
    const auto lines =
        linesOf("1. e4 e6 2. d4 (2. Nf3 d5 3. exd5 exd5 4. d4) 2... d5 3. e5 (3. exd5 exd5 4. Nf3 Nf6) 3... c5 *");
    const Repertoire rep(lines, chess::Color::BLACK);
    const auto rows = repertoireRows(rep);
    const auto at   = keyAfter("e4 e6 d4 d5 exd5 exd5 Nf3");
    REQUIRE(rep.lineTo(at) == sans("e4 e6 Nf3 d5 exd5 exd5 d4"));
    const std::vector<GamePassage> games{{{0, 0}, passage(rep, movesOf("e4 e6 d4 d5 exd5 exd5 Nf3 Bd6"))}};
    REQUIRE(games[0].passage.leaves == Leaves::Other);
    const auto groups = groupByLine(rep, rows, games);
    REQUIRE(groups.size() == 1);
    REQUIRE(groups[0].row < rows.size());
    CHECK(groups[0].line == sans("e4 e6 d4 d5 exd5 exd5 Nf3 Nf6"));
    REQUIRE(groups[0].exits.size() == 1);
    CHECK(groups[0].exits[0].san == "Nf3");
    CHECK(groups[0].exits[0].line == sans("e4 e6 d4 d5 exd5 exd5 Nf3"));
}
