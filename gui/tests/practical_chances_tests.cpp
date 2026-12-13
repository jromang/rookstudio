// An engine that plays for practical chances (#129, practical_chances.hpp): the candidates within 0.10 pawn of the
// best, the user's replies that lose counted or weighed by Maia's shares, the ties to the engine's order; no
// repetition, no dead draw, no material given back while it is not worse, its best move when it is worse or mates; the
// material a move keeps and the rules' draws; the engine's lines and the tables' answers read as moves and replies; the
// tables' choice with a fake oracle and with the repository's 3-piece tables; the time an engine would take for a move.
//
// With FCG_SYZYGY naming the 5-piece tables, the mockup's measured example (rook and bishop against rook: Kb2, 15
// losing replies of 19), and with FCG_MAIA_NETWORK a Maia-3 network (a published .pt), the same weighed by it at 1500
// (FCG_MAIA_RATING another rating); with FCG_PRACTICAL_ENGINE an engine, its practical choice in a level middlegame at
// a 15 + 10 game's allowance against its own move (measurements by hand, said with MESSAGE; skipped without them).

#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <chess.hpp>

#include "board_game.hpp"
#include "endgames.hpp"
#include "practical_chances.hpp"
#include "tablebases.hpp"
#include "test_support.hpp"

using namespace fcg;

namespace {

ChanceMove move(const std::string& uci, int cp, int material = 0, uint64_t key = 0) {
    ChanceMove m;
    m.uci      = uci;
    m.cp       = cp;
    m.material = material;
    m.key      = key == 0 ? std::hash<std::string>{}(uci) : key;
    return m;
}

// Replies with these evaluations for the side that replies, named r0, r1…; `shares` when given.
std::vector<ChanceReply> replies(const std::vector<int>& cps, const std::vector<float>& shares = {}) {
    std::vector<ChanceReply> out;
    for (std::size_t i = 0; i < cps.size(); ++i) {
        ChanceReply r;
        r.uci = fmt::format("r{}", i);
        r.cp  = cps[i];
        if (i < shares.size()) r.share = shares[i];
        out.push_back(r);
    }
    return out;
}

// The choice, every candidate weighed.
ChanceChoice choose(std::vector<ChanceMove>& moves, const std::vector<uint64_t>& history = {}, bool always = false) {
    auto choice = chanceCandidates(moves, history, always);
    for (const auto i : choice.candidates) moves[i].weighed = true;
    chooseChance(moves, choice);
    return choice;
}

// The 3-piece tables with their DTZ files, the repository's.
std::string tables3() { return (fcg::test::sourcePath() / "gui" / "tests" / "data" / "syzygy3").string(); }

lichess::TablebaseMove tableMove(const std::string& uci, lichess::Outcome outcome) {
    lichess::TablebaseMove m;
    m.uci     = uci;
    m.outcome = outcome;
    return m;
}

// The losing replies after each move of `board` by the tables, and their number, the move playing for the side to move.
std::map<std::string, std::pair<int, int>> losingByTables(const chess::Board& board, const std::string& paths) {
    std::map<std::string, std::pair<int, int>> out;
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    for (const auto m : moves) {
        auto after = board;
        after.makeMove<true>(m);
        const auto answer = probeDiskTables(after, paths);
        REQUIRE(answer);
        int best = -2, losing = 0;
        for (const auto& r : answer->moves) best = std::max(best, moveResult(r).value_or(-2));
        for (const auto& r : answer->moves) losing += moveResult(r).value_or(-2) < best ? 1 : 0;
        out[chess::uci::moveToUci(m)] = {losing, static_cast<int>(answer->moves.size())};
    }
    return out;
}

}  // namespace

