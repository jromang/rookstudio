#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <chess.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>
#include <study/repertoire.hpp>
#include <study/repertoire_make.hpp>
#include <study/scan_board.hpp>
#include <study/tree.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;
using fcg::GameTree;

namespace {

// `times` games of `moves`: `white` won by White, `draws` drawn, the rest won by Black.
void games(std::vector<Spec>& specs, int times, const std::string& moves, int white, int draws) {
    for (int i = 0; i < times; ++i) specs.push_back({moves, i < white ? '1' : i < white + draws ? '=' : '0'});
}

TreeBase treeBase(const std::string& name, const std::vector<Spec>& specs) {
    auto db = database(name, make(specs));
    TreeProgress progress;
    std::atomic<bool> cancel{false};
    const auto built = buildTree(*db, *db->snapshot(), {}, progress, cancel);
    REQUIRE_MESSAGE(built.error.empty(), built.error);
    return {db->snapshot(), Tree::open(db->folder())};
}

GameTree linesOf(const std::string& movetext) {
    const auto read = readPgnGame("[Event \"Repertoire\"]\n\n" + movetext + "\n");
    REQUIRE(read.tree);
    REQUIRE_MESSAGE(read.error.empty(), read.error);
    return *read.tree;
}

// The games of the proposals with White. After 1.e4 (102 games; 1.d4 has 5, too few to be a candidate):
// - 1...e5 (60): 2.Nf3 in 40 (65 %, 80 % decisive), 2.Bc4 in 12 (66.7 %, 33 % decisive), 2.f4 in 8 (too few);
// - 1...c5 (30): 2.Nf3 in 20 (50 %, all decisive), 2.c3 in 10 (75 %, half decisive);
// - 1...e6 (10): 2.d4 and 2.Nf3 in 5 each, too few: a gap;
// - 1...a6 (2): under 5 % of the games, no answer needed.
std::vector<Spec> whiteGames() {
    std::vector<Spec> specs;
    games(specs, 40, "1. e4 e5 2. Nf3 Nc6", 22, 8);
    games(specs, 12, "1. e4 e5 2. Bc4 Nf6", 4, 8);
    games(specs, 8, "1. e4 e5 2. f4 exf4", 8, 0);
    games(specs, 20, "1. e4 c5 2. Nf3 d6", 10, 0);
    games(specs, 10, "1. e4 c5 2. c3 Nf6", 5, 5);
    games(specs, 5, "1. e4 e6 2. d4 d5", 2, 2);
    games(specs, 5, "1. e4 e6 2. Nf3 d5", 2, 2);
    games(specs, 2, "1. e4 a6 2. d4 b5", 1, 0);
    games(specs, 5, "1. d4 d5 2. c4 e6", 3, 1);
    return specs;
}

ProposalOptions whiteOptions(RepertoireStyle style) {
    ProposalOptions o;
    o.style       = style;
    o.least_games = 10;
    o.last_move   = 2;
    return o;
}

std::string chosenOf(const ProposalRow& row) {
    return row.why == ProposalWhy::Gap ? std::string() : row.candidates[row.chosen].san;
}

std::vector<std::string> sansOf(const std::vector<fcg::ReplayMove>& moves) {
    std::vector<std::string> out;
    for (const auto& m : moves) out.push_back(m.san);
    return out;
}

// The SAN of each row's last move: the side's, or the opponent's for a gap.
std::vector<std::string> lastMoves(const Proposal& p) {
    std::vector<std::string> out;
    for (const auto& row : p.rows) out.push_back(row.line.empty() ? std::string() : row.line.back());
    return out;
}

}  // namespace

