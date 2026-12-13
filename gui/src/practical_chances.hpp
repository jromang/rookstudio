#pragma once

// An engine that plays for practical chances (#129, mockup M28, Human's second view and point 5), without ImGui and
// without an engine: given its moves' evaluations, the user's replies' evaluations (or the tables' results), how
// natural each reply is and the game's positions so far, the move it plays.
//
// The rule:
// 1. The candidates are the moves that keep the evaluation: within CHANCES_WINDOW_CP of the engine's best (its lines,
//    MultiPV), or, with the tables on the disk and CHANCES_TABLES_PIECES pieces or fewer, every move that keeps the
//    tables' result.
// 2. For each of them, the user's replies are weighed: those that lose (CHANCES_LOSING_CP or more behind the best
//    reply, or the tables' result changed), each counting by how natural it is: with Maia-3 at the user's rating
//    (maia_play.hpp, #252), the share of the players of that rating who would play it; without it, each reply counts
//    one. The move with the largest losing weight is played; ties go to the engine's own order (or the tables').
// 3. While it is not worse (its best at CHANCES_WORSE_CP or above): no repetition of a position of the game when
//    another candidate avoids it, no move into a dead draw (one the rules call, or the tables from a position they did
//    not cover) when another keeps chances, and no material given back for nothing: a candidate that keeps less
//    material than the best (CHANCES_MATERIAL_SLACK) is none. Worse than that, its best move, as an engine plays; a
//    mate or a win the tables give is played as the best move too (a win is converted, not prolonged).
//
// The endgames' opponent (endgames_page.hpp) plays for chances even when it is lost (`always`): the defender keeps
// the user's ways of throwing the win away.
//
// The game's loop (board_game.hpp, BoardMatchSetup::Chances) searches with the engine: a share of the move's time
// (CHANCES_FIRST_SHARE) for its lines, the rest for the candidates' replies, each over all the replies (MultiPV); with
// the tables, at once.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/maia.hpp>

#include "analysis.hpp"
#include "lichess_api.hpp"

