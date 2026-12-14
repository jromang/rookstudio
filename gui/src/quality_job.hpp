#pragma once

// The analysis behind "Their moves" (#175, mockup M32, Quality; decided point 13), without ImGui: the games of a
// crosstable, a report or a dossier that are not analysed yet, in the background, in two parts, each with its
// progress. First "Plays like"'s, the cheaper one (study/plays_like.hpp): each side of a player read by Maia-3's 5M on
// threads of their own, its sums kept beside the game's analyses as soon as they are made. Then the engine's: each game
// reviewed as the Board reviews one in the Chess space (review_runner.hpp: passes in nodes, one thread a process, the
// processes the tournaments leave), a few games at once, each review kept with its game in the same store as the
// Board's (analyses/<key>.json), so that a game analysed here opens reviewed and a game reviewed on the Board counts.
// Pause, Cancel; what is done stays; the places read it as it comes (partial results, R18).

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <study/maia3.hpp>
#include <study/store.hpp>

#include "analysis.hpp"
#include "game_analysis.hpp"
#include "model.hpp"
#include "review_runner.hpp"

namespace fcg {

// The time per move the analysis offers: the review's passes up to 320,000 nodes a position (about 0.3 s on one core
// at a thousand nodes a millisecond, the Board's review's default), 1.28 M, 5.12 M (the game queues' budgets).
inline constexpr int QUALITY_BUDGETS = 3;
[[nodiscard]] int64_t qualityCeiling(int budget);  // the review's ceiling: its last pass's time
[[nodiscard]] uint64_t qualityNodes(int budget);   // its last pass's nodes a position
// Seconds of one core a position takes at a budget: its passes' nodes at a thousand nodes a millisecond.
[[nodiscard]] double qualitySecondsPerPosition(int budget);
// Seconds of one core Maia-3's 5M takes for a move of a side: seven evaluations of about 17 ms (study.md).
inline constexpr double MAIA_SECONDS_PER_MOVE = 7 * 0.017;

class QualityJob {
   public:
    struct Game {
        std::shared_ptr<const study::Snapshot> snapshot;
        study::GameId id = 0;
        std::string key;  // reviewKey(): a game given twice (from two databases, two places) is done once
        uint32_t plies = 0;
        bool review    = false;         // to be analysed by the engine
        std::array<bool, 2> maia{};     // the sides to read by Maia-3
        std::array<int, 2> opponent{};  // each side's opponent's rating
    };
    struct Setup {
        EngineEntry engine;
        AnalysisSettings settings;
        int budget    = 0;  // QUALITY_BUDGETS
        int at_once   = 1;  // games reviewed side by side
        int processes = 1;  // engine processes each
        std::filesystem::path analyses;
        // Positions known already (Lichess's evaluations kept offline), and where a second line is wanted (#63): as
        // the Board's review asks them.
        std::function<std::optional<PositionEval>(const chess::Board&)> known;
        std::function<std::function<bool(int, const PositionEval&)>(const ReplayGame&)> second_lines;
        std::shared_ptr<const study::Maia3Net> net;  // the 5M; none: the "Plays like" part left out
        std::string network;                         // how the sums kept name it
        int maia_threads = 1;
    };
    struct Progress {
        int read = 0, unread = 0, to_read = 0;         // the sides read by Maia-3 (or not readable), of those to read
        int analysed = 0, failed = 0, to_analyse = 0;  // the games analysed by the engine (or that failed), of those
        double under_way = 0;                          // the games being analysed: what of them is done, in games
        std::string error;                             // the first engine's error
        bool reading        = false;                   // Maia-3's part under way
        bool paused         = false;                   // by Pause
        bool held           = false;                   // a live game (R17)
        double seconds_left = 0;                       // both parts: as measured so far, estimated before
        uint64_t version    = 0;                       // one more at each side read and each game analysed
        [[nodiscard]] bool readDone() const { return read + unread >= to_read; }
        [[nodiscard]] bool done() const { return readDone() && analysed + failed >= to_analyse; }
    };

    QualityJob(Setup setup, std::vector<Game> games);
    ~QualityJob();
    QualityJob(const QualityJob&)            = delete;
    QualityJob& operator=(const QualityJob&) = delete;

    // More games: those already in it (the same database and number) left out.
    void add(std::vector<Game> games);
    // Once a frame, from the window's thread: the games reviewed ended and kept, the next ones started. `hold`: nothing
    // runs (a live game, R17), the games under way stopped and taken again later; `wait`: paused while the Board's
    // analysis has the machine.
    void poll(bool hold, bool wait);
    void setPaused(bool paused);
    [[nodiscard]] bool paused() const noexcept { return paused_; }
    // Ends it: the games under way stopped, what is done kept.
    void stop();
    [[nodiscard]] Progress progress() const;
    [[nodiscard]] bool done() const;
    [[nodiscard]] const Setup& setup() const noexcept { return setup_; }
    // The threads it searches or reads with now, counted in the core budget.
    [[nodiscard]] int threads() const;

   private:
    struct Run {
        Game game;
        ReplayGame replay;
        std::unique_ptr<ReviewRunner> runner;
        ReviewRunner::State state;
        uint64_t version = 0;
    };
    void startReaders();
    void readLoop();

    Setup setup_;
    mutable std::mutex mutex_;
    std::deque<Game> to_read_;                            // under mutex_
    std::deque<Game> to_review_;                          // the window's thread's
    std::vector<std::string> known_read_, known_review_;  // the games given to each part, by key, sorted
    bool broken_ = false;                                 // the engine failed: no game started any more
    std::vector<Run> runs_;
    std::vector<std::thread> readers_;
    std::atomic<int> readers_alive_{0};
    std::atomic<bool> stop_{false}, paused_{false}, held_{false};
    std::atomic<bool> halt_{false};  // stopped, paused or held: the readers wait, a side half read is read again
    std::atomic<int> read_{0}, unread_{0};
    int to_read_count_ = 0, to_review_count_ = 0, analysed_ = 0, failed_ = 0;
    std::string error_;  // under mutex_
    std::atomic<uint64_t> version_{0};
    // What each part took so far, for the time left: the seconds it ran, the moves read (Maia-3) and the positions
    // searched (the engine), done and in all.
    std::chrono::steady_clock::time_point polled_{};
    double read_seconds_ = 0, review_seconds_ = 0;
    std::atomic<uint64_t> moves_read_{0};
    uint64_t moves_to_read_ = 0, positions_done_ = 0, positions_to_search_ = 0;
};

}  // namespace fcg