TEST_CASE("repertoire proposed: the four styles' rules, at each position where the side moves") {
    const auto base  = treeBase("proposal-white", whiteGames());
    const auto moves = treeMoves({base});
    const std::atomic<bool> cancel{false};

    SUBCASE("main lines: the most played, unless it scores 4 points under the best") {
        std::atomic<uint64_t> asked{0};
        const auto p = proposeRepertoire(moves, whiteOptions(RepertoireStyle::Main), cancel, &asked);
        CHECK_FALSE(p.cancelled);
        CHECK_FALSE(p.cut);
        CHECK(p.games == 107);
        REQUIRE(p.rows.size() == 4);
        // 1.e4 alone has enough games.
        CHECK(p.rows[0].line == std::vector<std::string>{"e4"});
        CHECK(p.rows[0].why == ProposalWhy::Only);
        CHECK(p.rows[0].shown == 0);
        CHECK(p.rows[0].games == 107);
        // 2.Nf3, the most played, scores 1.7 points under 2.Bc4: kept.
        CHECK(p.rows[1].line == std::vector<std::string>{"e4", "e5", "Nf3"});
        CHECK(p.rows[1].shown == 1);
        CHECK(p.rows[1].depth == 1);
        CHECK(p.rows[1].why == ProposalWhy::Rule);
        REQUIRE(p.rows[1].candidates.size() == 2);
        CHECK(p.rows[1].chosen == 0);
        CHECK(p.rows[1].candidates[0].games == 40);
        CHECK(p.rows[1].candidates[0].score == doctest::Approx(0.65));
        CHECK(p.rows[1].candidates[0].decisive == doctest::Approx(0.8));
        CHECK(p.rows[1].candidates[0].share == doctest::Approx(40.0 / 60));
        CHECK(p.rows[1].candidates[1].san == "Bc4");
        CHECK(p.rows[1].games == 60);
        // 2.Nf3 scores 25 points under 2.c3: the next most played, 2.c3.
        CHECK(chosenOf(p.rows[2]) == "c3");
        CHECK(p.rows[2].chosen == 1);
        // 1...e6: no move of White's with 10 games, a gap; 1...a6 is under 5 %.
        CHECK(p.rows[3].why == ProposalWhy::Gap);
        CHECK(p.rows[3].line == std::vector<std::string>{"e4", "e6"});
        CHECK(p.rows[3].games == 10);
        CHECK(p.gaps == 1);
        // The lines, the most played reply first, the gap ending on the opponent's move: 1.e4 e5 (1...c5 2.c3)
        // (1...e6) 2.Nf3.
        CHECK(sansOf(p.lines.main.moves) == std::vector<std::string>{"e4", "e5", "Nf3"});
        REQUIRE(p.lines.variations.size() == 2);
        CHECK(p.lines.variations[0].from == 1);
        CHECK(sansOf(p.lines.variations[0].moves) == std::vector<std::string>{"c5", "c3"});
        CHECK(sansOf(p.lines.variations[1].moves) == std::vector<std::string>{"e6"});
        CHECK(p.lines.main.header("RepertoireSide") == "White");
        CHECK(p.positions == 7);
        CHECK(asked == 5);  // the start, after 1.e4, and the three positions of White's after the replies
        // The Openings page's coverage shows the gap as a missing move.
        CoverageOptions co;
        co.least_games   = 3;
        const auto cover = coverage(Repertoire(p.lines, chess::Color::WHITE), moves, co);
        REQUIRE_FALSE(cover.gaps.empty());
        CHECK(cover.gaps[0].line == std::vector<std::string>{"e4", "e6"});
        CHECK(cover.gaps[0].move.empty());
    }
    SUBCASE("solid: the best score of the least decisive half") {
        const auto p = proposeRepertoire(moves, whiteOptions(RepertoireStyle::Solid), cancel);
        CHECK(lastMoves(p) == std::vector<std::string>{"e4", "Bc4", "c3", "e6"});
    }
    SUBCASE("sharp: the best score of the most decisive half") {
        const auto p = proposeRepertoire(moves, whiteOptions(RepertoireStyle::Sharp), cancel);
        CHECK(lastMoves(p) == std::vector<std::string>{"e4", "Nf3", "Nf3", "e6"});
    }
    SUBCASE("side lines: the best score of those played in 2 to 20 % of the games, else the main lines' rule") {
        const auto p = proposeRepertoire(moves, whiteOptions(RepertoireStyle::Side), cancel);
        CHECK(lastMoves(p) == std::vector<std::string>{"e4", "Bc4", "c3", "e6"});
        CHECK(p.rows[1].why == ProposalWhy::Rule);
        CHECK(p.rows[1].candidates[p.rows[1].chosen].share == doctest::Approx(0.2));
        CHECK(p.rows[2].why == ProposalWhy::Fallback);  // 2.c3 is a third of the games
    }
    SUBCASE("the depth: up to the side's first move") {
        auto o       = whiteOptions(RepertoireStyle::Main);
        o.last_move  = 1;
        const auto p = proposeRepertoire(moves, o, cancel);
        REQUIRE(p.rows.size() == 1);
        CHECK(p.positions == 2);
        CHECK(lastMove(Repertoire(p.lines, chess::Color::WHITE)) == 1);
    }
    SUBCASE("more games asked of a candidate: 2.Bc4 and 2.c3 are no longer") {
        auto o        = whiteOptions(RepertoireStyle::Solid);
        o.least_games = 15;
        const auto p  = proposeRepertoire(moves, o, cancel);
        REQUIRE(p.rows.size() == 4);
        CHECK(chosenOf(p.rows[1]) == "Nf3");
        CHECK(p.rows[1].why == ProposalWhy::Only);
        CHECK(chosenOf(p.rows[2]) == "Nf3");
    }
    SUBCASE("no move played often enough: the most played ends its line, from 10 games; fewer, a gap") {
        auto o        = whiteOptions(RepertoireStyle::Main);
        o.least_games = 50;
        o.last_move   = 3;
        std::atomic<uint64_t> asked{0};
        const auto p = proposeRepertoire(moves, o, cancel, &asked);
        REQUIRE(p.rows.size() == 4);
        CHECK(p.rows[0].why == ProposalWhy::Only);  // 1.e4, 102 games
        // After 1...e5, 2.Nf3 (40 games) and 2.Bc4 (12) have fewer than 50: the most played, the line ending on it.
        CHECK(p.rows[1].why == ProposalWhy::Thin);
        CHECK(chosenOf(p.rows[1]) == "Nf3");
        REQUIRE(p.rows[1].candidates.size() == 1);
        CHECK(p.rows[1].candidates[0].games == 40);
        CHECK(p.rows[1].candidates[0].score == doctest::Approx(0.65));
        CHECK(p.rows[2].why == ProposalWhy::Thin);
        CHECK(chosenOf(p.rows[2]) == "Nf3");
        // After 1...e6, no move of White's has 10 games: a gap.
        CHECK(p.rows[3].why == ProposalWhy::Gap);
        CHECK(p.thin == 2);
        CHECK(p.gaps == 1);
        // Not followed beyond: the positions after 2.Nf3 are not asked, though the depth allows a third move.
        CHECK(asked == 5);
        CHECK(sansOf(p.lines.main.moves) == std::vector<std::string>{"e4", "e5", "Nf3"});
        REQUIRE(p.lines.variations.size() == 2);
        CHECK(sansOf(p.lines.variations[0].moves) == std::vector<std::string>{"c5", "Nf3"});
        CHECK(sansOf(p.lines.variations[1].moves) == std::vector<std::string>{"e6"});
        // The coverage at the end of its lines: all but 1...e6, the gap of 10 games (1...a6, 2 games, is none).
        const auto cover = coverage(Repertoire(p.lines, chess::Color::WHITE), moves);
        CHECK(cover.covered == doctest::Approx(90.0 / 100));
        REQUIRE(cover.gaps.size() == 1);
        CHECK(cover.gaps[0].line == std::vector<std::string>{"e4", "e6"});
        // Asked more of a thin move than 1...e5's has: a gap there too.
        o.thin_games        = 41;
        const auto stricter = proposeRepertoire(moves, o, cancel);
        CHECK(stricter.rows[1].why == ProposalWhy::Gap);
        CHECK(stricter.thin == 0);
        CHECK(stricter.gaps == 3);
    }
    SUBCASE("its first moves given: the side's whatever their games, the opponent's the only replies answered") {
        auto o = whiteOptions(RepertoireStyle::Main);
        o.from = {"d4"};
        auto p = proposeRepertoire(moves, o, cancel);
        CHECK(p.given == 1);
        REQUIRE(p.rows.size() == 2);
        CHECK(p.rows[0].why == ProposalWhy::Given);
        CHECK(chosenOf(p.rows[0]) == "d4");
        CHECK(p.rows[0].candidates[p.rows[0].chosen].games == 5);  // too few to be a candidate, added
        CHECK(p.rows[1].line == std::vector<std::string>{"d4", "d5"});
        CHECK(p.rows[1].why == ProposalWhy::Gap);
        o.from = {"e4", "c5", "Ke3"};  // the last is not legal: left out
        p      = proposeRepertoire(moves, o, cancel);
        CHECK(p.given == 2);
        REQUIRE(p.rows.size() == 2);
        CHECK(p.rows[1].line == std::vector<std::string>{"e4", "c5", "c3"});
        CHECK(sansOf(p.lines.main.moves) == std::vector<std::string>{"e4", "c5", "c3"});
        CHECK(p.lines.variations.empty());
    }
    SUBCASE("cancelled, and cut short") {
        const std::atomic<bool> stop{true};
        CHECK(proposeRepertoire(moves, whiteOptions(RepertoireStyle::Main), stop).cancelled);
        auto o           = whiteOptions(RepertoireStyle::Main);
        o.most_positions = 2;
        const auto p     = proposeRepertoire(moves, o, cancel);
        CHECK(p.cut);
    }
}

