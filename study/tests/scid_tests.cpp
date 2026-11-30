#include <algorithm>
#include <atomic>
#include <doctest/doctest.hpp>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/import_into.hpp>
#include <study/pgn_reader.hpp>
#include <study/scid.hpp>

#include "test_games.hpp"

using namespace fcg;
using namespace fcg::study;
using namespace fcg::test;
namespace fs = std::filesystem;

// study/tests/data/scid holds Scid databases made by Scid itself from games of our own (make_scid.tcl says how): the
// 100 games of games.pgn then the 5 of scidtest.pgn, as a database of format 4 (scidtest4.*, without the 21 Chess960
// games, which that format leaves out) and of format 5 (scidtest5.*), each with Scid's PGN export of its games beside
// it. games.pgn has comments with [%clk] and [%eval], symbols, variations, [%csl] and [%cal], a start position of its
// own, and games whose moves stop at an illegal one (Scid keeps the moves before it). scidtest.pgn's game 1 has Scid's
// marks in its comments ([%draw ...], [%mark ...], [%arrow ...]), a comment before a variation's first move, nested
// variations and an alternative to a variation's first move, extra tags; it is flagged W and T. Game 2 starts from a
// position of its own, takes en passant, promotes to each piece, castles on both sides and passes (a null move);
// game 3 is a Chess960 game that castles; game 4 has ratings of other kinds (USCF, DWZ) and common tags; game 5 is
// marked deleted.

