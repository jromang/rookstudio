#include "novelty_searches.hpp"

#include <algorithm>
#include <chrono>

#include <fmt/include/fmt/format.h>

#include <study/scan_board.hpp>

#include "i18n.hpp"
#include "profile_entries.hpp"
#include "storage.hpp"

namespace fs = std::filesystem;

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

int64_t nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

const char* stateName(NoveltyPosition::State s) {
    switch (s) {
        case NoveltyPosition::State::Done:
            return "done";
        case NoveltyPosition::State::Failed:
            return "failed";
        case NoveltyPosition::State::Waiting:
            break;
    }
    return "waiting";
}

NoveltyPosition::State stateOf(const std::string& s) {
    if (s == "done") return NoveltyPosition::State::Done;
    if (s == "failed") return NoveltyPosition::State::Failed;
    return NoveltyPosition::State::Waiting;
}

// A move of `board` from its UCI, none when it is not legal there.
std::optional<chess::Move> legalMove(const chess::Board& board, const std::string& uci) {
    try {
        const auto move = chess::uci::uciToMove(board, uci);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), move) != legal.end()) return move;
    } catch (...) {
    }
    return std::nullopt;
}

// An engine's line as a move of the search: its first move, its score, its depth, its line cut where it stops being
// legal.
std::optional<NoveltyMove> moveOfLine(const AnalysisLine& line, const chess::Board& board) {
    if (!line.score || line.pv.empty()) return std::nullopt;
    NoveltyMove m;
    chess::Board b = board;
    for (const auto& text : line.pv) {
        const auto move = legalMove(b, text);
        if (!move) break;
        m.pv.push_back(chess::uci::moveToUci(*move, b.chess960()));
        b.makeMove<false>(*move);
    }
    if (m.pv.empty()) return std::nullopt;
    m.uci = m.pv.front();
    if (line.score->type == fastchess::ScoreType::MATE)
        m.mate = static_cast<int>(line.score->value);
    else
        m.cp = static_cast<int>(std::clamp<int64_t>(line.score->value, -30000, 30000));
    m.depth = static_cast<int>(line.depth);
    return m;
}

// A line of the answer as the analyses' store keeps a search.
std::optional<study::EngineSearch> keptSearch(study::AnalysisStore& store, const EngineAnswer& answer,
                                              const AnalysisLine& line, const chess::Board& board) {
    EngineAnswer one = answer;
    one.line         = line;
    const auto s     = searchOf(one, board);
    if (!s.ok) return std::nullopt;
    study::EngineSearch es;
    es.engine   = store.engineId(answer.engine);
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
    return es;
}

}  // namespace

void to_json(nlohmann::json& j, const NoveltyMove& m) {
    j = {{"uci", m.uci}, {"cp", m.cp}, {"mate", m.mate}, {"depth", m.depth}, {"pv", m.pv}};
}

void from_json(const nlohmann::json& j, NoveltyMove& m) {
    m.uci   = j.value("uci", std::string());
    m.cp    = j.value("cp", 0);
    m.mate  = j.value("mate", 0);
    m.depth = j.value("depth", 0);
    m.pv    = j.value("pv", std::vector<std::string>());
}

void to_json(nlohmann::json& j, const NoveltyPosition& p) {
    j = {{"path", p.path},   {"state", stateName(p.state)}, {"millis", p.millis}, {"moves", p.moves},
         {"games", p.games}, {"played", p.played}};
    if (!p.error.empty()) j["error"] = p.error;
    if (p.lichess) j["lichess"] = {{"games", p.lichess_games}, {"played", p.lichess_played}};
    if (!p.deeper.empty()) j["deeper"] = p.deeper;
    if (!p.deepen.empty()) j["deepen"] = p.deepen;
}

void from_json(const nlohmann::json& j, NoveltyPosition& p) {
    p.path   = j.value("path", std::vector<std::string>());
    p.state  = stateOf(j.value("state", std::string()));
    p.error  = j.value("error", std::string());
    p.millis = j.value("millis", int64_t{0});
    p.moves  = j.value("moves", std::vector<NoveltyMove>());
    p.games  = j.value("games", uint64_t{0});
    p.played = j.value("played", std::vector<std::pair<std::string, uint64_t>>());
    if (const auto it = j.find("lichess"); it != j.end() && it->is_object()) {
        p.lichess        = true;
        p.lichess_games  = it->value("games", uint64_t{0});
        p.lichess_played = it->value("played", std::vector<std::pair<std::string, uint64_t>>());
    }
    p.deeper = j.value("deeper", std::vector<NoveltyMove>());
    p.deepen = j.value("deepen", std::vector<std::string>());
}

