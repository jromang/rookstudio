#pragma once

// A game's media folder (#186, mockup M24, board "Lesson", point 17): what is attached to a game is kept beside its
// database, in a folder of its own, "<database>.media/<id>/" (a PGN file's beside the file: "<file>.media/<id>/"; an
// unsaved game's in the profile until it is saved), and the game says so in a [Media "<id>"] tag, which other programs
// ignore. The folder holds media.json, which says what is there: a video made elsewhere (copied into the folder, or
// linked where it is) and its marks, each a move and the video's time at it; and the lesson recorded on the board
// (#186's second part, version 2): its voice (Ogg Opus, in the folder), its chapters, and its steps, each the board as
// it was at a time of the voice (the position shown, by its move's path, and the arrows and squares on it), one step a
// line. The pictures of the comments are in the folder's "pictures". What this version does not know is kept as it was
// read and written back; a version 1 file reads as it was.
//
// A recording writes its steps as they come into a journal beside the voice (lesson.journal, a JSON object a line),
// the voice itself written as it goes: a recording cut short (a crash, the power) keeps what was said up to a few
// seconds before, and is offered back on its game, to keep or remove.
//
// An id is a few random letters and figures, never changed once given: a game copied to another database takes its
// folder along under the same id, and its two copies then share nothing.
//
// A move is known by its line's moves from the start, in SAN (its path): a mark stays on its move whatever is added,
// removed or commented elsewhere in the game, and is lost only when a move of its own path changes.

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <json.hpp>

#include "game.hpp"

