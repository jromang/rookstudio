#include "analysis_projects.hpp"

#include <algorithm>
#include <chrono>
#include <deque>
#include <random>
#include <set>
#include <unordered_set>

#include <study/scan_board.hpp>

#include "profile_entries.hpp"
#include "side_by_side.hpp"
#include "storage.hpp"

namespace fs = std::filesystem;

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

int64_t nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

const char* presetName(ProjectPreset p) {
    switch (p) {
        case ProjectPreset::Glance:
            return "glance";
        case ProjectPreset::Night:
            return "night";
        case ProjectPreset::Correspondence:
            return "correspondence";
        case ProjectPreset::Custom:
            return "custom";
    }
    return "custom";
}

ProjectPreset presetOf(const std::string& s) {
    for (const auto p : {ProjectPreset::Glance, ProjectPreset::Night, ProjectPreset::Correspondence})
        if (s == presetName(p)) return p;
    return ProjectPreset::Custom;
}

const char* sideName(study::PreferredSide s) {
    return s == study::PreferredSide::White ? "white" : s == study::PreferredSide::Black ? "black" : "none";
}

study::PreferredSide sideOf(const std::string& s) {
    return s == "white" ? study::PreferredSide::White
                        : s == "black" ? study::PreferredSide::Black : study::PreferredSide::None;
}

// A child's value through its move, from the mover's side: its centipawns and mate.
void throughMove(const study::NodeValue& c, int& cp, int& mate) {
    if (c.mated) {
        cp   = 30000 - 1;
        mate = 1;
        return;
    }
    cp   = -c.cp;
    mate = c.mate > 0 ? -c.mate : c.mate < 0 ? -c.mate + 1 : 0;
}

}  // namespace

void to_json(nlohmann::json& j, const AnalysisProject& p) {
    auto roots = nlohmann::json::array();
    for (const auto& r : p.roots) roots.push_back({{"fen", r.fen}, {"moves", r.moves}, {"enabled", r.enabled}});
    auto engines = nlohmann::json::array();
    for (const auto& e : p.engines)
        engines.push_back({{"name", e.name}, {"copies", e.copies}, {"threads", e.threads}, {"hash", e.hash}});
    const auto& s = p.shape;

    j = {{"id", p.id},
         {"name", p.name},
         {"roots", roots},
         {"positions_only", p.positions_only},
         {"positions", p.positions},
         {"preset", presetName(p.preset)},
         {"shape",
          {{"width", s.width},
           {"alternatives_white", s.alternatives_white},
           {"alternatives_black", s.alternatives_black},
           {"preferred", sideName(s.preferred)},
           {"thematic", s.thematic},
           {"lower_cp", s.lower_cp},
           {"upper_cp", s.upper_cp},
           {"max_plies", s.max_plies},
           {"line_plies", s.line_plies},
           {"false_alarm_plies", s.false_alarm_plies}}},
         {"seconds", p.seconds},
         {"depth", p.depth},
         {"max_seconds", p.max_seconds},
         {"next_depth", p.next_depth},
         {"engines", engines},
         {"share", p.share},
         {"running", p.running},
         {"until", p.until},
         {"seeds",
          {{"lichess_offline", p.seeds.lichess_offline},
           {"databases", p.seeds.databases},
           {"repertoire", p.seeds.repertoire},
           {"tables", p.seeds.tables},
           {"explorer", p.seeds.explorer}}},
         {"repertoire", p.repertoire},
         {"created", p.created},
         {"modified", p.modified},
         {"tasks_done", p.tasks_done},
         {"engine_seconds", p.engine_seconds}};
}

void from_json(const nlohmann::json& j, AnalysisProject& p) {
    p.id   = j.at("id").get<std::string>();
    p.name = j.value("name", std::string());
    p.roots.clear();
    for (const auto& r : j.value("roots", nlohmann::json::array())) {
        ProjectRoot root;
        root.fen     = r.value("fen", std::string());
        root.moves   = r.value("moves", std::vector<std::string>());
        root.enabled = r.value("enabled", true);
        p.roots.push_back(std::move(root));
    }
    p.positions_only = j.value("positions_only", false);
    p.positions      = j.value("positions", std::vector<std::string>());
    p.preset         = presetOf(j.value("preset", std::string("custom")));
    if (const auto it = j.find("shape"); it != j.end() && it->is_object()) {
        auto& s              = p.shape;
        s.width              = it->value("width", s.width);
        s.alternatives_white = it->value("alternatives_white", s.alternatives_white);
        s.alternatives_black = it->value("alternatives_black", s.alternatives_black);
        s.preferred          = sideOf(it->value("preferred", std::string("none")));
        s.thematic           = it->value("thematic", std::vector<std::string>());
        s.lower_cp           = it->value("lower_cp", s.lower_cp);
        s.upper_cp           = it->value("upper_cp", s.upper_cp);
        s.max_plies          = it->value("max_plies", s.max_plies);
        s.line_plies         = it->value("line_plies", s.line_plies);
        s.false_alarm_plies  = it->value("false_alarm_plies", s.false_alarm_plies);
    }
    p.seconds     = j.value("seconds", p.seconds);
    p.depth       = j.value("depth", p.depth);
    p.max_seconds = j.value("max_seconds", p.max_seconds);
    p.next_depth  = j.value("next_depth", p.next_depth);
    p.engines.clear();
    for (const auto& e : j.value("engines", nlohmann::json::array())) {
        ProjectEngine engine;
        engine.name    = e.value("name", std::string());
        engine.copies  = std::clamp(e.value("copies", 1), 1, 256);
        engine.threads = std::clamp(e.value("threads", 1), 0, 1024);
        engine.hash    = std::clamp(e.value("hash", 64), 0, 1 << 20);
        if (!engine.name.empty()) p.engines.push_back(std::move(engine));
    }
    p.share   = std::clamp(j.value("share", 100), 1, 100);
    p.running = j.value("running", false);
    p.until   = j.value("until", int64_t{0});
    if (const auto it = j.find("seeds"); it != j.end() && it->is_object()) {
        p.seeds.lichess_offline = it->value("lichess_offline", true);
        p.seeds.databases       = it->value("databases", true);
        p.seeds.repertoire      = it->value("repertoire", true);
        p.seeds.tables          = it->value("tables", true);
        p.seeds.explorer        = it->value("explorer", false);
    }
    p.repertoire     = j.value("repertoire", std::string());
    p.created        = j.value("created", int64_t{0});
    p.modified       = j.value("modified", int64_t{0});
    p.tasks_done     = j.value("tasks_done", uint64_t{0});
    p.engine_seconds = j.value("engine_seconds", 0.0);
}