namespace {

fs::path scidData(const std::string& name) { return data("scid/" + name); }

void spit(const fs::path& file, const std::string& bytes) {
    std::ofstream out(file, std::ios::binary);
    out << bytes;
}

// Scid's PGN export, its comments' marks written as [%csl] and [%cal] as the reader writes them.
std::vector<PgnRead> exportGames(const std::string& name) {
    const auto raw = readFile(scidData(name));
    std::string text;
    for (std::size_t at = 0; at < raw.size();) {
        const auto open = raw.find('{', at);
        if (open == std::string::npos) {
            text.append(raw, at, std::string::npos);
            break;
        }
        const auto close = raw.find('}', open);
        REQUIRE(close != std::string::npos);
        text.append(raw, at, open + 1 - at);
        text += scidMarksAsCommands(std::string_view(raw).substr(open + 1, close - open - 1));
        text += '}';
        at = close + 1;
    }
    std::vector<PgnRead> games;
    for (std::string_view rest(text);;) {
        auto read = readPgnGame(rest);
        if (!read.tree) break;
        rest.remove_prefix(read.end);
        games.push_back(std::move(read));
    }
    return games;
}

std::vector<ScidGame> databaseGames(const fs::path& file, ScidReport* report = nullptr) {
    ScidDatabase db(file);
    std::vector<ScidGame> games;
    for (uint32_t r = 1; r <= db.records(); ++r)
        if (auto g = db.read(r)) games.push_back(std::move(*g));
    if (report) *report = db.report();
    return games;
}

std::string boardFen(const std::string& fen, bool chess960) {
    chess::Board board;
    board.set960(chess960);
    board.setFen(fen);
    return board.getFen();
}

void checkMove(const ReplayMove& got, const ReplayMove& want, const std::string& where) {
    INFO(where << " " << want.san);
    CHECK(got.move == want.move);
    CHECK(got.san == want.san);
    CHECK(got.mover == want.mover);
    CHECK(got.notes == want.notes);
    CHECK(got.clock_ms == want.clock_ms);
    CHECK(got.score.has_value() == want.score.has_value());
}

void checkTree(const ScidGame& got, const PgnRead& read) {
    const auto& want = *read.tree;
    CHECK(got.chess960 == read.chess960);
    CHECK(boardFen(got.tree.main.start_fen, got.chess960) == boardFen(want.main.start_fen, read.chess960));
    CHECK(got.tree.main.result == want.main.result);
    CHECK(got.tree.main.pre_comment == want.main.pre_comment);
    REQUIRE(got.tree.main.moves.size() == want.main.moves.size());
    for (std::size_t i = 0; i < want.main.moves.size(); ++i)
        checkMove(got.tree.main.moves[i], want.main.moves[i], "move " + std::to_string(i + 1));
    REQUIRE(got.tree.variations.size() == want.variations.size());
    for (std::size_t v = 0; v < want.variations.size(); ++v) {
        INFO("variation " << v);
        CHECK(got.tree.variations[v].parent == want.variations[v].parent);
        CHECK(got.tree.variations[v].from == want.variations[v].from);
        REQUIRE(got.tree.variations[v].moves.size() == want.variations[v].moves.size());
        for (std::size_t i = 0; i < want.variations[v].moves.size(); ++i)
            checkMove(got.tree.variations[v].moves[i], want.variations[v].moves[i], "move " + std::to_string(i + 1));
    }
    // The tags: Scid's export writes those of the record and of the game's data, but not the flags.
    auto tags  = std::map<std::string, std::string>(got.tree.main.headers.begin(), got.tree.main.headers.end());
    auto wants = std::map<std::string, std::string>(want.main.headers.begin(), want.main.headers.end());
    tags.erase("ScidFlags");
    for (const char* roster : {"Event", "Site", "Round", "White", "Black"})  // an empty name is "?", as in PGN
        if (wants[roster].empty()) wants[roster] = "?";
    if (got.chess960) {  // the castling rights by the rooks' files, or as KQkq
        CHECK(boardFen(tags["FEN"], true) == boardFen(wants["FEN"], true));
        tags.erase("FEN");
        wants.erase("FEN");
    }
    CHECK(tags == wants);
}

void checkDatabase(const std::string& file, const std::string& exported, ScidFormat format, std::size_t games) {
    ScidReport report;
    const auto got = databaseGames(scidData(file), &report);
    CHECK(ScidDatabase(scidData(file)).format() == format);
    auto want = exportGames(exported);
    // The export has the deleted game too, the last.
    REQUIRE(want.size() == games + 1);
    CHECK(want.back().tree->main.header("Event") == "Scid test 5");
    want.pop_back();
    CHECK(report.records == games + 1);
    CHECK(report.deleted == 1);
    CHECK(report.games == games);
    CHECK(report.damaged == 0);
    CHECK(report.unreadable == 0);
    REQUIRE(got.size() == games);
    for (std::size_t n = 0; n < games; ++n) {
        INFO(file << " game " << n + 1 << " " << want[n].tree->main.header("Event"));
        CHECK(got[n].record == n + 1);
        CHECK_FALSE(got[n].damaged);
        checkTree(got[n], want[n]);
    }
}

const ScidGame& byEvent(const std::vector<ScidGame>& games, const std::string& event) {
    const auto it = std::find_if(games.begin(), games.end(),
                                 [&](const ScidGame& g) { return g.tree.main.header("Event") == event; });
    REQUIRE(it != games.end());
    return *it;
}

}  // namespace

TEST_CASE("Scid database of format 4: its games as Scid writes them out") {
    checkDatabase("scidtest4.si4", "scidtest4-export.pgn", ScidFormat::Scid4, 103);
}

TEST_CASE("Scid database of format 5: its games as Scid writes them out") {
    checkDatabase("scidtest5.si5", "scidtest5-export.pgn", ScidFormat::Scid5, 124);
}

