#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <study/chessbase.hpp>
#include <study/imported_game.hpp>
#include <study/pgn_reader.hpp>
#include <study/repertoire.hpp>
#include <study/scan_board.hpp>
#include <study/store_error.hpp>

#include "console.hpp"
#include "databases.hpp"
#include "notice.hpp"
#include "repairs.hpp"
#include "test_support.hpp"

namespace fs = std::filesystem;
using namespace fcg;
using fcg::test::ScratchDir;

namespace {

// `count` short games, each its own.
fs::path pgnFile(const fs::path& dir, int count) {
    const auto file = dir / "games.pgn";
    std::ofstream out(file, std::ios::binary);
    const char* replies[] = {"e5", "c5", "e6", "c6", "d6", "g6", "Nf6", "d5"};
    for (int i = 0; i < count; ++i) {
        out << "[Event \"Test\"]\n[Round \"" << i << "\"]\n[White \"A" << i << "\"]\n[Black \"B" << i
            << "\"]\n[Result \"1-0\"]\n\n1. e4 " << replies[i % 8] << " 2. Nf3 1-0\n\n";
    }
    return file;
}

// `count` short games, each its own, numbered from `from`.
std::vector<study::ImportedGame> someGames(int count, int from = 0) {
    std::vector<study::ImportedGame> out;
    const char* replies[] = {"e5", "c5", "e6", "c6", "d6", "g6", "Nf6", "d5"};
    for (int i = from; i < from + count; ++i) {
        study::ImportedGame g;
        const auto text = "[Event \"Test\"]\n[Round \"" + std::to_string(i) + "\"]\n[White \"A" + std::to_string(i) +
                          "\"]\n[Black \"B\"]\n[Result \"1-0\"]\n\n1. e4 " + replies[i % 8] + " 2. Nf3 1-0\n";
        REQUIRE(study::readImportedGame(text, g));
        out.push_back(std::move(g));
    }
    return out;
}

// The study's test data: archives of our own test games.
fs::path studyData(const std::string& name) { return test::sourcePath() / "study" / "tests" / "data" / name; }

std::optional<study::DatabaseImport> imported(DatabaseShelf& shelf) {
    std::optional<study::DatabaseImport> report;
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (!(report = shelf.finishedImport()) && std::chrono::steady_clock::now() < give_up)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return report;
}

}  // namespace

TEST_CASE("databases: a database that cannot be opened keeps the store's code up to the list (#141)") {
    const ScratchDir profile("shelf-unopened");
    fs::path folder;
    {
        JobGroup jobs;
        DatabaseShelf shelf(jobs, profile);
        folder = shelf.entries()[shelf.create("Damaged")].folder;
    }
    // Its manifest damaged on the disk since: said on the list in the user's words, the code beside them.
    std::ofstream(folder / "manifest.json", std::ios::binary | std::ios::trunc) << "{ not json";
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    REQUIRE(shelf.entries().size() == 1);
    CHECK_FALSE(shelf.open(0));
    const auto facts = shelf.facts(0);
    CHECK(facts.error.code == study::StoreErrc::Damaged);
    CHECK(facts.error.said == "a file of the database is damaged");

    // A folder that holds no database, added by hand: refused, its code kept as well.
    const ScratchDir empty("shelf-unopened-empty");
    fs::create_directories(empty.path() / "Empty.fcgdb");
    std::ofstream(empty.path() / "Empty.fcgdb" / "manifest.json", std::ios::binary) << "{}";
    const auto added = shelf.add(empty.path() / "Empty.fcgdb");
    CHECK_FALSE(shelf.open(added));
    CHECK(shelf.facts(added).error.code == study::StoreErrc::NotADatabase);
    CHECK(shelf.facts(added).error.said == "the folder holds no database");
}

