// The opponent's remarks during a game (#220): each kind from given facts and evaluations (the opening once, the only
// move, a sacrifice that works and one that does not, the tactic found, the thresholds crossed each way with their
// margin, the warning only with hints and never naming a move); one every three of the user's moves, none under 30
// seconds, none in a counted game or while a game is played on Lichess, none after a move leaving a tactic until the
// reply; what real positions give (the opening's name and kind, a sacrifice, a piece left undefended, the facts of a
// mood); the phrasebook; play.json and the kept game; a game against the mock engine where remarks come, and a counted
// one where none does; what they cost a move.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <study/game_tree.hpp>

#include "board_game.hpp"
#include "engine_play.hpp"
#include "engine_remarks.hpp"
#include "i18n.hpp"
#include "mock_engines.hpp"
#include "play_rating.hpp"
#include "test_support.hpp"

using namespace fcg;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;

namespace {

void setVar(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

AnalysisLine line(int cp, std::vector<std::string> pv, int depth = 12) {
    AnalysisLine l;
    l.score = fastchess::Score{fastchess::ScoreType::CP, cp};
    l.pv    = std::move(pv);
    l.depth = depth;
    return l;
}

// A game from the usual start, or from `fen`, by its moves in UCI.
ReplayGame gameOf(const std::vector<std::string>& moves, const std::string& fen = {}) {
    ReplayGame g;
    g.start_fen = fen;
    chess::Board board(fen.empty() ? std::string(chess::constants::STARTPOS) : fen);
    for (const auto& u : moves) {
        ReplayMove m;
        m.move = chess::uci::uciToMove(board, u);
        REQUIRE_MESSAGE(m.move != chess::Move::NO_MOVE, "not a move here: ", u);
        m.san   = chess::uci::moveToSan(board, m.move);
        m.mover = board.sideToMove();
        board.makeMove<true>(m.move);
        g.moves.push_back(m);
    }
    return g;
}

chess::Move moveOf(const chess::Board& board, const std::string& uci) { return chess::uci::uciToMove(board, uci); }

// A moment where remarks may come: asked for, a long clock, the user's `moves` made.
RemarkMoment moment(int moves, bool after_user = false) {
    RemarkMoment m;
    m.on            = true;
    m.after_user    = after_user;
    m.user_moves    = moves;
    m.ply           = 2 * moves;
    m.number        = moves;
    m.user_clock_ms = 600000;
    return m;
}

std::string slotOf(const std::string& id) {
    for (const auto& p : remarkPhrases())
        if (id == p.id) return p.slot;
    return {};
}

const RemarkPhrase* phraseOf(const std::string& id) {
    for (const auto& p : remarkPhrases())
        if (id == p.id) return &p;
    return nullptr;
}

const std::vector<std::string> ITALIAN = {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5",
                                          "c2c3", "g8f6", "d2d3", "d7d6", "e1g1", "e8g8"};

}  // namespace

TEST_CASE("engine remarks: the mood crosses ±1 and ±3 either way, once a crossing, with its margin") {
    i18n::setLanguage(i18n::Language::English);
    // The bands alone.
    CHECK(moodBand(0, std::nullopt) == 0);
    CHECK(moodBand(150, std::nullopt) == 1);
    CHECK(moodBand(-320, std::nullopt) == -2);
    CHECK(moodBand(99, 0) == 0);
    CHECK(moodBand(100, 0) == 1);  // away from level: at once
    CHECK(moodBand(95, 1) == 1);   // back across 100: not yet…
    CHECK(moodBand(71, 1) == 1);
    CHECK(moodBand(69, 1) == 0);  // …only MOOD_MARGIN past it
    CHECK(moodBand(280, 2) == 2);
    CHECK(moodBand(260, 2) == 1);
    CHECK(moodBand(95, 2) == 1);  // from 2, the threshold of 1 holds its margin too
    CHECK(moodBand(60, 2) == 0);
    CHECK(moodBand(-120, 1) == -1);  // across level to the other side: no margin there
    CHECK(moodBand(-80, -1) == -1);
    CHECK(moodBand(-65, -1) == 0);
    CHECK(moodBand(-500, 0) == -2);

    // Its remarks: the first evaluation says nothing, a crossing says one, a score wavering about it none more.
    RemarkState s;
    s.seed           = 3;
    int moves        = 1;
    const auto after = [&](int cp) {
        auto m      = moment(moves);
        m.engine_cp = cp;
        moves += REMARK_GAP;  // the gap aside: the crossings alone
        return remarkFor(m, s);
    };
    CHECK_FALSE(after(20));
    CHECK(s.mood == 0);
    const auto better = after(130);
    REQUIRE(better);
    CHECK(better->kind == RemarkKind::Mood);
    CHECK(slotOf(better->phrases.front()) == "mood.better");
    CHECK_FALSE(after(95));  // wavering about +1
    CHECK_FALSE(after(110));
    const auto even = after(40);
    REQUIRE(even);
    CHECK(slotOf(even->phrases.front()) == "mood.even.you");
    const auto worse = after(-350);
    REQUIRE(worse);
    CHECK(slotOf(worse->phrases.front()) == "mood.worse.far");
    CHECK_FALSE(after(-290));  // within the margin of −3
    const auto recovering = after(-200);
    REQUIRE(recovering);
    CHECK(slotOf(recovering->phrases.front()) == "mood.recovering");
    const auto back = after(-20);
    REQUIRE(back);
    CHECK(slotOf(back->phrases.front()) == "mood.even.me");
    const auto top = after(320);
    REQUIRE(top);
    CHECK(slotOf(top->phrases.front()) == "mood.better.far");
    const auto less = after(150);
    REQUIRE(less);
    CHECK(slotOf(less->phrases.front()) == "mood.less");
    const auto cramped = after(-130);
    REQUIRE(cramped);
    CHECK(slotOf(cramped->phrases.front()) == "mood.worse");

    // Started in a band (a handicap, a position): its first evaluation sets the mood, nothing said.
    RemarkState h;
    auto m      = moment(1);
    m.engine_cp = -400;
    CHECK_FALSE(remarkFor(m, h));
    CHECK(h.mood == -2);
}

TEST_CASE("engine remarks: a mood says a fact of the position on the side it went, the new ones first") {
    i18n::setLanguage(i18n::Language::English);
    RemarkState s;
    s.mood      = 0;
    s.band      = 0;
    auto m      = moment(4);
    m.engine_cp = -150;
    m.facts = {NamedFact{RemarkFact::Outpost, true, "d5", false}, NamedFact{RemarkFact::Outpost, false, "f5", true}};
    const auto r = remarkFor(m, s);
    REQUIRE(r);
    CHECK(r->kind == RemarkKind::Mood);
    // The user's knight: the mood went the user's way.
    REQUIRE(r->phrases.size() == 2);
    CHECK(r->phrases[1] == "fact.outpost.you");
    CHECK(r->text.find("Your knight on f5 bothers me.") == 0);
    CHECK(r->text.find(trf(phraseOf(r->phrases[0])->english, std::string())) != std::string::npos);

    // Real positions: a knight on an outpost appears with the user's last move.
    const auto earlier = chess::Board("r1bq1rk1/pp3ppp/2np1n2/2p1p3/2P1P3/2NP1N2/PP3PPP/R2QKB1R w KQ - 0 9");
    const auto now     = chess::Board("r1bq1rk1/pp3ppp/2np1n2/2pNp3/2P1P3/3P1N2/PP3PPP/R2QKB1R b KQ - 1 9");
    const auto facts   = moodFacts(now, earlier, chess::Color::BLACK);
    const auto outpost = std::find_if(facts.begin(), facts.end(), [](const NamedFact& f) {
        return f.fact == RemarkFact::Outpost && f.square == "d5";
    });
    REQUIRE(outpost != facts.end());
    CHECK_FALSE(outpost->engine);  // White's, the user's
    CHECK(outpost->fresh);
    CHECK(facts.front().fresh);
}

TEST_CASE("engine remarks: the opening once, when the catalogue names it, and what it is like") {
    i18n::setLanguage(i18n::Language::English);
    const auto italian = gameOf(ITALIAN);
    // Not before OPENING_FROM; then once its name holds over two plies (the game out of the catalogue's lines).
    CHECK_FALSE(openingSeen(italian, 4, true));
    std::optional<OpeningSeen> named;
    int at = 0;
    for (int plies = OPENING_FROM; plies <= static_cast<int>(italian.moves.size()) && !named; ++plies) {
        named = openingSeen(italian, plies, true);
        at    = plies;
    }
    REQUIRE(named);
    CHECK(named->eco.rfind("C5", 0) == 0);
    CHECK(openingFamily(named->name) == "Italian Game");
    CHECK(openingFamily("Zukertort Opening: Tennison Gambit") == "Tennison Gambit");
    CHECK(openingFamily("Italian Game: Evans Gambit, Main Line") == "Evans Gambit");
    CHECK(openingFamily("King's Gambit Accepted: Kieseritzky Gambit") == "King's Gambit Accepted");
    CHECK(named->style == OpeningStyle::Quiet);  // e4 and e5 head to head
    MESSAGE("the Italian named at ply ", at, ": ", named->eco, " ", named->name);

    // Open: the Scotch's centre traded; unbalanced: a Sicilian; a gambit, the user White a pawn down.
    const auto scotch = gameOf({"e2e4", "e7e5", "g1f3", "b8c6", "d2d4", "e5d4", "f3d4", "g8f6", "b1c3", "f8b4"});
    const auto s      = openingSeen(scotch, 10, true);
    REQUIRE(s);
    CHECK(s->style == OpeningStyle::Open);
    const auto sicilian = gameOf({"e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "e7e6",
                                  "f1e2", "f8e7", "e1g1", "e8g8", "f2f4", "b8c6", "c1e3", "a7a6", "g1h1", "d8c7"});
    std::optional<OpeningSeen> n;
    for (int plies = OPENING_FROM; plies <= OPENING_BY && !n; ++plies) n = openingSeen(sicilian, plies, false);
    REQUIRE(n);
    CHECK(n->style == OpeningStyle::Unbalanced);
    const auto kings = gameOf({"e2e4", "e7e5", "f2f4", "e5f4", "g1f3", "g7g5", "h2h4", "g5g4"});
    const auto k     = openingSeen(kings, 8, true);
    REQUIRE(k);
    CHECK(k->style == OpeningStyle::Gambit);
    CHECK(k->given > 0);  // the user gave it
    const auto ks = openingSeen(kings, 8, false);
    REQUIRE(ks);
    CHECK(ks->given < 0);  // the engine did

    // From another position, never; not after OPENING_UNTIL.
    const auto other = gameOf(ITALIAN, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    CHECK(openingSeen(other, at, true) == named);  // the usual start written out is the usual start
    const auto handicap = gameOf({"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5"},
                                 "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/R1BQKBNR w KQkq - 0 1");
    CHECK_FALSE(openingSeen(handicap, 6, false));
    CHECK_FALSE(openingSeen(italian, OPENING_UNTIL + 1, true));

    // Said once.
    RemarkState st;
    auto m           = moment(4);
    m.opening        = named;
    const auto first = remarkFor(m, st);
    REQUIRE(first);
    CHECK(first->kind == RemarkKind::Opening);
    CHECK(slotOf(first->phrases.front()) == "opening.quiet");
    CHECK(first->text.find("Italian Game") == 0);
    CHECK(st.opening);
    auto again    = moment(4 + REMARK_GAP);
    again.opening = named;
    CHECK_FALSE(remarkFor(again, st));
}

TEST_CASE("engine remarks: the only move that holds, praised; a recapture or a forced escape, not") {
    i18n::setLanguage(i18n::Language::English);
    const auto italian = gameOf(ITALIAN);
    const auto before  = boardAt(italian, false, 10);  // White to castle
    const auto castle  = moveOf(before, "e1g1");
    // The only move: the next a pawn or more worse.
    std::vector<AnalysisLine> lines = {line(40, {"e1g1", "e8g8"}), line(-80, {"h2h3", "e8g8"})};
    const auto only                 = praiseSeen(before, castle, std::nullopt, lines, nullptr);
    REQUIRE(only);
    CHECK(only->kind == PraiseKind::OnlyMove);
    CHECK(only->san == "O-O");
    // Not when another holds as well, nor when the game is decided, nor at a shallow depth, nor when it is not the
    // best.
    lines[1] = line(0, {"h2h3"});
    CHECK_FALSE(praiseSeen(before, castle, std::nullopt, lines, nullptr));
    CHECK_FALSE(praiseSeen(before, castle, std::nullopt,
                           std::vector<AnalysisLine>{line(600, {"e1g1"}), line(100, {"h2h3"})}, nullptr));
    CHECK_FALSE(praiseSeen(before, castle, std::nullopt,
                           std::vector<AnalysisLine>{line(40, {"e1g1"}, 6), line(-80, {"h2h3"}, 6)}, nullptr));
    CHECK_FALSE(praiseSeen(before, moveOf(before, "h2h3"), std::nullopt,
                           std::vector<AnalysisLine>{line(40, {"e1g1"}), line(-80, {"h2h3"})}, nullptr));
    CHECK_FALSE(praiseSeen(before, castle, std::nullopt, {}, nullptr));  // no analysis engine

    // A recapture on the square just taken on: anyone plays it.
    const auto trade = gameOf({"e2e4", "d7d5", "e4d5", "d8d5", "b1c3", "d5a5", "d2d4", "c7c6", "g1f3", "c8g4"});
    const auto b     = boardAt(trade, false, 3);  // Black, after 2.exd5
    CHECK_FALSE(praiseSeen(b, moveOf(b, "d8d5"), trade.moves[2].move,
                           std::vector<AnalysisLine>{line(0, {"d8d5"}), line(-120, {"g8f6"})}, nullptr));
    // An escape from check with three moves or fewer.
    const chess::Board check("4k3/8/8/8/8/8/3q4/4K3 w - - 0 1");  // the king's moves only: d2 attacked from d2
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, check);
    REQUIRE(legal.size() <= 3);
    const auto escape = chess::uci::moveToUci(legal[0]);
    CHECK_FALSE(praiseSeen(check, legal[0], std::nullopt,
                           std::vector<AnalysisLine>{line(0, {escape}), line(-300, {"e1f1"})}, nullptr));
}

TEST_CASE("engine remarks: a sacrifice that works, praised; one that does not, not") {
    i18n::setLanguage(i18n::Language::English);
    // Bxh7+: the bishop for a pawn, by the exchange values 330 against 100.
    const chess::Board before("r1bq1rk1/pppn1ppp/4p3/3pP3/1b1P4/2NB1N2/PPP2PPP/R1BQK2R w KQ - 0 8");
    const auto bxh7                       = moveOf(before, "d3h7");
    const std::vector<AnalysisLine> works = {line(90, {"d3h7", "g8h7", "f3g5"}), line(70, {"e1g1"})};
    const auto sac                        = praiseSeen(before, bxh7, std::nullopt, works, nullptr);
    REQUIRE(sac);
    CHECK(sac->kind == PraiseKind::Sacrifice);
    CHECK(sac->san == "Bxh7+");
    // Second best but within SACRIFICE_KEEP: it still works.
    const std::vector<AnalysisLine> within = {line(100, {"e1g1"}), line(80, {"d3h7", "g8h7"})};
    CHECK(praiseSeen(before, bxh7, std::nullopt, within, nullptr));
    // It does not work: the evaluation lost.
    const std::vector<AnalysisLine> fails = {line(70, {"e1g1"}), line(-180, {"d3h7", "g8h7"})};
    CHECK_FALSE(praiseSeen(before, bxh7, std::nullopt, fails, nullptr));
    // A quiet move gives nothing: no sacrifice, and not the only move either.
    CHECK_FALSE(praiseSeen(before, moveOf(before, "e1g1"), std::nullopt, within, nullptr));

    // Its remark.
    RemarkState s;
    auto m       = moment(8, true);
    m.praise     = sac;
    const auto r = remarkFor(m, s);
    REQUIRE(r);
    CHECK(r->kind == RemarkKind::Praise);
    CHECK(r->text.find("Bxh7+") != std::string::npos);
}

TEST_CASE("engine remarks: the tactic the engine left, praised once found, after the reply only") {
    i18n::setLanguage(i18n::Language::English);
    // The engine's move leaves 11…c4 (the mockup of #216): the user's reply c5c4 wins the bishop.
    const auto game = gameOf({"e2e4", "e7e6", "d2d4", "d7d5", "b1c3", "g8f6", "e4e5", "f6d7", "f2f4", "c7c5"});
    TacticLeft left;
    left.ply                              = 8;  // White's 5.f4
    left.win                              = "c5c4";
    left.line                             = {"c5c4"};
    const std::vector<TacticLeft> tactics = {left};
    RemarkGame rg;
    rg.on         = true;
    rg.user_white = false;
    rg.hints      = true;
    rg.from_start = true;
    // After the engine's move leaving it: nothing, its evaluation not read either.
    RemarkState s;
    std::vector<std::optional<int>> cps(game.moves.size());
    cps[8]       = -500;  // what a check's score would say: never read
    const auto m = remarkMoment(rg, game, 8, cps, {}, tactics, 600000);
    CHECK(m.tactic_pending);
    CHECK_FALSE(remarkFor(m, s));
    CHECK_FALSE(s.band);
    // The reply found: praised, without an analysis engine.
    const auto reply =
        remarkMoment(rg, game, 9, cps, {}, std::vector<TacticLeft>{TacticLeft{8, 5, "f2f4", "c7c5"}}, 600000);
    REQUIRE(reply.praise);
    CHECK(reply.praise->kind == PraiseKind::Found);
    const auto r = remarkFor(reply, s);
    REQUIRE(r);
    CHECK(r->kind == RemarkKind::Praise);
    CHECK(slotOf(r->phrases.front()).rfind("praise", 0) == 0);
    // Another reply: no praise.
    const auto missed =
        remarkMoment(rg, game, 9, cps, {}, std::vector<TacticLeft>{TacticLeft{8, 5, "f2f4", "b8c6"}}, 600000);
    CHECK_FALSE(missed.praise);
}

TEST_CASE("engine remarks: the warning names the piece, never a move, and only when hints are allowed") {
    i18n::setLanguage(i18n::Language::English);
    // A knight left with no defender: its rook's file blocked by the engine's knight, its bishop on it.
    {
        const chess::Board before("3b2k1/8/8/Nn6/8/8/8/R5K1 b - - 0 1");
        const auto w = warningSeen(before, moveOf(before, "b5a3"));
        REQUIRE(w);
        CHECK_FALSE(w->mate);
        CHECK(w->piece == chess::PieceType::KNIGHT);
        CHECK(w->square == "a5");
        CHECK_FALSE(w->defended);
        CHECK(w->was_defended);
        RemarkState s;
        auto m       = moment(10);
        m.hints      = true;
        m.warning    = w;
        const auto r = remarkFor(m, s);
        REQUIRE(r);
        CHECK(r->kind == RemarkKind::Warning);
        CHECK(r->text == "Careful, your knight on a5 is no longer defended.");
        // No move in it: neither the user's (a5 to anywhere) nor a piece letter before a square.
        CHECK_FALSE(std::regex_search(r->text, std::regex("[KQRBN][a-h]?x?[a-h][1-8]|[a-h][1-8][a-h][1-8]")));
        // Without hints: no warning.
        RemarkState t;
        m.hints = false;
        CHECK_FALSE(remarkFor(m, t));
    }
    // Attacked by a pawn, still defended; undefended from the start.
    {
        const chess::Board before("rnbqkbnr/pppp1ppp/8/4p3/8/5N2/PPPPPPPP/RNBQKB1R b KQkq - 1 2");
        const auto w = warningSeen(before, moveOf(before, "e5e4"));
        REQUIRE(w);
        CHECK(w->square == "f3");
        CHECK(w->defended);
        // A fork of two knights: the one nothing defends first.
        const chess::Board fork("6k1/5ppp/8/3p4/8/2N1N3/5PPP/6K1 b - - 0 1");
        const auto f = warningSeen(fork, moveOf(fork, "d5d4"));
        REQUIRE(f);
        CHECK(f->square == "c3");
        CHECK_FALSE(f->defended);
        const chess::Board alone("4k3/3p4/8/4N3/8/8/8/4K3 b - - 0 1");
        const auto a = warningSeen(alone, moveOf(alone, "d7d6"));
        REQUIRE(a);
        CHECK_FALSE(a->defended);
        CHECK_FALSE(a->was_defended);
    }
    // A mate threatened on the back rank; none after a capture (the user takes back) or a check.
    {
        const chess::Board before("r5k1/5ppp/8/8/8/8/5PPP/6K1 b - - 0 1");
        const auto w = warningSeen(before, moveOf(before, "a8e8"));
        REQUIRE(w);
        CHECK(w->mate);
        const chess::Board takes("rnbqkb1r/pppp1ppp/5n2/4p3/4P3/3B4/PPPP1PPP/RNBQK1NR b KQkq - 3 3");
        CHECK_FALSE(warningSeen(takes, moveOf(takes, "f6e4")));
        const chess::Board checks("r5k1/5ppp/8/8/8/8/5PPP/6K1 b - - 0 1");
        CHECK_FALSE(warningSeen(checks, moveOf(checks, "a8a1")));
    }
    // Every warning sentence: a square at most, never a move.
    for (const auto& p : remarkPhrases()) {
        if (std::string(p.slot).rfind("warning", 0) != 0) continue;
        const auto text = trf(p.english, std::string("f3"));
        CHECK_FALSE(std::regex_search(text, std::regex("[KQRBN][a-h]?x?[a-h][1-8]|[a-h][1-8][a-h][1-8]")));
    }
}

TEST_CASE("engine remarks: one every three of the user's moves, none under 30 seconds, none counted or online") {
    i18n::setLanguage(i18n::Language::English);
    const auto praise = PraiseSeen{PraiseKind::OnlyMove, "Nf3", std::nullopt};
    RemarkState s;
    const auto at = [&](int moves, int64_t clock = 600000) {
        auto m          = moment(moves, true);
        m.praise        = praise;
        m.user_clock_ms = clock;
        return remarkFor(m, s);
    };
    REQUIRE(at(5));
    CHECK_FALSE(at(6));
    CHECK_FALSE(at(7));
    CHECK(at(8));
    // Under 30 seconds on the user's clock; without a clock, the clock says nothing.
    CHECK_FALSE(at(11, REMARK_LEAST_MS - 1));
    CHECK(at(11, REMARK_LEAST_MS));
    {
        auto m          = moment(14, true);
        m.praise        = praise;
        m.user_clock_ms = std::nullopt;
        CHECK(remarkFor(m, s));
    }
    // A counted game, a game on Lichess going on, the remarks not asked for: none, the mood not followed either.
    for (const int which : {0, 1, 2}) {
        RemarkState t;
        auto m      = moment(3);
        m.engine_cp = 0;
        m.counted   = which == 0;
        m.online    = which == 1;
        m.on        = which != 2;
        CHECK_FALSE(remarkFor(m, t));
        m.engine_cp = 400;
        m.user_moves += REMARK_GAP;
        CHECK_FALSE(remarkFor(m, t));
        CHECK_FALSE(t.band);
    }
    // Shown under the name for REMARK_SHOWN of the user's moves.
    REQUIRE_FALSE(s.said.empty());
    const int last = s.said.back().user_moves;
    CHECK(shownRemark(s, last) == &s.said.back());
    CHECK(shownRemark(s, last + REMARK_SHOWN - 1));
    CHECK_FALSE(shownRemark(s, last + REMARK_SHOWN));
}

TEST_CASE("engine remarks: the phrasebook, variants of each kind, none twice in a game, every one through TR") {
    i18n::setLanguage(i18n::Language::English);
    std::map<std::string, int> slots;
    std::set<std::string> ids;
    for (const auto& p : remarkPhrases()) {
        CHECK(ids.insert(p.id).second);
        ++slots[p.slot];
        CHECK(std::string(p.id).rfind(p.slot, 0) == 0);
        // Never a program's name.
        CHECK(std::string(p.english).find("Stockfish") == std::string::npos);
    }
    for (const char* slot : {"opening.neutral",         "opening.quiet",         "opening.open",
                             "opening.unbalanced",      "opening.flank",         "opening.gambit",
                             "opening.gambit.you",      "opening.gambit.me",     "praise.only",
                             "praise.sacrifice",        "praise.found",          "mood.worse",
                             "mood.worse.far",          "mood.better",           "mood.better.far",
                             "mood.recovering",         "mood.even.me",          "mood.less",
                             "mood.even.you",           "warning.mate",          "warning.knight.attacked",
                             "warning.bishop.attacked", "warning.rook.attacked", "warning.queen.attacked"})
        CHECK_MESSAGE(slots[slot] >= 2, slot);
    // The slots the rule may ask for, each with a sentence.
    for (const char* piece : {"knight", "bishop", "rook", "queen"})
        for (const char* kind : {"lost", "alone", "attacked"})
            CHECK(slots[fmt::format("warning.{}.{}", piece, kind)] > 0);
    for (const char* fact : {"outpost", "seventh", "passed", "attack", "exposed", "active"})
        for (const char* whose : {"you", "me"}) CHECK(slots[fmt::format("fact.{}.{}", fact, whose)] > 0);
    for (const char* fact : {"fork", "pin", "material", "mate", "trapped"})
        CHECK(slots[fmt::format("praise.{}", fact)] > 0);

    // The only move praised again and again: each sentence once, then none.
    RemarkState s;
    s.seed = 12345;
    std::set<std::string> texts;
    int said = 0;
    for (int moves = 1; moves < 60; moves += REMARK_GAP) {
        auto m       = moment(moves, true);
        m.praise     = PraiseSeen{PraiseKind::OnlyMove, "Nf3", std::nullopt};
        const auto r = remarkFor(m, s);
        if (!r) break;
        ++said;
        CHECK(texts.insert(r->text).second);
        // Its text: its English through the translation.
        const auto* p = phraseOf(r->phrases.front());
        REQUIRE(p);
        CHECK(r->text == trf(p->english, std::string("Nf3")));
        CHECK(std::string(i18n::tr(p->english)) == p->english);  // no translation yet, nor a different message
    }
    CHECK(said == slots["praise.only"]);
    // The kinds' names on the game's card.
    for (const auto kind : {RemarkKind::Opening, RemarkKind::Praise, RemarkKind::Mood, RemarkKind::Warning})
        CHECK(std::string(remarkKindName(kind)).size() > 3);
}

TEST_CASE("engine remarks: the engine's evaluation, its search's score or Maia's win, draw and loss") {
    CHECK(remarkCp(fastchess::Score{fastchess::ScoreType::CP, 135}, std::nullopt) == 135);
    CHECK(*remarkCp(fastchess::Score{fastchess::ScoreType::MATE, 3}, std::nullopt) > MOOD_FAR);
    CHECK(*remarkCp(fastchess::Score{fastchess::ScoreType::MATE, -2}, std::nullopt) < -MOOD_FAR);
    CHECK(remarkCp(std::nullopt, std::array<int64_t, 3>{300, 400, 300}) == 0);
    const auto ahead = remarkCp(std::nullopt, std::array<int64_t, 3>{600, 300, 100});  // 75 %: about +300
    REQUIRE(ahead);
    CHECK(*ahead > 250);
    CHECK(*ahead < 350);
    CHECK(*remarkCp(std::nullopt, std::array<int64_t, 3>{0, 0, 1000}) < -MOOD_FAR);
    CHECK_FALSE(remarkCp(std::nullopt, std::nullopt));
}

TEST_CASE(
    "engine remarks: play.json keeps the setting, the kept game its remarks; files written before read the same") {
    const ScratchDir dir("fcg-engine-remarks-files");
    {
        std::ofstream out(dir / "play.json");
        out << R"({"engine":"Gaia","elo":1600,"hints":true})";
    }
    auto s = readPlaySettings(dir);
    CHECK_FALSE(s.remarks);  // off by default
    CHECK(s.elo == 1600);
    s.remarks = true;
    REQUIRE(writePlaySettings(dir, s));
    CHECK(readPlaySettings(dir).remarks);

    // Counted: the remarks locked with the other aids.
    KeptGame k;
    k.settings       = s;
    k.settings.count = true;
    k.settings.clock = {900, 10};
    k.strength       = {1500, 0};
    k.start_fen      = std::string(chess::constants::STARTPOS);
    k.clocks         = playClocks(k.settings, true);
    REQUIRE(countGame(k, true) == NotCounted::None);
    CHECK_FALSE(k.settings.remarks);
    CHECK_FALSE(aidLocked(k, PlayAid::Remarks).empty());
    CHECK(countText(NotCounted::Unchecked, PlayWay::Engine, 1500, "Gaia", true).find("remarks") != std::string::npos);
    CHECK(countText(NotCounted::Unchecked, PlayWay::Engine, 1500, "Gaia") ==
          countText(NotCounted::None, PlayWay::Engine, 1500, "Gaia"));

    // The kept game: its remarks, mood and seed back as they were.
    KeptGame kept;
    kept.settings.remarks = true;
    kept.engine           = "Gaia";
    kept.start_fen        = std::string(chess::constants::STARTPOS);
    kept.moves            = {"e2e4", "e7e5"};
    kept.times            = {1000, 1000};
    kept.clocks_before    = {{900000, 900000}, {900000, 900000}};
    kept.remarks.seed     = 42;
    kept.remarks.band     = 1;
    kept.remarks.mood     = 0;
    kept.remarks.opening  = true;
    Remark r;
    r.kind       = RemarkKind::Opening;
    r.ply        = 8;
    r.number     = 4;
    r.black      = true;
    r.user_moves = 4;
    r.phrases    = {"opening.quiet.1"};
    r.text       = "Italian Game: a quiet game. We are going to manoeuvre.";
    kept.remarks.said.push_back(r);
    REQUIRE(writeKeptGame(dir, kept));
    const auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->remarks == kept.remarks);
    CHECK(read->settings.remarks);
    // A file written before: no remarks.
    auto j = nlohmann::json::parse(test::readFile(dir / "current.json"));
    j.erase("remarks");
    j["settings"].erase("remarks");
    {
        std::ofstream out(dir / "current.json");
        out << j.dump();
    }
    const auto old = readKeptGame(dir);
    REQUIRE(old);
    CHECK(old->remarks == RemarkState{});
    CHECK_FALSE(old->settings.remarks);
}

