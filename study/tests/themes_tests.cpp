// Games classified by themes (#162): each rule on positions and games of our own making, its thresholds on both sides,
// the themes kept beside a database (committed, read again, found again for the games replaced or added, dropped with
// its games), the finder in the background, the list's criterion, the tallies, a player's score by theme, and the ECO
// codes and opening names filled in from the positions.

#include <doctest/doctest.hpp>

#include <atomic>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include <study/query.hpp>
#include <study/scan_board.hpp>
#include <study/store.hpp>
#include <study/themes.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;

namespace {

// A game from a position (the standard one when empty) and its moves in SAN, as a database keeps it.
GameThemes themesOf(const std::string& fen, const std::string& sans, char result = '*') {
    ScanBoard start;
    REQUIRE(start.setFen(fen.empty() ? "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" : fen, false));
    ScanBoard board = start;
    std::vector<uint8_t> codes;
    uint32_t plies = 0;
    std::istringstream in(sans);
    for (std::string san; in >> san;) {
        if (san.find('.') != std::string::npos && san.back() == '.') continue;
        if (const auto dot = san.find('.'); dot != std::string::npos) san = san.substr(dot + 1);
        const auto move = board.parseSan(san);
        REQUIRE_MESSAGE(move, san);
        appendCode(codes, board, *move);
        board.play(*move);
        ++plies;
    }
    return classifyGame(start, codes, plies, result);
}

// `n` plies of the kings going to the corner and back (kings on g1 and g8, h1 and h8 free).
std::string shuffle(int n) {
    const char* steps[] = {"Kh1", "Kh8", "Kg1", "Kg8"};
    std::string out;
    for (int i = 0; i < n; ++i) out += std::string(steps[i % 4]) + " ";
    return out;
}

bool white(const GameThemes& g, Theme t) { return (g.white & themeBit(t)) != 0; }
bool black(const GameThemes& g, Theme t) { return (g.black & themeBit(t)) != 0; }

}  // namespace

TEST_CASE("themes: their keys, groups and sides") {
    for (std::size_t i = 0; i < THEME_COUNT; ++i) {
        const auto t = static_cast<Theme>(i);
        CHECK(themeOfKey(themeKey(t)) == t);
    }
    CHECK_FALSE(themeOfKey("no-such-theme"));
    CHECK(themeGroup(Theme::Hedgehog) == ThemeGroup::Pawns);
    CHECK(themeGroup(Theme::PawnEndgame) == ThemeGroup::Endgames);
    CHECK(themeSided(Theme::IsolatedQueenPawn));
    CHECK_FALSE(themeSided(Theme::OppositeBishops));
}

TEST_CASE("themes: an attack on the king, three pieces and the queen around it, for six plies in the middlegame") {
    // White's queen (h5), bishop (d3) and knight (g5) on the squares around Black's king.
    const std::string attack = "r5k1/5ppp/8/6NQ/8/3B4/8/R5K1 w - - 0 1";
    // From ply 16 to ply 21: six positions in a row.
    CHECK(white(themesOf(attack, shuffle(21)), Theme::KingAttack));
    CHECK_FALSE(black(themesOf(attack, shuffle(21)), Theme::KingAttack));
    // Five only: not yet.
    CHECK_FALSE(themesOf(attack, shuffle(20)).has(Theme::KingAttack));
    // The queen away (a4): two pieces, and not the queen.
    CHECK_FALSE(themesOf("r5k1/5ppp/8/6N1/Q7/3B4/8/R5K1 w - - 0 1", shuffle(30)).has(Theme::KingAttack));
}

TEST_CASE("themes: opposite castling, the queens on the board") {
    const auto g = themesOf("", "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. O-O d6 5. d3 Be6 6. Nc3 Qd7 7. Be3 O-O-O");
    CHECK(g.has(Theme::OppositeCastling));
    CHECK(white(g, Theme::OppositeCastling));
    CHECK(black(g, Theme::OppositeCastling));
    CHECK_FALSE(themesOf("", "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. O-O Nf6 5. d3 O-O").has(Theme::OppositeCastling));
}