TEST_CASE("practical chances: the candidates within 0.10 pawn of the best; worse, or a mate, the best move") {
    // Within 10 centipawns: the first three; the fourth is 15 behind.
    std::vector<ChanceMove> moves = {move("a", 20), move("b", 15), move("c", 10), move("d", 5)};
    auto choice                   = chanceCandidates(moves, {});
    CHECK(choice.why == ChanceWhy::Chances);
    CHECK(choice.candidates == std::vector<std::size_t>{0, 1, 2});
    // A single one: it.
    moves  = {move("a", 20), move("b", 0)};
    choice = chanceCandidates(moves, {});
    CHECK(choice.why == ChanceWhy::Alone);
    CHECK(choice.index == 0);
    // Worse than -0.30: its best move, the others as close as they may be.
    moves  = {move("a", -31), move("b", -31), move("c", -35)};
    choice = chanceCandidates(moves, {});
    CHECK(choice.why == ChanceWhy::Worse);
    CHECK(choice.index == 0);
    // At -0.30 it is not worse yet.
    moves = {move("a", -30), move("b", -32)};
    CHECK(chanceCandidates(moves, {}).why == ChanceWhy::Chances);
    // A mate (scoreCp: 30000 less the moves), or a tables' win in the engine's words: converted, the best move.
    moves  = {move("a", 29997), move("b", 29990)};
    choice = chanceCandidates(moves, {});
    CHECK(choice.why == ChanceWhy::Winning);
    CHECK(choice.index == 0);
    // Being mated is worse.
    moves = {move("a", -29990), move("b", -29995)};
    CHECK(chanceCandidates(moves, {}).why == ChanceWhy::Worse);
    // The endgames' opponent plays for chances even worse.
    moves  = {move("a", -200), move("b", -205), move("c", -400)};
    choice = chanceCandidates(moves, {}, true);
    CHECK(choice.why == ChanceWhy::Chances);
    CHECK(choice.candidates == std::vector<std::size_t>{0, 1});
    CHECK(chanceCandidates(std::vector<ChanceMove>{}, {}).candidates.empty());
}

TEST_CASE("practical chances: the losing replies, counted or weighed by Maia's shares; ties to the engine's order") {
    // 1 pawn or more behind the best reply loses; 99 centipawns does not.
    const auto r = replies({50, -49, -50, -51, 40});
    CHECK(losingReplies(r) == std::vector<bool>{false, false, true, true, false});
    CHECK(losingWeight(r) == doctest::Approx(2.0));
    // By the tables: a worse result than the best reply's.
    std::vector<ChanceReply> t(3);
    t[0].result = 0;
    t[1].result = -1;
    t[2].result = 0;
    CHECK(losingReplies(t) == std::vector<bool>{false, true, false});
    t[0].result = -1;
    t[2].result = -1;  // all lose alike: none loses against the best
    CHECK(losingWeight(t) == doctest::Approx(0.0));

    // Without Maia: the most losing replies. "b" leaves 3 of 5, "a" 2 of 3.
    std::vector<ChanceMove> moves = {move("a", 0), move("b", -5), move("c", -10)};
    moves[0].replies              = replies({0, -150, -200});
    moves[1].replies              = replies({0, -150, -200, -300, 10});
    moves[2].replies              = replies({0, 5});
    auto choice                   = choose(moves);
    CHECK(choice.why == ChanceWhy::Chances);
    CHECK(moves[choice.index].uci == "b");
    CHECK(choice.losing_replies == 3);
    CHECK(choice.replies == 5);
    CHECK(choice.losing == doctest::Approx(3.0));

    // With Maia's shares: "a"'s two losing replies are the natural ones (0.9 of the band), "b"'s three are rare.
    moves[0].replies = replies({0, -150, -200}, {0.1f, 0.5f, 0.4f});
    moves[1].replies = replies({0, -150, -200, -300, 10}, {0.7f, 0.05f, 0.05f, 0.05f, 0.15f});
    moves[2].replies = replies({0, 5}, {0.5f, 0.5f});
    choice           = choose(moves);
    CHECK(moves[choice.index].uci == "a");
    CHECK(choice.losing == doctest::Approx(0.9));

    // Ties: the engine's order.
    moves[0].replies = replies({0, -150});
    moves[1].replies = replies({0, -150});
    moves[2].replies = replies({0, -150});
    choice           = choose(moves);
    CHECK(choice.index == 0);
    moves[0].replies = replies({0, 0});
    moves[1].replies = replies({0, -150});
    moves[2].replies = replies({0, -150});
    CHECK(choose(moves).index == 1);
    // No losing reply anywhere: the engine's first, said as even.
    for (auto& m : moves) m.replies = replies({0, -20});
    choice = choose(moves);
    CHECK(choice.why == ChanceWhy::Even);
    CHECK(choice.index == 0);
    // A candidate not weighed (Move now cut the weighing) is passed over.
    moves[2].replies = replies({0, -300, -300});
    auto cut         = chanceCandidates(moves, {});
    moves[0].weighed = moves[1].weighed = true;
    moves[2].weighed                    = false;
    chooseChance(moves, cut);
    CHECK(cut.index == 0);
}

