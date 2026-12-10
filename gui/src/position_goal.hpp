#pragma once

// A position played out against the engine with a goal (#208, mockup M27, Position; points 2 to 4 and 11 of its
// decisions), without ImGui: the goal proposed from the starting evaluation and the rules that decide it, each of the
// user's moves graded against the engine's best, what a move changed (the commentary's facts, never a language model),
// the game's accuracy and summary at its end, and the tags the kept game carries. The Play page's sheet sets the goal
// (view_play.cpp), the game against an engine follows it; the positions before a mistake come back in the day's review
// (played_positions.hpp).
//
// The goal, for the side the user plays:
//   - Win: reached by mate, by a win the tables at hand confirm, or by the engine resigning; failed by a draw or a
//   loss,
//     or when the evaluation stays below +1 for 3 of the user's moves in a row. Played to the end: it has no span.
//   - Keep the advantage, over N moves: reached when the N moves are played and the evaluation after the last is +1 or
//     more (a win before them reaches it too); failed when it stays below +1 for 3 moves in a row, is below +1 after
//     the last, or the game is drawn or lost before.
//   - Hold the draw, over N moves: reached by a draw (by rule, or agreed) or a win, or when the N moves are played and
//     the evaluation after the last is −1 or more; failed by a loss, or when it stays below −1 for 3 moves in a row, or
//     is below −1 after the last.
//   To the end (no span), Keep is reached by a win and Hold by a draw or a win; the 3 moves in a row still fail them.
// The evaluation is the analysis engine's after each of the user's moves, the user's point of view: the score of the
// move's own line in the search that grades it.

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>
#include <commentary/fact_parts.hpp>
#include <commentary/position.hpp>
#include <json.hpp>
#include <types/score.hpp>

#include "analysis.hpp"
#include "pgn_store.hpp"

namespace fcg {

// ---------------------------------------------------------------------------
// The goal

enum class PlayGoal { None, Win, Hold, Keep };
NLOHMANN_JSON_SERIALIZE_ENUM(
    PlayGoal, {{PlayGoal::None, "none"}, {PlayGoal::Win, "win"}, {PlayGoal::Hold, "hold"}, {PlayGoal::Keep, "keep"}})

inline constexpr int GOAL_MOVES        = 12;    // the span proposed
inline constexpr int GOAL_REVIEW_MOVES = 4;     // a position of the day's review, played again over so many moves
inline constexpr int GOAL_WIN_CP       = 300;   // from +3 for the user, Win is proposed
inline constexpr int GOAL_KEEP_CP      = 100;   // from +1, Keep the advantage; the line Win and Keep stay above
inline constexpr int GOAL_HOLD_CP      = -100;  // the line Hold the draw stays above
inline constexpr int GOAL_RUN          = 3;     // the user's moves in a row below the line that fail the goal
// The spans the sheet offers; 0: to the end of the game.
inline constexpr std::array<int, 5> GOAL_SPANS = {4, 8, 12, 20, 0};

// The goal proposed for a starting evaluation of `cp` (centipawns, the user's point of view): Win from +3, Keep the
// advantage from +1, else Hold the draw.
[[nodiscard]] PlayGoal proposedGoal(int cp);
// The span a goal is proposed with: Win none (to the end), the others GOAL_MOVES.
[[nodiscard]] int proposedSpan(PlayGoal goal);
// Whether the sheet offers a span for a goal: Win is played to the end (a position of the day's review alone plays it
// over GOAL_REVIEW_MOVES, reached then with the evaluation still +3 or more after them).
[[nodiscard]] constexpr bool goalHasSpan(PlayGoal goal) noexcept {
    return goal == PlayGoal::Hold || goal == PlayGoal::Keep;
}
// The evaluation the user stays at or above, 3 moves in a row below it failing the goal: +1 for Win and Keep, −1 for
// Hold.
[[nodiscard]] int goalLine(PlayGoal goal);
// The evaluation the user must still have after the span's last move: +3 for Win, +1 for Keep, −1 for Hold.
[[nodiscard]] int goalEndLine(PlayGoal goal);
// "Win", "Hold the draw", "Keep the advantage", "None: a game", in the interface's language.
[[nodiscard]] const char* goalName(PlayGoal goal);
// "12 moves", "to the end".
[[nodiscard]] std::string spanText(int moves);
// The rules, as the sheet's tooltip says them.
[[nodiscard]] std::string goalRulesText();

enum class GoalState { Playing, Reached, Failed };
// Why the goal was decided.
enum class GoalWhy { None, Mate, Tables, Resigned, Won, Drawn, Lost, Below, Span, EndBelow, GivenUp, Stopped };

// The goal followed along the game.
struct GoalTrack {
    PlayGoal goal = PlayGoal::None;
    int moves     = GOAL_MOVES;   // the span; 0: to the end
    std::optional<int> start_cp;  // the starting evaluation, the user's point of view
    int played = 0;               // the user's moves graded
    int below  = 0;               // in a row, below the line
    std::optional<int> last_cp;   // after the user's last move
    GoalState state = GoalState::Playing;
    GoalWhy why     = GoalWhy::None;
    int lost_at     = -1;  // the user's move (counted from 1) the goal was decided at, -1 at the game's end