TEST_CASE("repertoire proposed: with Black, a position two orders reach answered once") {
    std::vector<Spec> specs;
    // Both orders reach 1.e4 e6 2.d4 d5, where White plays 3.Nc3 or 3.e5.
    games(specs, 20, "1. e4 e6 2. d4 d5 3. Nc3 Bb4", 8, 6);
    games(specs, 20, "1. d4 e6 2. e4 d5 3. e5 c5", 8, 6);
    games(specs, 6, "1. d4 e6 2. c4 Nf6 3. Nc3 Bb4", 2, 2);
    const auto base = treeBase("proposal-black", specs);
    ProposalOptions o;
    o.side        = chess::Color::BLACK;
    o.least_games = 5;
    o.last_move   = 3;
    const std::atomic<bool> cancel{false};
    const auto p = proposeRepertoire(treeMoves({base}), o, cancel);
    // 1.d4 first, the most played.
    REQUIRE(p.rows.size() == 8);
    CHECK(p.rows[0].line == std::vector<std::string>{"d4", "e6"});
    CHECK(p.rows[0].shown == 0);
    CHECK(p.rows[1].line == std::vector<std::string>{"d4", "e6", "e4", "d5"});
    CHECK(p.rows[1].shown == 2);
    CHECK(p.rows[1].games == 40);  // the games of both orders
    // Then 3.Nc3 and 3.e5, 20 each, both answered.
    std::vector<std::vector<std::string>> third{p.rows[2].line, p.rows[3].line};
    std::sort(third.begin(), third.end());
    CHECK(third[0] == std::vector<std::string>{"d4", "e6", "e4", "d5", "Nc3", "Bb4"});
    CHECK(third[1] == std::vector<std::string>{"d4", "e6", "e4", "d5", "e5", "c5"});
    CHECK(p.rows[2].games == 20);
    // 2.c4 in 6 of 26 games: answered.
    CHECK(p.rows[4].line == std::vector<std::string>{"d4", "e6", "c4", "Nf6"});
    CHECK(p.rows[5].line == std::vector<std::string>{"d4", "e6", "c4", "Nf6", "Nc3", "Bb4"});
    CHECK(p.rows[6].line == std::vector<std::string>{"e4", "e6"});
    // 1.e4 e6 2.d4 is the position after 1.d4 e6 2.e4: its move is there already.
    CHECK(p.rows[7].why == ProposalWhy::Joined);
    CHECK(p.rows[7].line == std::vector<std::string>{"e4", "e6", "d4"});
    CHECK(p.rows[7].joins == std::vector<std::string>{"d4", "e6", "e4"});
    CHECK(p.lines.main.header("RepertoireSide") == "Black");
    // Against 1.e4 alone.
    auto against_e4 = o;
    against_e4.from = {"e4"};
    const auto e4   = proposeRepertoire(treeMoves({base}), against_e4, cancel);
    REQUIRE(e4.rows.size() == 4);
    CHECK(e4.rows[0].line == std::vector<std::string>{"e4", "e6"});
    CHECK(e4.rows[0].why == ProposalWhy::Only);
    CHECK(e4.lines.main.moves.front().san == "e4");
    CHECK(e4.lines.variations.size() == 1);  // 3.Nc3 and 3.e5
    // The repertoire knows 2...d5 after 1.e4 e6 2.d4 by its position.
    const Repertoire rep(p.lines, chess::Color::BLACK);
    chess::Board board;
    for (const auto* san : {"e4", "e6", "d4"}) board.makeMove(chess::uci::parseSan(board, san));
    ScanBoard scan;
    REQUIRE(scan.set(board));
    const auto* pos = rep.at(scan.key());
    REQUIRE(pos);
    REQUIRE(pos->moves.size() == 1);
    CHECK(pos->moves[0].san == "d5");
}

