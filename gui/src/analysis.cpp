#include "analysis.hpp"

#include <algorithm>

#include <engine/uci_engine.hpp>
#include <tour/engine_text.hpp>

#include "engines.hpp"
#include "i18n.hpp"

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

// How long an engine has to give its move once told to stop, and to answer isready once its options are sent (a
// large hash table takes a moment to clear).
constexpr std::chrono::seconds STOP_TIMEOUT{5};

bool startsWith(const std::string& line, std::string_view word) {
    return line.size() >= word.size() && line.compare(0, word.size(), word) == 0 &&
           (line.size() == word.size() || line[word.size()] == ' ');
}

// A drop in UCI, as a variant engine writes one (#215): "N@d4", "P@e6".
bool dropUci(std::string_view m) {
    return m.size() == 4 && std::string_view("PNBRQK").find(m[0]) != std::string_view::npos && m[1] == '@' &&
           m[2] >= 'a' && m[2] <= 'h' && m[3] >= '1' && m[3] <= '8';
}

// The PV of an info line as the engine gave it: fastchess reads UCI moves only and stops at a variant's drop (#215),
// which a crazyhouse line holds; read again past it then. A chess line is fastchess' own.
std::vector<std::string> pvOf(const std::string& info, std::vector<std::string> parsed) {
    const auto at = info.find(" pv ");
    if (at == std::string::npos || info.find('@', at) == std::string::npos) return parsed;
    std::vector<std::string> out;
    std::size_t i = at + 4;
    while (i < info.size()) {
        const auto end = std::min(info.find(' ', i), info.size());
        const auto m   = std::string_view(info).substr(i, end - i);
        if (!m.empty()) {
            if (!chess::uci::isUciMove(m) && !dropUci(m)) break;
            out.emplace_back(m);
        }
        i = end + 1;
    }
    return out.size() > parsed.size() ? out : parsed;
}

}  // namespace

bool takeInfoLine(std::vector<AnalysisLine>& lines, const std::string& info, int multipv) {
    if (!startsWith(info, "info") || info.find(" string ") != std::string::npos) return false;
    const auto parsed = fastchess::engine::UciEngine::parseInfo(info);
    if (!parsed.score) return false;
    const int rank = static_cast<int>(parsed.multipv.value_or(1));
    if (rank < 1 || rank > std::max(1, multipv)) return false;
    if (static_cast<int>(lines.size()) < rank) lines.resize(static_cast<std::size_t>(rank));

    auto& line      = lines[static_cast<std::size_t>(rank - 1)];
    line.multipv    = rank;
    line.score      = *parsed.score;
    line.lowerbound = parsed.lowerbound;
    line.upperbound = parsed.upperbound;
    if (parsed.depth) line.depth = *parsed.depth;
    if (parsed.seldepth) line.seldepth = *parsed.seldepth;
    if (parsed.wdl) line.wdl = *parsed.wdl;
    if (parsed.nodes) line.nodes = *parsed.nodes;
    if (parsed.nps) line.nps = *parsed.nps;
    if (parsed.time) line.time_ms = *parsed.time;
    if (parsed.tbhits) line.tbhits = *parsed.tbhits;
    if (parsed.hashfull) line.hashfull = *parsed.hashfull;
    // A bound often comes without its PV: the last one stays. A variant's drops read too (#215).
    if (auto pv = pvOf(info, parsed.pv); !pv.empty()) line.pv = std::move(pv);
    return true;
}

std::string goCommand(const SearchLimit& limit) {
    std::string go = "go infinite";
    if (limit.nodes > 0)
        go = "go nodes " + std::to_string(limit.nodes);
    else if (limit.depth > 0)
        go = "go depth " + std::to_string(limit.depth);
    else if (limit.movetime_ms > 0)
        go = "go movetime " + std::to_string(limit.movetime_ms);
    if (!limit.searchmoves.empty()) {
        go += " searchmoves";
        for (const auto& m : limit.searchmoves) go += " " + m;
    }
    return go;
}

std::string positionCommand(const AnalysisPosition& position) {
    std::string command = "position fen " + position.fen;
    if (!position.moves.empty()) {
        command += " moves";
        for (const auto& m : position.moves) command += " " + m;
    }
    return command;
}

bool Analyser::hasOption(const std::string& name) const {
    return std::any_of(options_.begin(), options_.end(), [&](const UciOptionInfo& o) { return o.name == name; });
}

int Analyser::maxLines() const {
    // Every legal move at once asks for up to 218 (#198): as many as the engine declares it can give.
    int most = 256;
    for (const auto& o : options_) {
        if (o.name != "MultiPV") continue;
        try {
            if (!o.max.empty()) most = std::min(most, std::stoi(o.max));
        } catch (...) {
        }
    }
    return std::max(1, most);
}

int Analyser::effectiveThreads() const {
    if (!hasOption("Threads")) return 1;
    if (settings_.threads > 0) return settings_.threads;
    // Its own: what it declared.
    for (const auto& o : options_) {
        if (o.name != "Threads") continue;
        try {
            return std::max(1, std::stoi(o.default_value));
        } catch (...) {
        }
    }
    return 1;
}

