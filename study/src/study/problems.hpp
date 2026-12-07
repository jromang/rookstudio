#pragma once

// Problems solved exhaustively (#203, mockup M22, board 5): every solution of a direct mate (#N: the side to move mates
// in N moves whatever the other does), of a helpmate (h#N: the side to move, Black in a problem, starts; both sides
// cooperate, and it is mated by the other's N-th move) and of a selfmate (s#N: the side to move forces the other to
// mate it in N moves). An engine finds a mate; a problem asks for all of them: every key (so the cooks), the threat,
// each defence and the mates that answer it (so the duals), and the tries a single defence refutes.

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

namespace fcg::study {

enum class ProblemKind : uint8_t { Direct, Help, Self };

struct Stipulation {
    ProblemKind kind = ProblemKind::Direct;
    int moves        = 2;
};
// "#2", "h#3", "s#4" (spaces and case aside); none for anything else, or more than 8 moves.
[[nodiscard]] std::optional<Stipulation> parseStipulation(std::string_view text);
[[nodiscard]] std::string stipulationText(const Stipulation& s);

// A direct mate's solution.
struct DirectMate {
    struct Defence {
        chess::Move move;
        std::vector<chess::Move>
            mates;  // the attacker's moves that keep the mate on (in one: the mates); several: a dual
    };
    struct Key {
        chess::Move move;
        bool quiet = false;                // neither a capture nor a check
        std::vector<chess::Move> threats;  // what it threatens, were the defender to pass; none: a zugzwang key
        std::vector<Defence> defences;     // each defence and the moves that answer it
    };
    std::vector<Key> keys;  // several: the problem is cooked
    struct Try {
        chess::Move move;
        std::vector<chess::Move> refutations;  // the defences that refute it, one or two
    };
    std::vector<Try> tries;  // the first moves only one or two defences refute, the fewest first
};

// A helpmate's or a selfmate's solutions: a helpmate's each its whole line of moves; a selfmate's each its key.
struct LineSolutions {
    uint64_t count = 0;                          // how many
    std::vector<std::vector<chess::Move>> some;  // the first ones, at most `keep`
};

struct SolveProgress {
    std::atomic<uint64_t> nodes{0};
    std::atomic<bool> cancel{false};
};

// The direct mate in `moves` moves of the side to move. Tries are looked for up to `tries_up_to` moves (their cost
// grows fastest). Cancelled: what was found so far.
[[nodiscard]] DirectMate solveDirect(chess::Board board, int moves, SolveProgress& progress, int tries_up_to = 3);
// The helpmate in `moves`: the side to move starts (Black in a problem) and is mated by the other's `moves`-th move.
[[nodiscard]] LineSolutions solveHelp(chess::Board board, int moves, SolveProgress& progress, std::size_t keep = 12);
// The selfmate in `moves`: the side to move forces the other to mate it by the other's `moves`-th move; each solution
// its key, the keys counted.
[[nodiscard]] LineSolutions solveSelf(chess::Board board, int moves, SolveProgress& progress, std::size_t keep = 12);

}  // namespace fcg::study
