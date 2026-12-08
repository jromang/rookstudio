// A Polyglot book edited by hand (#181): read whole, changed and taken back, a branch removed, pruned, merged, a line
// added, written again with the version before kept beside it.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <set>

#include <chess.hpp>

#include <tour/pgn_book.hpp>
#include <tour/polyglot.hpp>
#include <tour/polyglot_edit.hpp>

#include "polyglot_writer.hpp"
#include "test_support.hpp"

using namespace fcg::tour;
using fcg::test::polyglotKey;
namespace fs = std::filesystem;

namespace {

uint16_t code(const std::string& uci) { return fcg::test::polyglotMove(uci); }

// The board after `line` (UCI moves from the start), its key the book's.
chess::Board after(const std::string& line) {
    chess::Board board;
    std::istringstream in(line);
    for (std::string uci; in >> uci;) playForBook(board, chess::uci::uciToMove(board, uci));
    return board;
}

chess::Move moveAt(const std::string& line, const std::string& uci) { return chess::uci::uciToMove(after(line), uci); }

// Two lines that meet: 1. e4 e5 2. Nf3 Nc6 3. Bb5, and 1. Nf3 Nc6 2. e4 e5, which comes to the position after 2...Nc6
// of the first; 1. d4 d5 on its own.
std::vector<PolyglotEntry> twoLines() {
    return {{polyglotKey(""), code("e2e4"), 40, 0},
            {polyglotKey(""), code("g1f3"), 20, 0},
            {polyglotKey(""), code("d2d4"), 10, 0},
            {polyglotKey("e2e4"), code("e7e5"), 30, 0},
            {polyglotKey("e2e4 e7e5"), code("g1f3"), 25, 0},
            {polyglotKey("e2e4 e7e5 g1f3"), code("b8c6"), 25, 0},
            {polyglotKey("e2e4 e7e5 g1f3 b8c6"), code("f1b5"), 12, 0},
            {polyglotKey("g1f3"), code("b8c6"), 8, 0},
            {polyglotKey("g1f3 b8c6"), code("e2e4"), 8, 0},
            {polyglotKey("g1f3 b8c6 e2e4"), code("e7e5"), 8, 0},
            {polyglotKey("d2d4"), code("d7d5"), 9, 0}};
}

std::set<std::pair<uint64_t, uint16_t>> keysOf(const std::vector<EntryEdit>& edits) {
    std::set<std::pair<uint64_t, uint16_t>> out;
    for (const auto& e : edits) out.insert({e.key, e.move});
    return out;
}

}  // namespace

TEST_CASE("Polyglot edit: a book read whole keeps each entry's learn field, and written back reads the same") {
    const fcg::test::ScratchDir dir("polyglot-edit-read");
    const auto file  = dir / "book.bin";
    auto entries     = twoLines();
    entries[0].learn = 0x01020304;
    entries[5].learn = 0xfffffffe;
    writePolyglotBook(file, entries);

    const auto read = readPolyglotEntries(file);
    REQUIRE(read.size() == entries.size());
    CHECK(std::is_sorted(read.begin(), read.end(), [](const auto& a, const auto& b) { return a.key < b.key; }));
    std::size_t learnt = 0;
    for (const auto& e : read) {
        if (e.key == polyglotKey("") && e.move == code("e2e4")) {
            CHECK(e.learn == 0x01020304u);
            ++learnt;
        }
        if (e.key == polyglotKey("e2e4 e7e5 g1f3")) {
            CHECK(e.learn == 0xfffffffeu);
            ++learnt;
        }
    }
    CHECK(learnt == 2);

    // Written again as it was read: the same bytes.
    const auto again = dir / "again.bin";
    writePolyglotBook(again, read);
    std::ifstream a(file, std::ios::binary), b(again, std::ios::binary);
    const std::string one((std::istreambuf_iterator<char>(a)), {}), two((std::istreambuf_iterator<char>(b)), {});
    CHECK(one == two);

    CHECK_THROWS_WITH_AS((void)readPolyglotEntries(dir / "none.bin"), doctest::Contains("cannot read"),
                         std::runtime_error);
    std::ofstream(dir / "odd.bin", std::ios::binary) << "not a book";
    CHECK_THROWS_WITH_AS((void)readPolyglotEntries(dir / "odd.bin"), doctest::Contains("no Polyglot book"),
                         std::runtime_error);
}

