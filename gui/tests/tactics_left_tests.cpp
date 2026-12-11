// An opponent that leaves the user tactics to find (#216): when it may leave one (the move window, the gap since the
// last, the frequency, a contested game), its candidates at a first look, a chance by the checks' lines and its kind on
// real positions, the choice from given evaluations; after the game, which were found, the saved game's comments,
// variation and tags read back, the card of the day's review a missed one becomes. And, when FCG_TACTICS_ENGINE and
// FCG_TACTICS_PGN name an engine and a PGN file, a measure of how often a chance comes on real games and what the
// checks cost.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "board_game.hpp"
#include "board_text.hpp"
#include "exercise_hunt.hpp"
#include "game_analysis.hpp"
#include "i18n.hpp"
#include "tactics_left.hpp"
#include "training.hpp"
#include "visit_cards.hpp"

using namespace fcg;

namespace {

// A position of a Lichess game of January 2013 (CC0), the mockup's: White to move at move 11, where 11.O-O, the most
// natural move, lets 11…c4 trap the bishop on d3.
const char* const MOCKUP = "rnb2rk1/pp2b1pp/1q2p3/2ppPp2/3P4/2NB1NQ1/PPP2PPP/R3K2R w KQ - 2 11";

AnalysisLine line(int cp, std::vector<std::string> pv, int depth = 12) {
    AnalysisLine l;
    l.score = fastchess::Score{fastchess::ScoreType::CP, cp};
    l.pv    = std::move(pv);
    l.depth = depth;
    return l;
}

AnalysisLine mateLine(int moves, std::vector<std::string> pv) {
    AnalysisLine l;
    l.score = fastchess::Score{fastchess::ScoreType::MATE, moves};
    l.pv    = std::move(pv);
    l.depth = 10;
    return l;
}

TacticLeft leftAt(int number) {
    TacticLeft t;
    t.number = number;
    return t;
}

chess::Move uciMove(const chess::Board& board, const std::string& uci) { return chess::uci::uciToMove(board, uci); }

// The mockup's checks, as Gaia 4.5.1 gave them at 100,000 nodes: after 11.O-O, 11…c4 alone wins; after the others,
// nothing does.
std::optional<std::vector<AnalysisLine>> mockupCheck(const std::string& candidate) {
    if (candidate == "e1g1")
        return std::vector{line(416, {"c5c4", "d3c4", "d5c4", "d4d5", "f5f4"}), line(11, {"b8d7"})};
    return std::vector{line(80, {"b8d7"}), line(60, {"a7a6"})};
}

// The first look at the mockup's position, as a depth-1 search would order it: O-O best-looking, Rb1 near.
std::vector<AnalysisLine> mockupLook() {
    return {line(-120, {"e1g1"}, 1), line(-141, {"a1b1"}, 1), line(-150, {"h2h3"}, 1), line(-240, {"g3h3"}, 1),
            line(-600, {"d3f5"}, 1)};
}

}  // namespace

TEST_CASE("tactics left: the window, from move 10 to 40, once a game or every 8 moves at most") {
    CHECK_FALSE(tacticsWindow(9, {}, false));
    CHECK(tacticsWindow(10, {}, false));
    CHECK(tacticsWindow(40, {}, true));
    CHECK_FALSE(tacticsWindow(41, {}, true));
    const std::vector<TacticLeft> one{leftAt(12)};
    // At most one a game: none after the first.
    CHECK_FALSE(tacticsWindow(30, one, false));
    // Whenever it can: 8 moves at least after the last one.
    CHECK_FALSE(tacticsWindow(19, one, true));
    CHECK(tacticsWindow(20, one, true));
    const std::vector<TacticLeft> two{leftAt(12), leftAt(25)};
    CHECK_FALSE(tacticsWindow(32, two, true));
    CHECK(tacticsWindow(33, two, true));
    // Contested: within 2 pawns, either side's.
    CHECK(tacticsContested(0));
    CHECK(tacticsContested(200));
    CHECK(tacticsContested(-200));
    CHECK_FALSE(tacticsContested(201));
    CHECK_FALSE(tacticsContested(-350));
}

TEST_CASE("tactics left: the candidates, the moves within a pawn of the best at the first look, best first") {
    const chess::Board board(MOCKUP);
    auto look = mockupLook();
    // Out of order (a search stopped between depths), a move twice, a move that is not legal: sorted, once, left out.
    look.push_back(line(-125, {"e1g1"}, 1));
    look.push_back(line(-100, {"e1e8"}, 1));
    std::swap(look[0], look[2]);
    const auto candidates = tacticCandidates(board, look);
    CHECK(candidates == std::vector<std::string>{"e1g1", "a1b1", "h2h3"});
    CHECK(tacticCandidates(board, {}).empty());
}