    [[nodiscard]] bool on() const noexcept { return goal != PlayGoal::None; }
    [[nodiscard]] bool decided() const noexcept { return state != GoalState::Playing; }
    [[nodiscard]] int span() const noexcept { return goal == PlayGoal::None ? 0 : std::max(0, moves); }
};

// After a user's move: its evaluation (none when it could not be graded: it counts as played, but not below the line)
// and what the tables say of the position after it (+1 the user wins, 0 a draw, −1 a loss; none when they cannot
// tell). Decides the goal when the move does.
void goalAfterMove(GoalTrack& track, std::optional<int> cp, std::optional<int> tables = std::nullopt);
// The game ended before the goal was decided: `score` the user's (1 won, 0 drawn, −1 lost; none for a game stopped),
// `resigned` the engine resigned.
void goalAtEnd(GoalTrack& track, std::optional<int> score, bool resigned = false);
// "Give up the goal".
void goalGivenUp(GoalTrack& track);

// "Goal reached: the advantage kept", "Goal not reached: the draw not held", "Goal: keep the advantage" while played.
[[nodiscard]] std::string goalVerdictText(const GoalTrack& track);
// Why, in a few words: "12 moves played above +1", "below +1 for 3 of your moves in a row (moves 9 to 11)".
[[nodiscard]] std::string goalWhyText(const GoalTrack& track);

// The kept game's tags (written in English, as the other tags of a game against an engine): Goal "keep the advantage,
// 12 moves" (or "win, to the end"), GoalResult "reached" or "not reached" ("*" while played).
[[nodiscard]] std::string goalTag(PlayGoal goal, int moves);
[[nodiscard]] std::optional<std::pair<PlayGoal, int>> goalOfTag(std::string_view tag);
[[nodiscard]] std::string goalResultTag(GoalState state);
[[nodiscard]] GoalState goalStateOfTag(std::string_view tag);

// ---------------------------------------------------------------------------
// The grades

enum class MoveGrade { Best, Excellent, Good, Inaccuracy, Mistake, Blunder };
NLOHMANN_JSON_SERIALIZE_ENUM(MoveGrade, {{MoveGrade::Best, "best"},
                                         {MoveGrade::Excellent, "excellent"},
                                         {MoveGrade::Good, "good"},
                                         {MoveGrade::Inaccuracy, "inaccuracy"},
                                         {MoveGrade::Mistake, "mistake"},
                                         {MoveGrade::Blunder, "blunder"}})
inline constexpr std::array<MoveGrade, 6> ALL_GRADES = {MoveGrade::Best,    MoveGrade::Excellent,
                                                        MoveGrade::Good,    MoveGrade::Inaccuracy,
                                                        MoveGrade::Mistake, MoveGrade::Blunder};
// Below the review's inaccuracy (5 points of the chances between people, commentary/review.cpp), a move losing less
// than this many points is excellent, else good.
inline constexpr double EXCELLENT_LOSS = 2.0;
// "the best", "excellent", "good", "inaccuracy", "mistake", "blunder".
[[nodiscard]] const char* gradeName(MoveGrade grade);

// One of the user's moves, graded: the position before it, the move, the engine's best line and the move's own, both
// scored from the user's point of view, by the search that weighed every move while the user thought.
struct GradedMove {
    int ply = -1;      // in the game, from 0
    std::string fen;   // before the move
    std::string move;  // UCI
    MoveGrade grade = MoveGrade::Good;
    int best_cp     = 0;  // the best move's evaluation, the user's point of view, mates at ±1000 (warningCp())
    int played_cp   = 0;  // the move's
    std::optional<fastchess::Score> best_score, played_score;  // as the engine gave them, the user's point of view
    std::vector<std::string> best_pv;                          // UCI, the best move first
    std::vector<std::string> played_pv;                        // UCI, the move first
    int depth       = 0;
    double accuracy = 100.0;  // lichess's move accuracy, as the review computes it
    double lost     = 0.0;    // the chances between people the move lost, in points