TEST_CASE("Polyglot edit: a weight typed, main, never and a move added, each taken back whole") {
    EditedBook book(twoLines());
    const auto start = polyglotKey("");

    // Typed: 40 to 55; the same weight again changes nothing.
    auto typed = weightEdit(book, start, code("e2e4"), 55);
    REQUIRE(typed.size() == 1);
    CHECK(*typed[0].before == 40);
    CHECK(*typed[0].after == 55);
    CHECK(weightEdit(book, start, code("g1f3"), 20).empty());
    book.apply(typed);
    CHECK(book.find(start, code("e2e4"))->weight == 55);
    book.undo(typed);
    CHECK(book.find(start, code("e2e4"))->weight == 40);

    // Main: twice the next one, at least its own, 65535 at most; 1 for a move alone.
    CHECK(mainWeight(book.at(start), code("g1f3")) == 80);
    CHECK(mainWeight(book.at(start), code("e2e4")) == 40);  // twice 20 is its own already
    CHECK(mainWeight(book.at(polyglotKey("d2d4")), code("d7d5")) == 9);
    const std::vector<PolyglotEntry> heavy = {{1, 1, 40000, 0}, {1, 2, 100, 0}};
    CHECK(mainWeight(heavy, 2) == 65535);
    const std::vector<PolyglotEntry> alone = {{1, 1, 0, 0}};
    CHECK(mainWeight(alone, 1) == 1);

    // Never: 0, kept in the book, and left out of play.
    const fcg::test::ScratchDir dir("polyglot-edit-never");
    auto never = weightEdit(book, start, code("e2e4"), 0);
    book.apply(never);
    REQUIRE(book.find(start, code("e2e4")) != nullptr);
    CHECK(book.find(start, code("e2e4"))->weight == 0);
    writePolyglotBook(dir / "never.bin", book.entries());
    PolyglotBook played(dir / "never.bin");
    std::set<std::string> moves;
    for (const auto& c : played.moves(chess::Board())) moves.insert(chess::uci::moveToUci(c.move));
    CHECK(moves == std::set<std::string>{"g1f3", "d2d4"});
    CHECK(readPolyglotEntries(dir / "never.bin").size() == twoLines().size());

    // A move the position does not have: added after the others, taken back.
    auto added = weightEdit(book, start, code("c2c4"), 5);
    REQUIRE(added.size() == 1);
    CHECK_FALSE(added[0].before);
    book.apply(added);
    REQUIRE(book.at(start).size() == 4);
    CHECK(book.at(start).back().move == code("c2c4"));
    book.undo(added);
    book.undo(never);
    CHECK(book.entries().size() == twoLines().size());
    CHECK(book.find(start, code("e2e4"))->weight == 40);
    CHECK(book.positions() == 9);
}

TEST_CASE(
    "Polyglot edit: a branch removed takes the positions only reached through it, not those another line reaches") {
    EditedBook book(twoLines());
    const auto edits = removeBranch(book, chess::Board(), moveAt("", "e2e4"));
    // 1. e4, and the positions after 1. e4, 1. e4 e5 and 1. e4 e5 2. Nf3; but 2...Nc6 3. Bb5 stays: 1. Nf3 Nc6 2. e4 e5
    // comes to its position.
    const std::set<std::pair<uint64_t, uint16_t>> gone = {{polyglotKey(""), code("e2e4")},
                                                          {polyglotKey("e2e4"), code("e7e5")},
                                                          {polyglotKey("e2e4 e7e5"), code("g1f3")},
                                                          {polyglotKey("e2e4 e7e5 g1f3"), code("b8c6")}};
    CHECK(keysOf(edits) == gone);
    for (const auto& e : edits) {
        CHECK(e.before);
        CHECK_FALSE(e.after);
    }
    book.apply(edits);
    CHECK(book.size() == twoLines().size() - 4);
    CHECK(book.find(polyglotKey("e2e4 e7e5 g1f3 b8c6"), code("f1b5")) != nullptr);
    CHECK(book.find(polyglotKey("g1f3 b8c6 e2e4"), code("e7e5")) != nullptr);
    book.undo(edits);
    CHECK(book.size() == twoLines().size());

    // A branch of its own: 1. d4 d5 goes whole.
    const auto d4 = removeBranch(book, chess::Board(), moveAt("", "d2d4"));
    CHECK(keysOf(d4) == std::set<std::pair<uint64_t, uint16_t>>{{polyglotKey(""), code("d2d4")},
                                                                {polyglotKey("d2d4"), code("d7d5")}});
    // A move deep in a line: the move alone when nothing hangs from it.
    const auto bb5 = removeBranch(book, after("e2e4 e7e5 g1f3 b8c6"), moveAt("e2e4 e7e5 g1f3 b8c6", "f1b5"));
    CHECK(keysOf(bb5) == std::set<std::pair<uint64_t, uint16_t>>{{polyglotKey("e2e4 e7e5 g1f3 b8c6"), code("f1b5")}});
}

