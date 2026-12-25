// The motifs added since the prototype (#206): interference, x-ray, desperado, a pawn shield torn open, the classic
// bishop sacrifice, the ladder mate and the mate by double check, rooks doubled, a piece brought to the centre. The
// positions with a line are Lichess puzzles (CC0), from the position after the opponent's move.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <string>
#include <vector>

#include <commentary/brief.hpp>
#include <commentary/facts.hpp>
#include <commentary/line.hpp>
#include <commentary/phrases.hpp>
#include <commentary/tactics.hpp>
#include <commentary/text.hpp>

using namespace fcg::commentary;

namespace {

Position at(const std::string& fen) {
    const auto pos = Position::fromFen(fen);
    REQUIRE_MESSAGE(pos, fen);
    return *pos;
}

std::vector<Fact> along(const std::string& fen, const std::vector<std::string>& ucis) {
    const auto start = at(fen);
    auto pos         = start;
    std::vector<Move> line;
    for (const auto& u : ucis) {
        const auto mv = pos.parseUci(u);
        REQUIRE_MESSAGE(mv, u);
        line.push_back(*mv);
        pos.playUnchecked(*mv);
    }
    return lineFacts(start, line);
}

template <typename T>
const T* find(const std::vector<Fact>& facts) {
    for (const auto& f : facts)
        if (const auto* found = std::get_if<T>(&f)) return found;
    return nullptr;
}

std::string said(const Fact& f, Lang lang) { return brief_detail::factSentence(f, lang).value_or("(nothing)"); }

}  // namespace

TEST_CASE("motifs: interference, a line shut between a defender and what it guards") {
    // 1.Be4+ checks from between the queen on e3 and the bishop on e6: 2.Rxe6 wins it.
    const auto won = along("5r2/6pk/R3bn1p/8/1P6/P2PqB2/1B2P2P/6RK w - - 1 31", {"f3e4", "h7h8", "a6e6"});
    const auto* w  = find<fact::Interference>(won);
    REQUIRE(w);
    CHECK(w->blocker == Placed{Color::White, Role::Bishop, Square::E4});
    CHECK(w->defender == Placed{Color::Black, Role::Queen, Square::E3});
    CHECK(w->guarded == Placed{Color::Black, Role::Bishop, Square::E6});
    CHECK(said(*w, Lang::Fr) ==
          "interférence : le fou blanc en e4 coupe la dame noire en e3 de la défense du fou noir en e6");

    // 2…Nf1+ covers d1 from the rook on h1, where the other rook mates.
    const auto mate =
        along("1k1r4/p3p2p/1p2B1pb/8/8/1n5P/PPP5/RK5R b - - 8 33", {"b3d2", "b1c1", "d2f1", "c1b1", "d8d1"});
    const auto* f = find<fact::Interference>(mate);
    REQUIRE(f);
    CHECK(f->blocker == Placed{Color::Black, Role::Knight, Square::F1});
    CHECK(f->defender == Placed{Color::White, Role::Rook, Square::H1});
    CHECK(f->guarded.square == Square::D1);
    CHECK(said(*f, Lang::En) ==
          "interference: the black knight on f1 shuts the white rook on h1 off from the d1 square");
    CHECK(said(*f, Lang::Fr) == "interférence : le cavalier noir en f1 coupe la tour blanche en h1 de la case d1");
}

TEST_CASE("motifs: an x-ray, a square taken on through the enemy piece that took there") {
    // 1…Re1+ 2.Rxe1 Rxe1#: the rook on a1 bears on e1 through the rook on c1.
    const auto facts = along("6k1/2Q2qp1/7p/1p2B3/4pP2/8/4rPPP/r1R3K1 b - - 2 32", {"e2e1", "c1e1", "a1e1"});
    const auto* f    = find<fact::XRay>(facts);
    REQUIRE(f);
    CHECK(f->attacker == Placed{Color::Black, Role::Rook, Square::A1});
    CHECK(f->through == Placed{Color::White, Role::Rook, Square::C1});
    CHECK(f->square == Square::E1);
    CHECK(beneficiary(*f) == Color::Black);
    // A plain trade on a square, the rook behind its own rook: no enemy piece is seen through.
    const auto trade = along("3r2k1/3r4/8/8/8/8/3R4/3R2K1 w - - 0 1", {"d2d7", "d8d7", "d1d7"});
    CHECK_FALSE(find<fact::XRay>(trade));
}

