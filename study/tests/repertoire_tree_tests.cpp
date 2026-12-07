// A repertoire's tree (#180, mockup M23, board 4): its rows, the important moves written in its PGN ([%imp]) and read
// back, the exercises chosen from a row (a variation N times, a branch once, its important moves first), and what the
// spaced repetition does of an important position (a 95 % retention, a mistake asked again the same day).

#include <doctest/doctest.hpp>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/repertoire.hpp>
#include <study/repertoire_tree.hpp>
#include <study/scan_board.hpp>
#include <study/training.hpp>

using namespace fcg::study;
using fcg::GameTree;

namespace {

GameTree linesOf(const std::string& movetext) {
    const auto read = readPgnGame("[Event \"Repertoire\"]\n\n" + movetext + "\n");
    REQUIRE(read.tree);
    REQUIRE_MESSAGE(read.error.empty(), read.error);
    return *read.tree;
}

uint64_t keyAfter(const std::vector<std::string>& line) {
    chess::Board board;
    for (const auto& san : line) board.makeMove<false>(chess::uci::parseSan(board, san));
    ScanBoard scan;
    REQUIRE(scan.set(board));
    return scan.key();
}

// A French for Black, as the mockup's: the Advance, the Winawer with a second answer, the Tarrasch, the Exchange, and
// 2. Nf3, whose 3. exd5 exd5 4. d4 comes to the Exchange's position after 4. Nf3.
const char* FRENCH =
    "1. e4 e6 2. d4 (2. Nf3 d5 3. exd5 exd5 4. d4) 2... d5 3. e5 (3. Nc3 Bb4 (3... dxe4 4. Nxe4 Nd7) 4. e5 c5 5. a3 "
    "Bxc3+ 6. bxc3 Ne7) (3. Nd2 c5) (3. exd5 exd5 4. Nf3 Nf6) 3... c5 4. c3 Nc6 5. Nf3 Qb6 6. a3 (6. Bd3 cxd4 7. "
    "cxd4 Bd7) 6... c4 *";

std::string text(const RepertoireRow& row) {
    std::string out;
    for (const auto& m : row.moves) out += (out.empty() ? "" : " ") + m.san;
    return out;
}

std::vector<uint64_t> keysOf(const std::vector<RowPosition>& positions) {
    std::vector<uint64_t> keys;
    for (const auto& p : positions) keys.push_back(p.key);
    return keys;
}

std::vector<uint64_t> keysOf(const std::vector<TrainingCard>& cards) {
    std::vector<uint64_t> keys;
    for (const auto& c : cards) keys.push_back(c.key);
    return keys;
}

fsrs::Scheduler steps() {
    fsrs::Settings s;
    s.learning_steps   = {600};
    s.relearning_steps = {600};
    s.fuzz             = false;
    return fsrs::Scheduler(s);
}

// A card reviewed before, in its review state, due now.
CardMemory learnt(const TrainingCard& card, int64_t now) {
    CardMemory m;
    m.moves           = movesKey(card.moves);
    m.since           = now - 30 * fsrs::DAY;
    m.card.state      = fsrs::State::Review;
    m.card.stability  = 10;
    m.card.difficulty = 5;
    m.card.reps       = 4;
    m.card.last       = now - 10 * fsrs::DAY;
    m.card.due        = now;
    return m;
}

}  // namespace