TEST_CASE("Polyglot edit: a prune under a weight takes the light moves and their branches; moves never to play stay") {
    auto entries = twoLines();
    entries.push_back({polyglotKey(""), code("h2h4"), 0, 0});  // never to play: kept on purpose
    EditedBook book(entries);
    const auto edits = pruneBook(
        book, [](const chess::Board&, const PolyglotEntry& e, chess::Move) { return e.weight > 0 && e.weight < 10; });
    // 1. Nf3 Nc6 2. e4 e5 (8 each), and 1...d5 (9): with them, nothing else hangs only from them (1. Nf3 weighs 20,
    // and its position's Nc6 goes, so 2. e4 and 2...e5 after it are reached no more).
    const std::set<std::pair<uint64_t, uint16_t>> gone = {{polyglotKey("g1f3"), code("b8c6")},
                                                          {polyglotKey("g1f3 b8c6"), code("e2e4")},
                                                          {polyglotKey("g1f3 b8c6 e2e4"), code("e7e5")},
                                                          {polyglotKey("d2d4"), code("d7d5")}};
    CHECK(keysOf(edits) == gone);
    CHECK(countEdits(edits).removed == 4);
    CHECK(countEdits(edits).added == 0);

    // Under 13: 3. Bb5 (12) and 1. d4 (10) go too, d4's branch with it.
    const auto more = pruneBook(
        book, [](const chess::Board&, const PolyglotEntry& e, chess::Move) { return e.weight > 0 && e.weight < 13; });
    CHECK(keysOf(more).count({polyglotKey(""), code("d2d4")}));
    CHECK(keysOf(more).count({polyglotKey("e2e4 e7e5 g1f3 b8c6"), code("f1b5")}));
    CHECK_FALSE(keysOf(more).count({polyglotKey(""), code("h2h4")}));
    // Nothing to prune: no change.
    CHECK(pruneBook(book, [](const chess::Board&, const PolyglotEntry&, chess::Move) { return false; }).empty());
}

TEST_CASE("Polyglot edit: a book merged in adds the weights of a move both have, at most 65535, and its other moves") {
    EditedBook book(twoLines());
    const std::vector<PolyglotEntry> other = {{polyglotKey(""), code("e2e4"), 65500, 0},
                                              {polyglotKey(""), code("c2c4"), 7, 0},
                                              {polyglotKey(""), code("c2c4"), 3, 0},  // twice: added up
                                              {polyglotKey("d2d4"), code("d7d5"), 1, 0},
                                              {polyglotKey("d2d4"), code("g8f6"), 0, 0}};
    const auto edits                       = mergeBook(book, other);
    const auto count                       = countEdits(edits);
    CHECK(count.added == 2);
    CHECK(count.changed == 2);
    book.apply(edits);
    CHECK(book.find(polyglotKey(""), code("e2e4"))->weight == 65535);
    CHECK(book.find(polyglotKey(""), code("c2c4"))->weight == 10);
    CHECK(book.find(polyglotKey("d2d4"), code("d7d5"))->weight == 10);
    CHECK(book.find(polyglotKey("d2d4"), code("g8f6"))->weight == 0);
    book.undo(edits);
    CHECK(book.entries().size() == twoLines().size());
    CHECK(book.find(polyglotKey(""), code("e2e4"))->weight == 40);
}

TEST_CASE("Polyglot edit: the Board's line adds the moves the book lacks, at the least weight of the others or 1") {
    EditedBook book(twoLines());
    // 1. e4 e5 2. Nf3 (in it) Nf6 (not: 25 is the least there) 3. Nxe5 (a position the book does not have: 1).
    chess::Board board;
    std::vector<chess::Move> line;
    for (const auto* uci : {"e2e4", "e7e5", "g1f3", "g8f6", "f3e5"}) {
        const auto m = chess::uci::uciToMove(board, uci);
        line.push_back(m);
        board.makeMove(m);
    }
    const auto edits = addLine(book, line);
    REQUIRE(edits.size() == 2);
    CHECK(edits[0].key == polyglotKey("e2e4 e7e5 g1f3"));
    CHECK(edits[0].move == code("g8f6"));
    CHECK(*edits[0].after == 25);
    CHECK(edits[1].key == polyglotKey("e2e4 e7e5 g1f3 g8f6"));
    CHECK(*edits[1].after == 1);
    CHECK(addLine(book, {}).empty());
}