TEST_CASE("themes: a winning sacrifice, by the side that won") {
    // Legal's mate: 5.Nxe5 gives the queen, and White mates.
    const std::string legal = "1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nd5#";
    const auto won          = themesOf("", legal, '1');
    CHECK(white(won, Theme::WinningSacrifice));
    CHECK_FALSE(black(won, Theme::WinningSacrifice));
    // Won, but more than twenty moves after it: no winning sacrifice.
    std::string slow = "1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nxd1 Nh6 ";
    for (int i = 0; i < 10; ++i) slow += "Kf1 Ng8 Ke1 Nh6 ";
    CHECK_FALSE(themesOf("", slow, '1').has(Theme::WinningSacrifice));
    // A piece given for a pawn, no check after it: a blunder, not a sacrifice.
    CHECK_FALSE(themesOf("", "1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Nxe5 Nxe5 5. d3 Nxc4 6. dxc4 Be7 7. Nc3 O-O", '1')
                    .has(Theme::WinningSacrifice));
    // The same moves in a game White did not win: no winning sacrifice.
    CHECK_FALSE(themesOf("", legal, '=').has(Theme::WinningSacrifice));
    CHECK_FALSE(themesOf("", legal, '0').has(Theme::WinningSacrifice));
    // A quiet game.
    CHECK_FALSE(themesOf("", "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7", '1').has(Theme::WinningSacrifice));
}

TEST_CASE("themes: a gambit, a pawn pushed early and taken, its side still behind five moves later") {
    // The king's gambit accepted: White a pawn behind from 2...exf4 on.
    const auto g = themesOf("", "1. e4 e5 2. f4 exf4 3. Nf3 g5 4. Bc4 Bg7 5. O-O h6 6. d4 d6 7. c3 Nc6");
    CHECK(white(g, Theme::Gambit));
    CHECK_FALSE(black(g, Theme::Gambit));
    // Too short to tell.
    CHECK_FALSE(themesOf("", "1. e4 e5 2. f4 exf4 3. Nf3 g5 4. Bc4 Bg7 5. O-O h6").has(Theme::Gambit));
    // A pawn lost to a piece (2...Nxe4): no gambit.
    CHECK_FALSE(themesOf("", "1. e4 e5 2. Nc3 Nf6 3. Nf3 Nxe4 4. Bc4 Nf6 5. O-O Be7 6. d3 O-O 7. h3 d6 8. a3 c6")
                    .has(Theme::Gambit));
    // The queen's gambit accepted, the pawn taken back on move 5: no gambit.
    CHECK_FALSE(themesOf("", "1. d4 d5 2. c4 dxc4 3. Nf3 Nf6 4. e3 e6 5. Bxc4 c5 6. O-O a6 7. Qe2 b5 8. Bd3 Bb7")
                    .has(Theme::Gambit));
}

TEST_CASE("themes: the isolated d-pawn, kept 16 plies between moves 12 and 30") {
    const std::string iqp = "r4rk1/pp3ppp/4p3/8/3P4/8/PP3PPP/R4RK1 w - - 0 1";
    // Positions 22 to 37: sixteen.
    CHECK(white(themesOf(iqp, shuffle(37)), Theme::IsolatedQueenPawn));
    CHECK_FALSE(themesOf(iqp, shuffle(36)).has(Theme::IsolatedQueenPawn));
    CHECK_FALSE(black(themesOf(iqp, shuffle(40)), Theme::IsolatedQueenPawn));  // Black has no d-pawn
    // A d-pawn kept back (d3), or an enemy d-pawn in front: no isolani.
    CHECK_FALSE(themesOf("r4rk1/pp3ppp/4p3/8/8/3P4/PP3PPP/R4RK1 w - - 0 1", shuffle(40)).has(Theme::IsolatedQueenPawn));
    CHECK_FALSE(
        themesOf("r4rk1/pp3ppp/4p3/3p4/3P4/8/PP3PPP/R4RK1 w - - 0 1", shuffle(40)).has(Theme::IsolatedQueenPawn));
}

TEST_CASE("themes: Carlsbad, Maroczy and the hedgehog held ten plies; the minority attack after a Carlsbad") {
    const std::string carlsbad = "r4rk1/pp3ppp/2p5/3p4/3P4/4P3/PP3PPP/R4RK1 w - - 0 1";
    CHECK(white(themesOf(carlsbad, shuffle(9)), Theme::Carlsbad));
    CHECK_FALSE(themesOf(carlsbad, shuffle(8)).has(Theme::Carlsbad));
    CHECK_FALSE(black(themesOf(carlsbad, shuffle(9)), Theme::Carlsbad));
    // b4 and b5: the minority attack.
    CHECK(white(themesOf(carlsbad, "b4 Kh8 b5 Kg8"), Theme::MinorityAttack));
    CHECK_FALSE(themesOf(carlsbad, "b4 Kh8 Kh1 Kg8").has(Theme::MinorityAttack));

    const std::string maroczy = "4rrk1/pp2pppp/3p4/8/2P1P3/8/PP3PPP/4RRK1 w - - 0 1";
    CHECK(white(themesOf(maroczy, shuffle(9)), Theme::Maroczy));
    CHECK_FALSE(themesOf(maroczy, shuffle(9)).has(Theme::Hedgehog));

    // Black's hedgehog against the bind: a hedgehog, not a Maroczy.
    const std::string hedgehog = "4rrk1/5ppp/pp1pp3/8/2P1P3/8/PP3PPP/4RRK1 w - - 0 1";
    const auto h               = themesOf(hedgehog, shuffle(9));
    CHECK(black(h, Theme::Hedgehog));
    CHECK_FALSE(h.has(Theme::Maroczy));
}