TEST_CASE("tactics left: the kind of the winning move on real positions") {
    // An undefended piece taken: easy.
    {
        const chess::Board b("4k3/8/8/3n4/8/8/8/3QK3 w - - 0 1");
        CHECK(tacticKind(b, uciMove(b, "d1d5")) == TacticKind::Easy);
    }
    // The same knight defended by a pawn: a capture that starts something, medium.
    {
        const chess::Board b("4k3/8/4p3/3n4/8/8/8/3QK3 w - - 0 1");
        CHECK(tacticKind(b, uciMove(b, "d1d5")) == TacticKind::Medium);
    }
    // An undefended pawn: easy too, as the mockup's measure counted it.
    {
        const chess::Board b("4k3/8/8/3p4/8/8/8/3QK3 w - - 0 1");
        CHECK(tacticKind(b, uciMove(b, "d1d5")) == TacticKind::Easy);
    }
    // A quiet move whose line mates by force: easy.
    {
        const chess::Board b("6k1/5pp1/7p/8/8/8/8/R5K1 w - - 0 1");
        CHECK(tacticKind(b, uciMove(b, "g1f2")) == TacticKind::Hard);
        CHECK(tacticKind(b, uciMove(b, "g1f2"), true) == TacticKind::Easy);
    }
    // A mate: easy.
    {
        const chess::Board b("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");
        CHECK(tacticKind(b, uciMove(b, "a1a8")) == TacticKind::Easy);
    }
    // A check that does not mate: medium.
    {
        const chess::Board b("6k1/5pp1/7p/8/8/8/8/R5K1 w - - 0 1");
        CHECK(tacticKind(b, uciMove(b, "a1a8")) == TacticKind::Medium);
    }
    // The mockup's 11…c4, a pawn's quiet step: hard.
    {
        chess::Board b(MOCKUP);
        b.makeMove<true>(uciMove(b, "e1g1"));
        CHECK(tacticKind(b, uciMove(b, "c5c4")) == TacticKind::Hard);
    }
}

TEST_CASE("tactics left: a chance after a move, by the check's two lines") {
    const chess::Board board(MOCKUP);
    const auto t = tacticAfter(board, "e1g1", *mockupCheck("e1g1"));
    REQUIRE(t);
    CHECK(t->move == "e1g1");
    CHECK(t->win == "c5c4");
    CHECK(t->kind == TacticKind::Hard);
    CHECK(t->best == 416);
    CHECK(t->next == 11);
    CHECK(t->number == 11);
    CHECK(t->line == std::vector<std::string>{"c5c4", "d3c4", "d5c4", "d4d5", "f5f4"});
    // The rule of #212: the best +2 or more, the next +0.5 at most.
    CHECK_FALSE(tacticAfter(board, "e1g1", std::vector{line(199, {"c5c4"}), line(0, {"b8d7"})}));
    CHECK_FALSE(tacticAfter(board, "e1g1", std::vector{line(400, {"c5c4"}), line(51, {"b8d7"})}));
    CHECK(tacticAfter(board, "e1g1", std::vector{line(200, {"c5c4"}), line(50, {"b8d7"})}));
    // A single line (one legal reply), or a move that is not legal: none.
    CHECK_FALSE(tacticAfter(board, "e1g1", std::vector{line(400, {"c5c4"})}));
    CHECK_FALSE(tacticAfter(board, "e1e8", *mockupCheck("e1g1")));
    // A mate for the user: a chance, its best a mate's.
    {
        const auto m = tacticAfter(board, "e1g1", std::vector{mateLine(3, {"c5c4"}), line(0, {"b8d7"})});
        REQUIRE(m);
        CHECK(m->best == HUNT_MATE - 3);
        CHECK(m->kind == TacticKind::Easy);
    }
    // Taking back on the square just taken on is no tactic: any player finds it.
    {
        const chess::Board b("r1bqkbnr/pppp1ppp/2n5/4p3/3PP3/8/PPP2PPP/RNBQKBNR w KQkq - 0 3");
        CHECK_FALSE(tacticAfter(b, "d4e5", std::vector{line(300, {"c6e5"}), line(-200, {"g8f6"})}));
        CHECK(tacticAfter(b, "d4e5", std::vector{line(300, {"d8h4"}), line(-200, {"g8f6"})}));
    }
    // Nor an escape from check with three moves or fewer.
    {
        const chess::Board b("6k1/5pp1/7p/8/8/8/5PPP/3R2K1 w - - 0 1");
        CHECK_FALSE(tacticAfter(b, "d1d8", std::vector{line(300, {"g8h7"}), line(-200, {"f7f6"})}));
    }
}

