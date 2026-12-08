#pragma once

// Novelties looked for along a line (#179, mockup M23, board 6): one more kind of analysis project. At each position
// of a line, or of a repertoire's branch, where the chosen side moves, an engine searches the position's best moves
// (MultiPV 6, to depth 24 or a night's share of time); a candidate is a good move, within 0.30 of the best, that the
// user's databases, and Lichess's explorer when it is chosen, have rarely or never seen (5 games at most). Other
// programs call such a move a theoretical novelty (TN).
//
// Here the rules, without an engine, a thread or a window: the positions of a line and of a branch, the candidates of a
// position's search, the games of a move in each source, when a search waits for a game of the user's (fair play), and
// a night's share of time.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <chess.hpp>

#include "analysis_store.hpp"
#include "repertoire_tree.hpp"

namespace fcg::study {

inline constexpr int NOVELTY_WINDOW_CP      = 30;  // a good move: so many centipawns below the best at most
inline constexpr uint64_t NOVELTY_RARE      = 5;   // a rare move: played in so many games at most
inline constexpr int NOVELTY_DEPTH          = 24;  // the depth of a position's search
inline constexpr int NOVELTY_MULTIPV        = 6;   // the moves searched in a position, the best first
inline constexpr int NOVELTY_FROM_MOVE      = 4;   // the side's first move looked at, unless the line is shorter
inline constexpr int NOVELTY_DEEPER         = 6;   // a candidate deepened: so many plies more than its search
inline constexpr int64_t NIGHT_SECONDS      = 8 * 3600;
inline constexpr int NIGHT_LEAST            = 60;    // a position's share of the night: at least a minute
inline constexpr int NIGHT_MOST             = 1800;  // and half an hour at most
inline constexpr std::size_t EXPLORER_MOVES = 12;    // the moves Lichess's explorer is asked for (the projects' query)

// A position looked at: the moves from the line's start to it, its board.
struct NoveltySpot {
    std::vector<chess::Move> path;
    chess::Board board;
};

// The side's positions along `line`, played from `start`, from the side's move `from_move` on: each position before
// one of the line's moves, and its end, where the side is to move.
[[nodiscard]] std::vector<NoveltySpot> lineSpots(const chess::Board& start, std::span<const chess::Move> line,
                                                 chess::Color side, int from_move);
// The move a search starts from unless the user says otherwise: NOVELTY_FROM_MOVE when the line has a position of the
// side there or later, else the side's last position along it (one position at least); 1 when it has none.
[[nodiscard]] int defaultFromMove(const chess::Board& start, std::span<const chess::Move> line, chess::Color side);

// The positions of the side in the branch of a repertoire's row from its move `from` (branchPositions()), from the
// side's move `from_move` on, in the branch's order. The rows are of a repertoire from the standard start.
[[nodiscard]] std::vector<NoveltySpot> branchSpots(const std::vector<RepertoireRow>& rows, std::size_t row,
                                                   std::size_t from, int from_move);

// How many of its last moves each position's title shows ("After 7.cxd4", "After 6.Bd3 cxd4 7.cxd4"), its path from the
// start given: one, unless another position's title would be the same (its last move, at the same ply); then, for all
// of those, as many as it takes for their titles to differ, back to the side's move before at least, the whole path at
// most.
[[nodiscard]] std::vector<std::size_t> titlePlies(std::span<const std::vector<chess::Move>> paths);

// A move of a position's search, from its mover's point of view.
struct SearchedMove {
    chess::Move move;
    int cp    = 0;
    int mate  = 0;  // > 0 the mover mates, < 0 it is mated
    int depth = 0;
};
// A search's value as one number, a mate beyond any centipawns (a later mate worse for the side that mates).
[[nodiscard]] int64_t comparable(int cp, int mate);

// What the sources tell of a position's moves.
struct NoveltySources {
    uint64_t games = 0;                                // the databases' games through the position
    std::vector<std::pair<uint16_t, uint64_t>> moves;  // each move played there (chess::Move code), its games
    std::optional<HumanMoves> lichess;                 // Lichess's explorer's answer, when it was asked and answered
};

// A move's games in Lichess's explorer's answer: those it lists; a move it does not list has none, or, when the list
// is full (EXPLORER_MOVES), as many as its least move at most (`at_most`).
[[nodiscard]] uint64_t explorerGames(const HumanMoves& answer, uint16_t move, bool& at_most);

struct NoveltyRules {
    int window_cp = NOVELTY_WINDOW_CP;
    uint64_t rare = NOVELTY_RARE;
};

// A rare move of a position's search, near enough to the best to be listed.
struct NoveltyCandidate {
    SearchedMove searched;
    int gap_cp     = 0;               // below the position's best, from the mover's side
    bool best      = false;           // the engine's first move
    uint64_t games = 0;               // in the databases
    std::optional<uint64_t> lichess;  // in Lichess's explorer, when asked
    bool lichess_at_most = false;     // `lichess` is the most it can be
    bool in_window       = false;     // a candidate; else kept for reference (within twice the window)
    [[nodiscard]] uint64_t total() const { return games + lichess.value_or(0); }
};

// The rare moves of a position's search (`searched`, the best first), within twice the window of the best: those
// within the window are the candidates. A move is rare when the databases' games and Lichess's (when asked) together
// are `rare` at most.
[[nodiscard]] std::vector<NoveltyCandidate> noveltyCandidates(std::span<const SearchedMove> searched,
                                                              const NoveltySources& sources, const NoveltyRules& rules);

// The games' move of a position: the databases' most played, else Lichess's; none when no game reaches it.
struct GamesMove {
    uint16_t move  = 0;
    uint64_t games = 0;
    bool lichess   = false;  // Lichess's, the databases having no game there
};
[[nodiscard]] std::optional<GamesMove> gamesMove(const NoveltySources& sources);

// Whether a search waits for the user's games (fair play, R17): every search during a live game; a search one of whose
// positions is that of a game in progress (`in_progress`, sorted keys) until it ends.
enum class NoveltyHold : uint8_t { None, LiveGame, GameInProgress };
[[nodiscard]] NoveltyHold noveltyHold(bool live_game, std::span<const uint64_t> in_progress,
                                      std::span<const uint64_t> positions);
// Whether Lichess's explorer is asked: the source chosen, the account linked, and no live game.
[[nodiscard]] bool asksExplorer(bool chosen, bool linked, bool live_game);

// A position's share of a night, for `positions` positions: between NIGHT_LEAST and NIGHT_MOST seconds.
[[nodiscard]] int nightSeconds(std::size_t positions);

}  // namespace fcg::study