TEST_CASE("themes: the bishop pair, opposite-coloured bishops and the fianchetto") {
    // Two bishops against a knight, from move 11 for 20 plies.
    const std::string pair = "r5k1/pppn1ppp/8/8/8/3BB3/PPP2PPP/R5K1 w - - 0 1";
    CHECK(white(themesOf(pair, shuffle(39)), Theme::BishopPair));
    CHECK_FALSE(themesOf(pair, shuffle(38)).has(Theme::BishopPair));
    // One bishop each, on light (d3) and dark (e7) squares.
    const std::string opposite = "r5k1/ppp1bppp/8/8/8/3B4/PPP2PPP/R5K1 w - - 0 1";
    CHECK(themesOf(opposite, shuffle(9)).has(Theme::OppositeBishops));
    CHECK_FALSE(themesOf(opposite, shuffle(8)).has(Theme::OppositeBishops));
    CHECK_FALSE(themesOf(pair, shuffle(20)).has(Theme::OppositeBishops));
    // The king's bishop on g2 behind g3.
    const auto f = themesOf("", "1. g3 d5 2. Bg2 Nf6 3. Nf3 e6 4. O-O Be7 5. d3 O-O 6. Nbd2 c5");
    CHECK(white(f, Theme::Fianchetto));
    CHECK_FALSE(black(f, Theme::Fianchetto));
}

TEST_CASE("themes: the centre open or closed in the middlegame") {
    const std::string open = "r4rk1/ppp2ppp/8/8/8/8/PPP2PPP/R4RK1 w - - 0 1";
    CHECK(themesOf(open, shuffle(31)).has(Theme::OpenCentre));  // positions 16 to 31
    CHECK_FALSE(themesOf(open, shuffle(30)).has(Theme::OpenCentre));
    const std::string closed = "r4rk1/ppp2ppp/3p4/3Pp3/4P3/8/PPP2PPP/R4RK1 w - - 0 1";
    const auto c             = themesOf(closed, shuffle(31));
    CHECK(c.has(Theme::ClosedCentre));
    CHECK_FALSE(c.has(Theme::OpenCentre));
    // One file locked only: not closed.
    CHECK_FALSE(themesOf("r4rk1/ppp2ppp/4p3/3p4/3P4/4P3/PP3PPP/R4RK1 w - - 0 1", shuffle(31)).has(Theme::ClosedCentre));
}

TEST_CASE("themes: a middlegame without queens, and the endgames reached") {
    const std::string queenless = "r2r2k1/ppp1bppp/2n5/8/8/2N5/PPP1BPPP/R2R2K1 w - - 0 1";
    CHECK(themesOf(queenless, shuffle(9)).has(Theme::QueenlessMiddlegame));
    CHECK_FALSE(themesOf(queenless, shuffle(8)).has(Theme::QueenlessMiddlegame));
    CHECK_FALSE(themesOf("r2rq1k1/ppp1bppp/2n5/8/8/2N5/PPP1BPPP/R2RQ1K1 w - - 0 1", shuffle(12))
                    .has(Theme::QueenlessMiddlegame));

    // Reached at the game's end, or held four plies.
    CHECK(themesOf("1r6/5pk1/8/8/8/8/5PK1/R7 w - - 0 1", "").has(Theme::RookEndgame));
    CHECK(themesOf("8/5pk1/4n3/8/8/4B3/5PK1/8 w - - 0 1", "").has(Theme::MinorPieceEndgame));
    CHECK(themesOf("8/5pk1/8/8/8/8/5PK1/8 w - - 0 1", "").has(Theme::PawnEndgame));
    // A rook endgame left by a trade of rooks: both.
    const auto traded = themesOf("1r6/2k2p2/8/8/8/8/5PK1/1R6 w - - 0 1", "Kf3 Kd7 Ke3 Kc7 Rxb8 Kxb8");
    CHECK(traded.has(Theme::RookEndgame));
    CHECK(traded.has(Theme::PawnEndgame));
    // A position on the way (a queen left): none.
    CHECK_FALSE(themesOf("1r6/5pk1/8/8/8/8/5PK1/1R1Q4 w - - 0 1", "").has(Theme::RookEndgame));
}

