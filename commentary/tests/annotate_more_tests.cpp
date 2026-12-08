// The annotation that praises and explains (#204) and its settings (#205): the marks held to the analysis's figures,
// the tempting moves refuted, the threats, the praise, the highlights, up to a move.

#include <doctest/doctest.hpp>

#include <initializer_list>
#include <string_view>

#include <commentary/annotate.hpp>
#include <study/pgn_reader.hpp>

#include "helpers.hpp"

using namespace fcg;
using namespace fcg::commentary;

namespace {

MainLine game(std::initializer_list<std::string_view> ucis) {
    const auto start = Position::initial();
    return MainLine(start, test::moves(start, ucis));
}

std::vector<Move> at(const MainLine& g, std::size_t ply, std::initializer_list<std::string_view> ucis) {
    return test::moves(g.positions()[ply], ucis);
}

PositionAnalysis analysis(std::vector<Move> moves, int32_t cp) {
    return PositionAnalysis{
        {EngineLine{std::move(moves), Score::cp(cp), std::nullopt, 18}}, std::nullopt, std::nullopt};
}

GameTree tree(std::string_view pgn) {
    auto read = study::readPgnGame(pgn);
    REQUIRE(read.tree);
    return *read.tree;
}

MoveReport played(std::size_t ply, double before, double after, bool best) {
    MoveReport m;
    m.ply         = ply;
    m.mover       = ply % 2 == 1 ? Color::White : Color::Black;
    m.win_before  = before;
    m.win_after   = after;
    m.played_best = best;
    return m;
}

// An engine that answers one question: the line of a move it is asked about, and its score.
class OneAnswer final : public Oracle {
   public:
    OneAnswer(std::string move, std::vector<Move> line, Score score)
        : move_(std::move(move)), line_(std::move(line)), score_(score) {}
    std::optional<Searched> search(const Position&, std::span<const Move> only) const override {
        ++asked;
        if (only.size() != 1 || uci(only[0]) != move_) return Searched{{only[0]}, Score::cp(0), 18};
        return Searched{line_, score_, 18};
    }
    mutable int asked = 0;

   private:
    std::string move_;
    std::vector<Move> line_;
    Score score_;
};

}  // namespace

TEST_CASE("annotate more: the only winning move !!, a move hard to find !, a risky try !?") {
    // 1.e4 e5 2.Nf3 Nc6 3.Bb5 a6
    const auto g = game({"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6"});
    Analyses a(g.positions().size());
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = analysis({}, 30);
    a[0]        = analysis(at(g, 0, {"e2e4"}), 30);
    a[2]        = analysis(at(g, 2, {"g1f3"}), 30);
    a[2]->early = at(g, 2, {"d2d4"})[0];  // the first pass preferred 2.d4
    a[4]        = analysis(at(g, 4, {"f1c4"}), 30);

    GameReport report;
    report.complete = true;
    auto e4         = played(1, 52, 90, true);  // the only move that wins
    e4.only_move    = true;
    e4.only_gap     = 40;
    auto nf3        = played(3, 55, 55, true);  // found though the first pass looked elsewhere, 12 points ahead
    nf3.only_gap    = 12;
    auto bb5        = played(5, 55, 53, false);  // not the best, a check? no: a pin; …a6 then loses
    auto a6         = played(6, 47, 30, false);
    a6.judgment     = Judgment::Mistake;
    report.moves    = {e4, played(2, 50, 50, true), nf3, played(4, 45, 45, true), bb5, a6};

    auto t = tree("1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 *");
    AnnotateOptions o;
    o.refutations = false;
    o.highlights.fill(false);
    annotate(t, g, report, a, o);
    CHECK(t.main.moves[0].notes.nags == std::vector<uint8_t>{3});
    CHECK(t.main.moves[0].notes.after == "The only winning move.");
    CHECK(t.main.moves[2].notes.nags == std::vector<uint8_t>{1});
    CHECK(t.main.moves[2].notes.after == "The first pass preferred 2.d4.");
    // 3.Bb5 is neither a sacrifice nor a check: no !? though …a6 lost.
    CHECK(t.main.moves[4].notes.nags.empty());
    CHECK(t.main.moves[5].notes.nags == std::vector<uint8_t>{2});

    // Without the marks, the only move keeps its □.
    auto plain = tree("1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 *");
    o.marks    = false;
    annotate(plain, g, report, a, o);
    CHECK(plain.main.moves[0].notes.nags == std::vector<uint8_t>{NAG_ONLY_MOVE});
    CHECK(plain.main.moves[2].notes.nags.empty());
}