TEST_CASE("practical chances: no repetition, no dead draw, no material given back while not worse") {
    // "b" would leave the most losing replies, but repeats a position of the game: "c" then.
    std::vector<ChanceMove> moves = {move("a", 0, 0, 1), move("b", 0, 0, 2), move("c", 0, 0, 3)};
    moves[0].replies              = replies({0});
    moves[1].replies              = replies({0, -200, -200});
    moves[2].replies              = replies({0, -200});
    const std::vector<uint64_t> history{7, 2, 9};
    auto choice = choose(moves, history);
    CHECK(moves[choice.index].uci == "c");
    CHECK(std::find(choice.candidates.begin(), choice.candidates.end(), 1) == choice.candidates.end());
    // Every candidate repeats: they all stay.
    CHECK(chanceCandidates(moves, std::vector<uint64_t>{1, 2, 3}).candidates.size() == 3);

    // A dead draw ("b", stalemate or too little material after it) while another keeps chances: not "b".
    moves[1].key       = 20;
    moves[1].dead_draw = true;
    choice             = choose(moves, history);
    CHECK(moves[choice.index].uci == "c");
    moves[0].dead_draw = moves[2].dead_draw = true;
    CHECK(chanceCandidates(moves, history).candidates.size() == 3);  // all dead: all stay
    for (auto& m : moves) m.dead_draw = false;

    // Material given back for nothing: "b" keeps a pawn less than the best (beyond the half-pawn slack), "c" a bishop
    // for a knight (within it).
    moves[0].material = 300;
    moves[1].material = 200;
    moves[2].material = 290;
    choice            = choose(moves, history);
    CHECK(choice.candidates == std::vector<std::size_t>{0, 2});
    // The best itself is never left out, whatever the others keep.
    moves[0].material = -500;
    CHECK(chanceCandidates(moves, {}).candidates.front() == 0);

    // Worse: its best move, the rules aside. Worse for the endgames' opponent: chances, the rules aside too (the
    // defender may give material for a stalemate, or repeat).
    for (auto& m : moves) m.cp = *m.cp - 100;
    moves[1].material = 200;
    moves[0].material = 300;
    CHECK(chanceCandidates(moves, history).why == ChanceWhy::Worse);
    choice = choose(moves, history, true);
    CHECK(choice.candidates.size() == 3);
    CHECK(moves[choice.index].uci == "b");
}

TEST_CASE("practical chances: the material a move keeps, a man left en prise; the draws the rules call") {
    // White's knight on d4 attacked by the pawn on e5... Nf5 keeps it; Nb3 too; Nc6, where the pawn on b7 takes it,
    // gives it.
    const chess::Board board("4k3/1p6/8/4p3/3N4/8/8/4K3 w - - 0 1");
    const auto at = [&](const std::string& uci) { return materialAfter(board, chess::uci::uciToMove(board, uci)); };
    CHECK(at("d4f5") == 320 - 200);
    CHECK(at("d4b3") == 320 - 200);
    CHECK(at("d4c6") == 320 - 200 - 320);
    // Taking a pawn the other side takes back with a pawn: a knight for a pawn.
    const chess::Board trade("4k3/3p4/4p3/8/3N4/8/8/4K3 w - - 0 1");
    CHECK(materialAfter(trade, chess::uci::uciToMove(trade, "d4e6")) == 320 - 100 - 320);
    // A trade of rooks: even.
    const chess::Board rooks("3rk3/8/8/8/8/8/8/3RK3 w - - 0 1");
    CHECK(materialAfter(rooks, chess::uci::uciToMove(rooks, "d1d8")) == 0);

    // Stalemate after a move, too little material after a capture: drawn by the rules; a plain move: not.
    const chess::Board stale("k7/8/1K6/8/8/8/8/2Q5 w - - 0 1");
    CHECK(drawnByRules(stale, chess::uci::uciToMove(stale, "c1c7")));
    CHECK_FALSE(drawnByRules(stale, chess::uci::uciToMove(stale, "c1c8")));  // mate: no draw
    const chess::Board bare("k7/8/8/8/8/8/1r6/KB6 w - - 0 1");
    CHECK(drawnByRules(bare, chess::uci::uciToMove(bare, "a1b2")));  // the rook taken: king and bishop against king
    // A threefold repetition, the game played from its start.
    chess::Board game("4k3/8/8/8/8/8/8/4K2R w - - 0 1");
    for (const auto* u : {"h1h2", "e8d8", "h2h1", "d8e8", "h1h2", "e8d8", "h2h1"})
        game.makeMove<true>(chess::uci::uciToMove(game, u));
    CHECK(drawnByRules(game, chess::uci::uciToMove(game, "d8e8")));
    CHECK_FALSE(drawnByRules(game, chess::uci::uciToMove(game, "d8c8")));
    // The keys of a game's positions: the start, then after each move.
    const chess::Board start;
    std::vector<chess::Move> line{chess::uci::uciToMove(start, "e2e4")};
    const auto keys = positionKeys(start, line);
    REQUIRE(keys.size() == 2);
    CHECK(keys[0] == start.hash());
}

