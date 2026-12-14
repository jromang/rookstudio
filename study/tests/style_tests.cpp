// A player's style (#174, mockup M32, Style): each trait of a game read by hand on games of our own, and on random
// games against a count made apart on chess.hpp's board; the tests of a share and of a mean just inside and just
// outside their margins; the average weighed by the speeds and colours of the player's games, their own left out;
// their score in the endgames and by theme against their score in their other games, the 30 games each side; their
// score by the opponents' strength against FIDE's table; where their games leave the known games; the breadth of their
// repertoire against players with as many games; their opponents and events. Players' names are invented.
#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/crosstable.hpp>
#include <study/dossier.hpp>
#include <study/opening_names.hpp>
#include <study/striking.hpp>
#include <study/style.hpp>
#include <study/themes.hpp>
#include <study/tree.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;
namespace fs = std::filesystem;

namespace {

struct Game {
    std::string white, black, moves;  // the moves in SAN, a space between them
    char result      = '1';
    int white_elo    = 0;
    int black_elo    = 0;
    std::string date = "2025.05.10";
    std::string time_control;
    std::string event = "Club Championship";
};

ImportedGame gameOf(const Game& g) {
    const std::string result = g.result == '1' ? "1-0" : g.result == '0' ? "0-1" : g.result == '=' ? "1/2-1/2" : "*";
    std::string text         = "[Event \"" + g.event + "\"]\n[Date \"" + g.date + "\"]\n[White \"" + g.white +
                               "\"]\n[Black \"" + g.black + "\"]\n";
    if (g.white_elo) text += "[WhiteElo \"" + std::to_string(g.white_elo) + "\"]\n";
    if (g.black_elo) text += "[BlackElo \"" + std::to_string(g.black_elo) + "\"]\n";
    if (!g.time_control.empty()) text += "[TimeControl \"" + g.time_control + "\"]\n";
    text += "[Result \"" + result + "\"]\n\n";
    std::size_t ply = 0;
    for (std::size_t at = 0; at < g.moves.size();) {
        auto end = g.moves.find(' ', at);
        if (end == std::string::npos) end = g.moves.size();
        if (end > at) {
            if (ply % 2 == 0) text += std::to_string(ply / 2 + 1) + ". ";
            text += g.moves.substr(at, end - at) + " ";
            ++ply;
        }
        at = end + 1;
    }
    text += result + "\n";
    ImportedGame game;
    REQUIRE(readImportedGame(text, game));
    REQUIRE_FALSE(game.damaged);
    return game;
}

std::shared_ptr<Database> databaseOf(const std::string& name, const std::vector<Game>& games) {
    std::vector<ImportedGame> imported;
    for (const auto& g : games) imported.push_back(gameOf(g));
    return database(name, std::move(imported));
}

// The dossier of `name` in a database's snapshot.
std::shared_ptr<const Dossier> dossierOf(const std::shared_ptr<const Snapshot>& snap, const std::string& name,
                                         const OpeningNames* openings = nullptr) {
    DossierSubject subject;
    subject.name = name;
    DossierOptions options;
    options.openings = openings;
    options.threads  = 2;
    JobProgress progress;
    std::atomic<bool> cancel{false};
    return std::make_shared<const Dossier>(
        makeDossier({findSubject("Club", snap, subject)}, subject, options, progress, cancel));
}

DossierStyle styleOfDossier(const std::shared_ptr<const Dossier>& dossier, std::vector<const Tree*> trees = {},
                            const OpeningNames* openings = nullptr, uint32_t today = 0) {
    StyleAsk ask;
    ask.dossier  = dossier;
    ask.trees    = std::move(trees);
    ask.openings = openings;
    ask.today    = today;
    ask.threads  = 3;
    JobProgress progress;
    std::atomic<bool> cancel{false};
    auto style = dossierStyle(ask, progress, cancel);
    CHECK_FALSE(style.cancelled);
    CHECK(progress.done.load() <= progress.total.load());
    return style;
}

std::size_t figure(StyleTrait t) { return static_cast<std::size_t>(t); }

// A random game of `plies` plies at most (fewer at a mate), legal moves a seeded generator chooses.
std::string randomMoves(uint32_t seed, int plies) {
    std::mt19937 random(seed);
    chess::Board board;
    std::string out;
    for (int ply = 0; ply < plies; ++ply) {
        chess::Movelist list;
        chess::movegen::legalmoves(list, board);
        if (list.empty()) break;
        std::vector<chess::Move> sorted(list.begin(), list.end());
        std::sort(sorted.begin(), sorted.end(), [](const chess::Move& a, const chess::Move& b) {
            return chess::uci::moveToUci(a) < chess::uci::moveToUci(b);
        });
        const auto move = sorted[random() % sorted.size()];
        out += chess::uci::moveToSan(board, move) + " ";
        board.makeMove(move);
    }
    return out;
}

// The traits counted apart, on chess.hpp's board.
struct Apart {
    uint32_t plies = 0;
    std::array<int, 2> castled{};
    std::array<bool, 2> king_centre{};
    bool move_20 = false, queens_off = false, endgame = false;
    std::vector<chess::Move> moves;
};
Apart apart(const std::string& san) {
    Apart a;
    chess::Board board;
    const auto look = [&](uint32_t ply) {
        using chess::PieceType;
        const auto count = [&](PieceType t) {
            return board.pieces(t, chess::Color::WHITE).count() + board.pieces(t, chess::Color::BLACK).count();
        };
        if (ply <= 48 && count(PieceType::QUEEN) == 0) a.queens_off = true;
        if (count(PieceType::KNIGHT) + count(PieceType::BISHOP) + count(PieceType::ROOK) + count(PieceType::QUEEN) <= 6)
            a.endgame = true;
        if (ply == 40) {
            a.move_20 = true;
            for (int s = 0; s < 2; ++s) {
                const auto file  = board.kingSq(s == 0 ? chess::Color::WHITE : chess::Color::BLACK).file();
                a.king_centre[s] = a.castled[s] == 0 && (file == chess::File::FILE_D || file == chess::File::FILE_E);
            }
        }
    };
    uint32_t ply = 0;
    look(ply);
    for (std::size_t at = 0; at < san.size();) {
        auto end = san.find(' ', at);
        if (end == std::string::npos) end = san.size();
        if (end > at) {
            const auto move = chess::uci::parseSan(board, san.substr(at, end - at));
            const int side  = board.sideToMove() == chess::Color::WHITE ? 0 : 1;
            if (move.typeOf() == chess::Move::CASTLING && a.castled[side] == 0)
                a.castled[side] = move.to().index() > move.from().index() ? 1 : 2;
            a.moves.push_back(move);
            board.makeMove(move);
            look(++ply);
        }
        at = end + 1;
    }
    a.plies = ply;
    return a;
}

}  // namespace