    // The pawns it loses against the best, never below 0: "−1.35".
    [[nodiscard]] double lossPawns() const noexcept {
        return best_cp > played_cp ? (best_cp - played_cp) / 100.0 : 0.0;
    }
    [[nodiscard]] bool bestPlayed() const { return !best_pv.empty() && best_pv.front() == move; }
};
void to_json(nlohmann::json& j, const GradedMove& g);
void from_json(const nlohmann::json& j, GradedMove& g);

// A move graded from the search's lines (their scores the side to move's, the user's): `best` its first line, `played`
// the line that starts with the move. The judgment is the review's (commentary::weigh(): the chances between people
// lost, 5, 10 and 15 points an inaccuracy, a mistake, a blunder, or what it costs the position); the engine's own move
// is the best, a move losing less than EXCELLENT_LOSS excellent, the rest good. None when a line has no score or
// does not start from the position.
[[nodiscard]] std::optional<GradedMove> gradeMove(const chess::Board& before, chess::Move move,
                                                  const AnalysisLine& best, const AnalysisLine& played);

// "9.Bg5", "9…Kd8": a move numbered, in the interface's piece letters.
[[nodiscard]] std::string numberedSan(const chess::Board& before, chess::Move move);
// "The best: 11.O-O-O (+2.80)".
[[nodiscard]] std::string bestText(const GradedMove& g);
// "+2.59", "#3", "−1.00" (a minus sign).
[[nodiscard]] std::string cpText(int cp);

// The counts per grade, the accuracy of the user's moves.
struct GradeCounts {
    std::array<int, 6> by_grade{};  // in ALL_GRADES' order
    [[nodiscard]] int of(MoveGrade grade) const { return by_grade[static_cast<std::size_t>(grade)]; }
};
[[nodiscard]] GradeCounts gradeCounts(std::span<const GradedMove> moves);
// The accuracy of the user's moves as a game's review measures it (commentary::review(), lichess's game accuracy) on
// the line from the first move graded to the last, every position of it analysed: the searches before the user's
// moves and the lines after them; the mean of the moves' accuracies when the review cannot tell (a move not graded
// between them). None without a graded move.
[[nodiscard]] std::optional<double> gradedAccuracy(const ReplayGame& game, bool chess960,
                                                   std::span<const GradedMove> moves);

// ---------------------------------------------------------------------------
// What a move changed

// A fact a move made or lifted, as the line under it says it.
struct MoveChange {
    enum class Kind {
        MateThreat,       // the mover threatens mate
        WinsMaterial,     // once the captures settle, the mover is ahead of where it was
        GivesMaterial,    // … behind
        Fork,             // the moved piece hits two pieces at once
        Threat,           // the mover threatens to win `piece`
        PinMade,          // `piece` pinned by `by` (the mover's) to `behind`
        Pinned,           // the mover's `piece` now pinned by `by` to `behind`
        PinLifted,        // the pin on `piece` is gone
        Castles,          // the mover's king sheltered by castling
        LosesCastling,    // `side`'s king can no longer castle
        KingExposed,      // `side`'s king has lost its shelter
        KingSheltered,    // … has it again
        PassedPawn,       // `piece`, a passed pawn of `side`
        IsolatedPawn,     // `piece`, an isolated pawn of `side`
        DoubledPawns,     // `side`'s pawns doubled on `file`
        BackwardPawn,     // `piece`, a backward pawn of `side`
        DevelopmentLead,  // `side` leads in development
        LeadGone,         // `side`'s lead in development is gone
        RookOpenFile,     // `piece`, a rook on an open file
        RookSeventh,      // `piece`, a rook on its seventh rank
        Outpost,          // `piece`, a knight on an outpost
    };
    Kind kind              = Kind::Castles;
    commentary::Color side = commentary::Color::White;  // whose king, pawn, piece or gain it is
    commentary::Placed piece{};                         // the piece it is about
    commentary::Placed by{};                            // a pin's pinner; a fork's second target
    commentary::Placed behind{};                        // what a pin holds the piece to
    commentary::File file                    = commentary::File::A;
    int pawns                                = 0;      // material: how much
    bool has_piece                           = false;  // material: `piece` is the one piece it comes to
    int rank                                 = 9;      // most telling first
    bool operator==(const MoveChange&) const = default;
};

// What the move `uci` changed in `fen`, two facts at most, the most telling first, from the commentary's detectors:
// a threat of mate; the material won or given once the captures settle along `line` (the move, then the engine's line
// after it, its first commentary::SETTLING_PLIES plies; the move alone finished by an exchange evaluation); a fork, a
// threat to win a piece, a pin made or lifted; the king's safety (castling, the right to castle lost, a king exposed or
// sheltered); the pawns (passed, isolated, doubled, backward); development (a lead gained or gone); activity (a rook on
// an open file or its seventh rank, a knight on an outpost). Only what the move changed: a fact the position already
// had is not said again. `count_material` false leaves the material out (an engine's reply its user's line already
// counted). Empty when nothing changed, or the move does not play.
[[nodiscard]] std::vector<MoveChange> moveChanges(const std::string& fen, const std::string& uci,
                                                  std::span<const std::string> line, bool count_material = true);
inline constexpr std::size_t CHANGES_SAID = 2;
// The line under the move: "Pins the knight on f6 to the queen on e7."
[[nodiscard]] std::string changeText(const MoveChange& change);
// The changes of a move as one line: "Castles: the white king in safety. A rook on the open d-file."
[[nodiscard]] std::string changesText(std::span<const MoveChange> changes);

// What the end's summary says of the game: the most telling change of each move that had one, with its move and what a
// mistake cost, four at most, in the game's order: "9…Kd8: the black king can no longer castle; 11.Be3: the pin on the
// knight on f6 is lifted, which cost 1.35".
struct SummaryItem {
    std::string move;  // "9…Kd8"
    MoveChange change;
    double cost = 0;  // pawns, for a mistake or a blunder of the user's
};
inline constexpr std::size_t SUMMARY_ITEMS = 4;
[[nodiscard]] std::vector<SummaryItem> summaryItems(std::vector<SummaryItem> all);
[[nodiscard]] std::string summaryText(std::span<const SummaryItem> items);

// ---------------------------------------------------------------------------
// The kept game

// What a game played with a goal keeps in play/games.jsonl beside the other fields (only when it had a goal, so that
// the other lines stay as they were): the goal, its span, the result, the accuracy, the counts per grade.
struct GoalRecord {
    PlayGoal goal   = PlayGoal::None;
    int moves       = 0;
    GoalState state = GoalState::Playing;
    std::optional<double> accuracy;
    std::array<int, 6> grades{};
    bool review                              = false;  // a position of the day's review, played again
    bool operator==(const GoalRecord&) const = default;
};
void writeGoalRecord(nlohmann::json& line, const GoalRecord& record);
[[nodiscard]] GoalRecord readGoalRecord(const nlohmann::json& line);
// "graded, goal: keep the advantage, reached", as the end and the list of games say it.
[[nodiscard]] std::string goalRecordText(const GoalRecord& record);

}  // namespace fcg