TEST_CASE("repertoire tree: a row runs along the moves that follow alone and ends on the side's move") {
    const Repertoire repertoire(linesOf(FRENCH), chess::Color::BLACK);
    const auto rows = repertoireRows(repertoire);
    REQUIRE(rows.size() == 10);
    // In the page's order: a row, then its rows, depth first; the side's second answer beside the first, with the
    // moves before it.
    const std::vector<std::pair<std::string, int>> expected{
        {"e4 e6", 0},
        {"d4 d5", 1},
        {"e5 c5 c3 Nc6 Nf3 Qb6", 2},
        {"a3 c4", 3},
        {"Bd3 cxd4 cxd4 Bd7", 3},
        {"Nc3 Bb4 e5 c5 a3 Bxc3+ bxc3 Ne7", 2},
        {"Nc3 dxe4 Nxe4 Nd7", 2},
        {"Nd2 c5", 2},
        {"exd5 exd5 Nf3 Nf6", 2},
        {"Nf3 d5 exd5 exd5 d4", 1},
    };
    for (std::size_t r = 0; r < rows.size(); ++r) {
        CAPTURE(r);
        CHECK(text(rows[r]) == expected[r].first);
        CHECK(rows[r].depth == expected[r].second);
    }
    CHECK(rows[0].parent == NO_ROW);
    CHECK(rows[0].children == std::vector<std::size_t>{1, 9});
    CHECK(rows[1].children == std::vector<std::size_t>{2, 5, 6, 7, 8});
    CHECK(rows[2].children == std::vector<std::size_t>{3, 4});
    CHECK(rows[6].parent == 1);
    CHECK(rows[4].before == std::vector<std::string>{"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6"});
    CHECK(rows[4].line().back() == "Bd7");
    REQUIRE(rows[4].last());
    CHECK(rows[4].last()->san == "Bd7");
    CHECK(rows[4].last()->from == keyAfter(rows[4].lineTo(3)));

    // The positions of each branch where Black moves, each once: 18 in all.
    CHECK(rows[0].positions == 18);
    CHECK(rows[1].positions == 15);
    CHECK(rows[2].positions == 6);  // c5 Nc6 Qb6, c4, cxd4 Bd7
    CHECK(rows[3].positions == 1);
    CHECK(rows[5].positions == 4);
    CHECK(rows[6].positions == 2);  // Bb4's position, then Nd7's
    CHECK(rows[8].positions == 2);

    // 2. Nf3 d5 3. exd5 exd5 4. d4 comes to the position after the Exchange's 4. Nf3: the row ends there, its branch
    // shown in the Exchange's row, before its fourth move.
    CHECK(rows[9].joins);
    CHECK(rows[9].joined == 8);
    CHECK(rows[9].joined_at == 3);
    CHECK(rows[9].positions == 2);  // d5 and exd5: Nf6 is the Exchange's
    CHECK_FALSE(rows[8].joins);
    CHECK_FALSE(rows[3].gap);

    // Where a position is: the row that shows it first, and its move played from there.
    const auto at = rowAt(rows, keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3"}));
    REQUIRE(at);
    CHECK(at->first == 2);
    CHECK(at->second == 3);
    const auto end = rowAt(rows, keyAfter({"e4", "e6", "d4", "d5"}));
    REQUIRE(end);
    CHECK(end->first == 1);
    CHECK(end->second == 2);  // its end: the branch from there is its rows'
    CHECK_FALSE(rowAt(rows, keyAfter({"d4"})));
}

TEST_CASE("repertoire tree: White's rows start with the side's move; a line ending on the opponent's move is a gap") {
    const Repertoire repertoire(linesOf("1. e4 e5 (1... c5 2. Nf3 d6 3. d4) 2. Nf3 Nc6 3. Bb5 *"), chess::Color::WHITE);
    const auto rows = repertoireRows(repertoire);
    REQUIRE(rows.size() == 3);
    CHECK(text(rows[0]) == "e4");
    CHECK(rows[0].children == std::vector<std::size_t>{1, 2});
    CHECK(text(rows[1]) == "e5 Nf3 Nc6 Bb5");
    CHECK_FALSE(rows[1].gap);
    CHECK(text(rows[2]) == "c5 Nf3 d6 d4");
    CHECK_FALSE(rows[2].gap);
    CHECK(rows[0].positions == 5);

    const Repertoire gaps(linesOf("1. e4 e5 2. Nf3 Nc6 (2... d6) 3. Bb5 *"), chess::Color::WHITE);
    const auto with_gap = repertoireRows(gaps);
    REQUIRE(with_gap.size() == 3);
    CHECK(text(with_gap[0]) == "e4 e5 Nf3");  // 1... e5 the only reply: one row
    CHECK(text(with_gap[1]) == "Nc6 Bb5");
    CHECK_FALSE(with_gap[1].gap);
    CHECK(text(with_gap[2]) == "d6");
    CHECK(with_gap[2].gap);  // Black's 2... d6 without White's answer
    CHECK(with_gap[2].last() == nullptr);
    CHECK(with_gap[2].positions == 0);
}

TEST_CASE("repertoire tree: an important move written as [%imp] in the PGN, read back to the same lines") {
    // Read: the command among the move's, its comment kept beside it.
    const auto read = readPgnGame("[Event \"French\"]\n\n1. e4 e6 {[%imp] The French.} 2. d4 d5 3. e5 c5 {[%imp]} *\n");
    REQUIRE(read.tree);
    const auto& moves = read.tree->main.moves;
    REQUIRE(moves.size() == 6);
    CHECK(importantMove(moves[1].notes));
    CHECK(moves[1].notes.after == "The French.");
    CHECK(importantMove(moves[5].notes));
    CHECK_FALSE(importantMove(moves[3].notes));
    const Repertoire repertoire(*read.tree, chess::Color::BLACK);
    const auto* after_e4 = repertoire.at(keyAfter({"e4"}));
    REQUIRE(after_e4);
    REQUIRE(after_e4->moves.size() == 1);
    CHECK(after_e4->moves[0].important);
    CHECK_FALSE(repertoire.at(keyAfter({"e4", "e6", "d4"}))->moves[0].important);

    // Written and read again: the same text, the same marks; writing what was read changes nothing.
    const auto written = writePgnGame(*read.tree);
    CHECK(written.find("[%imp]") != std::string::npos);
    const auto again = readPgnGame(written);
    REQUIRE(again.tree);
    CHECK(writePgnGame(*again.tree) == written);
    CHECK(importantMove(again.tree->main.moves[1].notes));
    CHECK(again.tree->main.moves[1].notes.after == "The French.");
}

TEST_CASE("repertoire tree: a move marked important wherever the lines play it, and the mark taken off") {
    auto lines           = linesOf(FRENCH);
    const auto plain     = writePgnGame(lines);
    const auto before_c5 = keyAfter({"e4", "e6", "d4", "d5", "e5"});
    // c5 after 3. e5: the game's move; Bd7 in a variation; d5 after 1. e4 e6 2. d4, which the variations' lines share.
    CHECK(markImportant(lines, false, before_c5, "c5", true));
    CHECK_FALSE(markImportant(lines, false, before_c5, "c5", true));   // already
    CHECK_FALSE(markImportant(lines, false, before_c5, "Nc6", true));  // not played there
    CHECK(markImportant(
        lines, false, keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "Bd3", "cxd4", "cxd4"}),
        "Bd7", true));
    CHECK(markImportant(lines, false, keyAfter({"e4", "e6", "d4"}), "d5", true));
    const auto marked = writePgnGame(lines);
    // Each once in the text: a move the variations share is the game's, marked there.
    std::size_t count = 0;
    for (auto at = marked.find("[%imp]"); at != std::string::npos; at = marked.find("[%imp]", at + 1)) ++count;
    CHECK(count == 3);
    const auto read = readPgnGame(marked);
    REQUIRE(read.tree);
    CHECK(writePgnGame(*read.tree) == marked);
    const Repertoire repertoire(*read.tree, chess::Color::BLACK);
    CHECK(repertoire.at(before_c5)->moves[0].important);
    const auto rows = repertoireRows(repertoire);
    CHECK(rows[2].moves[1].important);  // c5, in the Advance's row
    CHECK(rows[4].important());
    CHECK(rows[1].important());  // d5, the last of 2. d4 d5
    CHECK_FALSE(rows[0].important());

    // Taken off, the lines are written as they were.
    auto lines_off = *read.tree;
    CHECK(markImportant(lines_off, false, before_c5, "c5", false));
    CHECK(
        markImportant(lines_off, false,
                      keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "Bd3", "cxd4", "cxd4"}),
                      "Bd7", false));
    CHECK(markImportant(lines_off, false, keyAfter({"e4", "e6", "d4"}), "d5", false));
    CHECK(writePgnGame(lines_off) == plain);

    // The training's cards know them.
    const auto cards = trainingCards(*read.tree, chess::Color::BLACK);
    const auto it = std::find_if(cards.begin(), cards.end(), [&](const TrainingCard& c) { return c.key == before_c5; });
    REQUIRE(it != cards.end());
    CHECK(it->important);
    CHECK(std::count_if(cards.begin(), cards.end(), [](const TrainingCard& c) { return c.important; }) == 3);
}

