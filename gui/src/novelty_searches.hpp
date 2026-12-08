#pragma once

// Novelties looked for along a line (#179, mockup M23, board 6): one more kind of analysis project, beside the queue of
// games. A search holds the positions of a line, or of a repertoire's branch, where the chosen side moves; an engine of
// the library searches each one for its best moves (MultiPV 6, to depth 24, or for its share of a night), and the
// window shows the good moves the databases and Lichess's explorer have rarely or never seen (study/novelties.hpp).
//
// This is the work without the window: the searches kept in the profile (analysis-novelties/<id>.json), each
// position's search, the games its moves were played in and its candidates deepened kept with them, so that a search
// goes on where it was after a restart; a thread that keeps one engine of each running search busy (EngineWorkers),
// on the cores the projects have, writes each search into the analyses' store (kept-analyses: the Board's Tree tab
// shows it in its Yours column) and asks Lichess's explorer, when chosen, the games of each position searched. Nothing
// is searched during a live game of the user's, nor while a game in progress reaches one of a search's positions
// (fair play, R17).

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <json.hpp>

#include <chess.hpp>
#include <study/analysis_store.hpp>
#include <study/novelties.hpp>
#include <study/tree.hpp>

#include "analysis_workers.hpp"
#include "model.hpp"

namespace fcg {

// A move of a position's search, from its mover's point of view.
struct NoveltyMove {
    std::string uci;
    int cp = 0, mate = 0, depth = 0;
    std::vector<std::string> pv;  // UCI, the move first
};

struct NoveltyPosition {
    enum class State : uint8_t { Waiting, Done, Failed };
    std::vector<std::string> path;  // UCI, from the search's start
    State state = State::Waiting;
    std::string error;
    int64_t millis = 0;
    std::vector<NoveltyMove> moves;  // its search's, the best first
    // The games of its moves, read when its search ended: the databases' (the position's and each move's), Lichess's
    // explorer's when it answered.
    uint64_t games = 0;
    std::vector<std::pair<std::string, uint64_t>> played;
    bool lichess           = false;
    uint64_t lichess_games = 0;
    std::vector<std::pair<std::string, uint64_t>> lichess_played;
    std::vector<NoveltyMove> deeper;  // candidates searched longer, with their continuation
    std::vector<std::string> deepen;  // candidates waiting for it (UCI)
};

struct NoveltySearch {
    std::string id;
    std::string name;
    chess::Color side = chess::Color::WHITE;
    std::string start_fen;          // empty: the standard start
    std::vector<std::string> line;  // UCI: the line, or the moves to the branch's first position
    bool branch = false;            // the positions of a repertoire's branch
    std::string repertoire;         // its repertoire, when from a branch
    int from_move = study::NOVELTY_FROM_MOVE;
    std::string engine;
    bool night      = false;  // a position's share of a night, else NOVELTY_DEPTH
    int depth       = study::NOVELTY_DEPTH;
    int seconds     = 0;  // the night's share of a position
    int multipv     = study::NOVELTY_MULTIPV;
    int window_cp   = study::NOVELTY_WINDOW_CP;
    uint64_t rare   = study::NOVELTY_RARE;
    bool lichess    = false;  // Lichess's explorer's games counted too (R16: chosen)
    bool running    = true;
    int64_t created = 0;
    int64_t until   = 0;  // the night's end, when it stops (seconds since the epoch), 0 none
    std::vector<NoveltyPosition> positions;
};

void to_json(nlohmann::json& j, const NoveltyMove& m);
void from_json(const nlohmann::json& j, NoveltyMove& m);
void to_json(nlohmann::json& j, const NoveltyPosition& p);
void from_json(const nlohmann::json& j, NoveltyPosition& p);
void to_json(nlohmann::json& j, const NoveltySearch& s);
void from_json(const nlohmann::json& j, NoveltySearch& s);

// Its start; a position's board (the start when its moves do not play).
[[nodiscard]] chess::Board noveltyStart(const NoveltySearch& s);
[[nodiscard]] chess::Board positionBoard(const NoveltySearch& s, const NoveltyPosition& p);
// The positions of spots found along a line or a branch (study::lineSpots(), study::branchSpots()), waiting.
[[nodiscard]] std::vector<NoveltyPosition> waitingPositions(const std::vector<study::NoveltySpot>& spots,
                                                            const chess::Board& start);
// What a position's search and games say, as the rules take them.
[[nodiscard]] std::vector<study::SearchedMove> searchedMoves(const chess::Board& board, const NoveltyPosition& p);
[[nodiscard]] study::NoveltySources noveltySources(const chess::Board& board, const NoveltyPosition& p);
// Its candidates (in the window and kept for reference).
[[nodiscard]] std::vector<study::NoveltyCandidate> positionCandidates(const NoveltySearch& s, const NoveltyPosition& p);
// A night begun now: its share of each position, its end.
void startNight(NoveltySearch& s, int64_t now);

struct NoveltyCounts {
    std::size_t done = 0, waiting = 0, failed = 0, candidates = 0;
    int64_t millis = 0;  // the searches done, in all
};
[[nodiscard]] NoveltyCounts noveltyCounts(const NoveltySearch& s);
// The seconds the positions left would take: the average of those done, else ~1 minute a position at the depth, else
// the night's share.
[[nodiscard]] double noveltySecondsLeft(const NoveltySearch& s);

class NoveltySearches {
   public:
    // What the program around gives the searches; each called on their thread.
    struct Hooks {
        std::function<std::optional<EngineEntry>(const std::string&)> engine;  // a library engine by name
        // The databases' games through a position (their opening trees): none when no tree has it.
        std::function<std::optional<study::TreeAnswer>(const chess::Board&)> games;
        // Whether Lichess's explorer may be asked now (an account linked, no live game: study::asksExplorer()), and
        // its answer for a position (the projects' query, kept in the analyses' store), asked now when it is not
        // kept: none when it failed (`error`).
        std::function<bool()> linked;
        std::function<std::optional<study::HumanMoves>(const chess::Board&, std::string& error)> explorer;
        std::function<study::AnalysisStore*()> store;  // the analyses' store, once open
    };