TEST_CASE("style: a game read by hand, its castlings, its queens, its king at move 20, a sacrifice and a gambit") {
    // A king at move 20: White castles long, then both shuffle to move 21; Black's king never leaves e8.
    std::string shuffle = "d4 d5 Nc3 Nc6 Bf4 Bf5 Qd2 Qd7 O-O-O";
    for (int i = 0; i < 16; ++i) shuffle += i % 2 == 0 ? " Nf6 Kb1" : " Ng8 Ka1";
    shuffle += " Nf6";
    const std::vector<Game> games{
        // The Fried Liver: a knight given on f7, the king driven out; White wins at once.
        {"Aubry, Jean", "Brun, Leo", "e4 e5 Nf3 Nc6 Bc4 Nf6 Ng5 d5 exd5 Nxd5 Nxf7 Kxf7 Qf3+ Ke6 Nc3", '1'},
        // The King's Gambit accepted: the f-pawn given, not taken back; White castles short.
        {"Aubry, Jean", "Brun, Leo", "e4 e5 f4 exf4 Nf3 g5 Bc4 Bg7 O-O d6 d4 Nc6 c3 h6", '='},
        // The queens off at move 4; both castle short; a draw in eight moves.
        {"Aubry, Jean", "Brun, Leo", "d4 d5 c4 dxc4 Qa4+ Qd7 Qxd7+ Nxd7 e3 Ngf6 Bxc4 e6 Nf3 Bd6 O-O O-O", '='},
        {"Aubry, Jean", "Brun, Leo", shuffle, '0'},
        // Opposite castling, the queens on.
        {"Aubry, Jean", "Brun, Leo", "d4 d5 Nf3 Nc6 e3 Bf5 Be2 Qd7 O-O O-O-O", '1'},
    };
    const auto db   = databaseOf("style-by-hand", games);
    const auto snap = db->snapshot();

    const auto fried = styleOf(*snap, 0);
    REQUIRE(fried);
    CHECK(fried->plies == 15);
    CHECK(fried->moves() == 8);
    CHECK(fried->sides[0].sacrifices == 1);  // Nxf7: two pawns behind after Kxf7, and still after Ke6
    CHECK(fried->sides[1].sacrifices == 0);
    CHECK(fried->sides[0].castled == 0);
    CHECK_FALSE(fried->queens_off);
    CHECK_FALSE(fried->endgame);
    CHECK_FALSE(fried->move_20);
    CHECK(fried->known == -1);  // no tree
    CHECK((fried->themes.white & themeBit(Theme::WinningSacrifice)) != 0);
    CHECK(*styleValue(figure(StyleTrait::Sacrifices), *fried, WHITE_SIDE) == 1);
    CHECK(*styleValue(figure(StyleTrait::Decisive), *fried, WHITE_SIDE) == 1);
    CHECK(*styleValue(figure(StyleTrait::Length), *fried, BLACK_SIDE) == 8);
    CHECK(*styleValue(figure(StyleTrait::ShortLosses), *fried, BLACK_SIDE) == 1);  // lost in 8 moves
    CHECK(*styleValue(figure(StyleTrait::ShortLosses), *fried, WHITE_SIDE) == 0);
    CHECK_FALSE(styleValue(figure(StyleTrait::EndgameWins), *fried, BLACK_SIDE));  // not a win of Black's
    CHECK(*styleValue(figure(StyleTrait::EndgameWins), *fried, WHITE_SIDE) == 0);
    CHECK(*styleValue(themeFigure(Theme::WinningSacrifice), *fried, WHITE_SIDE) == 1);  // its score in the theme
    CHECK_FALSE(styleValue(themeFigure(Theme::WinningSacrifice), *fried, BLACK_SIDE));

    const auto gambit = styleOf(*snap, 1);
    REQUIRE(gambit);
    CHECK((gambit->themes.white & themeBit(Theme::Gambit)) != 0);
    CHECK(*styleValue(figure(StyleTrait::Gambits), *gambit, WHITE_SIDE) == 1);
    CHECK_FALSE(styleValue(figure(StyleTrait::Gambits), *gambit, BLACK_SIDE));  // counted with White only
    CHECK(gambit->sides[0].castled == 1);
    CHECK(gambit->sides[1].castled == 0);
    CHECK(gambit->sides[0].sacrifices == 0);  // a pawn is not two
    CHECK(*styleValue(figure(StyleTrait::ShortDraws), *gambit, BLACK_SIDE) == 1);
    CHECK(*styleValue(figure(StyleTrait::Decisive), *gambit, BLACK_SIDE) == 0);

    const auto queens = styleOf(*snap, 2);
    REQUIRE(queens);
    CHECK(queens->queens_off);
    CHECK(queens->sides[0].castled == 1);
    CHECK(queens->sides[1].castled == 1);
    CHECK(*styleValue(figure(StyleTrait::QueensOff), *queens, WHITE_SIDE) == 1);
    CHECK(*styleValue(figure(StyleTrait::ShortCastling), *queens, BLACK_SIDE) == 1);
    CHECK(*styleValue(figure(StyleTrait::LongCastling), *queens, BLACK_SIDE) == 0);
    CHECK_FALSE(queens->themes.has(Theme::OppositeCastling));
    CHECK_FALSE(styleValue(figure(StyleTrait::KingCentre), *queens, WHITE_SIDE));  // not at move 20

    const auto king = styleOf(*snap, 3);
    REQUIRE(king);
    CHECK(king->plies == 42);
    CHECK(king->move_20);
    CHECK(king->sides[0].castled == 2);
    CHECK_FALSE(king->sides[0].king_centre);
    CHECK(king->sides[1].king_centre);
    CHECK(*styleValue(figure(StyleTrait::KingCentre), *king, BLACK_SIDE) == 1);
    CHECK(*styleValue(figure(StyleTrait::LongCastling), *king, WHITE_SIDE) == 1);
    CHECK_FALSE(king->queens_off);
    CHECK_FALSE(king->themes.has(Theme::OppositeCastling));  // Black never castled

    const auto opposite = styleOf(*snap, 4);
    REQUIRE(opposite);
    CHECK(opposite->themes.has(Theme::OppositeCastling));
    CHECK(*styleValue(figure(StyleTrait::OppositeCastling), *opposite, BLACK_SIDE) == 1);
    CHECK(opposite->sides[1].castled == 2);
}