void applyPreset(AnalysisProject& p, ProjectPreset preset, int64_t now) {
    p.preset = preset;
    auto& s  = p.shape;
    switch (preset) {
        case ProjectPreset::Glance:
            p.seconds = 8, p.depth = 0, p.max_seconds = 20;
            s.width = 0.03, s.alternatives_white = s.alternatives_black = 3;
            p.until = now + 10 * 60;
            break;
        case ProjectPreset::Night:
            p.seconds = 15, p.depth = 0, p.max_seconds = 45;
            s.width = 0.06, s.alternatives_white = s.alternatives_black = 5;
            p.until = now + 8 * 3600;
            break;
        case ProjectPreset::Correspondence:
            p.seconds = 20, p.depth = 28, p.max_seconds = 60;
            s.width = 0.06, s.alternatives_white = s.alternatives_black = 6;
            p.until = 0;
            break;
        case ProjectPreset::Custom:
            break;
    }
    // The preferred side needs fewer of its own alternatives.
    if (s.preferred == study::PreferredSide::White) s.alternatives_white = std::max(2, s.alternatives_white - 2);
    if (s.preferred == study::PreferredSide::Black) s.alternatives_black = std::max(2, s.alternatives_black - 2);
}

std::vector<chess::Move> humanSeeds(const study::HumanMoves& humans, const chess::Board& board) {
    std::vector<std::pair<uint16_t, uint64_t>> moves = humans.moves;
    std::stable_sort(moves.begin(), moves.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::vector<chess::Move> out;
    for (const auto& [code, games] : moves) {
        if (out.size() >= HUMAN_MOVES || games < HUMAN_LEAST || games * 20 < humans.games) break;
        const chess::Move m(code);
        if (std::find(legal.begin(), legal.end(), m) != legal.end()) out.push_back(m);
    }
    return out;
}

std::vector<chess::Move> databaseSeeds(const study::TreeAnswer& answer, const chess::Board& board) {
    study::ScanBoard scan;
    if (!scan.setFen(board.getFen(), board.chess960())) return {};
    const bool white = board.sideToMove() == chess::Color::WHITE;
    struct Seed {
        chess::Move move;
        uint64_t games = 0;
        double rating  = 0;
    };
    std::vector<Seed> seeds;
    for (const auto& m : answer.moves) {
        if (m.code == study::TreeMove::END || m.stats.games < 3 || m.stats.games * 20 < answer.total.games) continue;
        const auto move = study::moveOfCode(board, scan, m.code);
        if (!move) continue;
        const auto rated = white ? m.stats.white_rated : m.stats.black_rated;
        const auto sum   = white ? m.stats.white_elo : m.stats.black_elo;
        seeds.push_back({*move, m.stats.games, rated > 0 ? static_cast<double>(sum) / static_cast<double>(rated) : 0});
    }
    std::stable_sort(seeds.begin(), seeds.end(), [](const Seed& a, const Seed& b) {
        return a.rating != b.rating ? a.rating > b.rating : a.games > b.games;
    });
    std::vector<chess::Move> out;
    for (const auto& s : seeds) {
        if (out.size() >= 5) break;
        out.push_back(s.move);
    }
    return out;
}

std::vector<chess::Board> projectRoots(const AnalysisProject& p) {
    std::vector<chess::Board> out;
    if (p.positions_only) {
        for (const auto& fen : p.positions) {
            try {
                out.emplace_back(fen);
            } catch (...) {
            }
        }
        return out;
    }
    for (const auto& r : p.roots) {
        if (!r.enabled) continue;
        try {
            chess::Board b = r.fen.empty() ? chess::Board() : chess::Board(r.fen);
            bool ok        = true;
            for (const auto& m : r.moves) {
                chess::Movelist legal;
                chess::movegen::legalmoves(legal, b);
                const auto move = chess::uci::uciToMove(b, m);
                if (std::find(legal.begin(), legal.end(), move) == legal.end()) {
                    ok = false;
                    break;
                }
                b.makeMove(move);
            }
            if (ok) out.push_back(b);
        } catch (...) {
        }
    }
    return out;
}

struct AnalysisProjects::TaskInfo {
    uint64_t id = 0;
    study::TaskKind kind = study::TaskKind::Analyse;
    std::size_t root     = 0;
    chess::Board root_board;
    std::vector<chess::Move> path;
    chess::Board board;
    uint64_t key = 0;
    std::vector<uint16_t> exclude;
    double cost  = 0;
    bool asked   = false;
    bool done    = false;
    bool infinite = false;
    int autoplay = 0;
    int spec     = -1;
    study::EdgeOrigin via = study::EdgeOrigin::Line;
};

struct AnalysisProjects::Running {
    std::unique_ptr<EngineWorkers> workers;
    std::vector<std::string> specs;  // the engines' names, by spec index
    std::vector<uint16_t> engine_ids;
    int copies = 0;
    std::map<uint64_t, TaskInfo> tasks;  // queued, running, and the current stage's done
    std::shared_ptr<const study::GraphValues> values;
    Clock::time_point values_at{};
    double values_cost = 0;
    bool dirty         = true;
    int stage          = 0;
    std::string stage_kind;
    std::vector<uint64_t> stage_tasks;
    double task_seconds = 20;
    bool locked         = false;
    std::vector<std::string> errors;
    Clock::time_point saved_at = Clock::now();
};

struct AnalysisProjects::Request {
    std::string id;
    std::size_t root = 0;
    std::vector<chess::Move> path;
    int kind  = 0;  // 0 analyse each position, 1 alternative, 2 autoplay, 3 infinite, 4 finish, 5 remove
    int plies = 0;
    uint64_t task = 0;
};

AnalysisProjects::AnalysisProjects(fs::path profile, Hooks hooks)
    : profile_(std::move(profile)), folder_(profile_ / "analysis-projects"), hooks_(std::move(hooks)) {
    load();
}

AnalysisProjects::~AnalysisProjects() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    std::map<std::string, std::unique_ptr<Running>> running;
    {
        std::lock_guard lock(mutex_);
        running.swap(running_);
    }
    running.clear();  // the engines quit
}

