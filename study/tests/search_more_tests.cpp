// The search's batch 4 (#167, #168): the headers beyond the list's, a game's text, a position or a pattern in the
// variations and between two plies, the final material, the character of the pawns and bishops.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <chess.hpp>
#include <study/query.hpp>
#include <study/scan_board.hpp>
#include <study/search.hpp>
#include <study/store.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;

namespace {

ImportedGame raw(const std::string& tags, const std::string& moves) {
    ImportedGame g;
    REQUIRE(readImportedGame(tags + "\n" + moves + "\n", g));
    return g;
}

ScanBoard fen(const std::string& text) {
    ScanBoard b;
    REQUIRE(b.setFen(text, false));
    return b;
}

std::vector<GameId> found(const std::shared_ptr<Database>& db, const SearchQuery& q, bool signature = true) {
    std::vector<GameId> out;
    const auto snap = db->snapshot();
    for (GameId id = 0; id < snap->games(); ++id)
        if (searchGame(*snap, id, q, signature)) out.push_back(id);
    return out;
}

}  // namespace

TEST_CASE("filter: annotator, round, length, average rating and upsets") {
    std::vector<ImportedGame> games;
    games.push_back(
        raw("[White \"A\"]\n[Black \"B\"]\n[Round \"3.1\"]\n[Annotator \"Dvoretsky, Mark\"]\n[WhiteElo "
            "\"2100\"]\n[BlackElo \"2400\"]\n[Result \"1-0\"]",
            "1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 1-0"));
    games.push_back(
        raw("[White \"C\"]\n[Black \"D\"]\n[Round \"7\"]\n[WhiteElo \"2500\"]\n[BlackElo \"2460\"]\n[Result "
            "\"0-1\"]",
            "1. d4 d5 0-1"));
    games.push_back(
        raw("[White \"E\"]\n[Black \"F\"]\n[Round \"3.2\"]\n[WhiteElo \"2600\"]\n[BlackElo \"2300\"]\n[Result "
            "\"0-1\"]",
            "1. c4 e5 2. Nc3 Nf6 0-1"));
    const auto db   = database("fcg-search-more-filter", std::move(games));
    const auto snap = db->snapshot();
    const auto ids  = [&](const Filter& f) { return makeView(snap, f, SortBy::Number).ids; };

    Filter f;
    f.annotator = "dvoretsky";
    CHECK(ids(f) == std::vector<GameId>{0});
    f       = {};
    f.round = "3";
    CHECK(ids(f) == std::vector<GameId>{0, 2});
    f           = {};
    f.plies_min = 4;
    CHECK(ids(f) == std::vector<GameId>{0, 2});
    f.plies_max = 4;
    CHECK(ids(f) == std::vector<GameId>{2});
    f             = {};
    f.elo_average = 2450;
    CHECK(ids(f) == std::vector<GameId>{1, 2});  // 2480 and 2450; the first's average is 2250
    f.elo_average = 2460;
    CHECK(ids(f) == std::vector<GameId>{1});
    // Upsets: the lower-rated player won by at least the gap.
    f       = {};
    f.upset = 200;
    CHECK(ids(f) == std::vector<GameId>{0, 2});
    f.upset = 301;
    CHECK(ids(f).empty());
    CHECK_FALSE(f.empty());
    // Sorted by interest (#170): the upset between strong players first, the draw-less quiet one last.
    CHECK(makeView(snap, {}, SortBy::Interest, true).ids == std::vector<GameId>{2, 0, 1});
}