TEST_CASE("practical chances: the engine's lines as moves and replies, a move given twice once, the best first") {
    const chess::Board board("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");
    std::vector<AnalysisLine> lines(4);
    const auto set = [&](std::size_t i, const std::string& uci, int cp, int64_t depth) {
        lines[i].multipv = static_cast<int>(i) + 1;
        lines[i].depth   = depth;
        lines[i].score   = fastchess::Score{fastchess::ScoreType::CP, cp};
        lines[i].pv      = {uci};
    };
    set(0, "e2e4", 40, 12);
    set(1, "e1d2", 55, 12);  // a search stopped between two depths: out of order
    set(2, "e2e4", 30, 11);  // given twice
    set(3, "e2e3", 35, 11);
    lines.push_back({});  // a line without a score
    const auto moves = chanceMovesOfLines(board, lines);
    REQUIRE(moves.size() == 3);
    CHECK(moves[0].uci == "e1d2");
    CHECK(moves[1].uci == "e2e4");
    CHECK(*moves[1].cp == 40);
    CHECK(moves[2].uci == "e2e3");
    CHECK(moves[0].key != 0);
    const auto r = chanceRepliesOfLines(lines);
    REQUIRE(r.size() == 3);
    CHECK(r[0].uci == "e2e4");
    CHECK(*r[0].cp == 40);
    // A mate: far beyond any centipawns, for the side to move.
    lines.resize(1);
    lines[0].score = fastchess::Score{fastchess::ScoreType::MATE, 3};
    CHECK(*chanceMovesOfLines(board, lines).front().cp == 29997);

    // Maia's shares put on the replies by their move.
    study::MaiaEval eval;
    eval.moves   = {{chess::uci::uciToMove(board, "e2e4"), 0.6f}, {chess::uci::uciToMove(board, "e1d2"), 0.1f}};
    auto weighed = chanceRepliesOfLines({lines[0]});
    weighed.push_back({"e1d2", 0, std::nullopt, -1.0f});
    weighed.push_back({"e1f1", 0, std::nullopt, -1.0f});
    weighReplies(weighed, eval, board);
    CHECK(weighed[0].share == doctest::Approx(0.6f));
    CHECK(weighed[1].share == doctest::Approx(0.1f));
    CHECK(weighed[2].share == doctest::Approx(0.0f));  // a move the network gives nothing
}