TEST_CASE("style: random games' traits against a count made apart on chess.hpp's board") {
    std::vector<Game> games;
    for (uint32_t i = 0; i < 60; ++i)
        games.push_back({"Aubry, Jean", "Brun, Leo", randomMoves(500 + i, 40 + static_cast<int>(i * 3 % 100)), '='});
    const auto db   = databaseOf("style-random", games);
    const auto snap = db->snapshot();
    int endgames = 0, castled = 0, centre = 0, queens = 0;
    for (std::size_t i = 0; i < games.size(); ++i) {
        CAPTURE(i);
        const auto a = apart(games[i].moves);
        const auto s = styleOf(*snap, i);
        REQUIRE(s);
        CHECK(s->plies == a.plies);
        CHECK(s->move_20 == a.move_20);
        CHECK(s->queens_off == a.queens_off);
        CHECK(s->endgame == a.endgame);
        for (int side = 0; side < 2; ++side) {
            CHECK(s->sides[side].castled == a.castled[side]);
            CHECK(s->sides[side].king_centre == a.king_centre[side]);
        }
        // The sacrifices are the Striking column's, the themes #162's.
        std::array<int, 2> given{};
        for (const auto& c : strikingCandidates(chess::Board(), a.moves))
            if (!c.combination) ++given[c.side == WHITE_SIDE ? 0 : 1];
        CHECK(s->sides[0].sacrifices == given[0]);
        CHECK(s->sides[1].sacrifices == given[1]);
        CHECK(s->themes == classifyGame(*snap, i));
        endgames += a.endgame;
        castled += a.castled[0] + a.castled[1] > 0;
        centre += a.king_centre[0] || a.king_centre[1];
        queens += a.queens_off;
    }
    // The random games try each rule both ways.
    CHECK(endgames > 0);
    CHECK(endgames < 60);
    CHECK(castled > 0);
    CHECK(centre > 0);
    CHECK(queens > 0);
}

