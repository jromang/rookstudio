// A book that learns from its games (#181): the weights it learns, its record, and a tournament that teaches it.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <set>

#include <chess.hpp>

#include <tour/book_adapter.hpp>
#include <tour/book_learning.hpp>
#include <tour/pgn_book.hpp>
#include <tour/polyglot.hpp>
#include <tour/state.hpp>

#include "own_temp.hpp"
#include "polyglot_writer.hpp"
#include "test_support.hpp"
#include "tour_fixtures.hpp"

using namespace fcg::tour;
using fcg::test::polyglotKey;
using fcg::test::writePolyglot;
namespace fs = std::filesystem;

namespace {

uint16_t code(const std::string& uci) { return fcg::test::polyglotMove(uci); }

// White: 1. e4 (100) or 1. d4 (60), then 2. Nf3 (50) after 1...e5; Black: 1...e5 (40) or 1...c5 (20) after 1. e4.
void writeBook(const fs::path& path) {
    writePolyglot(path, {{polyglotKey(""), "e2e4", 100},
                         {polyglotKey(""), "d2d4", 60},
                         {polyglotKey("e2e4"), "e7e5", 40},
                         {polyglotKey("e2e4"), "c7c5", 20},
                         {polyglotKey("e2e4 e7e5"), "g1f3", 50},
                         {polyglotKey("e2e4 e7e5"), "h2h4", 0}});  // never to play
}

BookGame gameOf(std::vector<std::string> moves, std::vector<bool> by_book, int score) {
    BookGame g;
    g.moves   = std::move(moves);
    g.by_book = std::move(by_book);
    g.score   = score;
    return g;
}

// The book_learning_dir of a test, put back however it ends.
struct LearningDir {
    explicit LearningDir(const fs::path& dir) : before(book_learning_dir) { book_learning_dir = dir; }
    ~LearningDir() { book_learning_dir = before; }
    LearningDir(const LearningDir&)            = delete;
    LearningDir& operator=(const LearningDir&) = delete;
    fs::path before;
};

}  // namespace

TEST_CASE("book learning: a loss takes 10 % off, a draw 2 %, a win adds 5 %, between 1 and 65535") {
    CHECK(learntWeight(100, -1) == doctest::Approx(90));
    CHECK(learntWeight(100, 0) == doctest::Approx(98));
    CHECK(learntWeight(100, 1) == doctest::Approx(105));
    CHECK(learntWeight(1, -1) == doctest::Approx(1));
    CHECK(learntWeight(65000, 1) == doctest::Approx(65535));
    // A small weight learns too: its fraction is kept, and it is played rounded.
    CHECK(learntWeight(learntWeight(5, -1), -1) == doctest::Approx(4.05));
    CHECK(playedWeight(4.05) == 4);
    CHECK(playedWeight(4.5) == 5);
    CHECK(playedWeight(0.2) == 1);
    CHECK(playedWeight(70000) == 65535);
}