    NoveltySearches(std::filesystem::path folder, Hooks hooks);
    ~NoveltySearches();
    NoveltySearches(const NoveltySearches&)            = delete;
    NoveltySearches& operator=(const NoveltySearches&) = delete;

    // Starts the thread; the tests make one without starting it, to drive step().
    void start();
    void step();

    [[nodiscard]] std::vector<NoveltySearch> all() const;
    [[nodiscard]] std::optional<NoveltySearch> find(const std::string& id) const;
    // Changed at each change of a search: what the window made of them is made again.
    [[nodiscard]] uint64_t version() const noexcept { return version_; }
    std::string add(NoveltySearch s, int64_t now);  // its id; saved
    void setRunning(const std::string& id, bool on);
    void remove(const std::string& id);
    // A candidate of a position searched longer, with its continuation, before the positions left.
    void deepen(const std::string& id, std::size_t position, const std::string& uci);
    [[nodiscard]] bool anyRunning() const;

    // The threads the searches may use now (the projects' cores), given each frame.
    void setAllowance(int threads);
    // Fair play: a live game of the user's; the positions of their games in progress (analysisKey).
    void setHold(bool live_game, std::vector<uint64_t> in_progress);
    [[nodiscard]] int threadsUsed() const noexcept { return threads_used_; }

    // What a running search does now, for the window.
    struct Live {
        bool searching       = false;
        std::size_t position = 0;  // the position searched
        std::string deepening;     // the candidate deepened (UCI), else empty
        double seconds          = 0;
        int depth               = 0;
        int threads             = 0;
        study::NoveltyHold hold = study::NoveltyHold::None;
        std::string error;  // its engine failed, or is not in the library: the search paused itself
    };
    [[nodiscard]] Live live(const std::string& id) const;

   private:
    struct Run;
    void load();
    void save(const NoveltySearch& s);
    void loop();
    void integrate(Run& r, const NoveltySearch& s, const EngineAnswer& answer);
    void askExplorer(Run& r, const NoveltySearch& s);
    [[nodiscard]] bool explorerWanted(const NoveltySearch& s, int failures) const;
    void changed(const NoveltySearch& s);  // kept, saved

    std::filesystem::path folder_;
    Hooks hooks_;
    mutable std::mutex mutex_;  // the searches, the running state, the hold
    std::vector<NoveltySearch> searches_;
    std::map<std::string, std::unique_ptr<Run>> runs_;
    std::atomic<uint64_t> version_{1};
    std::atomic<int> allowance_{0};
    std::atomic<int> threads_used_{0};
    bool live_game_ = false;
    std::vector<uint64_t> in_progress_;
    std::map<std::string, std::string> errors_;  // why a search stopped by itself: its engine (until resumed)
    std::atomic<bool> stop_{false};
    std::thread thread_;
    uint64_t next_task_ = 1;
};

}  // namespace fcg