TEST_CASE("style: the tests of a share and of a mean, just inside and just outside their margins") {
    // Student's t at 97.5 %, against its table.
    CHECK(tQuantile975(29) == doctest::Approx(2.0452).epsilon(0.0005));
    CHECK(tQuantile975(9) == doctest::Approx(2.2622).epsilon(0.001));
    CHECK(tQuantile975(59) == doctest::Approx(2.0010).epsilon(0.0005));
    CHECK(tQuantile975(5000) == doctest::Approx(1.95996).epsilon(0.00001));

    // A share of 100 games against 50 %: the margin 1.96 × √(0.25 / 100) = 9.8 points.
    auto t = shareTest(0.59, 100, 0.5, 0.25);
    CHECK(t.margin == doctest::Approx(0.0979982));
    CHECK_FALSE(t.apart);                          // 9 points: inside
    CHECK(shareTest(0.60, 100, 0.5, 0.25).apart);  // 10 points: outside
    CHECK(shareTest(0.40, 100, 0.5, 0.25).apart);  // below as well
    // The average's own uncertainty widens it: 10 points no longer stand out.
    t = shareTest(0.60, 100, 0.5, 0.25, 0.0004);
    CHECK(t.margin == doctest::Approx(1.959964 * std::sqrt(0.0025 + 0.0004)));
    CHECK_FALSE(t.apart);

    // A mean of 30 games, their standard deviation 10, against 40: the margin t(29) × 10 / √30 = 3.734.
    const auto m = meanTest(43.70, 100, 30, 40);
    CHECK(m.margin == doctest::Approx(2.0452 * 10 / std::sqrt(30.0)).epsilon(0.0005));
    CHECK_FALSE(m.apart);
    CHECK(meanTest(43.80, 100, 30, 40).apart);
    CHECK(meanTest(36.20, 100, 30, 40).apart);
    // No spread at all: any difference stands out, none does not.
    CHECK(shareTest(1.0, 40, 0.0, 0.0).apart);
    CHECK_FALSE(shareTest(0.0, 40, 0.0, 0.0).apart);
}

TEST_CASE("style: each figure against the average of the same speeds and colours, theirs left out") {
    // Blitz games of the club decisive four times in five, its classical games once in five; its correspondence
    // games all decisive, left out. Morel's: 40 blitz games, 30 decisive; 20 classical games, 10 decisive. Leclerc
    // has 20 games: too few to compare.
    std::vector<Game> games;
    const std::string line = "e4 e5 Nf3 Nc6 Bb5 a6";
    for (int i = 0; i < 100; ++i) {
        games.push_back({"Club" + std::to_string(i % 10), "Rival" + std::to_string(i % 7), line, i % 5 ? '1' : '=', 0,
                         0, "2024.01.01", "180+2"});
        games.push_back({"Rival" + std::to_string(i % 7), "Club" + std::to_string(i % 10), line, i % 5 ? '=' : '0', 0,
                         0, "2024.01.01", "5400+30"});
    }
    for (int i = 0; i < 50; ++i) games.push_back({"Club1", "Rival1", line, '1', 0, 0, "2024.01.01", "1/259200"});
    for (int i = 0; i < 40; ++i)
        games.push_back({i % 2 ? "Morel, Lea" : "Rival3", i % 2 ? "Rival2" : "Morel, Lea", line, i % 4 ? '0' : '=', 0,
                         0, "2025.01.01", "180+2"});
    for (int i = 0; i < 20; ++i)
        games.push_back({i % 2 ? "Morel, Lea" : "Rival4", i % 2 ? "Rival5" : "Morel, Lea", line, i % 2 ? '1' : '=', 0,
                         0, "2025.01.01", "5400+30"});
    for (int i = 0; i < 20; ++i) games.push_back({"Leclerc, Ines", "Rival6", line, '1', 0, 0, "2025.01.01", "5400+30"});
    const auto db   = databaseOf("style-average", games);
    const auto snap = db->snapshot();

    const auto style = styleOfDossier(dossierOf(snap, "Morel, Lea"));
    CHECK(style.games == 60);
    // The sample: the club's 200 games and Leclerc's 20; Morel's 60 and the correspondence games left out.
    CHECK(style.sample == 220);
    // Her score: 20 wins, 20 draws and 20 losses.
    REQUIRE(style.score);
    CHECK(*style.score == doctest::Approx(0.5));
    const auto& decisive = style.figures[figure(StyleTrait::Decisive)];
    CHECK(decisive.games == 60);
    CHECK(decisive.value == doctest::Approx(40.0 / 60));
    CHECK(decisive.shown.size() == 40);
    // Weighed by her speeds: (40 × 0.8 + 20 × the classical games' 40 decisive of 120) / 60.
    REQUIRE(decisive.base);
    CHECK(*decisive.base == doctest::Approx((40 * 0.8 + 20 * (40.0 / 120)) / 60));
    REQUIRE(decisive.test);
    CHECK(decisive.test->base == doctest::Approx(*decisive.base));
    // The game's length: 3 moves everywhere, no spread: the same, nothing apart.
    const auto& length = style.figures[figure(StyleTrait::Length)];
    CHECK(length.value == 3);
    REQUIRE(length.test);
    CHECK_FALSE(length.test->apart);
    // No game of hers reached move 20: the king's figure counts none, and compares nothing.
    CHECK(style.figures[figure(StyleTrait::KingCentre)].games == 0);
    CHECK_FALSE(style.figures[figure(StyleTrait::KingCentre)].test);

    // Under 30 games: the average told, nothing compared.
    const auto few = styleOfDossier(dossierOf(snap, "Leclerc, Ines"));
    CHECK(few.games == 20);
    const auto& theirs = few.figures[figure(StyleTrait::Decisive)];
    CHECK(theirs.value == 1);
    CHECK(theirs.base);
    CHECK_FALSE(theirs.test);
}