TEST_CASE("Scid databases: the marks of Scid's comments as coloured squares and arrows, the flags as a tag") {
    for (const char* file : {"scidtest4.si4", "scidtest5.si5"}) {
        CAPTURE(file);
        const auto games = databaseGames(scidData(file));
        const auto& g    = byEvent(games, "Scid test 1");
        const auto& main = g.tree.main;
        CHECK(main.header("ScidFlags") == "WT");
        CHECK(main.pre_comment == "A game of our own, with Scid's marks.");
        REQUIRE(main.moves.size() == 35);
        const auto sq  = [](char colour, int from) { return BoardMark{colour, static_cast<int8_t>(from), -1}; };
        const auto arr = [](char colour, int from, int to) {
            return BoardMark{colour, static_cast<int8_t>(from), static_cast<int8_t>(to)};
        };
        // 1.e4 {[%draw full,e4,red] The centre. [%draw arrow,g1,f3,green]}
        CHECK(main.moves[0].notes.after == "The centre.");
        CHECK(main.moves[0].notes.squares == std::vector<BoardMark>{sq('R', 28)});
        CHECK(main.moves[0].notes.arrows == std::vector<BoardMark>{arr('G', 6, 21)});
        // 6.Qe2 {[%arrow d1 e2 blue] ...}: a queen's diagonal move, two bytes in Scid's games.
        CHECK(main.moves[10].san == "Qe2");
        CHECK(main.moves[10].notes.arrows == std::vector<BoardMark>{arr('B', 3, 12)});
        // 15.Bc2 {[%draw circle,d5,#0000ff] [%draw X,c3,green]}: a circle and a letter, squares.
        CHECK(main.moves[28].notes.after.empty());
        CHECK(main.moves[28].notes.squares == (std::vector<BoardMark>{sq('B', 35), sq('G', 18)}));
        // 16...Qd3? {[%csl Rd3][%cal Gc2d3,Ge2d3]}: ChessBase's commands, read as in a PGN file.
        CHECK(main.moves[31].notes.nags == std::vector<uint8_t>{2});
        CHECK(main.moves[31].notes.squares == std::vector<BoardMark>{sq('R', 19)});
        CHECK(main.moves[31].notes.arrows == (std::vector<BoardMark>{arr('G', 10, 19), arr('G', 12, 19)}));
        // The variations: 3.Bc4 (with 3...Nf6 and 4.b4 in it), the Scotch with a comment before its first move, and
        // in it 3.Nc3, an alternative to its first move.
        REQUIRE(g.tree.variations.size() == 5);
        CHECK(g.tree.variations[0].moves.front().san == "Bc4");
        const auto& scotch = g.tree.variations[3];
        CHECK(scotch.moves.front().san == "d4");
        CHECK(scotch.moves.front().notes.before == "The Scotch.");
        CHECK(g.tree.variations[4].moves.front().san == "Nc3");
        CHECK(g.tree.variations[4].parent == 3);
        CHECK(g.tree.variations[4].from == 4);
        const auto& knights = g.tree.variations[1];
        CHECK(knights.moves.front().notes.squares == std::vector<BoardMark>{sq('Y', 45)});
        CHECK(knights.moves.front().notes.after == "The two knights.");
        // Game 4: ratings of other kinds keep their names, and the common tags come back.
        const auto& qgd = byEvent(games, "Scid test 4");
        CHECK(qgd.tree.main.header("WhiteUSCF") == "1900");
        CHECK(qgd.tree.main.header("BlackDWZ") == "1850");
        CHECK(qgd.tree.main.header("Opening") == "Queen's Gambit Declined");
        CHECK(qgd.tree.main.header("Source") == "RookStudio tests");
        CHECK(qgd.tree.main.header("WhiteElo").empty());
    }
}

TEST_CASE("Scid databases: a start of its own, en passant, every promotion, both castlings, a null move, Chess960") {
    for (const char* file : {"scidtest4.si4", "scidtest5.si5"}) {
        CAPTURE(file);
        const auto games = databaseGames(scidData(file));
        const auto& g    = byEvent(games, "Scid test 2");
        CHECK(g.tree.main.start_fen == "4k3/1P4P1/8/3pP3/8/8/8/R3K2R w KQ d6 0 1");
        std::vector<std::string> sans;
        for (const auto& m : g.tree.main.moves) sans.push_back(m.san);
        CHECK(sans == std::vector<std::string>{"exd6", "Kd7", "b8=N+", "Kxd6", "g8=Q", "Kc5", "O-O", "Kb4", "Qb3+",
                                               "Kc5", "Qb5+", "Kd4"});
        REQUIRE(g.tree.variations.size() == 4);
        CHECK(g.tree.variations[0].moves.front().san == "b8=Q");
        CHECK(g.tree.variations[0].moves.back().san == "O-O-O");
        CHECK(g.tree.variations[1].moves.front().san == "b8=R");
        CHECK(g.tree.variations[2].moves.front().san == "b8=B");
        CHECK(g.tree.variations[3].moves.front().san == "--");
        CHECK(g.tree.variations[3].moves.front().notes.after == "A pass.");
    }
    // Format 4 leaves Chess960 out; format 5 keeps it, and its castling.
    const auto four = databaseGames(scidData("scidtest4.si4"));
    CHECK(std::none_of(four.begin(), four.end(), [](const ScidGame& g) { return g.chess960; }));
    const auto five = databaseGames(scidData("scidtest5.si5"));
    const auto& c   = byEvent(five, "Scid test 3");
    CHECK(c.chess960);
    REQUIRE(c.tree.main.moves.size() == 6);
    CHECK(c.tree.main.moves[2].san == "O-O");
    CHECK(c.tree.main.moves[3].san == "O-O");
    CHECK(c.tree.main.moves[2].move.typeOf() == chess::Move::CASTLING);
}

