#pragma once

// The hunt for striking games (#170, mockup M21, board 4): the sacrifices and combinations of a list of games (or of
// the Board's game), found on their moves (study/striking.hpp) and confirmed one by one by the analysis's engine,
// a few seconds a candidate, on a thread of its own with its progress and Cancel. What it found stays readable while it
// goes.

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <chess.hpp>
#include <study/store.hpp>
#include <study/striking.hpp>

#include "engine_client.hpp"

namespace fcg {

class StrikingHunt {
   public:
    struct Found {
        study::GameId id = 0;
        study::Striking striking;
        int score = 0;
        int eval  = 0;     // the engine's, after the move, from its side's point of view; a mate: ±30000
        std::string move;  // "24.Rxf7", in English letters
    };
    // One game given whole (the Board's): its start and moves.
    struct Game {
        chess::Board start;
        std::vector<chess::Move> moves;
    };

    // The games of a snapshot, or one game given; `ms` a candidate.
    StrikingHunt(EngineLaunch engine, std::shared_ptr<const study::Snapshot> snapshot, std::vector<study::GameId> ids,
                 int ms);
    StrikingHunt(EngineLaunch engine, Game game, int ms);
    ~StrikingHunt();
    StrikingHunt(const StrikingHunt&)            = delete;
    StrikingHunt& operator=(const StrikingHunt&) = delete;

    void cancel() noexcept { cancel_ = true; }
    [[nodiscard]] bool done() const noexcept { return done_; }
    [[nodiscard]] bool cancelled() const noexcept { return cancel_; }
    [[nodiscard]] uint64_t looked() const noexcept { return looked_; }  // games gone through
    [[nodiscard]] uint64_t total() const noexcept { return total_; }
    [[nodiscard]] std::vector<Found> found() const;
    [[nodiscard]] std::string error() const;  // why the engine could not be used, empty otherwise
    [[nodiscard]] const std::shared_ptr<const study::Snapshot>& snapshot() const noexcept { return snapshot_; }

   private:
    void run();
    bool handshake(EngineProcess& engine);
    // The engine's evaluation of the position after `move`, from the mover's point of view: {centipawns, mate}.
    std::optional<std::pair<int, int>> evaluate(EngineProcess& engine, const chess::Board& before, chess::Move move);
    void hunt(EngineProcess& engine, study::GameId id, const chess::Board& start,
              const std::vector<chess::Move>& moves);

    EngineLaunch engine_;
    std::shared_ptr<const study::Snapshot> snapshot_;
    std::vector<study::GameId> ids_;
    std::optional<Game> game_;
    int ms_ = 2000;
    std::atomic<bool> cancel_{false};
    std::atomic<bool> done_{false};
    std::atomic<uint64_t> looked_{0};
    uint64_t total_ = 0;
    mutable std::mutex mutex_;
    std::vector<Found> found_;
    std::string error_;
    std::thread thread_;
};

}  // namespace fcg
