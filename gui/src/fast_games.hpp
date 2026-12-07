#pragma once

// A position judged by fast games played out from it (#201, mockup M22, board 4): an engine of the library against
// itself, many games at a short time control, a few at once, each on a thread of its own with its own engine process.
// The first plies are drawn among the moves the engine puts within a window of its best, so that the games differ;
// then the engine plays its move on the clock. What they say: wins, draws and losses, the score and its margin, the
// score by the first moves, the endgames reached and their kinds, the games' length. Stopped, the games finished count;
// those under way are dropped. Without ImGui.

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <chess.hpp>

#include "analysis.hpp"
#include "model.hpp"

namespace fcg {

enum class EndingKind : uint8_t { None, Rook, Minor, Queen, Pawn, Mixed };

// The kind of endgame a position is, when it is one: each side with a queen and a minor piece at most, or no queen and
// two pieces at most beside its pawns. Rooks alone (with pawns): Rook; bishops and knights: Minor; queens: Queen; none:
// Pawn; else Mixed.
[[nodiscard]] EndingKind endingOf(const chess::Board& board);

struct FastGame {
    int result = 0;                        // 1 White won, 0 a draw, -1 Black won
    std::vector<std::string> moves;        // UCI, from the position
    std::string opening;                   // its first two plies, numbered SAN ("8.h4 f5")
    EndingKind ending = EndingKind::None;  // the first endgame it reached
    int plies         = 0;
};

// What the games say so far.
struct FastSummary {
    int games = 0, white = 0, draws = 0, black = 0;
    double score  = 0;           // White's, 0 to 1
    double margin = 0;           // its 95 % margin, ±
    int endings   = 0;           // the games that reached an endgame
    std::array<int, 6> kinds{};  // by EndingKind
    double length   = 0;         // moves from the position, on average
    double win_move = 0;         // the move number of White's wins, on average; 0 without one
    struct Opening {
        std::string moves;
        int games    = 0;
        double score = 0;  // White's
    };
    std::vector<Opening> openings;  // the most played first
};
[[nodiscard]] FastSummary summarise(const std::vector<FastGame>& games, int start_move_number, bool white_to_move);

// The games as PGN, one after the other, from the position.
[[nodiscard]] std::string fastGamesPgn(const std::vector<FastGame>& games, const AnalysisPosition& start,
                                       const std::string& engine, int64_t base_ms, int64_t inc_ms);

class FastGames {
   public:
    struct Setup {
        EngineEntry engine;
        AnalysisPosition start;
        int games       = 100;
        int64_t base_ms = 1000;
        int64_t inc_ms  = 100;
        int at_once     = 4;    // games at a time, one engine process each
        int threads     = 1;    // each process's
        int variety     = 8;    // the first plies drawn among the good moves
        int window_cp   = 30;   // within this of the best
        int lines       = 4;    // among so many
        int max_plies   = 400;  // then a draw
        uint64_t seed   = 0;    // 0: from the clock
    };
    struct State {
        std::vector<FastGame> done;
        int under_way = 0;
        bool running  = false;
        std::string error;
    };

    FastGames() = default;
    ~FastGames() { stop(); }
    FastGames(const FastGames&)            = delete;
    FastGames& operator=(const FastGames&) = delete;

    void start(Setup setup);
    void stop();  // the games under way dropped
    [[nodiscard]] State state() const;
    [[nodiscard]] const Setup& setup() const noexcept { return setup_; }

   private:
    void work(uint64_t seed);

    Setup setup_;
    std::vector<std::thread> workers_;
    std::atomic<bool> stop_{false};
    std::atomic<int> next_{0};
    std::atomic<int> active_{0};
    mutable std::mutex mutex_;
    State state_;
};

}  // namespace fcg