TEST_CASE("Scid's marks as [%csl] and [%cal]: their kinds and colours, the rest of the comment kept") {
    CHECK(scidMarksAsCommands("Weak. [%draw full,d6,red] Now.") == "Weak.  Now. [%csl Rd6]");
    CHECK(scidMarksAsCommands("[%draw arrow,c3,d5,green]") == " [%cal Gc3d5]");
    CHECK(scidMarksAsCommands("[%arrow c3 d5 red] [%arrow c4 d5 blue]") == "  [%cal Rc3d5,Bc4d5]");
    CHECK(scidMarksAsCommands("[%mark e4 green][%mark e5]") == " [%csl Ge4,Re5]");
    CHECK(scidMarksAsCommands("[%draw circle, b5,#000070]") == " [%csl Bb5]");
    CHECK(scidMarksAsCommands("[%draw X,d5,#ff0]") == " [%csl Yd5]");
    CHECK(scidMarksAsCommands("[%draw h4]") == " [%csl Rh4]");
    CHECK(scidMarksAsCommands("[%draw disk,a1,orange]") == " [%csl Ya1]");
    CHECK(scidMarksAsCommands("[%draw tux,h8,purple]") == " [%csl Rh8]");
    // What is not a mark of Scid's stays as it was: other commands, a mark without a square, a "[%" with no end.
    CHECK(scidMarksAsCommands("[%clk 0:01:00] [%csl Ge4]") == "[%clk 0:01:00] [%csl Ge4]");
    CHECK(scidMarksAsCommands("[%draw full,z9,red]") == "[%draw full,z9,red]");
    CHECK(scidMarksAsCommands("open [%draw full,e4") == "open [%draw full,e4");
}

TEST_CASE("Scid database: opened by any of its files, refused with a readable message without one") {
    CHECK(isScid("Games.si4"));
    CHECK(isScid("old.SG4"));
    CHECK(isScid("new.sn5"));
    CHECK_FALSE(isScid("games.pgn"));
    CHECK_FALSE(isScid("games.si3"));
    const auto dir = fs::temp_directory_path() / "scid-open";
    for (const char* v : {"4", "5"}) {
        CAPTURE(v);
        fs::remove_all(dir);
        fs::create_directories(dir);
        for (const char* kind : {"i", "n", "g"})
            fs::copy_file(scidData(std::string("scidtest") + v + ".s" + kind + v),
                          dir / (std::string("Base.S") + static_cast<char>(std::toupper(kind[0])) + v));
        for (const char* kind : {"I", "N", "G"}) {  // its files in capitals, found whatever the case
            ScidDatabase db(dir / (std::string("Base.S") + kind + v));
            CHECK(db.records() == (v[0] == '4' ? 104u : 125u));
        }
        fs::remove(dir / (std::string("Base.SG") + v));
        try {
            ScidDatabase db(dir / (std::string("Base.SI") + v));
            FAIL("a database without its games opened");
        } catch (const std::runtime_error& e) {
            CHECK(std::string(e.what()).find("Base.sg" + std::string(v)) != std::string::npos);
        }
    }
    // A file of another kind under the name of an index.
    fs::remove_all(dir);
    fs::create_directories(dir);
    for (const char* ext : {".si4", ".sn4", ".sg4"}) spit(dir / (std::string("Base") + ext), "not a database at all");
    CHECK_THROWS_AS(ScidDatabase(dir / "Base.si4"), std::runtime_error);
}