TEST_CASE("themes: the theme data read back as written") {
    FoundThemes f;
    f.rules         = THEME_RULES;
    f.games         = {keptThemes(themeBit(Theme::Gambit), 0), 0, keptThemes(0, themeBit(Theme::Hedgehog))};
    f.versions      = {{1, 3, 0}};
    const auto back = FoundThemes::fromBytes(f.bytes());
    CHECK(back.rules == f.rules);
    CHECK(back.games == f.games);
    CHECK(back.versions == f.versions);
    CHECK_THROWS((void)FoundThemes::fromBytes("RSTHEME1\x01"));
    CHECK_THROWS((void)FoundThemes::fromBytes("not themes"));

    OwnThemes own;
    const auto prep  = own.add("Preparation");
    const auto plans = own.add("Typical plans");
    const auto minor = own.add("Minority attack", plans);
    CHECK(own.file(prep, {5, 2, 5}) == 2);
    CHECK(own.file(prep, {2, 9}) == 1);
    own.find(minor)->rule      = R"({"name":"b5"})";
    own.find(minor)->rule_name = "b5";
    own.find(minor)->found     = {4, 9};
    CHECK(own.path(minor) == "Typical plans › Minority attack");
    CHECK(own.depth(minor) == 1);
    CHECK(own.themesOf(9) == std::vector<uint32_t>{prep, minor});
    CHECK(own.find(minor)->all() == std::vector<GameId>{4, 9});
    // Moved: not into itself or its own.
    CHECK_FALSE(own.move(plans, minor));
    CHECK(own.move(prep, plans));
    CHECK(own.themes.front().id == plans);  // a parent before its children
    const auto read = OwnThemes::fromBytes(own.bytes());
    CHECK(read.themes == own.themes);
    CHECK(read.next == own.next);
    // Removed with what it holds.
    CHECK(own.remove(plans));
    CHECK(own.empty());
    CHECK_THROWS((void)OwnThemes::fromBytes("{]"));
}

TEST_CASE("themes: kept beside a database, found again for the games replaced or added, gone with its games") {
    ScratchDir dir("fcg-themes-store");
    const auto folder = dir.path() / "Themes.fcgdb";
    {
        auto db = Database::create(folder);
        db->append(make({{"1. e4 e5 2. f4 exf4 3. Nf3 g5 4. Bc4 Bg7 5. O-O h6 6. d4 d6 7. c3 Nc6", '1'},
                         {"1. g3 d5 2. Bg2 Nf6 3. Nf3 e6 4. O-O Be7 5. d3 O-O 6. Nbd2 c5", '0'},
                         {"1. d4 d5", '='}}),
                   true);
        auto snap = db->snapshot();
        CHECK(themesToFind(*snap, *snap->foundThemes()).size() == 3);
        {
            ThemeFinder finder(snap, 2, [&](FoundThemes t) { db->setFoundThemes(std::move(t)); });
            while (!finder.done()) std::this_thread::yield();
            CHECK_FALSE(finder.error());
            CHECK(finder.looked() == 3);
        }
        snap = db->snapshot();
        CHECK(themesToFind(*snap, *snap->foundThemes()).empty());
        CHECK(snap->foundThemes()->rules == THEME_RULES);
        CHECK(themesOfKept(snap->foundThemes()->of(0)).has(Theme::Gambit));
        CHECK(themesOfKept(snap->foundThemes()->of(1)).has(Theme::Fianchetto));
        // The user's own, committed as well.
        OwnThemes own;
        own.file(own.add("To look at"), {2});
        db->setOwnThemes(own);
        // A game added, a game replaced: those two to find again.
        db->append(make({{"1. c4 e5", '1'}}), true);
        db->replace(0, make({"1. e4 e5 2. Nf3", '1'}, 0));
        snap = db->snapshot();
        CHECK(themesToFind(*snap, *snap->foundThemes()) == std::vector<GameId>{0, 3});
        // Deleted: nothing to find.
        const std::vector<GameId> gone{3};
        db->setDeleted(gone, true);
        snap = db->snapshot();
        CHECK(themesToFind(*snap, *snap->foundThemes()) == std::vector<GameId>{0});
        // Other rules: every game.
        FoundThemes old = *snap->foundThemes();
        old.rules       = THEME_RULES + 1;
        CHECK(themesToFind(*snap, old).size() == 3);
    }
    {
        // Read again with the database, and its files no more than those its manifest names.
        auto db         = Database::open(folder);
        const auto snap = db->snapshot();
        CHECK(themesOfKept(snap->foundThemes()->of(1)).has(Theme::Fianchetto));
        REQUIRE(snap->ownThemes()->themes.size() == 1);
        CHECK(snap->ownThemes()->themes[0].games == std::vector<GameId>{2});
        int themes_files = 0;
        for (const auto& e : std::filesystem::directory_iterator(folder))
            themes_files += e.path().filename().string().find("themes-") != std::string::npos;
        CHECK(themes_files == 2);
        // Taken out with the games.
        db->clear();
        CHECK(db->snapshot()->foundThemes()->empty());
        CHECK(db->snapshot()->ownThemes()->empty());
    }
    auto db = Database::open(folder);
    CHECK(db->snapshot()->foundThemes()->empty());
}