TEST_CASE("tactics left: the choice from given evaluations, contested or not, the kinds, none of the kind") {
    const chess::Board board(MOCKUP);
    int evals = 0, looks = 0, checks = 0;
    int eval_cp = -141;
    std::map<std::string, std::vector<AnalysisLine>> lines;
    TacticSearches s;
    s.eval = [&]() -> std::optional<int> {
        ++evals;
        return eval_cp;
    };
    s.look = [&]() -> std::optional<std::vector<AnalysisLine>> {
        ++looks;
        return mockupLook();
    };
    s.check = [&](const std::string& c) -> std::optional<std::vector<AnalysisLine>> {
        ++checks;
        if (const auto it = lines.find(c); it != lines.end()) return it->second;
        return mockupCheck(c);
    };
    // Hard asked: 11.O-O, leaving 11…c4; the checks stop at it, the first candidate.
    auto t = chooseTactic(board, {}, false, TacticKind::Hard, s);
    REQUIRE(t);
    CHECK(t->move == "e1g1");
    CHECK(t->win == "c5c4");
    CHECK(checks == 1);
    // Medium asked: no chance of that kind, every candidate checked, none left.
    checks = 0;
    CHECK_FALSE(chooseTactic(board, {}, false, TacticKind::Medium, s));
    CHECK(checks == 3);
    // Two chances of the kind asked: the one that looks best at the first look; of another kind, passed over.
    lines["e1g1"] = {line(300, {"c5d4"}), line(0, {"b8d7"})};    // a capture of a defended pawn, medium
    lines["a1b1"] = {line(250, {"a7a6"}), line(20, {"b8d7"})};   // quiet, hard
    lines["h2h3"] = {line(450, {"b8c6"}), line(-10, {"a7a6"})};  // quiet, hard, better but looks worse
    checks        = 0;
    t             = chooseTactic(board, {}, false, TacticKind::Hard, s);
    REQUIRE(t);
    CHECK(t->move == "a1b1");
    CHECK(t->kind == TacticKind::Hard);
    CHECK(checks == 2);
    t = chooseTactic(board, {}, false, TacticKind::Medium, s);
    REQUIRE(t);
    CHECK(t->move == "e1g1");
    CHECK(t->win == "c5d4");
    // A measure: every chance, of every kind, in the first look's order.
    const auto all = findTactics(board, mockupLook(), std::nullopt, s.check);
    REQUIRE(all.size() == 3);
    CHECK(all[0].kind == TacticKind::Medium);
    CHECK(all[1].kind == TacticKind::Hard);
    CHECK(all[2].move == "h2h3");
    lines.clear();
    // Not contested: no first look, no check.
    eval_cp = 260;
    evals = looks = checks = 0;
    CHECK_FALSE(chooseTactic(board, {}, false, TacticKind::Hard, s));
    CHECK(evals == 1);
    CHECK(looks == 0);
    CHECK(checks == 0);
    eval_cp = -200;
    CHECK(chooseTactic(board, {}, false, TacticKind::Hard, s));
    // The window closed: nothing searched. Once a game, one left already; or too soon after the last one.
    evals = 0;
    CHECK_FALSE(chooseTactic(board, std::vector{leftAt(5)}, false, TacticKind::Hard, s));
    CHECK_FALSE(chooseTactic(board, std::vector{leftAt(4)}, true, TacticKind::Hard, s));
    CHECK(evals == 0);
    CHECK(chooseTactic(board, std::vector{leftAt(3)}, true, TacticKind::Hard, s));
    // Before move 10.
    evals = 0;
    CHECK_FALSE(chooseTactic(chess::Board("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1"), {}, true,
                             TacticKind::Hard, s));
    CHECK(evals == 0);
    // A search stopped: none, and nothing further asked.
    s.check = [&](const std::string&) -> std::optional<std::vector<AnalysisLine>> { return std::nullopt; };
    CHECK_FALSE(chooseTactic(board, {}, false, TacticKind::Hard, s));
}

namespace {

// The mockup's game: from its position, 11.O-O c4 left and missed (11…Nc6), then 12.a3 Nd7.
ReplayGame mockupGame(const std::vector<std::string>& moves) {
    ReplayGame game;
    game.start_fen = MOCKUP;
    game.headers   = {
        {"Event", "RookStudio game against an engine"}, {"White", "Gaia 4.5.1"}, {"Black", "Tester"}, {"Result", "*"}};
    game.result = "*";
    chess::Board board(MOCKUP);
    for (const auto& u : moves) {
        ReplayMove m;
        m.move  = uciMove(board, u);
        m.mover = board.sideToMove();
        m.san   = chess::uci::moveToSan(board, m.move);
        board.makeMove<true>(m.move);
        game.moves.push_back(std::move(m));
    }
    return game;
}

TacticLeft mockupTactic() {
    auto t = *tacticAfter(chess::Board(MOCKUP), "e1g1", *mockupCheck("e1g1"));
    t.ply  = 0;
    return t;
}

}  // namespace

