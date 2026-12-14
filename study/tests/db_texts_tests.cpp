// A database's texts (#163): kept in its folder, a file each and their index; written, read back, renamed, reordered,
// the introduction marked; going wherever the database goes (a copy of its folder, a rename, a backup and its restore,
// a version); their tokens (a diagram, a game, a position); the introduction as the first game of a PGN file, written
// and read back.

#include <doctest/doctest.hpp>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <study/db_texts.hpp>
#include <study/db_versions.hpp>
#include <study/import.hpp>
#include <study/store.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using fcg::test::make;
using fcg::test::Spec;
namespace fs = std::filesystem;

namespace {

constexpr const char* FEN = "rnb1kb1r/1pq2ppp/p2ppn2/6B1/3NPP2/2N2Q2/PPP3PP/R3KB1R w KQkq - 2 9";

const std::string SURVEY =
    "## 1. 6.Bg5, still the main line\n"
    "After 6...e6 7.f4 the line 7...Be7 8.Qf3 Qc7 came back. The key position:\n\n"
    "[diagram " +
    std::string(FEN) +
    "]\n\n"
    "- 9.O-O-O almost always;\n"
    "- 9.g4, the year's novelty.\n";

void saveAll(const fs::path& db, DbTexts& texts) {
    REQUIRE(saveText(db, texts, {"intro01", "Introduction", true}, "This database gathers my Najdorf games.\n"));
    REQUIRE(saveText(db, texts, {"survey02", "The Najdorf in 2025, a survey", false}, SURVEY));
    REQUIRE(saveText(db, texts, {"traps003", "6.Bg5: the traps to know", false}, "# Traps\n\nMind the d5 square.\n"));
}

void sameTexts(const fs::path& a, const fs::path& b) {
    const auto ta = readTexts(a), tb = readTexts(b);
    REQUIRE(ta.texts.size() == 3);
    CHECK(ta == tb);
    for (const auto& t : ta.texts) CHECK(readTextBody(a, t.id) == readTextBody(b, t.id));
}

}  // namespace

TEST_CASE("database texts: written, read back, renamed, reordered, one introduction") {
    fcg::test::ScratchDir dir("texts");
    const auto db = dir.path() / "Najdorf.fcgdb";
    Database::create(db);
    CHECK(readTexts(db).empty());

    DbTexts texts;
    saveAll(db, texts);
    CHECK(fs::is_regular_file(db / "texts" / "texts.json"));
    CHECK(fs::is_regular_file(db / "texts" / "survey02.md"));
    auto read = readTexts(db);
    CHECK(read == texts);
    REQUIRE(read.texts.size() == 3);
    CHECK(read.intro() == 0);
    CHECK(readTextBody(db, "survey02") == SURVEY);

    // Renamed: its title in the index, its file the same.
    auto renamed  = read.texts[2];
    renamed.title = "The traps of 6.Bg5";
    REQUIRE(saveText(db, read, renamed, "# Traps\n\nMind the d5 square and e6.\n"));
    CHECK(readTexts(db).texts[2].title == "The traps of 6.Bg5");
    CHECK(readTextBody(db, "traps003") == "# Traps\n\nMind the d5 square and e6.\n");

    // Reordered, the index written.
    CHECK(moveText(read, 2, 0));
    CHECK_FALSE(moveText(read, 3, 0));
    REQUIRE(writeTexts(db, read));
    auto order = readTexts(db);
    CHECK(order.texts[0].id == "traps003");
    CHECK(order.texts[1].id == "intro01");

    // Another text made the introduction: the first no longer is.
    auto other  = order.texts[2];
    other.intro = true;
    REQUIRE(saveText(db, order, other, SURVEY));
    CHECK(readTexts(db).intro() == 2);
    CHECK_FALSE(readTexts(db).texts[1].intro);
    setIntroduction(order, std::nullopt);
    CHECK_FALSE(order.intro());

    // Removed: its file too.
    auto now = readTexts(db);
    REQUIRE(removeText(db, now, "intro01"));
    CHECK_FALSE(fs::exists(db / "texts" / "intro01.md"));
    CHECK(readTexts(db).texts.size() == 2);

    // A file the index does not name (copied by hand, a save cut short): read after the others, titled by its first
    // heading; an entry whose file is gone left out; a second introduction not one.
    std::ofstream(db / "texts" / "zzhand.md") << "Some words.\n\n## A lesson by hand\n";
    std::ofstream(db / "texts" / "not a text.md") << "Not read: its name is none.\n";
    fs::remove(db / "texts" / "traps003.md");
    const auto found = readTexts(db);
    REQUIRE(found.texts.size() == 2);
    CHECK(found.texts[0].id == "survey02");
    CHECK(found.texts[1].id == "zzhand");
    CHECK(found.texts[1].title == "A lesson by hand");
    CHECK(newTextId(db).size() == 8);
    CHECK(validTextId(newTextId(db)));
    CHECK_FALSE(validTextId("../manifest"));
    CHECK_FALSE(validTextId(""));
}