TEST_CASE("annotate more: the tempting move rightly avoided, refuted at a key moment") {
    // 1.e4 e5 2.Nf3 d6 3.Bc4 Bg4: 4.Bxf7+? Kxf7 5.Ng5+ Qxg5 is tempting; 4.h3 was played.
    const auto g = game({"e2e4", "e7e5", "g1f3", "d7d6", "f1c4", "c8g4", "h2h3"});
    Analyses a(g.positions().size());
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = analysis({}, 30);
    a[6] = analysis(at(g, 6, {"h2h3"}), 40);
    GameReport report;
    report.complete = true;
    auto h3         = played(7, 56, 56, true);
    h3.key          = true;
    report.moves    = {h3};
    const OneAnswer oracle("c4f7", at(g, 6, {"c4f7", "e8f7", "f3g5", "d8g5"}), Score::cp(-250));

    auto t = tree("1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. h3 *");
    AnnotateOptions o;
    o.oracle = &oracle;
    o.highlights.fill(false);
    const auto added = annotate(t, g, report, a, o);
    REQUIRE(added.size() == 1);
    const auto& v = t.variations[static_cast<std::size_t>(added[0])];
    CHECK(v.from == 6);
    REQUIRE(v.moves.size() == 4);
    CHECK(v.moves[0].san == "Bxf7+");
    CHECK(v.moves[0].notes.before == "Not");
    CHECK(v.moves[0].notes.nags == std::vector<uint8_t>{2});
    CHECK(v.moves[3].notes.eval_tag);  // its evaluation at the end
    CHECK(oracle.asked >= 1);
    CHECK(oracle.asked <= 3);

    // Not a key moment: nothing asked.
    const OneAnswer quiet("c4f7", at(g, 6, {"c4f7"}), Score::cp(-250));
    report.moves[0].key = false;
    auto t2             = tree("1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. h3 *");
    o.oracle            = &quiet;
    CHECK(annotate(t2, g, report, a, o).empty());
    CHECK(quiet.asked == 0);
}

TEST_CASE("annotate more: a new threat, the mate threat highlighted, praise at the head, up to a move") {
    // 1.e4 e5 2.Bc4 Nc6 3.Qh5: threatening 4.Qxf7#.
    const auto g = game({"e2e4", "e7e5", "f1c4", "b8c6", "d1h5", "g8f6"});
    Analyses a(g.positions().size());
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = analysis({}, 30);
    GameReport report;
    report.complete       = true;
    report.white.accuracy = 96.4;
    report.black.accuracy = 95.0;
    report.black.mistakes = 1;
    for (std::size_t ply = 1; ply <= 6; ++ply) report.moves.push_back(played(ply, 50, 50, true));

    auto t = tree("1. e4 e5 2. Bc4 Nc6 3. Qh5 Nf6 *");
    AnnotateOptions o;
    annotate(t, g, report, a, o);
    CHECK(t.main.moves[4].notes.after == "threatening 4.Qxf7# [mate threat]");
    CHECK(t.main.pre_comment == "White: 96 % accuracy, without a mistake.");
    CHECK(t.main.moves[0].score);

    // Up to the first move: nothing after it; again: the head said once.
    auto t2 = tree("1. e4 e5 2. Bc4 Nc6 3. Qh5 Nf6 *");
    o.up_to = 1;
    annotate(t2, g, report, a, o);
    annotate(t2, g, report, a, o);
    CHECK(t2.main.moves[0].score);
    CHECK_FALSE(t2.main.moves[1].score);
    CHECK(t2.main.moves[4].notes.after.empty());
    CHECK(t2.main.pre_comment == "White: 96 % accuracy, without a mistake.");

    // Without the evaluations, the threats, the praise.
    auto t3         = tree("1. e4 e5 2. Bc4 Nc6 3. Qh5 Nf6 *");
    o.up_to         = 0;
    o.evals         = false;
    o.threats       = false;
    o.praise        = false;
    o.highlights[4] = false;
    annotate(t3, g, report, a, o);
    CHECK_FALSE(t3.main.moves[0].score);
    CHECK(t3.main.moves[4].notes.after.empty());
    CHECK(t3.main.pre_comment.empty());
}

TEST_CASE("annotate more: a plain comment stays plain, a comment with languages gets the words' language (#190)") {
    const auto g = game({"e2e4", "e7e5", "f1c4", "b8c6", "d1h5", "g8f6"});
    Analyses a(g.positions().size());
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = analysis({}, 30);
    GameReport report;
    report.complete       = true;
    report.white.accuracy = 96.4;
    report.black.accuracy = 95.0;
    report.black.mistakes = 1;
    for (std::size_t ply = 1; ply <= 6; ++ply) report.moves.push_back(played(ply, 50, 50, true));
    AnnotateOptions o;
    o.words.language = "fr";
    // A plain game, a plain comment on 3.Qh5: the words join them, untagged, as before.
    auto plain = tree("{Ours.} 1. e4 e5 2. Bc4 Nc6 3. Qh5 {Early.} Nf6 *");
    annotate(plain, g, report, a, o);
    CHECK(plain.main.moves[4].notes.after == "Early. threatening 4.Qxf7# [mate threat]");
    CHECK(plain.main.moves[4].notes.after_langs.empty());
    CHECK(plain.main.pre_comment == "White: 96 % accuracy, without a mistake. Ours.");
    CHECK(plain.main.pre_langs.empty());
    // Comments with languages marked: the words in their language, the other languages as they were.
    auto marked = tree(
        "{[%lang en] Ours.} {[%lang fr] A nous.} 1. e4 e5 2. Bc4 Nc6 3. Qh5 {[%lang en] Early.} "
        "{[%lang fr] Tot.} Nf6 *");
    annotate(marked, g, report, a, o);
    const auto& qh5 = marked.main.moves[4].notes;
    CHECK(qh5.after.empty());
    CHECK(qh5.after_langs == LangTexts{{"en", "Early."}, {"fr", "Tot. threatening 4.Qxf7# [mate threat]"}});
    CHECK(marked.main.pre_comment.empty());
    CHECK(marked.main.pre_langs ==
          LangTexts{{"en", "Ours."}, {"fr", "White: 96 % accuracy, without a mistake. A nous."}});
    // Again: said once.
    const auto once = marked;
    annotate(marked, g, report, a, o);
    CHECK(marked.main.moves[4].notes == once.main.moves[4].notes);
    CHECK(marked.main.pre_langs == once.main.pre_langs);
}