TEST_CASE("tactics left: found or missed at the end, a move taken back and played otherwise left out") {
    const auto t = mockupTactic();
    {
        const auto game = mockupGame({"e1g1", "b8c6", "a2a3"});
        const auto o    = tacticOutcomes(game, false, std::vector{t});
        REQUIRE(o.size() == 1);
        CHECK_FALSE(o[0].found);
        CHECK(o[0].reply == "b8c6");
        CHECK(tacticsFound(o) == 0);
    }
    {
        const auto game = mockupGame({"e1g1", "c5c4"});
        const auto o    = tacticOutcomes(game, false, std::vector{t});
        REQUIRE(o.size() == 1);
        CHECK(o[0].found);
        CHECK(tacticsFound(o) == 1);
    }
    {
        // The game ended after the engine's move: missed, no reply.
        const auto o = tacticOutcomes(mockupGame({"e1g1"}), false, std::vector{t});
        REQUIRE(o.size() == 1);
        CHECK_FALSE(o[0].found);
        CHECK(o[0].reply.empty());
    }
    // Another move there (taken back, played otherwise), or a game too short: none.
    CHECK(tacticOutcomes(mockupGame({"a1b1", "b8c6"}), false, std::vector{t}).empty());
    CHECK(tacticOutcomes(mockupGame({}), false, std::vector{t}).empty());
}

TEST_CASE("tactics left: what the line wins, the end's texts, the comment") {
    i18n::setLanguage(i18n::Language::English);
    chess::Board after(MOCKUP);
    after.makeMove<true>(uciMove(after, "e1g1"));
    const auto t    = mockupTactic();
    const auto gain = tacticGain(after, t);
    MESSAGE("11…c4 wins, by the commentary's facts: ", static_cast<int>(gain));
    CHECK(gain == TacticGain::Piece);
    CHECK(tacticEvalText(t, chess::Color::BLACK) == "−4.16");
    CHECK(tacticEvalText(t, chess::Color::WHITE) == "+4.16");
    CHECK(tacticWinText(after, t) == "11…c4!");
    CHECK(tacticMoveText(chess::Board(MOCKUP), t) == "11.O-O");
    CHECK(tacticKindText(TacticKind::Hard) == "hard, a quiet move");
    CHECK(tacticGainText(TacticGain::Piece, "−4.16") == "wins a piece (−4.16)");
    CHECK(tacticGainText(TacticGain::Mates, "#−1") == "mates");
    const auto comment = tacticComment(after, t, chess::Color::BLACK);
    CHECK(comment.rfind("Left on purpose: 11…c4 ", 0) == 0);
    // A mate at once.
    const chess::Board mate("6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1");
    TacticLeft m;
    m.win  = "a1a8";
    m.best = HUNT_MATE - 1;
    CHECK(tacticGain(mate, m) == TacticGain::Mates);
    CHECK(tacticComment(mate, m, chess::Color::WHITE) == "Left on purpose: 1.Ra8# mated.");
    // Only the evaluation.
    TacticLeft e;
    e.win  = "a1a2";
    e.best = 231;
    CHECK(tacticGain(mate, e) == TacticGain::Evaluation);
    CHECK(tacticComment(mate, e, chess::Color::WHITE) == "Left on purpose: 1.Ra2 was winning (+2.31).");
}

TEST_CASE("tactics left: the saved game, a comment after its move, the missed one's line a variation, its tags") {
    i18n::setLanguage(i18n::Language::English);
    const auto game     = mockupGame({"e1g1", "b8c6", "a2a3", "c6d4"});
    const auto outcomes = tacticOutcomes(game, false, std::vector{mockupTactic()});
    const auto tree     = tacticsTree(game, false, outcomes);
    CHECK(tree.main.header("Chances") == "1");
    CHECK(tree.main.header("ChancesFound") == "0");
    CHECK(tree.main.moves[0].notes.after.rfind("Left on purpose: 11…c4 ", 0) == 0);
    REQUIRE(tree.variations.size() == 1);
    CHECK(tree.variations[0].from == 1);
    CHECK(tree.variations[0].moves.front().san == "c4");
    CHECK(tacticVariation(tree, outcomes[0]) == 0);

    // Written as PGN and read back: the same tags, comment and variation.
    const auto pgn = gamePgn(tree, false);
    MESSAGE(pgn);
    std::string error;
    const auto read = readPgnGame(pgn, error);
    REQUIRE_MESSAGE(read, error);
    CHECK(read->header("Chances") == "1");
    CHECK(read->header("ChancesFound") == "0");
    REQUIRE(read->moves.size() == 4);
    CHECK(read->moves[0].notes.after == tree.main.moves[0].notes.after);
    const auto vars = readVariations(pgn, *read, false);
    REQUIRE(vars.size() == 1);
    CHECK(vars[0].from == 1);
    REQUIRE(vars[0].moves.size() == tree.variations[0].moves.size());
    for (std::size_t i = 0; i < vars[0].moves.size(); ++i)
        CHECK(vars[0].moves[i].move == tree.variations[0].moves[i].move);

    // Found: the comment, no variation; ChancesFound 1.
    const auto found_game = mockupGame({"e1g1", "c5c4", "d3c4"});
    const auto found      = tacticOutcomes(found_game, false, std::vector{mockupTactic()});
    const auto found_tree = tacticsTree(found_game, false, found);
    CHECK(found_tree.main.header("ChancesFound") == "1");
    CHECK(found_tree.variations.empty());
    CHECK(!found_tree.main.moves[0].notes.after.empty());
    // None came: the tags say 0, nothing else changes.
    const auto none = tacticsTree(game, false, {});
    CHECK(none.main.header("Chances") == "0");
    CHECK(none.variations.empty());
    CHECK(none.main.moves[0].notes.after.empty());
}