TEST_CASE("practical chances: the tables' choice, a fake oracle answering for each position") {
    // White to move, a draw by a fake answer: three moves keep it, one loses. Black's replies after each, by the fake.
    const chess::Board board("4k3/8/8/8/8/8/8/R3K3 w - - 0 1");
    lichess::Tablebase root;
    root.outcome = lichess::Outcome::Draw;
    root.moves   = {tableMove("a1a2", lichess::Outcome::Draw), tableMove("a1a3", lichess::Outcome::Draw),
                    tableMove("e1d1", lichess::Outcome::Draw), tableMove("e1d2", lichess::Outcome::Win)};
    std::map<std::string, lichess::Tablebase> after;
    const auto replyAnswer = [](int losing, int holding) {
        lichess::Tablebase t;
        t.outcome = lichess::Outcome::Draw;
        for (int i = 0; i < holding; ++i) t.moves.push_back(tableMove(fmt::format("h{}", i), lichess::Outcome::Draw));
        for (int i = 0; i < losing; ++i)
            t.moves.push_back(tableMove(fmt::format("l{}", i), lichess::Outcome::Win));  // a win for White after it
        return t;
    };
    const auto fenAfter = [&](const std::string& uci) {
        auto b = board;
        b.makeMove<true>(chess::uci::uciToMove(board, uci));
        return b.getFen();
    };
    after[fenAfter("a1a2")]   = replyAnswer(1, 4);
    after[fenAfter("a1a3")]   = replyAnswer(3, 2);
    after[fenAfter("e1d1")]   = replyAnswer(2, 1);
    int asked                 = 0;
    const TablesOracle oracle = [&](const chess::Board& b) -> std::optional<lichess::Tablebase> {
        ++asked;
        const auto it = after.find(b.getFen());
        if (it == after.end()) return std::nullopt;
        return it->second;
    };
    auto pick = tablesChance(board, positionKeys(board, {}), root, oracle);
    REQUIRE(pick);
    CHECK(pick->uci == "a1a3");
    CHECK(pick->choice.losing_replies == 3);
    CHECK(pick->choice.replies == 5);
    CHECK(pick->choice.candidates.size() == 3);  // e1d2 loses the draw: no candidate
    CHECK(asked == 3);

    // Weighed as by Maia (the fake replies are no moves of a board: their shares set by hand): a1a3's three losing
    // replies are rare, e1d1's two natural.
    auto weighed = pick->moves;
    for (auto& m : weighed) {
        for (auto& r : m.replies) r.share = r.uci[0] == 'l' ? (m.uci == "e1d1" ? 0.4f : 0.02f) : 0.1f;
    }
    auto choice = chanceCandidates(weighed, {});
    for (const auto i : choice.candidates) weighed[i].weighed = true;
    chooseChance(weighed, choice);
    CHECK(weighed[choice.index].uci == "e1d1");

    // The tables' win: converted, their first move; their loss: their first move too, unless always (the endgames).
    root.outcome = lichess::Outcome::Win;
    root.moves   = {tableMove("a1a8", lichess::Outcome::Loss), tableMove("a1a2", lichess::Outcome::Loss)};
    pick         = tablesChance(board, {}, root, oracle);
    REQUIRE(pick);
    CHECK(pick->uci == "a1a8");
    CHECK(pick->choice.why == ChanceWhy::Winning);
    root.outcome = lichess::Outcome::Loss;
    root.moves   = {tableMove("e1d1", lichess::Outcome::Win), tableMove("a1a3", lichess::Outcome::Win)};
    after[fenAfter("e1d1")].outcome = lichess::Outcome::Win;
    pick                            = tablesChance(board, {}, root, oracle);
    REQUIRE(pick);
    CHECK(pick->choice.why == ChanceWhy::Worse);
    CHECK(pick->uci == "e1d1");
    // A position without a move: none.
    CHECK_FALSE(tablesChance(board, {}, lichess::Tablebase{}, oracle));
}

TEST_CASE("practical chances: the 3-piece tables, the defender of a lost endgame, the attacker of a draw") {
    const auto paths = tables3();
    const auto lock  = lockSyzygy();
    forgetSyzygy();
    const auto oracle = [&](const chess::Board& b) { return probeDiskTables(b, paths, false); };
    const auto check  = [&](const std::string& fen, bool always, int result) {
        CAPTURE(fen);
        const chess::Board board(fen);
        const auto answer = probeDiskTables(board, paths);
        REQUIRE(answer);
        REQUIRE(outcomeResult(answer->outcome) == result);
        const auto pick = tablesChance(board, positionKeys(board, {}), *answer, oracle, {}, always);
        REQUIRE(pick);
        // The move with the most losing replies among those that keep the result, the first in the tables' order.
        const auto losing = losingByTables(board, paths);
        int most          = -1;
        std::string first;
        for (const auto& m : answer->moves) {
            if (moveResult(m) != result) continue;
            if (losing.at(m.uci).first > most) {
                most  = losing.at(m.uci).first;
                first = m.uci;
            }
        }
        CHECK(pick->uci == first);
        CHECK(pick->choice.losing_replies == most);
        CHECK(pick->choice.replies == losing.at(first).second);
        return pick->choice;
    };
    // The opposition (the catalogue's), after White's Kd6: Black is lost; its practical defence leaves White the most
    // ways of throwing the win away.
    const auto defence = check("4k3/8/3K4/4P3/8/8/8/8 b - - 1 1", true, -1);
    CHECK(defence.why == ChanceWhy::Chances);
    CHECK(defence.losing_replies > 0);
    // Without `always` (a game against an engine): lost, the tables' first move.
    {
        const chess::Board board("4k3/8/3K4/4P3/8/8/8/8 b - - 1 1");
        const auto answer = probeDiskTables(board, paths);
        REQUIRE(answer);
        const auto pick = tablesChance(board, {}, *answer, oracle);
        REQUIRE(pick);
        CHECK(pick->choice.why == ChanceWhy::Worse);
        CHECK(pick->uci == answer->moves.front().uci);
    }
    // A rook's pawn the black king holds in the corner: White attacks the draw with the move that leaves Black the most
    // ways to lose it.
    const auto attack = check("k7/8/8/8/8/8/P7/K7 w - - 0 1", false, 0);
    CHECK(attack.candidates.size() >= 2);
    forgetSyzygy();
}