TEST_CASE("Scid databases: truncated and garbled copies are refused or read as damaged, never past their files") {
    const auto readAll = [](const fs::path& file, ScidReport& report) {
        try {
            ScidDatabase db(file);
            for (uint32_t r = 1; r <= db.records(); ++r) (void)db.read(r);
            for (uint32_t r = db.records(); r >= 1; --r) (void)db.read(r);
            report = db.report();
            return true;
        } catch (const std::runtime_error&) {
            return false;
        }
    };
    std::mt19937 random(20261130);
    int opened = 0, refused = 0, damaged = 0;
    for (const char* v : {"4", "5"}) {
        for (const char* kind : {"i", "n", "g"}) {
            const std::string ext = std::string(".s") + kind + v;
            const auto original   = readFile(scidData(std::string("scidtest") + v + ext));
            const auto dir        = fs::temp_directory_path() / "scid-damage";
            const auto reset      = [&] {
                fs::remove_all(dir);
                fs::create_directories(dir);
                for (const char* k : {"i", "n", "g"}) {
                    const std::string e = std::string(".s") + k + v;
                    fs::copy_file(scidData(std::string("scidtest") + v + e), dir / ("Base" + e));
                }
            };
            const auto file = dir / (std::string("Base.si") + v);
            for (const std::size_t cut :
                 {std::size_t{0}, std::size_t{1}, original.size() / 3, original.size() / 2, original.size() - 1}) {
                INFO(ext << " cut at " << cut);
                reset();
                spit(dir / ("Base" + ext), original.substr(0, cut));
                ScidReport report;
                if (readAll(file, report)) {
                    ++opened;
                    damaged += report.damaged + report.unreadable > 0;
                } else {
                    ++refused;
                }
            }
            for (int round = 0; round < 24; ++round) {
                INFO(ext << " garbled, round " << round);
                reset();
                auto bytes = original;
                for (int k = 0; k < 1 + round % 4; ++k) bytes[random() % bytes.size()] = static_cast<char>(random());
                const std::size_t run = random() % bytes.size();
                for (std::size_t i = run; i < std::min(bytes.size(), run + 1 + round); ++i) bytes[i] = '\xff';
                spit(dir / ("Base" + ext), bytes);
                ScidReport report;
                if (readAll(file, report))
                    ++opened;
                else
                    ++refused;
            }
        }
    }
    MESSAGE("damaged copies: " << opened << " opened (" << damaged << " of the cut ones with damage reported), "
                               << refused << " refused");
    CHECK(opened > 0);
    CHECK(refused > 0);
    CHECK(damaged > 0);
}