TEST_CASE("database texts: they go where the database goes, its store leaves them alone") {
    fcg::test::ScratchDir dir("texts_travel");
    const auto db = dir.path() / "Najdorf.fcgdb";
    {
        auto base = Database::create(db);
        base->append(make(std::vector<Spec>{{"1. e4 c5 2. Nf3 d6"}, {"1. e4 c5 2. Nf3 Nc6"}}));
    }
    DbTexts texts;
    saveAll(db, texts);
    // The store opens, adds, compacts and closes the database without touching them.
    {
        auto base = Database::open(db);
        base->append(make(std::vector<Spec>{{"1. d4 d5"}}));
        base->setDeleted(std::vector<GameId>{0}, true);
        CompactProgress progress;
        std::atomic<bool> cancel{false};
        CHECK(base->compact(progress, cancel, true).done);
    }
    REQUIRE(Database::open(db)->snapshot()->games() == 3);
    CHECK(readTexts(db) == texts);

    // A version (#157): linked, the database's texts changed after it without touching the version's.
    const auto version = dir.path() / "versions" / "before";
    REQUIRE(linkFolder(db, version).error.empty());
    sameTexts(db, version);
    REQUIRE(saveText(db, texts, texts.texts[1], "Rewritten after the version.\n"));
    CHECK(readTextBody(version, "survey02") == SURVEY);
    CHECK(readTextBody(db, "survey02") == "Rewritten after the version.\n");
    REQUIRE(saveText(db, texts, texts.texts[1], SURVEY));

    // A backup and its restore.
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto zip = dir.path() / "Najdorf.zip";
    REQUIRE(zipFolder(db, zip, progress, cancel).error.empty());
    CHECK(isDatabaseBackup(zip));
    const auto restored = dir.path() / "Restored.fcgdb";
    REQUIRE(unzipFolder(zip, restored, progress, cancel).error.empty());
    sameTexts(db, restored);
    CHECK(Database::open(restored)->snapshot()->games() == 3);

    // A copy of its folder, and the folder renamed.
    const auto copy = dir.path() / "Copy.fcgdb";
    fs::copy(db, copy, fs::copy_options::recursive);
    fs::remove(copy / "tournament.lock");
    sameTexts(db, copy);
    const auto renamed = dir.path() / "Renamed.fcgdb";
    fs::rename(copy, renamed);
    sameTexts(db, renamed);
    CHECK(Database::open(renamed)->snapshot()->games() == 3);
}

TEST_CASE("database texts: diagrams, game and position links as tokens") {
    CHECK(diagramToken(FEN) == "[diagram " + std::string(FEN) + "]");
    CHECK(readDiagramToken("  [diagram " + std::string(FEN) + "]  ") == FEN);
    CHECK(readDiagramToken("[diagram 8/8/8/8/8/8/8/8 w - - 0 1]") == "8/8/8/8/8/8/8/8 w - - 0 1");
    CHECK_FALSE(readDiagramToken("[diagram not a position]"));
    CHECK_FALSE(readDiagramToken("[diagram 8/8/8/8/8/8/8 w - - 0 1]"));  // seven ranks
    CHECK_FALSE(readDiagramToken("a diagram: [diagram " + std::string(FEN) + "]"));

    const PositionLink position{"the key position", FEN};
    CHECK(readPositionLink(positionLinkCommand(position)) == position);
    CHECK_FALSE(readPositionLink("[%rs position \"words\" \"no fen\"]"));

    GameLink game;
    game.label        = "Moreau – Lindqvist, Cappelle 2025";
    game.database     = "Najdorf, my analyses";
    game.number       = 1841;
    game.white        = "Moreau, Claire";
    game.black        = "Lindqvist, Erik";
    game.date         = "2025.03.02";
    game.round        = "5";
    game.ply          = 17;
    const auto text   = "## Survey\nThe novelty: " + gameLinkCommand(game) + " and the idea " +
                        positionLinkCommand(position) + ".\n\n" + diagramToken(FEN) + "\n\n```\n[diagram " +
                        std::string(FEN) + "]\n```\nIn code: `" + gameLinkCommand(game) + "`.\n";
    const auto tokens = textTokens(text);
    REQUIRE(tokens.size() == 3);
    CHECK(tokens[0].kind == TextToken::Kind::Game);
    CHECK(tokens[0].label == game.label);
    CHECK(tokens[0].game.number == 1841);
    CHECK(tokens[0].game.ply == 17);
    CHECK(text.substr(tokens[0].begin, tokens[0].end - tokens[0].begin) == gameLinkCommand(game));
    CHECK(tokens[1].kind == TextToken::Kind::Position);
    CHECK(tokens[1].fen == FEN);
    CHECK(tokens[1].label == "the key position");
    CHECK(tokens[2].kind == TextToken::Kind::Diagram);
    CHECK(tokens[2].fen == FEN);
    CHECK(text.substr(tokens[2].begin, tokens[2].end - tokens[2].begin) == diagramToken(FEN));

    CHECK(firstHeading("Words\n\n### The *Najdorf* in 2025 ##\n") == "The Najdorf in 2025");
    CHECK(firstHeading("```\n# not a heading\n```\nnone") == "");
}