TEST_CASE("databases: made, added, removed, and listed again from databases.json") {
    const ScratchDir profile("shelf-profile");
    std::size_t made = 0;
    {
        JobGroup jobs;
        DatabaseShelf shelf(jobs, profile);
        CHECK(shelf.entries().empty());
        made = shelf.create("Mes parties");
        CHECK(shelf.entries()[made].name == "Mes parties");
        CHECK(fs::is_regular_file(shelf.entries()[made].folder / "manifest.json"));
        // The same name again: made unique, in a folder of its own.
        const auto twice = shelf.create("Mes parties");
        CHECK(shelf.entries()[twice].name == "Mes parties (2)");
        CHECK(shelf.entries()[twice].folder != shelf.entries()[made].folder);
        // A name a folder cannot carry.
        const auto odd = shelf.create("a/b:c");
        CHECK(shelf.entries()[odd].folder.filename() == "a_b_c.fcgdb");
        CHECK(shelf.facts(made).games == 0);
        CHECK(shelf.facts(made).error.empty());
    }
    {
        JobGroup jobs;
        DatabaseShelf shelf(jobs, profile);
        REQUIRE(shelf.entries().size() == 3);
        CHECK(shelf.entries()[1].name == "Mes parties (2)");
        const auto folder = shelf.entries()[1].folder;
        shelf.remove(1);
        CHECK(shelf.entries().size() == 2);
        CHECK(fs::exists(folder));  // its files stay
        // Added back as a folder; added twice, listed once.
        const auto back = shelf.add(folder);
        CHECK(shelf.add(folder) == back);
        CHECK(shelf.entries().size() == 3);
        CHECK_THROWS(shelf.add(profile));  // no manifest: no database
    }
}

TEST_CASE("databases: a kind and a description kept, the scratch database made once and listed first (#156, #157)") {
    const ScratchDir profile("shelf-kinds");
    {
        JobGroup jobs;
        DatabaseShelf shelf(jobs, profile);
        const auto a = shelf.create("Najdorf");
        CHECK(shelf.entries()[a].kind == "games");
        shelf.setKind(a, "openings");
        shelf.setKind(a, "nonsense");  // not a kind: left as it was
        shelf.setDescription(a, "The Najdorf lines, annotated.");
        shelf.create("Club");
        const auto scratch = shelf.scratch("Scratch");
        CHECK(scratch == 0);
        CHECK(shelf.entries()[0].kind == "scratch");
        CHECK(shelf.entries()[0].name == "Scratch");
        CHECK(shelf.scratch("Scratch") == 0);  // made once
        CHECK(shelf.entries().size() == 3);
        CHECK(shelf.entries()[1].name == "Najdorf");
    }
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    REQUIRE(shelf.entries().size() == 3);
    CHECK(shelf.entries()[0].kind == "scratch");
    CHECK(shelf.entries()[1].kind == "openings");
    CHECK(shelf.entries()[1].description == "The Najdorf lines, annotated.");
    CHECK(shelf.entries()[2].kind == "games");
    CHECK(shelf.entries()[2].description.empty());
}

TEST_CASE("databases: renamed with its folder, a version made before a change and restored as a new database (#157)") {
    const ScratchDir profile("shelf-versions");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto made = shelf.create("Najdorf");
    shelf.open(made)->append(someGames(3));
    CHECK(shelf.versions(made).empty());
    std::string error;
    REQUIRE(shelf.makeVersion(made, "import", "games.pgn", &error));
    CHECK(error.empty());
    shelf.open(made)->append(someGames(5, 10));
    CHECK(shelf.facts(made).games == 8);
    shelf.rename(made, "Najdorf 2026");
    CHECK(shelf.entries()[made].name == "Najdorf 2026");
    CHECK(shelf.entries()[made].folder.filename() == "Najdorf 2026.fcgdb");
    CHECK(fs::is_directory(shelf.entries()[made].folder));
    CHECK_THROWS(shelf.rename(made, "  "));
    const auto versions = shelf.versions(made);  // its versions followed it
    REQUIRE(versions.size() == 1);
    CHECK(versions[0].why == "import");
    CHECK(versions[0].games == 3);
    const auto restored = shelf.restoreVersion(versions[0], "Najdorf before");
    CHECK(shelf.entries()[restored].name == "Najdorf before");
    CHECK(shelf.facts(restored).games == 3);
    CHECK(shelf.facts(made).games == 8);  // the database itself untouched
    // The last three kept.
    for (int i = 0; i < 4; ++i) REQUIRE(shelf.makeVersion(made, "compact"));
    CHECK(shelf.versions(made).size() == 3);
}

