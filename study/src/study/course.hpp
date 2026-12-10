#pragma once

// An annotated game studied as a course (#130, mockup M27, Course; points 6 to 8 of its decisions): where it stops to
// ask "What would you play?", what an answer is worth without an engine, and the questions an author writes in the
// notation. Without ImGui; the Training page's Courses part and the course played on the Board are gui's
// (courses_page.hpp), the progress kept in the profile is gui's too (courses.hpp).
//
// The author's question is a command of the move's comment, as the other [%rs ...] commands are: RookStudio reads it,
// another program keeps it in the comment or drops it, and the PGN's text stays readable:
//
//     [%rs question POINTS "hint" solution="text" time=SECONDS]
//
// POINTS, the points the move is worth (2 by default when it is left out); then the hint, quoted, shown first when
// the user asks for a hint (none: left out); then fields of the form key=value, in any order: `solution`, a text shown
// after the answer in place of the move's comment; `time`, the seconds the question gives (none: no clock). A text is
// quoted, `"` and `\` escaped with a `\`, its spaces made single, its `]` and `}` left out (they would end the command
// or the comment). A field this version does not know (written by a later one) is kept as written and written back
// after the others; the command is read whatever its fields' order, and written in this order. The question is on the
// move to find: the course stops before it.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

#include "game.hpp"

namespace fcg::study {

// What a question is worth when nobody said: the game's move 2 points.
inline constexpr int COURSE_POINTS = 2;
// The most points a question may be worth.
inline constexpr int COURSE_MOST_POINTS = 99;

struct CourseQuestion {
    int points = COURSE_POINTS;
    std::string hint;                // the author's hint, shown before the ladder's steps
    std::string solution;            // shown after the answer in place of the move's comment
    int seconds = 0;                 // the question's clock; 0: none
    std::vector<std::string> extra;  // the fields this version does not know, "key=value" as written
    bool operator==(const CourseQuestion&) const = default;
};

// The command, as written in the move's comment.
[[nodiscard]] std::string questionCommand(const CourseQuestion& question);
// A [%rs question ...] command read back; none for another command, or one whose quotes do not close.
[[nodiscard]] std::optional<CourseQuestion> readQuestion(std::string_view command);
// The question of a move's notes (its first such command); none when it has none.
[[nodiscard]] std::optional<CourseQuestion> questionOf(const MoveNotes& notes);
// The move's question set (in place of the one it had, at its place among the commands, else after them), or taken
// away (none). True when the notes changed.
bool setQuestion(MoveNotes& notes, const std::optional<CourseQuestion>& question);
// Whether a move of the game itself (not of a variation) has a question.
[[nodiscard]] bool hasQuestions(const GameTree& tree);

// Where a course stops (point 6): at the annotator's moments (a move with a comment, a symbol !, ?, !!, ??, !?, ?!, a
// variation, or a question of the author's), at every move of one side, or at the author's questions only.
enum class CourseStops { Moments, White, Black, Questions };

// A question of the course: the game's move `ply` (0 for its first move; the position before it is the game's
// position `ply`) to find, what it is worth, the author's hint, solution text and clock when the move has a question.
struct CourseStop {
    int ply = 0;
    CourseQuestion question;
    bool authored = false;  // the move has a question of the author's
};

// Whether the game's move `ply` is one of the annotator's moments: a comment before or after it (the assistant's
// left out: it is no annotator's), a symbol $1 to $6, a variation in its place, or an author's question.
[[nodiscard]] bool annotatorMoment(const GameTree& tree, int ply);
// The questions of a game, in its order, the moves of its game only (a variation is no question).
[[nodiscard]] std::vector<CourseStop> courseStops(const GameTree& tree, CourseStops stops);

// What an answer is worth, without an engine (point 7): the game's move all the question's points; the first move of
// one of the annotator's variations in its place, not marked ? or ??, half of them (rounded down); anything else none.
// The hints are taken off after (a point a step: hintedPoints(), gui's hint_ladder.hpp).
struct CourseVerdict {
    int points      = 0;      // before the hints
    bool game_move  = false;  // the game's move
    int variation   = -1;     // the annotator's variation it begins (the first one), -1 when none
    bool marked_bad = false;  // that variation's first move is marked ? or ??
    bool operator==(const CourseVerdict&) const = default;
};
[[nodiscard]] CourseVerdict judgeCourseMove(const GameTree& tree, int ply, chess::Move move, int points);

// The variations in place of the game's move `ply` (its alternatives), in their order.
[[nodiscard]] std::vector<int> courseVariations(const GameTree& tree, int ply);

// A game's own number, the same whatever its comments: its start position, the moves of the game, its players, event,
// date and round. Its progress is kept under it.
[[nodiscard]] uint64_t courseGameId(const GameTree& tree);
// The same as 16 hexadecimal digits, a file's name.
[[nodiscard]] std::string courseGameKey(const GameTree& tree);

// The games of a PGN text, each its own text, in their order (empty texts between them left out).
[[nodiscard]] std::vector<std::string> splitPgnGames(std::string_view text);

}  // namespace fcg::study