TEST_CASE("practical chances: the time an engine would take for its move, from its clock") {
    // 15 + 10 at the start: a fortieth of the time and the increment.
    CHECK(clockMoveMs(GameClock{900, 10}, 0, 900000) == 900000 / 40 + 10000);
    // Short of time: half of what is left at most.
    CHECK(clockMoveMs(GameClock{900, 10}, 30, 3000) == 1500);
    // A fixed time a move: that time; no clock: none.
    CHECK(clockMoveMs(fixedClock(10), 5, 10000) == 10000);
    CHECK(clockMoveMs(noClock(), 0, 0) == 0);
    // 40 moves in 90 minutes: the moves to go and two.
    GameClock classical{5400, 0};
    classical.moves = 40;
    classical.more  = {{0, 1800, 30}};
    CHECK(clockMoveMs(classical, 0, 5400000) == 5400000 / 42);
    CHECK(clockMoveMs(classical, 38, 600000) == 600000 / 4);
    // A delay: its seconds a move, which cost nothing, short of time too.
    GameClock delay{300, 5};
    delay.delay = true;
    CHECK(clockMoveMs(delay, 0, 300000) == 300000 / 40 + 5000);
    CHECK(clockMoveMs(delay, 0, 4000) == 4000 / 40 + 5000);
}

TEST_CASE("practical chances: the mockup's rook and bishop against rook, when FCG_SYZYGY names the 5-piece tables") {
    const char* paths = std::getenv("FCG_SYZYGY");
    if (!paths || !*paths) {
        MESSAGE("FCG_SYZYGY names no 5-piece tables: skipped");
        return;
    }
    const chess::Board board("3k4/8/8/3B4/3R4/2r5/K7/8 w - - 0 1");
    const auto lock = lockSyzygy();
    forgetSyzygy();
    const auto started = std::chrono::steady_clock::now();
    const auto answer  = probeDiskTables(board, paths, false);
    REQUIRE(answer);
    CHECK(outcomeResult(answer->outcome) == 0);
    const auto oracle = [&](const chess::Board& b) { return probeDiskTables(b, paths, false); };
    const auto pick   = tablesChance(board, positionKeys(board, {}), *answer, oracle);
    const auto took   = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    REQUIRE(pick);
    int draws = 0;
    for (const auto& m : answer->moves) draws += moveResult(m) == 0 ? 1 : 0;
    MESSAGE(fmt::format(
        "{} moves keep the draw, {} candidates once the material is kept; the choice {} ({} losing "
        "replies of {}), in {:.1f} ms",
        draws, pick->choice.candidates.size(), pick->uci, pick->choice.losing_replies, pick->choice.replies, took));
    CHECK(pick->uci == "a2b2");
    CHECK(pick->choice.losing_replies == 15);
    CHECK(pick->choice.replies == 19);
    if (const char* net_path = std::getenv("FCG_MAIA_NETWORK"); net_path && *net_path) {
        std::string error;
        const auto net = study::Maia3Net::load(net_path, error);
        REQUIRE_MESSAGE(net, error);
        const char* rating_text = std::getenv("FCG_MAIA_RATING");
        const int rating        = rating_text && *rating_text ? std::atoi(rating_text) : 1500;
        const auto shares       = [&](chess::Move m) -> std::optional<study::MaiaEval> {
            const std::vector<chess::Move> line{m};
            return net->evaluate(board, line, rating, rating);
        };
        const auto weighed = tablesChance(board, positionKeys(board, {}), *answer, oracle, shares);
        REQUIRE(weighed);
        std::string ranks;
        std::vector<std::pair<double, std::string>> order;
        for (const auto i : weighed->choice.candidates)
            order.emplace_back(losingWeight(weighed->moves[i].replies), weighed->moves[i].uci);
        std::sort(order.rbegin(), order.rend());
        for (std::size_t i = 0; i < std::min<std::size_t>(5, order.size()); ++i)
            ranks += fmt::format("{}{} {:.2f}", i ? ", " : "", order[i].second, order[i].first);
        MESSAGE(fmt::format("weighed by {}: the choice {} ({} losing replies of {}, weight {:.2f}); the first five: {}",
                            net_path, weighed->uci, weighed->choice.losing_replies, weighed->choice.replies,
                            weighed->choice.losing, ranks));
    }
    forgetSyzygy();
}

