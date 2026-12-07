#include "striking_hunt.hpp"

#include <algorithm>
#include <chrono>
#include <sstream>

#include <fmt/include/fmt/format.h>
#include <study/scan_board.hpp>

#include "i18n.hpp"

namespace fcg {

namespace {

// Waits for a line that starts with `word`, the lines read meanwhile given to `each`; false after `timeout`.
template <typename Each>
bool waitFor(EngineProcess& e, std::string_view word, std::chrono::milliseconds timeout, Each&& each,
             const std::atomic<bool>& cancel) {
    const auto until = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < until && !cancel) {
        e.wait(std::chrono::milliseconds(50));
        for (const auto& line : e.take()) {
            if (line.kind != EngineProcess::Line::Kind::Out) continue;
            each(line.text);
            if (line.text.rfind(word, 0) == 0) return true;
        }
        if (!e.running()) return false;
    }
    return false;
}

}  // namespace

StrikingHunt::StrikingHunt(EngineLaunch engine, std::shared_ptr<const study::Snapshot> snapshot,
                           std::vector<study::GameId> ids, int ms)
    : engine_(std::move(engine)), snapshot_(std::move(snapshot)), ids_(std::move(ids)), ms_(ms) {
    total_  = ids_.size();
    thread_ = std::thread([this] { run(); });
}

StrikingHunt::StrikingHunt(EngineLaunch engine, Game game, int ms)
    : engine_(std::move(engine)), game_(std::move(game)), ms_(ms) {
    total_  = 1;
    thread_ = std::thread([this] { run(); });
}

StrikingHunt::~StrikingHunt() {
    cancel_ = true;
    if (thread_.joinable()) thread_.join();
}

std::vector<StrikingHunt::Found> StrikingHunt::found() const {
    std::lock_guard lock(mutex_);
    return found_;
}

std::string StrikingHunt::error() const {
    std::lock_guard lock(mutex_);
    return error_;
}

bool StrikingHunt::handshake(EngineProcess& e) {
    e.send("uci");
    if (!waitFor(e, "uciok", std::chrono::seconds(15), [](const std::string&) {}, cancel_)) return false;
    e.send("isready");
    return waitFor(e, "readyok", std::chrono::seconds(15), [](const std::string&) {}, cancel_);
}

std::optional<std::pair<int, int>> StrikingHunt::evaluate(EngineProcess& e, const chess::Board& before,
                                                          chess::Move move) {
    e.send(fmt::format("position fen {} moves {}", before.getFen(), chess::uci::moveToUci(move, before.chess960())));
    e.send(fmt::format("go movetime {}", ms_));
    std::optional<std::pair<int, int>> score;
    const bool ended = waitFor(
        e, "bestmove", std::chrono::milliseconds(ms_ + 10000),
        [&](const std::string& line) {
            // "info ... score cp 35 ..." or "score mate -3": the side to move's, the mover's opponent.
            const auto at = line.find(" score ");
            if (line.rfind("info", 0) != 0 || at == std::string::npos) return;
            std::istringstream in(line.substr(at + 7));
            std::string kind;
            int value = 0;
            if (!(in >> kind >> value)) return;
            if (kind == "cp") score = std::pair{-value, 0};
            if (kind == "mate") score = std::pair{value > 0 ? -30000 : 30000, value > 0 ? -1 : 1};
        },
        cancel_);
    if (!ended) {
        e.send("stop");
        return std::nullopt;
    }
    return score;
}

void StrikingHunt::hunt(EngineProcess& e, study::GameId id, const chess::Board& start,
                        const std::vector<chess::Move>& moves) {
    for (const auto& c : study::strikingCandidates(start, moves)) {
        if (cancel_) return;
        chess::Board before = start;
        for (uint32_t i = 0; i < c.ply && i < moves.size(); ++i) before.makeMove(moves[i]);
        if (c.ply >= moves.size()) continue;
        const auto move  = moves[c.ply];
        const auto score = evaluate(e, before, move);
        if (!score) continue;
        const auto [cp, mate] = *score;
        if (!study::strikingConfirmed(c, cp, mate)) continue;
        Found f;
        f.id       = id;
        f.striking = c;
        f.score    = study::strikingScore(c, cp, mate);
        f.eval     = cp;
        f.move =
            fmt::format("{}{}{}", before.fullMoveNumber(), before.sideToMove() == chess::Color::WHITE ? "." : "...",
                        chess::uci::moveToSan(before, move));
        std::lock_guard lock(mutex_);
        found_.push_back(std::move(f));
    }
}

void StrikingHunt::run() {
    EngineProcess engine;
    std::string why;
    if (!engine.start(engine_, why) || !handshake(engine)) {
        std::lock_guard lock(mutex_);
        error_ = why.empty() ? trf("{} did not answer as a UCI engine.", engine_.name) : why;
        done_  = true;
        return;
    }
    if (game_) {
        hunt(engine, 0, game_->start, game_->moves);
        looked_ = 1;
    } else {
        for (const auto id : ids_) {
            if (cancel_) break;
            // The game's moves read on its board, as the searches read them.
            const auto m = snapshot_->gameMoves(id);
            study::ScanBoard scan;
            if (!snapshot_->deleted(id) && study::startOf(*snapshot_, id, m.flags, scan)) {
                chess::Board board;
                board.set960((m.flags & study::GAME_CHESS960) != 0);
                if (board.setFen(scan.fen())) {
                    const chess::Board start = board;
                    std::vector<chess::Move> moves;
                    study::Cursor cursor(m.codes, m.plies);
                    for (;;) {
                        const int code = cursor.next(scan);
                        if (code == study::Cursor::END) break;
                        const auto move = study::moveOfCode(board, scan, code);
                        if (!move) break;
                        moves.push_back(*move);
                        board.makeMove(*move);
                        scan.play(scan.decode(code));
                    }
                    hunt(engine, id, start, moves);
                }
            }
            ++looked_;
        }
    }
    engine.send("quit");
    done_ = true;
}

}  // namespace fcg