TEST_CASE("Scid databases in a .zip and in a .7z: the games of the database beside them") {
    // A zip with the database in a folder and a Mac's resource fork; a solid 7z in LZMA2; a 7z in LZMA, a folder for
    // each file, the readme's passed over (make_scid.tcl).
    for (const auto& [archive, plain] : {std::pair{"scidtest4.zip", "scidtest4.si4"},
                                         {"scidtest5.7z", "scidtest5.si5"},
                                         {"scidtest4.7z", "scidtest4.si4"}}) {
        CAPTURE(archive);
        CHECK(isScid(scidData(archive)));
        CHECK(isScidArchive(scidData(archive)));
        ScidDatabase db(scidData(archive));
        CHECK(db.format() == ScidDatabase(scidData(plain)).format());
        CHECK(db.records() == ScidDatabase(scidData(plain)).records());
        ScidReport report, plain_report;
        const auto got  = databaseGames(scidData(archive), &report);
        const auto want = databaseGames(scidData(plain), &plain_report);
        REQUIRE(got.size() == want.size());
        for (std::size_t n = 0; n < want.size(); ++n) {
            INFO("game " << n + 1);
            CHECK(got[n].tree.main.headers == want[n].tree.main.headers);
            CHECK(got[n].tree.main.moves.size() == want[n].tree.main.moves.size());
            CHECK(got[n].tree.variations.size() == want[n].tree.variations.size());
        }
        CHECK(report.deleted == 1);
        CHECK(report.damaged == plain_report.damaged);
        CHECK(report.unreadable == 0);
    }
    // Archives of PGN files are not Scid databases; a file named .zip that is none is not either.
    for (const char* other : {"games.zip", "stored.zip", "games.7z", "several.7z", "games.pgn"}) {
        CAPTURE(other);
        CHECK_FALSE(isScidArchive(data(other)));
        CHECK_FALSE(isScid(data(other)));
    }
    const auto dir = fs::temp_directory_path() / "scid-archives";
    fs::remove_all(dir);
    fs::create_directories(dir);
    spit(dir / "fake.zip", "not an archive at all");
    spit(dir / "fake.7z", "not an archive at all");
    CHECK_FALSE(isScid(dir / "fake.zip"));
    CHECK_FALSE(isScid(dir / "fake.7z"));
    CHECK_THROWS_AS(ScidDatabase(dir / "fake.zip"), std::runtime_error);
    CHECK_THROWS_AS(ScidDatabase(dir / "fake.7z"), std::runtime_error);
    try {
        ScidDatabase db(data("games.zip"));
        FAIL("a zip of PGN files opened as a Scid database");
    } catch (const std::runtime_error& e) {
        CHECK(std::string(e.what()).find("no Scid database") != std::string::npos);
    }
    // A zip without the database's games: named in the message. The games' file renamed in the archive's own bytes,
    // its directory's and its local header's names (.sg4 becomes .sx4).
    auto renamed = readFile(scidData("scidtest4.zip"));
    for (std::size_t at = 0; (at = renamed.find(".sg4", at)) != std::string::npos; ++at) renamed[at + 2] = 'x';
    spit(dir / "without-games.zip", renamed);
    try {
        ScidDatabase db(dir / "without-games.zip");
        FAIL("an archive without its games opened");
    } catch (const std::runtime_error& e) {
        CHECK(std::string(e.what()).find(".sg4 is missing") != std::string::npos);
    }
    // Truncated and garbled archives: refused, or read as damaged, never past their bytes.
    std::mt19937 random(20261201);
    for (const char* archive : {"scidtest4.zip", "scidtest5.7z", "scidtest4.7z"}) {
        const auto original = readFile(scidData(archive));
        for (int round = 0; round < 40; ++round) {
            INFO(archive << " round " << round);
            auto bytes = original;
            if (round % 4 == 0) {
                bytes.resize(random() % bytes.size());
            } else {
                for (int k = 0; k < 1 + round % 5; ++k) bytes[random() % bytes.size()] = static_cast<char>(random());
            }
            const auto file = dir / (std::string("damaged") + fs::path(archive).extension().string());
            spit(file, bytes);
            (void)isScid(file);
            try {
                ScidDatabase db(file);
                for (uint32_t r = 1; r <= db.records(); ++r) (void)db.read(r);
                for (uint32_t r = db.records(); r >= 1; --r) (void)db.read(r);
            } catch (const std::runtime_error&) {
            }
        }
    }
}

TEST_CASE("Scid databases: copied into a database, then again: only new games come in") {
    const auto dir = fs::temp_directory_path() / "scid-into";
    fs::remove_all(dir);
    auto db = Database::create(dir / "Copy.fcgdb");
    for (const char* name : {"scidtest5.si5", "scidtest4.sg4", "scidtest5.sn5", "scidtest5.7z", "scidtest4.zip"}) {
        CAPTURE(name);
        ImportProgress progress;
        std::atomic<bool> cancel{false};
        const auto done = importInto(*db, scidData(name), {}, progress, cancel);
        CHECK(done.error.empty());
        CHECK(done.read.error.empty());
        REQUIRE(done.scid.has_value());
        CHECK(done.scid->deleted == 1);
        CHECK_FALSE(done.chessbase.has_value());
        // The first copy brings every game but the deleted one; the format 4 one, the same games without Chess960's,
        // brings none; the first again, none, and so do the archives of either.
        if (std::string(name) == "scidtest5.si5") {
            CHECK(done.added == 124);
            CHECK(progress.bytes.load() == progress.total_bytes.load());
        } else {
            CHECK(done.added == 0);
            CHECK(done.duplicates == (std::string(name).starts_with("scidtest4") ? 103u : 124u));
        }
    }
    CHECK(db->snapshot()->games() == 124);
}
