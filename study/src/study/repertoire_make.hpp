#pragma once

// A new repertoire made for the user (#177, mockup M23, board 3): proposed from the databases' games for a side and a
// style, or read from the user's own games; and what a repertoire's size is (a starter repertoire's card).
//
// Proposed: at each position where the side moves, one move of its own, chosen by the style among the moves the
// databases played often enough; at each position where the opponent moves, the replies played in a share of the games
// at least (5 %), each answered. After a reply where no move of the side is played often enough to be chosen, the most
// played ends the line, when it has the few games the Openings page's coverage asks of a gap (10): so the lines end on
// the side's moves, and the coverage at the end of the lines is high, while its "move 10" shows what lies beyond. A
// reply after which no move has even those is a gap: the line ends on it, and the coverage shows it as a missing move.
// A position met again by another order is not followed twice: the repertoire's positions are found by their keys
// (repertoire.hpp).
//
// Read from the user's games: what they played at each position, their most played move, and a second one played
// often kept as a variation; the opponents' moves met often enough followed. Nothing is invented: a position their
// games do not reach often enough is not in it.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

#include "background.hpp"
#include "game.hpp"
#include "repertoire.hpp"
#include "store.hpp"
#include "tree.hpp"

namespace fcg::study {

// ---------------------------------------------------------------------------------------------------------------------
// Proposed from the databases

// How the side's move is chosen at one of its positions, among its candidates: the moves played in
// ProposalOptions::least_games games at least, whose results are known. A move's score is the side's (a win 1, a draw
// 1/2), its decisive share that of its games one side won.
enum class RepertoireStyle {
    // Of the half of the candidates whose games are the least decisive (rounded up: one of one, of two, two of
    // three), the best-scoring.
    Solid,
    // Of the half whose games are the most decisive, the best-scoring.
    Sharp,
    // The most played, unless it scores main_margin or more under the best-scoring candidate: then the next most
    // played that does not.
    Main,
    // Of the candidates played in side_least to side_most of the position's games, the best-scoring; without one,
    // as Main.
    Side,
};

struct ProposalOptions {
    chess::Color side     = chess::Color::WHITE;
    RepertoireStyle style = RepertoireStyle::Main;
    int last_move         = 8;     // the side's moves up to this move number
    uint64_t least_games  = 200;   // a candidate is played in this many games at least
    double reply_share    = 0.05;  // the opponent's moves answered: played in this share of the position's games
    double main_margin    = 0.04;  // Main
    double side_least = 0.02, side_most = 0.20;  // Side
    std::size_t most_positions = 4000;           // the positions asked at most: the walk stops there
    // Where no move of the side has least_games: its most played whose results are known, when it has this many games
    // (CoverageOptions::least_games: what the coverage calls a gap, the proposal calls one too), the line ending on it
    // (ProposalWhy::Thin); else a gap.
    uint64_t thin_games = 10;
    // The moves it starts with, from the start (SAN), up to the first that is not legal: the side's are its own, chosen
    // by the user (ProposalWhy::Given), and the opponent's the only replies answered there ("against 1.e4").
    std::vector<std::string> from;
};

// A move the side could play at a position: one of its candidates.
struct ProposalCandidate {
    std::string san;
    uint64_t games  = 0;
    double share    = 0;  // of the games that went on from the position
    double score    = 0;  // the side's, 0 to 1; -1 without results (a move given)
    double decisive = 0;  // the share of its games one side won, 0 to 1
};

enum class ProposalWhy {
    Rule,      // the style's rule chose it among several candidates
    Only,      // the only candidate
    Fallback,  // Side: no candidate in side_least to side_most of the games, the rule of Main
    Thin,      // no candidate: the most played, in thin_games games at least, the line ending on it
    Gap,       // no candidate, nor a move of thin_games games: the line ends on the opponent's move
    Joined,    // the position is the one another line reached first: its move there, not repeated
    Given,     // one of ProposalOptions::from, whatever its games (a candidate added with its numbers if it is none)
};

// A position where the side moves, as the preview lists it: the opponent's move that led there, and the side's.
struct ProposalRow {
    std::vector<std::string> line;  // from the start to the side's move (a gap's, a joined one's: to the position)
    std::size_t shown = 0;          // the row shows the line from this move on: the opponent's before the side's
    int depth         = 0;          // the side's moves before it
    ProposalWhy why   = ProposalWhy::Rule;
    std::vector<ProposalCandidate> candidates;  // the most played first; none for a gap, the move alone for Thin
    std::size_t chosen = 0;                     // the move, among them
    uint64_t games     = 0;                     // the games that went on from the position
    // Joined: the line by which the position was reached first. Otherwise, when the position after the side's move
    // was reached first by another line: that line (the repertoire goes on there).
    std::vector<std::string> joins;
};

struct Proposal {
    GameTree lines;                 // the repertoire: [Event "Repertoire"], [RepertoireSide]
    std::vector<ProposalRow> rows;  // in the order of the lines, the replies most played first
    std::size_t positions = 0;      // the repertoire's (Repertoire::size())
    std::size_t gaps      = 0;
    std::size_t thin      = 0;      // the lines ending on a move of fewer than least_games games (ProposalWhy::Thin)
    uint64_t games        = 0;      // the games from the start
    bool cut              = false;  // most_positions reached
    bool cancelled        = false;
    std::size_t given     = 0;  // the moves of ProposalOptions::from played: those before the first illegal one
};

// The repertoire the games of `moves` propose. `asked`, when given, counts the positions asked as they are.
[[nodiscard]] Proposal proposeRepertoire(const MovesAt& moves, const ProposalOptions& options,
                                         const std::atomic<bool>& cancel, std::atomic<uint64_t>* asked = nullptr);

// A move another source gives (a Lichess explorer's), as chess.hpp plays it, with its games' results.
struct ExtraMove {
    chess::Move move;
    uint64_t white = 0, draws = 0, black = 0;
};
// The moves another source gives at a position (its FEN): none when it has nothing to tell.
using ExtraMovesAt = std::function<std::optional<std::vector<ExtraMove>>(const std::string& fen)>;
// The moves of `moves` with those of `extra` added, move by move: a move only `extra` gives is added too.
[[nodiscard]] MovesAt withExtraMoves(MovesAt moves, ExtraMovesAt extra);

// ---------------------------------------------------------------------------------------------------------------------
// Read from the user's games

struct OwnOptions {
    chess::Color side    = chess::Color::WHITE;
    int last_move        = 10;    // the user's moves up to this move number
    uint64_t least_games = 3;     // a position is read where this many of the games went on from it
    double reply_share   = 0.05;  // an opponent's move followed: met in this share of the games there
    double settled       = 0.75;  // the user's move is settled where it has this share of their games
    double kept          = 0.25;  // their second move kept as a variation: played in this share of their games
    double listed        = 0.10;  // the moves a row lists: played in this share of their games there
};

struct OwnMove {
    std::string san;
    uint64_t games = 0;
};

// A position where the user moves: the opponent's move that led there, and what the user played.
struct OwnRow {
    std::vector<std::string> line;   // from the start to the position
    std::size_t shown = 0;           // the row shows the line from this move on (the opponent's), then the user's moves
    int depth         = 0;           // the user's moves before it
    uint64_t games    = 0;           // the user's games that went on from it
    double score      = -1;          // the user's in the games through it, 0 to 1; -1 without results
    std::vector<OwnMove> moves;      // those listed, the most played first
    std::size_t kept = 0;            // the first `kept` are in the repertoire
    bool settled     = true;         // one move has `settled` of the games, or is alone
    std::vector<std::string> joins;  // the position was reached first by this line: not followed twice
};

struct OwnRepertoire {
    GameTree lines;
    std::vector<OwnRow> rows;
    uint64_t games        = 0;  // the user's games with the side, read
    std::size_t positions = 0;
    std::size_t unsettled = 0;  // the rows not settled
    // The user's most played first move (with Black, whatever White's), and its share of their games.
    std::string first;
    double first_share = 0;
    bool cancelled     = false;
};

// The user's games with `side` in the databases (`user` tells their names: Settings › Your names), the games where
// both players are theirs left out, replayed from the standard start. `progress` counts the games looked at.
[[nodiscard]] OwnRepertoire readOwnRepertoire(const std::vector<std::shared_ptr<const Snapshot>>& bases,
                                              const std::function<bool(std::string_view)>& user,
                                              const OwnOptions& options, const std::atomic<bool>& cancel,
                                              JobProgress* progress = nullptr);

// The user's games in a database: those they had White, and Black.
struct OwnGames {
    uint64_t white = 0, black = 0;
};
[[nodiscard]] OwnGames countOwnGames(const Snapshot& snapshot, const std::function<bool(std::string_view)>& user,
                                     const std::atomic<bool>& cancel);

// ---------------------------------------------------------------------------------------------------------------------
// Its size

// The last move number of the side's moves in the repertoire's lines (0 for none): how deep it is prepared.
[[nodiscard]] int lastMove(const Repertoire& repertoire);

// The repertoire's lines as one game's tree, the side's moves at each position, the opponent's in their order: what
// proposeRepertoire() and readOwnRepertoire() write.
struct MoveNode {
    chess::Move move;
    std::vector<MoveNode> next;
};
[[nodiscard]] GameTree linesOf(const std::vector<MoveNode>& first, chess::Color side);

}  // namespace fcg::study
