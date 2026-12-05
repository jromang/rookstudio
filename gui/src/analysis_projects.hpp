#pragma once

// Analysis projects (#200, mockup M16): positions left to the engines for hours or days, whose analysis tree grows by
// itself, steered by the user. This is the work without the window: the projects kept in the profile
// (analysis-projects/<id>.json), the analyses' store (kept-analyses/), and a thread that keeps each running project's
// engines fed with the tasks deep_analysis.hpp wishes, writes their searches into the store, and sums up what the
// window shows. A project whose tree reaches the position of a game in progress waits until it ends (R17, fair play).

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
#include <vector>

#include <json.hpp>

#include <study/analysis_store.hpp>
#include <study/deep_analysis.hpp>
#include <study/tree.hpp>

#include "analysis_workers.hpp"
#include "model.hpp"

namespace fcg {

enum class ProjectPreset : uint8_t { Glance, Night, Correspondence, Custom };

struct ProjectRoot {
    std::string fen;                 // its start (the standard one when empty)
    std::vector<std::string> moves;  // UCI, played from it
    bool enabled = true;
};

struct ProjectEngine {
    std::string name;  // a library engine
    int copies  = 1;
    int threads = 1;
    int hash    = 64;
};

// What the tree knows from the start, beside the analyses kept.
struct ProjectSeeds {
    bool lichess_offline = true;  // where to dig first
    bool databases       = true;  // the moves played in them
    bool repertoire      = true;  // the repertoire's moves
    bool tables          = true;  // exact results at 7 pieces or fewer
    bool explorer        = false;  // the moves people play, from Lichess's explorer (a request each position, R16)
};

struct AnalysisProject {
    std::string id;
    std::string name;
    std::vector<ProjectRoot> roots;
    bool positions_only = false;         // its positions analysed once each, no tree grown
    std::vector<std::string> positions;  // their FENs
    ProjectPreset preset = ProjectPreset::Correspondence;
    study::TreeShape shape;
    int seconds = 20, depth = 28, max_seconds = 60;  // per position: whichever first; then the depth begun finished
    bool next_depth = true;
    std::vector<ProjectEngine> engines;
    int share    = 100;  // its share of the cores the projects get, against the other running projects
    bool running = false;
    int64_t until = 0;  // when a preset with an end stops it (seconds since the epoch), 0 none
    ProjectSeeds seeds;
    std::string repertoire;  // the repertoire it serves (its side preferred, its moves in the tree), empty none
    int64_t created = 0, modified = 0;
    uint64_t tasks_done   = 0;
    double engine_seconds = 0;
};

void to_json(nlohmann::json& j, const AnalysisProject& p);
void from_json(const nlohmann::json& j, AnalysisProject& p);

// A preset's settings over a project: its time per position, its tree's width and alternatives, its end.
void applyPreset(AnalysisProject& p, ProjectPreset preset, int64_t now);
// The boards of a project's roots (the enabled ones), its positions for a positions-only project.
[[nodiscard]] std::vector<chess::Board> projectRoots(const AnalysisProject& p);

// The moves people play in a position that a tree takes, from Lichess's explorer's answer: those of 5 % of its games
// and HUMAN_LEAST games at least, the most played first, HUMAN_MOVES at most.
inline constexpr uint64_t HUMAN_LEAST    = 10;
inline constexpr std::size_t HUMAN_MOVES = 6;
inline constexpr int HUMAN_PLIES         = 30;  // from a root, the deepest position asked of the explorer
[[nodiscard]] std::vector<chess::Move> humanSeeds(const study::HumanMoves& humans, const chess::Board& board);
// The moves of the databases' games a tree takes in a position: those of 5 % of its games and 3 games at least, the
// strongest players' first (the mover's average rating), 5 at most.
[[nodiscard]] std::vector<chess::Move> databaseSeeds(const study::TreeAnswer& answer, const chess::Board& board);

// One move of a position, as the window lists it.
struct ProjectMove {
    chess::Move move;
    std::string san;
    bool known = false;  // a value, from its side to move's point of view
    double score = 0.5;
    int cp = 0, mate = 0;
    bool exact = false;
    bool best  = false;
    std::optional<int> here_cp;    // its position's own search (the side to move's there), when made
    int here_depth = 0;
    uint64_t positions = 0;        // in its branch
    std::vector<std::pair<std::string, int>> engines;  // each engine's search of its position, from the mover's side
    bool disagree = false;         // two engines more than 25 centipawns apart there
    study::EdgeMark mark = study::EdgeMark::None;
    study::EdgeOrigin origin = study::EdgeOrigin::Best;
};

// A task of the current stage, for the window's grid.
struct ProjectCell {
    uint64_t id = 0;
    enum class State : uint8_t { Done, Running, Waiting, Asked } state = State::Waiting;
};

// What the window shows of a project.
struct ProjectView {
    bool ready = false;  // the store is open
    std::string store_error;
    bool running = false, locked = false;
    std::string lock_reason;
    // The position looked at.
    bool known = false;
    double score = 0.5;
    int cp = 0, mate = 0;
    bool exact = false;
    std::array<int, 3> wdl{};  // its best move's, when given
    uint64_t positions = 0;    // in the project, from its first root
    std::vector<std::string> best_line;  // SAN, from the position looked at
    int deepest = 0;                     // plies from the root, at the tree's deepest
    std::vector<ProjectMove> moves;
    study::PositionMark mark = study::PositionMark::None;
    std::string note;
    // The queue.
    int stage = 0;
    std::string stage_kind;  // "alternatives" or "lines"
    int running_tasks = 0, waiting_tasks = 0, asked_tasks = 0;
    std::vector<ProjectCell> cells;
    double stage_seconds_left = 0;
    std::vector<EngineWorkerState> workers;
    std::vector<std::string> errors;
};

// A task's detail, for the window.
struct ProjectTaskDetail {
    bool found = false;
    std::string what;  // its kind and position
    std::vector<chess::Move> path;
    chess::Board board;
    std::string engine;
    double seconds = 0;
    AnalysisLine line;
    bool asked = false, running = false, done = false;
};

class AnalysisProjects {
   public:
    // What the program around gives the projects.
    struct Hooks {
        std::function<std::optional<EngineEntry>(const std::string&)> engine;         // a library engine by name
        std::function<std::optional<double>(const chess::Board&)> offline;          // Lichess's evaluations kept
        std::function<std::optional<study::EngineSearch>(const chess::Board&)> tables;  // an exact result
        // The moves the databases and the repertoire know in a position, with where they come from.
        std::function<std::vector<std::pair<chess::Move, study::EdgeOrigin>>(const chess::Board&, const AnalysisProject&)>
            seeds;
    };