TEST_CASE("themes: the finder's progress, the list's criterion, the tallies and a player's score by theme") {
    std::vector<Spec> specs;
    // Two gambits White won, one it lost; a fianchetto by Black that drew; a game without theme.
    const std::string gambit = "1. e4 e5 2. f4 exf4 3. Nf3 g5 4. Bc4 Bg7 5. O-O h6 6. d4 d6 7. c3 Nc6";
    specs.push_back({gambit, '1', 0, 0, "2020.01.01", "", false, "Sorel", "Vidal"});
    specs.push_back({gambit, '1', 0, 0, "2020.01.02", "", false, "Sorel", "Moreau"});
    specs.push_back({gambit, '0', 0, 0, "2020.01.03", "", false, "Vidal", "Sorel"});
    specs.push_back({"1. Nf3 g6 2. d4 Bg7 3. c4 d6 4. Nc3 Nf6 5. e4 O-O 6. Be2 e5", '=', 0, 0, "2020.01.04", "", false,
                     "Moreau", "Sorel"});
    specs.push_back({"1. d4 d5", '0', 0, 0, "2020.01.05", "", false, "Vidal", "Moreau"});
    ScratchDir dir("fcg-themes-criterion");
    auto db = Database::create(dir.path() / "Criterion.fcgdb");
    db->append(make(specs), true);
    auto snap = db->snapshot();
    std::vector<uint64_t> words;
    {
        ThemeFinder finder(snap, 1, [&](FoundThemes t) { db->setFoundThemes(std::move(t)); });
        while (!finder.done()) std::this_thread::yield();
        CHECK(finder.total() == 5);
        CHECK(finder.looked() == 5);
        words = finder.words();
    }
    snap           = db->snapshot();
    const auto ids = [&](const Filter& f) { return makeView(snap, f, SortBy::Number).ids; };
    Filter f;
    f.theme = static_cast<int>(Theme::Gambit);
    CHECK(ids(f) == std::vector<GameId>{0, 1, 2});
    f.theme_outcome = 1;
    CHECK(ids(f) == std::vector<GameId>{0, 1});
    f.theme_outcome = 2;
    CHECK(ids(f) == std::vector<GameId>{2});
    CHECK_FALSE(f.empty());
    // One of the user's.
    OwnThemes own;
    const auto prep = own.add("Prep");
    own.file(prep, {1, 4});
    db->setOwnThemes(own);
    snap = db->snapshot();
    Filter mine;
    mine.own_theme = prep;
    CHECK(ids(mine) == std::vector<GameId>{1, 4});

    const auto stats = themeStats(*snap, words);
    CHECK(stats.games == 5);
    CHECK(stats.looked == 5);
    const auto& g = stats.themes[static_cast<std::size_t>(Theme::Gambit)];
    CHECK(g.games == 3);
    CHECK(g.side.wins == 2);
    CHECK(g.side.losses == 1);
    CHECK(g.as_white.games() == 3);
    CHECK(stats.white.score() == doctest::Approx((2 + 0.5) / 5));
    CHECK(gamesWithTheme(*snap, words, Theme::Gambit, 1) == std::vector<GameId>{0, 1});
    CHECK(firstThemes(words[0]).front() == Theme::Gambit);
    CHECK(ownThemeGames(*snap, *snap->ownThemes()->find(prep)) == std::vector<GameId>{1, 4});
    CHECK(whiteScore(*snap, std::vector<GameId>{1, 4}).wins == 1);

    // Sorel's games: their gambits as White, won twice; Vidal's gambit won by Sorel as Black does not count for them.
    const std::vector<std::pair<GameId, int>> sorel{{0, WHITE_SIDE}, {1, WHITE_SIDE}, {2, BLACK_SIDE}, {3, BLACK_SIDE}};
    const auto by = playerThemes(*snap, words, sorel);
    const auto it = std::find_if(by.begin(), by.end(), [](const PlayerTheme& p) { return p.theme == Theme::Gambit; });
    REQUIRE(it != by.end());
    CHECK(it->games == 2);
    CHECK(it->player.wins == 2);
    CHECK(it->database == doctest::Approx(2.0 / 3.0));
}