void to_json(nlohmann::json& j, const NoveltySearch& s) {
    j = {{"id", s.id},
         {"name", s.name},
         {"side", s.side == chess::Color::WHITE ? "white" : "black"},
         {"start_fen", s.start_fen},
         {"line", s.line},
         {"branch", s.branch},
         {"repertoire", s.repertoire},
         {"from_move", s.from_move},
         {"engine", s.engine},
         {"night", s.night},
         {"depth", s.depth},
         {"seconds", s.seconds},
         {"multipv", s.multipv},
         {"window_cp", s.window_cp},
         {"rare", s.rare},
         {"lichess", s.lichess},
         {"running", s.running},
         {"created", s.created},
         {"until", s.until},
         {"positions", s.positions}};
}

void from_json(const nlohmann::json& j, NoveltySearch& s) {
    s.id         = j.at("id").get<std::string>();
    s.name       = j.value("name", std::string());
    s.side       = j.value("side", std::string("white")) == "black" ? chess::Color::BLACK : chess::Color::WHITE;
    s.start_fen  = j.value("start_fen", std::string());
    s.line       = j.value("line", std::vector<std::string>());
    s.branch     = j.value("branch", false);
    s.repertoire = j.value("repertoire", std::string());
    s.from_move  = j.value("from_move", study::NOVELTY_FROM_MOVE);
    s.engine     = j.value("engine", std::string());
    s.night      = j.value("night", false);
    s.depth      = std::clamp(j.value("depth", study::NOVELTY_DEPTH), 1, 99);
    s.seconds    = std::clamp(j.value("seconds", 0), 0, 24 * 3600);
    s.multipv    = std::clamp(j.value("multipv", study::NOVELTY_MULTIPV), 1, 32);
    s.window_cp  = std::clamp(j.value("window_cp", study::NOVELTY_WINDOW_CP), 1, 1000);
    s.rare       = j.value("rare", study::NOVELTY_RARE);
    s.lichess    = j.value("lichess", false);
    s.running    = j.value("running", true);
    s.created    = j.value("created", int64_t{0});
    s.until      = j.value("until", int64_t{0});
    s.positions  = j.value("positions", std::vector<NoveltyPosition>());
}

chess::Board noveltyStart(const NoveltySearch& s) {
    if (s.start_fen.empty()) return chess::Board();
    try {
        return chess::Board(s.start_fen);
    } catch (...) {
        return chess::Board();
    }
}

chess::Board positionBoard(const NoveltySearch& s, const NoveltyPosition& p) {
    chess::Board b = noveltyStart(s);
    for (const auto& uci : p.path) {
        const auto move = legalMove(b, uci);
        if (!move) return noveltyStart(s);
        b.makeMove<false>(*move);
    }
    return b;
}

std::vector<NoveltyPosition> waitingPositions(const std::vector<study::NoveltySpot>& spots, const chess::Board& start) {
    std::vector<NoveltyPosition> out;
    for (const auto& spot : spots) {
        NoveltyPosition p;
        chess::Board b = start;
        for (const auto& m : spot.path) {
            p.path.push_back(chess::uci::moveToUci(m, b.chess960()));
            b.makeMove<false>(m);
        }
        out.push_back(std::move(p));
    }
    return out;
}

std::vector<study::SearchedMove> searchedMoves(const chess::Board& board, const NoveltyPosition& p) {
    std::vector<study::SearchedMove> out;
    for (const auto& m : p.moves)
        if (const auto move = legalMove(board, m.uci)) out.push_back({*move, m.cp, m.mate, m.depth});
    return out;
}