double Analyser::searchSeconds() const {
    if (state_ != State::Searching) return 0;
    return std::chrono::duration<double>(Clock::now() - search_start_).count();
}

void Analyser::start(const EngineEntry& entry, const AnalysisSettings& settings) {
    stop();
    engine_          = entry.name;
    id_name_         = entry.id_name;
    settings_        = settings;
    sent_            = {};
    library_options_ = tour::forEngine(entry.options);
    options_.clear();
    last_words_.clear();
    ready_sent_    = false;
    options_due_   = false;
    chess960_      = false;
    variant_.clear();
    new_game_due_  = true;
    start_timeout_ = entry.start_timeout > 0
                         ? std::chrono::milliseconds(entry.start_timeout * 1000LL)
                         : std::chrono::duration_cast<std::chrono::milliseconds>(ENGINE_STARTUP_TIME);
    std::string why;
    if (!process_.start(engineLaunch(entry), why)) {
        fail(trf("Cannot start {}: {}", entry.name, toUtf8(why)));
        return;
    }
    state_    = State::Starting;
    deadline_ = Clock::now() + start_timeout_;
    (void)process_.send("uci");
}

void Analyser::stop() {
    claim_.set(0);
    if (process_.started()) process_.stop(std::chrono::milliseconds(500));
    state_ = State::Off;
    error_.clear();
    wanted_.reset();
    lines_.clear();
    finished_ = false;
}

void Analyser::fail(std::string message) {
    claim_.set(0);
    error_ = std::move(message);
    // What the engine wrote last tells why, most often.
    std::string words;
    for (const auto& w : last_words_) words += "\n" + w;
    if (!words.empty()) error_.append("\n").append(TR("The engine wrote:")).append(words);
    if (process_.started()) process_.stop(std::chrono::milliseconds(200));
    state_ = State::Failed;
}

void Analyser::update(const AnalysisSettings& settings) {
    const bool changed = settings.threads != settings_.threads || settings.hash != settings_.hash ||
                         settings.multipv != settings_.multipv;
    settings_          = settings;
    if (!changed || state_ == State::Off || state_ == State::Failed) return;
    options_due_ = true;
    // The search starts again with them.
    if (state_ == State::Searching && !wanted_) {
        wanted_       = searched_;
        wanted_limit_ = limit_;
    }
    if (state_ == State::Searching) {
        (void)process_.send("stop");
        state_    = State::Stopping;
        deadline_ = Clock::now() + STOP_TIMEOUT;
    } else if (state_ == State::Ready) {
        beginSearch();
    }
}

void Analyser::analyse(const AnalysisPosition& position, SearchLimit limit, bool new_game) {
    if (position.empty()) return;
    new_game_due_ |= new_game;
    // The same search already running: nothing to do.
    if (state_ == State::Searching && !wanted_ && position == searched_ && !finished_ && limit == limit_ && !new_game) {
        return;
    }
    // Nor when the engine ended it on its own (a mate found, no move to play): asked at every frame, it would start
    // again each time. halt() lets it be asked again.
    if (state_ == State::Ready && !wanted_ && finished_ && !options_due_ && position == searched_ && limit == limit_ &&
        !new_game_due_) {
        return;
    }
    wanted_       = position;
    wanted_limit_ = limit;
    if (state_ == State::Searching) {
        (void)process_.send("stop");
        state_    = State::Stopping;
        deadline_ = Clock::now() + STOP_TIMEOUT;
    } else if (state_ == State::Ready) {
        beginSearch();
    }
}

void Analyser::halt() {
    wanted_.reset();
    finished_ = false;
    if (state_ == State::Searching) {
        (void)process_.send("stop");
        state_    = State::Stopping;
        deadline_ = Clock::now() + STOP_TIMEOUT;
    }
}

void Analyser::sendOptions(bool all) {
    const auto set = [&](const std::string& name, const std::string& value) {
        if (hasOption(name)) (void)process_.send("setoption name " + name + " value " + value);
    };
    if (all) {
        // The library's values first, as a game sends them, buttons aside; those the analysis sets come after.
        for (const auto& [name, value] : library_options_) {
            if (name == "Threads" || name == "Hash" || name == "MultiPV" || name == "UCI_AnalyseMode") continue;
            const auto it =
                std::find_if(options_.begin(), options_.end(), [&](const UciOptionInfo& o) { return o.name == name; });
            if (it == options_.end() || it->type == "button") continue;
            set(name, value);
        }
        set("UCI_ShowWDL", "true");
        set("UCI_AnalyseMode", "true");
    }
    if (settings_.threads > 0 && (all || settings_.threads != sent_.threads))
        set("Threads", std::to_string(settings_.threads));
    if (settings_.hash > 0 && (all || settings_.hash != sent_.hash)) set("Hash", std::to_string(settings_.hash));
    if (all || settings_.multipv != sent_.multipv)
        set("MultiPV", std::to_string(std::min(settings_.multipv, maxLines())));
    sent_ = settings_;
}