TEST_CASE("repertoire proposed: another source's moves added to the databases'") {
    std::vector<Spec> specs;
    games(specs, 10, "1. e4 e5", 5, 0);
    games(specs, 4, "1. d4 d5", 2, 0);
    const auto base = treeBase("proposal-extra", specs);
    int asked       = 0;
    const auto both = withExtraMoves(treeMoves({base}), [&](const std::string& fen) {
        ++asked;
        std::optional<std::vector<ExtraMove>> out;
        const chess::Board board(fen);
        if (board.fullMoveNumber() == 1 && board.sideToMove() == chess::Color::WHITE)
            out = std::vector<ExtraMove>{{chess::uci::parseSan(board, "d4"), 6, 4, 2},
                                         {chess::uci::parseSan(board, "c4"), 1, 1, 1}};
        return out;
    });
    ScanBoard start;
    REQUIRE(start.set(chess::Board()));
    const auto answer = both(start);
    REQUIRE(answer);
    CHECK(asked == 1);
    CHECK(answer->total.games == 14 + 15);
    REQUIRE(answer->moves.size() == 3);
    // 1.d4: 4 games and 12 more; then 1.e4; then 1.c4, which only the other source has.
    CHECK(answer->moves[0].stats.games == 16);
    CHECK(answer->moves[0].stats.white == 8);
    CHECK(answer->moves[0].stats.draws == 4);
    CHECK(answer->moves[1].stats.games == 10);
    CHECK(answer->moves[2].stats.games == 3);
    // Where the source has nothing, the databases' answer as it is.
    ScanBoard after;
    chess::Board board;
    board.makeMove(chess::uci::parseSan(board, "e4"));
    REQUIRE(after.set(board));
    const auto alone = both(after);
    REQUIRE(alone);
    CHECK(alone->total.games == 10);
}