TEST_CASE("book learning: the moves the book played learn from each game, and the record reads back") {
    const fcg::test::ScratchDir dir("book-learning");
    const LearningDir learning_dir(dir / "book-learning");
    const auto book = dir / "lichess-2013.bin";
    writeBook(book);
    const auto record = learningRecordFile(book.string());
    CHECK(record.parent_path() == dir / "book-learning");
    CHECK(record.filename().string().rfind("lichess-2013-", 0) == 0);
    CHECK(record.extension() == ".json");
    CHECK(learningRecordFile(book.string()) == record);  // the same book, the same record
    CHECK(learningRecordFile((dir / "other.bin").string()) != record);

    // Won with White: 1. e4 and 2. Nf3 from the book (Black's moves and the engine's are not its own).
    CHECK(learnFromGame(record, book, gameOf({"e2e4", "e7e5", "g1f3", "b8c6"}, {true, false, true, false}, 1)) == 2);
    // Lost with White, 1. e4 again; then a draw with Black, 1...e5.
    CHECK(learnFromGame(record, book, gameOf({"e2e4", "c7c5"}, {true, false}, -1)) == 1);
    CHECK(learnFromGame(record, book, gameOf({"e2e4", "e7e5", "d2d4"}, {false, true, false}, 0)) == 1);
    // A move the book does not give is not learnt (nor one that weighs nothing), nor a move it did not play.
    CHECK(learnFromGame(record, book, gameOf({"c2c4", "e7e5"}, {true, false}, 1)) == 0);
    CHECK(learnFromGame(record, book, gameOf({"e2e4", "e7e5", "h2h4"}, {false, false, true}, 1)) == 0);

    const auto read = readBookLearning(record);
    REQUIRE(read);
    CHECK(read->book == book.string());
    REQUIRE(read->moves.size() == 3);
    const auto* e4 = read->find(polyglotKey(""), code("e2e4"));
    REQUIRE(e4);
    CHECK(e4->before == 100);
    CHECK(e4->now == doctest::Approx(100 * 1.05 * 0.90));
    CHECK(playedWeight(e4->now) == 95);
    CHECK(e4->wins == 1);
    CHECK(e4->losses == 1);
    CHECK(e4->draws == 0);
    CHECK(e4->games() == 2);
    CHECK(e4->san == "1.e4");
    const auto* nf3 = read->find(polyglotKey("e2e4 e7e5"), code("g1f3"));
    REQUIRE(nf3);
    CHECK(playedWeight(nf3->now) == 53);  // 52.5, rounded
    CHECK(nf3->san == "2.Nf3");
    CHECK(chess::Board(nf3->fen).hash() == polyglotKey("e2e4 e7e5"));
    const auto* e5 = read->find(polyglotKey("e2e4"), code("e7e5"));
    REQUIRE(e5);
    CHECK(e5->now == doctest::Approx(39.2));
    CHECK(e5->draws == 1);
    CHECK(e5->san == "1...e5");

    // What it learnt is played in place of the file's weights.
    PolyglotBook played(book);
    played.setLearnt(learntWeights(record));
    std::map<std::string, std::pair<int, int>> weights;
    for (const auto& c : played.moves(chess::Board())) weights[chess::uci::moveToUci(c.move)] = {c.weight, c.file};
    CHECK(weights["e2e4"] == std::pair{95, 100});
    CHECK(weights["d2d4"] == std::pair{60, 60});

    // No record: the file's weights; a damaged one starts over.
    CHECK(learntWeights(dir / "none.json").empty());
    std::ofstream(record, std::ios::binary | std::ios::trunc) << "{ not json";
    CHECK_FALSE(readBookLearning(record));
    CHECK(learnFromGame(record, book, gameOf({"d2d4"}, {true}, 1)) == 1);
    REQUIRE(readBookLearning(record));
    CHECK(readBookLearning(record)->moves.size() == 1);
}

TEST_CASE("book learning: a weight changed by hand in the book replaces what was learnt of that move") {
    const fcg::test::ScratchDir dir("book-learning-hand");
    const auto book   = dir / "book.bin";
    const auto record = dir / "book.json";
    writeBook(book);
    CHECK(learnFromGame(record, book, gameOf({"e2e4"}, {true}, -1)) == 1);
    CHECK(playedWeight(readBookLearning(record)->find(polyglotKey(""), code("e2e4"))->now) == 90);

    // 1. e4 set to 300 by hand: played at 300; its next game learns from 300.
    writePolyglot(book, {{polyglotKey(""), "e2e4", 300}, {polyglotKey(""), "d2d4", 60}});
    PolyglotBook played(book);
    played.setLearnt(learntWeights(record));
    CHECK(played.moves(chess::Board()).front().weight == 300);
    CHECK(learnFromGame(record, book, gameOf({"e2e4"}, {true}, -1)) == 1);
    const auto read = readBookLearning(record);
    REQUIRE(read);
    const auto* e4 = read->find(polyglotKey(""), code("e2e4"));
    REQUIRE(e4);
    CHECK(e4->before == 300);
    CHECK(playedWeight(e4->now) == 270);
    CHECK(e4->losses == 1);
}

