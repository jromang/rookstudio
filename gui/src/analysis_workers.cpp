#include "analysis_workers.hpp"

#include <algorithm>
#include <thread>

#include <tour/engine_text.hpp>

#include "engine_client.hpp"
#include "engines.hpp"
#include "i18n.hpp"

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

bool startsWith(const std::string& line, std::string_view word) {
    return line.size() >= word.size() && line.compare(0, word.size(), word) == 0 &&
           (line.size() == word.size() || line[word.size()] == ' ');
}

}  // namespace

struct EngineWorkers::Worker {
    std::size_t index = 0;
    int spec          = 0;
    std::thread thread;
    // Under the workers' mutex:
    EngineWorkerState state;
    bool finish = false, remove = false;
};

EngineWorkers::EngineWorkers(std::vector<ProjectEngineSpec> specs) : specs_(std::move(specs)) {
    for (std::size_t s = 0; s < specs_.size(); ++s) {
        for (int c = 0; c < std::max(1, specs_[s].copies); ++c) {
            auto w          = std::make_unique<Worker>();
            w->index        = workers_.size();
            w->spec         = static_cast<int>(s);
            w->state.spec   = w->spec;
            w->state.engine = specs_[s].entry.name;
            workers_.push_back(std::move(w));
        }
    }
    for (auto& w : workers_) w->thread = std::thread([this, p = w.get()] { run(*p); });
}

EngineWorkers::~EngineWorkers() {
    stop_ = true;
    wake_.notify_all();
    for (auto& w : workers_)
        if (w->thread.joinable()) w->thread.join();
}

void EngineWorkers::submit(EngineTask task) {
    {
        std::lock_guard lock(mutex_);
        queue_.push_back(std::move(task));
    }
    wake_.notify_all();
}

std::vector<EngineAnswer> EngineWorkers::take() {
    std::lock_guard lock(mutex_);
    return std::exchange(answers_, {});
}

void EngineWorkers::setAllowance(int threads) {
    if (allowance_.exchange(std::max(0, threads)) != threads) wake_.notify_all();
}

void EngineWorkers::finish(uint64_t task) {
    std::lock_guard lock(mutex_);
    for (auto& w : workers_)
        if (w->state.task == task) w->finish = true;
}

void EngineWorkers::remove(uint64_t task) {
    std::lock_guard lock(mutex_);
    queue_.erase(std::remove_if(queue_.begin(), queue_.end(), [&](const EngineTask& t) { return t.id == task; }),
                 queue_.end());
    for (auto& w : workers_)
        if (w->state.task == task) w->remove = true;
}

void EngineWorkers::clearQueue() {
    std::lock_guard lock(mutex_);
    queue_.clear();
}

std::size_t EngineWorkers::queued() const {
    std::lock_guard lock(mutex_);
    return queue_.size();
}

std::vector<uint64_t> EngineWorkers::queuedIds() const {
    std::lock_guard lock(mutex_);
    std::vector<uint64_t> ids;
    for (const auto& t : queue_) ids.push_back(t.id);
    return ids;
}

std::vector<EngineWorkerState> EngineWorkers::states() const {
    std::lock_guard lock(mutex_);
    std::vector<EngineWorkerState> out;
    for (const auto& w : workers_) out.push_back(w->state);
    return out;
}

int EngineWorkers::threadsWanted() const {
    std::lock_guard lock(mutex_);
    int total = 0;
    for (const auto& w : workers_) {
        const auto& spec = specs_[static_cast<std::size_t>(w->spec)];
        if (!spec.gpu && w->state.task != 0) total += std::max(1, spec.threads);
    }
    return total;
}

void EngineWorkers::restart() {
    {
        std::lock_guard lock(mutex_);
        for (auto& w : workers_) w->state.error.clear();
    }
    wake_.notify_all();
}

bool EngineWorkers::allowed(const Worker& w) const {
    const int allowance = allowance_;
    if (allowance <= 0) return false;
    const auto& mine = specs_[static_cast<std::size_t>(w.spec)];
    if (mine.gpu) return true;
    int used = 0;
    for (const auto& o : workers_) {
        if (o.get() == &w) break;
        const auto& spec = specs_[static_cast<std::size_t>(o->spec)];
        if (!spec.gpu && o->state.error.empty()) used += std::max(1, spec.threads);
    }
    return used + std::max(1, mine.threads) <= allowance;
}

