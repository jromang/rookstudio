#pragma once

// The engines of an analysis project (#200): copies of library engines, here or on a machine (their entries start them
// as any engine does), each on a thread of its own that takes the cheapest task of the queue it may take, searches
// its position for the project's time or depth, and hands back the search. An engine stays started between tasks: its
// hash keeps what the positions nearby taught it. The workers beyond the project's allowance of threads wait, and one
// searching when the allowance falls stops and gives its task back.

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <chess.hpp>

#include "analysis.hpp"
#include "model.hpp"

namespace fcg {

// An engine of a project, and how many copies of it search.
struct ProjectEngineSpec {
    EngineEntry entry;
    int copies  = 1;
    int threads = 1;      // each copy's
    int hash    = 64;     // MB, each copy's
    bool gpu    = false;  // its threads not counted in the allowance (a network on the graphics card)
};

// One search asked of the engines.
struct EngineTask {
    uint64_t id = 0;
    std::string fen;                       // the position
    bool chess960 = false;
    std::vector<std::string> searchmoves;  // UCI; empty: every move
    int multipv = 1;                       // the best moves searched together (#179: a position's novelties)
    int spec    = -1;                      // a given engine (index of its spec), -1 for any
    double cost = 0;                       // the cheapest first
    // How long: `seconds` or `depth`, whichever first (0: not that one); with `next_depth`, once the time is out the
    // depth the engine is at is finished, within `max_seconds`. `infinite`: until finish().
    int seconds = 20, depth = 0, max_seconds = 60;
    bool next_depth = true;
    bool infinite   = false;
};

// A search done.
struct EngineAnswer {
    uint64_t task = 0;
    int spec      = -1;
    std::string engine;           // its name
    bool ok = false;              // a search with a line; else `error` (the engine failed, or no legal move)
    std::string error;
    AnalysisLine line;                // its last exact line
    std::vector<AnalysisLine> lines;  // with a MultiPV, each rank's last exact line, the best first
    std::string bestmove;             // UCI, "(none)" when the position has no move
    int64_t millis = 0;
};

// What a worker does now, for the window.
struct EngineWorkerState {
    int spec = -1;
    std::string engine;
    bool started = false, waiting = false;  // waiting: beyond the allowance
    uint64_t task = 0;                      // 0: idle
    double seconds = 0;                     // of its search
    AnalysisLine line;                      // its last line
    std::string error;                      // the engine failed (its worker is then out until restart())
};

class EngineWorkers {
   public:
    explicit EngineWorkers(std::vector<ProjectEngineSpec> specs);
    ~EngineWorkers();
    EngineWorkers(const EngineWorkers&)            = delete;
    EngineWorkers& operator=(const EngineWorkers&) = delete;

    void submit(EngineTask task);
    // The answers since the last call.
    [[nodiscard]] std::vector<EngineAnswer> take();
    // The threads the workers may use (the GPU copies aside): those in order up to it search, the others wait.
    void setAllowance(int threads);
    [[nodiscard]] int allowance() const noexcept { return allowance_; }
    // A search now ended and its line kept (its answer then comes), or a task taken out of the queue.
    void finish(uint64_t task);
    void remove(uint64_t task);
    void clearQueue();

    [[nodiscard]] std::size_t queued() const;
    [[nodiscard]] std::vector<uint64_t> queuedIds() const;
    [[nodiscard]] std::vector<EngineWorkerState> states() const;
    // The threads the workers allowed use (for the core budget).
    [[nodiscard]] int threadsWanted() const;
    // Workers whose engine failed start again at their next task.
    void restart();

   private:
    struct Worker;
    void run(Worker& w);
    bool allowed(const Worker& w) const;

    std::vector<ProjectEngineSpec> specs_;
    std::vector<std::unique_ptr<Worker>> workers_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::vector<EngineTask> queue_;
    std::vector<EngineAnswer> answers_;
    std::atomic<int> allowance_{0};
    std::atomic<bool> stop_{false};
};

// The search of an answer, for the store: its score, WDL, depth and line as move codes (the line read from `board`,
// cut where it stops being legal).
struct EngineSearchOf {
    bool ok = false;
    int cp = 0, mate = 0;
    std::array<uint16_t, 3> wdl{};
    int depth = 0, seldepth = 0;
    uint64_t nodes = 0;
    std::vector<chess::Move> pv;
};
[[nodiscard]] EngineSearchOf searchOf(const EngineAnswer& answer, const chess::Board& board);

}  // namespace fcg
