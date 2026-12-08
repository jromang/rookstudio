#pragma once

// A repertoire and the games played (#178, mockup M23, board 5): a game put into a repertoire in one gesture, up to a
// move; where a game leaves the databases' theory, the move it stops at by default; how far games follow the
// repertoire's lines and where they leave them, grouped by line ("In your lines", the games arrived since the user's
// last visit); and the positions followed in live games.
//
// What a game does along the lines, at the last position of the lines it reached:
// - it ends there, or the line ends there after the side's move: it stayed in the lines to their end;
// - the opponent plays a move the repertoire has no answer to: a gap;
// - the line ends there on the opponent's move: the side's move is missing, a gap too;
// - the side's player plays another move than the repertoire's (another player's game): the opponent's move before
//   was prepared.
// A game counts as passing through the lines once it played one of the side's moves there.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <chess.hpp>

#include "background.hpp"
#include "repertoire.hpp"
#include "repertoire_tree.hpp"
#include "scan_board.hpp"
#include "store.hpp"

namespace fcg::study {

// ---------------------------------------------------------------------------------------------------------------------
// Where a game leaves theory

// A move played in fewer games than this in the databases' trees is out of their theory: the number of games the
// coverage asks of a gap.
inline constexpr uint64_t THEORY_GAMES = 10;

// The index of the first move of `game` (played from the standard start) that the trees play in fewer than `least`
// games: where the game leaves the databases' theory. A position the trees do not know counts as none. nullopt when
// each move is played that often.
[[nodiscard]] std::optional<std::size_t> theoryEnd(const MovesAt& moves, std::span<const chess::Move> game,
                                                   uint64_t least = THEORY_GAMES);

// ---------------------------------------------------------------------------------------------------------------------
// A game into the repertoire

struct AdditionMove {
    std::size_t ply = 0;  // its index in the game
    std::string san;
    bool own = false;  // the side's move: the user's; else a reply the repertoire prepares
};

// What putting the first moves of a game into a repertoire adds: the side's moves become the user's, the opponent's
// the replies it prepares. Where the repertoire has another move of the side's at a position, it stays: the game's
// move there and what follows are not taken.
struct Addition {
    std::size_t upto = 0;             // the game's moves looked at: its first ones
    std::vector<AdditionMove> moves;  // those the lines do not have yet, in the game's order
    std::size_t positions = 0;        // the positions the lines reach that they did not
    // Where the repertoire plays another move of the side's: the game's move (its index and SAN) and the repertoire's.
    struct Kept {
        std::size_t ply = 0;
        std::string game_move;
        std::vector<std::string> yours;
    };
    std::optional<Kept> kept;
    // The last move added is the opponent's, and the lines have no move of the side's after it: a gap.
    bool ends_on_reply = false;

    [[nodiscard]] bool empty() const noexcept { return moves.empty(); }
    [[nodiscard]] std::size_t own() const noexcept;  // the side's moves added
};

// The addition of the first `upto` moves of `game` (from the standard start) to the repertoire `repertoire`.
[[nodiscard]] Addition planAddition(const Repertoire& repertoire, std::span<const chess::Move> game, std::size_t upto);
// The moves of `plan` added to `lines` (addMove(), each where the lines reach its position, by any move order): the
// number added; one that is not legal stops it there.
std::size_t applyAddition(GameTree& lines, std::span<const chess::Move> game, const Addition& plan);

// ---------------------------------------------------------------------------------------------------------------------
// A game along the lines

enum class Leaves : uint8_t {
    Ended,    // the game ends in the lines (a live game: its moves so far)
    LineEnd,  // it goes on where a line ends after the side's move: in the lines to their end
    Gap,      // by an opponent's move the repertoire has no answer to
    Missing,  // where the line ends on the opponent's move: the side's move is missing there
    Other,    // by the side's move, another than the repertoire's
};

struct Passage {
    uint64_t at    = 0;   // the last position of the lines it reached
    int code       = -1;  // the game's move from there (ScanBoard's code), -1 when it ended there
    Leaves leaves  = Leaves::Ended;
    uint32_t plies = 0;  // its moves along the lines
    uint32_t own   = 0;  // of them, the side's: a game with none did not come into the lines

