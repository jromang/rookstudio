#pragma once

// The analyses kept on the machine (#200): every engine search deep enough, the Board's and the analysis projects',
// and the moves of the projects' trees, in one graph of positions, so that a position analysed once is never analysed
// again and is known by any move order that reaches it.
//
// A folder of the profile holds them in an SQLite database (WAL journal): each change is a transaction, synced to the
// disk before it returns, that a crash or a power loss never leaves half done. The whole graph is also kept in memory,
// read at opening, for the minimax and the lookups of the window. The folder is kept to one program at a time.

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

namespace fcg::study {

// A position's key in the store: its Polyglot key, the en passant square counted only when a pawn can take there
// (chess::Board keeps it after any double step, or only when the capture is legal, by how the board was set up).
[[nodiscard]] uint64_t analysisKey(const chess::Board& board);

// An engine's search of a position, from the side to move's point of view.
struct EngineSearch {
    uint16_t engine = 0;  // its engine's index among the store's names
    uint16_t depth = 0, seldepth = 0;
    int32_t cp   = 0;               // centipawns, when mate is 0
    int16_t mate = 0;               // moves to mate: > 0 the side to move mates, < 0 it is mated
    std::array<uint16_t, 3> wdl{};  // win, draw, loss in permille; all 0 when the engine gave none
    uint32_t millis = 0;
    uint64_t nodes  = 0;
    int64_t at      = 0;       // when it ended, seconds since the epoch
    std::vector<uint16_t> pv;  // its line as chess::Move codes, the best move first; at most PV_KEPT moves
    bool operator==(const EngineSearch&) const = default;
};
inline constexpr std::size_t PV_KEPT = 24;

// Where a move of the graph comes from.
// Where a move of the graph comes from; Humans: Lichess's explorer, the moves people play (kept as numbers on the
// disk: new origins go at the end).
enum class EdgeOrigin : uint8_t { Best, Alternative, User, Database, Repertoire, Thematic, Line, Humans };
// What the user asked of a move: analysed alone in its position, or no longer analysed.
enum class EdgeMark : uint8_t { None, Follow, Exclude };
// A position the user marked, with a note.
enum class PositionMark : uint8_t { None, Critical, Interesting, Good, Dubious };

struct AnalysisEdge {
    uint16_t move     = 0;  // chess::Move code
    uint64_t child    = 0;  // the key of the position it leads to
    EdgeOrigin origin = EdgeOrigin::Best;
    EdgeMark mark     = EdgeMark::None;
    std::optional<EngineSearch> search;  // the position searched with this move alone or as the best of those left
    bool operator==(const AnalysisEdge&) const = default;
};

struct AnalysisNode {
    chess::PackedBoard board{};
    std::vector<EngineSearch> searches;  // the deepest of each engine
    std::vector<AnalysisEdge> edges;
    PositionMark mark = PositionMark::None;
    std::string note;

    // Its deepest search, the most recent of equal depth; nullptr when none.
    [[nodiscard]] const EngineSearch* best() const;
    [[nodiscard]] const EngineSearch* of(uint16_t engine) const;
    [[nodiscard]] const AnalysisEdge* edge(uint16_t move) const;
};

// What people played in a position, from Lichess's explorer, kept so that a position is asked once.
struct HumanMoves {
    int64_t at     = 0;                                // when Lichess answered, seconds since the epoch
    uint64_t games = 0;                                // the position's games
    std::vector<std::pair<uint16_t, uint64_t>> moves;  // each move (chess::Move code) with its games
    bool operator==(const HumanMoves&) const = default;
};

class AnalysisStore {
   public:
    // Opens the store of `dir`, making it when it is not there, and reads it into memory. Throws std::runtime_error
    // with the reason: another program holds it, a database that cannot be read or written.
    explicit AnalysisStore(const std::filesystem::path& dir);
    ~AnalysisStore();
    AnalysisStore(const AnalysisStore&)            = delete;
    AnalysisStore& operator=(const AnalysisStore&) = delete;

    // An engine's index, its name recorded the first time; 0 is no engine (a failed write).
    uint16_t engineId(std::string_view name);
    [[nodiscard]] std::string engineName(uint16_t id) const;
    // The same, under lock() (the lock is not taken again).
    [[nodiscard]] std::string engineNameLocked(uint16_t id) const;

    // Each written in a transaction, then applied in memory; false when it could not be written (the reason in
    // error()). A search replaces its engine's only when it is deeper, or as deep and more recent.
    bool addSearch(const chess::Board& board, const EngineSearch& search);
    // The move must be legal in `board`; one already there keeps its origin and its mark, and takes the search when
    // it is deeper.
    bool addEdge(const chess::Board& board, chess::Move move, EdgeOrigin origin, const EngineSearch* search = nullptr);
    // On a move already there; false when it is not.
    bool markEdge(const chess::Board& board, chess::Move move, EdgeMark mark);
    bool markPosition(const chess::Board& board, PositionMark mark, std::string note);
    // What Lichess's explorer answered for a position, kept whether the graph has the position or not; replaces the
    // answer kept before.
    bool keepHumans(const chess::Board& board, const HumanMoves& humans);
    [[nodiscard]] std::optional<HumanMoves> humans(uint64_t key) const;
    [[nodiscard]] std::size_t humansKept() const;

    // Reading: under lock(), find() gives a position's node or nullptr; the pointer lasts as long as the lock does
    // and no change is made.
    [[nodiscard]] std::unique_lock<std::mutex> lock() const { return std::unique_lock(mutex_); }
    [[nodiscard]] const AnalysisNode* find(uint64_t key) const;
    [[nodiscard]] std::size_t size() const;
    // A copy of a position's node, the lock taken and let go.
    [[nodiscard]] std::optional<AnalysisNode> node(const chess::Board& board) const;
    // A call for every node, under the lock: what the window lists (the marked positions…).
    template <class F>
    void forEach(F&& f) const;

    // The database's size on the disk (its file and journal), in bytes.
    [[nodiscard]] uint64_t diskBytes() const;
    [[nodiscard]] std::string error() const;

   private:
    class Impl;
    std::unique_ptr<Impl> impl_;
    mutable std::mutex mutex_;
    void forEachLocked(const std::function<void(uint64_t, const AnalysisNode&)>& f) const;
};

template <class F>
void AnalysisStore::forEach(F&& f) const {
    auto held = lock();
    forEachLocked(f);
}

// The board of a node.
[[nodiscard]] chess::Board boardOf(const AnalysisNode& node);

// A search's expected score for the side to move, from 0 (lost) to 1 (won): its WDL when the engine gave one, else
// its centipawns through the curve Lichess shows win chances with; a mate is 1 or 0.
[[nodiscard]] double expectedScore(const EngineSearch& search);
// Centipawns to the expected score, and back (the curve's inverse, clamped to ±2000).
[[nodiscard]] double scoreOfCp(double cp);
[[nodiscard]] int cpOfScore(double score);

}  // namespace fcg::study