TEST_CASE("databases: an import in the background, then the database's opening tree built") {
    const ScratchDir profile("shelf-import");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto index = shelf.create("Test");
    // Written once: written again while the import reads it, it is empty for a moment.
    const auto file = pgnFile(profile, 40);
    REQUIRE(shelf.startImport(index, file));
    CHECK_FALSE(shelf.startImport(index, file));  // one at a time
    std::optional<study::DatabaseImport> report;
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (!(report = shelf.finishedImport()) && std::chrono::steady_clock::now() < give_up)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    REQUIRE(report);
    CHECK(report->error.empty());
    CHECK(report->added == 40);
    CHECK(shelf.import() == nullptr);
    const auto facts = shelf.facts(index);
    CHECK(facts.games == 40);
    CHECK(facts.tree);
    CHECK(facts.bytes > 0);
    // Again: the games it has are left out.
    REQUIRE(shelf.startImport(index, profile / "games.pgn"));
    report.reset();
    while (!(report = shelf.finishedImport()) && std::chrono::steady_clock::now() < give_up)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    REQUIRE(report);
    CHECK(report->added == 0);
    CHECK(report->duplicates == 40);
}

TEST_CASE("databases: a cancelled import keeps what was committed") {
    const ScratchDir profile("shelf-cancel");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto index = shelf.create("Test");
    REQUIRE(shelf.startImport(index, pgnFile(profile, 20)));
    shelf.cancelImport();
    std::optional<study::DatabaseImport> report;
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (!(report = shelf.finishedImport()) && std::chrono::steady_clock::now() < give_up)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    REQUIRE(report);
    CHECK(shelf.facts(index).games == report->added);
}

TEST_CASE("databases: at quit, the import, the tree being built and the one asked for after it are cancelled") {
    const ScratchDir profile("shelf-quit");
    JobGroup jobs;
    auto shelf        = std::make_unique<DatabaseShelf>(jobs, profile);
    const auto first  = shelf->create("First");
    const auto second = shelf->create("Second");
    REQUIRE(shelf->startImport(first, pgnFile(profile, 40)));
    REQUIRE(imported(*shelf));
    // A tree being built, another asked for after it, an import beside them (#98).
    shelf->rebuildTree(first);
    shelf->rebuildTree(second);
    auto* job = shelf->treeJob();
    REQUIRE(job);
    CHECK(job->index == first);
    REQUIRE(shelf->startImport(second, pgnFile(profile, 40)));
    shelf->cancelAll();
    CHECK(job->cancel);
    REQUIRE(shelf->import());
    CHECK(shelf->import()->cancel);
    REQUIRE(imported(*shelf));
    // Once the build cancelled ended, none follows it.
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (!shelf->pollTreeJob() && std::chrono::steady_clock::now() < give_up)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    CHECK(shelf->treeJob() == nullptr);
    // A shelf that goes during a build cancels it and parks it, without waiting (#105): its group waits for it.
    shelf->rebuildTree(first);
    REQUIRE(shelf->treeJob());
    shelf.reset();
    CHECK(jobs.parked() == 1);
    jobs.wait();
    CHECK(jobs.parked() == 0);
}

TEST_CASE("databases: a database removed, the tree builds of the others keep their database; its own is cancelled") {
    const ScratchDir profile("shelf-remove-tree");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto a       = shelf.create("A");
    const auto b       = shelf.create("B");
    const auto c       = shelf.create("C");
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    const auto ended   = [&] {
        while (!shelf.pollTreeJob() && std::chrono::steady_clock::now() < give_up)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
    };
    // C's tree being built, B's asked for after it; A removed: both follow their database (#101).
    shelf.rebuildTree(c);
    shelf.rebuildTree(b);
    REQUIRE(shelf.treeJob());
    shelf.remove(a);
    REQUIRE(shelf.entries().size() == 2);
    REQUIRE(shelf.treeJob());
    CHECK(shelf.entries()[shelf.treeJob()->index].name == "C");
    ended();  // C's ends, B's starts
    REQUIRE(shelf.treeJob());
    CHECK(shelf.entries()[shelf.treeJob()->index].name == "B");
    ended();
    CHECK(shelf.treeJob() == nullptr);

    // The database whose tree is being built removed: its build cancelled, shown for no database, and the build asked
    // for after it, another database's, follows once it ended.
    const auto d = shelf.create("D");
    shelf.rebuildTree(0);  // B's
    shelf.rebuildTree(d);
    auto* job = shelf.treeJob();
    REQUIRE(job);
    CHECK(shelf.entries()[job->index].name == "B");
    shelf.remove(0);
    CHECK(job->cancel);
    CHECK(shelf.treeJob() == nullptr);  // B's, ending, belongs to none
    ended();
    REQUIRE(shelf.treeJob());
    CHECK(shelf.entries()[shelf.treeJob()->index].name == "D");
    ended();

    // A build asked for the database removed is forgotten.
    const auto e = shelf.create("E");
    shelf.rebuildTree(e);  // E's runs
    shelf.rebuildTree(0);  // C's asked for after it
    shelf.remove(0);
    REQUIRE(shelf.treeJob());
    CHECK(shelf.entries()[shelf.treeJob()->index].name == "E");
    ended();
    CHECK(shelf.treeJob() == nullptr);
}

