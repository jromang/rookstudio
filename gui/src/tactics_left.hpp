#pragma once

// An opponent that leaves the user tactics to find (#216, mockup M28, Chances; points 12 to 14 of its decisions),
// without ImGui and without an engine: given the evaluations of a first look and of the checks, and the game's state,
// whether the engine leaves one now, which of its moves, and of what kind; then, once the game is over, which were
// found, the game's variations, comments and tags, and the cards of the day's review the missed ones become.
//
// The rule:
// 1. Only in a contested game: the evaluation within TACTICS_CONTESTED_CP of level (the analysis engine's search of the
//    position, TACTICS_NODES), from move TACTICS_FROM_MOVE to move TACTICS_TO_MOVE, never sooner than TACTICS_GAP moves
//    after the last one left, and within the frequency chosen: at most one a game, or whenever it can.
// 2. Its candidates: the moves that look sound at a first look, within TACTICS_LOOK_CP of the best at a one-ply search
//    (depth 1, MultiPV over the legal moves; its quiescence still sees a piece left to a plain capture).
// 3. A candidate leaves a chance when, after it, a single move wins for the user: the best +2 or more, the next +0.5 at
//    most (the rule of the exercises drawn from a database, #212: HUNT_WINS_BEST, HUNT_WINS_NEXT), at TACTICS_NODES
//    with two lines; not when that move takes back on the square the candidate just took on, nor when it escapes a
//    check with three moves or fewer (the same exercises' exclusions: any player finds those).
// 4. Its kind, by the winning move: easy, it takes a man that nothing of the engine's defends (its square attacked by
//    none of them), or it mates (at once, or by force: the check's best a mate); medium, any other check, capture or
//    promotion, which starts a combination; hard, a quiet move. Only the kind chosen is played: among several, the one
//    that looks best at the first look. When none comes, the engine plays its own move. (The mockup's measure drew
//    these lines so; at a first look, a piece left to a plain capture rarely looks sound.)
//
// The game's loop (board_game.hpp, BoardMatchSetup::Tactics) asks the analysis engine, one thread, within its share of
// the time the move would take (TACTICS_SHARE): its time is the engine's own thinking, charged to its clock. Nothing
// during the game says when.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <chess.hpp>
#include <json.hpp>

#include "analysis.hpp"
#include "pgn_store.hpp"