    [[nodiscard]] bool inLines() const noexcept { return own > 0; }
};

// A game from `board` along the repertoire's lines: `next` gives its move on the position it reached (its code, as the
// databases store moves), Cursor::END at its end. Nothing when `board` is not one of the repertoire's positions.
[[nodiscard]] Passage passage(const Repertoire& repertoire, ScanBoard board,
                              const std::function<int(const ScanBoard&)>& next);
// A game's moves from the standard start (a live game's).
[[nodiscard]] Passage passage(const Repertoire& repertoire, std::span<const chess::Move> moves);
// A database's game (one from another start, or of Chess960, never comes into the lines).
[[nodiscard]] Passage passage(const Repertoire& repertoire, const Snapshot& snapshot, GameId id);

// A game of a source (a database, by the caller's numbers) and its passage.
struct GameRef {
    uint32_t source = 0;
    GameId id       = 0;
};
struct GamePassage {
    GameRef game;
    Passage passage;
};

// How the games of a line leave it.
struct LineExit {
    Leaves leaves = Leaves::Ended;
    uint64_t at   = 0;   // the position they leave it from
    int code      = -1;  // a gap's move (ScanBoard's code at `at`); -1 for the others
    // The move it shows: a gap's move, played after `line`; else the opponent's move to `at`, the last of `line`
    // (Missing, Other); empty at a line's end.
    std::string san;
    // The moves from the start to `at`, where the games leave the line, along its row (the move order the row is read
    // in): the position the Board shows for it.
    std::vector<std::string> line;
    uint64_t games = 0;
};

// The games that leave the lines in one of its rows (repertoire_tree.hpp): the row where the last position of the
// lines they reached shows first.
struct LineGroup {
    std::size_t row = NO_ROW;
    std::vector<std::string> line;  // the row's moves from the start, its own last
    uint64_t games = 0;
    std::vector<LineExit> exits;  // the most played first
    std::vector<GameRef> games_of;
};

// The games that came into the lines, by the row they leave the lines in, in the rows' order; a game that never came
// into them is left out.
[[nodiscard]] std::vector<LineGroup> groupByLine(const Repertoire& repertoire, const std::vector<RepertoireRow>& rows,
                                                 std::span<const GamePassage> games);
// `more` added to `groups`: the games of a row together, their exits too.
void mergeGroups(std::vector<LineGroup>& groups, const std::vector<LineGroup>& more);

// A database whose games arrived since the last visit are measured: from its game `from` on.
struct LinesSource {
    std::shared_ptr<const Snapshot> snapshot;
    GameId from = 0;
};
struct LinesMeasure {
    std::vector<uint64_t> read;      // by source: its games read (those deleted left out)
    std::vector<uint64_t> in_lines;  // of them, those that came into the lines
    std::vector<std::vector<LineGroup>> by_source;
    std::vector<LineGroup> all;
    bool cancelled = false;
};
// The new games of `sources` along the lines; `progress` counts the games read.
[[nodiscard]] LinesMeasure measureLines(const Repertoire& repertoire, const std::vector<RepertoireRow>& rows,
                                        const std::vector<LinesSource>& sources, const std::atomic<bool>& cancel,
                                        JobProgress* progress = nullptr);

// ---------------------------------------------------------------------------------------------------------------------
// Positions followed in live games

// What a live game did that a followed position, or a repertoire followed whole, asks to be told.
struct WatchEvent {
    std::size_t ply = 0;  // the move's index in the game
    std::string san;
    // Reached a followed position (its key); else, for a repertoire followed, the game left its lines by the move
    // (`leaves` says how), after the key's position.
    bool left     = false;
    uint64_t key  = 0;
    Leaves leaves = Leaves::Ended;
};

// The games of followed rounds, watched as their moves come: once for each, the move that reaches a followed position,
// and the move that takes the game out of a followed repertoire's lines. What a game played before it was first seen
// is told nothing of: it was not live here.
class PositionWatch {
   public:
    // Positions by their keys (Polyglot's).
    explicit PositionWatch(std::unordered_set<uint64_t> keys) : keys_(std::move(keys)) {}
    // Every position of a repertoire's lines: a game tells when it leaves them.
    explicit PositionWatch(std::shared_ptr<const Repertoire> repertoire) : repertoire_(std::move(repertoire)) {}

    // The game `game` (its address) as it stands, its moves from the standard start: what it did since it was seen
    // last.
    [[nodiscard]] std::vector<WatchEvent> update(const std::string& game, std::span<const chess::Move> moves);
    [[nodiscard]] std::size_t games() const noexcept { return seen_.size(); }

   private:
    struct Seen {
        std::size_t plies = 0;
        std::unordered_set<uint64_t> reached;  // the followed positions it reached
        bool left = false;
    };
    std::unordered_set<uint64_t> keys_;
    std::shared_ptr<const Repertoire> repertoire_;
    std::unordered_map<std::string, Seen> seen_;
};

}  // namespace fcg::study