void AnalysisProjects::start() {
    if (!thread_.joinable()) thread_ = std::thread([this] { loop(); });
}

void AnalysisProjects::load() {
    std::error_code ec;
    if (!fs::is_directory(folder_, ec)) return;
    for (const auto& entry : fs::directory_iterator(folder_, ec)) {
        if (entry.path().extension() != ".json") continue;
        const auto json = readProfileJson(entry.path());
        if (!json) continue;
        try {
            projects_.push_back(json->get<AnalysisProject>());
        } catch (const std::exception&) {
            sayUnreadableFile(entry.path());
        }
    }
    std::sort(projects_.begin(), projects_.end(),
              [](const AnalysisProject& a, const AnalysisProject& b) { return a.created < b.created; });
}

void AnalysisProjects::save(const AnalysisProject& p) {
    std::error_code ec;
    fs::create_directories(folder_, ec);
    (void)writeJson(folder_ / (p.id + ".json"), nlohmann::json(p));
}

std::vector<AnalysisProject> AnalysisProjects::projects() const {
    std::lock_guard lock(mutex_);
    return projects_;
}

std::optional<AnalysisProject> AnalysisProjects::project(const std::string& id) const {
    std::lock_guard lock(mutex_);
    for (const auto& p : projects_)
        if (p.id == id) return p;
    return std::nullopt;
}

std::string AnalysisProjects::create(AnalysisProject p) {
    static std::mt19937_64 random{std::random_device{}()};
    const auto now = nowSeconds();
    char id[40];
    std::snprintf(id, sizeof id, "p%lld-%04x", static_cast<long long>(now), static_cast<unsigned>(random() & 0xffff));
    p.id      = id;
    p.created = p.modified = now;
    {
        std::lock_guard lock(mutex_);
        projects_.push_back(p);
    }
    save(p);
    return p.id;
}

void AnalysisProjects::update(const AnalysisProject& p) {
    AnalysisProject changed = p;
    changed.modified        = nowSeconds();
    {
        std::lock_guard lock(mutex_);
        for (auto& q : projects_)
            if (q.id == p.id) q = changed;
        // The tasks waiting were made with the settings before: dropped, the next ones made with these.
        if (const auto it = running_.find(p.id); it != running_.end()) {
            auto& r = *it->second;
            r.dirty = true;
            if (r.workers) {
                std::set<uint64_t> busy;
                for (const auto& w : r.workers->states())
                    if (w.task) busy.insert(w.task);
                r.workers->clearQueue();
                for (auto t = r.tasks.begin(); t != r.tasks.end();)
                    t = !t->second.done && !busy.count(t->first) ? r.tasks.erase(t) : std::next(t);
            }
        }
    }
    save(changed);
}

void AnalysisProjects::remove(const std::string& id) {
    std::unique_ptr<Running> gone;
    {
        std::lock_guard lock(mutex_);
        projects_.erase(std::remove_if(projects_.begin(), projects_.end(),
                                       [&](const AnalysisProject& p) { return p.id == id; }),
                        projects_.end());
        if (const auto it = running_.find(id); it != running_.end()) {
            gone = std::move(it->second);
            running_.erase(it);
        }
    }
    gone.reset();
    std::error_code ec;
    fs::remove(folder_ / (id + ".json"), ec);
}

void AnalysisProjects::setRunning(const std::string& id, bool on) {
    std::optional<AnalysisProject> changed;
    {
        std::lock_guard lock(mutex_);
        for (auto& p : projects_) {
            if (p.id != id || p.running == on) continue;
            p.running = on;
            if (on && p.until > 0 && p.until <= nowSeconds()) applyPreset(p, p.preset, nowSeconds());
            changed = p;
        }
    }
    if (changed) save(*changed);
}

bool AnalysisProjects::anyRunning() const {
    std::lock_guard lock(mutex_);
    return std::any_of(projects_.begin(), projects_.end(), [](const AnalysisProject& p) { return p.running; });
}

void AnalysisProjects::setAllowance(int threads) { allowance_ = std::max(0, threads); }

void AnalysisProjects::setLocked(std::vector<chess::Board> positions) {
    std::vector<uint64_t> keys;
    for (const auto& b : positions) keys.push_back(study::analysisKey(b));
    std::sort(keys.begin(), keys.end());
    std::lock_guard lock(mutex_);
    locked_keys_ = std::move(keys);
}

std::string AnalysisProjects::storeError() const {
    std::lock_guard lock(mutex_);
    return store_error_;
}