TEST_CASE("databases: a database removed during its import: the import parked, the database let go once it ended") {
    const ScratchDir profile("shelf-remove-import");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto index  = shelf.create("Imported");
    const auto folder = shelf.entries()[index].folder;
    REQUIRE(shelf.startImport(index, pgnFile(profile, 3000)));
    shelf.remove(index);  // cancelled and parked, never waited for (#105)
    CHECK(shelf.import() == nullptr);
    CHECK(jobs.parked() == 1);
    CHECK(shelf.entries().empty());
    // Another import may start at once, into another database.
    const auto other = shelf.create("Other");
    REQUIRE(shelf.startImport(other, pgnFile(profile, 10)));
    REQUIRE(imported(shelf));
    jobs.wait();
    CHECK(jobs.parked() == 0);
    // The import's task let go of the database: listed again, it is written here, its files kept.
    const auto again = shelf.add(folder);
    const auto db    = shelf.open(again);
    REQUIRE(db);
    CHECK_FALSE(db->readOnly());
    CHECK(shelf.facts(again).error.empty());
}

TEST_CASE("databases: a database discarded during its import: its folder removed once the import let go of it") {
    const ScratchDir profile("shelf-discard-import");
    JobGroup jobs;
    fs::path folder;
    {
        DatabaseShelf shelf(jobs, profile);
        const auto index = shelf.create("Imported");
        folder           = shelf.entries()[index].folder;
        REQUIRE(shelf.startImport(index, pgnFile(profile, 3000)));
        shelf.discard(index);  // the import parked, holding the database: its folder stays meanwhile (#105)
        CHECK(shelf.entries().empty());
        CHECK(jobs.parked() == 1);
        CHECK(fs::exists(folder));
        jobs.wait();  // as App waits for its jobs before its members go
    }
    CHECK_FALSE(fs::exists(folder));
}

TEST_CASE("databases: the linked databases no longer listed: their refreshes parked, never waited for") {
    const ScratchDir profile("shelf-linked-dropped");
    const auto file = pgnFile(profile, 2000);
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    shelf.setLinked({{"games.pgn", study::LinkedSource{study::LinkedSource::Kind::PgnFile, file}}});
    REQUIRE(shelf.entries().size() == 1);
    shelf.refresh(0);
    shelf.setLinked({});  // its refresh cancelled and parked, ended or not (#105)
    CHECK(shelf.entries().empty());
    CHECK(jobs.parked() == 1);
    jobs.wait();
    CHECK(jobs.parked() == 0);
}

TEST_CASE("databases: the quick filter's words, a year, an ECO code and a result told apart") {
    auto f = quickFilter("  carlsen  b9 2024 1-0 ");
    CHECK(f.words == "carlsen");
    CHECK(f.date_from == study::packDate("2024.01.01"));
    CHECK(f.date_to == study::packDate("2024.12.31"));
    CHECK(f.eco_from == study::packEco("B90"));
    CHECK(f.eco_to == study::packEco("B99"));
    CHECK(f.result == '1');
    f = quickFilter("Kasparov Topalov C");
    CHECK(f.words == "Kasparov Topalov");
    CHECK(f.eco_from == study::packEco("C00"));
    CHECK(f.eco_to == study::packEco("C99"));
    f = quickFilter("½ 99 E97");
    CHECK(f.result == '=');
    CHECK(f.words == "99");  // not a year
    CHECK(f.eco_from == study::packEco("E97"));
    CHECK(f.eco_to == study::packEco("E97"));
    CHECK(quickFilter("").empty());
}