TEST_CASE("repertoire tree: the three exercises from a row: its variation N times, its branch once, the marked first") {
    auto lines = linesOf(FRENCH);
    const std::vector<std::string> to_bd7{"e4",  "e6",  "d4",  "d5",  "e5",   "c5",  "c3",
                                          "Nc6", "Nf3", "Qb6", "Bd3", "cxd4", "cxd4"};
    REQUIRE(markImportant(lines, false, keyAfter(to_bd7), "Bd7", true));
    REQUIRE(
        markImportant(lines, false, keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3"}), "Qb6", true));
    const Repertoire repertoire(lines, chess::Color::BLACK);
    const auto rows  = repertoireRows(repertoire);
    const auto cards = trainingCards(lines, chess::Color::BLACK);
    REQUIRE(text(rows[2]) == "e5 c5 c3 Nc6 Nf3 Qb6");
    const std::vector<uint64_t> advance{keyAfter({"e4", "e6", "d4", "d5", "e5"}),
                                        keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3"}),
                                        keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3"})};
    const auto c4  = keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "a3"});
    const auto bd3 = keyAfter({"e4", "e6", "d4", "d5", "e5", "c5", "c3", "Nc6", "Nf3", "Qb6", "Bd3"});

    SUBCASE("this variation, N times: the row's positions, then its first row's, to the end of the line") {
        const auto drill = drillFrom(cards, rows, 2, 0, DrillWay::Variation, 5);
        CHECK(drill.positions == 4);
        CHECK(drill.important == 1);  // Qb6
        REQUIRE(drill.cards.size() == 20);
        std::vector<uint64_t> once = advance;
        once.push_back(c4);
        const auto keys = keysOf(drill.cards);
        for (int round = 0; round < 5; ++round)
            CHECK(std::vector<uint64_t>(keys.begin() + round * 4, keys.begin() + round * 4 + 4) == once);
        // Each with the line the tree reaches it by.
        CHECK(drill.cards[0].line == std::vector<std::string>{"e4", "e6", "d4", "d5", "e5"});
        CHECK(drill.cards[3].line.back() == "a3");
        CHECK(drill.cards[3].moves == std::vector<std::string>{"c4"});
        CHECK(variationLine(rows, 2).back() == "c4");
        // N given.
        CHECK(drillFrom(cards, rows, 2, 0, DrillWay::Variation, 2).cards.size() == 8);
        // From a position inside the row (the Board's): from Nc6 on.
        const auto from_board = drillFrom(cards, rows, 2, 3, DrillWay::Variation, 1);
        CHECK(keysOf(from_board.cards) == std::vector<uint64_t>{advance[1], advance[2], c4});
    }
    SUBCASE("the whole branch, once: every position of the side, depth first") {
        const auto drill = drillFrom(cards, rows, 2, 0, DrillWay::Branch, 5);
        CHECK(drill.positions == 6);
        CHECK(drill.positions == rows[2].positions);
        CHECK(drill.important == 2);
        CHECK(keysOf(drill.cards) ==
              std::vector<uint64_t>{advance[0], advance[1], advance[2], c4, bd3, keyAfter(to_bd7)});
        CHECK(drill.cards[5].line == to_bd7);
    }
    SUBCASE("its important moves first, then the others in the tree's order") {
        const auto drill = drillFrom(cards, rows, 2, 0, DrillWay::ImportantFirst, 5);
        CHECK(drill.important == 2);
        CHECK(keysOf(drill.cards) ==
              std::vector<uint64_t>{advance[2], keyAfter(to_bd7), advance[0], advance[1], c4, bd3});
        CHECK(drill.cards[0].important);
        CHECK(drill.cards[1].important);
        CHECK_FALSE(drill.cards[2].important);
    }
    SUBCASE("each row's training: its positions due and its new ones") {
        const int64_t now = 1'800'000'000;
        Memories memories;
        for (const auto& card : cards)
            if (card.key == advance[0] || card.key == c4) memories[card.key] = learnt(card, now);
        const auto nc6 =
            std::find_if(cards.begin(), cards.end(), [&](const TrainingCard& c) { return c.key == advance[1]; });
        REQUIRE(nc6 != cards.end());
        memories[advance[1]]          = learnt(*nc6, now);
        memories[advance[1]].card.due = now + 5 * fsrs::DAY;  // known, due later
        const auto training           = rowsTraining(rows, cards, memories, TrainingDay{now, now + 3600});
        REQUIRE(training.size() == rows.size());
        CHECK(training[2].due == 2);    // c5 and c4
        CHECK(training[2].fresh == 3);  // Qb6, cxd4, Bd7
        CHECK(training[3].due == 1);
        CHECK(training[3].fresh == 0);
        CHECK(training[0].fresh == 18 - 3);
    }
}

TEST_CASE("repertoire tree: an important position is scheduled for 95 %, and a mistake on it asked again that day") {
    const auto lines = linesOf("1. e4 e6 {[%imp]} 2. d4 d5 *");
    auto cards       = trainingCards(lines, chess::Color::BLACK);
    REQUIRE(cards.size() == 2);
    REQUIRE(cards[0].important);
    REQUIRE_FALSE(cards[1].important);
    const int64_t now = 1'800'000'000;

    SUBCASE("a right answer: a shorter interval than a plain position's, the one a 95 % retention gives") {
        Memories memories;
        for (const auto& card : cards) memories[card.key] = learnt(card, now);
        TrainingSession session(cards, {0, 1}, memories, steps());
        CHECK(session.importantScheduler().settings().retention == IMPORTANT_RETENTION);
        CHECK(session.scheduler().settings().retention == doctest::Approx(0.9));
        const auto important = session.grade(fsrs::Rating::Good, "e6", now);
        session.next();
        const auto plain = session.grade(fsrs::Rating::Good, "d5", now);
        CHECK(important.after.card.stability == doctest::Approx(plain.after.card.stability));
        CHECK(important.after.card.due < plain.after.card.due);
        CHECK(important.after.card.due ==
              now + fsrs::DAY * session.importantScheduler().nextInterval(important.after.card.stability));
        CHECK(plain.after.card.due == now + fsrs::DAY * session.scheduler().nextInterval(plain.after.card.stability));
        CHECK(important.after.missed == 0);
    }
    SUBCASE("a mistake: asked again in the session, then once more later the same day, then days later") {
        Memories memories;
        for (const auto& card : cards) memories[card.key] = learnt(card, now);
        TrainingSession session(cards, {0, 1}, memories, steps());
        const auto wrong = session.grade(fsrs::Rating::Again, "Nf6", now);
        CHECK(wrong.again);  // a few cards later in the session
        CHECK(wrong.after.missed == now);
        session.next();
        REQUIRE(session.current() == 1u);
        session.grade(fsrs::Rating::Good, "d5", now + 10);
        session.next();
        REQUIRE(session.current() == 0u);  // back
        const auto right = session.grade(fsrs::Rating::Good, "e6", now + 60);
        CHECK_FALSE(right.again);  // not in this session: later today
        CHECK(right.after.card.due == now + 60 + SAME_DAY_AGAIN);
        CHECK(right.after.missed == 0);
        session.next();
        CHECK_FALSE(session.current());

        // Later that day, right: its next review days later, as FSRS's review of the day says.
        TrainingSession later(session.cards(), {0}, session.memories(), steps());
        const auto again = later.grade(fsrs::Rating::Good, "e6", now + 60 + SAME_DAY_AGAIN);
        CHECK(again.after.card.due >= now + 60 + SAME_DAY_AGAIN + fsrs::DAY);
    }
    SUBCASE("a plain position answered wrong comes back in the session, then a day later at the soonest") {
        Memories memories;
        for (const auto& card : cards) memories[card.key] = learnt(card, now);
        TrainingSession session(cards, {1}, memories, steps());
        const auto wrong = session.grade(fsrs::Rating::Again, "Nf6", now);
        CHECK(wrong.again);
        CHECK(wrong.after.missed == 0);
        session.next();
        const auto right = session.grade(fsrs::Rating::Good, "d5", now + 60);
        CHECK(right.after.card.due >= now + 60 + fsrs::DAY);
    }
    SUBCASE("a new important position answered wrong, then right: later the same day too") {
        TrainingSession session(cards, {0}, {}, steps());
        session.grade(fsrs::Rating::Again, "", now);
        session.next();
        const auto right = session.grade(fsrs::Rating::Good, "e6", now + 60);
        CHECK(right.after.card.due == now + 60 + SAME_DAY_AGAIN);
    }
}