study::NoveltySources noveltySources(const chess::Board& board, const NoveltyPosition& p) {
    study::NoveltySources out;
    out.games = p.games;
    for (const auto& [uci, games] : p.played)
        if (const auto move = legalMove(board, uci)) out.moves.emplace_back(move->move(), games);
    if (p.lichess) {
        study::HumanMoves h;
        h.games = p.lichess_games;
        for (const auto& [uci, games] : p.lichess_played)
            if (const auto move = legalMove(board, uci)) h.moves.emplace_back(move->move(), games);
        out.lichess = std::move(h);
    }
    return out;
}

std::vector<study::NoveltyCandidate> positionCandidates(const NoveltySearch& s, const NoveltyPosition& p) {
    if (p.state != NoveltyPosition::State::Done) return {};
    const auto board = positionBoard(s, p);
    return study::noveltyCandidates(searchedMoves(board, p), noveltySources(board, p),
                                    study::NoveltyRules{s.window_cp, s.rare});
}

void startNight(NoveltySearch& s, int64_t now) {
    std::size_t waiting = 0;
    for (const auto& p : s.positions)
        if (p.state == NoveltyPosition::State::Waiting) ++waiting;
    s.seconds = study::nightSeconds(waiting > 0 ? waiting : s.positions.size());
    s.until   = now + study::NIGHT_SECONDS;
}

NoveltyCounts noveltyCounts(const NoveltySearch& s) {
    NoveltyCounts c;
    for (const auto& p : s.positions) {
        switch (p.state) {
            case NoveltyPosition::State::Waiting:
                ++c.waiting;
                break;
            case NoveltyPosition::State::Done:
                ++c.done;
                c.millis += p.millis;
                for (const auto& k : positionCandidates(s, p))
                    if (k.in_window) ++c.candidates;
                break;
            case NoveltyPosition::State::Failed:
                ++c.failed;
                break;
        }
    }
    return c;
}

double noveltySecondsLeft(const NoveltySearch& s) {
    const auto c         = noveltyCounts(s);
    const double average = c.done > 0 ? static_cast<double>(c.millis) / 1000.0 / static_cast<double>(c.done)
                           : s.night  ? static_cast<double>(s.seconds)
                                      : 60.0;
    return average * static_cast<double>(c.waiting);
}

// ---------------------------------------------------------------------------------------------------------------------
// The searches and their thread

struct NoveltySearches::Run {
    std::unique_ptr<EngineWorkers> workers;
    int threads   = 0;
    uint64_t task = 0;              // the task in flight, 0 none
    std::vector<std::string> path;  // its position's moves
    std::size_t position = 0;
    std::string deepening;  // the candidate it deepens (UCI), else empty
    study::NoveltyHold hold = study::NoveltyHold::None;
    Clock::time_point explorer_next{};
    int explorer_failures = 0;  // in a row: after three, not asked again until the search is resumed
};

namespace {

// A position whose games Lichess's explorer has not told yet (its search failed aside).
bool lacksLichess(const NoveltyPosition& p) { return p.state != NoveltyPosition::State::Failed && !p.lichess; }

}  // namespace

NoveltySearches::NoveltySearches(fs::path folder, Hooks hooks) : folder_(std::move(folder)), hooks_(std::move(hooks)) {
    load();
}

NoveltySearches::~NoveltySearches() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    std::map<std::string, std::unique_ptr<Run>> runs;
    {
        std::lock_guard lock(mutex_);
        runs.swap(runs_);
    }
    runs.clear();  // the engines quit
}

void NoveltySearches::start() {
    if (!thread_.joinable()) thread_ = std::thread([this] { loop(); });
}

