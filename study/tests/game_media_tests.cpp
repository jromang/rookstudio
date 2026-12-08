// A game's media folder (#186): media.json written and read back, what a later version adds kept, the [Media] tag
// through PGN, a mark's move found again after the game changed elsewhere, the folder moved or copied.

#include <doctest/doctest.hpp>

#include <fstream>
#include <iterator>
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

TEST_CASE("media: a version 1 file read, and written back as version 2 with its video and marks") {
    const test::ScratchDir dir("media-v1");
    const auto folder = dir / "k3v9x2qd";
    std::filesystem::create_directories(folder);
    {
        std::ofstream(folder / MEDIA_FILE)
            << R"({"version": 1, "video": {"file": "club.mp4", "linked": false, "duration": 61.5},
                 "marks": [{"path": ["e4"], "time": 3.5}, {"path": ["e4", "e5"], "time": 9}], "later": [1, 2]})";
    }
    auto media = readMedia(folder);
    REQUIRE(media);
    CHECK(media->version == 1);
    CHECK_FALSE(media->lesson);
    REQUIRE(media->video);
    CHECK(media->video->file == "club.mp4");
    REQUIRE(media->marks.size() == 2);
    // A lesson added, written back: version 2, the video, its marks and what it does not know kept.
    MediaLesson lesson;
    lesson.duration = 12.5;
    lesson.chapters = {{"The French advance", 0}};
    lesson.steps    = {{0, StepKind::Show, {}, {}, {}}, {4.25, StepKind::Move, {"e4"}, {}, {}}};
    media->lesson   = lesson;
    REQUIRE(writeMedia(folder, *media));
    const auto back = readMedia(folder);
    REQUIRE(back);
    CHECK(mediaJson(*back)["version"] == 2);
    CHECK(back->video == media->video);
    CHECK(back->marks == media->marks);
    CHECK(back->lesson == media->lesson);
    CHECK(back->other.contains("later"));
}

TEST_CASE("media: a lesson's steps one a line, read back; the board at given times, a seek among 500 steps") {
    const test::ScratchDir dir("media-lesson");
    GameMedia media;
    MediaLesson l;
    l.duration = 125.0;
    l.chapters = {{"The French advance", 0}, {"Black's plan", 60.5}};
    const std::vector<BoardMark> arrow{{'G', 12, 28}}, square{{'R', 35, -1}};
    l.steps      = {{0.0, StepKind::Show, {}, {}, {}},           {2.5, StepKind::Move, {"e4"}, {}, {}},
                    {5.0, StepKind::Move, {"e4", "e6"}, {}, {}}, {7.25, StepKind::Marks, {"e4", "e6"}, arrow, square},
                    {9.0, StepKind::Show, {"e4"}, {}, {}},       {61.0, StepKind::Show, {"e4", "e6"}, arrow, square}};
    media.lesson = l;
    REQUIRE(writeMedia(dir / "f", media));
    std::ifstream in(dir / "f" / MEDIA_FILE);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    // One step a line, readable.
    CHECK(text.find(R"({"a":"Ge2e4","k":"marks","p":"e4 e6","s":"Rd5","t":7.25})") != std::string::npos);
    CHECK(text.find("\n   {\"k\":\"move\",\"p\":\"e4\",\"t\":2.5},\n") != std::string::npos);
    const auto back = readMedia(dir / "f");
    REQUIRE(back);
    REQUIRE(back->lesson);
    CHECK(*back->lesson == l);

    // The board at a time: the latest step's position and marks.
    const auto& r = *back->lesson;
    CHECK_FALSE(stepAt(MediaLesson{}, 3));
    CHECK(stepAt(r, 0) == 0u);
    CHECK(stepAt(r, 2.4) == 0u);
    CHECK(r.steps[*stepAt(r, 6.0)].path == MovePath{"e4", "e6"});
    CHECK(r.steps[*stepAt(r, 6.0)].arrows.empty());
    CHECK(r.steps[*stepAt(r, 8.0)].arrows == arrow);
    CHECK(r.steps[*stepAt(r, 8.0)].squares == square);
    CHECK(r.steps[*stepAt(r, 30.0)].path == MovePath{"e4"});  // back a move
    CHECK(chapterAt(r, 30) == 0u);
    CHECK(chapterAt(r, 61) == 1u);
    CHECK_FALSE(chapterAt(MediaLesson{}, 61));
    // The moves it shows and the first time it shows each: the notation's "▶" marks.
    const auto marks = lessonMarks(r);
    REQUIRE(marks.size() == 2);
    CHECK(marks[0].path == MovePath{"e4"});
    CHECK(marks[0].time == doctest::Approx(2.5));
    CHECK(marks[1].path == MovePath{"e4", "e6"});
    CHECK(marks[1].time == doctest::Approx(5.0));

    // Marked sparsely: the first move of each chapter, and those the lesson stays on 10 s or more the first time.
    {
        MediaLesson s;
        s.duration       = 100;
        s.chapters       = {{"", 0}, {"Black's plan", 50}};
        s.steps          = {{0, StepKind::Show, {}, {}, {}},
                            {2, StepKind::Show, {"e4"}, {}, {}},               // chapter 1's first move
                            {3, StepKind::Show, {"e4", "e5"}, {}, {}},         // 1 s
                            {4, StepKind::Show, {"e4", "e5", "Nf3"}, {}, {}},  // 20 s, its arrows drawn meanwhile
                            {9, StepKind::Marks, {"e4", "e5", "Nf3"}, arrow, {}},
                            {24, StepKind::Show, {"e4"}, {}, {}},                // back: no first visit
                            {52, StepKind::Move, {"e4", "c5"}, {}, {}},          // chapter 2's first move, 1 s
                            {53, StepKind::Show, {"e4", "c5", "Nf3"}, {}, {}}};  // the last, till the end: 47 s
        const auto all   = lessonMarks(s);
        const auto shown = lessonMarksShown(s, all);
        REQUIRE(all.size() == 5);
        REQUIRE(shown.size() == 5);
        CHECK(shown == std::vector<bool>{true, false, true, true, true});
    }

    // 500 steps: a seek finds its step at once (measured, not timed here: a binary search).
    MediaLesson big;
    for (int i = 0; i < 500; ++i) big.steps.push_back({i * 2.0, StepKind::Show, {"e4"}, {}, {}});
    CHECK(stepAt(big, 777.0) == 388u);
    CHECK(stepAt(big, 2000.0) == 499u);

    // The text forms.
    CHECK(pathFromText("e4  e5 Nf3") == MovePath{"e4", "e5", "Nf3"});
    CHECK(marksText(marksFromText("Ge2e4 Rd5 Yx9 B")) == "Ge2e4 Rd5");
}

