#include "quality_job.hpp"

#include <algorithm>

#include <fmt/include/fmt/format.h>

#include <study/background.hpp>
#include <study/imported_game.hpp>
#include <study/plays_like.hpp>

#include "board_text.hpp"
#include "move_quality.hpp"

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

int lastPass(int budget) { return 2 + std::clamp(budget, 0, QUALITY_BUDGETS - 1); }

std::optional<ReplayGame> gameOf(const QualityJob::Game& g) {
    if (!g.snapshot || g.id >= g.snapshot->games()) return std::nullopt;
    std::string error;
    auto game = readPgnGame(study::importedPgn(g.snapshot->game(g.id)), error);
    if (!game || game->moves.empty()) return std::nullopt;
    return game;
}

// Whether `key` is new to `keys` (sorted): it is then added.
bool firstTime(std::vector<std::string>& keys, const std::string& key) {
    const auto it = std::lower_bound(keys.begin(), keys.end(), key);
    if (it != keys.end() && *it == key) return false;
    keys.insert(it, key);
    return true;
}

}  // namespace

int64_t qualityCeiling(int budget) { return passTime(lastPass(budget)); }

uint64_t qualityNodes(int budget) { return passNodes(lastPass(budget)); }

double qualitySecondsPerPosition(int budget) {
    double nodes = 0;
    for (int p = 0; p <= lastPass(budget); ++p) nodes += static_cast<double>(passNodes(p));
    return nodes / 1e6;  // a thousand nodes a millisecond
}

QualityJob::QualityJob(Setup setup, std::vector<Game> games) : setup_(std::move(setup)) {
    setup_.at_once      = std::max(1, setup_.at_once);
    setup_.processes    = std::max(1, setup_.processes);
    setup_.maia_threads = std::max(1, setup_.maia_threads);
    polled_             = Clock::now();
    add(std::move(games));
}

QualityJob::~QualityJob() { stop(); }

void QualityJob::add(std::vector<Game> games) {
    std::vector<Game> read;
    for (auto& g : games) {
        // Each side once (another place may give the other side of the same game), for its opponent's rating.
        int sides = 0;
        for (std::size_t side = 0; side < 2; ++side) {
            if (g.maia[side] &&
                !firstTime(known_read_, fmt::format("{} {} {}", g.key, side == 0 ? 'w' : 'b', g.opponent[side])))
                g.maia[side] = false;
            sides += g.maia[side] ? 1 : 0;
        }
        if (setup_.net && sides > 0) {
            to_read_count_ += sides;
            moves_to_read_ += static_cast<uint64_t>(sides) * (g.plies / 2);
            read.push_back(g);
        }
        if (g.review && firstTime(known_review_, g.key)) {
            ++to_review_count_;
            positions_to_search_ += g.plies + 1;
            to_review_.push_back(g);
        }
    }
    {
        std::lock_guard lock(mutex_);
        for (auto& g : read) to_read_.push_back(std::move(g));
    }
    startReaders();
}

void QualityJob::startReaders() {
    if (!setup_.net || stop_) return;
    {
        std::lock_guard lock(mutex_);
        if (to_read_.empty()) return;
    }
    if (readers_alive_ > 0) return;  // those running take them
    for (auto& t : readers_) t.join();
    readers_.clear();
    readers_alive_ = setup_.maia_threads;
    for (int i = 0; i < setup_.maia_threads; ++i) readers_.emplace_back([this] { readLoop(); });
}