TEST_CASE("databases: a game of a list in one line, its year only when its date has one (#170)") {
    CHECK(playersAndYear("Sorel", "Vidal", study::packDate("2019.05.12")) == "Sorel – Vidal, 2019");
    CHECK(playersAndYear("Sorel", "Vidal", study::packDate("2019.??.??")) == "Sorel – Vidal, 2019");
    // Undated: the players alone, not "Sorel – Vidal, 0".
    CHECK(playersAndYear("Sorel", "Vidal", 0) == "Sorel – Vidal");
    CHECK(playersAndYear("Sorel", "Vidal", study::packDate("????.??.??")) == "Sorel – Vidal");
}

TEST_CASE("databases: a PGN file read as a database without a copy, after the user's own") {
    const ScratchDir profile("shelf-linked");
    const auto file = pgnFile(profile, 25);
    {
        JobGroup jobs;
        DatabaseShelf shelf(jobs, profile);
        shelf.create("Mine");
        shelf.setLinked({{"games.pgn", study::LinkedSource{study::LinkedSource::Kind::PgnFile, file}}});
        REQUIRE(shelf.entries().size() == 2);
        CHECK_FALSE(shelf.entries()[0].source);
        REQUIRE(shelf.entries()[1].source);
        shelf.refresh(1);
        const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while (shelf.refreshing(1) && std::chrono::steady_clock::now() < give_up)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        CHECK(shelf.facts(1).games == 25);
        CHECK_FALSE(shelf.startImport(1, file));  // never written but by its refresh
        shelf.remove(1);                          // not removed: it is listed from its source
        CHECK(shelf.entries().size() == 2);
        // A database made now goes before the linked ones.
        CHECK(shelf.create("Mine too") == 1);
        CHECK(shelf.entries()[2].source);
        // The same source again keeps it as it is.
        shelf.setLinked({{"renamed", study::LinkedSource{study::LinkedSource::Kind::PgnFile, file}}});
        CHECK(shelf.entries()[2].name == "renamed");
        CHECK(shelf.facts(2).games == 25);
    }
    JobGroup jobs;
    DatabaseShelf again(jobs, profile);
    CHECK(again.entries().size() == 2);  // databases.json keeps the user's own only
}

