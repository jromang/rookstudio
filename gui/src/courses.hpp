#pragma once

// The courses' data (#130, mockup M27, Course), without ImGui: what the profile keeps of each game studied as a
// course (its folder "courses", a file a game: courses/<game's key>.json), the cards of the day's review its missed
// questions become, a game played as a course from one question to the next, and the courses shipped with RookStudio
// (gui/assets/courses, embedded at the build: the 18 endgame lessons, and the public-domain books of the list). The
// Training page's Courses part and the course on the Board are courses_page.hpp's; where a course stops and what an
// answer is worth, study's course.hpp.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <study/course.hpp>
#include <study/fsrs.hpp>
#include <study/game.hpp>

namespace fcg {

// The clock a course gives each question when the author gave none ("2 minutes per question", off by default).
inline constexpr int COURSE_CLOCK_S = 120;

// An answer kept: the move played (UCI; empty when the clock ran out), its points after the hints and the most the
// question was worth, the hint steps shown, when.
struct CourseAnswer {
    std::string move;
    int points                                 = 0;
    int max                                    = 0;
    int hints                                  = 0;
    int64_t at                                 = 0;
    bool operator==(const CourseAnswer&) const = default;
};

// A missed question (no point) made a card of the day's review: the question asked again on its day.
struct CourseCard {
    study::fsrs::Card card;
    int64_t since                            = 0;
    bool operator==(const CourseCard&) const = default;
};

// A game studied as a course, as the profile keeps it.
struct CourseProgress {
    std::string key;           // the game's (study::courseGameKey()), the file's name
    std::string course;        // the course it was studied in: "shipped:<file>", "lesson:<endgame>", "file:<path>"…
    std::string course_title;  // its name, as the Courses part lists it
    int game  = 0;             // its place in that course, from 0
    int games = 1;             // the course's games
    std::string title;         // the game's
    std::string pgn;           // the game itself, its comments and variations: resumed without its source
    study::CourseStops stops = study::CourseStops::Moments;
    int clock_s              = 0;         // the course's clock a question; 0: none (the author's own still runs)
    int questions            = 0;         // the questions it has, with these choices
    int next                 = 0;         // where it stopped: the next question's place among them
    std::map<int, CourseAnswer> answers;  // by the game's ply asked
    std::map<int, CourseCard> cards;      // by the game's ply asked
    int64_t started = 0, updated = 0;

    // Every question has its answer: "Review" rather than "Resume".
    [[nodiscard]] bool done() const { return questions > 0 && static_cast<int>(answers.size()) >= questions; }
    [[nodiscard]] int points() const;
    [[nodiscard]] int maxPoints() const;
    // The questions answered without a point, by their plies.
    [[nodiscard]] std::vector<int> missed() const;
    bool operator==(const CourseProgress&) const = default;
};

[[nodiscard]] std::optional<CourseProgress> readCourseProgress(const std::filesystem::path& file);
// Written as <folder>/<key>.json; false when it could not be (said in the console by writeJson()'s callers).
bool writeCourseProgress(const std::filesystem::path& folder, const CourseProgress& progress);

// Every game of the folder, read once and kept: the Courses part, the Today part's card and the day's review read
// them each frame.
class CourseShelf {
   public:
    explicit CourseShelf(std::filesystem::path folder) : folder_(std::move(folder)) {}

    [[nodiscard]] const std::filesystem::path& folder() const { return folder_; }
    [[nodiscard]] const std::map<std::string, CourseProgress>& all();
    [[nodiscard]] const CourseProgress* find(const std::string& key);
    // Kept in memory, and written unless `write` is false (a run for screenshots).
    bool put(CourseProgress progress, bool write = true);
    // The games of a course, by their place in it.
    [[nodiscard]] std::vector<const CourseProgress*> ofCourse(const std::string& course);
    // The most recent first: those begun, the In progress list.
    [[nodiscard]] std::vector<const CourseProgress*> recent();
    // The cards due by `limit` (seconds since the epoch), the longest overdue first: (game's key, ply).
    [[nodiscard]] std::vector<std::pair<std::string, int>> dueCards(int64_t limit);
    [[nodiscard]] std::size_t dueCount(int64_t limit);
    // How long an answer of the review takes, on average (0 when not known).
    int64_t answer_ms = 0;

