#pragma once

// How hard a game was to play for each side (#202, mockup M22, board 2): a short pass after the game's analysis, each
// position out of theory searched with five lines for a number of nodes, on one thread, from an empty hash (the same
// result from one machine to the next, as the review); how many moves held in each, how far the evaluation moved from
// one depth to the next (commentary/difficulty.hpp). Then each side's figures for the Review tab: its sharp positions,
// its accuracy in them, its longest difficult stretch, whether its game was easy to play or demanding. Kept in the
// profile (difficulty/), one file per game, redone when the game changes.

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <commentary/difficulty.hpp>

#include "game_analysis.hpp"
#include "model.hpp"
#include "pgn_store.hpp"

namespace fcg {

inline constexpr uint64_t DIFFICULTY_NODES = 200000;
inline constexpr int DIFFICULTY_LINES      = 5;

// One position's lines: the moves searched (UCI, best first) and their scores (centipawns, the side to move's, a mate
// far beyond), the best line's score by depth, the legal moves.
struct PositionLines {
    std::vector<std::string> moves;
    std::vector<int> scores;
    std::vector<std::pair<int, int>> depths;
    int legal = 0;
};

struct GameDifficulty {
    std::string engine;
    uint64_t nodes = 0;
    int first      = 0;  // the first position searched: those before are theory
    // One per position of the game (plies + 1), none where nothing was searched (theory, the game over).
    std::vector<std::optional<PositionLines>> positions;
    [[nodiscard]] bool complete(std::size_t plies) const { return positions.size() == plies + 1; }
};

// The measure of each position (none where it was not searched).
[[nodiscard]] std::vector<std::optional<commentary::Difficulty>> difficulties(const GameDifficulty& d);

// A side's figures, from the positions where it had the move.
struct SideDifficulty {
    int positions = 0;               // searched
    int sharp     = 0;               // sharp or very sharp
    int found     = 0;               // of those, where its move held
    std::optional<double> accuracy;  // its accuracy in those (lichess's per move, their mean), from the analysis
    int stretch      = 0;            // the longest run of its sharp positions in a row
    int stretch_from = -1;           // the plies of its first and last moves
    int stretch_to   = -1;
    // A third of its positions or more sharp: its game asked for accuracy.
    [[nodiscard]] bool demanding() const { return positions > 0 && sharp * 3 >= positions; }
};
// White's first; `review` the game's analysis, for the accuracy.
[[nodiscard]] std::array<SideDifficulty, 2> sideDifficulty(const ReplayGame& game, bool chess960,
                                                           const GameDifficulty& d, const GameReview& review);

// Which side had the harder game, in a sentence: "Black had the harder game to play: 13 sharp positions, 7 in a row
// from 21…Qh4; they found a move that held 9 times." Empty when neither had a sharp position.
[[nodiscard]] std::string difficultySentence(const ReplayGame& game, bool chess960,
                                             const std::array<SideDifficulty, 2>& sides);

// Kept with the game, under its reviewKey().
[[nodiscard]] std::optional<GameDifficulty> loadDifficulty(const std::filesystem::path& dir, const ReplayGame& game);
bool saveDifficulty(const std::filesystem::path& dir, const ReplayGame& game, const GameDifficulty& d);

// The short pass, on a thread of its own with its own engine process.
class DifficultyRunner {
   public:
    struct Setup {
        EngineEntry engine;
        ReplayGame game;
        bool chess960  = false;
        int first      = 0;  // theory before it
        uint64_t nodes = DIFFICULTY_NODES;
        int lines      = DIFFICULTY_LINES;
    };
    struct State {
        int done     = 0;
        int total    = 0;
        bool running = false;
        std::string error;
        GameDifficulty result;  // complete once it ends without an error
    };

    DifficultyRunner() = default;
    ~DifficultyRunner() { stop(); }
    DifficultyRunner(const DifficultyRunner&)            = delete;
    DifficultyRunner& operator=(const DifficultyRunner&) = delete;

    void start(Setup setup);
    void stop();
    // While the board's analysis has the machine: no search started.
    void setPaused(bool paused) { paused_ = paused; }
    [[nodiscard]] State state() const;
    [[nodiscard]] const std::string& key() const noexcept { return key_; }

   private:
    void run(Setup setup);

    std::thread thread_;
    std::atomic<bool> stop_{false};
    std::atomic<bool> paused_{false};
    mutable std::mutex mutex_;
    State state_;
    std::string key_;
};

}  // namespace fcg