void AnalysisProjects::openStore() {
    if (store_ready_ || !store_error_.empty()) return;
    try {
        store_       = std::make_unique<study::AnalysisStore>(profile_ / "kept-analyses");
        store_ready_ = true;
    } catch (const std::exception& e) {
        std::lock_guard lock(mutex_);
        store_error_ = e.what();
    }
}

void AnalysisProjects::loop() {
    openStore();
    while (!stop_) {
        const auto began = Clock::now();
        step();
        while (!stop_ && Clock::now() - began < std::chrono::milliseconds(200))
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}

void AnalysisProjects::ensurePath(const chess::Board& root, const std::vector<chess::Move>& path,
                                  study::EdgeOrigin last) {
    chess::Board b = root;
    for (std::size_t i = 0; i < path.size(); ++i) {
        const auto key = study::analysisKey(b);
        bool has       = false;
        {
            auto held = store_->lock();
            if (const auto* n = store_->find(key)) has = n->edge(path[i].move()) != nullptr;
        }
        if (!has) (void)store_->addEdge(b, path[i], i + 1 == path.size() ? last : study::EdgeOrigin::Line);
        b.makeMove(path[i]);
    }
}

bool AnalysisProjects::settle(const chess::Board& board, const AnalysisProject& p) {
    if (auto exact = study::rulesResult(board)) {
        (void)store_->addSearch(board, *exact);
        return true;
    }
    if (p.seeds.tables && hooks_.tables) {
        if (auto exact = hooks_.tables(board)) {
            exact->engine = study::EXACT_ENGINE;
            exact->depth  = study::EXACT_DEPTH;
            (void)store_->addSearch(board, *exact);
            return true;
        }
    }
    return false;
}

uint64_t AnalysisProjects::submit(Running& r, const AnalysisProject& given, TaskInfo info) {
    EngineTask t;
    AnalysisProject p = given;  // its settings as they are now: changed since the step began, they count
    {
        std::lock_guard lock(mutex_);
        info.id = next_task_++;
        for (const auto& q : projects_)
            if (q.id == given.id) p = q;
    }
    t.id       = info.id;
    t.fen      = info.board.getFen();
    t.chess960 = info.board.chess960();
    t.spec     = info.spec;
    t.cost     = info.asked ? -1.0 - 1.0 / static_cast<double>(info.id) : info.cost;
    t.seconds  = p.seconds;
    t.depth    = p.depth;
    t.max_seconds = p.max_seconds;
    t.next_depth  = p.next_depth;
    t.infinite    = info.infinite;
    if (info.kind == study::TaskKind::Alternative) {
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, info.board);
        for (const auto& m : legal) {
            if (std::find(info.exclude.begin(), info.exclude.end(), m.move()) == info.exclude.end())
                t.searchmoves.push_back(chess::uci::moveToUci(m, info.board.chess960()));
        }
        if (t.searchmoves.empty()) return 0;
    }
    const auto id = info.id;
    {
        std::lock_guard lock(mutex_);
        r.stage_tasks.push_back(id);
        r.tasks.emplace(id, std::move(info));
    }
    r.workers->submit(std::move(t));
    return id;
}

void AnalysisProjects::refreshValues(Running& r, const AnalysisProject& p, bool force) {
    const auto now = Clock::now();
    if (!force) {
        if (!r.dirty && r.values) return;
        const auto wait = std::chrono::duration<double>(std::max(1.0, 5 * r.values_cost));
        if (r.values && now - r.values_at < wait) return;
    }
    std::vector<uint64_t> keys;
    for (const auto& b : projectRoots(p)) keys.push_back(study::analysisKey(b));
    std::shared_ptr<const study::GraphValues> values;
    {
        auto held = store_->lock();
        values    = std::make_shared<const study::GraphValues>(study::minimax(*store_, keys));
    }
    r.values_cost = std::chrono::duration<double>(Clock::now() - now).count();
    r.values_at   = Clock::now();
    r.dirty       = false;
    std::lock_guard lock(mutex_);
    r.values = std::move(values);
}

void AnalysisProjects::feed(Running& r, const AnalysisProject& p) {
    std::unordered_set<uint64_t> pending;
    std::size_t outstanding = 0;
    {
        std::lock_guard lock(mutex_);
        for (const auto& [id, t] : r.tasks) {
            if (t.done) continue;
            ++outstanding;
            pending.insert(t.kind == study::TaskKind::Alternative ? study::alternativeKey(t.key) : t.key);
        }
    }
    const std::size_t target = static_cast<std::size_t>(2 * std::max(1, r.copies));
    if (outstanding >= target) return;
    refreshValues(r, p, false);
    const auto roots = projectRoots(p);
    if (roots.empty()) return;

    std::vector<TaskInfo> fresh;
    if (p.positions_only) {
        auto held = store_->lock();
        for (std::size_t i = 0; i < roots.size() && fresh.size() + outstanding < target; ++i) {
            const auto key = study::analysisKey(roots[i]);
            if (pending.count(key)) continue;
            const auto* n = store_->find(key);
            if (n && n->best()) continue;
            TaskInfo t;
            t.root       = i;
            t.root_board = roots[i];
            t.board      = roots[i];
            t.key        = key;
            t.cost       = static_cast<double>(i);
            fresh.push_back(std::move(t));
        }
    } else {
        study::WishOptions opt;
        opt.shape   = p.shape;
        opt.limit   = target * 2;
        opt.pending = &pending;
        if (p.seeds.lichess_offline && hooks_.offline) opt.provisional = hooks_.offline;
        opt.engines = r.engine_ids;
        std::vector<study::TaskWish> wished;
        {
            auto held = store_->lock();
            static const study::GraphValues none;
            wished = study::wishes(*store_, roots, r.values ? *r.values : none, opt);
        }
        for (auto& w : wished) {
            if (fresh.size() + outstanding >= target) break;
            TaskInfo t;
            t.kind       = w.kind;
            t.root       = w.root;
            t.root_board = roots[w.root];
            t.path       = std::move(w.path);
            t.board      = w.board;
            t.key        = w.key;
            t.exclude    = std::move(w.exclude);
            t.cost       = w.cost;
            t.via        = w.via;
            if (w.engine) {
                for (std::size_t s = 0; s < r.engine_ids.size(); ++s)
                    if (r.engine_ids[s] == w.engine) t.spec = static_cast<int>(s);
                if (t.spec < 0) continue;
            }
            fresh.push_back(std::move(t));
        }
    }
    if (fresh.empty()) return;
    // A new stage when the queue ran dry, or the stage's tasks fill the window's grid.
    if (outstanding == 0 || r.stage_tasks.size() >= 60) {
        std::lock_guard lock(mutex_);
        ++r.stage;
        r.stage_tasks.clear();
        for (auto it = r.tasks.begin(); it != r.tasks.end();) it = it->second.done ? r.tasks.erase(it) : std::next(it);
        const auto alternatives = std::count_if(fresh.begin(), fresh.end(), [](const TaskInfo& t) {
            return t.kind == study::TaskKind::Alternative;
        });
        r.stage_kind = 2 * alternatives > static_cast<long>(fresh.size()) ? "alternatives" : "lines";
    }
    for (auto& t : fresh) {
        if (t.kind == study::TaskKind::Analyse && t.spec < 0) {
            ensurePath(t.root_board, t.path, t.via);
            if (settle(t.board, p)) {
                r.dirty = true;
                continue;
            }
        }
        (void)submit(r, p, std::move(t));
    }
}