TEST_CASE("search: words in the comments, comments, variations and a symbol") {
    std::vector<ImportedGame> games;
    games.push_back(raw("[Result \"1-0\"]",
                        "1. e4 e5 2. Nf3 {A quiet move.} Nc6 3. Bb5 $1 {The Spanish, a sacrifice "
                        "of time.} a6 1-0"));
    games.push_back(raw("[Result \"0-1\"]", "1. d4 Nf6 2. c4 e6 (2... c5 {Sacrificed nothing.}) 3. Nc3 $3 Bb4 0-1"));
    games.push_back(raw("[Result \"*\"]", "1. c4 e5 *"));  // no text
    const auto db = database("fcg-search-more-text", std::move(games));

    TextQuery q;
    q.words = {"sacrifice"};
    CHECK(found(db, q) == std::vector<GameId>{0});  // "sacrificed" is not the whole word
    q.whole = false;
    CHECK(found(db, q) == std::vector<GameId>{0, 1});
    q.words = {"quiet", "spanish"};
    q.whole = true;
    CHECK(found(db, q) == std::vector<GameId>{0});
    q.words = {"quiet", "nothing"};
    CHECK(found(db, q).empty());
    q.any = true;
    CHECK(found(db, q) == std::vector<GameId>{0, 1});
    // The ply of the first comment that answers: after 2.Nf3 (ply 3).
    const auto snap = db->snapshot();
    q               = {};
    q.words         = {"quiet"};
    CHECK(searchGame(*snap, 0, q) == 3u);

    q            = {};
    q.variations = true;
    CHECK(found(db, q) == std::vector<GameId>{1});
    q          = {};
    q.comments = true;
    CHECK(found(db, q) == std::vector<GameId>{0, 1});
    q     = {};
    q.nag = 3;  // !!
    CHECK(found(db, q) == std::vector<GameId>{1});
    CHECK(searchGame(*snap, 1, q) == 5u);
}

TEST_CASE("search: a word of a comment's language the reader does not see is found too (#190)") {
    std::vector<ImportedGame> games;
    games.push_back(raw("[Result \"*\"]",
                        "1. e4 {[%lang en] The only move.} {[%lang fr] Le seul coup.} {[%lang de] Der einzige Zug.} "
                        "e5 ({[%lang fr] Plus calme :} 1... c5) *"));
    games.push_back(raw("[Result \"*\"]", "{[%lang de] Eine Partie.} 1. d4 d5 *"));
    const auto db = database("fcg-search-more-languages", std::move(games));
    TextQuery q;
    q.words = {"einzige"};
    CHECK(found(db, q) == std::vector<GameId>{0});
    q.words = {"calme"};
    CHECK(found(db, q) == std::vector<GameId>{0});
    q.words = {"partie"};
    CHECK(found(db, q) == std::vector<GameId>{1});
    q          = {};
    q.comments = true;
    CHECK(found(db, q) == std::vector<GameId>{0, 1});
}

TEST_CASE("search: a position or a pattern in the variations, and between two plies") {
    std::vector<ImportedGame> games;
    games.push_back(raw("[Result \"*\"]", "1. e4 e5 (1... c5 2. Nf3) 2. Nf3 Nc6 *"));
    games.push_back(raw("[Result \"*\"]", "1. e4 c5 2. Nf3 d6 *"));
    const auto db = database("fcg-search-more-variations", std::move(games));

    PositionQuery sicilian{fen("rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2"), {}};
    CHECK(found(db, sicilian) == std::vector<GameId>{1});
    sicilian.range.variations = true;
    CHECK(found(db, sicilian) == std::vector<GameId>{0, 1});
    CHECK(found(db, sicilian, false) == std::vector<GameId>{0, 1});
    // In game 0 the variation leaves the game after 1.e4: its hit is at that ply.
    CHECK(searchGame(*db->snapshot(), 0, sicilian) == 1u);
    // Between two plies: 2.Nf3 is ply 3.
    sicilian.range = {0, 2, false};
    CHECK(found(db, sicilian).empty());
    sicilian.range = {3, 3, false};
    CHECK(found(db, sicilian) == std::vector<GameId>{1});

    // A pattern: a black pawn on c5, in the variations too.
    PatternQuery pattern;
    pattern.men[BLACK_SIDE][PAWN] = uint64_t{1} << 34;  // c5
    CHECK(found(db, pattern) == std::vector<GameId>{1});
    pattern.range.variations = true;
    CHECK(found(db, pattern) == std::vector<GameId>{0, 1});
    pattern.range = {0, 1, false};  // before Black's first move
    CHECK(found(db, pattern).empty());
}