TEST_CASE("style: a score against their score in their other games, not the databases' average") {
    // A random game that reaches an endgame (the first such of the seeds), and lines that reach none.
    std::string endgame;
    for (uint32_t seed = 1; endgame.empty(); ++seed) {
        REQUIRE(seed < 500);
        const auto moves = randomMoves(seed, 300);
        if (apart(moves).endgame) endgame = moves;
    }
    const std::string ruy      = "e4 e5 Nf3 Nc6 Bb5 a6";
    const std::string opposite = "d4 d5 Nf3 Nc6 e3 Bf5 Be2 Qd7 O-O O-O-O";  // opposite castling, the queens on

    // `n` games of `who`, White and Black in turn, blitz; `won(i)` whether the i-th is theirs, else lost.
    const auto play = [](std::vector<Game>& games, const std::string& who, const std::string& moves, int n,
                         const auto& won) {
        for (int i = 0; i < n; ++i) {
            const bool white = i % 2 == 0;
            const bool wins  = won(i);
            const auto rival = "Rival" + std::to_string(i % 5);
            games.push_back({white ? who : rival, white ? rival : who, moves, wins == white ? '1' : '0', 0, 0,
                             "2025.01.01", "180+2"});
        }
    };
    const auto three_in_four = [](int i) { return i % 4 != 3; };  // White's all won, Black's half: 75 %
    const auto one_in_four   = [](int i) { return i % 4 == 0; };  // White's half won, Black's none: 25 %
    // The databases' games: their endgames drawn (50 %), the others won by White. Each player in a database of their
    // own with them, so that the average is theirs alone.
    std::vector<Game> club;
    for (int i = 0; i < 40; ++i) {
        club.push_back({"Club" + std::to_string(i % 8), "Other" + std::to_string(i % 6), endgame, '=', 0, 0,
                        "2025.01.01", "180+2"});
        club.push_back(
            {"Club" + std::to_string(i % 8), "Other" + std::to_string(i % 6), ruy, '1', 0, 0, "2025.01.01", "180+2"});
    }
    std::vector<std::shared_ptr<Database>> kept;  // their databases, open while the snapshots are read
    const auto score_of = [&](const std::string& who, const std::string& in_them, int in, int out, const auto& won) {
        auto games = club;
        play(games, who, in_them, in, won);
        play(games, who, ruy, out, three_in_four);
        kept.push_back(databaseOf("style-own-score-" + std::to_string(kept.size()), games));
        return styleOfDossier(dossierOf(kept.back()->snapshot(), who));
    };
    REQUIRE(styleScore(figure(StyleTrait::EndgameScore)));
    REQUIRE(styleScore(themeFigure(Theme::OppositeCastling)));
    CHECK_FALSE(styleScore(figure(StyleTrait::Endgames)));
    CHECK_FALSE(styleScore(figure(StyleTrait::Decisive)));
    CHECK_FALSE(styleScore(themeFigure(Theme::WinningSacrifice)));  // 100 % by its rule: the databases' as before
    for (std::size_t t = 0; t < THEME_COUNT; ++t)
        CHECK(styleScore(themeFigure(static_cast<Theme>(t))) == (static_cast<Theme>(t) != Theme::WinningSacrifice));

    // Vidal: 75 % in her endgames as in her other games, a strong player against the databases' 50 %: grey.
    const auto vidal = score_of("Vidal, Anna", endgame, 40, 40, three_in_four);
    REQUIRE(vidal.score);
    CHECK(*vidal.score == doctest::Approx(0.75));
    const auto& even = vidal.figures[figure(StyleTrait::EndgameScore)];
    CHECK(even.games == 40);
    CHECK(even.value == doctest::Approx(0.75));
    REQUIRE(even.own);
    CHECK(*even.own == doctest::Approx(0.75));
    CHECK(even.own_games == 40);
    REQUIRE(even.base);
    CHECK(*even.base == doctest::Approx(0.5));  // the databases' average, said for information
    REQUIRE(even.test);
    CHECK(even.test->base == doctest::Approx(0.75));
    CHECK_FALSE(even.test->apart);
    // Against the databases' average, as before: it would have stood out.
    CHECK(meanTest(even.value, 0.25 * 40 / 39 * 0.75, 40, *even.base).apart);
    // The other rows keep the databases' average.
    const auto& reached = vidal.figures[figure(StyleTrait::Endgames)];
    CHECK_FALSE(reached.own);
    REQUIRE(reached.test);
    CHECK(reached.test->base == doctest::Approx(*reached.base));

    // Roux: 25 % in his endgames, 75 % in his other games: blue, below. By colour, his endgames are weighed as his
    // other games of the same colour: White 50 % against 100 %, Black 0 % against 50 %.
    const auto roux   = score_of("Roux, Paul", endgame, 40, 40, one_in_four);
    const auto& below = roux.figures[figure(StyleTrait::EndgameScore)];
    CHECK(below.value == doctest::Approx(0.25));
    REQUIRE(below.own);
    CHECK(*below.own == doctest::Approx(0.75));
    REQUIRE(below.test);
    CHECK(below.test->apart);
    CHECK(below.value < below.test->base);
    // The margin: t(39) × √(his variance / 40 + that of the other games' score, by colour).
    const double mine   = (10 * 0.75 * 0.75 + 30 * 0.25 * 0.25) / 39;
    const double others = (20 * 0.0 / 20 + 20 * 20 * (0.25 * 20 / 19) / 20) / (40.0 * 40.0);
    CHECK(below.test->margin == doctest::Approx(tQuantile975(39) * std::sqrt(mine / 40 + others)).epsilon(0.001));

    // 30 games counted and 30 others, else the score of the others told, nothing compared: Garnier has 40 endgames
    // and 20 other games, Fabre 20 endgames and 40 other games.
    const auto garnier     = score_of("Garnier, Lou", endgame, 40, 20, one_in_four);
    const auto& few_others = garnier.figures[figure(StyleTrait::EndgameScore)];
    CHECK(few_others.games == 40);
    CHECK(few_others.own_games == 20);
    CHECK(few_others.own);
    CHECK_FALSE(few_others.test);
    const auto fabre = score_of("Fabre, Nils", endgame, 20, 40, one_in_four);
    const auto& few  = fabre.figures[figure(StyleTrait::EndgameScore)];
    CHECK(few.games == 20);
    CHECK(few.own_games == 40);
    CHECK(few.own);
    CHECK_FALSE(few.test);

    // By theme: the same comparison, the theme that stands apart first. Mercier: 25 % with opposite castling, 75 % in
    // his other games.
    const auto mercier  = score_of("Mercier, Theo", opposite, 40, 40, one_in_four);
    const auto& castled = mercier.figures[themeFigure(Theme::OppositeCastling)];
    CHECK(castled.games == 40);
    CHECK(castled.value == doctest::Approx(0.25));
    REQUIRE(castled.own);
    CHECK(*castled.own == doctest::Approx(0.75));
    CHECK(castled.own_games == 40);
    REQUIRE(castled.test);
    CHECK(castled.test->apart);
    const auto themes = styleThemes(mercier);
    REQUIRE_FALSE(themes.empty());
    CHECK(themes.front() == Theme::OppositeCastling);
    CHECK(themes.size() <= STYLE_THEMES_SHOWN);
    // Vidal's themes, none apart from her other games: the most met first.
    const auto calm = styleThemes(vidal);
    for (std::size_t i = 0; i < calm.size(); ++i) {
        const auto& f = vidal.figures[themeFigure(calm[i])];
        CHECK_FALSE((f.test && f.test->apart));
        if (i > 0) CHECK(vidal.figures[themeFigure(calm[i - 1])].games >= f.games);
    }
}