void AnalysisProjects::integrate(Running& r, const AnalysisProject& p, const EngineAnswer& answer) {
    TaskInfo info;
    {
        std::lock_guard lock(mutex_);
        const auto it = r.tasks.find(answer.task);
        if (it == r.tasks.end()) return;
        it->second.done = true;
        info            = it->second;
    }
    ensurePath(info.root_board, info.path, info.via);
    r.dirty = true;
    if (!answer.ok) {
        if (answer.bestmove == "(none)") (void)settle(info.board, p);
        return;
    }
    const auto s = searchOf(answer, info.board);
    if (!s.ok) return;
    study::EngineSearch es;
    es.engine   = store_->engineId(answer.engine);
    es.depth    = static_cast<uint16_t>(std::clamp(s.depth, 0, 250));
    es.seldepth = static_cast<uint16_t>(std::clamp(s.seldepth, 0, 1000));
    es.cp       = s.cp;
    es.mate     = static_cast<int16_t>(s.mate);
    es.wdl      = s.wdl;
    es.millis   = static_cast<uint32_t>(std::max<int64_t>(0, answer.millis));
    es.nodes    = s.nodes;
    es.at       = nowSeconds();
    for (const auto& m : s.pv) {
        if (es.pv.size() >= study::PV_KEPT) break;
        es.pv.push_back(m.move());
    }
    const auto add_line = [&](const chess::Board& from, int beyond) {
        chess::Board b = from;
        for (std::size_t i = 0; i < s.pv.size() && static_cast<int>(i) <= beyond; ++i) {
            if (i > 0) (void)store_->addEdge(b, s.pv[i], study::EdgeOrigin::Line);
            b.makeMove(s.pv[i]);
        }
    };
    if (info.kind == study::TaskKind::Analyse) {
        bool first = true;
        {
            auto held = store_->lock();
            if (const auto* n = store_->find(info.key)) first = n->searches.empty();
        }
        (void)store_->addSearch(info.board, es);
        if (p.positions_only) return;
        (void)store_->addEdge(info.board, s.pv.front(), study::EdgeOrigin::Best);
        add_line(info.board, p.shape.line_plies);
        if (first && hooks_.seeds) {
            for (const auto& [move, origin] : hooks_.seeds(info.board, p)) (void)store_->addEdge(info.board, move, origin);
        }
        if (first && p.seeds.explorer)
            if (const auto humans = store_->humans(info.key))
                for (const auto& m : humanSeeds(*humans, info.board))
                    (void)store_->addEdge(info.board, m, study::EdgeOrigin::Humans);
        if (info.autoplay > 0) {
            TaskInfo next   = info;
            next.done       = false;
            next.path.push_back(s.pv.front());
            next.board.makeMove(s.pv.front());
            next.key        = study::analysisKey(next.board);
            next.autoplay   = info.autoplay - 1;
            next.via        = study::EdgeOrigin::Best;
            if (!settle(next.board, p)) (void)submit(r, p, std::move(next));
        }
    } else {
        const auto move = s.pv.front().move();
        if (std::find(info.exclude.begin(), info.exclude.end(), move) != info.exclude.end()) return;
        (void)store_->addEdge(info.board, s.pv.front(), study::EdgeOrigin::Alternative, &es);
        // An alternative better than the best known: its line followed at once, a false alarm or a find.
        double best = -1;
        {
            std::lock_guard lock(mutex_);
            if (r.values)
                if (const auto it = r.values->find(info.key); it != r.values->end() && it->second.known)
                    best = it->second.score;
        }
        const bool alarm = best >= 0 && study::expectedScore(es) > best + 0.005 && p.shape.false_alarm_plies > 0;
        add_line(info.board, alarm ? p.shape.false_alarm_plies : p.shape.line_plies);
    }
    std::lock_guard lock(mutex_);
    r.task_seconds = 0.9 * r.task_seconds + 0.1 * (static_cast<double>(answer.millis) / 1000.0);
    for (auto& q : projects_) {
        if (q.id != p.id) continue;
        ++q.tasks_done;
        q.engine_seconds += static_cast<double>(answer.millis) / 1000.0;
    }
}