namespace fcg::study {

inline constexpr std::string_view MEDIA_TAG  = "Media";
inline constexpr std::string_view MEDIA_FILE = "media.json";
inline constexpr int MEDIA_VERSION               = 2;
inline constexpr std::string_view LESSON_VOICE   = "voice.ogg";       // a lesson's voice, in its folder
inline constexpr std::string_view LESSON_GROWING = "voice.new.ogg";   // a lesson continued: written beside, then moved
inline constexpr std::string_view LESSON_JOURNAL = "lesson.journal";  // a recording's steps as they come
inline constexpr std::string_view PICTURES       = "pictures";        // the comments' pictures

// A move by its line's moves from the start, in SAN ("e4", "e5", "Nf3").
using MovePath = std::vector<std::string>;

// A video made elsewhere: its file's name in the folder (copied), or its absolute path (linked).
struct MediaVideo {
    std::string file;
    bool linked                              = false;
    double duration                          = 0;  // seconds, as read when it was attached
    bool operator==(const MediaVideo&) const = default;
};

// A move and the video's time at it.
struct MediaMark {
    MovePath path;
    double time                             = 0;
    bool operator==(const MediaMark&) const = default;
};

// What a lesson's step says: the board went to a position (forward, back, a move clicked), a move was played (it
// entered the game there), or the arrows and squares changed.
enum class StepKind { Show, Move, Marks };

// The board at a time of the voice: the position shown (the path of the move that leads to it; empty for the start),
// and the arrows and squares on it then. Each step says it all: the board at a time is its latest step's.
struct LessonStep {
    double time   = 0;
    StepKind kind = StepKind::Show;
    MovePath path;
    std::vector<BoardMark> arrows, squares;
    bool operator==(const LessonStep&) const = default;
};

struct LessonChapter {
    std::string title;
    double time                                 = 0;
    bool operator==(const LessonChapter&) const = default;
};

// A lesson recorded on the board: its voice's file in the folder and length, its chapters and steps in time order.
struct MediaLesson {
    std::string voice{LESSON_VOICE};
    double duration = 0;
    std::vector<LessonChapter> chapters;
    std::vector<LessonStep> steps;
    bool operator==(const MediaLesson&) const = default;
};

struct GameMedia {
    int version = MEDIA_VERSION;
    std::optional<MediaVideo> video;
    std::vector<MediaMark> marks;  // in the order of their times
    std::optional<MediaLesson> lesson;
    // The keys this version does not know, kept as read.
    nlohmann::json other                    = nlohmann::json::object();
    bool operator==(const GameMedia&) const = default;
};

[[nodiscard]] nlohmann::json mediaJson(const GameMedia& media);
// What cannot be read is left out; a newer version's keys kept in `other`.
[[nodiscard]] GameMedia mediaFromJson(const nlohmann::json& j);
// media.json's text as it is written: readable, the lesson's steps one a line.
[[nodiscard]] std::string mediaText(const GameMedia& media);

// A path as a step writes it, "e4 e5 Nf3", and back.
[[nodiscard]] std::string pathText(const MovePath& path);
[[nodiscard]] MovePath pathFromText(std::string_view text);
// Arrows or squares as [%cal] and [%csl] write them, "Ge2e4 Rd5", and back (what is not one left out).
[[nodiscard]] std::string marksText(const std::vector<BoardMark>& marks);
[[nodiscard]] std::vector<BoardMark> marksFromText(std::string_view text);
// A step as a line of JSON: {"t":12.34,"k":"move","p":"e4 e5","a":"Ge2e4","s":"Rd5"}, the empty fields left out.
[[nodiscard]] nlohmann::json stepJson(const LessonStep& step);
[[nodiscard]] std::optional<LessonStep> stepFromJson(const nlohmann::json& j);

// What the board shows, as a recording looks at it each frame: the position (its move's path) and its marks.
struct BoardShown {
    MovePath path;
    std::vector<BoardMark> arrows, squares;
    bool operator==(const BoardShown&) const = default;
};
// The step a change of the board makes at `time`, or none when nothing changed since `last` (none: the first): a move
// when the game gained the position shown (`grew`), the marks when only they changed, else the board shown.
[[nodiscard]] std::optional<LessonStep> stepFor(const std::optional<BoardShown>& last, const BoardShown& now, bool grew,
                                                double time);

// The step the board shows at `time`: the latest at or before it; nullopt before the first.
[[nodiscard]] std::optional<std::size_t> stepAt(const MediaLesson& lesson, double time);
// The chapter at `time`: the latest started at or before it; nullopt before the first, or without chapters.
[[nodiscard]] std::optional<std::size_t> chapterAt(const MediaLesson& lesson, double time);
// Each position the lesson shows and the first time it shows it, in the order of their times: the moves a click in
// the notation takes to their moment. The start position has none.
[[nodiscard]] std::vector<MediaMark> lessonMarks(const MediaLesson& lesson);
// Which of them the notation marks "▶ 6:40", sparsely: the first move each chapter shows, and the moves the lesson
// stays on `dwell` seconds or more the first time it shows them (where the voice talks about them). In `marks`' order.
[[nodiscard]] std::vector<bool> lessonMarksShown(const MediaLesson& lesson, const std::vector<MediaMark>& marks,
                                                 double dwell = 10.0);

// A recording's journal: its first line says which file the voice is written to (`voice`), which file it becomes once
// the recording ends (`into`: the same for a first recording, the lesson's for one continued), and the voice's time
// its steps start at (`base`, the end of what the lesson had); then its chapters and steps, a line each as they come
// (a chapter named once started: its line again at the same time, its title replaced).
struct LessonJournal {
    std::string voice{LESSON_VOICE}, into{LESSON_VOICE};
    double base = 0;
    std::vector<LessonChapter> chapters;
    std::vector<LessonStep> steps;
    [[nodiscard]] double last() const;  // the time of its last step or chapter: about where the voice was cut
};
[[nodiscard]] std::string journalHead(const LessonJournal& journal);
[[nodiscard]] std::string journalLine(const LessonStep& step);
[[nodiscard]] std::string journalLine(const LessonChapter& chapter);
// `folder`'s journal, a line cut short at its end left out; nullopt when there is none.
[[nodiscard]] std::optional<LessonJournal> readJournal(const std::filesystem::path& folder);
// A journal's chapters and steps added to the lesson (made when it had none), those after `duration` (the voice's
// length as read) left out; the lesson's voice and length set.
void mergeJournal(GameMedia& media, const LessonJournal& journal, double duration);
// The files a lesson keeps in its folder: its voice, a voice being written, its journal (those there).
[[nodiscard]] std::vector<std::filesystem::path> lessonFiles(const std::filesystem::path& folder,
                                                             const GameMedia& media);

// The moves of `path` played in the game where it lacks them, as variations where they leave it (a recording's moves
// given back after a crash): false when one cannot be played.
bool ensurePath(GameTree& tree, bool chess960, const MovePath& path);

// The folder of a database's (or a PGN file's) media: "<file>.media" beside it.
[[nodiscard]] std::filesystem::path mediaRoot(const std::filesystem::path& database);
// A game's folder in it.
[[nodiscard]] std::filesystem::path mediaFolder(const std::filesystem::path& root, std::string_view id);

// The game's [Media] id; empty when it has none.
[[nodiscard]] std::string mediaId(const ReplayGame& game);
// Its [Media] tag set to `id` (removed for an empty one), after its other tags.
void setMediaId(ReplayGame& game, std::string_view id);
// A new id: eight random lowercase letters and figures, none taken in `root`.
[[nodiscard]] std::string newMediaId(const std::filesystem::path& root);
// Whether `id` can name a folder: letters, figures, '-' and '_', 1 to 64 of them.
[[nodiscard]] bool validMediaId(std::string_view id);

// media.json of `folder`: nullopt when there is none, or it cannot be read (`error` says why).
[[nodiscard]] std::optional<GameMedia> readMedia(const std::filesystem::path& folder, std::string* error = nullptr);
// Written whole (a temporary file renamed over it), the folder made when missing. False and why when it cannot be.
bool writeMedia(const std::filesystem::path& folder, const GameMedia& media, std::string* error = nullptr);

// The video's file: in the folder, or where it is linked.
[[nodiscard]] std::filesystem::path videoPath(const std::filesystem::path& folder, const MediaVideo& video);

// A media folder moved (`from` removed once copied when a rename cannot cross file systems), or copied, to `to`, which
// must not be there. False and why when it cannot be.
bool moveMediaFolder(const std::filesystem::path& from, const std::filesystem::path& to, std::string* error = nullptr);
bool copyMediaFolder(const std::filesystem::path& from, const std::filesystem::path& to, std::string* error = nullptr);
// A game's media folder `from` taken to `root` as the game is saved there: moved (an unsaved game's, the first time it
// is saved) or copied (a copy, which shares nothing). The id the folder has there: its own, or a new one when its own
// is taken there (a copy beside the same database always gets one); its own when it is there already and moved. nullopt
// when it cannot be done (`error` says why), the folder left where it was.
[[nodiscard]] std::optional<std::string> carryMedia(const std::filesystem::path& from,
                                                    const std::filesystem::path& root, bool move,
                                                    std::string* error = nullptr);

// The path of the move that leads to position `ply` of `line` (-1 the game); empty for the start.
[[nodiscard]] MovePath movePath(const GameTree& tree, int line, int ply);
// Where a path's move is now: the line that holds it and the position it leads to; nullopt when no line of the game
// plays those moves.
[[nodiscard]] std::optional<std::pair<int, int>> pathPlace(const GameTree& tree, const MovePath& path);
// Every mark's place at once (nullopt for those lost), in their order: once for a game, however many marks.
[[nodiscard]] std::vector<std::optional<std::pair<int, int>>> markPlaces(const GameTree& tree,
                                                                         const std::vector<MediaMark>& marks);

// A mark set on a move, replacing the one it had; the marks kept in the order of their times.
void setMark(GameMedia& media, MovePath path, double time);
// The mark of a move taken off; false when it had none.
bool removeMark(GameMedia& media, const MovePath& path);
// The index of the mark of the latest time at or before `time` among those whose place is known (`places`, as
// markPlaces() gives them); nullopt before the first.
[[nodiscard]] std::optional<std::size_t> markBefore(const GameMedia& media,
                                                    const std::vector<std::optional<std::pair<int, int>>>& places,
                                                    double time);

}  // namespace fcg::study