TEST_CASE("engine remarks: a game against the mock engine says its mood; a counted one says nothing") {
    i18n::setLanguage(i18n::Language::English);
    // Its moves score 0, then 150 from its second on: its mood crosses +1 at its second move.
    setVar("FCG_MOCK_GAME_CP", "0,150");
    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = GameClock{900, 10};
    setup.second_clock = GameClock{900, 10};
    setup.fen          = std::string(chess::constants::STARTPOS);
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    EngineEntry bravo;
    bravo.name     = "Bravo";
    bravo.cmd      = fcg::test::randomMover();
    bravo.protocol = "uci";

    const auto play = [&](bool counted) {
        BoardMatch match;
        std::string error;
        REQUIRE(match.start(you, bravo, setup, {}, error));
        BoardMatch::State state;
        uint64_t version = 0;
        RemarkGame rg;
        rg.on         = true;
        rg.counted    = counted;
        rg.user_white = true;
        rg.from_start = true;
        RemarkState remarks;
        remarks.seed = 7;
        int read     = 0;
        for (int moves = 0; moves < 5; ++moves) {
            REQUIRE(fcg::test::waitUntil(
                [&] {
                    match.state(state, version);
                    return state.thinking == chess::Color::WHITE &&
                           static_cast<int>(state.current.moves.size()) == 2 * moves;
                },
                30s));
            for (; read < static_cast<int>(state.current.moves.size()); ++read)
                (void)remarkFor(remarkMoment(rg, state.current, read, state.engine_cp, {}, state.tactics,
                                             state.clockNow(0, std::chrono::steady_clock::now())),
                                remarks);
            // The user's move: the first legal one, a quiet one when there is.
            const auto board = boardAt(state.current, false, 2 * moves);
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            REQUIRE_FALSE(legal.empty());
            auto chosen = legal[0];
            for (const auto m : legal)
                if (!board.isCapture(m)) {
                    chosen = m;
                    break;
                }
            match.play(chess::uci::moveToUci(chosen));
        }
        // The engine's evaluations, by ply, kept apart from the game's moves, which hide them.
        REQUIRE(state.engine_cp.size() >= 4);
        CHECK_FALSE(state.engine_cp[0]);
        CHECK(state.engine_cp[1] == 0);
        CHECK(state.engine_cp[3] == 150);
        CHECK_FALSE(state.current.moves[3].score);
        match.stop();
        REQUIRE(fcg::test::waitUntil(
            [&] {
                match.state(state, version);
                return !state.running;
            },
            30s));
        match.reap();
        return remarks;
    };

    const auto said = play(false);
    REQUIRE_FALSE(said.said.empty());
    const auto mood =
        std::find_if(said.said.begin(), said.said.end(), [](const Remark& r) { return r.kind == RemarkKind::Mood; });
    REQUIRE(mood != said.said.end());
    CHECK(mood->ply == 4);  // after its second move
    CHECK(slotOf(mood->phrases.front()) == "mood.better");
    const auto counted = play(true);
    CHECK(counted.said.empty());
    CHECK_FALSE(counted.band);
    setVar("FCG_MOCK_GAME_CP", nullptr);
}