void NoveltySearches::loop() {
    while (!stop_) {
        const auto began = Clock::now();
        step();
        while (!stop_ && Clock::now() - began < std::chrono::milliseconds(200))
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}

void NoveltySearches::load() {
    std::error_code ec;
    if (!fs::is_directory(folder_, ec)) return;
    for (const auto& entry : fs::directory_iterator(folder_, ec)) {
        if (entry.path().extension() != ".json") continue;
        const auto json = readProfileJson(entry.path());
        if (!json) continue;
        try {
            auto s = json->get<NoveltySearch>();
            if (!s.id.empty()) searches_.push_back(std::move(s));
        } catch (const std::exception&) {
            sayUnreadableFile(entry.path());
        }
    }
    std::sort(searches_.begin(), searches_.end(),
              [](const NoveltySearch& a, const NoveltySearch& b) { return a.created < b.created; });
}

void NoveltySearches::save(const NoveltySearch& s) {
    std::error_code ec;
    fs::create_directories(folder_, ec);
    (void)writeJson(folder_ / (s.id + ".json"), nlohmann::json(s));
}

void NoveltySearches::changed(const NoveltySearch& s) {
    save(s);
    ++version_;
}

std::vector<NoveltySearch> NoveltySearches::all() const {
    std::lock_guard lock(mutex_);
    return searches_;
}

std::optional<NoveltySearch> NoveltySearches::find(const std::string& id) const {
    std::lock_guard lock(mutex_);
    for (const auto& s : searches_)
        if (s.id == id) return s;
    return std::nullopt;
}

std::string NoveltySearches::add(NoveltySearch s, int64_t now) {
    s.created = now;
    if (s.night) startNight(s, now);
    {
        std::lock_guard lock(mutex_);
        int n            = static_cast<int>(searches_.size());
        const auto taken = [&](const std::string& id) {
            return std::any_of(searches_.begin(), searches_.end(), [&](const NoveltySearch& o) { return o.id == id; });
        };
        do s.id = fmt::format("novelty-{}-{}", now, n++);
        while (taken(s.id));
        searches_.push_back(s);
    }
    changed(s);
    return s.id;
}

void NoveltySearches::setRunning(const std::string& id, bool on) {
    std::optional<NoveltySearch> copy;
    {
        std::lock_guard lock(mutex_);
        for (auto& s : searches_) {
            if (s.id != id || s.running == on) continue;
            s.running = on;
            if (on) errors_.erase(id);
            const auto now = nowSeconds();
            if (on && s.night && s.until <= now) startNight(s, now);  // a night begun again
            copy = s;
        }
    }
    if (copy) changed(*copy);
}

void NoveltySearches::remove(const std::string& id) {
    std::unique_ptr<Run> gone;
    {
        std::lock_guard lock(mutex_);
        std::erase_if(searches_, [&](const NoveltySearch& s) { return s.id == id; });
        if (const auto it = runs_.find(id); it != runs_.end()) {
            gone = std::move(it->second);
            runs_.erase(it);
        }
    }
    gone.reset();
    std::error_code ec;
    fs::remove(folder_ / (id + ".json"), ec);
    ++version_;
}

void NoveltySearches::deepen(const std::string& id, std::size_t position, const std::string& uci) {
    std::optional<NoveltySearch> copy;
    {
        std::lock_guard lock(mutex_);
        for (auto& s : searches_) {
            if (s.id != id || position >= s.positions.size()) continue;
            auto& asked = s.positions[position].deepen;
            if (std::find(asked.begin(), asked.end(), uci) == asked.end()) asked.push_back(uci);
            if (!s.running && s.night && s.until <= nowSeconds()) s.until = 0;  // a candidate, not a night's work
            s.running = true;
            copy      = s;
        }
    }
    if (copy) changed(*copy);
}

bool NoveltySearches::anyRunning() const {
    std::lock_guard lock(mutex_);
    return std::any_of(searches_.begin(), searches_.end(), [](const NoveltySearch& s) { return s.running; });
}

void NoveltySearches::setAllowance(int threads) { allowance_ = std::max(0, threads); }

void NoveltySearches::setHold(bool live_game, std::vector<uint64_t> in_progress) {
    std::sort(in_progress.begin(), in_progress.end());
    std::lock_guard lock(mutex_);
    live_game_   = live_game;
    in_progress_ = std::move(in_progress);
}

NoveltySearches::Live NoveltySearches::live(const std::string& id) const {
    Live out;
    std::lock_guard lock(mutex_);
    if (const auto e = errors_.find(id); e != errors_.end()) out.error = e->second;
    const auto it = runs_.find(id);
    if (it == runs_.end()) return out;
    const auto& r = *it->second;
    out.hold      = r.hold;
    out.threads   = r.workers ? r.threads : 0;
    out.position  = r.position;
    out.deepening = r.deepening;
    if (r.workers && r.task != 0)
        for (const auto& w : r.workers->states()) {
            if (w.task != r.task) continue;
            out.searching = true;
            out.seconds   = w.seconds;
            out.depth     = static_cast<int>(w.line.depth);
        }
    return out;
}

void NoveltySearches::integrate(Run& r, const NoveltySearch& s, const EngineAnswer& answer) {
    std::string deepening;
    std::vector<std::string> path;
    {
        std::lock_guard lock(mutex_);  // live() reads them
        deepening = std::exchange(r.deepening, {});
        path      = r.path;
        r.task    = 0;
    }
    NoveltyPosition here;
    here.path        = path;
    const auto board = positionBoard(s, here);
    // What the answer tells, read before the search is changed: its moves, the games of the position.
    std::vector<NoveltyMove> moves;
    if (answer.ok) {
        const auto& lines = answer.lines.empty() ? std::vector<AnalysisLine>{answer.line} : answer.lines;
        for (const auto& l : lines)
            if (auto m = moveOfLine(l, board)) moves.push_back(std::move(*m));
    }
    uint64_t games = 0;
    std::vector<std::pair<std::string, uint64_t>> played;
    if (deepening.empty() && hooks_.games) {
        study::ScanBoard scan;
        if (scan.setFen(board.getFen(), board.chess960())) {
            try {
                if (const auto tree = hooks_.games(board)) {
                    games = tree->total.games;
                    for (const auto& m : tree->moves) {
                        if (m.code == study::TreeMove::END) continue;
                        if (const auto move = study::moveOfCode(board, scan, m.code))
                            played.emplace_back(chess::uci::moveToUci(*move, board.chess960()), m.stats.games);
                    }
                }
            } catch (...) {  // a tree that cannot be read counts no game
            }
        }
    }
    // Kept with the analyses: the position's search, each move with its own.
    if (auto* store = hooks_.store ? hooks_.store() : nullptr; store && answer.ok) {
        const auto& lines = answer.lines.empty() ? std::vector<AnalysisLine>{answer.line} : answer.lines;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const auto es = keptSearch(*store, answer, lines[i], board);
            if (!es || es->pv.empty()) continue;
            if (i == 0 && deepening.empty()) (void)store->addSearch(board, *es);
            (void)store->addEdge(board, chess::Move(es->pv.front()),
                                 i == 0 && deepening.empty() ? study::EdgeOrigin::Best : study::EdgeOrigin::Alternative,
                                 &*es);
        }
    }
    std::optional<NoveltySearch> copy;
    {
        std::lock_guard lock(mutex_);
        for (auto& c : searches_) {
            if (c.id != s.id) continue;
            auto it = std::find_if(c.positions.begin(), c.positions.end(),
                                   [&](const NoveltyPosition& p) { return p.path == path; });
            if (it == c.positions.end()) break;
            auto& p = *it;
            if (!deepening.empty()) {
                std::erase(p.deepen, deepening);
                if (!moves.empty() && moves.front().uci == deepening) {
                    std::erase_if(p.deeper, [&](const NoveltyMove& m) { return m.uci == deepening; });
                    p.deeper.push_back(moves.front());
                }
            } else if (answer.ok && !moves.empty()) {
                p.state = NoveltyPosition::State::Done;
                p.error.clear();
                p.millis = answer.millis;
                p.moves  = std::move(moves);
                p.games  = games;
                p.played = std::move(played);
            } else if (answer.bestmove == "(none)") {
                p.state  = NoveltyPosition::State::Done;  // the game is over there: no move to look for
                p.millis = answer.millis;
                p.moves.clear();
            } else {
                p.state = NoveltyPosition::State::Failed;
                p.error = answer.error.empty() ? std::string(TR("no line")) : answer.error;
            }
            copy = c;
        }
    }
    if (copy) changed(*copy);
}