TEST_CASE("book learning: in a tournament, a participant's book that learns, a game won and one lost, read back") {
    const fcg::test::ScratchDir dir("book-learning-tournament");
    const LearningDir learning_dir(dir / "book-learning");
    const auto book = dir / "learns.bin";
    writeBook(book);
    const auto fixed = dir / "fixed.bin";
    writeBook(fixed);

    // A: its book learns; B: a book of its own that does not.
    fcg::tour::TournamentSpec spec = fcg::test::SpecBuilder(Format::Match).players(2).maxGames(4);
    spec.participants[0].book      = book.string();
    spec.participants[1].book      = fixed.string();
    markLearningBooks(spec, [&](const std::string& b) { return b == book.string(); });
    CHECK(spec.participants[0].book_learning == learningRecordFile(book.string()).string());
    CHECK(spec.participants[1].book_learning.empty());
    // tournament.json keeps it, and nothing for the other.
    const nlohmann::json a = spec.participants[0], b = spec.participants[1];
    CHECK(a.at("book_learning") == spec.participants[0].book_learning);
    CHECK_FALSE(b.contains("book_learning"));
    CHECK(a.get<Participant>().book_learning == spec.participants[0].book_learning);

    // The games are not played: the adapter's program only has to be named.
    const auto adapter_before = book_adapter;
    book_adapter              = "rookstudio";
    const struct Put {
        std::string before;
        ~Put() { book_adapter = before; }
    } put{adapter_before};
    auto state      = TournamentState::create(dir / "tournament", spec);
    const auto play = [&](const char* result, std::vector<std::string> moves, bool opening = false) {
        const auto task = state->claimNext();
        REQUIRE(task);
        auto data = fcg::test::fakeGame(*task, result);
        for (const auto& m : moves) data.moves.emplace_back(m);
        if (opening) data.moves[0].book = true;  // the tournament's opening: not the book's own move
        (void)state->complete(*task, data);
        return *task;
    };
    // Game 1: A has White and wins, 1. e4 e5 2. Nf3 from its book. Game 2: A has Black and loses, 1...e5 from it.
    const auto first = play("1-0", {"e2e4", "e7e5", "g1f3", "b8c6"});
    CHECK(first.white.name == "A");
    const auto second = play("1-0", {"e2e4", "e7e5", "g1f3"});
    CHECK(second.black.name == "A");
    // Game 3: A has White and draws; 1. e4 was the tournament's opening, 2. Nf3 its book's.
    (void)play("1/2-1/2", {"e2e4", "e7e5", "g1f3"}, true);

    const auto read = readBookLearning(spec.participants[0].book_learning);
    REQUIRE(read);
    REQUIRE(read->moves.size() == 3);
    const auto* e4 = read->find(polyglotKey(""), code("e2e4"));
    REQUIRE(e4);
    CHECK(e4->wins == 1);
    CHECK(e4->games() == 1);
    CHECK(playedWeight(e4->now) == 105);
    const auto* nf3 = read->find(polyglotKey("e2e4 e7e5"), code("g1f3"));
    REQUIRE(nf3);
    CHECK(nf3->wins == 1);
    CHECK(nf3->draws == 1);
    CHECK(nf3->now == doctest::Approx(50 * 1.05 * 0.98));
    const auto* e5 = read->find(polyglotKey("e2e4"), code("e7e5"));
    REQUIRE(e5);
    CHECK(e5->losses == 1);
    CHECK(playedWeight(e5->now) == 36);
    // B's book learns nothing: no record.
    CHECK_FALSE(fs::exists(learningRecordFile(fixed.string())));
    // The games still mark the books' moves.
    state.reset();
}

TEST_CASE("book learning: only a ticked Polyglot book learns, and none without the profile's folder") {
    fcg::tour::TournamentSpec spec     = fcg::test::SpecBuilder(Format::RoundRobin).players(3);
    spec.participants[0].book          = "/books/a.bin";
    spec.participants[1].book          = "/books/b.pgn";  // a PGN book: never
    spec.participants[2].book_learning = "stale";
    {
        const LearningDir none{fs::path()};
        markLearningBooks(spec, [](const std::string&) { return true; });
        CHECK(spec.participants[0].book_learning.empty());
    }
    const LearningDir dir(fs::temp_directory_path() / "book-learning-marks");
    markLearningBooks(spec, [](const std::string&) { return true; });
    CHECK_FALSE(spec.participants[0].book_learning.empty());
    CHECK(spec.participants[1].book_learning.empty());
    CHECK(spec.participants[2].book_learning.empty());
    markLearningBooks(spec, [](const std::string&) { return false; });
    CHECK(spec.participants[0].book_learning.empty());
}