TEST_CASE("style: the sample, the same whatever the threads, and the players' games by colour") {
    std::vector<Game> games;
    for (uint32_t i = 0; i < 300; ++i)
        games.push_back({"Player" + std::to_string(i % 13), "Player" + std::to_string((i + 5) % 13),
                         randomMoves(900 + i, 20 + static_cast<int>(i % 30)), i % 3 ? '1' : '=', 0, 0, "2024.01.01",
                         i % 4 == 0   ? "180+2"
                         : i % 4 == 1 ? "900+10"
                         : i % 4 == 2 ? "5400+30"
                                      : "1/259200"});
    const auto db = databaseOf("style-sample", games);
    const std::vector<std::shared_ptr<const Snapshot>> snaps{db->snapshot(), nullptr};
    const std::vector<const Tree*> trees{nullptr, nullptr};
    std::atomic<bool> cancel{false};
    JobProgress p1, p4;
    const auto one  = styleSample(snaps, trees, p1, cancel, 1);
    const auto four = styleSample(snaps, trees, p4, cancel, 4);
    CHECK(one.total == 300);
    CHECK(one.looked == 300);
    CHECK(one.games.size() == 225);  // the correspondence games left out
    REQUIRE(one.games.size() == four.games.size());
    for (std::size_t i = 0; i < one.games.size(); ++i) {
        CHECK(one.games[i].source == four.games[i].source);
        CHECK(one.games[i].white == four.games[i].white);
        CHECK(one.games[i].style.plies == four.games[i].style.plies);
        CHECK(one.games[i].speed != Speed::Correspondence);
    }
    CHECK(p1.done.load() == p1.total.load());
    // The players' games by colour: Player0 has White in games 0, 13, 26… and Black in games 8, 21, 34…
    REQUIRE(one.by_name.size() == 2);
    CHECK(one.by_name[1].empty());
    const auto snap  = db->snapshot();
    uint32_t player0 = UINT32_MAX;
    for (uint32_t id = 0; id < snap->names(); ++id)
        if (snap->name(id) == "Player0") player0 = id;
    REQUIRE(player0 != UINT32_MAX);
    CHECK(one.by_name[0][2 * player0] == 24);      // 0, 13, …, 299: 24 games
    CHECK(one.by_name[0][2 * player0 + 1] == 23);  // 8, 21, …, 294: 23 games
    // Cancelled at once: nothing.
    cancel = true;
    JobProgress p;
    CHECK(styleSample(snaps, trees, p, cancel, 2).games.empty());
}