TEST_CASE("search: the material of the game's last position") {
    const auto db = database("fcg-search-more-end",
                             make({{"1. e4 e5 2. Nf3 Nc6", '*'},
                                   {"1. e4 d5 2. exd5 Qxd5 3. Nc3 Qxa2 4. Rxa2", '0'},
                                   {"8. Rd1 Rd8", '=', 0, 0, "2020.01.01", "7k/3r4/8/8/8/8/8/R3K3 w - - 0 8"}}));
    // A rook each and nothing else: the third game's end only (the second ends with White's two rooks, no queen).
    MaterialQuery rooks;
    rooks.at_end = true;
    rooks.low    = {0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    rooks.high   = {0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    CHECK(found(db, rooks) == std::vector<GameId>{2});
    CHECK(found(db, rooks, false) == std::vector<GameId>{2});
    // Black without a queen at the end: the second game, though it had one at first.
    MaterialQuery queenless;
    queenless.at_end  = true;
    queenless.high[9] = 0;
    CHECK(found(db, queenless) == std::vector<GameId>{1, 2});
    CHECK(found(db, queenless, false) == std::vector<GameId>{1, 2});
}

TEST_CASE("character: the pawns' wings and centre, a side's weaknesses, the bishops") {
    using Q = CharacterQuery;
    Q q;
    // Pawns on both wings, a blocked centre (e4 against e5).
    const auto french = fen("r1bqkbnr/pp3ppp/2n1p3/2ppP3/3P4/5N2/PPP2PPP/RNBQKB1R w KQkq - 0 5");
    q.wings           = Q::Wings::Both;
    CHECK(hasCharacter(french, q));
    q.centre = Q::Centre::Blocked;
    CHECK_FALSE(hasCharacter(french, q));  // c5 takes d4: tension too
    q.centre = Q::Centre::Tension;
    CHECK(hasCharacter(french, q));
    // All the pawns on one wing; an open centre.
    q        = {};
    q.wings  = Q::Wings::One;
    q.centre = Q::Centre::Open;
    CHECK(hasCharacter(fen("6k1/5ppp/8/8/8/8/5PPP/6K1 w - - 0 40"), q));
    q.wings = Q::Wings::Symmetric;
    CHECK(hasCharacter(fen("6k1/5ppp/8/8/8/8/5PPP/6K1 w - - 0 40"), q));
    CHECK_FALSE(hasCharacter(fen("6k1/5pp1/7p/8/8/8/5PPP/6K1 w - - 0 40"), q));

    // Black's isolated d-pawn, passed too; Black's majority on the queen's wing, none for White on the king's.
    const auto iqp = fen("r2q1rk1/pp2bppp/2n1bn2/3p4/8/2NB1N2/PP3PPP/R1BQ1RK1 w - - 0 11");
    q              = {};
    q.side         = BLACK_SIDE;
    q.iqp          = true;
    q.passed       = true;
    CHECK(hasCharacter(iqp, q));
    q.side = WHITE_SIDE;
    CHECK_FALSE(hasCharacter(iqp, q));
    q                = {};
    q.side           = BLACK_SIDE;
    q.queen_majority = true;
    CHECK(hasCharacter(iqp, q));
    q.side           = WHITE_SIDE;
    q.queen_majority = false;
    q.king_majority  = true;
    CHECK_FALSE(hasCharacter(iqp, q));

    // The bishops: of opposite colours; White's pair against knights; Black's bad bishop on d7.
    q         = {};
    q.bishops = Q::Bishops::Opposite;
    CHECK(hasCharacter(fen("8/5k2/3b2p1/3P3p/7P/5BP1/5K2/8 w - - 0 47"), q));
    CHECK_FALSE(hasCharacter(iqp, q));
    q.bishops = Q::Bishops::Pair;
    q.side    = WHITE_SIDE;
    CHECK(hasCharacter(fen("r4rk1/pp3ppp/2n2n2/8/2B5/2N1B3/PP3PPP/R4RK1 w - - 0 16"), q));
    CHECK_FALSE(hasCharacter(fen("r4rk1/pp3ppp/2n1bn2/8/2B5/2N1B3/PP3PPP/R4RK1 w - - 0 16"), q));
    const auto bad = fen("6k1/3b1pp1/4p2p/3pP3/3P4/5N1P/5PP1/6K1 b - - 0 31");
    q.side         = BLACK_SIDE;
    q.bishops      = Q::Bishops::Bad;
    CHECK(hasCharacter(bad, q));
    q.bishops = Q::Bishops::Good;
    CHECK_FALSE(hasCharacter(bad, q));
}

TEST_CASE("character: at a ply, at the end, held for plies in a row") {
    using Q         = CharacterQuery;
    const auto db   = database("fcg-search-more-character", make({{"1. e4 e5 2. Nf3 Nc6", '*'}}));
    const auto snap = db->snapshot();
    Q q;
    q.wings = Q::Wings::Both;  // true all along
    CHECK(searchGame(*snap, 0, q) == 0u);
    q.when = Q::When::AtPly;
    q.ply  = 2;
    CHECK(searchGame(*snap, 0, q) == 2u);
    q.ply = 9;  // past the game's end
    CHECK_FALSE(searchGame(*snap, 0, q));
    q.when = Q::When::End;
    CHECK(searchGame(*snap, 0, q) == 4u);
    q.when = Q::When::Run;
    q.ply  = 5;
    CHECK(searchGame(*snap, 0, q) == 0u);
    q.ply = 6;  // five positions only
    CHECK_FALSE(searchGame(*snap, 0, q));
    // Symmetric pawns: at the start and after 1...e5, not after 1.e4.
    q       = {};
    q.wings = Q::Wings::Symmetric;
    q.when  = Q::When::AtPly;
    q.ply   = 1;
    CHECK_FALSE(searchGame(*snap, 0, q));
    q.ply = 2;
    CHECK(searchGame(*snap, 0, q) == 2u);
}

TEST_CASE("like: the same endgame, the same attack, a like evaluation curve (#169)") {
    // The endgame of the Board: a rook and three pawns each.
    const auto rooks = fen("8/5pk1/6p1/3r3p/7P/6P1/1R3PK1/8 w - - 0 41");
    const auto q     = endgameOf(rooks);
    CHECK(isLike(rooks, q));
    CHECK(isLike(fen("8/5pk1/6p1/2r4p/7P/6P1/R4PK1/8 w - - 0 50"), q));           // the rooks elsewhere
    CHECK(isLike(fen("8/6k1/5pp1/3r3p/7P/6P1/1R3PK1/8 w - - 0 41"), q));          // a pawn one square on
    CHECK_FALSE(isLike(fen("8/5pk1/6p1/3r3p/7P/6P1/1R3PK1/3B4 w - - 0 41"), q));  // a bishop more
    CHECK_FALSE(isLike(fen("8/5pk1/6p1/3r3p/8/8/1R2PPK1/8 w - - 0 41"), q));      // the pawns far apart

    // An attack: kings on opposite wings, White's g and h pawns gone up.
    const auto storm = fen("2kr3r/ppp2ppp/2n5/8/6PP/2N5/PPP2P2/2KR3R w - - 0 15");
    CHECK_FALSE(attackOf(storm));  // the kings: c1 and c8, the same wing
    const auto opposite = fen("2kr3r/ppp2ppp/2n5/8/6PP/2N5/PPP2P2/R5K1 w - - 0 15");
    const auto attack   = fen("r4rk1/ppp2ppp/2n5/8/6PP/2N5/PPP2P2/2KR3R w - - 0 15");
    const auto a        = attackOf(attack);
    REQUIRE(a);
    CHECK(a->attacker == WHITE_SIDE);
    CHECK(isLike(attack, *a));
    CHECK_FALSE(isLike(opposite, *a));
    CHECK_FALSE(attackOf(fen("r4rk1/ppp2ppp/2n5/8/8/2N5/PPP2PPP/2KR3R w - - 0 15")));  // no pawn gone up

    // A curve: ten points along the evaluations; too few, none.
    CHECK_FALSE(curveOf({0, 10, 20}));
    std::vector<int> rising;
    for (int i = 0; i < 40; ++i) rising.push_back(i * 20);
    const auto curve = curveOf(rising);
    REQUIRE(curve);
    CHECK(curve->front() == 0);
    CHECK(curve->back() == 500);  // clamped
}