TEST_CASE("repertoire read from the user's games: their moves, the positions they hesitate at, nothing invented") {
    std::vector<Spec> specs;
    const auto add = [&](int times, const std::string& moves, const std::string& white, const std::string& black,
                         char result) {
        for (int i = 0; i < times; ++i) {
            Spec s{moves, result};
            s.white = white;
            s.black = black;
            specs.push_back(s);
        }
    };
    const std::string me = "Tester, Sam";
    // With Black: 1...e6 against everything; after 1.e4 e6 2.d4, 2...d5 six times and 2...c5 four: to settle.
    add(6, "1. e4 e6 2. d4 d5 3. e5 c5", "Opponent A", me, '0');
    add(4, "1. e4 e6 2. d4 c5 3. d5 exd5", "Opponent B", me, '1');
    add(5, "1. d4 e6 2. c4 d5 3. Nc3 Nf6", "Opponent C", me, '=');
    add(1, "1. e4 c6 2. d4 d5", "Opponent D", me, '0');  // once: an opponent's move too seldom met
    // With White, and against themselves: not read for Black.
    add(10, "1. e4 c5 2. Nf3 d6", me, "Opponent A", '1');
    add(3, "1. e4 e5 2. Nf3 Nc6", me, me, '=');
    // Someone else's games.
    add(20, "1. e4 c5 2. Nf3 Nc6", "Opponent A", "Opponent B", '1');
    auto db         = database("own-repertoire", make(specs));
    const auto user = [&](std::string_view name) { return name == me; };
    const std::atomic<bool> cancel{false};

    const auto counted = countOwnGames(*db->snapshot(), user, cancel);
    CHECK(counted.white == 10);
    CHECK(counted.black == 16);

    OwnOptions o;
    o.side      = chess::Color::BLACK;
    o.last_move = 3;
    JobProgress progress;
    const auto own = readOwnRepertoire({db->snapshot()}, user, o, cancel, &progress);
    CHECK_FALSE(own.cancelled);
    CHECK(own.games == 16);
    CHECK(progress.done == progress.total);
    CHECK(own.first == "e6");
    CHECK(own.first_share == doctest::Approx(15.0 / 16));
    REQUIRE(own.rows.size() == 7);
    // After 1.e4 (11 games): 1...e6 ten times, settled; 1...c6, once, under a tenth of them: not listed.
    CHECK(own.rows[0].line == std::vector<std::string>{"e4"});
    REQUIRE(own.rows[0].moves.size() == 1);
    CHECK(own.rows[0].moves[0].san == "e6");
    CHECK(own.rows[0].moves[0].games == 10);
    CHECK(own.rows[0].settled);
    CHECK(own.rows[0].score == doctest::Approx(7.0 / 11));
    // After 1.e4 e6 2.d4: 2...d5 six times, 2...c5 four: neither has three quarters, both kept.
    CHECK(own.rows[1].line == std::vector<std::string>{"e4", "e6", "d4"});
    CHECK(own.rows[1].shown == 2);
    CHECK(own.rows[1].depth == 1);
    REQUIRE(own.rows[1].moves.size() == 2);
    CHECK(own.rows[1].moves[0].san == "d5");
    CHECK(own.rows[1].moves[1].san == "c5");
    CHECK_FALSE(own.rows[1].settled);
    CHECK(own.rows[1].kept == 2);
    CHECK(own.rows[1].score == doctest::Approx(0.6));
    CHECK(own.rows[2].line == std::vector<std::string>{"e4", "e6", "d4", "d5", "e5"});
    CHECK(own.rows[3].line == std::vector<std::string>{"e4", "e6", "d4", "c5", "d5"});
    CHECK(own.rows[4].line == std::vector<std::string>{"d4"});
    CHECK(own.rows[5].line == std::vector<std::string>{"d4", "e6", "c4"});
    CHECK(own.rows[6].line == std::vector<std::string>{"d4", "e6", "c4", "d5", "Nc3"});
    CHECK(own.unsettled == 1);
    // The repertoire: their moves, the variation kept, 1...c6 nowhere: 1.e4 (1.d4 e6 2.c4 d5 3.Nc3 Nf6) 1...e6 2.d4 d5
    // (2...c5 3.d5 exd5) 3.e5 c5.
    CHECK(sansOf(own.lines.main.moves) == std::vector<std::string>{"e4", "e6", "d4", "d5", "e5", "c5"});
    REQUIRE(own.lines.variations.size() == 2);
    CHECK(own.lines.variations[0].from == 3);
    CHECK(sansOf(own.lines.variations[0].moves) == std::vector<std::string>{"c5", "d5", "exd5"});
    CHECK(own.lines.variations[1].from == 0);
    CHECK(sansOf(own.lines.variations[1].moves) == std::vector<std::string>{"d4", "e6", "c4", "d5", "Nc3", "Nf6"});
    CHECK(own.positions == Repertoire(own.lines, chess::Color::BLACK).size());

    // With White: their 1.e4 c5 2.Nf3, ten games.
    o.side              = chess::Color::WHITE;
    const auto as_white = readOwnRepertoire({db->snapshot()}, user, o, cancel);
    CHECK(as_white.games == 10);
    CHECK(as_white.first == "e4");
    CHECK(as_white.first_share == doctest::Approx(1));
    REQUIRE(as_white.rows.size() == 2);
    CHECK(as_white.rows[1].line == std::vector<std::string>{"e4", "c5"});
    CHECK(as_white.rows[1].moves[0].san == "Nf3");
    CHECK(as_white.rows[1].score == doctest::Approx(1));

    // Fewer than three games: nothing read, nothing invented.
    const auto nobody = readOwnRepertoire({db->snapshot()}, [](std::string_view) { return false; }, o, cancel);
    CHECK(nobody.games == 0);
    CHECK(nobody.rows.empty());
    CHECK(nobody.lines.main.moves.empty());
}