void AnalysisProjects::request(const std::string& id, std::size_t root, const std::vector<chess::Move>& path, int kind,
                               int plies) {
    setRunning(id, true);
    std::lock_guard lock(mutex_);
    requests_.push_back(Request{id, root, path, kind, plies, 0});
}

void AnalysisProjects::analyse(const std::string& id, std::size_t root, const std::vector<chess::Move>& path) {
    request(id, root, path, 0, 0);
}
void AnalysisProjects::alternative(const std::string& id, std::size_t root, const std::vector<chess::Move>& path) {
    request(id, root, path, 1, 0);
}
void AnalysisProjects::autoplay(const std::string& id, std::size_t root, const std::vector<chess::Move>& path,
                                int plies) {
    request(id, root, path, 2, plies);
}
void AnalysisProjects::infinite(const std::string& id, std::size_t root, const std::vector<chess::Move>& path) {
    request(id, root, path, 3, 0);
}
void AnalysisProjects::finishTask(const std::string& id, uint64_t task) {
    std::lock_guard lock(mutex_);
    requests_.push_back(Request{id, 0, {}, 4, 0, task});
}
void AnalysisProjects::removeTask(const std::string& id, uint64_t task) {
    std::lock_guard lock(mutex_);
    requests_.push_back(Request{id, 0, {}, 5, 0, task});
}

void AnalysisProjects::markMove(const chess::Board& board, chess::Move move, study::EdgeMark mark) {
    if (!store()) return;
    (void)store_->markEdge(board, move, mark);
    std::lock_guard lock(mutex_);
    for (auto& [id, r] : running_) r->dirty = true;
}

bool AnalysisProjects::wantsHumans() const {
    std::lock_guard lock(mutex_);
    return std::any_of(projects_.begin(), projects_.end(),
                       [](const AnalysisProject& p) { return p.running && p.seeds.explorer && !p.positions_only; });
}

std::vector<chess::Board> AnalysisProjects::humanGaps(std::size_t at_most) const {
    std::vector<chess::Board> out;
    auto* st = store();
    if (!st || at_most == 0) return out;
    std::vector<chess::Board> roots;
    std::vector<uint64_t> locked;
    {
        std::lock_guard lock(mutex_);
        locked = locked_keys_;
        for (const auto& p : projects_) {
            if (!p.running || !p.seeds.explorer || p.positions_only) continue;
            if (const auto it = running_.find(p.id); it != running_.end() && it->second->locked) continue;
            for (auto& b : projectRoots(p)) roots.push_back(std::move(b));
        }
    }
    // Breadth first from the roots, through the moves people play whose positions the tree has reached.
    std::unordered_set<uint64_t> seen;
    std::deque<std::pair<chess::Board, int>> queue;
    for (auto& r : roots) queue.emplace_back(std::move(r), 0);
    while (!queue.empty() && out.size() < at_most) {
        auto [board, ply] = std::move(queue.front());
        queue.pop_front();
        const auto key = study::analysisKey(board);
        if (!seen.insert(key).second || std::binary_search(locked.begin(), locked.end(), key)) continue;
        const auto humans = st->humans(key);
        if (!humans) {
            out.push_back(board);
            continue;
        }
        if (ply >= HUMAN_PLIES) continue;
        for (const auto& m : humanSeeds(*humans, board)) {
            chess::Board next = board;
            next.makeMove(m);
            bool reached = false;
            {
                auto held = st->lock();
                reached   = st->find(study::analysisKey(next)) != nullptr;
            }
            if (reached) queue.emplace_back(std::move(next), ply + 1);
        }
    }
    return out;
}

bool AnalysisProjects::keepHumans(const chess::Board& board, const study::HumanMoves& humans) {
    auto* st = store();
    if (!st || !st->keepHumans(board, humans)) return false;
    // Where the tree has searched the position; else its first search adds them (integrate()).
    bool searched = false;
    {
        auto held     = st->lock();
        const auto* n = st->find(study::analysisKey(board));
        searched      = n && !n->searches.empty();
    }
    if (searched)
        for (const auto& m : humanSeeds(humans, board)) (void)st->addEdge(board, m, study::EdgeOrigin::Humans);
    std::lock_guard lock(mutex_);
    for (auto& [id, r] : running_) r->dirty = true;
    return true;
}

void AnalysisProjects::markPosition(const chess::Board& board, study::PositionMark mark, std::string note) {
    if (!store()) return;
    (void)store_->markPosition(board, mark, std::move(note));
}