TEST_CASE("motifs: a desperado, a piece lost anyway that takes what it can") {
    // 1.Bxg7: the bishop on h6, lost anyway, takes a pawn first.
    const auto line =
        along("5rk1/3b1pp1/3p1bQB/3B1P2/2p1P3/2q3PP/5RK1/8 w - - 0 31", {"h6g7", "f6g7", "f5f6", "c3f6", "f2f6"});
    const auto* f = find<fact::Desperado>(line);
    REQUIRE(f);
    CHECK(f->piece == Placed{Color::White, Role::Bishop, Square::H6});
    CHECK(f->taken == Placed{Color::Black, Role::Pawn, Square::G7});
    CHECK(said(*f, Lang::Fr) == "desperado : le fou blanc en h6, perdu de toute façon, prend le pion noir en g7");
    // Queens traded: nobody sells anything.
    const auto trade = along("3qk3/8/8/8/8/8/8/3QK3 w - - 0 1", {"d1d8", "e8d8"});
    CHECK_FALSE(find<fact::Desperado>(trade));
}

TEST_CASE("motifs: the pawn shield torn open, and the classic bishop sacrifice") {
    // 1.Rxh7+ Kxh7 2.Qh5#.
    const auto torn = along("r4r1k/pppbq1pp/1b3p2/3Bp2R/3P4/2P3P1/PP3P1P/R1BQ2K1 w - - 1 17", {"h5h7", "h8h7", "d1h5"});
    const auto* f   = find<fact::TearsShield>(torn);
    REQUIRE(f);
    CHECK(f->piece == Placed{Color::White, Role::Rook, Square::H7});
    CHECK(f->king == Placed{Color::Black, Role::King, Square::H8});
    CHECK_FALSE(find<fact::GreekGift>(torn));
    // The rook takes back: it is drawn away from the back rank, the king's shelter is not the point.
    const auto drawn =
        along("4rr1k/pQ4pp/3p1q2/8/8/2P5/PP3PPP/RN3RK1 b - - 0 16", {"f6f2", "f1f2", "e8e1", "f2f1", "e1f1"});
    CHECK_FALSE(find<fact::TearsShield>(drawn));

    // 1.Bxh7+ Kxh7 2.Ng5+ Qxg5 3.Bxg5.
    const auto gift =
        along("rn1q1rk1/5ppp/b1pbp3/p7/2pPB3/5N2/PP3PPP/R1BQR1K1 w - - 1 13", {"e4h7", "g8h7", "f3g5", "d8g5", "c1g5"});
    const auto* g = find<fact::GreekGift>(gift);
    REQUIRE(g);
    CHECK(g->bishop == Placed{Color::White, Role::Bishop, Square::H7});
    CHECK_FALSE(find<fact::TearsShield>(gift));
    CHECK(said(*g, Lang::En) == "the classic bishop sacrifice on h7 against the castled king");
    CHECK(said(*g, Lang::Fr) == "sacrifice classique du fou en h7 contre le roi roqué");
}

