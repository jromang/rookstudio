#pragma once

// A queue of games left to the engines for a night (#199, mockup M22, board 3): one more kind of analysis project.
// Each game gets the review the Board gives it by hand (Alt+G: its passes in nodes, on one thread, from an empty hash),
// kept with it in the profile; when asked, its evaluations and its annotation are written into its database's game,
// after a version of the database. The queues are kept in the profile (analysis-queues/<id>.json), each game's state
// with them, so that a queue goes on where it was after a restart. Without ImGui.

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <json.hpp>

namespace fcg {

struct QueueGame {
    enum class State : uint8_t { Waiting, Running, Done, Skipped, Failed };
    std::string title;   // "Lindqvist – Rossi"
    std::string result;  // "1-0"
    int plies = 0;
    std::string folder;  // its database's folder; empty: the game is in `pgn`
    uint32_t id = 0;     // its number there
    std::string pgn;     // the game itself, when it is in no database (the Board's)
    State state = State::Waiting;
    std::optional<double> white, black;  // each side's accuracy, once reviewed
    bool written = false;                // its evaluations and annotation written into its database
    std::string error;
};

struct GameQueue {
    std::string id;
    std::string name;
    int budget      = 1;  // the last pass's nodes per position: 320,000, 1.28 M, 5.12 M, 20.5 M
    bool write      = false;
    bool running    = true;
    bool versioned  = false;  // a version of its database taken before the first game written
    int64_t created = 0;
    std::vector<QueueGame> games;
};

void to_json(nlohmann::json& j, const QueueGame& g);
void from_json(const nlohmann::json& j, QueueGame& g);
void to_json(nlohmann::json& j, const GameQueue& q);
void from_json(const nlohmann::json& j, GameQueue& q);

inline constexpr int QUEUE_BUDGETS = 4;
// The passes a budget runs (the review's ladder from 20,000 nodes, four times more at each): 3 to 6.
[[nodiscard]] int queuePasses(int budget);
// The review's ceiling for a budget: the time per position of its last pass (ReviewRunner::Setup::ceiling_ms).
[[nodiscard]] int64_t queueCeiling(int budget);
// The nodes per position of its last pass.
[[nodiscard]] uint64_t queueNodes(int budget);
// The seconds the games left would take, `at_once` games at a time with `processes` engine processes each, at about
// a thousand nodes a millisecond a process (the review's ladder).
[[nodiscard]] double queueSecondsLeft(const GameQueue& q, int at_once, int processes);
// How many of its games are in each state.
struct QueueCounts {
    int waiting = 0, running = 0, done = 0, skipped = 0, failed = 0;
};
[[nodiscard]] QueueCounts queueCounts(const GameQueue& q);
// Its next game to start: the first waiting one.
[[nodiscard]] std::optional<std::size_t> nextQueueGame(const GameQueue& q);
// Skipped, or put back at the head of those waiting ("Restart").
void skipQueueGame(GameQueue& q, std::size_t index);
void restartQueueGame(GameQueue& q, std::size_t index);

// A queue as the projects' list shows it.
struct GameQueueEntry {
    std::string id, name, sub;
    bool running = false;
};

// The queues kept in a folder of the profile.
class GameQueues {
   public:
    explicit GameQueues(std::filesystem::path folder);
    [[nodiscard]] const std::vector<GameQueue>& all() const noexcept { return queues_; }
    [[nodiscard]] GameQueue* find(const std::string& id);
    std::string add(GameQueue q, int64_t now);  // its id; saved
    void save(const GameQueue& q);
    void remove(const std::string& id);

   private:
    std::filesystem::path folder_;
    std::vector<GameQueue> queues_;
};

}  // namespace fcg