bool NoveltySearches::explorerWanted(const NoveltySearch& s, int failures) const {
    return s.lichess && hooks_.explorer && hooks_.linked && failures < 3 && hooks_.linked() &&
           std::any_of(s.positions.begin(), s.positions.end(), lacksLichess);
}

void NoveltySearches::askExplorer(Run& r, const NoveltySearch& s) {
    // One position at a time, the next to be searched first: its games are known when its search ends.
    if (Clock::now() < r.explorer_next || !explorerWanted(s, r.explorer_failures)) return;
    const auto it    = std::find_if(s.positions.begin(), s.positions.end(), lacksLichess);
    const auto board = positionBoard(s, *it);
    std::string error;
    const auto answer = hooks_.explorer(board, error);
    if (!answer) {
        ++r.explorer_failures;
        r.explorer_next = Clock::now() + std::chrono::seconds(60);  // a minute's wait after a failure
        return;
    }
    r.explorer_failures = 0;
    r.explorer_next     = Clock::now() + std::chrono::seconds(1);  // a position a second at most
    std::optional<NoveltySearch> copy;
    {
        std::lock_guard lock(mutex_);
        for (auto& c : searches_) {
            if (c.id != s.id) continue;
            for (auto& p : c.positions) {
                if (p.path != it->path) continue;
                p.lichess       = true;
                p.lichess_games = answer->games;
                p.lichess_played.clear();
                for (const auto& [code, games] : answer->moves)
                    if (const auto move = legalMove(board, chess::uci::moveToUci(chess::Move(code), board.chess960())))
                        p.lichess_played.emplace_back(chess::uci::moveToUci(*move, board.chess960()), games);
            }
            copy = c;
        }
    }
    if (copy) changed(*copy);
}

