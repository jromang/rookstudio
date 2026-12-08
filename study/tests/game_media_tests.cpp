// A game's media folder (#186): media.json written and read back, what a later version adds kept, the [Media] tag
// through PGN, a mark's move found again after the game changed elsewhere, the folder moved or copied.

#include <doctest/doctest.hpp>

#include <fstream>
#include <string>

#include <study/game_media.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>

#include "test_support.hpp"

using namespace fcg;
using namespace fcg::study;

namespace {

GameTree treeOf(const char* pgn) {
    auto read = readPgnGame(pgn);
    REQUIRE(read.tree);
    return *read.tree;
}

}  // namespace

TEST_CASE("media: media.json written and read back, a later version's keys kept as they were") {
    const test::ScratchDir dir("media");
    GameMedia media;
    media.video = MediaVideo{"lesson.mp4", false, 1085.5};
    setMark(media, {"e4", "e6", "d4"}, 400.0);
    setMark(media, {"e4"}, 12.25);
    setMark(media, {"e4", "e6"}, 30);
    setMark(media, {"e4"}, 10.0);  // the same move again: its time replaced
    media.other["steps"] = nlohmann::json::array({{{"t", 1.5}, {"move", "e4"}}});
    REQUIRE(media.marks.size() == 3);
    CHECK(media.marks[0].path == MovePath{"e4"});
    CHECK(media.marks[0].time == doctest::Approx(10.0));
    CHECK(media.marks[2].path == MovePath{"e4", "e6", "d4"});

    const auto folder = mediaFolder(mediaRoot(dir / "Club 2024.fcgdb"), "k3v9x2qd");
    CHECK(folder == dir / "Club 2024.fcgdb.media" / "k3v9x2qd");
    std::string error;
    REQUIRE(writeMedia(folder, media, &error));
    CHECK(error.empty());
    const auto back = readMedia(folder, &error);
    REQUIRE(back);
    CHECK(*back == media);
    CHECK(back->other.contains("steps"));  // the lesson's steps, which this version does not know, kept
    CHECK(mediaJson(*back)["version"] == MEDIA_VERSION);

    // A file that is not one: said, nothing read.
    {
        std::ofstream(folder / MEDIA_FILE) << "not json";
    }
    CHECK_FALSE(readMedia(folder, &error));
    CHECK(error.find("not a media file") != std::string::npos);
    CHECK_FALSE(readMedia(dir / "nothing"));

    // A linked video is where it is; a copied one in the folder.
    CHECK(videoPath(folder, {"lesson.mp4", false, 0}) == folder / "lesson.mp4");
    const auto elsewhere = (dir / "videos" / "lesson.mp4").u8string();
    CHECK(videoPath(folder, {std::string(elsewhere.begin(), elsewhere.end()), true, 0}) ==
          dir / "videos" / "lesson.mp4");
    CHECK(mediaRoot(dir / "games.pgn") == dir / "games.pgn.media");
}

TEST_CASE("media: the [Media] tag read and written back, another tag's place kept") {
    auto tree = treeOf("[White \"Moreau\"]\n[Black \"Lindqvist\"]\n\n1. e4 e5 *\n");
    CHECK(mediaId(tree.main).empty());
    setMediaId(tree.main, "k3v9x2qd");
    const auto pgn = writePgnGame(tree);
    CHECK(pgn.find("[Media \"k3v9x2qd\"]") != std::string::npos);
    const auto back = treeOf(pgn.c_str());
    CHECK(mediaId(back.main) == "k3v9x2qd");
    CHECK(back.main.header("White") == "Moreau");
    // Written again: nothing changes.
    CHECK(writePgnGame(back) == pgn);
    // Taken off, and a tag that could not name a folder is none.
    setMediaId(tree.main, "");
    CHECK(writePgnGame(tree).find("Media") == std::string::npos);
    setMediaId(tree.main, "../x");
    CHECK(mediaId(tree.main).empty());
    CHECK(validMediaId("game-9_b"));
    CHECK_FALSE(validMediaId(""));
    CHECK_FALSE(validMediaId("a/b"));
}