void EngineWorkers::run(Worker& w) {
    const auto& spec = specs_[static_cast<std::size_t>(w.spec)];
    EngineProcess process;
    bool started   = false;
    bool chess960  = false;
    int multipv    = 1;  // the MultiPV set
    std::vector<UciOptionInfo> options;
    const auto startup = spec.entry.start_timeout > 0
                             ? std::chrono::milliseconds(spec.entry.start_timeout * 1000LL)
                             : std::chrono::duration_cast<std::chrono::milliseconds>(ENGINE_STARTUP_TIME);

    // Reads the engine's lines until one starting with `word`, the others passed to `each`; false on the deadline,
    // the engine's end or the workers' stop (`stoppable`).
    const auto wait_for = [&](std::string_view word, Clock::time_point deadline, const auto& each, std::string* rest,
                              bool stoppable) {
        while (true) {
            for (auto& line : process.take()) {
                if (line.kind != EngineProcess::Line::Kind::Out) continue;
                if (startsWith(line.text, word)) {
                    if (rest) *rest = line.text.substr(std::min(line.text.size(), word.size() + 1));
                    return true;
                }
                each(line.text);
            }
            if (!process.running() || Clock::now() >= deadline || (stoppable && stop_)) return false;
            process.wait(std::chrono::milliseconds(20));
        }
    };
    const auto has = [&](const std::string& name) {
        return std::any_of(options.begin(), options.end(), [&](const auto& o) { return o.name == name; });
    };
    const auto set = [&](const std::string& name, const std::string& value) {
        if (has(name)) (void)process.send("setoption name " + name + " value " + value);
    };
    const auto ready = [&] {
        (void)process.send("isready");
        return wait_for("readyok", Clock::now() + startup, [](const std::string&) {}, nullptr, true);
    };
    const auto start = [&](std::string& error) {
        if (!process.start(engineLaunch(spec.entry), error)) return false;
        (void)process.send("uci");
        if (!wait_for(
                "uciok", Clock::now() + startup,
                [&](const std::string& line) {
                    if (auto o = parseUciOption(line)) options.push_back(std::move(*o));
                },
                nullptr, true)) {
            error = trf("{} does not answer uci: is it a UCI engine?", spec.entry.name);
            return false;
        }
        for (const auto& [name, value] : tour::forEngine(spec.entry.options)) {
            if (name == "Threads" || name == "Hash" || name == "MultiPV" || name == "UCI_AnalyseMode") continue;
            const auto it = std::find_if(options.begin(), options.end(), [&](const auto& o) { return o.name == name; });
            if (it == options.end() || it->type == "button") continue;
            set(name, value);
        }
        set("UCI_ShowWDL", "true");
        set("UCI_AnalyseMode", "true");
        if (spec.threads > 0) set("Threads", std::to_string(spec.threads));
        if (spec.hash > 0) set("Hash", std::to_string(spec.hash));
        set("MultiPV", "1");
        if (!ready()) {
            error = trf("{} does not answer isready.", spec.entry.name);
            return false;
        }
        (void)process.send("ucinewgame");
        return true;
    };

    while (!stop_) {
        EngineTask task;
        {
            std::unique_lock lock(mutex_);
            wake_.wait_for(lock, std::chrono::milliseconds(250), [&] { return stop_.load() || !queue_.empty(); });
            if (stop_) break;
            w.state.waiting = !allowed(w);
            if (w.state.waiting || !w.state.error.empty()) continue;
            auto best = queue_.end();
            for (auto it = queue_.begin(); it != queue_.end(); ++it) {
                if (it->spec >= 0 && it->spec != w.spec) continue;
                if (best == queue_.end() || it->cost < best->cost) best = it;
            }
            if (best == queue_.end()) continue;
            task = std::move(*best);
            queue_.erase(best);
            w.state.task    = task.id;
            w.state.seconds = 0;
            w.state.line    = {};
            w.finish = w.remove = false;
        }
        const auto give_back = [&](std::string error) {
            std::lock_guard lock(mutex_);
            if (!error.empty()) w.state.error = std::move(error);
            if (!w.remove) queue_.push_back(task);
            w.state.task = 0;
        };
        if (!started || !process.running()) {
            std::string error;
            options.clear();
            chess960 = false;
            multipv  = 1;
            if (!start(error)) {
                process.stop(std::chrono::milliseconds(200));
                started = false;
                give_back(trf("Cannot start {}: {}", spec.entry.name, error));
                wake_.notify_all();  // another worker may take it
                continue;
            }
            started = true;
        }
        if (task.chess960 != chess960 && has("UCI_Chess960")) {
            set("UCI_Chess960", task.chess960 ? "true" : "false");
            chess960 = task.chess960;
        }
        const int ranks = std::max(1, task.multipv);
        if (ranks != multipv) {
            set("MultiPV", std::to_string(ranks));
            multipv = ranks;
        }
        (void)process.send("position fen " + task.fen);
        std::string go;
        const bool managed = task.infinite || task.next_depth;
        if (managed)
            go = "go infinite";
        else if (task.depth > 0 && task.seconds > 0)
            go = "go depth " + std::to_string(task.depth) + " movetime " + std::to_string(task.seconds * 1000LL);
        else if (task.depth > 0)
            go = "go depth " + std::to_string(task.depth);
        else
            go = "go movetime " + std::to_string(std::max(1, task.seconds) * 1000LL);
        if (!task.searchmoves.empty()) {
            go += " searchmoves";
            for (const auto& m : task.searchmoves) go += " " + m;
        }
        (void)process.send(go);

        const auto begun = Clock::now();
        std::vector<AnalysisLine> seen;
        AnalysisLine exact;
        std::vector<AnalysisLine> exacts;  // each rank's
        int64_t reached   = 0;   // the deepest depth with an exact line
        int64_t at_time   = -1;  // the depth when the time ran out (next_depth)
        bool stopped      = false, interrupted = false, discard = false, got = false;
        Clock::time_point stop_deadline{};
        std::string rest;
        const auto halt = [&] {
            if (stopped) return;
            (void)process.send("stop");
            stopped       = true;
            stop_deadline = Clock::now() + std::chrono::seconds(10);
        };
        while (true) {
            got = wait_for(
                "bestmove", Clock::now() + std::chrono::milliseconds(50),
                [&](const std::string& line) {
                    if (!takeInfoLine(seen, line, ranks) || seen.empty()) return;
                    for (std::size_t r = 0; r < seen.size(); ++r) {
                        const auto& l = seen[r];
                        if (!l.score || l.pv.empty() || l.lowerbound || l.upperbound) continue;
                        if (exacts.size() <= r) exacts.resize(r + 1);
                        exacts[r] = l;
                    }
                    const auto& l = seen.front();
                    if (l.score && !l.pv.empty() && !l.lowerbound && !l.upperbound) {
                        exact   = l;
                        reached = std::max(reached, l.depth);
                    }
                },
                &rest, false);
            if (got || !process.running()) break;
            const double elapsed = std::chrono::duration<double>(Clock::now() - begun).count();
            bool finish = false, remove = false, allowed_now = true;
            {
                std::lock_guard lock(mutex_);
                w.state.seconds = elapsed;
                if (!seen.empty()) w.state.line = seen.front();
                finish      = w.finish;
                remove      = w.remove;
                allowed_now = allowed(w);
            }
            if (stop_ || remove || !allowed_now) {
                interrupted = !remove;
                discard     = true;
                halt();
            } else if (finish) {
                halt();
            } else if (managed && !task.infinite) {
                if (task.depth > 0 && reached >= task.depth) halt();
                // Once the time is out, the depth begun is finished; an engine that goes no deeper (a mate found,
                // a depth it does not pass) is stopped after as long again.
                if (elapsed >= task.seconds) {
                    if (at_time < 0) at_time = reached;
                    if (reached > at_time || elapsed >= 2.0 * std::max(1, task.seconds)) halt();
                }
                if (elapsed >= std::max(task.seconds, task.max_seconds)) halt();
            }
            if (stopped && Clock::now() >= stop_deadline) break;
        }
        const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - begun).count();
        if (!got) {
            // The engine ended, or gave no move after a stop: it is started again for the next task.
            process.stop(std::chrono::milliseconds(200));
            started = false;
            if (stop_) break;
            give_back(discard ? std::string() : trf("{} stopped answering.", spec.entry.name));
            continue;
        }
        if (discard) {
            std::lock_guard lock(mutex_);
            if (interrupted) queue_.push_back(task);
            w.state.task = 0;
            continue;
        }
        EngineAnswer answer;
        answer.task     = task.id;
        answer.spec     = w.spec;
        answer.engine   = spec.entry.name;
        answer.bestmove = rest.substr(0, rest.find(' '));
        answer.millis   = millis;
        if (ranks > 1)
            for (const auto& l : exacts)
                if (l.score && !l.pv.empty()) answer.lines.push_back(l);
        if (exact.score && !exact.pv.empty()) {
            answer.ok   = true;
            answer.line = exact;
        } else if (!seen.empty() && seen.front().score && !seen.front().pv.empty()) {
            answer.ok   = true;
            answer.line = seen.front();
        } else {
            answer.error = answer.bestmove == "(none)" ? "no legal move" : "no line";
        }
        std::lock_guard lock(mutex_);
        answers_.push_back(std::move(answer));
        w.state.task = 0;
    }
    if (started) process.stop(std::chrono::milliseconds(500));
}

EngineSearchOf searchOf(const EngineAnswer& answer, const chess::Board& board) {
    EngineSearchOf out;
    if (!answer.ok || !answer.line.score) return out;
    const auto& score = *answer.line.score;
    if (score.type == fastchess::ScoreType::MATE)
        out.mate = static_cast<int>(score.value);
    else
        out.cp = static_cast<int>(std::clamp<int64_t>(score.value, -30000, 30000));
    if (answer.line.wdl) {
        for (int i = 0; i < 3; ++i)
            out.wdl[static_cast<std::size_t>(i)] =
                static_cast<uint16_t>(std::clamp<int64_t>((*answer.line.wdl)[static_cast<std::size_t>(i)], 0, 1000));
    }
    out.depth    = static_cast<int>(answer.line.depth);
    out.seldepth = static_cast<int>(answer.line.seldepth);
    out.nodes    = answer.line.nodes;
    chess::Board b = board;
    for (const auto& text : answer.line.pv) {
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, b);
        const auto m = chess::uci::uciToMove(b, text);
        if (std::find(legal.begin(), legal.end(), m) == legal.end()) break;
        out.pv.push_back(m);
        b.makeMove(m);
    }
    out.ok = !out.pv.empty();
    return out;
}

}  // namespace fcg
