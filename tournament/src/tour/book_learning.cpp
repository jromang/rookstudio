#include "book_learning.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <map>
#include <mutex>
#include <stdexcept>
#include <thread>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "files.hpp"
#include "pgn_book.hpp"

namespace fcg::tour {

namespace fs = std::filesystem;

namespace {

// FNV-1a: the same path, the same name, on every system and in every version.
uint64_t fnv1a(std::string_view text) {
    uint64_t h = 0xcbf29ce484222325ULL;
    for (const char c : text) {
        h ^= static_cast<unsigned char>(c);
        h *= 0x100000001b3ULL;
    }
    return h;
}

// The lock of each record, for the games of a tournament that end together.
std::mutex& recordLock(const fs::path& record) {
    static std::mutex guard;
    static std::map<std::string, std::unique_ptr<std::mutex>> locks;
    std::lock_guard<std::mutex> lock(guard);
    auto& m = locks[record.lexically_normal().string()];
    if (!m) m = std::make_unique<std::mutex>();
    return *m;
}

}  // namespace

LearntWeights BookLearning::weights() const {
    LearntWeights out;
    for (const auto& m : moves) out[m.key].emplace_back(m.move, LearntWeight{m.before, playedWeight(m.now)});
    return out;
}

const LearntMove* BookLearning::find(uint64_t key, uint16_t move) const {
    for (const auto& m : moves) {
        if (m.key == key && m.move == move) return &m;
    }
    return nullptr;
}

fs::path learningRecordFile(const std::string& book) {
    if (book_learning_dir.empty() || book.empty()) return {};
    std::error_code ec;
    auto full = fs::absolute(fs::path(book), ec).lexically_normal();
    if (ec) full = fs::path(book).lexically_normal();
    auto stem = fileNameOf(fs::path(book).stem().string());
    if (stem.size() > 40) stem.resize(40);
    return book_learning_dir / fmt::format("{}-{:016x}.json", stem, fnv1a(full.generic_string()));
}

std::optional<BookLearning> readBookLearning(const fs::path& record) {
    std::ifstream in(record, std::ios::binary);
    if (!in) return std::nullopt;
    try {
        const auto j = nlohmann::json::parse(in);
        BookLearning out;
        out.book = j.value("book", std::string());
        for (const auto& m : j.value("moves", nlohmann::json::array())) {
            LearntMove l;
            l.key    = std::stoull(m.value("key", std::string("0")), nullptr, 16);
            l.move   = static_cast<uint16_t>(m.value("move", 0));
            l.before = static_cast<uint16_t>(std::clamp(m.value("before", 0), 0, 65535));
            l.now    = std::clamp(m.value("now", 1.0), 1.0, 65535.0);
            l.wins   = m.value("wins", 0u);
            l.draws  = m.value("draws", 0u);
            l.losses = m.value("losses", 0u);
            l.fen    = m.value("fen", std::string());
            l.san    = m.value("san", std::string());
            if (l.before > 0) out.moves.push_back(std::move(l));
        }
        return out;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void writeBookLearning(const fs::path& record, const BookLearning& learning) {
    nlohmann::json moves = nlohmann::json::array();
    for (const auto& m : learning.moves) {
        moves.push_back({{"key", fmt::format("{:016x}", m.key)},
                         {"move", m.move},
                         {"before", m.before},
                         {"now", m.now},
                         {"wins", m.wins},
                         {"draws", m.draws},
                         {"losses", m.losses},
                         {"fen", m.fen},
                         {"san", m.san}});
    }
    const nlohmann::json j = {{"version", 1}, {"book", learning.book}, {"moves", moves}};
    std::error_code ec;
    if (record.has_parent_path()) fs::create_directories(record.parent_path(), ec);
    // An adapter reading the record at that moment keeps Windows from replacing it: tried again a few times.
    for (int attempt = 0;; ++attempt) {
        try {
            replaceFile(record, j.dump(1));
            return;
        } catch (const std::exception&) {
            if (attempt >= 20) throw;
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
        }
    }
}

LearntWeights learntWeights(const fs::path& record) {
    const auto learning = record.empty() ? std::nullopt : readBookLearning(record);
    return learning ? learning->weights() : LearntWeights{};
}

uint16_t playedWeight(double now) noexcept {
    return static_cast<uint16_t>(std::clamp<long long>(std::llround(now), 1, 65535));
}

double learntWeight(double weight, int score) noexcept {
    const double factor = score > 0 ? 1.05 : score == 0 ? 0.98 : 0.90;
    return std::clamp(weight * factor, 1.0, 65535.0);
}

int learnFromGame(const fs::path& record, const fs::path& book, const BookGame& game) {
    std::lock_guard<std::mutex> lock(recordLock(record));
    auto learning = readBookLearning(record).value_or(BookLearning{});
    if (learning.book.empty()) learning.book = book.string();

    PolyglotBook polyglot(book);
    polyglot.setLearnt(learning.weights());
    chess::Board board;
    board.set960(game.chess960);
    if (!board.setFen(game.fen)) return 0;

    int learnt = 0;
    for (std::size_t ply = 0; ply < game.moves.size(); ++ply) {
        const auto move = chess::uci::uciToMove(board, game.moves[ply]);
        if (move == chess::Move::NO_MOVE) break;
        if (ply < game.by_book.size() && game.by_book[ply]) {
            for (const auto& choice : polyglot.moves(board)) {
                if (choice.move != move) continue;
                const auto code = polyglotMove(move);
                const auto key  = board.hash();
                auto it         = std::find_if(learning.moves.begin(), learning.moves.end(),
                                               [&](const LearntMove& m) { return m.key == key && m.move == code; });
                if (it == learning.moves.end()) {
                    learning.moves.push_back({});
                    it = std::prev(learning.moves.end());
                }
                // New, or its weight changed by hand since: it learns from the file's weight.
                if (it->before != choice.file) {
                    *it        = LearntMove{};
                    it->key    = key;
                    it->move   = code;
                    it->before = choice.file;
                    it->now    = choice.file;
                    it->fen    = board.getFen();
                    it->san    = fmt::format("{}{}{}", board.fullMoveNumber(),
                                             board.sideToMove() == chess::Color::WHITE ? "." : "...",
                                             chess::uci::moveToSan(board, move));
                }
                it->now = learntWeight(it->now, game.score);
                ++(game.score > 0 ? it->wins : game.score == 0 ? it->draws : it->losses);
                ++learnt;
                break;
            }
        }
        playForBook(board, move);
    }
    if (learnt > 0) writeBookLearning(record, learning);
    return learnt;
}

void markLearningBooks(TournamentSpec& spec, const std::function<bool(const std::string& book)>& learns) {
    for (auto& p : spec.participants) {
        p.book_learning.clear();
        if (p.book.empty() || !isPolyglot(p.book) || !learns || !learns(p.book)) continue;
        p.book_learning = learningRecordFile(p.book).string();
    }
}

}  // namespace fcg::tour