TEST_CASE("tactics left: a missed one becomes a card of the day's review, the position after the engine's move") {
    const auto game = mockupGame({"e1g1", "b8c6", "a2a3"});
    auto t          = mockupTactic();
    t.reply_cp      = -10;
    t.reply_line    = {"a2a3", "c6d4"};
    const auto o    = tacticOutcomes(game, false, std::vector{t});
    REQUIRE(o.size() == 1);
    const auto e = tacticExercise(game, false, o[0], "Gaia 4.5.1");
    REQUIRE(e);
    chess::Board after(MOCKUP);
    after.makeMove<true>(uciMove(after, "e1g1"));
    CHECK(e->key == after.hash());
    CHECK(e->board().getFen() == after.getFen());
    CHECK(e->side() == chess::Color::BLACK);
    CHECK(e->best == "c5c4");
    CHECK(e->played == "b8c6");
    CHECK(e->line == "c5c4 d3c4 d5c4 d4d5 f5f4");
    CHECK(e->visit);
    CHECK(e->engine == "Gaia 4.5.1");
    CHECK(e->nodes == TACTICS_NODES);
    REQUIRE(e->score);
    CHECK(e->score->value == 416);
    REQUIRE(e->after);
    CHECK(e->after->value == 10);  // the engine's, to move after the reply
    CHECK(e->reply == "a2a3 c6d4");
    CHECK(e->game_key == reviewKey(game));
    // Put among the user's mistakes, due within the day; the same position not twice.
    MistakeRecord record;
    const int64_t now = 1'800'000'000;
    CHECK(addGuessCard(record, *e, now, trainingScheduler()));
    REQUIRE(record.exercises.size() == 1);
    CHECK(record.exercises.begin()->second.card.due <= now + 86400);
    CHECK_FALSE(addGuessCard(record, *e, now, trainingScheduler()));
    // Found, or in Chess960: none.
    const auto found_game = mockupGame({"e1g1", "c5c4"});
    const auto found      = tacticOutcomes(found_game, false, std::vector{mockupTactic()});
    CHECK_FALSE(tacticExercise(found_game, false, found[0], "Gaia 4.5.1"));
    CHECK_FALSE(tacticExercise(game, true, o[0], "Gaia 4.5.1"));
}

TEST_CASE("tactics left: kept with the game, written and read back") {
    auto t                 = mockupTactic();
    t.reply_cp             = 25;
    t.reply_line           = {"a2a3"};
    const nlohmann::json j = std::vector{t};
    const auto back        = j.get<std::vector<TacticLeft>>();
    REQUIRE(back.size() == 1);
    CHECK(back[0] == t);
    // Without a reply judged: none read.
    auto u                 = mockupTactic();
    const nlohmann::json k = u;
    CHECK_FALSE(k.contains("reply_cp"));
    CHECK(k.get<TacticLeft>() == u);
}

// ---------------------------------------------------------------------------
// The measure, by hand (FCG_TACTICS_ENGINE, FCG_TACTICS_PGN; FCG_TACTICS_GAMES games, 30 by default)

namespace {

// The games of a PGN file, as texts, `most` at most.
std::vector<std::string> pgnGames(const std::string& file, int most) {
    std::ifstream in(file);
    std::vector<std::string> out;
    std::string current;
    bool moves = false;
    for (std::string l; std::getline(in, l);) {
        if (l.rfind("[Event ", 0) == 0 && moves) {
            out.push_back(std::move(current));
            current.clear();
            moves = false;
            if (static_cast<int>(out.size()) >= most) return out;
        }
        if (!l.empty() && l[0] != '[') moves = true;
        current += l + "\n";
    }
    if (!current.empty() && static_cast<int>(out.size()) < most) out.push_back(std::move(current));
    return out;
}

EngineEntry measureEngine(const char* program) {
    EngineEntry e;
    e.name     = "checker";
    e.cmd      = program;
    e.protocol = "uci";
    return e;
}

}  // namespace

