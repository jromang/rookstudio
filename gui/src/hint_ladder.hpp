#pragma once

// The ladder of hints (#209, mockup M27, Hints): four steps the exercises share, Alt+H again for the next one. The
// moment (how critical the position is: "your opponent just went wrong", "only one move holds", "there is a mate"),
// the idea (the puzzle's themes in words, else the commentary's facts of the best move: a fork, a pin, a deflection…,
// never a language model), the piece (its square ringed on the board), the move. A step with nothing to say is left
// out, the ladder going to the next one that has something.
//
// What each kind of exercise knows makes its ladder: a puzzle starts after the opponent's mistake and has Lichess's
// themes; a mistake of the user's has its review's evaluations; an endgame the tables' verdict and how many moves keep
// it; a position searched (a game against an engine, guessing the moves) the engine's lines; a game's move alone (a
// course) its facts. What the steps cost is the kind's (point 11 of the mockup's decisions): see the functions below.
// Without ImGui; ui::hintLadder() (widgets.hpp) draws it.
//
// The warning before a losing move (point 12) is decided here too: whether a move loses enough against the best to be
// held before the engine sees it, and what the band over the board says it loses.

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/fsrs.hpp>

#include "analysis.hpp"
#include "lichess_api.hpp"

namespace fcg {

struct MistakeExercise;
struct PuzzlePlay;

// The steps, by their number on the ladder.
inline constexpr int HINT_MOMENT = 1;
inline constexpr int HINT_IDEA   = 2;
inline constexpr int HINT_PIECE  = 3;
inline constexpr int HINT_MOVE   = 4;

struct HintLadder {
    std::string moment;                  // step 1, a sentence; empty when the kind has nothing to say
    std::string idea;                    // step 2, a sentence
    std::optional<chess::Square> piece;  // step 3: the square of the piece to play, ringed on the board
    std::string piece_text;              // "the knight on d4"
    std::optional<chess::Move> move;     // step 4: the move, as the kind shows it (an arrow, its two squares)
    std::string move_text;               // "26…Ne2+", numbered, in the interface's piece letters
    int shown = 0;                       // the highest step shown, 0 before the first
    // The steps shown so far, whatever their numbers (a step with nothing to say is passed over, not shown): what is
    // paid where a hint costs a point a step (guessing the moves, the courses).
    int climbed = 0;