TEST_CASE("media: a mark's move found again after a variation and a move added elsewhere") {
    auto tree = treeOf("1. e4 e6 2. d4 d5 3. e5 c5 (3... Ne7 4. Nf3) 4. c3 Nc6 *\n");
    GameMedia media;
    setMark(media, movePath(tree, -1, 6), 400.0);  // 3...c5
    setMark(media, movePath(tree, 0, 7), 420.0);   // 4.Nf3 in the variation
    setMark(media, movePath(tree, -1, 8), 500.0);  // 4...Nc6
    CHECK(media.marks[0].path == MovePath{"e4", "e6", "d4", "d5", "e5", "c5"});
    CHECK(media.marks[1].path == MovePath{"e4", "e6", "d4", "d5", "e5", "Ne7", "Nf3"});
    auto places = markPlaces(tree, media.marks);
    REQUIRE(places.size() == 3);
    CHECK(places[0] == std::pair{-1, 6});
    CHECK(places[1] == std::pair{0, 7});
    CHECK(places[2] == std::pair{-1, 8});

    // A variation inserted before them all (2.Nc3 instead of 2.d4), another move at the game's end, a comment:
    // every mark still on its move, whatever the variations' numbers became.
    const auto [line, ply] = playInTree(tree, false, -1, 2, chess::uci::parseSan(boardAt(tree.main, false, 2), "Nc3"));
    CHECK(line >= 0);
    CHECK(ply == 3);
    playInTree(tree, false, -1, 8, chess::uci::parseSan(boardAt(tree.main, false, 8), "Nf3"));
    tree.main.moves[3].notes.after = "the centre";
    places                         = markPlaces(tree, media.marks);
    CHECK(places[0] == std::pair{-1, 6});
    REQUIRE(places[1]);
    CHECK(lineOf(tree, places[1]->first).moves[6].san == "Nf3");
    CHECK(places[1]->second == 7);
    CHECK(places[2] == std::pair{-1, 8});
    CHECK(pathPlace(tree, media.marks[2].path) == places[2]);

    // The latest mark passed at a time, among those still in the game.
    CHECK_FALSE(markBefore(media, places, 100.0));
    CHECK(markBefore(media, places, 410.0) == 0u);
    CHECK(markBefore(media, places, 999.0) == 2u);

    // A move of its own path changed: that mark is lost, the others stay.
    tree.variations.clear();
    tree.main.moves.resize(6);
    places = markPlaces(tree, media.marks);
    CHECK(places[0] == std::pair{-1, 6});
    CHECK_FALSE(places[1]);
    CHECK_FALSE(places[2]);
    CHECK(markBefore(media, places, 999.0) == 0u);
    CHECK(removeMark(media, media.marks[0].path));
    CHECK_FALSE(removeMark(media, MovePath{"h4"}));
    CHECK(media.marks.size() == 2);
}

TEST_CASE("media: a folder moved beside its database on the first save, or copied, never over another") {
    const test::ScratchDir dir("media-move");
    const auto unsaved = mediaFolder(dir / "profile" / "media" / "unsaved", "abcd2345");
    GameMedia media;
    media.video = MediaVideo{"clip.mp4", false, 2};
    REQUIRE(writeMedia(unsaved, media));
    {
        std::ofstream(unsaved / "clip.mp4") << "video";
    }
    const auto saved = mediaFolder(mediaRoot(dir / "Club.fcgdb"), "abcd2345");
    std::string error;
    REQUIRE(moveMediaFolder(unsaved, saved, &error));
    CHECK_FALSE(std::filesystem::exists(unsaved));
    CHECK(std::filesystem::exists(saved / "clip.mp4"));
    CHECK(readMedia(saved) == media);
    // A copy into another database shares nothing.
    const auto copy = mediaFolder(mediaRoot(dir / "Other.fcgdb"), "abcd2345");
    REQUIRE(copyMediaFolder(saved, copy, &error));
    CHECK(std::filesystem::exists(saved / "clip.mp4"));
    CHECK(std::filesystem::exists(copy / "clip.mp4"));
    // Never over a folder that is there.
    CHECK_FALSE(copyMediaFolder(saved, copy, &error));
    CHECK(error.find("there already") != std::string::npos);
    CHECK_FALSE(moveMediaFolder(saved, copy, &error));
    // Saved the first time: an unsaved game's folder moved beside the database under its id; a second game of the
    // same id there gets another; a copy beside the same database always another, the first one staying.
    const auto first = mediaFolder(dir / "profile" / "media" / "unsaved", "k3v9x2qd");
    REQUIRE(writeMedia(first, media));
    const auto club = mediaRoot(dir / "Club.fcgdb");
    CHECK(carryMedia(first, club, true) == "k3v9x2qd");
    CHECK(std::filesystem::exists(mediaFolder(club, "k3v9x2qd") / MEDIA_FILE));
    CHECK_FALSE(std::filesystem::exists(first));
    CHECK(carryMedia(mediaFolder(club, "k3v9x2qd"), club, true) == "k3v9x2qd");  // there already
    REQUIRE(writeMedia(first, media));
    const auto other = carryMedia(first, club, true);
    REQUIRE(other);
    CHECK(*other != "k3v9x2qd");
    CHECK(std::filesystem::exists(mediaFolder(club, *other)));
    const auto twin = carryMedia(mediaFolder(club, "k3v9x2qd"), club, false);
    REQUIRE(twin);
    CHECK(*twin != "k3v9x2qd");
    CHECK(std::filesystem::exists(mediaFolder(club, "k3v9x2qd")));
    CHECK(std::filesystem::exists(mediaFolder(club, *twin) / MEDIA_FILE));
    CHECK_FALSE(carryMedia(dir / "nothing" / "abc", club, false, &error));
    // New ids: eight letters and figures, none taken.
    const auto id = newMediaId(mediaRoot(dir / "Club.fcgdb"));
    CHECK(id.size() == 8);
    CHECK(validMediaId(id));
    CHECK(id != "abcd2345");
}