TEST_CASE("themes: a finder paused, then cancelled, keeps what it found") {
    ScratchDir dir("fcg-themes-cancel");
    auto db = Database::create(dir.path() / "Cancel.fcgdb");
    db->append(randomGames(3000, 7, 3), true);
    auto snap = db->snapshot();
    std::atomic<int> kept{0};
    ThemeFinder finder(snap, 2, [&](FoundThemes t) {
        db->setFoundThemes(std::move(t));
        ++kept;
    });
    finder.setPaused(true);
    CHECK(finder.paused());
    finder.cancel();
    while (!finder.done()) std::this_thread::yield();
    // Cancelled while paused: what was found before stays, nothing to keep when nothing was found.
    CHECK(kept.load() == (finder.looked() > 0 ? 1 : 0));
    const auto left = themesToFind(*db->snapshot(), *db->snapshot()->foundThemes());
    CHECK(left.size() == 3000 - finder.looked());
}

TEST_CASE("themes: the ECO and the opening name filled in from the positions") {
    const OpeningNames names(
        "eco\tname\tpgn\n"
        "C20\tKing's Pawn Game\t1. e4 e5\n"
        "C44\tKing's Knight Opening: Normal Variation\t1. e4 e5 2. Nf3 Nc6\n"
        "D06\tQueen's Gambit\t1. d4 d5 2. c4\n");
    std::vector<ImportedGame> games;
    // Without ECO nor name: named by its last named position (C44, through a transposition too).
    games.push_back(make({"1. Nf3 Nc6 2. e4 e5 3. Bc4 Bc5 4. c3 Nf6", '1'}, 0));
    // With an ECO, without a name: the name only.
    auto with_eco = make({"1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7", '0'}, 1);
    setGameTag(with_eco, "ECO", "D30");
    games.push_back(with_eco);
    // Both known: left as it is.
    auto both = make({"1. d4 d5 2. c4 e6 3. Nc3 Nf6", '0'}, 2);
    setGameTag(both, "ECO", "D30");
    setGameTag(both, "Opening", "Queen's Gambit Declined");
    games.push_back(both);
    // Too short, from a set-up position, no named position.
    games.push_back(make({"1. e4 e5", '='}, 3));
    games.push_back(
        make({"1. Kd1 Kd8 2. Ke1 Ke8", '*', 0, 0, "2020.01.01", "4k3/pppppppp/8/8/8/8/PPPPPPPP/4K3 w - - 0 1"}, 4));
    games.push_back(make({"1. a3 a6 2. b3 b6 3. c3 c6 4. h3 h6", '*'}, 5));
    ScratchDir dir("fcg-themes-eco");
    auto db = Database::create(dir.path() / "Eco.fcgdb");
    db->append(std::move(games), true);
    const auto snap = db->snapshot();
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto plan = planEco(*snap, names, progress, cancel);
    CHECK(plan.missing == 5);
    CHECK(plan.short_games == 1);
    CHECK(plan.set_up == 1);
    CHECK(plan.unnamed == 1);
    REQUIRE(plan.found.size() == 2);
    CHECK(plan.found[0].id == 0);
    CHECK(names[plan.found[0].opening].eco == "C44");
    CHECK(plan.found[0].eco);
    CHECK(plan.found[0].name);
    CHECK(plan.found[1].id == 1);
    CHECK(names[plan.found[1].opening].eco == "D06");
    CHECK_FALSE(plan.found[1].eco);
    CHECK(plan.found[1].name);
    CHECK(progress.done.load() == snap->games());
}