TEST_CASE("motifs: the ladder mate and the mate by double check have their names") {
    CHECK(matePattern(at("R7/1R5k/8/8/8/8/8/6K1 b - - 0 1")) == std::nullopt);  // no mate
    CHECK(matePattern(at("R5k1/1R6/8/8/8/8/8/6K1 b - - 0 1")) == MatePattern::Ladder);
    CHECK(matePattern(at("8/8/8/k7/8/8/1R6/R6K b - - 0 1")) == MatePattern::Ladder);  // along the edge file
    CHECK(matePattern(at("R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1")) == MatePattern::BackRank);
    // 1.Nf6#: the knight and the queen behind it check together.
    const auto both = along("2rQN1k1/1p3pb1/4p1p1/3pP3/3P3p/1B5P/PP3KP1/2r2n2 w - - 6 32", {"e8f6"});
    const auto* m   = find<fact::Mate>(both);
    REQUIRE(m);
    CHECK(m->pattern == MatePattern::DoubleCheck);
    const fact::Mate doubled{Color::White, 1, MatePattern::DoubleCheck}, ladder{Color::White, 2, MatePattern::Ladder};
    CHECK(said(doubled, Lang::Fr) == "mat en 1 par échec double");
    CHECK(said(ladder, Lang::En) == "ladder mate in 2");
}

TEST_CASE("motifs: rooks doubled on a file, a piece brought to the centre") {
    // 1.Rhd1 behind the rook on d4.
    const auto facts = along("3r2nr/ppkn1p1p/2p1p1p1/8/2PRNq2/5P2/PPB1QP1P/1K5R w - - 4 17", {"h1d1"});
    const auto* f    = find<fact::DoubledRooks>(facts);
    REQUIRE(f);
    CHECK(f->color == Color::White);
    CHECK(f->file == File::D);
    CHECK(f->open);
    CHECK(said(*f, Lang::Fr) == "les Blancs doublent les tours sur la colonne ouverte d");
    // Already doubled: a rook that moves along the file does not double them again.
    const auto again = along("3r2nr/ppkn1p1p/2p1p1p1/8/2PRNq2/5P2/PPB1QP1P/1K1R4 w - - 4 17", {"d4d6"});
    CHECK_FALSE(find<fact::DoubledRooks>(again));

    const auto centre = along("3r3r/p5pp/1p3nk1/5n2/1q6/5N2/P5PP/R2QR2K w - - 2 25", {"f3e5", "g6g5"});
    const auto* c     = find<fact::Centralises>(centre);
    REQUIRE(c);
    CHECK(c->piece == Placed{Color::White, Role::Knight, Square::E5});
    // Where a pawn drives it away at once, it is only passing.
    const auto passing = along("r1bq1rk1/pp2bppp/2n2n2/8/8/2N1BN2/PPP1BPPP/R2Q1RK1 b - - 0 1", {"c6d4"});
    CHECK_FALSE(find<fact::Centralises>(passing));
}

TEST_CASE("motifs: every one has its words, and the checker takes them with their fact alone") {
    const Placed knight{Color::White, Role::Knight, Square::D5}, rook{Color::Black, Role::Rook, Square::D8},
        bishop{Color::White, Role::Bishop, Square::H7}, pawn{Color::Black, Role::Pawn, Square::H7},
        king{Color::Black, Role::King, Square::G8}, queen{Color::Black, Role::Queen, Square::D2};
    const std::vector<Fact> facts{fact::Interference{knight, rook, queen},
                                  fact::XRay{rook, queen, Square::D1},
                                  fact::Desperado{knight, rook},
                                  fact::TearsShield{knight, pawn, king},
                                  fact::GreekGift{bishop},
                                  fact::DoubledRooks{Color::White, File::D, true},
                                  fact::Centralises{knight}};
    for (const auto lang : {Lang::En, Lang::Fr}) {
        const auto& book = phrasebook(lang);
        for (const auto& f : facts) {
            CAPTURE(debug(f));
            CHECK(brief_detail::factSentence(f, lang));
            CHECK(book.punishment(f));
            CHECK(beneficiary(f));
            CHECK(salience(f) > 0);
        }
    }
    // The prototype's facts alone, for the golden tests.
    prototypeFactsOnly(true);
    CHECK_FALSE(find<fact::GreekGift>(along("rn1q1rk1/5ppp/b1pbp3/p7/2pPB3/5N2/PP3PPP/R1BQR1K1 w - - 1 13",
                                            {"e4h7", "g8h7", "f3g5", "d8g5", "c1g5"})));
    prototypeFactsOnly(false);
}