TEST_CASE("databases: an archive's wrong password, a file that is no text: nothing imported, the database discarded") {
    const ScratchDir profile("shelf-refused");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    // Archives of our own test games, enciphered with this password.
    const std::string password = "rstest20";
    for (const char* name : {"cbtest1.cbz", "cbtest2.2cbz"}) {
        INFO(name);
        const auto file = studyData(std::string("chessbase/") + name);
        CHECK(study::archivePasswordFits(file, password));
        CHECK_FALSE(study::archivePasswordFits(file, "wrongpwd"));
        const auto index = shelf.create(fs::path(name).stem().string());
        REQUIRE(shelf.startImport(index, file, "wrongpwd"));
        auto report = imported(shelf);
        REQUIRE(report);
        CHECK(report->added == 0);
        CHECK(report->read.error.find("wrong password") != std::string::npos);
        // Made for it, it is not kept.
        const auto folder = shelf.entries()[index].folder;
        shelf.discard(index);
        CHECK(shelf.entries().empty());
        CHECK_FALSE(fs::exists(folder));
        // With its password, its 35 games.
        const auto again = shelf.create(fs::path(name).stem().string());
        REQUIRE(shelf.startImport(again, file, password));
        report = imported(shelf);
        REQUIRE(report);
        CHECK(report->read.error.empty());
        CHECK(report->added == 35);
        CHECK(report->damaged == 0);
        shelf.remove(again);
    }
    // A file of bytes that are not text, given as a PGN.
    std::ifstream in(studyData("chessbase/cbtest2.2cbz"), std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto binary = profile / "games.pgn";
    std::ofstream(binary, std::ios::binary).write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    const auto index = shelf.create("games");
    REQUIRE(shelf.startImport(index, binary));
    const auto report = imported(shelf);
    REQUIRE(report);
    CHECK(report->added == 0);
    CHECK(report->read.games == 0);
    CHECK(report->read.error == "games.pgn is not a PGN file: its bytes are not text");
}

namespace {

// `count` games numbered from `from`, each its own, in `file`.
fs::path numberedGames(const fs::path& file, int from, int count) {
    std::ofstream out(file, std::ios::binary);
    const char* replies[] = {"e5", "c5", "e6", "c6", "d6", "g6", "Nf6", "d5"};
    for (int i = from; i < from + count; ++i) {
        out << "[Event \"Club\"]\n[Round \"" << i << "\"]\n[White \"A" << i << "\"]\n[Black \"B" << i
            << "\"]\n[Result \"1-0\"]\n\n1. e4 " << replies[i % 8] << " 2. Nf3 1-0\n\n";
    }
    return file;
}

}  // namespace

TEST_CASE("databases: a database whose segment no longer reads opens with the others; what its maintenance says") {
    const ScratchDir profile("shelf-damaged");
    const auto second = numberedGames(profile / "second.pgn", 10, 10);
    fs::path folder;
    std::string segment;
    {
        JobGroup jobs;
        DatabaseShelf shelf(jobs, profile);
        const auto index = shelf.create("Club 2026");  // a folder whose name holds a space
        for (const auto& file :
             {numberedGames(profile / "first.pgn", 0, 10), second, numberedGames(profile / "third.pgn", 20, 10)}) {
            REQUIRE(shelf.startImport(index, file));
            const auto report = imported(shelf);
            REQUIRE(report);
            REQUIRE(report->added == 10);
        }
        folder        = shelf.entries()[index].folder;
        const auto db = shelf.open(index);
        REQUIRE(db->snapshot()->segmentInfos().size() == 3);
        segment = db->snapshot()->segmentInfos()[1].name;
    }
    // Damaged while RookStudio was closed: it opens with its other segments, the damaged games told apart.
    REQUIRE(fs::remove(folder / segment / "moves.bin"));
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    auto facts = shelf.facts(0);
    CHECK(facts.error.empty());
    CHECK(facts.games == 20);
    CHECK(facts.unreadable == 10);
    CHECK_FALSE(facts.read_only);
    const auto db = shelf.open(0);
    REQUIRE(db);
    // Its opening tree held the damaged games: built again without them, in the background.
    REQUIRE(shelf.treeSource(0));
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (!shelf.pollTreeJob() && std::chrono::steady_clock::now() < give_up)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    CHECK(shelf.facts(0).tree);

    // What the maintenance's check says at once: segment 2, its ten games and their file, still there.
    const auto snap    = db->snapshot();
    const auto report  = study::unreadableReport(*snap);
    const auto summary = damageSummary(report, *snap);
    REQUIRE(summary.segments.size() == 1);
    CHECK(summary.segments[0].number == "2");
    CHECK(summary.segments[0].why == "cannot open moves.bin");
    CHECK_FALSE(summary.segments[0].names_lost);
    CHECK(summary.in_segments == 10);
    CHECK(summary.elsewhere == 0);
    REQUIRE(summary.sources.size() == 1);
    CHECK(summary.sources[0].second == 10);
    REQUIRE(summary.files.size() == 1);
    CHECK(fs::equivalent(summary.files[0], second));

    // Import their file again: they come back; Keep what can be read: the database sound, nothing more to say.
    std::vector<uint64_t> forget;
    for (const auto id : report.damaged) forget.push_back(snap->key(id));
    std::sort(forget.begin(), forget.end());
    REQUIRE(shelf.startImport(0, summary.files[0], {}, forget));
    const auto again = imported(shelf);
    REQUIRE(again);
    CHECK(again->added == 10);
    CHECK(shelf.facts(0).games == 30);
    CHECK(db->keepReadable(report.damaged) == 10);
    facts = shelf.facts(0);
    CHECK(facts.unreadable == 0);
    CHECK(facts.games == 30);
    CHECK(damageSummary(study::unreadableReport(*db->snapshot()), *db->snapshot()).segments.empty());

    // A check's report: a segment whose names are lost, and a damaged game of a segment that reads.
    study::CheckReport checked;
    checked.segments.push_back({"seg-000012", 10, 10, false, "/a/b c.fcgdb/seg-000012: damaged names", "", false});
    checked.segments.push_back(
        {"seg-000013", 0, 1, true, "cannot open C:\\Bases\\Club 2026.fcgdb\\seg-000013\\sig.bin", "", true});
    checked.damaged  = {12, 25};
    const auto mixed = damageSummary(checked, *db->snapshot());
    REQUIRE(mixed.segments.size() == 2);
    CHECK(mixed.segments[0].number == "12");
    CHECK(mixed.segments[0].why == "damaged names");
    CHECK(mixed.segments[0].names_lost);
    CHECK(mixed.segments[1].number == "13");
    CHECK(mixed.segments[1].why == "cannot open sig.bin");
    CHECK_FALSE(mixed.segments[1].names_lost);
    CHECK(mixed.in_segments == 1);
    CHECK(mixed.elsewhere == 1);
}

TEST_CASE("databases: a damaged opening tree read at a position is said, the other databases' trees answer (#139)") {
    const ScratchDir profile("shelf-damaged-tree");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto ours    = shelf.create("Ours");
    const auto damaged = shelf.create("Damaged");
    for (const auto index : {ours, damaged}) {
        REQUIRE(shelf.startImport(index, pgnFile(profile, 16)));
        const auto report = imported(shelf);
        REQUIRE(report);
        REQUIRE(report->added == 16);
        REQUIRE(shelf.facts(index).tree);
    }
    // The second's records overwritten, their header left: its tree opens, a position read in it is a damaged one.
    fs::path records;
    for (const auto& entry : fs::directory_iterator(shelf.entries()[damaged].folder))
        if (entry.is_directory() && entry.path().filename().string().rfind("tree-", 0) == 0)
            records = entry.path() / "records.bin";
    REQUIRE(fs::exists(records));
    {
        const auto size = fs::file_size(records);
        REQUIRE(size > 32);
        std::fstream bytes(records, std::ios::in | std::ios::out | std::ios::binary);
        bytes.seekp(32);
        const std::string junk(static_cast<std::size_t>(size - 32), '\xff');
        bytes.write(junk.data(), static_cast<std::streamsize>(junk.size()));
    }
    std::vector<DatabaseShelf::TreeSource> sources;
    for (const auto index : {ours, damaged}) {
        auto source = shelf.treeSource(index);
        REQUIRE(source);
        REQUIRE(source->tree);
        sources.push_back(std::move(*source));
    }
    study::ScanBoard after_e4;
    REQUIRE(after_e4.setFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", false));
    after_e4.play(*after_e4.parseSan("e4"));

    // Read as the Tree tab reads it: the games of the first, the second said on the tab's line and in the log, with
    // the store's own words that name its tree; it is taken out of the sources.
    const auto logged = Console::instance().added();
    auto read         = treesAt(sources, after_e4.key());
    REQUIRE(read.answer);
    CHECK(read.answer->total.games == 16);
    CHECK(read.answer->moves.size() == 8);  // each game's reply
    for (const auto& [code, games] : read.by_database) {
        REQUIRE(games.size() == 1);
        CHECK(games[0].first == "Ours");
    }
    CHECK(read.error.said == "The opening tree of “Damaged” could not be read: a file of the database is damaged.");
    CHECK(read.error.code == study::StoreErrc::Damaged);  // kept for the Tree tab's line and its repair (#141)
    REQUIRE(sources.size() == 1);
    CHECK(sources[0].name == "Ours");
    const auto lines = Console::instance().since(logged);
    CHECK(std::count_if(lines.begin(), lines.end(), [&](const std::string& line) {
              return line.rfind(read.error.said, 0) == 0 &&
                     line.find(records.parent_path().filename().string()) != std::string::npos;
          }) == 1);

    // Asked again with the sources kept: said once.
    const auto again = treesAt(sources, after_e4.key());
    CHECK(again.error.empty());
    REQUIRE(again.answer);
    CHECK(again.answer->total.games == 16);
    CHECK(Console::instance().since(logged).size() == lines.size());

    // The damaged tree alone: no answer, why in its place.
    std::vector<DatabaseShelf::TreeSource> alone{*shelf.treeSource(damaged)};
    const auto none = treesAt(alone, after_e4.key());
    CHECK_FALSE(none.answer);
    CHECK(none.error == read.error);
    CHECK(alone.empty());
}

TEST_CASE(
    "databases: a coverage measured on a damaged tree among sound ones names its database, with its check (#149)") {
    const ScratchDir profile("shelf-coverage-damaged-tree");
    JobGroup jobs;
    DatabaseShelf shelf(jobs, profile);
    const auto first   = shelf.create("First");
    const auto damaged = shelf.create("Damaged");
    const auto third   = shelf.create("Third");
    for (const auto index : {first, damaged, third}) {
        REQUIRE(shelf.startImport(index, pgnFile(profile, 16)));
        const auto report = imported(shelf);
        REQUIRE(report);
        REQUIRE(report->added == 16);
        REQUIRE(shelf.facts(index).tree);
    }
    // The second's records overwritten, their header left: its tree opens, a position read in it is a damaged one.
    fs::path records;
    for (const auto& entry : fs::directory_iterator(shelf.entries()[damaged].folder))
        if (entry.is_directory() && entry.path().filename().string().rfind("tree-", 0) == 0)
            records = entry.path() / "records.bin";
    REQUIRE(fs::exists(records));
    {
        const auto size = fs::file_size(records);
        REQUIRE(size > 32);
        std::fstream bytes(records, std::ios::in | std::ios::out | std::ios::binary);
        bytes.seekp(32);
        const std::string junk(static_cast<std::size_t>(size - 32), '\xff');
        bytes.write(junk.data(), static_cast<std::streamsize>(junk.size()));
    }
    // Measured as the Openings page measures it: the trees in the shelf's order, their databases beside them.
    std::vector<study::TreeBase> bases;
    std::vector<std::size_t> databases;
    for (const auto index : {first, damaged, third}) {
        const auto source = shelf.treeSource(index);
        REQUIRE(source);
        REQUIRE(source->tree);
        bases.push_back({source->snapshot, source->tree});
        databases.push_back(index);
    }
    const auto lines = study::readPgnGame("[Event \"Repertoire\"]\n\n1. e4 e5 2. Nf3 *\n");
    REQUIRE(lines.tree);
    const study::Repertoire repertoire(*lines.tree, chess::Color::WHITE);
    const auto logged   = Console::instance().added();
    std::size_t reading = SIZE_MAX;
    std::optional<CoverageFailure> failed;
    try {
        (void)study::coverage(repertoire, study::treeMoves(bases, &reading));
    } catch (const std::exception& e) {
        failed = coverageFailure(shelf, databases, reading, e);
    }
    REQUIRE(failed);
    CHECK(failed->database == static_cast<int>(damaged));
    CHECK(failed->error.said == "The opening tree of “Damaged” could not be read: a file of the database is damaged.");
    CHECK(failed->error.code == study::StoreErrc::Damaged);
    // In the log with the store's own words, which name the tree.
    const auto said = Console::instance().since(logged);
    CHECK(std::count_if(said.begin(), said.end(), [&](const std::string& line) {
              return line.rfind(failed->error.said, 0) == 0 &&
                     line.find(records.parent_path().filename().string()) != std::string::npos;
          }) == 1);
    // Its notice: an error, with the check of that database, and of no other.
    const auto notice = storeNotice(failed->error, failed->database, shelf.entries()[damaged].folder);
    CHECK(notice.level == Notice::Level::Error);
    CHECK(notice.text == failed->error.said);
    REQUIRE(notice.fixes.size() == 1);
    CHECK(notice.fixes[0].kind == Fix::Kind::CheckDatabase);
    CHECK(notice.fixes[0].index == static_cast<int>(damaged));
    CHECK(notice.fixes[0].label == "Check the database…");

    // The sound ones alone: measured.
    reading = SIZE_MAX;
    CHECK(study::coverage(repertoire, study::treeMoves({bases[0], bases[2]}, &reading)).known > 0);
    // An error thrown before any tree was read: the coverage's own sentence, no database, no check.
    const auto none =
        coverageFailure(shelf, databases, SIZE_MAX, study::StoreError(study::StoreErrc::Damaged, "a damaged file"));
    CHECK(none.database == -1);
    CHECK(none.error.said == "The coverage could not be measured: a file of the database is damaged.");
    CHECK(storeNotice(none.error, none.database).fixes.empty());
}