TEST_CASE("database texts: the introduction as a PGN's first game without moves, written and read back") {
    const std::string body =
        "# The Najdorf in 2025\n\nThis database gathers my games and analyses of the Najdorf "
        "since 2019: 6.Bg5 first, then 6.Be3 and 6.h3.\n\n[diagram " +
        std::string(FEN) +
        "]\n\n- the games marked as models\n- the [%rs game \"Moreau – Lindqvist\" \"Najdorf\" 3 "
        "\"Moreau\" \"Lindqvist\" \"2025.03.02\" \"5\" 17] novelty\n";
    const auto pgn = introductionPgn("Introduction", body);
    // Read back as written, before games: the same title and text.
    const auto games = pgn + "\n[Event \"Open\"]\n[White \"A\"]\n[Black \"B\"]\n[Result \"1-0\"]\n\n1. e4 c5 1-0\n";
    const auto intro = pgnIntroduction(games);
    REQUIRE(intro);
    CHECK(intro->title == "Introduction");
    CHECK(intro->body == body.substr(0, body.size() - 1));  // its last line end
    CHECK(intro->game_bytes <= pgn.size());
    // The store reads it as a game without moves, the games after it as they are.
    const auto split = splitGames(games);
    REQUIRE(split.size() == 2);
    ImportedGame first;
    REQUIRE(readImportedGame(std::string(split[0]), first));
    CHECK(first.plies == 0);
    CHECK_FALSE(first.damaged);

    // A '}' would end the comment: written ')'.
    CHECK(pgnIntroduction(introductionPgn("T", body + "A brace } here.")).value().body.find('}') == std::string::npos);
    // The title from its first heading when the Event says none; CRLF read as line ends.
    auto unnamed = introductionPgn("?", body);
    std::string crlf;
    for (const char c : unnamed) crlf += c == '\n' ? std::string("\r\n") : std::string(1, c);
    const auto from_heading = pgnIntroduction(crlf);
    REQUIRE(from_heading);
    CHECK(from_heading->title == "The Najdorf in 2025");
    CHECK(from_heading->body.find('\r') == std::string::npos);

    // Not an introduction: a short comment, a first game with moves, no tags.
    CHECK_FALSE(pgnIntroduction("[Event \"Round 1\"]\n[Result \"*\"]\n\n{The games of round 1.} *\n"));
    CHECK_FALSE(pgnIntroduction("[Event \"Open\"]\n[Result \"*\"]\n\n{" + body + "} 1. e4 *\n"));
    CHECK_FALSE(pgnIntroduction("{" + body + "} *\n"));
    CHECK_FALSE(pgnIntroduction(""));

    // From a file.
    fcg::test::ScratchDir dir("texts_pgn");
    std::ofstream(dir.path() / "with intro.pgn", std::ios::binary) << games;
    std::ofstream(dir.path() / "without.pgn", std::ios::binary) << "[Event \"Open\"]\n[Result \"*\"]\n\n1. e4 *\n";
    CHECK(fileIntroduction(dir.path() / "with intro.pgn") == intro);
    CHECK_FALSE(fileIntroduction(dir.path() / "without.pgn"));
    CHECK_FALSE(fileIntroduction(dir.path() / "missing.pgn"));
}
