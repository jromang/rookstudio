#pragma once

// A game typed from a paper score sheet (#166, mockup M24, board 1). A move that cannot be played where it was typed
// waits as written (PendingMove, game.hpp), with the moves typed after it, after the last move its line plays; the
// moves most likely meant are offered for it (a letter or a square misread, the capture sign, another piece of the same
// kind, two moves swapped, a pair of moves forgotten), ranked by how far the moves waiting then play. The times typed
// after a move ("Bd3 1:12" the time left, "+3:40" the time spent) go to its [%clk] and [%emt]. Without ImGui: the
// Board page types and repairs with it, and inserting a variation's moves into a game (#183) replays the rest so.

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>

#include "game.hpp"

namespace fcg::study {

// --- Moves as written ---

// The legal move a SAN written on a sheet names in `board`: its symbols (! ?) and check signs (+ #) aside, castling
// with O or 0. A capture sign must be written for a capture, and only for one. None when it names no legal move, or
// more than one.
[[nodiscard]] std::optional<chess::Move> sheetMove(const chess::Board& board, std::string_view san);

// What a SAN says, read without a board: the piece, the hints of where it comes from, the capture sign, the square,
// the promotion; or castling. `ok` false when it is no move's shape.
struct SanParts {
    bool ok           = false;
    bool castle_short = false, castle_long = false;
    chess::PieceType piece     = chess::PieceType::PAWN;
    int from_file              = -1;  // 0 a to 7 h, -1 not written
    int from_rank              = -1;  // 0 the first rank, -1 not written
    bool capture               = false;
    int to                     = -1;  // 0 a1 to 63 h8
    chess::PieceType promotion = chess::PieceType::NONE;
};
[[nodiscard]] SanParts sanParts(std::string_view san);

// Why a move written cannot be played in `board`, as the repair panel's first line says it ("14.Nd3 cannot be played:
// no knight goes to d3").
enum class SheetFault : uint8_t {
    None,           // it can be played
    NotAMove,       // it has no move's shape ("Nd9", "xyz")
    NoPiece,        // the side has no piece of the kind
    NoneReaches,    // no piece of the kind (from the file or rank written) goes to the square
    OwnPiece,       // one of the side's own pieces stands on the square
    NothingToTake,  // a capture sign, and nothing to take on the square
    TakesUnsaid,    // the square holds a piece of the other side, and no capture sign
    Pinned,         // the only piece that goes there is pinned to its king
    InCheck,        // the side is in check, and the move does not answer it
    Ambiguous,      // several pieces of the kind go there: the SAN must say which
    Promotion,      // a pawn reaches the last rank without saying what it becomes
    Castling,       // castling is not possible here
};
struct SheetFaultInfo {
    SheetFault fault       = SheetFault::None;
    chess::PieceType piece = chess::PieceType::PAWN;
    int square             = -1;  // the square written
    std::vector<int> pieces;      // Pinned: the piece's square; Ambiguous: the squares of those that go there
    std::vector<int> checkers;    // InCheck: the squares of the pieces that give check
};
[[nodiscard]] SheetFaultInfo sheetFault(const chess::Board& board, std::string_view san);

// --- Times typed ---

// How a clock time of two parts reads: "1:12" is 1 h 12 min, or 1 min 12 s. A time of three parts ("1:12:30") always
// reads as hours, minutes and seconds.
enum class ClockReading : uint8_t { HoursMinutes, MinutesSeconds };
// The reading of a game's clock times: hours and minutes when its TimeControl's base is an hour or more, or when it has
// none that says; minutes and seconds under an hour.
[[nodiscard]] ClockReading clockReading(std::string_view time_control);
// A time typed: "1:12", "0:45", "1:12:30", "45" (minutes, or seconds, as the reading says); its milliseconds, none when
// it is not a time (a part out of its range, "1:72", or anything else).
[[nodiscard]] std::optional<int64_t> typedTime(std::string_view text, ClockReading reading);
// A time spent ("+3:40"): minutes and seconds, or hours, minutes and seconds; the '+' taken off before.
[[nodiscard]] std::optional<int64_t> typedSpent(std::string_view text);
// A time written for the PGN and for the moves waiting: "1:12:00" (h:mm:ss, the fraction kept when it has one).
[[nodiscard]] std::string sheetTime(int64_t ms);

// What the move field holds: a move and the times typed after it ("Bd3 1:12 +3:40").
struct TypedEntry {
    std::string move;                 // the move as typed, its times taken out (empty: only times, or nothing)
    std::optional<int64_t> clock_ms;  // "1:12": the time left after it
    std::optional<int64_t> emt_ms;    // "+3:40": the time it took
    std::string bad_time;             // a word after the move that is no time ("1:72"), said in the field
};
[[nodiscard]] TypedEntry readTypedEntry(std::string_view text, ClockReading reading);
// A result typed as a sheet ends: "1-0", "0-1", "1/2", "½", "1/2-1/2", "½-½", "=", "*": as the Result tag writes it.
[[nodiscard]] std::optional<std::string> typedResult(std::string_view text);

// --- The moves waiting ---

// Moves written one after the other, with their numbers and times: "14.Nd3 1:12 Nfg4 +0:30 15.h3 …". A number
// ("14.", "14...", "14…") is passed over, a time after a move is that move's (its reading as `reading` says; "h:mm:ss"
// and "+…" as written), a result ends the moves (into `result` when asked).
[[nodiscard]] std::vector<PendingMove> readSheetMoves(std::string_view text, ClockReading reading,
                                                      std::string* result = nullptr);
// The moves waiting as one text, numbered from the position they follow ("14.Nd3 1:12:00 Nfg4 15.h3"), their times
// in h:mm:ss: read back the same by readSheetMoves() whatever the reading.
[[nodiscard]] std::string sheetMovesText(const std::vector<PendingMove>& moves, const chess::Board& after);
// The command that keeps them in a PGN comment after the line's last move: [%rs pending "14.Nd3 Nfg4 15.h3"].
[[nodiscard]] std::string pendingCommand(const std::vector<PendingMove>& moves, const chess::Board& after);
// The same from the move number and the side to move after the line's last move (a variant's game: #215).
[[nodiscard]] std::string pendingCommand(const std::vector<PendingMove>& moves, int full_move, bool white_to_move);
// The moves of such a command; none for another command.
[[nodiscard]] std::optional<std::vector<PendingMove>> readPendingCommand(std::string_view command);
// The moves of a game's main line after its first `played` ones, as written in its PGN text (the first game of
// `pgn`): what follows the move a pasted sheet stopped at (#166). Comments and variations passed over, the times of
// a move's [%clk] and [%emt] kept; the result that ends the moves into `result` when asked.
[[nodiscard]] std::vector<PendingMove> sheetRemainder(std::string_view pgn, std::size_t played,
                                                      std::string* result = nullptr);

// Moves written, replayed from `board` (the reusable piece of #166 and #183): those that play, in their order, each
// with its times, and the first that does not with those after it.
struct SheetReplay {
    std::vector<ReplayMove> played;    // their SAN as the board writes it
    std::vector<PendingMove> pending;  // from the first that cannot be played
};
[[nodiscard]] SheetReplay replaySheet(chess::Board board, const std::vector<PendingMove>& moves);
// The position after the last move of `line` (the game's -1, or a variation's): where its moves waiting follow.
[[nodiscard]] chess::Board lineEnd(const GameTree& tree, int line, bool chess960);
// Moves added after the end of `line`: those that play become its moves, the first that does not and those after it
// wait. When the line has moves waiting already, they all wait after them: once one waits, those after it wait too,
// until it is repaired. Returns the moves played.
int appendToLine(GameTree& tree, int line, bool chess960, const std::vector<PendingMove>& moves);
// The line's moves waiting replayed after its end: those that now play become moves. Returns the moves played.
int replayPending(GameTree& tree, int line, bool chess960);

// The moves of `line` from position `ply` on rewritten (#166: a pair inserted or removed in the middle of a game):
// `remove` of them taken away, `insert` played in their place, the rest of the line replayed by their SANs, their
// notes, times and evaluations kept; the first that no longer plays and those after it become the line's moves waiting
// (their times kept, their notes not), before those it had. The variations branching from the moves replayed follow
// them, their own moves replayed, cut where they no longer play; those branching from moves taken away or left waiting
// go. Returns the line's number after (a variation before it in the list may have gone) and the number of moves that
// wait now. `insert` must be legal from position `ply`.
std::pair<int, int> rewriteLine(GameTree& tree, int line, bool chess960, int ply, int remove,
                                const std::vector<chess::Move>& insert);

// A variation's moves inserted into the line it branches from (#183, mockup M24, board "Annotator", point 8), at the
// position where it leaves it: they come before that line's moves, which are replayed after them as rewriteLine()
// replays them (the first that no longer plays waits, with those after it). The variation goes, its moves now the
// line's, their notes with them (a comment before its first move joins the comment after the move before); the
// variations branching from its moves follow them, its moves waiting go. `line` none when `variation` is no variation.
struct Inserted {
    std::optional<int> line;  // the line the moves went into, as numbered after
    int moves   = 0;          // inserted
    int waiting = 0;          // the line's moves waiting now
};
Inserted insertVariation(GameTree& tree, int variation, bool chess960);

// --- The moves most likely meant ---

// What a candidate changes of the sheet, the order of the tie-break after the moves it lets play and the material
// (rankRepairs()): a letter or a square misread first, then a capture sign added, another piece of the same kind and
// two moves swapped, then a pair forgotten; a capture sign dropped last (the "x" written says a capture happened, which
// a pair before it explains).
enum class RepairKind : uint8_t {
    Letter,   // the piece's letter misread: B read N
    Square,   // one character of the square misread: d2 read d3
    Capture,  // the capture sign written where nothing is taken, or missing where something is
    Piece,    // another piece of the same kind: the knight from f3, not from b1
    Swap,     // the move swapped with the side's next one
    Pair,     // a move of each side forgotten before it
    // The move and the next one played already (#183): each takes a piece to a square where a piece of its kind and
    // side stands, and dropped, they let the rest play (a pair written twice, a variation's moves inserted before
    // the same moves). It plays no move: first among those that let the sheet play as far, as it changes none typed.
    Twice,
};

struct RepairCandidate {
    RepairKind kind = RepairKind::Letter;
    // The moves played in place of the first move waiting: one move; a swap's three (the side's next move, the reply,
    // then the first); a pair's two moves, then the first move waiting itself; none for a pair played twice.
    std::vector<chess::Move> moves;
    int consumed = 1;   // the moves waiting they stand for: 1, a swap's 3, a pair played twice's 2
    int plays    = 0;   // the moves waiting after the first that then play
    int stop     = -1;  // the index among the moves waiting of the first that does not (-1: all play)
    std::string reach;  // the move they stop at ("20.Qh5"), or the last one when all play ("37.c7"), numbered
    int material = 0;   // the side's material (pawn 1, knight and bishop 3, rook 5, queen 9) two plies after them, less
                        // before
    // A pair: the moves of the side to move that fit before the other side's (moves[1]), each letting as many moves
    // play; moves[0] is the first of them. In SAN order until another order is given (orderPairFirsts()).
    std::vector<chess::Move> firsts;
    bool only_reply = false;  // the other side's move is the only one that lets the moves waiting play as far
};

struct RepairSearch {
    std::vector<RepairCandidate> candidates;  // ranked (rankRepairs())
    SheetFaultInfo fault;                     // why the first move waiting cannot be played
    int pairs_tried = 0;                      // the pairs of moves tried, for the measures
    bool cancelled  = false;
};

// The candidates for the first of `pending`, waiting after `board`. Pairs are offered when they let the moves waiting
// play at least as far as the best of the others (a pair is two moves the sheet does not have), for the three moves of
// the other side at most that let them play furthest. When one candidate lets a move waiting play, those that let none
// are left out. `cancel`, when given, stops the search (its result then marked cancelled).
[[nodiscard]] RepairSearch findRepairs(const chess::Board& board, const std::vector<PendingMove>& pending,
                                       const std::atomic<bool>* cancel = nullptr);
// The ranking (written in the guide's notes too): more moves waiting played first; then, at an equal count, what the
// line costs right after the repair (the material two plies after it, more first: a candidate that gives a queen away
// comes after); then the kind (RepairKind's order, a capture sign dropped after a pair); then the SAN of the first
// move, for a stable order.
void rankRepairs(std::vector<RepairCandidate>& candidates, const chess::Board& board);
// A pair's moves of the side to move put in another order (the analysis engine's, the databases' games'): those of
// `order` first, in its order, the others after them as they were; moves[0] follows.
void orderPairFirsts(RepairCandidate& pair, const std::vector<chess::Move>& order);

// The candidate applied to `line`, whose moves waiting it repairs: its moves played after the line's end (a pair's
// first move `first`, one of `firsts`, when given), the moves waiting they stand for taken away with their times on
// the moves that take their place, the others replayed (a pair played twice: dropped, the others replayed). Returns
// the moves played.
int applyRepair(GameTree& tree, int line, bool chess960, const RepairCandidate& candidate,
                std::optional<chess::Move> first = std::nullopt);

// The numbered SAN of a move from `board`, as the panel names it: "14.Bd3", "21…Qh4".
[[nodiscard]] std::string numberedSan(const chess::Board& board, chess::Move move);
// The material of each side (pawn 1, knight and bishop 3, rook 5, queen 9): `side`'s less the other's.
[[nodiscard]] int materialBalance(const chess::Board& board, chess::Color side);

}  // namespace fcg::study