TEST_CASE("tactics left: the mockup's example with a real engine, when FCG_TACTICS_ENGINE names one") {
    const char* program = std::getenv("FCG_TACTICS_ENGINE");
    if (!program || !*program) {
        MESSAGE("FCG_TACTICS_ENGINE names no engine: skipped");
        return;
    }
    const std::atomic<bool> stop{false};
    EnginePlayer checker(measureEngine(program), stop);
    std::string error;
    REQUIRE_MESSAGE(checker.start(false, error, tacticsCheckerOptions()), error);
    REQUIRE(checker.newGame());
    for (const auto kind : {TacticKind::Easy, TacticKind::Medium, TacticKind::Hard}) {
        const auto r = tacticsSearch(checker, MOCKUP, false, {}, {}, false, kind, 60000);
        MESSAGE(fmt::format("{}: eval {}, {} candidates, {} checked, {} ms: {}", tacticKindName(kind),
                            r.eval.value_or(0), r.candidates, r.checked, r.took_ms,
                            r.tactic ? fmt::format("{} leaves {} ({:+}, next {:+})", r.tactic->move, r.tactic->win,
                                                   r.tactic->best, r.tactic->next)
                                     : std::string("none")));
        if (kind == TacticKind::Hard) {
            REQUIRE(r.tactic);
            CHECK(r.tactic->move == "e1g1");
            CHECK(r.tactic->win == "c5c4");
        }
    }
}

TEST_CASE(
    "tactics left: how often a chance comes on real games, when FCG_TACTICS_ENGINE and FCG_TACTICS_PGN name them") {
    const char* program = std::getenv("FCG_TACTICS_ENGINE");
    const char* pgn     = std::getenv("FCG_TACTICS_PGN");
    if (!program || !*program || !pgn || !*pgn) {
        MESSAGE("FCG_TACTICS_ENGINE or FCG_TACTICS_PGN names nothing: skipped");
        return;
    }
    const char* given = std::getenv("FCG_TACTICS_GAMES");
    const int most    = given && *given ? std::atoi(given) : 30;
    const std::atomic<bool> stop{false};
    EnginePlayer checker(measureEngine(program), stop);
    std::string error;
    REQUIRE_MESSAGE(checker.start(false, error, tacticsCheckerOptions()), error);
    int games = 0, positions = 0, contested = 0, with = 0, candidates = 0, checked = 0;
    std::map<TacticKind, int> kinds;
    std::map<TacticKind, int> first_of;  // the in-game cost: the checks up to the first chance of each kind
    std::vector<int64_t> times;
    std::vector<std::string> examples;
    for (const auto& text : pgnGames(pgn, most)) {
        const auto game = readPgnGame(text, error);
        if (!game) continue;
        ++games;
        REQUIRE(checker.newGame());
        chess::Board board(game->start_fen.empty() ? std::string(chess::constants::STARTPOS) : game->start_fen);
        std::vector<chess::Move> played;
        for (const auto& m : game->moves) {
            const int number = static_cast<int>(board.fullMoveNumber());
            if (number >= TACTICS_FROM_MOVE && number <= TACTICS_TO_MOVE) {
                ++positions;
                const auto r = tacticsSearch(
                    checker, game->start_fen.empty() ? std::string(chess::constants::STARTPOS) : game->start_fen, false,
                    played, {}, false, std::nullopt, 600000);
                if (r.eval && tacticsContested(*r.eval)) {
                    ++contested;
                    times.push_back(r.took_ms);
                    candidates += r.candidates;
                    checked += r.checked;
                    std::set<TacticKind> seen;
                    for (const auto& t : r.found) seen.insert(t.kind);
                    if (!seen.empty()) ++with;
                    for (const auto k : seen) ++kinds[k];
                    for (const auto& t : r.found)
                        if (examples.size() < 40) {
                            auto after = board;
                            after.makeMove<true>(uciMove(board, t.move));
                            examples.push_back(fmt::format("{} {} leaves {} {} ({:+}, next {:+})", board.getFen(),
                                                           tacticMoveText(board, t), tacticWinText(after, t),
                                                           tacticKindName(t.kind), t.best, t.next));
                        }
                }
            }
            played.push_back(m.move);
            board.makeMove<true>(m.move);
        }
    }
    int64_t sum = 0, top = 0;
    for (const auto t : times) {
        sum += t;
        top = std::max(top, t);
    }
    std::string list;
    for (const auto& e : examples) list += "\n  " + e;
    MESSAGE(fmt::format(
        "{} games, {} positions from move {} to {}, {} contested; {} with a chance ({:.1f} %): easy {}, medium {}, "
        "hard "
        "{}; {:.2f} a side and a game. A contested position's checks: {:.2f} candidates, {:.2f} checked, {} ms on "
        "average, {} ms at most.{}",
        games, positions, TACTICS_FROM_MOVE, TACTICS_TO_MOVE, contested, with,
        contested ? 100.0 * with / contested : 0.0, kinds[TacticKind::Easy], kinds[TacticKind::Medium],
        kinds[TacticKind::Hard], games ? with / (2.0 * games) : 0.0,
        contested ? static_cast<double>(candidates) / contested : 0.0,
        contested ? static_cast<double>(checked) / contested : 0.0,
        times.empty() ? 0 : sum / static_cast<int64_t>(times.size()), top, list));
}