TEST_CASE("style: their score by the opponents' strength, against FIDE's table") {
    // FIDE's table: a difference of 200 points expects 0.76, of 250 0.81, none 0.50.
    CHECK(fideExpectedScore(200) == doctest::Approx(0.76));
    CHECK(fideExpectedScore(-250) == doctest::Approx(0.19));
    std::vector<Game> games;
    // 40 games against players 250 points above her: 12 won, 8 drawn, 20 lost.
    for (int i = 0; i < 40; ++i)
        games.push_back({"Morel, Lea", "Rival" + std::to_string(i % 6), "e4 e5",
                         i < 12   ? '1'
                         : i < 20 ? '='
                                  : '0',
                         2000, 2250});
    // One game at each edge of the bands (the opponent's rating less hers), drawn.
    for (const int d : {-200, -199, -100, -99, 99, 100, 199, 200})
        games.push_back({"Rival9", "Morel, Lea", "e4 e5", '=', 2000 + d, 2000});
    // A game without the opponent's rating: in no band.
    games.push_back({"Morel, Lea", "Rival8", "e4 e5", '1', 2000, 0});
    const auto db    = databaseOf("style-bands", games);
    const auto style = styleOfDossier(dossierOf(db->snapshot(), "Morel, Lea"));
    REQUIRE(style.bands.size() == 5);
    CHECK(style.bands[0].score.games == 1);   // −200
    CHECK(style.bands[1].score.games == 2);   // −199, −100
    CHECK(style.bands[2].score.games == 2);   // −99, 99
    CHECK(style.bands[3].score.games == 2);   // 100, 199
    CHECK(style.bands[4].score.games == 41);  // 200, and the 40 at 250
    const auto& top = style.bands[4];
    CHECK(top.points == doctest::Approx((12 + 4 + 0.5) / 41));
    CHECK(top.expected == doctest::Approx((40 * 0.19 + 0.24) / 41));
    REQUIRE(top.test);
    CHECK(top.test->apart);  // 40 % against 19 % expected, over 41 games
    CHECK(top.points - top.expected > top.test->margin);
    CHECK_FALSE(style.bands[2].test);  // two games: nothing said
    REQUIRE(style.stronger);
    CHECK(style.stronger->score.games == 43);  // 100 points or more above her
    REQUIRE(style.weaker);
    CHECK(style.weaker->score.games == 3);
    CHECK_FALSE(style.weaker->test);
}

TEST_CASE("style: their opponents and events, an event's editions together") {
    CHECK(eventFamily("Autumn Open 2024") == "Autumn Open");
    CHECK(eventFamily("Bundesliga 2019/20") == "Bundesliga");
    CHECK(eventFamily("2nd Spring Cup (2023)") == "2nd Spring Cup");
    CHECK(eventFamily("Open 2019-2020, Lille") == "Open Lille");
    CHECK(eventFamily("2024") == "2024");
    CHECK(eventFamily("Rapid 960") == "Rapid 960");
    std::vector<Game> games;
    for (int y = 2019; y <= 2024; ++y)
        for (int r = 0; r < 3; ++r)
            games.push_back({"Morel, Lea", r == 0 ? "Okafor, Ada" : "Varga, Imre", "d4 d5", r == 2 ? '0' : '1', 0, 0,
                             std::to_string(y) + ".04.0" + std::to_string(r + 1), "",
                             "Spring Open " + std::to_string(y)});
    games.push_back({"Okafor, Ada", "Morel, Lea", "d4 d5", '=', 0, 0, "2024.09.01", "", "Club Championship"});
    games.push_back({"Okafor, Ada", "Morel, Lea", "d4 d5", '1', 0, 0, "2024.09.02", "", "?"});
    const auto db    = databaseOf("style-names", games);
    const auto style = styleOfDossier(dossierOf(db->snapshot(), "Morel, Lea"));
    REQUIRE(style.opponents.size() == 2);
    CHECK(style.opponents[0].name == "Varga, Imre");
    CHECK(style.opponents[0].score.games == 12);
    CHECK(style.opponents[0].score.won == 6);
    CHECK(style.opponents[0].score.lost == 6);
    CHECK(style.opponents[1].name == "Okafor, Ada");
    CHECK(style.opponents[1].score == DossierScore{8, 6, 1, 1});
    CHECK(style.event_count == 7);  // six springs, a championship; "?" is none
    REQUIRE(style.events.size() == 2);
    CHECK(style.events[0].name == "Spring Open");
    CHECK(style.events[0].times == 6);
    CHECK(style.events[0].games.size() == 18);
    CHECK(style.events[1].name == "Club Championship");
    CHECK(style.events[1].times == 1);
}