    [[nodiscard]] bool has(int step) const;
    // The first step with something to say after `step` (after the steps shown by default); 0 when there is none.
    [[nodiscard]] int next(int step) const;
    [[nodiscard]] int next() const { return next(shown); }
    [[nodiscard]] bool empty() const { return next(0) == 0; }
    [[nodiscard]] bool open() const { return shown > 0; }
    // Shows the next step that has something to say: false when none is left.
    bool climb();
    // Up to `step` at least (a --focus word's capture, a test): the steps on the way shown too.
    void climbTo(int step);
    // What the ladder's button says: "A hint · Alt+H" before the first step, then "Again · Alt+H (the idea)" naming
    // what the next one gives; "The move is shown" (or "No more hints") at the top.
    [[nodiscard]] std::string buttonLabel() const;
    // A step as the column writes it once shown: "1 · The moment: “…”", "3 · The piece: the knight on d4, ringed.";
    // its title alone ("2 · The idea") while it waits; empty for a step with nothing to say.
    [[nodiscard]] std::string line(int step) const;
    [[nodiscard]] std::string title(int step) const;
    // Whether the board shows the piece's ring (step 3 shown, not yet the move) and the move (step 4 shown).
    [[nodiscard]] bool ringShown() const { return piece && shown >= HINT_PIECE && shown < HINT_MOVE; }
    [[nodiscard]] bool moveShown() const { return move && shown >= HINT_MOVE; }
};

// ---------------------------------------------------------------------------
// The ladders

// A Lichess puzzle, or an exercise of a collection, at `step` (the solution's move asked, an even place): its moment
// from its themes (mateIn2, crushing, advantage, equality, defensiveMove) and from the opponent's last move (a capture
// not to take back at once), else from its solution's facts; its idea from its motif themes (fork, pin, deflection,
// back-rank mate…), else from the commentary's facts of its solution; the solution's move. `themes`: Lichess's keys.
[[nodiscard]] HintLadder puzzleLadder(const PuzzlePlay& play, std::size_t step, std::span<const std::string> themes);

// One of the user's mistakes: its moment from the review's evaluations (the best move's, the game's move's), its idea
// from the facts of the review's best line, else from the mistake's kind ("What to work on"), the review's best move.
[[nodiscard]] HintLadder mistakeLadder(const MistakeExercise& exercise);

// A position of the user's repertoire: how many moves it has there (an important one said), the idea of its first move
// from its facts (castling, a piece developed, a pawn break…), else the user's note when it does not name the move;
// that move's piece, the move.
[[nodiscard]] HintLadder repertoireLadder(const chess::Board& board, std::span<const std::string> sans,
                                          const std::string& comment, bool important);

// An endgame against the tables: the tables' verdict and how many moves keep it, the endgame's own idea (the
// catalogue's text, in English: translated here) else the facts of the tables' move; no piece step: the move is the
// tables'. `mate_goal`: the elementary mates, counted to the mate.
[[nodiscard]] HintLadder endgameLadder(const chess::Board& board, const lichess::Tablebase& answer,
                                       const std::string& idea_en, bool mate_goal);

// A position the engine searched (a game against an engine; guessing the moves, #210): `lines` its lines, best first,
// their scores the side to move's; `last` the opponent's move just played, `before_cp` the best score the user had
// at their move before (centipawns, the user's point of view): the opponent went wrong when it rose. Its moment from
// the gap between the best move and the next, a mate, the opponent's mistake (`last_took`: the opponent's move took, a
// piece not to take back at once); its idea from the facts of the best line.
[[nodiscard]] HintLadder analysedLadder(const chess::Board& board, std::optional<chess::Move> last, bool last_took,
                                        std::span<const AnalysisLine> lines, std::optional<int> before_cp);

// A game's move without an engine (a course's question, #130): its idea from its facts, its piece, the move; no moment.
[[nodiscard]] HintLadder moveLadder(const chess::Board& board, chess::Move move);

// The idea of `move` from `board` and of the line it starts (UCI, the move first), by the commentary's facts, as the
// ladder's idea says it ("A pin.", "A fork, with check."): a calculation's line right to its end (#211). Empty when
// none of its facts is one a hint says.
[[nodiscard]] std::string lineIdeaText(const chess::Board& board, chess::Move move, std::span<const std::string> line);

// The idea of a puzzle's themes in words ("A fork, with check."), empty when none is a motif or a mate's pattern.
[[nodiscard]] std::string themesIdea(std::span<const std::string> themes, bool check);

// ---------------------------------------------------------------------------
// What the steps cost

// Puzzles, collections and Woodpecker: steps 1 and 2 leave a puzzle solved, but graded Hard, without a rating gain;
// steps 3 and 4 make it missed, as the hint did before the ladder.
enum class PuzzleHintCost { None, Hard, Missed };
[[nodiscard]] PuzzleHintCost puzzleHintCost(int shown);
// A puzzle's grade in the day's review: solved without a hint Good, after steps 1–2 Hard, missed (or after steps 3–4)
// Again.
[[nodiscard]] study::fsrs::Rating puzzleReviewGrade(bool solved, int shown);
// Mistakes and repertoire training: right Good (Hard after more than 20 s, study::gradeOf()), after steps 1–3 Hard,
// after step 4 Again; wrong Again.
[[nodiscard]] study::fsrs::Rating hintedGrade(bool right, int shown, double seconds);
// Guessing the moves and the courses (point 11 of the mockup's decisions): a point for each step shown (`steps`,
// HintLadder::climbed, not the number of the highest one: a ladder without a moment costs 1 for its idea), never below
// zero.
[[nodiscard]] int hintedPoints(int points, int steps);
// Endgames: the move (step 4) is help, as the right move was; steps 1 and 2 are free.
[[nodiscard]] constexpr bool endgameHelped(int shown) noexcept { return shown >= HINT_MOVE; }

// What the next steps cost, as the column says under the ladder.
enum class HintKind { Puzzle, Woodpecker, Mistake, Repertoire, Endgame, EngineGame };
[[nodiscard]] std::string hintCostText(HintKind kind, int shown);

// A game against an engine: this many positions where the ladder is opened, at most.
inline constexpr int GAME_HINTS = 3;

// ---------------------------------------------------------------------------
// The warning before a losing move (games against an engine)

inline constexpr int WARN_LOSS_CP = 200;  // a move losing 2 pawns or more against the best is held
// Centipawns of an engine's score as the warning weighs them, the mover's point of view: a mate the cap (±1000).
[[nodiscard]] int warningCp(const fastchess::Score& score);
// The result a score leads to, in win chances (commentary::expected()): a win above 90 %, a loss under 10 %, a draw
// between 30 % and 70 %; none between them, where it is not clear yet (which keeps a small change from crossing a
// line).
enum class ExpectedResult { Loss, Draw, Win };
[[nodiscard]] std::optional<ExpectedResult> expectedResult(int cp);
// Whether a move scoring `played_cp` where the best scores `best_cp` (centipawns, the mover's point of view) is held:
// it loses WARN_LOSS_CP or more, or it turns a win into a draw or worse, or a draw into a loss. Never when it keeps a
// win.
[[nodiscard]] bool warnsBeforeMove(int best_cp, int played_cp);
// What the band says the move loses: "12.Bg5 loses a piece: 12…hxg5." `refutation`: the engine's line after the move
// (UCI), the opponent's reply first.
[[nodiscard]] std::string warningText(const chess::Board& before, chess::Move move,
                                      std::span<const std::string> refutation, int best_cp, int played_cp);

// Why a guess is worse than the game's move (guessing the moves, #210): the engine's reply that refutes it and the
// line after it (four moves at most), from the search that scored the guess, with what the guess loses when it is a
// mate or material that explains most of it: "20…Qxf6 21.Bxc6 Bxc6 22.Rxe7+ (−6.10)", "20.Bd2 loses a piece: 20…Qxd2
// 21.Rxd2 (−3.40)". `game_cp`, `guess_cp`: centipawns for the side that played (warningCp()); `eval`: the guess's
// evaluation as the column writes it. Empty without a reply.
[[nodiscard]] std::string refutationText(const chess::Board& before, chess::Move guess,
                                         std::span<const std::string> refutation, int game_cp, int guess_cp,
                                         const std::string& eval);

}  // namespace fcg