TEST_CASE("engine remarks: what a move costs, the facts read on a real game's positions") {
    i18n::setLanguage(i18n::Language::English);
    // A game of our own, its moves given evaluations that cross the thresholds; every move read as the game would.
    const std::vector<std::string> moves = {
        "e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "c2c3", "g8f6", "d2d3", "d7d6", "e1g1", "e8g8", "b1d2",
        "a7a6", "c4b3", "c5a7", "h2h3", "h7h6", "f1e1", "f8e8", "d2f1", "c8e6", "b3c2", "d6d5", "e4d5", "e6d5",
        "f1g3", "d8d7", "d3d4", "e5d4", "e1e8", "a8e8", "c3d4", "c6d4", "f3d4", "a7d4", "d1d4", "d7d6"};
    const auto game = gameOf(moves);
    RemarkGame rg;
    rg.on         = true;
    rg.user_white = true;
    rg.hints      = true;
    rg.from_start = true;
    std::vector<std::optional<int>> cps(game.moves.size());
    for (std::size_t i = 1; i < cps.size(); i += 2) cps[i] = static_cast<int>((i * 37) % 700) - 350;
    RemarkState s;
    // The catalogue of openings is read once in the program's life, at its first name: apart.
    {
        const auto start = std::chrono::steady_clock::now();
        (void)openingSeen(game, 12, true);
        MESSAGE(
            fmt::format("the catalogue read once: {:.1f} ms",
                        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count()));
    }
    double total = 0, most = 0;
    for (int i = 0; i < static_cast<int>(game.moves.size()); ++i) {
        const auto start = std::chrono::steady_clock::now();
        (void)remarkFor(remarkMoment(rg, game, i, cps, {}, {}, 600000), s);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        total += ms;
        most = std::max(most, ms);
    }
    MESSAGE(fmt::format("{} moves: {:.3f} ms a move on average, {:.3f} ms at most; {} remarks", game.moves.size(),
                        total / static_cast<double>(game.moves.size()), most, s.said.size()));
    CHECK_FALSE(s.said.empty());
    for (const auto& r : s.said)
        MESSAGE(fmt::format("{}{} {}: {}", r.number, r.black ? "…" : ".", remarkKindName(r.kind), r.text));
}
