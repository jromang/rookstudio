#include "fast_games.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

#include <fmt/include/fmt/format.h>

#include "engine_client.hpp"
#include "engine_lines.hpp"
#include "i18n.hpp"
#include "practical.hpp"

namespace fcg {

namespace {

using Clock = std::chrono::steady_clock;

// Waits for a line that begins with `word`, giving each line to `seen`; false on the deadline, the engine's end or
// `stop`.
template <typename Seen>
bool waitFor(EngineProcess& p, std::string_view word, std::chrono::milliseconds within, const std::atomic<bool>& stop,
             Seen&& seen) {
    const auto end = Clock::now() + within;
    while (Clock::now() < end && !stop) {
        if (!p.running()) return false;
        (void)p.wait(std::chrono::milliseconds(20));
        for (const auto& line : p.take()) {
            if (line.kind != EngineProcess::Line::Kind::Out) continue;
            seen(line.text);
            if (line.text.rfind(word, 0) == 0) return true;
        }
    }
    return false;
}

std::string bestOf(const std::string& line) {
    const auto space = line.find(' ', 9);
    return line.size() > 9 ? line.substr(9, space == std::string::npos ? std::string::npos : space - 9) : "";
}

int count(const chess::Board& b, chess::PieceType type, chess::Color c) { return b.pieces(type, c).count(); }

}  // namespace

EndingKind endingOf(const chess::Board& board) {
    using PT    = chess::PieceType;
    bool queens = false, rooks = false, minors = false;
    for (const auto c : {chess::Color::WHITE, chess::Color::BLACK}) {
        const int q = count(board, PT::QUEEN, c), r = count(board, PT::ROOK, c);
        const int m = count(board, PT::BISHOP, c) + count(board, PT::KNIGHT, c);
        // Too much on the board for an endgame, for this side.
        if (q > 1 || (q == 1 && (r > 0 || m > 1)) || (q == 0 && r + m > 2)) return EndingKind::None;
        queens |= q > 0;
        rooks |= r > 0;
        minors |= m > 0;
    }
    if (!queens && !rooks && !minors) return EndingKind::Pawn;
    if (queens && !rooks && !minors) return EndingKind::Queen;
    if (rooks && !queens && !minors) return EndingKind::Rook;
    if (minors && !queens && !rooks) return EndingKind::Minor;
    return EndingKind::Mixed;
}

FastSummary summarise(const std::vector<FastGame>& games, int start_move_number, bool white_to_move) {
    FastSummary s;
    s.games = static_cast<int>(games.size());
    if (games.empty()) return s;
    double points = 0, squares = 0, plies = 0, win_plies = 0;
    std::map<std::string, std::pair<int, double>> openings;
    for (const auto& g : games) {
        const double p = g.result > 0 ? 1.0 : g.result == 0 ? 0.5 : 0.0;
        points += p;
        squares += p * p;
        s.white += g.result > 0;
        s.draws += g.result == 0;
        s.black += g.result < 0;
        if (g.ending != EndingKind::None) {
            ++s.endings;
            ++s.kinds[static_cast<std::size_t>(g.ending)];
        }
        plies += g.plies;
        if (g.result > 0) win_plies += g.plies;
        auto& o = openings[g.opening];
        ++o.first;
        o.second += p;
    }
    const double n        = s.games;
    s.score               = points / n;
    const double variance = std::max(0.0, squares / n - s.score * s.score);
    s.margin              = 1.96 * std::sqrt(variance / n);
    s.length              = plies / n / 2.0;
    // The move a win came at: from the start's move number, two plies a move.
    if (s.white > 0) s.win_move = start_move_number + (win_plies / s.white + (white_to_move ? 0 : 1) - 1) / 2.0;
    for (const auto& [moves, o] : openings) s.openings.push_back({moves, o.first, o.second / o.first});
    std::stable_sort(s.openings.begin(), s.openings.end(),
                     [](const FastSummary::Opening& a, const FastSummary::Opening& b) { return a.games > b.games; });
    return s;
}

std::string fastGamesPgn(const std::vector<FastGame>& games, const AnalysisPosition& start, const std::string& engine,
                         int64_t base_ms, int64_t inc_ms) {
    const auto board0 = positionBoard(start);
    std::string out;
    int round = 0;
    for (const auto& g : games) {
        out += fmt::format(
            "[Event \"{}\"]\n[Round \"{}\"]\n[White \"{}\"]\n[Black \"{}\"]\n[Result \"{}\"]\n"
            "[TimeControl \"{}+{}\"]\n[SetUp \"1\"]\n[FEN \"{}\"]\n\n",
            "Fast games", ++round, engine, engine,
            g.result > 0   ? "1-0"
            : g.result < 0 ? "0-1"
                           : "1/2-1/2",
            base_ms / 1000.0, inc_ms / 1000.0, board0.getFen());
        auto board = board0;
        std::string line;
        for (std::size_t i = 0; i < g.moves.size(); ++i) {
            const auto m = chess::uci::uciToMove(board, g.moves[i]);
            if (m == chess::Move::NO_MOVE) break;
            if (board.sideToMove() == chess::Color::WHITE)
                line += fmt::format("{}. ", board.fullMoveNumber());
            else if (i == 0)
                line += fmt::format("{}... ", board.fullMoveNumber());
            line += chess::uci::moveToSan(board, m) + " ";
            board.makeMove<true>(m);
        }
        out += line + (g.result > 0 ? "1-0" : g.result < 0 ? "0-1" : "1/2-1/2") + "\n\n";
    }
    return out;
}

void FastGames::start(Setup setup) {
    stop();
    stop_  = false;
    next_  = 0;
    setup_ = std::move(setup);
    {
        std::lock_guard lock(mutex_);
        state_         = {};
        state_.running = true;
    }
    const uint64_t seed =
        setup_.seed != 0 ? setup_.seed : static_cast<uint64_t>(Clock::now().time_since_epoch().count());
    const int n = std::clamp(setup_.at_once, 1, std::max(1, setup_.games));
    active_     = n;
    for (int i = 0; i < n; ++i) workers_.emplace_back([this, s = seed + static_cast<uint64_t>(i) * 7919] { work(s); });
}

void FastGames::stop() {
    stop_ = true;
    for (auto& w : workers_)
        if (w.joinable()) w.join();
    workers_.clear();
    std::lock_guard lock(mutex_);
    state_.running   = false;
    state_.under_way = 0;
}

FastGames::State FastGames::state() const {
    std::lock_guard lock(mutex_);
    return state_;
}

void FastGames::work(uint64_t seed) {
    std::mt19937_64 random(seed);
    const auto& s   = setup_;
    const auto fail = [&](std::string why) {
        std::lock_guard lock(mutex_);
        if (state_.error.empty()) state_.error = std::move(why);
    };
    EngineProcess process;
    std::string error;
    const auto end = [&] {
        if (--active_ == 0) {
            std::lock_guard lock(mutex_);
            state_.running = false;
        }
    };
    if (!process.start(engineLaunch(s.engine), error)) {
        fail(trf("{} cannot be started: {}", s.engine.name, error));
        end();
        return;
    }
    bool multipv = false;
    (void)process.send("uci");
    if (!waitFor(process, "uciok", std::chrono::seconds(20), stop_, [&](const std::string& line) {
            if (line.rfind("option name MultiPV ", 0) == 0) multipv = true;
        })) {
        if (!stop_) fail(trf("{} does not answer uci: is it a UCI engine?", s.engine.name));
        process.stop(std::chrono::milliseconds(300));
        end();
        return;
    }
    (void)process.send("setoption name Threads value " + std::to_string(std::max(1, s.threads)));
    (void)process.send("setoption name Hash value 32");
    (void)process.send(std::string("setoption name UCI_Chess960 value ") + (s.start.chess960 ? "true" : "false"));
    const auto ready = [&] {
        (void)process.send("isready");
        return waitFor(process, "readyok", std::chrono::seconds(20), stop_, [](const std::string&) {});
    };
    if (!ready()) {
        if (!stop_) fail(trf("{} does not answer isready.", s.engine.name));
        process.stop(std::chrono::milliseconds(300));
        end();
        return;
    }
    const auto start_board = positionBoard(s.start);
    const auto start_fen   = start_board.getFen();
    while (!stop_) {
        const int index = next_++;
        if (index >= s.games) break;
        {
            std::lock_guard lock(mutex_);
            ++state_.under_way;
        }
        FastGame game;
        auto board       = start_board;
        int64_t clock[2] = {s.base_ms, s.base_ms};
        (void)process.send("ucinewgame");
        bool ok = ready();
        std::optional<int> result;
        std::vector<std::string> seen_keys;
        while (ok && !stop_ && !result) {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (legal.empty()) {
                result = board.inCheck() ? (board.sideToMove() == chess::Color::WHITE ? -1 : 1) : 0;
                break;
            }
            if (board.isInsufficientMaterial() || board.isHalfMoveDraw() || board.isRepetition(2) ||
                game.plies >= s.max_plies) {
                result = 0;
                break;
            }
            std::string position = "position fen " + start_fen;
            if (!game.moves.empty()) {
                position += " moves";
                for (const auto& m : game.moves) position += " " + m;
            }
            std::string move;
            if (game.plies < s.variety) {
                // A move drawn among the good ones.
                if (multipv) (void)process.send("setoption name MultiPV value " + std::to_string(s.lines));
                (void)process.send(position);
                (void)process.send("go movetime 100");
                std::vector<AnalysisLine> lines;
                std::string best;
                ok = waitFor(process, "bestmove", std::chrono::seconds(10), stop_, [&](const std::string& line) {
                    (void)takeInfoLine(lines, line, multipv ? s.lines : 1);
                    if (line.rfind("bestmove", 0) == 0) best = bestOf(line);
                });
                if (multipv) (void)process.send("setoption name MultiPV value 1");
                std::vector<std::string> good;
                const int top = !lines.empty() && lines.front().score ? scoreCp(*lines.front().score) : 0;
                for (const auto& l : lines)
                    if (l.score && !l.pv.empty() && top - scoreCp(*l.score) <= s.window_cp)
                        good.push_back(l.pv.front());
                move =
                    good.empty() ? best : good[std::uniform_int_distribution<std::size_t>(0, good.size() - 1)(random)];
            } else {
                const int side = board.sideToMove() == chess::Color::WHITE ? 0 : 1;
                (void)process.send(position);
                (void)process.send(fmt::format("go wtime {} btime {} winc {} binc {}", std::max<int64_t>(1, clock[0]),
                                               std::max<int64_t>(1, clock[1]), s.inc_ms, s.inc_ms));
                const auto t0    = Clock::now();
                ok               = waitFor(process, "bestmove", std::chrono::milliseconds(clock[side] + 5000), stop_,
                                           [&](const std::string& line) {
                                 if (line.rfind("bestmove", 0) == 0) move = bestOf(line);
                                           });
                const auto spent = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0).count();
                clock[side]      = clock[side] - spent + s.inc_ms;
                if (ok && clock[side] < 0) {  // lost on time
                    result = side == 0 ? -1 : 1;
                    break;
                }
            }
            if (!ok) break;
            const auto m = chess::uci::uciToMove(board, move);
            if (m == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), m) == legal.end()) {
                ok = false;
                break;
            }
            if (game.plies < 2) {
                std::string number;
                if (board.sideToMove() == chess::Color::WHITE)
                    number = fmt::format("{}.", board.fullMoveNumber());
                else if (game.plies == 0)
                    number = fmt::format("{}…", board.fullMoveNumber());
                game.opening += (game.opening.empty() ? "" : " ") + number + chess::uci::moveToSan(board, m);
            }
            board.makeMove<true>(m);
            game.moves.push_back(move);
            ++game.plies;
            if (game.ending == EndingKind::None) game.ending = endingOf(board);
        }
        {
            std::lock_guard lock(mutex_);
            --state_.under_way;
            if (result && !stop_) {
                game.result = *result;
                state_.done.push_back(std::move(game));
            }
        }
        if (!ok && !stop_) {
            fail(trf("{} stopped answering during a game.", s.engine.name));
            break;
        }
    }
    (void)process.send("quit");
    process.stop(std::chrono::milliseconds(300));
    end();  // the last worker to end says so
}

}  // namespace fcg