namespace {

// The best `k` lines of a position, at TACTICS_NODES (or as `go` says).
std::vector<AnalysisLine> bestLines(EnginePlayer& engine, const std::string& fen, const std::vector<std::string>& moves,
                                    int k, const std::string& go = {}) {
    std::string position = "position fen " + fen;
    if (!moves.empty()) position += " moves";
    for (const auto& m : moves) position += " " + m;
    engine.setOption("MultiPV", std::to_string(k));
    std::vector<AnalysisLine> lines;
    (void)engine.go(position, go.empty() ? fmt::format("go nodes {}", TACTICS_NODES) : go, std::chrono::seconds(60),
                    [&](const std::string& l) { (void)takeInfoLine(lines, l, k); });
    engine.setOption("MultiPV", "1");
    return lines;
}

}  // namespace

TEST_CASE("tactics left: a game for the end's capture, when FCG_TACTICS_ENGINE and FCG_TACTICS_DEMO name them") {
    // From the mockup's position, the engine White leaving a tactic whenever it can, of any kind; the user (Black,
    // the same engine) missing the first and finding the second; both otherwise playing the engine's best.
    const char* program = std::getenv("FCG_TACTICS_ENGINE");
    const char* file    = std::getenv("FCG_TACTICS_DEMO");
    if (!program || !*program || !file || !*file) {
        MESSAGE("FCG_TACTICS_ENGINE or FCG_TACTICS_DEMO names nothing: skipped");
        return;
    }
    // FCG_TACTICS_DEMO_KIND: the kind left (easy, medium, hard), any by default.
    std::optional<TacticKind> wanted;
    if (const char* k = std::getenv("FCG_TACTICS_DEMO_KIND"); k && *k)
        wanted = std::string(k) == "easy"   ? TacticKind::Easy
                 : std::string(k) == "hard" ? TacticKind::Hard
                                            : TacticKind::Medium;
    const std::atomic<bool> stop{false};
    EnginePlayer engine(measureEngine(program), stop);
    std::string error;
    REQUIRE_MESSAGE(engine.start(false, error, tacticsCheckerOptions()), error);
    REQUIRE(engine.newGame());
    // FCG_TACTICS_DEMO_ELO: the user's moves at that strength (UCI_Elo) rather than the engine's best.
    std::unique_ptr<EnginePlayer> weak;
    if (const char* elo = std::getenv("FCG_TACTICS_DEMO_ELO"); elo && *elo) {
        weak = std::make_unique<EnginePlayer>(measureEngine(program), stop);
        REQUIRE_MESSAGE(
            weak->start(false, error,
                        {{"Threads", "1"}, {"OwnBook", "false"}, {"UCI_LimitStrength", "true"}, {"UCI_Elo", elo}}),
            error);
        REQUIRE(weak->newGame());
    }
    chess::Board board(MOCKUP);
    std::vector<std::string> moves;
    std::vector<chess::Move> played;
    std::vector<TacticLeft> left;
    const auto play = [&](const std::string& u) {
        const auto m = uciMove(board, u);
        played.push_back(m);
        moves.push_back(u);
        board.makeMove<true>(m);
    };
    std::optional<TacticLeft> pending;
    int after_found = -1;
    while (board.isGameOver().second == chess::GameResult::NONE && board.fullMoveNumber() <= 45) {
        if (board.sideToMove() == chess::Color::WHITE) {
            std::optional<TacticLeft> t;
            if (tacticsWindow(static_cast<int>(board.fullMoveNumber()), left, true)) {
                const auto r = tacticsSearch(engine, MOCKUP, false, played, left, true, std::nullopt, 60000);
                for (const auto& f : r.found)
                    if (left.empty() ? !wanted || f.kind == *wanted : f.kind == left.front().kind) {
                        t = f;
                        break;
                    }
            }
            if (t) {
                t->ply = static_cast<int>(moves.size());
                left.push_back(*t);
                pending = *t;
                play(t->move);
            } else {
                const auto lines = bestLines(engine, MOCKUP, moves, 1);
                REQUIRE(!lines.empty());
                play(lines.front().pv.front());
            }
        } else {
            const auto lines = bestLines(engine, MOCKUP, moves, 2);
            REQUIRE(!lines.empty());
            if (pending && left.size() == 1 && lines.size() > 1) {
                // The first one missed: its second best.
                left.back().reply_cp = huntCp(*lines[1].score);
                play(lines[1].pv.front());
            } else if (pending) {
                play(pending->win);
                after_found = 4;
            } else if (weak) {
                std::string position = "position fen " + std::string(MOCKUP) + " moves";
                for (const auto& m : moves) position += " " + m;
                const auto move =
                    weak->go(position, "go movetime 300", std::chrono::seconds(10), [](const std::string&) {});
                REQUIRE(move);
                play(*move);
            } else {
                play(lines.front().pv.front());
            }
            pending.reset();
            if (after_found > 0 && --after_found == 0) break;
        }
    }
    const nlohmann::json j = {{"fen", MOCKUP},
                              {"white", false},
                              {"engine", "Gaia 4.5.1"},
                              {"elo", 1500},
                              {"kind", left.empty() ? TacticKind::Medium : left.front().kind},
                              {"often", true},
                              {"moves", moves},
                              {"result", "*"},
                              {"tactics", left}};
    std::ofstream(file) << j.dump(1);
    MESSAGE(j.dump());
    CHECK(left.size() >= 1);
}