TEST_CASE("style: where their games leave the known games, by the database's tree") {
    std::vector<Game> games;
    // Ten others play the Ruy Lopez; five others 1.c4 e5; four others 1.d4 d5 2.c4.
    for (int i = 0; i < 10; ++i) games.push_back({"Rival" + std::to_string(i), "Club", "e4 e5 Nf3 Nc6 Bb5 a6", '='});
    for (int i = 0; i < 5; ++i) games.push_back({"Rival" + std::to_string(i), "Club", "c4 e5", '='});
    for (int i = 0; i < 4; ++i) games.push_back({"Rival" + std::to_string(i), "Club", "d4 d5 c4", '='});
    // Hers: the Italian leaves them with 3.Bc4; the Ruy Lopez stays to its end; 1.c4 e5 stays (five others);
    // 1.d4 leaves at once (four others).
    games.push_back({"Morel, Lea", "Club", "e4 e5 Nf3 Nc6 Bc4 Bc5", '1'});
    games.push_back({"Morel, Lea", "Club", "e4 e5 Nf3 Nc6 Bb5 a6", '1'});
    games.push_back({"Morel, Lea", "Club", "c4 e5", '1'});
    games.push_back({"Morel, Lea", "Club", "d4 d5 c4", '1'});
    const auto db   = databaseOf("style-known", games);
    const auto snap = db->snapshot();
    JobProgress progress;
    std::atomic<bool> cancel{false};
    REQUIRE(buildTree(*db, *snap, {}, progress, cancel).error.empty());
    const auto tree = Tree::open(db->folder());
    REQUIRE(tree);
    ScanBoard start;
    REQUIRE(start.set(chess::Board()));
    CHECK(tree->gamesThrough(*snap, start.key()) == 23);
    CHECK(tree->gamesThrough(*snap, 0) == 0);  // a key no position has
    const auto first = static_cast<GameId>(games.size() - 4);
    CHECK(styleOf(*snap, first, tree.get())->known == 4);      // 3.Bc4: move 3
    CHECK(styleOf(*snap, first + 1, tree.get())->known == 6);  // to its end
    CHECK(styleOf(*snap, first + 2, tree.get())->known == 2);
    CHECK(styleOf(*snap, first + 3, tree.get())->known == 0);  // 1.d4: move 1
    const auto style = styleOfDossier(dossierOf(snap, "Morel, Lea"), {tree.get()});
    CHECK(style.known_measured);
    const auto& known = style.figures[figure(StyleTrait::KnownUntil)];
    CHECK(known.games == 4);
    CHECK(known.value == doctest::Approx((3 + 4 + 2 + 1) / 4.0));
    // Without the tree: not measured.
    CHECK_FALSE(styleOfDossier(dossierOf(snap, "Morel, Lea")).known_measured);
}

TEST_CASE("style: the breadth of a repertoire against players with as many games, and the lines new this year") {
    const OpeningNames names(
        "eco\tname\tpgn\n"
        "C65\tRuy Lopez: Berlin Defense\t1. e4 e5 2. Nf3 Nc6 3. Bb5 Nf6\n"
        "C54\tItalian Game: Classical Variation\t1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6\n"
        "B20\tSicilian Defense\t1. e4 c5\n"
        "D35\tQueen's Gambit Declined: Exchange Variation\t1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. cxd5 "
        "exd5\n"
        "A10\tEnglish Opening\t1. c4\n");
    const std::vector<std::string> lines{"e4 e5 Nf3 Nc6 Bb5 Nf6", "e4 e5 Nf3 Nc6 Bc4 Bc5 c3 Nf6", "e4 c5",
                                         "d4 d5 c4 e6 Nc3 Nf6 cxd5 exd5", "c4"};
    std::vector<Game> games;
    // Hers with White: 30 Berlins until a year ago, then 5 Italians and an English this year.
    for (int i = 0; i < 30; ++i)
        games.push_back({"Morel, Lea", "Rival" + std::to_string(i % 4), lines[0], '1', 0, 0,
                         "2025.0" + std::to_string(1 + i % 9) + ".01"});
    for (int i = 0; i < 5; ++i)
        games.push_back({"Morel, Lea", "Rival1", lines[1], '1', 0, 0, "2026.0" + std::to_string(3 + i) + ".01"});
    games.push_back({"Morel, Lea", "Rival2", lines[4], '1', 0, 0, "2026.10.01"});
    // Twelve players with 40 games each, the five openings in turn: their first 36 (of the same day), 80 % of
    // them are four openings (8, 7, 7, 7 of 36).
    for (int p = 0; p < 12; ++p)
        for (int i = 0; i < 40; ++i)
            games.push_back(
                {"Peer" + std::to_string(p), "Rival" + std::to_string(i % 4), lines[i % 5], '=', 0, 0, "2024.05.01"});
    const auto db     = databaseOf("style-repertoire", games);
    const auto snap   = db->snapshot();
    const auto style  = styleOfDossier(dossierOf(snap, "Morel, Lea", &names), {}, &names, packDate("2026.11.30"));
    const auto& white = style.repertoire[0];
    CHECK(white.games == 36);
    CHECK(white.openings == 1);  // the Berlin's 30 of 36 are 83 %
    CHECK(white.shown.size() == 36);
    CHECK(white.peers == 12);
    REQUIRE(white.base);
    CHECK(*white.base == doctest::Approx(4));
    REQUIRE(white.test);
    CHECK(white.test->apart);  // no spread among them: two is apart
    // With Black, none of hers.
    CHECK(style.repertoire[1].games == 0);
    CHECK_FALSE(style.repertoire[1].test);
    // The lines new this year: the Italian and the English, in six games.
    CHECK(style.new_lines.value == 2);
    CHECK(style.new_lines.games == 6);
    CHECK(style.new_lines.shown.size() == 6);
}
