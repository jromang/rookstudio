#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/opening_catalogue.hpp>
#include <study/opening_names.hpp>
#include <study/scan_board.hpp>
#include <study/tree.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;

namespace {

// Lichess's table as the program embeds it (commentary/data/openings.tsv).
const OpeningNames& table() {
    static const OpeningNames names([] {
        std::ifstream in(sourcePath() / "commentary" / "data" / "openings.tsv", std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    }());
    return names;
}

const OpeningCatalogue& catalogue() {
    static const OpeningCatalogue made(table());
    return made;
}

const CatalogueFamily& family(const std::string& name) {
    const auto& families = catalogue().families();
    const auto it =
        std::find_if(families.begin(), families.end(), [&](const CatalogueFamily& f) { return f.name == name; });
    REQUIRE_MESSAGE(it != families.end(), name);
    return *it;
}

// A family's variation by its whole name and its first line's length (two lines may have one name).
const CatalogueVariation& variation(const CatalogueFamily& f, const std::string& name, std::size_t plies = 0) {
    const auto& names = catalogue().names();
    const auto it     = std::find_if(f.variations.begin(), f.variations.end(), [&](const CatalogueVariation& v) {
        return names[v.entry].name == name && (plies == 0 || names[v.entry].moves.size() == plies);
    });
    REQUIRE_MESSAGE(it != f.variations.end(), name);
    return *it;
}

const std::string& nameOf(const CatalogueFamily& f, int index) {
    REQUIRE(index >= 0);
    return catalogue().names()[f.variations[static_cast<std::size_t>(index)].entry].name;
}

std::vector<chess::Move> movesOf(const std::vector<std::string>& line) {
    chess::Board board;
    std::vector<chess::Move> moves;
    for (const auto& san : line) {
        moves.push_back(chess::uci::parseSan(board, san));
        board.makeMove(moves.back());
    }
    return moves;
}

// The variations of the catalogue a query finds, by their whole names.
std::set<std::string> found(const std::string& text) {
    const auto q = catalogueQuery(text);
    std::set<std::string> out;
    for (const auto& f : catalogue().families())
        for (const auto& v : f.variations)
            if (matches(catalogue(), v, q)) out.insert(catalogue().names()[v.entry].name);
    return out;
}

TreeBase treeBase(const std::string& name, const std::vector<Spec>& specs) {
    auto db = database(name, make(specs));
    TreeProgress progress;
    std::atomic<bool> cancel{false};
    const auto built = buildTree(*db, *db->snapshot(), {}, progress, cancel);
    REQUIRE_MESSAGE(built.error.empty(), built.error);
    return {db->snapshot(), Tree::open(db->folder())};
}

}  // namespace

TEST_CASE("opening catalogue: every line of the table in one variation, families by their names") {
    const auto& c     = catalogue();
    const auto& names = c.names();
    REQUIRE(names.size() > 3800);
    std::size_t lines = 0, variations = 0;
    std::set<std::string> family_names;
    for (std::size_t f = 0; f < c.families().size(); ++f) {
        const auto& fam = c.families()[f];
        CAPTURE(fam.name);
        CHECK(family_names.insert(fam.name).second);
        // The most variations first.
        if (f > 0) CHECK(c.families()[f - 1].variations.size() >= fam.variations.size());
        for (std::size_t v = 0; v < fam.variations.size(); ++v) {
            const auto& var   = fam.variations[v];
            const auto& first = names[var.entry];
            CAPTURE(first.name);
            CHECK(catalogueFamily(first.name) == fam.name);
            CHECK(c.place(var.entry) == OpeningCatalogue::Place{f, v});
            ++lines;
            ++variations;
            // Its first line is its shortest; those it keeps have its name.
            for (const auto k : var.kept) {
                CHECK(names[k].name == first.name);
                CHECK(names[k].moves.size() >= first.moves.size());
                CHECK(c.place(k) == OpeningCatalogue::Place{f, v});
                ++lines;
            }
            // After its parent, and its parent's first line starts its own.
            if (var.parent >= 0) {
                REQUIRE(static_cast<std::size_t>(var.parent) < v);
                const auto& parent = fam.variations[static_cast<std::size_t>(var.parent)];
                CHECK(var.depth == parent.depth + 1);
                const auto& above = names[parent.entry].moves;
                CHECK(var.from == above.size());
                REQUIRE(above.size() < first.moves.size());
                CHECK(std::equal(above.begin(), above.end(), first.moves.begin()));
            } else {
                CHECK(var.depth == 0);
                CHECK(var.from == 0);
            }
            CHECK_FALSE(var.shown.empty());
        }
    }
    CHECK(lines == names.size());
    CHECK(variations == c.variations());
    CHECK(c.variations('A') + c.variations('B') + c.variations('C') + c.variations('D') + c.variations('E') ==
          c.variations());
    // A family is the name up to its first colon or comma.
    CHECK(catalogueFamily("King's Indian Attack, with Bf5") == "King's Indian Attack");
    CHECK(catalogueFamily("French Defense: Advance Variation, Paulsen Attack") == "French Defense");
    CHECK(catalogueFamily("Ruy Lopez") == "Ruy Lopez");
    CHECK(family("King's Indian Attack").letters == 1);   // A07, A08
    CHECK(family("English Opening").letters == (1 | 4));  // A10 to A39, and a line the table codes C
}

TEST_CASE("opening catalogue: the French Defense, each variation under the one its moves start from") {
    const auto& names  = catalogue().names();
    const auto& french = family("French Defense");
    CHECK(french.first_eco == "C00");
    CHECK(french.last_eco == "C19");
    CHECK(french.letters == 4);
    // Its top: 1. e4 e6, with 2. d4 d5 that keeps its name.
    const auto& top = french.variations.front();
    CHECK(names[top.entry].name == "French Defense");
    CHECK(names[top.entry].moves == std::vector<std::string>{"e4", "e6"});
    CHECK(top.parent == -1);
    CHECK(top.shown == "French Defense");
    REQUIRE(top.kept.size() == 1);
    CHECK(names[top.kept[0]].moves == std::vector<std::string>{"e4", "e6", "d4", "d5"});

    // The Advance Variation under it, after 2... d5: its 3... c5, 4. c3 and 4... Nc6 kept, its systems under it.
    const auto& advance = variation(french, "French Defense: Advance Variation");
    CHECK(advance.depth == 1);
    CHECK(nameOf(french, advance.parent) == "French Defense");
    CHECK(advance.shown == "Advance Variation");
    CHECK(advance.from == 2);
    CHECK(advance.kept.size() == 3);
    const auto& nimzowitsch = variation(french, "French Defense: Advance Variation, Nimzowitsch System");
    CHECK(nameOf(french, nimzowitsch.parent) == "French Defense: Advance Variation");
    CHECK(nimzowitsch.depth == 2);
    CHECK(nimzowitsch.shown == "Nimzowitsch System");
    CHECK(nimzowitsch.from == 5);  // "3… c5 4. Nf3" after 1. e4 e6 2. d4 d5 3. e5
    const auto& paulsen = variation(french, "French Defense: Advance Variation, Paulsen Attack");
    CHECK(paulsen.depth == 2);
    // The Milner-Barry Gambit under the Paulsen Attack (5. Nf3), its name said under it.
    const auto& milner = variation(french, "French Defense: Advance Variation, Milner-Barry Gambit");
    CHECK(nameOf(french, milner.parent) == "French Defense: Advance Variation, Paulsen Attack");
    CHECK(milner.depth == 3);
    CHECK(milner.shown == "Milner-Barry Gambit");
    CHECK(milner.from == 9);
    const auto& euwe = variation(french, "French Defense: Advance Variation, Euwe Variation");
    CHECK(euwe.shown == "Euwe Variation");
    // The Exchange and the Paulsen Variation at the first level; the Classical and the Winawer under the Paulsen
    // Variation (3. Nc3).
    CHECK(variation(french, "French Defense: Exchange Variation", 5).depth == 1);
    const auto& paulsen_variation = variation(french, "French Defense: Paulsen Variation");
    CHECK(paulsen_variation.depth == 1);
    CHECK(nameOf(french, variation(french, "French Defense: Classical Variation", 6).parent) ==
          "French Defense: Paulsen Variation");
    CHECK(nameOf(french, variation(french, "French Defense: Winawer Variation", 6).parent) ==
          "French Defense: Paulsen Variation");
    // The Normal Variation (2. d4) keeps Black's other second moves.
    CHECK(nameOf(french, variation(french, "French Defense: St. George Defense").parent) ==
          "French Defense: Normal Variation");

    // Siblings by their codes, then their lengths, then their names: the C00 moves after 1... e6 first, then 2... d5's.
    std::vector<std::string> tops;
    for (const auto& v : french.variations)
        if (v.parent == 0) tops.push_back(names[v.entry].eco + " " + v.shown);
    REQUIRE(tops.size() > 10);
    CHECK(std::is_sorted(tops.begin(), tops.end(),
                         [](const std::string& a, const std::string& b) { return a.substr(0, 3) < b.substr(0, 3); }));
    const auto at = [&](const std::string& s) { return std::find(tops.begin(), tops.end(), s) - tops.begin(); };
    CHECK(at("C00 Knight Variation") < at("C00 Alapin Gambit"));  // 2. Nf3 before 2. d4 d5 3. Be3
    CHECK(at("C01 Exchange Variation") < at("C02 Advance Variation"));
    CHECK(at("C02 Advance Variation") < at("C10 Paulsen Variation"));
}

TEST_CASE("opening catalogue: a name shown under its parent's, a top's after its family") {
    const char* tsv =
        "eco\tname\tpgn\n"
        "D00\tQueen's Pawn Game\t1. d4 d5\n"
        "D05\tQueen's Pawn Game: Colle System\t1. Nf3 d5 2. d4 Nf6 3. e3\n"
        "D05\tQueen's Pawn Game: Colle System, Anti-Colle\t1. Nf3 d5 2. d4 Nf6 3. e3 Bf5\n"
        "A07\tKing's Indian Attack\t1. Nf3 d5 2. g3\n"
        "A07\tKing's Indian Attack, with Bf5\t1. Nf3 d5 2. g3 Bf5\n"
        "C11\tFrench Defense: Classical Variation\t1. e4 e6 2. d4 d5 3. Nc3 Nf6\n"
        "C11\tFrench Defense: Classical Variation, Delayed Exchange Variation\t1. e4 e6 2. d4 d5 3. Nc3 Nf6 4. exd5\n"
        "C01\tFrench Defense: Exchange Variation, Svenonius Variation\t1. e4 e6 2. d4 d5 3. Nc3 Nf6 4. exd5 exd5 5. "
        "Bg5\n";
    const OpeningNames names(tsv);
    const OpeningCatalogue c(names);
    const auto find = [&](const std::string& name) -> const CatalogueVariation& {
        const auto place = c.find(name);
        REQUIRE_MESSAGE(place, name);
        return c.at(*place);
    };
    // Two tops of a family that has no line of its own name at the start of both.
    CHECK(find("Queen's Pawn Game").shown == "Queen's Pawn Game");
    CHECK(find("Queen's Pawn Game: Colle System").shown == "Colle System");
    CHECK(find("Queen's Pawn Game: Colle System").depth == 0);
    CHECK(find("Queen's Pawn Game: Colle System, Anti-Colle").shown == "Anti-Colle");
    CHECK(find("King's Indian Attack, with Bf5").shown == "with Bf5");
    // Under a variation of another name: what it shares with it left out, the rest said.
    CHECK(find("French Defense: Classical Variation, Delayed Exchange Variation").shown ==
          "Delayed Exchange Variation");
    CHECK(find("French Defense: Exchange Variation, Svenonius Variation").shown ==
          "Exchange Variation, Svenonius Variation");
    CHECK_FALSE(c.find("Sicilian Defense"));
    // The families with the most variations first.
    REQUIRE(c.families().size() == 3);
    CHECK(c.families()[0].name == "French Defense");
    CHECK(c.families()[1].name == "Queen's Pawn Game");
    CHECK(c.families()[2].name == "King's Indian Attack");
}

TEST_CASE("opening catalogue: what is typed read as words, ECO codes and moves") {
    auto q = catalogueQuery("French  Milner-Barry");
    CHECK(q.words == std::vector<std::string>{"french", "milner-barry"});
    CHECK(q.moves.empty());
    // Apostrophes and accents left out.
    CHECK(catalogueQuery("Queen’s Grünfeld Kotrč Petronić").words ==
          std::vector<std::string>{"queens", "grunfeld", "kotrc", "petronic"});
    // Moves from the start, numbered or not.
    q = catalogueQuery("1.e4 e6 2. d4 d5 3.e5");
    CHECK(q.moves == std::vector<std::string>{"e4", "e6", "d4", "d5", "e5"});
    CHECK(q.ply == 0);
    q = catalogueQuery("e4 c5 Nf3");
    CHECK(q.ply == 0);
    // Moves where their number puts them.
    q = catalogueQuery("3…c5 4.Nf3");
    CHECK(q.moves == std::vector<std::string>{"c5", "Nf3"});
    CHECK(q.ply == 5);
    CHECK(catalogueQuery("6. Bd3").ply == 10);
    CHECK(catalogueQuery("5... Qb6").ply == 9);
    // Anywhere when they are not legal from the start; the checks and symbols left out; castling with zeros.
    q = catalogueQuery("Sicilian Bb5+ 0-0!?");
    CHECK(q.words == std::vector<std::string>{"sicilian"});
    CHECK(q.moves == std::vector<std::string>{"Bb5", "O-O"});
    CHECK(q.ply == -1);
    // ECO codes and their starts.
    q = catalogueQuery("c02 B9 E10");
    CHECK(q.ecos == std::vector<std::string>{"C02", "B9", "E10"});
    CHECK(q.words.empty());
    CHECK(catalogueQuery("  ").empty());
    // A number before a word is no move's.
    q = catalogueQuery("3. Advance e5");
    CHECK(q.words == std::vector<std::string>{"advance"});
    CHECK(q.ply == -1);
}

TEST_CASE("opening catalogue: the search finds a name, a code, the moves of any line a variation keeps") {
    // A name, whatever its letters' case and accents.
    const auto milner = found("milner");
    CHECK(milner.count("French Defense: Advance Variation, Milner-Barry Gambit") == 1);
    CHECK(milner.count("French Defense: Advance Variation, Milner-Barry Gambit, Hector Variation") == 1);
    CHECK(std::all_of(milner.begin(), milner.end(), [](const std::string& n) { return n.find("Milner") != n.npos; }));
    CHECK(found("queens gambit declined orthodox").count("Queen's Gambit Declined: Orthodox Defense") == 1);
    CHECK(found("mieses-kotrc").count("Scandinavian Defense: Mieses-Kotrč Variation") == 1);
    CHECK(found("najdorf petronic").count("Sicilian Defense: Najdorf Variation, Petronić Attack") == 1);
    // A code.
    const auto c02 = found("C02 paulsen");
    CHECK(c02 == std::set<std::string>{"French Defense: Advance Variation, Paulsen Attack"});
    // Moves from the start: the variation whose line has them, or one it keeps (the French Defense keeps 2... d5).
    CHECK(found("1. e4 e6 2. d4 d5 3. e5").count("French Defense: Advance Variation") == 1);
    const auto d5 = found("e4 e6 d4 d5");
    CHECK(d5.count("French Defense") == 1);
    CHECK(d5.count("Sicilian Defense") == 0);
    // Numbered: where they are played; any of the lines the Advance Variation keeps plays 3... c5 4. c3.
    const auto c3 = found("3…c5 4.c3");
    CHECK(c3.count("French Defense: Advance Variation") == 1);
    CHECK(c3.count("French Defense: Advance Variation, Paulsen Attack") == 1);
    CHECK(c3.count("French Defense: Advance Variation, Nimzowitsch System") == 0);
    // Words and moves anywhere: the Sicilian's lines with Bb5.
    const auto rossolimo = found("sicilian Bb5");
    CHECK(rossolimo.count("Sicilian Defense: Nyezhmetdinov-Rossolimo Attack") == 1);
    CHECK(std::all_of(rossolimo.begin(), rossolimo.end(),
                      [](const std::string& n) { return n.starts_with("Sicilian Defense"); }));
    CHECK(found("nothing-like-this").empty());
}

TEST_CASE("opening catalogue: each line's games in each database's tree") {
    std::vector<Spec> first, second;
    for (int i = 0; i < 6; ++i) first.push_back({"1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Bd3", '1'});
    for (int i = 0; i < 3; ++i) first.push_back({"1. e4 e6 2. d4 d5 3. Nc3 Bb4", '0'});
    first.push_back({"1. e4 e6 2. d4 d5 3. Nd2", '='});  // a single game: the tree keeps no position of its own
    for (int i = 0; i < 4; ++i) second.push_back({"1. d4 e6 2. e4 d5 3. e5 c5", '1'});  // the Advance, transposed
    const auto bases = std::vector<TreeBase>{treeBase("catalogue-first", first), treeBase("catalogue-second", second)};
    const auto& c    = catalogue();
    std::atomic<bool> cancel{false};
    const auto games = catalogueGames(c, bases, cancel);
    REQUIRE(games.size() == 2);
    REQUIRE(games[0].size() == c.names().size());
    const auto count = [&](std::size_t base, const std::string& name, std::size_t plies) {
        const auto& f = family(std::string(catalogueFamily(name)));
        return games[base][variation(f, name, plies).entry];
    };
    CHECK(count(0, "French Defense", 2) == 10);
    CHECK(count(0, "French Defense: Advance Variation", 5) == 6);
    CHECK(count(0, "French Defense: Advance Variation, Milner-Barry Gambit", 11) == 6);
    CHECK(count(0, "French Defense: Winawer Variation", 6) == 3);
    CHECK(count(0, "French Defense: Tarrasch Variation", 5) == 0);
    CHECK(count(0, "Sicilian Defense", 2) == 0);
    // The second database reaches the Advance Variation by another order: its position counted, not its first moves.
    CHECK(count(1, "French Defense: Advance Variation", 5) == 4);
    CHECK(count(1, "French Defense", 2) == 0);
    // Cancelled: nothing.
    cancel = true;
    CHECK(catalogueGames(c, bases, cancel).empty());
    // No base, no tree: nothing counted.
    cancel = false;
    CHECK(catalogueGames(c, {}, cancel).empty());
    const auto without = catalogueGames(c, {TreeBase{bases[0].snapshot, nullptr}}, cancel);
    REQUIRE(without.size() == 1);
    CHECK(std::all_of(without[0].begin(), without[0].end(), [](uint64_t n) { return n == 0; }));
}

TEST_CASE("opening catalogue: a line's opening, the last position on the way the table names") {
    const auto& names = table();
    const auto named  = [&](const std::vector<std::string>& line) -> std::string {
        const auto n = lastNamed(names, movesOf(line));
        return n ? names[*n].name : std::string();
    };
    CHECK(named({}).empty());
    CHECK(named({"e4"}) == "King's Pawn Game");
    CHECK(named({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "Bd3"}) ==
          "French Defense: Advance Variation, Milner-Barry Gambit");
    // Out of the table, the last name stays.
    CHECK(named({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "Bd3", "Bd7", "dxc5"}) ==
          "French Defense: Advance Variation, Milner-Barry Gambit");
    // A transposition: 1. d4 e6 2. e4 d5 is the French Defense.
    CHECK(named({"d4", "e6", "e4", "d5"}) == "French Defense");
}