void QualityJob::readLoop() {
    study::enterBackground();  // the lowest priority: a tournament beside it loses no time
    while (!stop_) {
        if (halt_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        Game g;
        {
            std::lock_guard lock(mutex_);
            if (to_read_.empty()) break;
            g = std::move(to_read_.front());
            to_read_.pop_front();
        }
        const auto game = gameOf(g);
        if (!game) {
            unread_ += (g.maia[0] ? 1 : 0) + (g.maia[1] ? 1 : 0);
            ++version_;
            continue;
        }
        std::vector<chess::Move> moves;
        moves.reserve(game->moves.size());
        for (const auto& m : game->moves) moves.push_back(m.move);
        const auto key   = reviewKey(*game);
        bool interrupted = false;
        for (std::size_t side = 0; side < 2 && !interrupted; ++side) {
            if (!g.maia[side]) continue;
            const auto sums = study::playsLikeSums(*setup_.net, moves, side == 0, g.opponent[side], &halt_);
            if (!sums) {
                interrupted = true;  // paused or stopped: this side again later
                break;
            }
            (void)keepPlaysLike(setup_.analyses, key, setup_.network, side == 0, g.opponent[side], *sums);
            g.maia[side] = false;
            ++read_;
            moves_read_ += static_cast<uint64_t>(sums->moves);
            ++version_;
        }
        if (interrupted) {
            std::lock_guard lock(mutex_);
            to_read_.push_front(std::move(g));
        }
    }
    --readers_alive_;
}

void QualityJob::poll(bool hold, bool wait) {
    const auto now  = Clock::now();
    const double dt = std::chrono::duration<double>(now - polled_).count();
    polled_         = now;
    held_           = hold;
    halt_           = stop_ || paused_ || hold;
    if (readers_alive_ > 0 && !halt_) read_seconds_ += dt;
    if (!runs_.empty() && !halt_ && !wait) review_seconds_ += dt;
    if (readers_alive_ == 0 && !readers_.empty()) {
        for (auto& t : readers_) t.join();
        readers_.clear();
    }
    if (!halt_) startReaders();

    // The games under way: kept once their last pass is complete.
    const int passes = reviewPasses(qualityCeiling(setup_.budget));
    for (auto& r : runs_) {
        r.runner->setPaused(wait || paused_);
        (void)r.runner->state(r.state, r.version);
    }
    for (auto it = runs_.begin(); it != runs_.end();) {
        if (hold || stop_) {  // taken again later, from the start
            it->runner->stop();
            if (!stop_) to_review_.push_front(std::move(it->game));
            it = runs_.erase(it);
            continue;
        }
        if (it->state.running) {
            ++it;
            continue;
        }
        if (!it->state.error.empty()) {
            ++failed_;
            broken_ = true;  // its engine: the others would fail the same way
            std::lock_guard lock(mutex_);
            if (error_.empty()) error_ = it->state.error;
        } else if (it->state.settled.complete(it->replay.moves.size()) && it->state.settled.passes >= passes) {
            (void)saveReview(setup_.analyses, it->replay, it->state.settled);
            ++analysed_;
            positions_done_ += it->replay.moves.size() + 1;
        } else {
            ++failed_;
        }
        ++version_;
        it = runs_.erase(it);
    }
    if (hold || stop_ || paused_ || broken_) return;
    // "Plays like" first, the cheaper part: the engine waits for Maia-3's.
    if (setup_.net) {
        std::lock_guard lock(mutex_);
        if (!to_read_.empty() || readers_alive_ > 0) return;
    }
    while (static_cast<int>(runs_.size()) < setup_.at_once && !to_review_.empty()) {
        auto g = std::move(to_review_.front());
        to_review_.pop_front();
        auto game = gameOf(g);
        if (!game) {
            ++failed_;
            ++version_;
            continue;
        }
        ReviewRunner::Setup s;
        s.engine       = setup_.engine;
        s.settings     = setup_.settings;
        s.game         = *game;
        s.ceiling_ms   = qualityCeiling(setup_.budget);
        s.known        = setup_.known;
        s.reproducible = true;
        s.processes    = setup_.processes;
        if (setup_.second_lines) s.second_line = setup_.second_lines(*game);
        // Resumed after the passes the same engine kept the same way (the Board's, stopped half way).
        for (const auto& r : loadReviews(setup_.analyses, *game))
            if (r.engine == setup_.engine.name && r.passes > 0 && r.complete(game->moves.size()) &&
                r.nodes == passNodes(r.passes - 1) && r.passes < passes)
                s.resume = r;
        Run run;
        run.game   = std::move(g);
        run.replay = std::move(*game);
        run.runner = std::make_unique<ReviewRunner>();
        run.runner->start(std::move(s));
        run.runner->setPaused(wait);
        (void)run.runner->state(run.state, run.version);
        runs_.push_back(std::move(run));
    }
}

void QualityJob::setPaused(bool paused) {
    paused_ = paused;
    halt_   = stop_ || paused_ || held_;
}

void QualityJob::stop() {
    stop_ = true;
    halt_ = true;
    for (auto& r : runs_) r.runner->stop();
    runs_.clear();
    for (auto& t : readers_) t.join();
    readers_.clear();
}

QualityJob::Progress QualityJob::progress() const {
    Progress p;
    p.read           = read_;
    p.unread         = unread_;
    p.to_read        = to_read_count_;
    p.analysed       = analysed_;
    p.failed         = failed_;
    p.to_analyse     = to_review_count_;
    const int passes = reviewPasses(qualityCeiling(setup_.budget));
    for (const auto& r : runs_) {
        const auto n = std::max<std::size_t>(1, r.state.done.size());
        const auto searched =
            static_cast<double>(std::count(r.state.done.begin(), r.state.done.end(), true)) / static_cast<double>(n);
        p.under_way += std::clamp((static_cast<double>(r.state.pass) + searched) / std::max(1, passes), 0.0, 1.0);
    }
    {
        std::lock_guard lock(mutex_);
        p.error = error_;
    }
    p.reading = readers_alive_ > 0;
    p.paused  = paused_;
    p.held    = held_;
    p.version = version_;
    // The time left: each part's pace as measured once it did some, else as estimated (study.md's Maia-3, a thousand
    // nodes a millisecond for the engine).
    if (setup_.net) {
        const auto done      = moves_read_.load();
        const double left    = static_cast<double>(moves_to_read_ > done ? moves_to_read_ - done : 0);
        const double per_one = done > 0 && read_seconds_ > 2
                                   ? read_seconds_ / static_cast<double>(done)
                                   : MAIA_SECONDS_PER_MOVE / static_cast<double>(setup_.maia_threads);
        if (!p.readDone()) p.seconds_left += left * per_one;
    }
    {
        const double left =
            std::max(0.0, static_cast<double>(positions_to_search_) - static_cast<double>(positions_done_));
        const double per_one =
            positions_done_ > 0 && review_seconds_ > 2
                ? review_seconds_ / static_cast<double>(positions_done_)
                : qualitySecondsPerPosition(setup_.budget) / static_cast<double>(setup_.processes * setup_.at_once);
        p.seconds_left += left * per_one;
    }
    return p;
}

bool QualityJob::done() const { return runs_.empty() && progress().done(); }

int QualityJob::threads() const {
    int n = readers_alive_;
    for (const auto& r : runs_) n += r.runner->threads();
    return n;
}

}  // namespace fcg