TEST_CASE("practical chances: an engine's choice in a level middlegame, when FCG_PRACTICAL_ENGINE names one") {
    const char* program = std::getenv("FCG_PRACTICAL_ENGINE");
    if (!program || !*program) {
        MESSAGE("FCG_PRACTICAL_ENGINE names no engine: skipped");
        return;
    }
    const char* given = std::getenv("FCG_PRACTICAL_FEN");
    // A level middlegame of a Lichess game of January 2013 (CC0, lichess.org/ewgdih6m, move 18), by default.
    const std::string fen =
        given && *given ? given : "r3r2k/3bbppp/1qnppn2/p1p5/1p2P3/P1PP1N1P/BP1QNPPB/R3R1K1 w - - 1 18";
    EngineEntry entry;
    entry.name     = "engine";
    entry.cmd      = program;
    entry.protocol = "uci";
    entry.options  = {{"Threads", "1"}, {"Hash", "64"}, {"OwnBook", "false"}};
    const std::atomic<bool> stop{false};
    const GameClock clock{900, 10};
    const auto time          = clockMoveMs(clock, 0, 900000);
    const std::string normal = "go wtime 900000 btime 900000 winc 10000 binc 10000";
    {
        EnginePlayer engine(entry, stop);
        std::string error;
        REQUIRE_MESSAGE(engine.start(false, error), error);
        REQUIRE(engine.newGame());
        const auto started = std::chrono::steady_clock::now();
        std::string info;
        const auto alone = engine.go("position fen " + fen, normal, std::chrono::seconds(120),
                                     [&](const std::string& l) { info = l; });
        const auto took  = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        REQUIRE(alone);
        MESSAGE(fmt::format("alone at 15 + 10: {} in {:.1f} s ({})", *alone, took, info));
    }
    EnginePlayer engine(entry, stop);
    std::string error;
    REQUIRE_MESSAGE(engine.start(false, error), error);
    REQUIRE(engine.newGame());
    BoardMatchSetup::Chances chances;
    chances.on = true;
    if (const char* net_path = std::getenv("FCG_MAIA_NETWORK"); net_path && *net_path) {
        auto net = study::Maia3Net::load(net_path, error);
        REQUIRE_MESSAGE(net, error);
        chances.maia = std::make_shared<const study::Maia3Net>(std::move(*net));
        if (const char* rating = std::getenv("FCG_MAIA_RATING"); rating && *rating)
            chances.maia_rating = std::atoi(rating);
    }
    const auto found =
        chancesSearch(engine, chances, fen, false, {}, time, std::chrono::seconds(120), [] { return false; }, normal);
    REQUIRE(found.move);
    std::string table;
    for (const auto i : found.choice.candidates) {
        const auto& m     = found.moves[i];
        const auto losing = losingReplies(m.replies);
        table += fmt::format("\n  {} {:+} material {} · {} losing of {} (weight {:.2f})", m.uci, *m.cp, m.material,
                             std::count(losing.begin(), losing.end(), true), m.replies.size(), losingWeight(m.replies));
    }
    MESSAGE(
        fmt::format("practical at 15 + 10 ({} ms): {} in {} ms (its lines {} ms), {} lines, {} candidates, why {}{}",
                    time, *found.move, found.took_ms, found.lines_ms, found.moves.size(),
                    found.choice.candidates.size(), static_cast<int>(found.choice.why), table));
    CHECK(found.took_ms <= time + 1000);
}