namespace fcg {

inline constexpr int CHANCES_WINDOW_CP      = 10;     // a candidate keeps the evaluation: this close to the best
inline constexpr int CHANCES_LOSING_CP      = 100;    // a reply loses: this far behind the best reply, or more
inline constexpr int CHANCES_WORSE_CP       = -30;    // below this, the engine is worse: its best move
inline constexpr int CHANCES_DECISIVE_CP    = 10000;  // a mate, or a tables' win in the engine's words: its best move
inline constexpr int CHANCES_MATERIAL_SLACK = 50;     // exchange values: less material than the best by more is given
inline constexpr int CHANCES_TABLES_PIECES  = 5;      // the tables decide from so few pieces
inline constexpr int CHANCES_LINES          = 10;     // the engine's lines of the position (MultiPV), at most
inline constexpr int CHANCES_CANDIDATES     = 8;      // the candidates an engine weighs the replies of, at most
inline constexpr double CHANCES_FIRST_SHARE = 0.35;   // the share of the move's time for the engine's lines
inline constexpr int64_t CHANCES_LEAST_MS   = 300;    // with less time than this for the move, its best move

// A reply of the user's to a candidate, as the engine or the tables judge it.
struct ChanceReply {
    std::string uci;
    std::optional<int> cp;      // the engine's evaluation for the side that replies, centipawns (scoreCp())
    std::optional<int> result;  // or the tables' result for that side: +1 a win, 0 a draw, -1 a loss
    float share = -1.0f;        // the share of the user's level who would play it (Maia); below 0: unknown, counts one
};

// A move of the engine's, as its lines or the tables give it.
struct ChanceMove {
    std::string uci;
    std::optional<int> cp;      // its evaluation for the side that plays it (scoreCp())
    std::optional<int> result;  // or the tables' result it keeps for that side
    int material   = 0;         // what that side keeps once the exchanges after it settle (materialAfter())
    uint64_t key   = 0;         // the position after it (Zobrist)
    bool dead_draw = false;     // the rules draw the game after it, or the tables from a position they did not cover
    std::vector<ChanceReply> replies;  // the other side's replies, every one, once weighed
    bool weighed = false;
};

// Why the move played was played.
enum class ChanceWhy {
    Chances,  // the candidate that leaves the largest losing weight
    Even,     // no candidate leaves a losing reply: the engine's own order
    Alone,    // a single candidate: the engine's best (or the one the rules leave)
    Worse,    // the engine is worse: its best move
    Winning,  // a mate, or a win the tables give: its best move
};

struct ChanceChoice {
    std::size_t index = 0;  // the move played, in the moves
    ChanceWhy why     = ChanceWhy::Alone;
    std::vector<std::size_t> candidates;  // the candidates, in the engine's order
    double losing      = 0.0;             // the losing weight of the move played
    int losing_replies = 0;               // its replies that lose, and of how many
    int replies        = 0;
};

// The candidates among `moves` (the engine's order, its best first), and why, before their replies are weighed:
// none to weigh (a single one, worse, winning) gives the move played at once. `history` holds the keys of the game's
// positions so far, the current one included. `always`: chances even when worse (the endgames' opponent), the rules
// of a better position aside then.
[[nodiscard]] ChanceChoice chanceCandidates(std::span<const ChanceMove> moves, std::span<const uint64_t> history,
                                            bool always = false);
// The move played among the candidates whose replies are weighed: the largest losing weight, ties to the first.
void chooseChance(std::span<const ChanceMove> moves, ChanceChoice& choice);
// Which replies lose: CHANCES_LOSING_CP or more behind the best one, or a worse result by the tables than the best's.
[[nodiscard]] std::vector<bool> losingReplies(std::span<const ChanceReply> replies);
// The losing replies' weight: their shares, or their count when the shares are unknown.
[[nodiscard]] double losingWeight(std::span<const ChanceReply> replies);

// What the side to move keeps after `move` (legal on `board`): its men minus the other side's in exchange values
// (pawn 100, knight 320, bishop 330, rook 500, queen 900), less the most the other side then wins by an exchange on
// one of its men (static exchange evaluation). A move that leaves a man en prise keeps less.
[[nodiscard]] int materialAfter(const chess::Board& board, chess::Move move);
// Whether the rules draw the game after `move` on `board` (played from the game's start, its repetitions known):
// stalemate, too little material, the fifty moves, a threefold repetition.
[[nodiscard]] bool drawnByRules(const chess::Board& board, chess::Move move);

// The engine's lines of `board` (MultiPV) as moves, the best first: a move given by two lines (of different depths)
// once, the first; each with its evaluation, material, key and whether the rules draw after it.
[[nodiscard]] std::vector<ChanceMove> chanceMovesOfLines(const chess::Board& board,
                                                         const std::vector<AnalysisLine>& lines);
// The replies to a move, from the engine's lines of the position after it (every reply searched).
[[nodiscard]] std::vector<ChanceReply> chanceRepliesOfLines(const std::vector<AnalysisLine>& lines);
// The moves of `board` as the tables' answer for it gives them, in its order (the best first), each with the result
// it keeps.
[[nodiscard]] std::vector<ChanceMove> chanceMovesOfTables(const chess::Board& board, const lichess::Tablebase& answer);
// The replies to a move, from the tables' answer for the position after it.
[[nodiscard]] std::vector<ChanceReply> chanceRepliesOfTables(const lichess::Tablebase& answer);
// Maia's shares on the replies (`eval`: the network's evaluation of the position after the move, `after`).
void weighReplies(std::vector<ChanceReply>& replies, const study::MaiaEval& eval, const chess::Board& after);

// A position's answer from the tables (the disk's: probeDiskTables() under lockSyzygy()); none when they do not know.
using TablesOracle = std::function<std::optional<lichess::Tablebase>(const chess::Board&)>;
// Maia's evaluation of the position after a move of `board`, the user to move there; none without a network.
using RepliesShares = std::function<std::optional<study::MaiaEval>(chess::Move)>;

// The practical choice, the moves weighed and the move played (UCI).
struct ChancePick {
    std::string uci;
    ChanceChoice choice;
    std::vector<ChanceMove> moves;
};
// The tables' practical choice on `board` (played from the game's start), whose answer is `answer`: the candidates
// that keep its result, the replies after each from `oracle`, weighed by `shares` when given. Instant with the
// disk's tables. None when the position has no move.
[[nodiscard]] std::optional<ChancePick> tablesChance(const chess::Board& board, std::span<const uint64_t> history,
                                                     const lichess::Tablebase& answer, const TablesOracle& oracle,
                                                     const RepliesShares& shares = {}, bool always = false);

// The keys of the positions of a game, from its start through each move: what chanceCandidates() takes as history.
[[nodiscard]] std::vector<uint64_t> positionKeys(chess::Board start, std::span<const chess::Move> moves);

}  // namespace fcg