void AnalysisProjects::step() {
    if (!store_ready_) {
        openStore();
        if (!store_ready_) return;
    }
    std::vector<AnalysisProject> projects;
    std::vector<uint64_t> locked;
    std::vector<Request> requests;
    {
        std::lock_guard lock(mutex_);
        projects = projects_;
        locked   = locked_keys_;
        requests.swap(requests_);
    }
    const auto now = nowSeconds();
    // A preset's end.
    for (auto& p : projects) {
        if (p.running && p.until > 0 && now >= p.until) {
            setRunning(p.id, false);
            p.running = false;
        }
    }
    // The running set: engines started for the projects that run, stopped for the others.
    std::vector<std::unique_ptr<Running>> stopped;
    {
        std::lock_guard lock(mutex_);
        for (auto it = running_.begin(); it != running_.end();) {
            const auto p = std::find_if(projects.begin(), projects.end(),
                                        [&](const AnalysisProject& q) { return q.id == it->first; });
            if (p == projects.end() || !p->running) {
                stopped.push_back(std::move(it->second));
                it = running_.erase(it);
            } else {
                ++it;
            }
        }
    }
    stopped.clear();
    int shares = 0;
    for (const auto& p : projects)
        if (p.running) shares += std::max(1, p.share);
    int used = 0;
    for (const auto& p : projects) {
        if (!p.running) continue;
        Running* r = nullptr;
        {
            std::lock_guard lock(mutex_);
            auto& slot = running_[p.id];
            if (!slot) slot = std::make_unique<Running>();
            r = slot.get();
        }
        if (!r->workers) {
            std::vector<ProjectEngineSpec> specs;
            r->errors.clear();
            for (const auto& e : p.engines) {
                const auto entry = hooks_.engine ? hooks_.engine(e.name) : std::nullopt;
                if (!entry) {
                    r->errors.push_back(e.name);
                    continue;
                }
                ProjectEngineSpec s;
                s.entry   = *entry;
                s.copies  = std::max(1, e.copies);
                s.threads = std::max(1, e.threads);
                s.hash    = e.hash;
                s.gpu     = searchesOnGpu(*entry);
                specs.push_back(std::move(s));
            }
            if (specs.empty()) continue;
            r->copies = 0;
            r->specs.clear();
            r->engine_ids.clear();
            for (const auto& s : specs) {
                r->copies += s.copies;
                r->specs.push_back(s.entry.name);
                r->engine_ids.push_back(store_->engineId(s.entry.name));
            }
            r->workers = std::make_unique<EngineWorkers>(std::move(specs));
        }
        // Fair play: a game in progress whose position the tree reaches.
        bool lock_now = false;
        if (!locked.empty()) {
            std::lock_guard lock(mutex_);
            if (r->values)
                for (const auto key : locked)
                    if (r->values->count(key)) lock_now = true;
            if (!lock_now)
                for (const auto& b : projectRoots(p))
                    if (std::binary_search(locked.begin(), locked.end(), study::analysisKey(b))) lock_now = true;
        }
        r->locked       = lock_now;
        const int allow = lock_now ? 0
                                   : (allowance_ > 0 ? std::max(1, allowance_ * std::max(1, p.share) / std::max(1, shares))
                                                     : 0);
        r->workers->setAllowance(allow);
        for (auto& a : r->workers->take()) integrate(*r, p, a);
        for (const auto& q : requests) {
            if (q.id != p.id) continue;
            if (q.kind == 4) {
                r->workers->finish(q.task);
                continue;
            }
            if (q.kind == 5) {
                r->workers->remove(q.task);
                std::lock_guard lock(mutex_);
                if (const auto it = r->tasks.find(q.task); it != r->tasks.end()) it->second.done = true;
                continue;
            }
            const auto roots = projectRoots(p);
            if (q.root >= roots.size()) continue;
            chess::Board b = roots[q.root];
            std::vector<chess::Move> path;
            const auto ask = [&](chess::Board board, std::vector<chess::Move> at, study::TaskKind kind) {
                TaskInfo t;
                t.kind       = kind;
                t.root       = q.root;
                t.root_board = roots[q.root];
                t.path       = std::move(at);
                t.board      = board;
                t.key        = study::analysisKey(board);
                t.asked      = true;
                t.via        = study::EdgeOrigin::User;
                t.autoplay   = q.kind == 2 ? q.plies : 0;
                t.infinite   = q.kind == 3;
                if (kind == study::TaskKind::Alternative) {
                    auto held = store_->lock();
                    if (const auto* n = store_->find(t.key))
                        for (const auto& e : n->edges) t.exclude.push_back(e.move);
                }
                ensurePath(t.root_board, t.path, study::EdgeOrigin::User);
                if (kind == study::TaskKind::Analyse && settle(board, p)) return;
                (void)submit(*r, p, std::move(t));
            };
            if (q.kind == 0) {
                // Each position of the line not analysed yet, the last first.
                std::vector<std::pair<chess::Board, std::vector<chess::Move>>> positions{{b, path}};
                for (const auto& m : q.path) {
                    b.makeMove(m);
                    path.push_back(m);
                    positions.emplace_back(b, path);
                }
                for (auto it = positions.rbegin(); it != positions.rend(); ++it) {
                    bool known = false;
                    {
                        auto held = store_->lock();
                        if (const auto* n = store_->find(study::analysisKey(it->first))) known = n->best() != nullptr;
                    }
                    if (!known || it == positions.rbegin()) ask(it->first, it->second, study::TaskKind::Analyse);
                }
            } else {
                for (const auto& m : q.path) b.makeMove(m);
                ask(b, q.path, q.kind == 1 ? study::TaskKind::Alternative : study::TaskKind::Analyse);
            }
        }
        if (!lock_now) feed(*r, p);
        used += r->workers->threadsWanted();
        if (Clock::now() - r->saved_at > std::chrono::seconds(60)) {
            r->saved_at = Clock::now();
            if (const auto q = project(p.id)) save(*q);
        }
    }
    threads_used_ = used;
}