void Analyser::beginSearch() {
    if (!wanted_) return;
    if (options_due_) {
        sendOptions(false);
        options_due_ = false;
    }
    if (wanted_->chess960 != chess960_ && hasOption("UCI_Chess960")) {
        (void)process_.send(std::string("setoption name UCI_Chess960 value ") + (wanted_->chess960 ? "true" : "false"));
        chess960_ = wanted_->chess960;
    }
    // A variant's position (#215): the engine told its variant, chess again after it; another game for its hash.
    if (wanted_->variant != variant_ && hasOption("UCI_Variant")) {
        (void)process_.send("setoption name UCI_Variant value " +
                            (wanted_->variant.empty() ? std::string("chess") : wanted_->variant));
        variant_      = wanted_->variant;
        new_game_due_ = true;
    }
    if (new_game_due_) {
        (void)process_.send("ucinewgame");
        new_game_due_ = false;
    }
    searched_ = *wanted_;
    limit_    = wanted_limit_;
    wanted_.reset();
    lines_.clear();
    depth_scores_.clear();
    bestmove_.clear();
    finished_ = false;
    (void)process_.send(positionCommand(searched_));
    (void)process_.send(goCommand(limit_));
    state_        = State::Searching;
    search_start_ = Clock::now();
    // A limited search gets its time and some more; a depth, a while; a number of nodes, the time of an engine of
    // 20,000 nodes a second at least, as the review gives it (an answer judged at the review's settings, #81).
    if (limit_.nodes > 0)
        deadline_ = search_start_ + std::chrono::seconds(30) +
                    std::chrono::milliseconds(static_cast<int64_t>(limit_.nodes / 20));
    else if (limit_.movetime_ms > 0)
        deadline_ = search_start_ + std::chrono::milliseconds(limit_.movetime_ms) + std::chrono::seconds(3);
    else if (limit_.depth > 0)
        deadline_ = search_start_ + std::chrono::minutes(5);
    claim_.set(effectiveThreads());
}

void Analyser::handle(const std::string& line) {
    last_words_.push_back(line);
    if (last_words_.size() > 8) last_words_.erase(last_words_.begin());

    switch (state_) {
        case State::Starting:
            if (startsWith(line, "option")) {
                if (auto option = parseUciOption(line)) options_.push_back(std::move(*option));
            } else if (startsWith(line, "id") && line.rfind("id name ", 0) == 0) {
                id_name_ = line.substr(8);
            } else if (line == "uciok" || startsWith(line, "uciok")) {
                sendOptions(true);
                (void)process_.send("isready");
                ready_sent_ = true;
                deadline_   = Clock::now() + start_timeout_;
            } else if (ready_sent_ && startsWith(line, "readyok")) {
                state_ = State::Ready;
                beginSearch();
            }
            break;
        case State::Searching:
            if (startsWith(line, "info")) {
                if (takeInfoLine(lines_, line, hasOption("MultiPV") ? settings_.multipv : 1)) {
                    // The best line at a new depth: its score kept for the swing (#202).
                    const auto& best = lines_.front();
                    if (best.score && !best.lowerbound && !best.upperbound && best.depth > 0) {
                        const int depth = static_cast<int>(best.depth);
                        if (!depth_scores_.empty() && depth_scores_.back().first == depth)
                            depth_scores_.back().second = *best.score;
                        else if (depth_scores_.empty() || depth_scores_.back().first < depth)
                            depth_scores_.emplace_back(depth, *best.score);
                    }
                }
            } else if (startsWith(line, "bestmove")) {
                // It ended on its own: a limited search, a mate found, or an engine that does not search forever.
                const auto space = line.find(' ', 9);
                bestmove_ = line.size() > 9 ? line.substr(9, space == std::string::npos ? space : space - 9) : "";
                finished_ = true;
                state_    = State::Ready;
                claim_.set(0);
                beginSearch();
            }
            break;
        case State::Stopping:
            if (startsWith(line, "bestmove")) {
                state_ = State::Ready;
                claim_.set(0);
                beginSearch();
            }
            break;
        default:
            break;
    }
}

void Analyser::poll() {
    if (state_ == State::Off || state_ == State::Failed) return;
    for (const auto& line : process_.take()) {
        if (line.kind == EngineProcess::Line::Kind::Out || line.kind == EngineProcess::Line::Kind::Err)
            handle(line.text);
        if (state_ == State::Failed || state_ == State::Off) return;
    }
    if (!process_.running()) {
        fail(trf("{} stopped.", engine_));
        return;
    }
    const auto now = Clock::now();
    if (now < deadline_) return;
    switch (state_) {
        case State::Starting:
            fail(ready_sent_ ? trf("{} does not answer isready.", engine_)
                             : trf("{} does not answer uci: is it a UCI engine?", engine_));
            break;
        case State::Stopping:
            fail(trf("{} does not give its move when told to stop.", engine_));
            break;
        case State::Searching:
            // A limited search that runs over: it is told to stop.
            if (!limit_.infinite()) {
                (void)process_.send("stop");
                state_    = State::Stopping;
                deadline_ = now + STOP_TIMEOUT;
            }
            break;
        default:
            break;
    }
}

}  // namespace fcg
