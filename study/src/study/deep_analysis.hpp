#pragma once

// What an analysis project (#200) knows of its positions and what it asks of its engines next, from the graph of the
// analysis store: the minimax of every position reached from the project's roots, and the tasks that would tell the
// most, cheapest first. Pure: no engine, no thread; the store is read under its lock by the caller.
//
// A position's value is the expected score of its side to move (from its engines' WDL, else their centipawns): the
// best of its moves' values, a move worth its child's value turned around when the child was analysed, else the
// search that found it; a position with no move yet is worth its own search. A move back to a position of the line
// that leads to it is a draw by repetition. The rules' and the tablebases' results are searches of engine 0, exact.
//
// The tasks: the positions the analysis has not reached on the lines that matter, and a new alternative in the
// positions where the moves known are close. A line matters while its cost, what its moves give away against the best
// of each position (more for the preferred side, which needs only its best move), stays under the project's width.

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <chess.hpp>

#include "analysis_store.hpp"

namespace fcg::study {

// The exact results' engine: the rules (a mate, a stalemate, a draw by material) and the tablebases.
inline constexpr uint16_t EXACT_ENGINE = 0;
inline constexpr uint16_t EXACT_DEPTH  = 255;

enum class PreferredSide : uint8_t { None, White, Black };

// The shape of a project's tree.
struct TreeShape {
    double width            = 0.06;  // the cost a line may reach, in expected score (0.06 ≈ 65 centipawns given away)
    int alternatives_white  = 6;     // moves analysed at most in a position, by its side to move
    int alternatives_black  = 6;
    PreferredSide preferred = PreferredSide::None;
    std::vector<std::string> thematic;  // SAN or UCI moves always tried where they are legal
    int lower_cp          = -150;       // White's view: a position outside these bounds is won or lost, not dug further
    int upper_cp          = 150;
    int max_plies         = 40;  // from the root
    int line_plies        = 2;   // a search's line added to the graph, that far beyond its first move
    int false_alarm_plies = 6;   // an alternative better than the best known: its line added that far (0: off)
};

// What the minimax gives a position.
struct NodeValue {
    bool known         = false;  // a search or a move with a value; else the rest says nothing
    double score       = 0.5;    // expected score of the side to move
    int cp             = 0;      // the same, in centipawns
    int mate           = 0;  // > 0 the side to move mates in so many moves, < 0 it is mated; 0 with `mated`: mated now
    bool mated         = false;
    bool exact         = false;  // the rules or the tablebases, the whole line
    uint16_t depth     = 0;      // the engine's depth at the end of its best line
    uint64_t positions = 0;      // positions in its branch (one reached two ways counted twice)
    uint16_t best_move = 0;      // the move of its value, 0 when none
};

using GraphValues = std::unordered_map<uint64_t, NodeValue>;

// The minimax of every position reached from `roots` (keys), the store locked by the caller.
[[nodiscard]] GraphValues minimax(const AnalysisStore& store, const std::vector<uint64_t>& roots);

// A move's value from its position's side to move, or none when it has none yet.
[[nodiscard]] std::optional<double> moveValue(const AnalysisNode& node, const AnalysisEdge& edge,
                                              const GraphValues& values);

// The best line from a position, following the best moves the graph knows, at most `plies` long.
[[nodiscard]] std::vector<chess::Move> bestLine(const AnalysisStore& store, const GraphValues& values,
                                                const chess::Board& from, int plies);

enum class TaskKind : uint8_t {
    Analyse,      // the position searched whole
    Alternative,  // the position searched without the moves the graph has (UCI searchmoves of the others)
};

struct TaskWish {
    TaskKind kind = TaskKind::Analyse;
    uint64_t key  = 0;
    chess::Board board;
    std::vector<chess::Move> path;  // from its root
    std::size_t root = 0;           // index of its root
    double cost      = 0;
    std::vector<uint16_t> exclude;       // Alternative: the moves left out
    uint16_t engine = 0;                 // a given engine (a second opinion), 0 for any
    EdgeOrigin via  = EdgeOrigin::Line;  // the origin of the path's last move when the graph does not have it
};

// The key under which a position's alternative search is pending (its own key is its whole search's).
[[nodiscard]] inline uint64_t alternativeKey(uint64_t key) { return key ^ 0x9e3779b97f4a7c15ULL; }
// The exact results the rules and the tablebases give, as searches of EXACT_ENGINE.
inline constexpr int32_t MATED_CP      = -32000;  // the side to move is mated
inline constexpr int32_t TABLES_WIN_CP = 20000;

struct WishOptions {
    TreeShape shape;
    std::size_t limit = 64;  // tasks at most
    // The positions already in the queue or being searched (an alternative under alternativeKey()): not wished again.
    const std::unordered_set<uint64_t>* pending = nullptr;
    // A provisional value of a position the analysis has not reached (Lichess's evaluations kept offline): where to
    // dig first, never a value of the graph. The expected score of its side to move, or none.
    std::function<std::optional<double>(const chess::Board&)> provisional;
    // The project's engines: a position of the best lines searched by one of them is asked of the others.
    std::vector<uint16_t> engines;
};

// The tasks that would tell the most, cheapest first, the store locked by the caller.
[[nodiscard]] std::vector<TaskWish> wishes(const AnalysisStore& store, const std::vector<chess::Board>& roots,
                                           const GraphValues& values, const WishOptions& options);

// The exact result of a position the rules end (a mate, a stalemate, a draw by material), as a search of
// EXACT_ENGINE, or none.
[[nodiscard]] std::optional<EngineSearch> rulesResult(const chess::Board& board);

// A thematic move ("Nd5", "g2g4") in `board`, or none when it is not legal there.
[[nodiscard]] std::optional<chess::Move> parseThematic(const chess::Board& board, const std::string& text);

}  // namespace fcg::study
