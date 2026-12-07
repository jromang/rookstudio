#include "game_queue.hpp"

#include <algorithm>

#include <fmt/include/fmt/format.h>

#include "game_analysis.hpp"
#include "storage.hpp"

namespace fcg {

namespace {

const char* stateName(QueueGame::State s) {
    switch (s) {
        case QueueGame::State::Running:  // a game being reviewed when the program stopped: again from its passes kept
        case QueueGame::State::Waiting:
            return "waiting";
        case QueueGame::State::Done:
            return "done";
        case QueueGame::State::Skipped:
            return "skipped";
        case QueueGame::State::Failed:
            return "failed";
    }
    return "waiting";
}

QueueGame::State stateOf(const std::string& s) {
    if (s == "done") return QueueGame::State::Done;
    if (s == "skipped") return QueueGame::State::Skipped;
    if (s == "failed") return QueueGame::State::Failed;
    return QueueGame::State::Waiting;
}

}  // namespace

void to_json(nlohmann::json& j, const QueueGame& g) {
    j = {{"title", g.title},
         {"result", g.result},
         {"plies", g.plies},
         {"state", stateName(g.state)},
         {"written", g.written}};
    if (!g.folder.empty()) {
        j["folder"] = g.folder;
        j["id"]     = g.id;
    } else {
        j["pgn"] = g.pgn;
    }
    if (g.white) j["white"] = *g.white;
    if (g.black) j["black"] = *g.black;
    if (!g.error.empty()) j["error"] = g.error;
}

void from_json(const nlohmann::json& j, QueueGame& g) {
    g.title   = j.value("title", "");
    g.result  = j.value("result", "");
    g.plies   = j.value("plies", 0);
    g.folder  = j.value("folder", "");
    g.id      = j.value("id", 0u);
    g.pgn     = j.value("pgn", "");
    g.state   = stateOf(j.value("state", ""));
    g.written = j.value("written", false);
    g.error   = j.value("error", "");
    if (j.contains("white") && j["white"].is_number()) g.white = j["white"].get<double>();
    if (j.contains("black") && j["black"].is_number()) g.black = j["black"].get<double>();
}

void to_json(nlohmann::json& j, const GameQueue& q) {
    j = {{"id", q.id},           {"name", q.name},           {"budget", q.budget},   {"write", q.write},
         {"running", q.running}, {"versioned", q.versioned}, {"created", q.created}, {"games", q.games}};
}

void from_json(const nlohmann::json& j, GameQueue& q) {
    q.id        = j.value("id", "");
    q.name      = j.value("name", "");
    q.budget    = std::clamp(j.value("budget", 1), 0, QUEUE_BUDGETS - 1);
    q.write     = j.value("write", false);
    q.running   = j.value("running", true);
    q.versioned = j.value("versioned", false);
    q.created   = j.value("created", int64_t{0});
    q.games     = j.value("games", std::vector<QueueGame>{});
}

int queuePasses(int budget) { return 3 + std::clamp(budget, 0, QUEUE_BUDGETS - 1); }

int64_t queueCeiling(int budget) { return passTime(queuePasses(budget) - 1); }

uint64_t queueNodes(int budget) { return passNodes(queuePasses(budget) - 1); }

double queueSecondsLeft(const GameQueue& q, int at_once, int processes) {
    double per_position_ms = 0;
    for (int p = 0; p < queuePasses(q.budget); ++p) per_position_ms += static_cast<double>(passTime(p));
    double positions = 0;
    int games        = 0;
    for (const auto& g : q.games)
        if (g.state == QueueGame::State::Waiting || g.state == QueueGame::State::Running) {
            positions += g.plies + 1;
            ++games;
        }
    return positions * per_position_ms / 1000.0 / std::max(1, processes) / std::clamp(games, 1, std::max(1, at_once));
}

QueueCounts queueCounts(const GameQueue& q) {
    QueueCounts c;
    for (const auto& g : q.games) switch (g.state) {
            case QueueGame::State::Waiting:
                ++c.waiting;
                break;
            case QueueGame::State::Running:
                ++c.running;
                break;
            case QueueGame::State::Done:
                ++c.done;
                break;
            case QueueGame::State::Skipped:
                ++c.skipped;
                break;
            case QueueGame::State::Failed:
                ++c.failed;
                break;
        }
    return c;
}

std::optional<std::size_t> nextQueueGame(const GameQueue& q) {
    for (std::size_t i = 0; i < q.games.size(); ++i)
        if (q.games[i].state == QueueGame::State::Waiting) return i;
    return std::nullopt;
}

void skipQueueGame(GameQueue& q, std::size_t index) {
    if (index >= q.games.size()) return;
    auto& g = q.games[index];
    if (g.state == QueueGame::State::Waiting || g.state == QueueGame::State::Running)
        g.state = QueueGame::State::Skipped;
}

void restartQueueGame(GameQueue& q, std::size_t index) {
    if (index >= q.games.size()) return;
    auto g    = q.games[index];
    g.state   = QueueGame::State::Waiting;
    g.error   = {};
    g.written = false;
    q.games.erase(q.games.begin() + static_cast<std::ptrdiff_t>(index));
    // At the head of those waiting.
    const auto head = std::find_if(q.games.begin(), q.games.end(),
                                   [](const QueueGame& x) { return x.state == QueueGame::State::Waiting; });
    q.games.insert(head, std::move(g));
}

GameQueues::GameQueues(std::filesystem::path folder) : folder_(std::move(folder)) {
    std::error_code ec;
    for (std::filesystem::directory_iterator it(folder_, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() != ".json") continue;
        const auto j = readJson<nlohmann::json>(it->path());
        if (!j || !j->is_object()) continue;
        try {
            auto q = j->get<GameQueue>();
            if (!q.id.empty()) queues_.push_back(std::move(q));
        } catch (...) {
        }
    }
    std::sort(queues_.begin(), queues_.end(),
              [](const GameQueue& a, const GameQueue& b) { return a.created < b.created; });
}

GameQueue* GameQueues::find(const std::string& id) {
    for (auto& q : queues_)
        if (q.id == id) return &q;
    return nullptr;
}

std::string GameQueues::add(GameQueue q, int64_t now) {
    q.created = now;
    int n     = static_cast<int>(queues_.size());
    do q.id = fmt::format("queue-{}-{}", now, n++);
    while (find(q.id));
    queues_.push_back(q);
    save(q);
    return q.id;
}

void GameQueues::save(const GameQueue& q) {
    std::error_code ec;
    std::filesystem::create_directories(folder_, ec);
    (void)writeJson(folder_ / (q.id + ".json"), nlohmann::json(q));
}

void GameQueues::remove(const std::string& id) {
    std::error_code ec;
    std::filesystem::remove(folder_ / (id + ".json"), ec);
    std::erase_if(queues_, [&](const GameQueue& q) { return q.id == id; });
}

}  // namespace fcg