    AnalysisProjects(std::filesystem::path profile, Hooks hooks);
    ~AnalysisProjects();
    AnalysisProjects(const AnalysisProjects&)            = delete;
    AnalysisProjects& operator=(const AnalysisProjects&) = delete;

    // Starts the thread (the store opened on it); the tests make one without starting it, to drive step().
    void start();
    // The thread's work once: the store opened, answers taken, queues fed. For the tests.
    void step();

    [[nodiscard]] std::vector<AnalysisProject> projects() const;
    [[nodiscard]] std::optional<AnalysisProject> project(const std::string& id) const;
    std::string create(AnalysisProject p);  // its id; saved
    void update(const AnalysisProject& p);  // saved
    void remove(const std::string& id);     // its file deleted; the analyses stay in the store
    void setRunning(const std::string& id, bool on);
    [[nodiscard]] bool anyRunning() const;

    // The threads the projects may use now, given each frame (the cores free of tournaments and the Board).
    void setAllowance(int threads);
    // The positions of the games in progress (fair play): a project whose tree reaches one waits.
    void setLocked(std::vector<chess::Board> positions);
    // The threads the projects' engines use now.
    [[nodiscard]] int threadsUsed() const noexcept { return threads_used_; }

    // What the window shows of a project, at the position reached by `path` from its root `root`.
    [[nodiscard]] ProjectView view(const std::string& id, std::size_t root, const std::vector<chess::Move>& path) const;
    [[nodiscard]] ProjectTaskDetail task(const std::string& id, uint64_t task) const;
    // The best line from a position, as the graph knows it (for F4).
    [[nodiscard]] std::vector<chess::Move> bestLine(const std::string& id, const chess::Board& from, int plies) const;

    // The user's requests, at the head of the queue.
    void analyse(const std::string& id, std::size_t root, const std::vector<chess::Move>& path);  // each position
    void alternative(const std::string& id, std::size_t root, const std::vector<chess::Move>& path);
    void autoplay(const std::string& id, std::size_t root, const std::vector<chess::Move>& path, int plies);
    void infinite(const std::string& id, std::size_t root, const std::vector<chess::Move>& path);
    void finishTask(const std::string& id, uint64_t task);
    void removeTask(const std::string& id, uint64_t task);
    void markMove(const chess::Board& board, chess::Move move, study::EdgeMark mark);
    // Lichess's explorer, for the projects that take the moves people play: whether a running one does, the
    // positions of their trees to ask (those people reach from a root through the moves it answered, the nearest
    // first; none a game in progress reaches), and an answer kept, its moves added where the tree has the position.
    [[nodiscard]] bool wantsHumans() const;
    [[nodiscard]] std::vector<chess::Board> humanGaps(std::size_t at_most) const;
    // False: not written (the store's error()).
    bool keepHumans(const chess::Board& board, const study::HumanMoves& humans);
    void markPosition(const chess::Board& board, study::PositionMark mark, std::string note);

    // The store, once open (nullptr before, or when it failed: storeError()).
    [[nodiscard]] study::AnalysisStore* store() const noexcept { return store_ready_ ? store_.get() : nullptr; }
    [[nodiscard]] std::string storeError() const;
    [[nodiscard]] const std::filesystem::path& folder() const noexcept { return folder_; }

   private:
    struct Running;
    struct TaskInfo;
    struct Request;
    void load();
    void save(const AnalysisProject& p);
    void loop();
    void openStore();
    void feed(Running& r, const AnalysisProject& p);
    void integrate(Running& r, const AnalysisProject& p, const EngineAnswer& answer);
    void refreshValues(Running& r, const AnalysisProject& p, bool force);
    uint64_t submit(Running& r, const AnalysisProject& p, TaskInfo info);
    bool settle(const chess::Board& board, const AnalysisProject& p);
    void ensurePath(const chess::Board& root, const std::vector<chess::Move>& path, study::EdgeOrigin last);
    void request(const std::string& id, std::size_t root, const std::vector<chess::Move>& path, int kind, int plies);

    std::filesystem::path profile_, folder_;
    Hooks hooks_;
    mutable std::mutex mutex_;  // the projects, the running state, the requests
    std::vector<AnalysisProject> projects_;
    std::map<std::string, std::unique_ptr<Running>> running_;
    std::unique_ptr<study::AnalysisStore> store_;
    std::atomic<bool> store_ready_{false};
    std::string store_error_;
    std::atomic<int> allowance_{0};
    std::atomic<int> threads_used_{0};
    std::vector<uint64_t> locked_keys_;
    std::vector<Request> requests_;
    std::atomic<bool> stop_{false};
    std::thread thread_;
    uint64_t next_task_ = 1;
};

}  // namespace fcg