TEST_CASE("repertoire: how deep its lines prepare the side's moves") {
    const auto lines = linesOf("1. e4 e5 (1... c5 2. Nf3 d6 3. d4) 2. Nf3 Nc6 *");
    CHECK(lastMove(Repertoire(lines, chess::Color::WHITE)) == 3);
    CHECK(lastMove(Repertoire(lines, chess::Color::BLACK)) == 2);
    CHECK(lastMove(Repertoire(linesOf("*"), chess::Color::WHITE)) == 0);
}

TEST_CASE("repertoire proposed and read on a database given by hand") {
    // By hand, the proposals of every style for both sides on a database whose tree is built, and a player's own
    // repertoire when a name is given (not in the CI: it runs only when its files are given):
    //     FCG_PROPOSAL_DB=Name.fcgdb [FCG_PROPOSAL_PLAYER=name] build/fcg-study-tests -tc='*given by hand'
    const char* folder = std::getenv("FCG_PROPOSAL_DB");
    if (!folder) return;  // by hand only
    const auto db   = Database::openReadOnly(folder);
    const auto tree = Tree::open(folder);
    REQUIRE(tree);
    const auto moves = treeMoves({{db->snapshot(), tree}});
    const std::atomic<bool> cancel{false};
    for (const auto side : {chess::Color::WHITE, chess::Color::BLACK})
        for (const auto style :
             {RepertoireStyle::Solid, RepertoireStyle::Sharp, RepertoireStyle::Main, RepertoireStyle::Side}) {
            ProposalOptions o;
            o.side           = side;
            o.style          = style;
            const auto start = std::chrono::steady_clock::now();
            const auto p     = proposeRepertoire(moves, o, cancel);
            const auto took  = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            // Its coverage at the end of its lines and up to move 10, as the Openings page measures it.
            const Repertoire rep(p.lines, side);
            CoverageOptions to_move_10;
            to_move_10.until_ply = 20;
            std::string text     = fmt::format(
                "{} style {}: {} rows, {} thin, {} gaps, {} positions, {:.2f} s, coverage {:.1f} % ({:.1f} % to move "
                "10);",
                side == chess::Color::WHITE ? "White" : "Black", static_cast<int>(style), p.rows.size(), p.thin, p.gaps,
                p.positions, took, 100 * coverage(rep, moves).covered, 100 * coverage(rep, moves, to_move_10).covered);
            for (std::size_t i = 0; i < p.rows.size() && i < 12; ++i) {
                text += " |";
                for (std::size_t m = p.rows[i].shown; m < p.rows[i].line.size(); ++m) text += " " + p.rows[i].line[m];
                if (p.rows[i].why == ProposalWhy::Gap) text += " (gap)";
            }
            MESSAGE(text);
        }
    if (const char* player = std::getenv("FCG_PROPOSAL_PLAYER")) {
        const std::string name = player;
        for (const auto side : {chess::Color::WHITE, chess::Color::BLACK}) {
            OwnOptions o;
            o.side           = side;
            const auto start = std::chrono::steady_clock::now();
            const auto own =
                readOwnRepertoire({db->snapshot()}, [&](std::string_view n) { return n == name; }, o, cancel);
            const auto took  = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            std::string text = fmt::format(
                "own {}: {} games, {} rows, {} unsettled, {} positions, first {} {:.0f} %, "
                "{:.2f} s;",
                side == chess::Color::WHITE ? "White" : "Black", own.games, own.rows.size(), own.unsettled,
                own.positions, own.first, 100 * own.first_share, took);
            for (std::size_t i = 0; i < own.rows.size() && i < 12; ++i) {
                text += " |";
                for (std::size_t m = own.rows[i].shown; m < own.rows[i].line.size(); ++m)
                    text += " " + own.rows[i].line[m];
                for (const auto& m : own.rows[i].moves) text += fmt::format(" {}({})", m.san, m.games);
            }
            MESSAGE(text);
        }
    }
}