TEST_CASE("media: what a recording sees each frame becomes its steps") {
    BoardShown start;
    auto step = stepFor(std::nullopt, start, false, 0);
    REQUIRE(step);
    CHECK(step->kind == StepKind::Show);
    CHECK_FALSE(stepFor(start, start, false, 1));  // nothing changed
    BoardShown e4{{"e4"}, {}, {}};
    step = stepFor(start, e4, true, 2);
    REQUIRE(step);
    CHECK(step->kind == StepKind::Move);
    CHECK(step->path == MovePath{"e4"});
    BoardShown marked = e4;
    marked.arrows     = {{'G', 12, 28}};
    step              = stepFor(e4, marked, false, 3);
    REQUIRE(step);
    CHECK(step->kind == StepKind::Marks);
    CHECK(step->arrows == marked.arrows);
    step = stepFor(marked, start, false, 4);  // back to the start
    REQUIRE(step);
    CHECK(step->kind == StepKind::Show);
    CHECK(step->path.empty());
}

TEST_CASE("media: a recording's journal read back, a line cut short left out, merged into the lesson") {
    const test::ScratchDir dir("media-journal");
    LessonJournal j;
    j.voice = std::string(LESSON_GROWING);
    j.into  = std::string(LESSON_VOICE);
    j.base  = 100.0;
    {
        std::ofstream out(dir / LESSON_JOURNAL, std::ios::binary);
        out << journalHead(j) << journalLine(LessonChapter{"Chapter 3", 100.0})
            << journalLine(LessonChapter{"The Sicilian", 100.0})  // named once started
            << journalLine(LessonStep{100.0, StepKind::Show, {"e4"}, {}, {}})
            << journalLine(LessonStep{104.5, StepKind::Move, {"e4", "c5"}, {}, {}})
            << journalLine(LessonStep{130.0, StepKind::Move, {"e4", "c5", "Nf3"}, {}, {}}) << R"({"t":131.2,"k":"mo)";
    }
    const auto read = readJournal(dir);
    REQUIRE(read);
    CHECK(read->voice == LESSON_GROWING);
    CHECK(read->into == LESSON_VOICE);
    CHECK(read->base == doctest::Approx(100.0));
    REQUIRE(read->chapters.size() == 1);
    CHECK(read->chapters[0].title == "The Sicilian");
    REQUIRE(read->steps.size() == 3);  // the line cut short left out
    CHECK(read->last() == doctest::Approx(130.0));
    CHECK_FALSE(readJournal(dir / "none"));

    // Merged into a lesson that had two chapters: the voice read 128 s long, the step after it left out.
    GameMedia media;
    media.lesson           = MediaLesson{};
    media.lesson->chapters = {{"One", 0}, {"Two", 50}};
    media.lesson->steps    = {{0, StepKind::Show, {}, {}, {}}};
    mergeJournal(media, *read, 128.0);
    CHECK(media.lesson->voice == LESSON_VOICE);
    CHECK(media.lesson->duration == doctest::Approx(128.0));
    CHECK(media.lesson->chapters.size() == 3);
    CHECK(media.lesson->steps.size() == 3);
    CHECK(media.lesson->steps.back().path == MovePath{"e4", "c5"});
    // The files a removal takes: those there.
    {
        std::ofstream(dir / LESSON_GROWING) << "ogg";
    }
    const auto files = lessonFiles(dir, media);
    CHECK(files.size() == 2);  // the voice being written and the journal; voice.ogg is not there
}

TEST_CASE("media: a recording's moves given back to a game that lacks them, as variations where they leave it") {
    auto tree = treeOf("1. e4 e6 2. d4 d5 *\n");
    CHECK(ensurePath(tree, false, {"e4", "e6", "d4", "d5", "e5"}));  // the game grows
    CHECK(tree.main.moves.size() == 5);
    CHECK(ensurePath(tree, false, {"e4", "c5", "Nf3"}));  // a variation
    REQUIRE(tree.variations.size() == 1);
    CHECK(pathPlace(tree, {"e4", "c5", "Nf3"}));
    CHECK(ensurePath(tree, false, {"e4", "c5"}));  // there already: nothing added
    CHECK(tree.variations.size() == 1);
    CHECK_FALSE(ensurePath(tree, false, {"e4", "e6", "Qxh7"}));  // not a move there
}
