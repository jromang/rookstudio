// A database's versions and backups (#157): a version linked, opened as a database with the same games, the original
// changed after it without touching it; a backup in one .zip restored into a new folder; a damaged backup refused.

#include <doctest/doctest.hpp>

#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

#include <study/db_versions.hpp>
#include <study/store.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using fcg::test::make;
using fcg::test::Spec;
namespace fs = std::filesystem;

TEST_CASE("database versions: a version linked opens with the database's games, the database changed after it") {
    fcg::test::ScratchDir dir("versions");
    const auto folder = dir.path() / "Base.fcgdb";
    {
        auto db = Database::create(folder);
        db->append(make(std::vector<Spec>{{"1. e4 e5"}, {"1. d4 d5"}, {"1. c4 e5"}}));
    }
    const auto version = dir.path() / "versions" / "before";
    const auto made    = linkFolder(folder, version);
    REQUIRE(made.error.empty());
    CHECK(made.files >= 2);
    CHECK_FALSE(fs::exists(version / "tournament.lock"));
    CHECK(linkFolder(folder, version).error.size() > 0);  // there already
    {
        auto db = Database::open(folder);
        db->append(make(std::vector<Spec>{{"1. Nf3 d5"}}));
        db->setDeleted(std::vector<GameId>{0}, true);
        CHECK(db->snapshot()->games() == 4);
    }
    // The version is the database as it was.
    auto back = Database::open(version);
    CHECK(back->snapshot()->games() == 3);
    CHECK(back->snapshot()->deletedCount() == 0);
}

TEST_CASE("database backups: one .zip restored into a new folder, a damaged one refused") {
    fcg::test::ScratchDir dir("backups");
    const auto folder = dir.path() / "Base.fcgdb";
    {
        auto db = Database::create(folder);
        db->append(make(std::vector<Spec>{{"1. e4 e5"}, {"1. d4 d5"}}));
    }
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto zip   = dir.path() / "Base backup.zip";
    const auto saved = zipFolder(folder, zip, progress, cancel);
    REQUIRE(saved.error.empty());
    CHECK(saved.files >= 2);
    CHECK(fs::is_regular_file(zip));
    CHECK(isDatabaseBackup(zip));
    CHECK_FALSE(isDatabaseBackup(folder / "manifest.json"));
    CHECK(progress.done == progress.total);

    const auto restored = dir.path() / "Restored.fcgdb";
    const auto read     = unzipFolder(zip, restored, progress, cancel);
    REQUIRE(read.error.empty());
    CHECK(read.files == saved.files);
    auto db = Database::open(restored);
    CHECK(db->snapshot()->games() == 2);
    CHECK(unzipFolder(zip, restored, progress, cancel).error.size() > 0);  // there already

    // Written again by another tool, with its folders' own entries: read the same.
    if (std::system("zip -v >/dev/null 2>&1") == 0) {
        const auto other = dir.path() / "other.zip";
        const auto cmd   = "cd \"" + restored.string() + "\" && zip -q -0 -r \"" + other.string() + "\" .";
        REQUIRE(std::system(cmd.c_str()) == 0);
        CHECK(isDatabaseBackup(other) == true);
        const auto again = unzipFolder(other, dir.path() / "Again.fcgdb", progress, cancel);
        CHECK(again.error.empty());
        CHECK(Database::open(dir.path() / "Again.fcgdb")->snapshot()->games() == 2);
    }

    // A byte changed in a file's data: its checksum says so, nothing is kept.
    std::string bytes;
    {
        std::ifstream in(zip, std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(in), {});
    }
    bytes[60]         = static_cast<char>(bytes[60] ^ 0x55);
    const auto broken = dir.path() / "broken.zip";
    std::ofstream(broken, std::ios::binary) << bytes;
    const auto bad = unzipFolder(broken, dir.path() / "Bad.fcgdb", progress, cancel);
    CHECK_FALSE(bad.error.empty());
    CHECK_FALSE(fs::exists(dir.path() / "Bad.fcgdb"));
}
