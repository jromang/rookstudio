// A game annotated with the earlier games of its line (#188, mockup M24, board "References", point 12): over a database
// of our own games (invented players), its departures written as short variations with the strongest-only and the
// stronger-than-the-game rules, their cut and their end comment; the dates, the game itself and its copies left out;
// N placed once; the last game known at the novelty; the games followed, as comments; the first comment's language.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <commentary/annotate.hpp>
#include <commentary/earlier_games.hpp>
#include <study/comment_links.hpp>
#include <study/game_tree.hpp>
#include <study/import.hpp>
#include <study/pgn_reader.hpp>
#include <study/store.hpp>
#include <study/tree.hpp>

using namespace fcg;
using namespace fcg::commentary;
namespace fs = std::filesystem;

namespace {

struct Played {
    const char* white;
    const char* black;
    int white_elo, black_elo;
    const char* date;
    const char* result;
    const char* moves;
};

// A database of those games, and its tree.
struct Base {
    Base(const std::string& name, const std::vector<Played>& games) {
        const auto dir = fs::temp_directory_path() / name;
        fs::remove_all(dir);
        db = study::Database::create(dir);
        std::vector<study::ImportedGame> imported;
        int round = 0;
        for (const auto& p : games) {
            std::string text = std::string("[Event \"Club\"]\n[Round \"") + std::to_string(++round) + "\"]\n[Date \"" +
                               p.date + "\"]\n[White \"" + p.white + "\"]\n[Black \"" + p.black + "\"]\n[Result \"" +
                               p.result + "\"]\n";
            if (p.white_elo) text += "[WhiteElo \"" + std::to_string(p.white_elo) + "\"]\n";
            if (p.black_elo) text += "[BlackElo \"" + std::to_string(p.black_elo) + "\"]\n";
            text += std::string("\n") + p.moves + " " + p.result + "\n";
            study::ImportedGame g;
            REQUIRE(study::readImportedGame(text, g));
            imported.push_back(std::move(g));
        }
        db->append(std::move(imported), true);
        study::TreeProgress progress;
        std::atomic<bool> cancel{false};
        REQUIRE(study::buildTree(*db, *db->snapshot(), {}, progress, cancel).error.empty());
        tree = study::Tree::open(db->folder());
        REQUIRE(tree);
    }
    [[nodiscard]] ReferenceBase reference(std::string name = "Club", bool with_tree = true) const {
        return {std::move(name), db->snapshot(), with_tree ? tree : nullptr};
    }
    std::shared_ptr<study::Database> db;
    std::shared_ptr<const study::Tree> tree;
};

constexpr const char* LINE = "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4";

// The games: one strong game that leaves the line at 5.d4 and six weaker ones that do too (5.d4 the move most played
// there), five of club players that follow the line to 6...a6, one of a player weaker than the game's, one played
// after it that knew its novelty, and a copy of it.
const std::vector<Played> GAMES = {
    {"Sorel, Anna", "Vidal, Marc", 2700, 2700, "2020.03.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4 6. cxd4 Bb4+ 7. Bd2 Bxd2+ 8. Nbxd2 d5"},
    {"Brun, Paul", "Okafor, Ada", 2200, 2200, "2023.06.01", "1/2-1/2",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4 Ba7 8. Re1 O-O"},
    {"Laine, Eva", "Rossi, Luca", 2200, 2200, "2022.06.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4 Ba7"},
    {"Kim, Jae", "Navarro, Luis", 2200, 2200, "2021.06.01", "0-1",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4 O-O"},
    {"Ibarra, Rosa", "Kovacs, Ivan", 2200, 2200, "2020.06.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. Re1 Ba7"},
    {"Lindqvist, Ola", "Moreau, Jean", 2200, 2200, "2019.06.01", "0-1",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. Bb3 Ba7"},
    {"Petit, Lea", "Haddad, Omar", 1800, 1800, "2018.06.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d5"},
    {"Roche, Amel", "Blanc, Theo", 1900, 1900, "2010.02.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4"},
    {"Morin, Ines", "Faure, Hugo", 1900, 1900, "2011.02.01", "0-1",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4"},
    {"Girard, Lou", "Mercier, Tom", 1900, 1900, "2012.02.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4"},
    {"Lambert, Eve", "Bonnet, Ugo", 1900, 1900, "2013.02.01", "0-1",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4"},
    {"Fontaine, Ana", "Rousseau, Leo", 1900, 1900, "2014.02.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4"},
    {"Chevalier, Mia", "Gauthier, Noe", 1900, 1900, "2015.02.01", "0-1",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4"},
    {"Later, Zoe", "After, Max", 2800, 2800, "2025.01.01", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4 h6 8. Re1"},
    {"Ours, White", "Ours, Black", 2000, 2000, "2024.05.10", "1-0",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4 h6 8. Re1"},
};

GameTree gameOf(const std::string& date = "2024.05.10", int elo = 2000) {
    std::string text = "[White \"Ours, White\"]\n[Black \"Ours, Black\"]\n[Date \"" + date + "\"]\n";
    if (elo) text += "[WhiteElo \"" + std::to_string(elo) + "\"]\n[BlackElo \"" + std::to_string(elo) + "\"]\n";
    text += std::string("\n") + LINE + " h6 8. Re1 1-0\n";
    auto read = study::readPgnGame(text);
    REQUIRE(read.tree);
    return *read.tree;
}

EarlierOptions optionsFor(const GameTree& tree) {
    EarlierOptions o;
    o.date         = study::packDate(tree.main.header("Date"));
    o.rating       = 2000;
    o.white        = tree.main.header("White");
    o.black        = tree.main.header("Black");
    o.common_share = 0;  // a database this small: every position listed
    return o;
}

const EarlierNote* noteAt(const EarlierFindings& f, std::size_t ply) {
    for (const auto& n : f.notes)
        if (n.ply == ply) return &n;
    return nullptr;
}

std::string joined(const std::vector<std::string>& sans) {
    std::string out;
    for (const auto& s : sans) out += (out.empty() ? "" : " ") + s;
    return out;
}

}  // namespace

TEST_CASE("earlier games: the strongest game's departure as a short variation, the novelty and the last game known") {
    const Base base("earlier-departures", GAMES);
    const std::vector bases{base.reference()};
    auto tree    = gameOf();
    const auto f = findEarlierGames(tree.main, false, bases, optionsFor(tree));
    // Theory up to 6...a6 (five games), 7.a4 three, 7...h6 none before 2024: the novelty.
    CHECK(f.reached);
    CHECK(f.book_plies == 12);
    CHECK(f.book_games == 5);
    CHECK(f.theory_games == 5);  // the options', for the first comment's words
    REQUIRE(f.novelty);
    CHECK(*f.novelty == 13);
    REQUIRE(f.notes.size() == 2);
    // 5.d4 by the strongest game, cut after six plies, named at its end; the club games that followed are not.
    const auto* d = noteAt(f, 8);
    REQUIRE(d);
    CHECK(d->kind == EarlierNote::Kind::Departure);
    CHECK(joined(d->game.sans) == "d4 exd4 cxd4 Bb4+ Bd2 Bxd2+");
    CHECK(earlierLabel(d->game) == "Sorel – Vidal, 2020, 1-0");
    // At the novelty, the newest game that had reached the position, whatever its strength.
    const auto* last = noteAt(f, 13);
    REQUIRE(last);
    CHECK(last->kind == EarlierNote::Kind::LastKnown);
    CHECK(joined(last->game.sans) == "Ba7 Re1 O-O");
    CHECK(earlierLabel(last->game) == "Brun – Okafor, 2023, ½-½");

    EarlierWords words;
    words.bases  = {"Club"};
    const auto w = writeEarlierGames(tree, false, f, words);
    CHECK(w.references == 2);
    CHECK(w.novelty);
    REQUIRE(tree.variations.size() == 2);
    const auto& v = tree.variations[0];
    CHECK(v.parent == -1);
    CHECK(v.from == 8);
    REQUIRE(v.moves.size() == 6);
    CHECK(v.moves.front().san == "d4");
    CHECK(v.moves.back().notes.after == "Sorel – Vidal, 2020, 1-0");
    // Its players link to the game (#185): a click opens it.
    REQUIRE(v.moves.back().notes.commands.size() == 1);
    const auto link = study::readGameLink(v.moves.back().notes.commands.front());
    REQUIRE(link);
    CHECK(link->label == "Sorel – Vidal, 2020, 1-0");
    CHECK(link->database == "Club");
    CHECK(link->number == 0);
    CHECK(link->white == "Sorel, Anna");
    CHECK(link->date == "2020.03.01");
    CHECK(link->ply == 8);
    CHECK(tree.variations[1].from == 13);
    CHECK(tree.variations[1].moves.back().notes.after == "Brun – Okafor, 2023, ½-½: the last game known here");
    const auto& nags = tree.main.moves[13].notes.nags;
    CHECK(std::count(nags.begin(), nags.end(), NAG_NOVELTY) == 1);

    // Written again: nothing new, N not twice, the references there already counted.
    const auto again = writeEarlierGames(tree, false, f, words);
    CHECK(again.references == 0);
    CHECK(again.already == 2);
    CHECK_FALSE(again.novelty);
    CHECK(tree.variations.size() == 2);
    CHECK(std::count(nags.begin(), nags.end(), NAG_NOVELTY) == 1);

    // A shorter reference.
    auto o  = optionsFor(tree);
    o.plies = 2;
    CHECK(joined(noteAt(findEarlierGames(tree.main, false, bases, o), 8)->game.sans) == "d4 exd4");
}

TEST_CASE("earlier games: only a game stronger than the game, and only the strongest at a move") {
    auto games = GAMES;
    // A game nearly as strong that left at the same move: the strongest alone is written.
    games.push_back({"Duval, Rene", "Ekberg, Nils", 2600, 2600, "2021.01.01", "1-0",
                     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. Ng5 O-O"});
    const Base base("earlier-strongest", games);
    const std::vector bases{base.reference()};
    const auto tree = gameOf();
    auto o          = optionsFor(tree);
    auto f          = findEarlierGames(tree.main, false, bases, o);
    REQUIRE(noteAt(f, 8));
    CHECK(noteAt(f, 8)->game.white == "Sorel");
    CHECK(std::count_if(f.notes.begin(), f.notes.end(), [](const EarlierNote& n) { return n.ply == 8; }) == 1);
    // A game rated above every earlier one: no departure, the last game known still at the novelty.
    o.rating = 2750;
    f        = findEarlierGames(tree.main, false, bases, o);
    REQUIRE(f.notes.size() == 1);
    CHECK(f.notes[0].kind == EarlierNote::Kind::LastKnown);
    // A game without ratings: any earlier game is stronger.
    o.rating = 0;
    CHECK(findEarlierGames(tree.main, false, bases, o).notes.size() == 2);
}

TEST_CASE("earlier games: later games, the game itself and its copies do not count") {
    const Base base("earlier-dates", GAMES);
    const std::vector bases{base.reference()};
    // Without its date, every game counts: the later game and the copy played 7...h6, so nothing is new, and the
    // later game, the strongest, departs nowhere but leads the line.
    auto tree = gameOf("????.??.??");
    auto o    = optionsFor(tree);
    // The copy (the same players and length) is left out without a date; the later game still counts.
    auto f = findEarlierGames(tree.main, false, bases, o);
    CHECK_FALSE(f.novelty);
    CHECK(f.to_end);
    CHECK(f.at_end == 1);  // the later game alone, not the copy
    // The game's own record left out too: the same.
    o.itself = {{0, 14}};
    f        = findEarlierGames(tree.main, false, bases, o);
    CHECK(f.at_end == 1);
    // A same-year game that alone played the novelty is taken for a copy of the game (theoryOf's rule).
    auto copy   = GAMES;
    copy.back() = {"Copy, White",
                   "Copy, Black",
                   2000,
                   2000,
                   "2024.01.02",
                   "1-0",
                   "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6 7. a4 h6 8. Re1"};
    const Base copies("earlier-copies", copy);
    const std::vector copy_bases{copies.reference()};
    tree = gameOf();
    f    = findEarlierGames(tree.main, false, copy_bases, optionsFor(tree));
    REQUIRE(f.novelty);
    CHECK(*f.novelty == 13);
    // Within the year the game's date is not known to be later: a game of 2024 without a month is not counted.
    tree = gameOf("2024.??.??");
    f    = findEarlierGames(tree.main, false, copy_bases, optionsFor(tree));
    REQUIRE(f.novelty);
    CHECK(*f.novelty == 13);
}

TEST_CASE("earlier games: a departure only where another move was played more often than the game's") {
    // 2.c4, the game's move, most played (6 games) and the strongest game's 2.Nf3 left out; 3.Nc3 and 3.Nf3 tied
    // (3 games each), nothing either; 4.Bg5 played once and 4.cxd5 twice: the strongest game of 4.cxd5 shown.
    const std::vector<Played> games = {
        {"Abel, Ada", "Berg, Bo", 2700, 2700, "2019.01.01", "1-0", "1. d4 d5 2. Nf3 Nf6 3. g3 e6"},
        {"Cruz, Cy", "Dahl, Di", 2650, 2650, "2019.02.01", "1-0", "1. d4 d5 2. c4 e6 3. Nf3 Nf6 4. g3 Be7"},
        {"Egan, Ed", "Falk, Fe", 2300, 2300, "2019.03.01", "0-1", "1. d4 d5 2. c4 e6 3. Nf3 Be7"},
        {"Gil, Gus", "Holm, Hu", 2000, 2000, "2019.04.01", "1-0", "1. d4 d5 2. c4 e6 3. Nf3 c5"},
        {"Ivar, Io", "Juel, Jo", 2600, 2600, "2019.05.01", "1-0",
         "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. cxd5 exd5 5. Bg5 c6 6. e3 Bf5"},
        {"Kemp, Ki", "Lund, Lu", 2200, 2200, "2019.06.01", "0-1", "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. cxd5 exd5"},
        {"Moss, Mo", "Nolan, Ny", 2100, 2100, "2019.07.01", "1-0", "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7 5. Nf3"},
    };
    const Base base("earlier-most-played", games);
    const std::vector bases{base.reference()};
    auto read = study::readPgnGame(
        "[Date \"2024.05.10\"]\n[WhiteElo \"2000\"]\n[BlackElo \"2000\"]\n\n1. d4 d5 2. c4 e6 "
        "3. Nc3 Nf6 4. Bg5 Be7 5. e3 O-O 1-0\n");
    REQUIRE(read.tree);
    const auto& game = read.tree->main;
    auto o           = optionsFor(*read.tree);
    auto f           = findEarlierGames(game, false, bases, o);
    REQUIRE(f.notes.size() == 2);
    CHECK(f.notes[0].kind == EarlierNote::Kind::Departure);
    CHECK(f.notes[0].ply == 6);
    CHECK(joined(f.notes[0].game.sans) == "cxd5 exd5 Bg5 c6 e3 Bf5");
    CHECK(earlierLabel(f.notes[0].game) == "Ivar – Juel, 2019, 1-0");
    CHECK(f.notes[1].kind == EarlierNote::Kind::LastKnown);  // the novelty's, as before
    CHECK(f.notes[1].ply == 8);

    // Lichess's masters counted with the databases, each move once: one more 3.Nf3 breaks the tie, five more 4.Bg5
    // make the game's move the most played.
    std::vector<std::string> fens;
    for (std::size_t i = 0; i <= game.moves.size(); ++i)
        fens.push_back(boardAt(game, false, static_cast<int>(i)).getFen());
    OuterSource outer;
    outer.name = "Masters";
    outer.at   = [&](const std::string& fen) -> std::optional<OuterAnswer> {
        OuterAnswer a;
        if (fen == fens[4]) {
            a.games = 1;
            a.moves = {{"g1f3", 1}};
        } else if (fen == fens[6]) {
            a.games = 5;
            a.moves = {{"c1g5", 5}};
        }
        return a;
    };
    outer.moves = [](const OuterGame&, const std::string&, std::size_t) { return std::vector<std::string>{}; };
    o.outer     = &outer;
    f           = findEarlierGames(game, false, bases, o);
    REQUIRE(f.notes.size() == 2);
    CHECK(f.notes[0].kind == EarlierNote::Kind::Departure);
    CHECK(f.notes[0].ply == 4);
    CHECK(joined(f.notes[0].game.sans) == "Nf3 Nf6 g3 Be7");  // the strongest game of 3.Nf3, a database's
    CHECK(earlierLabel(f.notes[0].game) == "Cruz – Dahl, 2019, 1-0");
    CHECK(f.notes[1].kind == EarlierNote::Kind::LastKnown);
}

TEST_CASE("earlier games: the games followed, as comments where each stops following") {
    const Base base("earlier-followed", GAMES);
    const std::vector bases{base.reference()};
    auto tree    = gameOf();
    auto o       = optionsFor(tree);
    o.mode       = EarlierMode::Followed;
    const auto f = findEarlierGames(tree.main, false, bases, o);
    // The strongest game followed the line to 4...Nf6; then the newest club game, to 7.a4.
    REQUIRE(f.notes.size() == 2);
    CHECK(f.notes[0].kind == EarlierNote::Kind::SoFar);
    CHECK(f.notes[0].ply == 8);
    CHECK(earlierLabel(f.notes[0].game) == "Sorel – Vidal, 2020, 1-0");
    CHECK(f.notes[1].ply == 13);
    CHECK(earlierLabel(f.notes[1].game) == "Brun – Okafor, 2023, ½-½");
    REQUIRE(f.novelty);
    EarlierWords words;
    words.so_far = "so far: {}";
    const auto w = writeEarlierGames(tree, false, f, words);
    CHECK(w.comments == 2);
    CHECK(w.references == 0);
    CHECK(tree.variations.empty());
    CHECK(tree.main.moves[7].notes.after == "so far: Sorel – Vidal, 2020, 1-0");
    CHECK(tree.main.moves[12].notes.after == "so far: Brun – Okafor, 2023, ½-½");
    CHECK(tree.main.moves[12].notes.commands.size() == 1);
    const auto& nags = tree.main.moves[13].notes.nags;
    CHECK(std::find(nags.begin(), nags.end(), NAG_NOVELTY) != nags.end());
}

TEST_CASE("earlier games: the first comment, plain or in the interface's language, and N an annotation wrote") {
    const Base base("earlier-head", GAMES);
    const std::vector bases{base.reference()};
    auto tree             = gameOf();
    tree.main.pre_comment = "A club game.";
    // Annotate put N there already.
    commentary::toggleNag(tree.main.moves[13].notes.nags, NAG_NOVELTY);
    const auto f = findEarlierGames(tree.main, false, bases, optionsFor(tree));
    EarlierWords words;
    words.head     = "Earlier games of Club: 5 up to 6…a6; the game leaves theory at 7.a4.";
    words.language = "fr";
    auto w         = writeEarlierGames(tree, false, f, words);
    CHECK(w.head);
    CHECK_FALSE(w.novelty);
    CHECK(tree.main.pre_comment == "A club game. Earlier games of Club: 5 up to 6…a6; the game leaves theory at 7.a4.");
    const auto& nags = tree.main.moves[13].notes.nags;
    CHECK(std::count(nags.begin(), nags.end(), NAG_NOVELTY) == 1);
    // A comment with languages marked (#190): the words go to the interface's.
    auto marked             = gameOf();
    marked.main.pre_comment = "";
    marked.main.pre_langs   = {{"en", "A club game."}, {"fr", "Une partie du club."}};
    words.head              = "Parties antérieures de Club : 5 jusqu'à 6…a6.";
    w                       = writeEarlierGames(marked, false, f, words);
    CHECK(w.head);
    CHECK(marked.main.pre_comment.empty());
    CHECK(marked.main.pre_langs[1].text == "Une partie du club. Parties antérieures de Club : 5 jusqu'à 6…a6.");
    // Said already: not again.
    CHECK_FALSE(writeEarlierGames(marked, false, f, words).head);
}

TEST_CASE("earlier games: a variation the game has already, and a position too common for a reference") {
    const Base base("earlier-common", GAMES);
    const std::vector bases{base.reference()};
    auto tree = gameOf();
    // The annotator's own 5.d4 there: the reference is left out, counted as there already.
    auto with = gameOf();
    auto own  = study::readPgnGame("1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 *");
    REQUIRE(own.tree);
    Variation v;
    v.parent = -1;
    v.from   = 8;
    v.moves.push_back(own.tree->main.moves[8]);
    with.variations.push_back(v);
    const auto f = findEarlierGames(with.main, false, bases, optionsFor(with));
    const auto w = writeEarlierGames(with, false, f, EarlierWords{});
    CHECK(w.already == 1);
    CHECK(w.references == 1);
    CHECK(with.variations.size() == 2);
    // A tenth of the games at the first position: those reached by more are too common (here more than one game).
    auto o         = optionsFor(tree);
    o.common_share = 10;
    const auto few = findEarlierGames(tree.main, false, bases, o);
    CHECK(few.skipped > 0);
    CHECK(std::none_of(few.notes.begin(), few.notes.end(),
                       [](const EarlierNote& n) { return n.kind == EarlierNote::Kind::Departure; }));
    // Without a tree, the games are searched for and followed: the same findings.
    const std::vector searched{base.reference("Club", false)};
    const auto s = findEarlierGames(tree.main, false, searched, optionsFor(tree));
    CHECK(s.book_plies == 12);
    REQUIRE(s.novelty);
    CHECK(*s.novelty == 13);
    CHECK(s.notes.size() == 2);
}

TEST_CASE("earlier games: another source asked position by position, and a cancel") {
    // A source that knows one strong game leaving the line at 2...Nf6, and nothing past 3.Bc4.
    std::vector<std::string> asked;
    OuterSource outer;
    outer.name = "Masters";
    outer.at   = [&](const std::string& fen) -> std::optional<OuterAnswer> {
        asked.push_back(fen);
        OuterAnswer a;
        switch (asked.size()) {
            case 1:
                a.games = 10;
                a.moves = {{"e2e4", 10}};
                break;
            case 2:
                a.games = 10;
                a.moves = {{"e7e5", 10}};
                break;
            case 3:
                a.games = 10;
                a.moves = {{"g1f3", 10}};
                break;
            case 4:
                a.games = 10;
                a.moves = {{"g8f6", 9}, {"b8c6", 1}};
                a.games_listed.push_back({"abc", "Master, One", "Master, Two", 2010, 5, 2750, '1', "g8f6"});
                break;
            case 5:  // the one game of 2...Nc6 played 3.Bb5
                a.games = 1;
                a.moves = {{"f1b5", 1}};
                break;
            default:
                break;
        }
        return a;
    };
    outer.moves = [](const OuterGame& g, const std::string&, std::size_t plies) {
        CHECK(g.id == "abc");
        CHECK(plies == 6);
        return std::vector<std::string>{"g8f6", "f3e5", "d7d6"};
    };
    auto tree = gameOf();
    auto o    = optionsFor(tree);
    o.outer   = &outer;
    std::atomic<uint64_t> requests{0};
    o.asked = &requests;
    const std::vector<ReferenceBase> none;
    const auto f = findEarlierGames(tree.main, false, none, o);
    CHECK(f.asked == 6);  // five positions, and the game's moves
    CHECK(asked.size() == 5);
    CHECK(requests == 6);
    REQUIRE(f.notes.size() == 1);
    CHECK(f.notes[0].ply == 3);
    CHECK_FALSE(f.notes[0].game.base);
    CHECK(joined(f.notes[0].game.sans) == "Nf6 Nxe5 d6");
    CHECK(earlierLabel(f.notes[0].game) == "Master – Master, 2010, 1-0");
    REQUIRE(f.novelty);
    CHECK(*f.novelty == 4);  // 3.Bc4: a position none of its games reached after it
    // Cancelled: the walk stops at once.
    std::atomic<bool> stop{true};
    o.cancel = &stop;
    CHECK(findEarlierGames(tree.main, false, none, o).cancelled);
}