ProjectView AnalysisProjects::view(const std::string& id, std::size_t root, const std::vector<chess::Move>& path) const {
    ProjectView v;
    v.ready       = store_ready_;
    v.store_error = storeError();
    const auto p  = project(id);
    if (!p || !v.ready) return v;
    v.running = p->running;
    std::shared_ptr<const study::GraphValues> values;
    {
        std::lock_guard lock(mutex_);
        if (const auto it = running_.find(id); it != running_.end()) {
            const auto& r = *it->second;
            values        = r.values;
            v.locked      = r.locked;
            v.stage       = r.stage;
            v.stage_kind  = r.stage_kind;
            v.errors      = r.errors;
            std::set<uint64_t> busy;
            if (r.workers) {
                v.workers = r.workers->states();
                for (const auto& w : v.workers) {
                    if (w.task) busy.insert(w.task);
                    if (!w.error.empty()) v.errors.push_back(w.error);
                }
            }
            int left = 0;
            for (const auto task : r.stage_tasks) {
                const auto t = r.tasks.find(task);
                if (t == r.tasks.end()) continue;
                ProjectCell c;
                c.id = task;
                if (t->second.done)
                    c.state = ProjectCell::State::Done;
                else if (busy.count(task))
                    c.state = ProjectCell::State::Running, ++v.running_tasks;
                else if (t->second.asked)
                    c.state = ProjectCell::State::Asked, ++v.asked_tasks, ++left;
                else
                    c.state = ProjectCell::State::Waiting, ++v.waiting_tasks, ++left;
                v.cells.push_back(c);
            }
            for (const auto& [task, t] : r.tasks)  // asked tasks of earlier stages
                if (!t.done && t.asked &&
                    std::find(r.stage_tasks.begin(), r.stage_tasks.end(), task) == r.stage_tasks.end())
                    ++v.asked_tasks;
            const int searching    = std::max(1, static_cast<int>(busy.size()));
            v.stage_seconds_left   = (left + v.running_tasks * 0.5) * r.task_seconds / searching;
        }
    }
    if (v.locked) v.lock_reason = "locked";
    const auto roots = projectRoots(*p);
    if (root >= roots.size()) return v;
    chess::Board board = roots[root];
    for (const auto& m : path) board.makeMove(m);
    const auto key = study::analysisKey(board);
    static const study::GraphValues none;
    const auto& vals = values ? *values : none;
    auto held        = store_->lock();
    if (const auto it = vals.find(study::analysisKey(roots[0])); it != vals.end()) v.positions = it->second.positions;
    const auto* node = store_->find(key);
    if (const auto it = vals.find(key); it != vals.end() && it->second.known) {
        v.known = true;
        v.score = it->second.score;
        v.cp    = it->second.cp;
        v.mate  = it->second.mate;
        v.exact = it->second.exact;
    } else if (node && node->best()) {
        const auto* s = node->best();
        v.known       = true;
        v.score       = study::expectedScore(*s);
        v.cp          = s->cp;
        v.mate        = s->mate;
    }
    if (!node) return v;
    v.mark = node->mark;
    v.note = node->note;
    if (const auto* s = node->best()) v.wdl = {s->wdl[0], s->wdl[1], s->wdl[2]};
    const auto* stat = node->best();
    for (const auto& e : node->edges) {
        ProjectMove m;
        m.move   = chess::Move(e.move);
        m.san    = chess::uci::moveToSan(board, m.move);
        m.mark   = e.mark;
        m.origin = e.origin;
        const auto cit = vals.find(e.child);
        if (cit != vals.end() && cit->second.known) {
            m.known = true;
            m.score = 1.0 - cit->second.score;
            m.exact = cit->second.exact;
            throughMove(cit->second, m.cp, m.mate);
            m.positions = cit->second.positions;
        } else if (stat && !stat->pv.empty() && stat->pv.front() == e.move) {
            m.known = true;
            m.score = study::expectedScore(*stat);
            m.cp    = stat->cp;
            m.mate  = stat->mate;
        } else if (e.search) {
            m.known = true;
            m.score = study::expectedScore(*e.search);
            m.cp    = e.search->cp;
            m.mate  = e.search->mate;
        }
        if (const auto* child = store_->find(e.child)) {
            if (const auto* cs = child->best()) {
                m.here_cp    = -cs->cp;
                m.here_depth = cs->depth;
            }
            int lo = 1 << 30, hi = -(1 << 30);
            for (const auto& s : child->searches) {
                if (s.engine == study::EXACT_ENGINE) continue;
                m.engines.emplace_back(store_->engineNameLocked(s.engine), -s.cp);
                lo = std::min(lo, -s.cp);
                hi = std::max(hi, -s.cp);
            }
            m.disagree = m.engines.size() >= 2 && hi - lo > 25;
        }
        v.moves.push_back(std::move(m));
    }
    std::stable_sort(v.moves.begin(), v.moves.end(), [](const ProjectMove& a, const ProjectMove& b) {
        if (a.known != b.known) return a.known;
        return a.score > b.score;
    });
    if (!v.moves.empty() && v.moves.front().known) v.moves.front().best = true;
    chess::Board b = board;
    for (const auto& m : study::bestLine(*store_, vals, board, 24)) {
        v.best_line.push_back(chess::uci::moveToSan(b, m));
        b.makeMove(m);
    }
    v.deepest = static_cast<int>(path.size() + v.best_line.size());
    return v;
}

ProjectTaskDetail AnalysisProjects::task(const std::string& id, uint64_t task) const {
    ProjectTaskDetail d;
    std::lock_guard lock(mutex_);
    const auto it = running_.find(id);
    if (it == running_.end()) return d;
    const auto& r = *it->second;
    const auto t  = r.tasks.find(task);
    if (t == r.tasks.end()) return d;
    d.found = true;
    d.path  = t->second.path;
    d.board = t->second.board;
    d.asked = t->second.asked;
    d.done  = t->second.done;
    d.what  = t->second.kind == study::TaskKind::Alternative ? "alternative" : "analyse";
    if (r.workers) {
        for (const auto& w : r.workers->states()) {
            if (w.task != task) continue;
            d.running = true;
            d.engine  = w.engine;
            d.seconds = w.seconds;
            d.line    = w.line;
        }
    }
    return d;
}

std::vector<chess::Move> AnalysisProjects::bestLine(const std::string& id, const chess::Board& from, int plies) const {
    if (!store()) return {};
    std::shared_ptr<const study::GraphValues> values;
    {
        std::lock_guard lock(mutex_);
        if (const auto it = running_.find(id); it != running_.end()) values = it->second->values;
    }
    auto held = store_->lock();
    if (!values) {
        auto computed = study::minimax(*store_, {study::analysisKey(from)});
        return study::bestLine(*store_, computed, from, plies);
    }
    return study::bestLine(*store_, *values, from, plies);
}

}  // namespace fcg