void NoveltySearches::step() {
    std::vector<NoveltySearch> searches;
    bool live = false;
    std::vector<uint64_t> in_progress;
    {
        std::lock_guard lock(mutex_);
        searches    = searches_;
        live        = live_game_;
        in_progress = in_progress_;
    }
    const auto now = nowSeconds();
    // The night's end; a search with nothing left done (its positions searched, their games on Lichess told).
    for (auto& s : searches) {
        if (!s.running) continue;
        bool busy    = false;
        int failures = 0;
        {
            std::lock_guard lock(mutex_);
            if (const auto it = runs_.find(s.id); it != runs_.end()) {
                busy     = it->second->task != 0;
                failures = it->second->explorer_failures;
            }
        }
        const bool work = std::any_of(s.positions.begin(), s.positions.end(),
                                      [](const NoveltyPosition& p) {
                                          return p.state == NoveltyPosition::State::Waiting || !p.deepen.empty();
                                      }) ||
                          explorerWanted(s, failures);
        if ((s.until > 0 && now >= s.until) || (!work && !busy)) {
            setRunning(s.id, false);
            s.running = false;
        }
    }
    // The engines of the searches that no longer run stopped.
    std::vector<std::unique_ptr<Run>> stopped;
    {
        std::lock_guard lock(mutex_);
        for (auto it = runs_.begin(); it != runs_.end();) {
            const auto s = std::find_if(searches.begin(), searches.end(),
                                        [&](const NoveltySearch& o) { return o.id == it->first; });
            if (s == searches.end() || !s->running) {
                stopped.push_back(std::move(it->second));
                it = runs_.erase(it);
            } else {
                ++it;
            }
        }
    }
    stopped.clear();
    const int running = static_cast<int>(
        std::count_if(searches.begin(), searches.end(), [](const NoveltySearch& s) { return s.running; }));
    const int allowance = allowance_;
    const int share     = running > 0 && allowance > 0 ? std::max(1, allowance / running) : 0;
    int used            = 0;
    for (auto& s : searches) {
        if (!s.running) continue;
        Run* r = nullptr;
        {
            std::lock_guard lock(mutex_);
            auto& slot = runs_[s.id];
            if (!slot) slot = std::make_unique<Run>();
            r = slot.get();
        }
        // Fair play: nothing searched nor asked during a live game, nor while a game in progress is at one of its
        // positions.
        std::vector<uint64_t> keys;
        for (const auto& p : s.positions) keys.push_back(study::analysisKey(positionBoard(s, p)));
        const auto hold = study::noveltyHold(live, in_progress, keys);
        {
            std::lock_guard lock(mutex_);
            r->hold = hold;
        }
        const int allow = hold == study::NoveltyHold::None ? share : 0;
        if (r->workers) r->workers->setAllowance(allow);
        if (allow <= 0) continue;
        // Lichess's explorer, when its games are counted: the next position's before its search ends.
        askExplorer(*r, s);
        if (const auto now_s = find(s.id)) s = *now_s;
        const bool engine_work =
            r->task != 0 || std::any_of(s.positions.begin(), s.positions.end(), [](const NoveltyPosition& p) {
                return p.state == NoveltyPosition::State::Waiting || !p.deepen.empty();
            });
        if (!engine_work) continue;
        // The threads it may use changed: its engine started again with them, between two searches (a search given
        // back by the engine starts again).
        if (r->workers && r->threads != allow) {
            bool busy = false;
            for (const auto& w : r->workers->states()) busy = busy || w.task != 0;
            if (!busy) {
                std::unique_ptr<EngineWorkers> gone;
                {
                    std::lock_guard lock(mutex_);
                    gone    = std::move(r->workers);
                    r->task = 0;
                    r->deepening.clear();
                }
                gone.reset();  // its engine quits, the window not kept waiting
            }
        }
        // Its engine failing, or gone from the library, pauses it, and says why (R6: the others go on).
        const auto failed = [&](std::string why) {
            {
                std::lock_guard lock(mutex_);
                errors_[s.id] = std::move(why);
            }
            setRunning(s.id, false);
        };
        if (!r->workers) {
            const auto entry = hooks_.engine ? hooks_.engine(s.engine) : std::nullopt;
            if (!entry) {
                failed(trf("{} is not in the library", s.engine));
                continue;
            }
            ProjectEngineSpec spec;
            spec.entry   = *entry;
            spec.copies  = 1;
            spec.threads = allow;
            spec.hash    = std::clamp(64 * allow, 128, 1024);
            auto workers = std::make_unique<EngineWorkers>(std::vector<ProjectEngineSpec>{std::move(spec)});
            workers->setAllowance(allow);
            std::lock_guard lock(mutex_);
            r->workers = std::move(workers);
            r->threads = allow;
            r->task    = 0;
        }
        for (const auto& a : r->workers->take()) {
            if (a.task != r->task) continue;
            integrate(*r, s, a);
            if (const auto now_s = find(s.id)) s = *now_s;
        }
        std::string error;
        for (const auto& w : r->workers->states())
            if (!w.error.empty()) error = w.error;
        if (!error.empty()) {
            failed(std::move(error));
            continue;
        }
        // Its next search: a candidate to deepen first, then the next position.
        if (r->task == 0) {
            EngineTask t;
            std::optional<std::size_t> at;
            std::string deepening;
            for (std::size_t i = 0; i < s.positions.size() && !at; ++i)
                if (!s.positions[i].deepen.empty()) {
                    at        = i;
                    deepening = s.positions[i].deepen.front();
                }
            for (std::size_t i = 0; i < s.positions.size() && !at; ++i)
                if (s.positions[i].state == NoveltyPosition::State::Waiting) at = i;
            if (at) {
                const auto& p    = s.positions[*at];
                const auto board = positionBoard(s, p);
                t.fen            = board.getFen();
                t.chess960       = board.chess960();
                t.next_depth     = false;
                if (!deepening.empty()) {
                    // Searched alone, deeper than its first search, with its continuation.
                    int depth = s.depth;
                    for (const auto& m : p.moves)
                        if (m.uci == deepening) depth = std::max(depth, m.depth);
                    t.searchmoves = {deepening};
                    t.depth       = depth + study::NOVELTY_DEEPER;
                    t.seconds     = s.night ? std::max(60, 2 * s.seconds) : study::NIGHT_MOST;
                } else if (s.night) {
                    t.multipv     = s.multipv;
                    t.seconds     = std::max(1, s.seconds);
                    t.depth       = 0;
                    t.next_depth  = true;
                    t.max_seconds = 2 * t.seconds;
                } else {
                    t.multipv = s.multipv;
                    t.depth   = s.depth;
                    t.seconds = study::NIGHT_MOST;  // at most: a slow engine does not hold the search for ever
                }
                std::lock_guard lock(mutex_);
                t.id         = next_task_++;
                r->task      = t.id;
                r->path      = p.path;
                r->position  = *at;
                r->deepening = deepening;
                r->workers->submit(std::move(t));
            }
        }
        used += r->workers->threadsWanted();
    }
    threads_used_ = used;
}

}  // namespace fcg