namespace fcg {

enum class TacticKind { Easy, Medium, Hard };
NLOHMANN_JSON_SERIALIZE_ENUM(TacticKind,
                             {{TacticKind::Easy, "easy"}, {TacticKind::Medium, "medium"}, {TacticKind::Hard, "hard"}})

inline constexpr int TACTICS_CONTESTED_CP  = 200;     // a contested game: its evaluation this close to level
inline constexpr int TACTICS_FROM_MOVE     = 10;      // from this move…
inline constexpr int TACTICS_TO_MOVE       = 40;      // …to this one
inline constexpr int TACTICS_GAP           = 8;       // moves at least between two
inline constexpr int TACTICS_LOOK_CP       = 100;     // a candidate looks sound: this close to the best at a first look
inline constexpr int TACTICS_LOOK_DEPTH    = 1;       // the first look's depth
inline constexpr uint64_t TACTICS_NODES    = 100000;  // the checks' search, and the contested position's
inline constexpr double TACTICS_SHARE      = 0.5;     // of the time the move would take, at most for the checks
inline constexpr std::size_t TACTICS_PLIES = 6;       // of the winning line kept, its move first

// A tactic left: the engine's move, after which the user's move `win` wins.
struct TacticLeft {
    int ply    = 0;    // the engine's move's place in the game (the moves played before it)
    int number = 0;    // its move number
    std::string move;  // the engine's move, UCI
    std::string win;   // the user's winning move, UCI
    TacticKind kind = TacticKind::Medium;
    int best = 0, next = 0;         // the user's best and next move after it, centipawns (huntCp())
    int depth = 0;                  // the check's depth
    std::vector<std::string> line;  // the winning line, `win` first, TACTICS_PLIES at most
    // The user's reply as the analysis engine judged it at the engine's next turn (the user's point of view, huntCp()),
    // and that position's line (the engine's reply first); none when the game ended before.
    std::optional<int> reply_cp;
    std::vector<std::string> reply_line;
    bool operator==(const TacticLeft&) const = default;
};
void to_json(nlohmann::json& j, const TacticLeft& t);
void from_json(const nlohmann::json& j, TacticLeft& t);

// ---------------------------------------------------------------------------
// When, and which

// Whether the engine may leave one at move `number`, those of `left` left before it: from move 10 to move 40; once a
// game unless `often`, and then TACTICS_GAP moves at least after the last one.
[[nodiscard]] bool tacticsWindow(int number, std::span<const TacticLeft> left, bool often);
// Whether the game is contested: its evaluation (centipawns, either side's) within 2 pawns of level.
[[nodiscard]] bool tacticsContested(int cp);

// The first look's candidates (its lines on `board`, the engine to move, scores the engine's): the legal moves within
// TACTICS_LOOK_CP of the best, the best-looking first.
[[nodiscard]] std::vector<std::string> tacticCandidates(const chess::Board& board, std::span<const AnalysisLine> look);

// The kind of the winning move `win` on `board`, the user to move there; `forced_mate`: its line mates by force.
[[nodiscard]] TacticKind tacticKind(const chess::Board& board, chess::Move win, bool forced_mate = false);

// Whether the engine's `move` on `before` (the engine to move) leaves a chance, by the check's lines of the position
// after it (MultiPV 2, the user to move, the user's scores): the tactic, its kind and line; none otherwise.
[[nodiscard]] std::optional<TacticLeft> tacticAfter(const chess::Board& before, const std::string& move,
                                                    std::span<const AnalysisLine> check);

// The check of a candidate (UCI): the lines of the position after it, MultiPV 2; none to stop the checks (out of the
// time for them, the search interrupted).
using TacticCheck = std::function<std::optional<std::vector<AnalysisLine>>(const std::string& candidate)>;

// The chances among the first look's candidates, checked in its order: with `kind`, the first of that kind alone (the
// checks stop there: the one played); without, every one of every kind (a measure). `checked` gets the candidates
// checked.
[[nodiscard]] std::vector<TacticLeft> findTactics(const chess::Board& board, std::span<const AnalysisLine> look,
                                                  std::optional<TacticKind> kind, const TacticCheck& check,
                                                  int* checked = nullptr);

// The searches the choice asks, in this order and only as far as it needs them: the position's evaluation (the engine
// to move, its centipawns, huntCp()), the first look's lines, each candidate's check. Each answers none to stop.
struct TacticSearches {
    std::function<std::optional<int>()> eval;
    std::function<std::optional<std::vector<AnalysisLine>>()> look;
    TacticCheck check;
};
// The tactic the engine leaves on `board` (the engine to move), those of `left` left before, the frequency `often`
// and the kind chosen: none when the window is closed, the game not contested, or no chance of the kind comes (or a
// search stopped).
[[nodiscard]] std::optional<TacticLeft> chooseTactic(const chess::Board& board, std::span<const TacticLeft> left,
                                                     bool often, TacticKind kind, const TacticSearches& searches);

// ---------------------------------------------------------------------------
// After the game

// A tactic left and what the user played after it: found when it is the winning move; `reply` empty when the game
// ended before.
struct TacticOutcome {
    TacticLeft tactic;
    std::string reply;  // UCI
    bool found = false;
};
// The tactics left that the game played (a move taken back takes its own away), in its order.
[[nodiscard]] std::vector<TacticOutcome> tacticOutcomes(const ReplayGame& game, bool chess960,
                                                        std::span<const TacticLeft> left);
[[nodiscard]] int tacticsFound(std::span<const TacticOutcome> outcomes);

// What the winning line wins, from the commentary's facts of the line (exerciseThemes()) or the evaluation: a mate at
// once, a mate further on, the queen, a rook, a piece, material, or only the evaluation.
enum class TacticGain { Mates, Mate, Queen, Rook, Piece, Material, Evaluation };
[[nodiscard]] TacticGain tacticGain(const chess::Board& after, const TacticLeft& tactic);

// The kind as a chip says it: "easy", "medium", "hard"; and what it means: "the winning move takes a man left
// undefended, or mates".
[[nodiscard]] std::string tacticKindName(TacticKind kind);
[[nodiscard]] std::string tacticKindMeans(TacticKind kind);
// The kind as the end says it: "easy, a man left undefended taken, or a mate", "medium, a check or a capture that
// starts a combination", "hard, a quiet move".
[[nodiscard]] std::string tacticKindText(TacticKind kind);
// The evaluation after the winning move as White's: "−4.50", "#−3" (`user` the side that wins).
[[nodiscard]] std::string tacticEvalText(const TacticLeft& tactic, chess::Color user);
// "11…c4!", numbered, the interface's piece letters; "11.O-O" for the engine's move.
[[nodiscard]] std::string tacticWinText(const chess::Board& after, const TacticLeft& tactic);
[[nodiscard]] std::string tacticMoveText(const chess::Board& before, const TacticLeft& tactic);
// What it wins as the end says it: "wins a piece (−4.50)", "mates", "wins (−2.31)".
[[nodiscard]] std::string tacticGainText(TacticGain gain, const std::string& eval);
// The comment after the engine's move in the saved game: "Left on purpose: 11…c4 won a piece."
[[nodiscard]] std::string tacticComment(const chess::Board& after, const TacticLeft& tactic, chess::Color user);

// The game as it is saved: the tags Chances (the tactics left) and ChancesFound (those found), the comment after each
// engine's move left, and each missed one's winning line as a variation in place of the user's reply.
[[nodiscard]] GameTree tacticsTree(ReplayGame game, bool chess960, std::span<const TacticOutcome> outcomes);
// The variation of a missed one in a tree tacticsTree() made, -1 when it has none.
[[nodiscard]] int tacticVariation(const GameTree& tree, const TacticOutcome& outcome);

}  // namespace fcg