   private:
    void load();
    std::filesystem::path folder_;
    bool loaded_ = false;
    std::map<std::string, CourseProgress> games_;
};

// The card of a question just missed: graded Again, back within the day (FSRS's ten minutes), as a guess missed is.
[[nodiscard]] CourseCard missedCourseCard(int64_t now, const study::fsrs::Scheduler& scheduler);
// The grade of a card's question answered again: all its points Good, some Hard, none Again.
[[nodiscard]] study::fsrs::Rating courseRating(int points, int max);

// The choices a course starts with, the Courses part's: where it stops and its clock (courses/choices.json).
struct CourseChoices {
    study::CourseStops stops                    = study::CourseStops::Moments;
    int clock_s                                 = 0;
    bool operator==(const CourseChoices&) const = default;
};
[[nodiscard]] CourseChoices readCourseChoices(const std::filesystem::path& folder);
void writeCourseChoices(const std::filesystem::path& folder, const CourseChoices& choices);
[[nodiscard]] const char* stopsWord(study::CourseStops stops);  // "moments", "white", "black", "questions"
[[nodiscard]] study::CourseStops stopsOfWord(std::string_view word);

// ---------------------------------------------------------------------------
// The courses shipped with RookStudio

// A course of the program's: a PGN file of gui/assets/courses embedded at the build (its id, the file's name without
// .pgn), its title, its games. The endgame lessons' file holds the 18 lessons, three games each (EndgameId the
// catalogue's id, Round their order).
struct ShippedCourse {
    std::string id;
    std::string title;
    std::vector<std::string> games;  // each game's PGN
    bool lessons = false;            // the endgame lessons
};
// Every course of the list, read once from the embedded files, in the list's order.
[[nodiscard]] const std::vector<ShippedCourse>& shippedCourses();
[[nodiscard]] const ShippedCourse* shippedCourse(std::string_view id);
// The games of the endgame `endgame`'s lesson, in their order (empty when it has none).
[[nodiscard]] std::vector<std::string> lessonGames(std::string_view endgame);
// The endgames that have a lesson, in the catalogue's order.
[[nodiscard]] std::vector<std::string> lessonEndgames();
// Each embedded file's size in bytes, by its id: what the courses add to the program.
[[nodiscard]] std::map<std::string, std::size_t> shippedSizes();

// A game's name in a course: "White – Black, Event Year", the event alone when the players are not named.
[[nodiscard]] std::string courseGameTitle(const ReplayGame& game);

// ---------------------------------------------------------------------------
// A game played as a course, from one question to the next

// A course's game being studied: its tree, its questions with the choices of its progress, the progress itself. It
// asks the questions in turn (the first not answered), takes the answers, and gives what the column says; drawing
// and the Board are courses_page.hpp's. In a review (`only`): the questions of those plies alone, the progress's
// points unchanged.
class CourseGame {
   public:
    CourseGame(GameTree tree, bool chess960, CourseProgress progress);

    [[nodiscard]] const GameTree& tree() const { return tree_; }
    [[nodiscard]] bool chess960() const { return chess960_; }
    [[nodiscard]] const CourseProgress& progress() const { return progress_; }
    [[nodiscard]] CourseProgress& progress() { return progress_; }
    [[nodiscard]] const std::vector<study::CourseStop>& stops() const { return stops_; }

    // The choices changed: the questions made again, the answers kept by their plies; the next question the first
    // not answered from the one asked now.
    void setChoices(study::CourseStops stops, int clock_s);
    // A review of these plies alone (the missed questions, a card): asked in their order, whatever was answered.
    void reviewOnly(std::vector<int> plies);
    [[nodiscard]] bool reviewing() const { return !only_.empty() || reviewing_; }

    // The question asked now, none at the end.
    [[nodiscard]] const study::CourseStop* current() const;
    [[nodiscard]] int currentIndex() const { return index_; }
    // Its number among the questions (from 1) and their count; in a review, among those reviewed.
    [[nodiscard]] int questionNumber() const;
    [[nodiscard]] int questionCount() const;
    // The seconds its clock gives: the author's, else the course's, 0 for none.
    [[nodiscard]] int seconds() const;
    // The ply the moves read before the question start from: the last question's move, its comment read again (the
    // game's start before the first).
    [[nodiscard]] int readFrom() const { return read_from_; }

    // The answer: `move` (none: the clock ran out) after `hints` steps of hints. Kept in the progress at its first
    // answer (asked again, the first stays); a question missed made a card. The verdict.
    study::CourseVerdict answer(std::optional<chess::Move> move, int hints, int64_t now,
                                const study::fsrs::Scheduler& scheduler);
    // The points of that answer, the hints taken off; the most it was worth.
    [[nodiscard]] int lastPoints() const { return last_points_; }
    [[nodiscard]] int lastMax() const { return last_max_; }
    // On to the next question (false at the end).
    bool next();
    [[nodiscard]] bool finished() const { return index_ < 0; }

   private:
    void seek(int from_ply);

    GameTree tree_;
    bool chess960_ = false;
    CourseProgress progress_;
    std::vector<study::CourseStop> stops_;
    std::vector<int> only_;  // a review's plies, in order
    bool reviewing_      = false;
    std::size_t only_at_ = 0;
    int index_           = -1;  // among stops_, -1 at the end
    int read_from_       = 0;
    int last_points_ = 0, last_max_ = 0;
};

// A course's game made from its PGN and its progress (a new one when `progress` is none), the choices given when it
// is new: none when the PGN is no game.
[[nodiscard]] std::optional<CourseGame> openCourseGame(const std::string& pgn,
                                                       const std::optional<CourseProgress>& kept,
                                                       const CourseChoices& choices);

}  // namespace fcg