TEST_CASE("tactics left: real games whose players' own moves left tactics, when FCG_TACTICS_SCAN names games") {
    // FCG_TACTICS_SCAN=FROM:TO, the games of FCG_TACTICS_PGN looked through with FCG_TACTICS_ENGINE: each move from
    // move 10 to 40 that the rule would have left (sound at a first look, a single winning reply), the reply found or
    // not; a line a game with two of one side's of a kind, 8 moves apart, written to FCG_TACTICS_DEMO.
    const char* program = std::getenv("FCG_TACTICS_ENGINE");
    const char* pgn     = std::getenv("FCG_TACTICS_PGN");
    const char* scan    = std::getenv("FCG_TACTICS_SCAN");
    const char* file    = std::getenv("FCG_TACTICS_DEMO");
    if (!program || !*program || !pgn || !*pgn || !scan || !*scan || !file || !*file) {
        MESSAGE("FCG_TACTICS_SCAN names nothing: skipped");
        return;
    }
    const int from = std::atoi(scan), to = std::atoi(std::strchr(scan, ':') ? std::strchr(scan, ':') + 1 : scan);
    const std::atomic<bool> stop{false};
    EnginePlayer engine(measureEngine(program), stop);
    std::string error;
    REQUIRE_MESSAGE(engine.start(false, error, tacticsCheckerOptions()), error);
    std::ofstream out(file, std::ios::app);
    const auto texts = pgnGames(pgn, to);
    for (int g = from; g < static_cast<int>(texts.size()); ++g) {
        const auto game = readPgnGame(texts[static_cast<std::size_t>(g)], error);
        if (!game) continue;
        REQUIRE(engine.newGame());
        const std::string start = game->start_fen.empty() ? std::string(chess::constants::STARTPOS) : game->start_fen;
        chess::Board board(start);
        std::vector<std::string> moves;
        std::vector<TacticLeft> left;
        for (std::size_t i = 0; i < game->moves.size(); ++i) {
            const auto m     = game->moves[i].move;
            const auto uci   = chess::uci::moveToUci(m);
            const int number = static_cast<int>(board.fullMoveNumber());
            if (number >= TACTICS_FROM_MOVE && number <= TACTICS_TO_MOVE) {
                const auto eval = bestLines(engine, start, moves, 1);
                if (!eval.empty() && eval.front().score && tacticsContested(huntCp(*eval.front().score))) {
                    chess::Movelist legal;
                    chess::movegen::legalmoves(legal, board);
                    const auto look = bestLines(engine, start, moves, legal.size(), "go depth 1");
                    const auto cand = tacticCandidates(board, look);
                    if (std::find(cand.begin(), cand.end(), uci) != cand.end()) {
                        auto after = moves;
                        after.push_back(uci);
                        if (auto t = tacticAfter(board, uci, bestLines(engine, start, after, 2))) {
                            t->ply = static_cast<int>(i);
                            left.push_back(*t);
                        }
                    }
                }
            }
            moves.push_back(uci);
            board.makeMove<true>(m);
        }
        // The replies judged, as the game's loop judges them at the engine's next turn.
        for (auto& t : left) {
            if (t.ply + 2 > static_cast<int>(moves.size())) continue;
            const std::vector<std::string> upto(moves.begin(), moves.begin() + t.ply + 2);
            const auto judged = bestLines(engine, start, upto, 1);
            if (judged.empty() || !judged.front().score) continue;
            t.reply_cp   = -huntCp(*judged.front().score);
            t.reply_line = judged.front().pv;
            if (t.reply_line.size() > TACTICS_PLIES) t.reply_line.resize(TACTICS_PLIES);
        }
        const auto outcomes = tacticOutcomes(*game, false, left);
        std::string said;
        for (const auto& o : outcomes)
            said += fmt::format(" {}{}:{}>{}{}", o.tactic.number, o.tactic.ply % 2 ? "b" : "w", o.tactic.move,
                                o.tactic.win, o.found ? "+" : "-");
        MESSAGE(fmt::format("game {}:{}", g, said));
        if (outcomes.size() >= 2)
            out << nlohmann::json(
                       {{"game", g}, {"moves", moves}, {"tactics", left}, {"result", game->result}, {"fen", start}})
                       .dump()
                << "\n";
    }
}