TEST_CASE("Polyglot edit: many entries changed at once apply and are taken back as one by one would") {
    // Forty positions of made-up keys, two moves each; a change of every other entry, half removed, half reweighed,
    // and ten added: more than the edits applied one by one.
    std::vector<PolyglotEntry> entries;
    for (uint64_t k = 1; k <= 40; ++k) {
        entries.push_back({k * 1000, 1, static_cast<uint16_t>(k), 0});
        entries.push_back({k * 1000, 2, static_cast<uint16_t>(k + 1), 7});
    }
    EditedBook batch(entries), single(entries);
    std::vector<EntryEdit> edits;
    for (uint64_t k = 1; k <= 40; ++k) {
        if (k % 2)
            edits.push_back({k * 1000, 1, static_cast<uint16_t>(k), std::nullopt, 0});
        else
            edits.push_back({k * 1000, 2, static_cast<uint16_t>(k + 1), static_cast<uint16_t>(500 + k), 7});
    }
    for (uint64_t k = 1; k <= 10; ++k) edits.push_back({k * 1000 + 1, 3, std::nullopt, static_cast<uint16_t>(k), 0});
    REQUIRE(edits.size() > 32);
    batch.apply(edits);
    for (const auto& e : edits) single.apply({e});
    const auto same = [](const EditedBook& a, const EditedBook& b) {
        if (a.size() != b.size()) return false;
        for (const auto& e : a.entries()) {
            const auto* x = b.find(e.key, e.move);
            if (!x || x->weight != e.weight || x->learn != e.learn) return false;
        }
        return true;
    };
    CHECK(same(batch, single));
    CHECK(batch.size() == 80 - 20 + 10);
    CHECK(std::is_sorted(batch.entries().begin(), batch.entries().end(),
                         [](const auto& a, const auto& b) { return a.key < b.key; }));
    batch.undo(edits);
    CHECK(same(batch, EditedBook(entries)));
    CHECK(batch.find(2000, 2)->learn == 7);
}

TEST_CASE("Polyglot edit: written again, the book before is kept beside it and comes back, swapped") {
    const fcg::test::ScratchDir dir("polyglot-edit-write");
    const auto file = dir / "lichess-2013.bin";
    writePolyglotBook(file, twoLines());
    CHECK_THROWS_WITH_AS(restorePreviousBook(file), doctest::Contains("no version before"), std::runtime_error);

    EditedBook book(readPolyglotEntries(file));
    book.apply(weightEdit(book, polyglotKey(""), code("e2e4"), 0));
    writeEditedBook(file, book.entries());
    CHECK(previousBook(file) == dir / "lichess-2013.bin.1");
    REQUIRE(fs::is_regular_file(previousBook(file)));
    CHECK(EditedBook(readPolyglotEntries(file)).find(polyglotKey(""), code("e2e4"))->weight == 0);
    CHECK(EditedBook(readPolyglotEntries(previousBook(file))).find(polyglotKey(""), code("e2e4"))->weight == 40);
    // Sorted by key, then by weight, the heaviest first, as the format wants.
    const auto written = readPolyglotEntries(file);
    for (std::size_t i = 1; i < written.size(); ++i) {
        CHECK(written[i - 1].key <= written[i].key);
        if (written[i - 1].key == written[i].key) CHECK(written[i - 1].weight >= written[i].weight);
    }
    // Nothing left of the writing beside them.
    std::size_t files = 0;
    for ([[maybe_unused]] const auto& f : fs::directory_iterator(dir.path())) ++files;
    CHECK(files == 2);

    restorePreviousBook(file);
    CHECK(EditedBook(readPolyglotEntries(file)).find(polyglotKey(""), code("e2e4"))->weight == 40);
    CHECK(EditedBook(readPolyglotEntries(previousBook(file))).find(polyglotKey(""), code("e2e4"))->weight == 0);
    restorePreviousBook(file);  // and back again
    CHECK(EditedBook(readPolyglotEntries(file)).find(polyglotKey(""), code("e2e4"))->weight == 0);
}
