#include "analysis_store.hpp"

#include <sqlite3.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <unordered_map>

#include <tour/files.hpp>

#include "zobrist.hpp"

namespace fs = std::filesystem;

namespace fcg::study {

uint64_t analysisKey(const chess::Board& board) {
    using namespace chess;
    uint64_t key = 0;
    for (int sq = 0; sq < 64; ++sq) {
        const Piece p = board.at(Square(sq));
        if (p == Piece::NONE) continue;
        const int type = static_cast<int>(p.type());
        key ^= zobrist::piece(2 * type + (p.color() == Color::WHITE ? 1 : 0), sq);
    }
    const auto rights = board.castlingRights();
    if (rights.has(Color::WHITE, Board::CastlingRights::Side::KING_SIDE)) key ^= zobrist::castling(0);
    if (rights.has(Color::WHITE, Board::CastlingRights::Side::QUEEN_SIDE)) key ^= zobrist::castling(1);
    if (rights.has(Color::BLACK, Board::CastlingRights::Side::KING_SIDE)) key ^= zobrist::castling(2);
    if (rights.has(Color::BLACK, Board::CastlingRights::Side::QUEEN_SIDE)) key ^= zobrist::castling(3);
    if (board.enpassantSq() != Square::NO_SQ) {
        Movelist moves;
        movegen::legalmoves(moves, board);
        for (const auto& m : moves) {
            if (m.typeOf() == Move::ENPASSANT) {
                key ^= zobrist::enPassant(static_cast<int>(board.enpassantSq().file()));
                break;
            }
        }
    }
    if (board.sideToMove() == Color::WHITE) key ^= zobrist::whiteToMove();
    return key;
}

chess::Board boardOf(const AnalysisNode& node) { return chess::Board::Compact::decode(node.board); }

double scoreOfCp(double cp) {
    // Lichess's win chances: 2 / (1 + e^(-0.00368208 cp)) - 1, from -1 to 1, as an expected score.
    return 1.0 / (1.0 + std::exp(-0.00368208 * cp));
}

int cpOfScore(double score) {
    score           = std::clamp(score, 1e-6, 1 - 1e-6);
    const double cp = -std::log(1.0 / score - 1.0) / 0.00368208;
    return static_cast<int>(std::lround(std::clamp(cp, -2000.0, 2000.0)));
}

double expectedScore(const EngineSearch& s) {
    if (s.mate > 0) return 1.0;
    if (s.mate < 0) return 0.0;
    const int total = s.wdl[0] + s.wdl[1] + s.wdl[2];
    if (total > 0) return (s.wdl[0] + 0.5 * s.wdl[1]) / total;
    return scoreOfCp(s.cp);
}

const EngineSearch* AnalysisNode::best() const {
    const EngineSearch* best = nullptr;
    for (const auto& s : searches) {
        if (!best || s.depth > best->depth || (s.depth == best->depth && s.at > best->at)) best = &s;
    }
    return best;
}

const EngineSearch* AnalysisNode::of(uint16_t engine) const {
    for (const auto& s : searches)
        if (s.engine == engine) return &s;
    return nullptr;
}

const AnalysisEdge* AnalysisNode::edge(uint16_t move) const {
    for (const auto& e : edges)
        if (e.move == move) return &e;
    return nullptr;
}

namespace {

// Whether `b` replaces `a` as its engine's search of a position.
bool deeper(const EngineSearch& b, const EngineSearch& a) {
    return b.depth > a.depth || (b.depth == a.depth && b.at >= a.at);
}

// Two boards of one position: their pieces, side to move and castling rights (the en passant square kept or not).
bool samePosition(const chess::PackedBoard& a, const chess::PackedBoard& b) {
    if (a == b) return true;
    const auto x = chess::Board::Compact::decode(a);
    const auto y = chess::Board::Compact::decode(b);
    return x.occ() == y.occ() && x.sideToMove() == y.sideToMove() && x.castlingRights() == y.castlingRights() &&
           analysisKey(x) == analysisKey(y);
}

std::vector<uint8_t> pvBlob(const std::vector<uint16_t>& pv) {
    std::vector<uint8_t> out;
    out.reserve(pv.size() * 2);
    for (const auto m : pv) {
        out.push_back(static_cast<uint8_t>(m & 0xff));
        out.push_back(static_cast<uint8_t>(m >> 8));
    }
    return out;
}

// A human answer's moves: each its code then its games, little-endian (2 + 8 bytes).
std::vector<uint8_t> humansBlob(const std::vector<std::pair<uint16_t, uint64_t>>& moves) {
    std::vector<uint8_t> out;
    out.reserve(moves.size() * 10);
    for (const auto& [move, games] : moves) {
        out.push_back(static_cast<uint8_t>(move & 0xff));
        out.push_back(static_cast<uint8_t>(move >> 8));
        for (int b = 0; b < 8; ++b) out.push_back(static_cast<uint8_t>(games >> (8 * b)));
    }
    return out;
}

std::vector<std::pair<uint16_t, uint64_t>> humansOf(const void* data, int bytes) {
    std::vector<std::pair<uint16_t, uint64_t>> moves;
    const auto* p = static_cast<const uint8_t*>(data);
    for (int i = 0; i + 9 < bytes; i += 10) {
        uint64_t games = 0;
        for (int b = 0; b < 8; ++b) games |= static_cast<uint64_t>(p[i + 2 + b]) << (8 * b);
        moves.emplace_back(static_cast<uint16_t>(p[i] | p[i + 1] << 8), games);
    }
    return moves;
}

std::vector<uint16_t> pvOf(const void* data, int bytes) {
    std::vector<uint16_t> pv;
    const auto* p = static_cast<const uint8_t*>(data);
    for (int i = 0; i + 1 < bytes && pv.size() < PV_KEPT; i += 2)
        pv.push_back(static_cast<uint16_t>(p[i] | p[i + 1] << 8));
    return pv;
}

constexpr const char* SCHEMA = R"sql(
CREATE TABLE IF NOT EXISTS meta(name TEXT PRIMARY KEY, value TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS engines(id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE);
CREATE TABLE IF NOT EXISTS positions(key INTEGER PRIMARY KEY, board BLOB NOT NULL, mark INTEGER NOT NULL DEFAULT 0,
    note TEXT NOT NULL DEFAULT '');
CREATE TABLE IF NOT EXISTS searches(key INTEGER NOT NULL, engine INTEGER NOT NULL, depth INTEGER, seldepth INTEGER,
    cp INTEGER, mate INTEGER, w INTEGER, d INTEGER, l INTEGER, millis INTEGER, nodes INTEGER, at INTEGER, pv BLOB,
    PRIMARY KEY(key, engine)) WITHOUT ROWID;
CREATE TABLE IF NOT EXISTS edges(key INTEGER NOT NULL, move INTEGER NOT NULL, child INTEGER NOT NULL,
    origin INTEGER NOT NULL, mark INTEGER NOT NULL, engine INTEGER, depth INTEGER, seldepth INTEGER, cp INTEGER,
    mate INTEGER, w INTEGER, d INTEGER, l INTEGER, millis INTEGER, nodes INTEGER, at INTEGER, pv BLOB,
    PRIMARY KEY(key, move)) WITHOUT ROWID;
CREATE TABLE IF NOT EXISTS humans(key INTEGER PRIMARY KEY, at INTEGER NOT NULL, games INTEGER NOT NULL,
    moves BLOB NOT NULL);
INSERT OR IGNORE INTO meta VALUES('version', '1');
)sql";

}  // namespace

class AnalysisStore::Impl {
   public:
    explicit Impl(const fs::path& dir) : dir_(dir) {
        std::error_code ec;
        fs::create_directories(dir, ec);
        lock_           = std::make_unique<tour::FolderLock>(dir);
        const auto file = (dir / "analyses.db").u8string();
        if (sqlite3_open_v2(reinterpret_cast<const char*>(file.c_str()), &db_,
                            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOMUTEX, nullptr) != SQLITE_OK) {
            const std::string why = db_ ? sqlite3_errmsg(db_) : "out of memory";
            sqlite3_close(db_);
            db_ = nullptr;
            throw std::runtime_error("cannot open " + (dir / "analyses.db").string() + ": " + why);
        }
        sqlite3_busy_timeout(db_, 2000);
        exec("PRAGMA journal_mode=WAL");
        exec(tour::syncToDisk() ? "PRAGMA synchronous=FULL" : "PRAGMA synchronous=OFF");
        exec(SCHEMA);
        load();
    }
    ~Impl() {
        for (auto* s : {put_position_, put_search_, put_edge_, mark_edge_, put_engine_, put_humans_})
            sqlite3_finalize(s);
        if (db_) sqlite3_close(db_);
    }

    void exec(const char* sql) {
        char* message = nullptr;
        if (sqlite3_exec(db_, sql, nullptr, nullptr, &message) != SQLITE_OK) {
            const std::string why = message ? message : sqlite3_errmsg(db_);
            sqlite3_free(message);
            throw std::runtime_error("the analyses' database " + (dir_ / "analyses.db").string() + ": " + why);
        }
    }

    sqlite3_stmt* prepare(sqlite3_stmt*& stmt, const char* sql) {
        if (!stmt && sqlite3_prepare_v3(db_, sql, -1, SQLITE_PREPARE_PERSISTENT, &stmt, nullptr) != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db_));
        sqlite3_reset(stmt);
        sqlite3_clear_bindings(stmt);
        return stmt;
    }

    void step(sqlite3_stmt* stmt) {
        const int rc = sqlite3_step(stmt);
        sqlite3_reset(stmt);
        if (rc != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
    }

    static void bindSearch(sqlite3_stmt* st, int first, const EngineSearch& s) {
        sqlite3_bind_int(st, first, s.engine);
        sqlite3_bind_int(st, first + 1, s.depth);
        sqlite3_bind_int(st, first + 2, s.seldepth);
        sqlite3_bind_int(st, first + 3, s.cp);
        sqlite3_bind_int(st, first + 4, s.mate);
        sqlite3_bind_int(st, first + 5, s.wdl[0]);
        sqlite3_bind_int(st, first + 6, s.wdl[1]);
        sqlite3_bind_int(st, first + 7, s.wdl[2]);
        sqlite3_bind_int64(st, first + 8, s.millis);
        sqlite3_bind_int64(st, first + 9, static_cast<sqlite3_int64>(s.nodes));
        sqlite3_bind_int64(st, first + 10, s.at);
        const auto blob = pvBlob(s.pv);
        sqlite3_bind_blob(st, first + 11, blob.data(), static_cast<int>(blob.size()), SQLITE_TRANSIENT);
    }

    static EngineSearch searchAt(sqlite3_stmt* st, int first) {
        EngineSearch s;
        s.engine   = static_cast<uint16_t>(sqlite3_column_int(st, first));
        s.depth    = static_cast<uint16_t>(sqlite3_column_int(st, first + 1));
        s.seldepth = static_cast<uint16_t>(sqlite3_column_int(st, first + 2));
        s.cp       = sqlite3_column_int(st, first + 3);
        s.mate     = static_cast<int16_t>(sqlite3_column_int(st, first + 4));
        s.wdl      = {static_cast<uint16_t>(sqlite3_column_int(st, first + 5)),
                      static_cast<uint16_t>(sqlite3_column_int(st, first + 6)),
                      static_cast<uint16_t>(sqlite3_column_int(st, first + 7))};
        s.millis   = static_cast<uint32_t>(sqlite3_column_int64(st, first + 8));
        s.nodes    = static_cast<uint64_t>(sqlite3_column_int64(st, first + 9));
        s.at       = sqlite3_column_int64(st, first + 10);
        s.pv       = pvOf(sqlite3_column_blob(st, first + 11), sqlite3_column_bytes(st, first + 11));
        return s;
    }

    void load() {
        sqlite3_stmt* st = nullptr;
        auto query       = [&](const char* sql) {
            sqlite3_finalize(st);
            st = nullptr;
            if (sqlite3_prepare_v2(db_, sql, -1, &st, nullptr) != SQLITE_OK)
                throw std::runtime_error(sqlite3_errmsg(db_));
        };
        try {
            query("SELECT id, name FROM engines ORDER BY id");
            while (sqlite3_step(st) == SQLITE_ROW) {
                const auto id    = static_cast<std::size_t>(sqlite3_column_int(st, 0));
                const auto* name = reinterpret_cast<const char*>(sqlite3_column_text(st, 1));
                if (names_.size() <= id) names_.resize(id + 1);
                names_[id] = name ? name : "";
            }
            if (names_.empty()) names_.emplace_back();  // 0: no engine
            query("SELECT key, board, mark, note FROM positions");
            while (sqlite3_step(st) == SQLITE_ROW) {
                AnalysisNode node;
                if (sqlite3_column_bytes(st, 1) != static_cast<int>(node.board.size())) continue;
                std::memcpy(node.board.data(), sqlite3_column_blob(st, 1), node.board.size());
                node.mark = static_cast<PositionMark>(sqlite3_column_int(st, 2));
                if (const auto* note = sqlite3_column_text(st, 3)) node.note = reinterpret_cast<const char*>(note);
                nodes_.emplace(static_cast<uint64_t>(sqlite3_column_int64(st, 0)), std::move(node));
            }
            query("SELECT key, engine, depth, seldepth, cp, mate, w, d, l, millis, nodes, at, pv FROM searches");
            while (sqlite3_step(st) == SQLITE_ROW) {
                const auto it = nodes_.find(static_cast<uint64_t>(sqlite3_column_int64(st, 0)));
                if (it != nodes_.end()) it->second.searches.push_back(searchAt(st, 1));
            }
            query(
                "SELECT key, move, child, origin, mark, engine, depth, seldepth, cp, mate, w, d, l, millis, nodes, at,"
                " pv FROM edges");
            while (sqlite3_step(st) == SQLITE_ROW) {
                const auto it = nodes_.find(static_cast<uint64_t>(sqlite3_column_int64(st, 0)));
                if (it == nodes_.end()) continue;
                AnalysisEdge e;
                e.move   = static_cast<uint16_t>(sqlite3_column_int(st, 1));
                e.child  = static_cast<uint64_t>(sqlite3_column_int64(st, 2));
                e.origin = static_cast<EdgeOrigin>(sqlite3_column_int(st, 3));
                e.mark   = static_cast<EdgeMark>(sqlite3_column_int(st, 4));
                if (sqlite3_column_type(st, 5) != SQLITE_NULL) e.search = searchAt(st, 5);
                it->second.edges.push_back(std::move(e));
            }
            query("SELECT key, at, games, moves FROM humans");
            while (sqlite3_step(st) == SQLITE_ROW) {
                HumanMoves h;
                h.at    = sqlite3_column_int64(st, 1);
                h.games = static_cast<uint64_t>(sqlite3_column_int64(st, 2));
                h.moves = humansOf(sqlite3_column_blob(st, 3), sqlite3_column_bytes(st, 3));
                humans_.emplace(static_cast<uint64_t>(sqlite3_column_int64(st, 0)), std::move(h));
            }
        } catch (...) {
            sqlite3_finalize(st);
            throw;
        }
        sqlite3_finalize(st);
    }

    // The node of `board`, made when it is not there; nullptr when another position holds its key.
    AnalysisNode* nodeFor(const chess::Board& board, uint64_t key, bool& made) {
        made          = false;
        const auto pk = chess::Board::Compact::encode(board);
        const auto it = nodes_.find(key);
        if (it != nodes_.end()) return samePosition(it->second.board, pk) ? &it->second : nullptr;
        AnalysisNode node;
        node.board = pk;
        made       = true;
        return &nodes_.emplace(key, std::move(node)).first->second;
    }

    void putPosition(uint64_t key, const AnalysisNode& node) {
        auto* st = prepare(put_position_, "INSERT OR REPLACE INTO positions(key, board, mark, note) VALUES(?,?,?,?)");
        sqlite3_bind_int64(st, 1, static_cast<sqlite3_int64>(key));
        sqlite3_bind_blob(st, 2, node.board.data(), static_cast<int>(node.board.size()), SQLITE_TRANSIENT);
        sqlite3_bind_int(st, 3, static_cast<int>(node.mark));
        sqlite3_bind_text(st, 4, node.note.c_str(), static_cast<int>(node.note.size()), SQLITE_TRANSIENT);
        step(st);
    }

    void putSearch(uint64_t key, const EngineSearch& s) {
        auto* st = prepare(put_search_,
                           "INSERT OR REPLACE INTO searches(key, engine, depth, seldepth, cp, mate, w, d, l, millis, "
                           "nodes, at, pv) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?)");
        sqlite3_bind_int64(st, 1, static_cast<sqlite3_int64>(key));
        bindSearch(st, 2, s);
        step(st);
    }

    void putEdge(uint64_t key, const AnalysisEdge& e) {
        auto* st = prepare(put_edge_,
                           "INSERT OR REPLACE INTO edges(key, move, child, origin, mark, engine, depth, seldepth, cp, "
                           "mate, w, d, l, millis, nodes, at, pv) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
        sqlite3_bind_int64(st, 1, static_cast<sqlite3_int64>(key));
        sqlite3_bind_int(st, 2, e.move);
        sqlite3_bind_int64(st, 3, static_cast<sqlite3_int64>(e.child));
        sqlite3_bind_int(st, 4, static_cast<int>(e.origin));
        sqlite3_bind_int(st, 5, static_cast<int>(e.mark));
        if (e.search) bindSearch(st, 6, *e.search);
        step(st);
    }

    // Runs `body` in a transaction: committed when it returns, rolled back when it throws.
    template <class F>
    bool transaction(F&& body) {
        try {
            exec("BEGIN IMMEDIATE");
            try {
                body();
                exec("COMMIT");
            } catch (...) {
                char* ignored = nullptr;
                sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, &ignored);
                sqlite3_free(ignored);
                throw;
            }
            error_.clear();
            return true;
        } catch (const std::exception& e) {
            error_ = std::string("cannot write the analyses in ") + dir_.string() + ": " + e.what();
            return false;
        }
    }

    fs::path dir_;
    std::unique_ptr<tour::FolderLock> lock_;
    sqlite3* db_                = nullptr;
    sqlite3_stmt *put_position_ = nullptr, *put_search_ = nullptr, *put_edge_ = nullptr, *mark_edge_ = nullptr,
                 *put_engine_ = nullptr, *put_humans_ = nullptr;
    std::unordered_map<uint64_t, AnalysisNode> nodes_;
    std::unordered_map<uint64_t, HumanMoves> humans_;
    std::vector<std::string> names_;
    std::string error_;
};

AnalysisStore::AnalysisStore(const fs::path& dir) : impl_(std::make_unique<Impl>(dir)) {}
AnalysisStore::~AnalysisStore() = default;

uint16_t AnalysisStore::engineId(std::string_view name) {
    auto held   = lock();
    auto& names = impl_->names_;
    for (std::size_t i = 1; i < names.size(); ++i)
        if (names[i] == name) return static_cast<uint16_t>(i);
    if (names.size() >= 0xffff) return 0;
    const auto id = static_cast<uint16_t>(names.size());
    const bool ok = impl_->transaction([&] {
        auto* st = impl_->prepare(impl_->put_engine_, "INSERT INTO engines(id, name) VALUES(?,?)");
        sqlite3_bind_int(st, 1, id);
        sqlite3_bind_text(st, 2, name.data(), static_cast<int>(name.size()), SQLITE_TRANSIENT);
        impl_->step(st);
    });
    if (!ok) return 0;
    names.emplace_back(name);
    return id;
}

std::string AnalysisStore::engineName(uint16_t id) const {
    auto held = lock();
    return engineNameLocked(id);
}

std::string AnalysisStore::engineNameLocked(uint16_t id) const {
    return id < impl_->names_.size() ? impl_->names_[id] : std::string();
}

bool AnalysisStore::addSearch(const chess::Board& board, const EngineSearch& search) {
    auto held      = lock();
    const auto key = analysisKey(board);
    bool made      = false;
    auto* node     = impl_->nodeFor(board, key, made);
    if (!node) return false;
    EngineSearch s = search;
    if (s.pv.size() > PV_KEPT) s.pv.resize(PV_KEPT);
    auto* old = const_cast<EngineSearch*>(node->of(s.engine));
    if (old && !deeper(s, *old)) return true;
    const bool ok = impl_->transaction([&] {
        if (made) impl_->putPosition(key, *node);
        impl_->putSearch(key, s);
    });
    if (!ok) {
        if (made) impl_->nodes_.erase(key);
        return false;
    }
    if (old)
        *old = std::move(s);
    else
        node->searches.push_back(std::move(s));
    return true;
}

bool AnalysisStore::addEdge(const chess::Board& board, chess::Move move, EdgeOrigin origin,
                            const EngineSearch* search) {
    auto held      = lock();
    const auto key = analysisKey(board);
    bool made      = false;
    auto* node     = impl_->nodeFor(board, key, made);
    if (!node) return false;
    AnalysisEdge edge;
    edge.move   = move.move();
    edge.origin = origin;
    if (search) {
        edge.search = *search;
        if (edge.search->pv.size() > PV_KEPT) edge.search->pv.resize(PV_KEPT);
    }
    auto* old = const_cast<AnalysisEdge*>(node->edge(edge.move));
    if (old) {
        if (!search || (old->search && !deeper(*edge.search, *old->search))) return true;
        edge.origin = old->origin;
        edge.mark   = old->mark;
        edge.child  = old->child;
    } else {
        chess::Board after = board;
        after.makeMove(move);
        edge.child = analysisKey(after);
    }
    const bool ok = impl_->transaction([&] {
        if (made) impl_->putPosition(key, *node);
        impl_->putEdge(key, edge);
    });
    if (!ok) {
        if (made) impl_->nodes_.erase(key);
        return false;
    }
    if (old)
        *old = std::move(edge);
    else
        node->edges.push_back(std::move(edge));
    return true;
}

bool AnalysisStore::markEdge(const chess::Board& board, chess::Move move, EdgeMark mark) {
    auto held     = lock();
    const auto it = impl_->nodes_.find(analysisKey(board));
    if (it == impl_->nodes_.end()) return false;
    auto* edge = const_cast<AnalysisEdge*>(it->second.edge(move.move()));
    if (!edge) return false;
    if (edge->mark == mark) return true;
    const auto was = edge->mark;
    edge->mark     = mark;
    const bool ok  = impl_->transaction([&] { impl_->putEdge(it->first, *edge); });
    if (!ok) edge->mark = was;
    return ok;
}

bool AnalysisStore::markPosition(const chess::Board& board, PositionMark mark, std::string note) {
    auto held      = lock();
    const auto key = analysisKey(board);
    bool made      = false;
    auto* node     = impl_->nodeFor(board, key, made);
    if (!node) return false;
    AnalysisNode changed = *node;
    changed.mark         = mark;
    changed.note         = std::move(note);
    const bool ok        = impl_->transaction([&] { impl_->putPosition(key, changed); });
    if (!ok) {
        if (made) impl_->nodes_.erase(key);
        return false;
    }
    node->mark = changed.mark;
    node->note = std::move(changed.note);
    return true;
}

bool AnalysisStore::keepHumans(const chess::Board& board, const HumanMoves& humans) {
    auto held      = lock();
    const auto key = analysisKey(board);
    const bool ok  = impl_->transaction([&] {
        auto* st =
            impl_->prepare(impl_->put_humans_, "INSERT OR REPLACE INTO humans(key, at, games, moves) VALUES(?,?,?,?)");
        sqlite3_bind_int64(st, 1, static_cast<sqlite3_int64>(key));
        sqlite3_bind_int64(st, 2, humans.at);
        sqlite3_bind_int64(st, 3, static_cast<sqlite3_int64>(humans.games));
        // An empty blob given as a null pointer would be NULL: a position no one played binds a blob of no byte.
        const auto blob = humansBlob(humans.moves);
        if (blob.empty())
            sqlite3_bind_zeroblob(st, 4, 0);
        else
            sqlite3_bind_blob(st, 4, blob.data(), static_cast<int>(blob.size()), SQLITE_TRANSIENT);
        impl_->step(st);
    });
    if (ok) impl_->humans_[key] = humans;
    return ok;
}

std::optional<HumanMoves> AnalysisStore::humans(uint64_t key) const {
    auto held     = lock();
    const auto it = impl_->humans_.find(key);
    if (it == impl_->humans_.end()) return std::nullopt;
    return it->second;
}

std::size_t AnalysisStore::humansKept() const {
    auto held = lock();
    return impl_->humans_.size();
}

const AnalysisNode* AnalysisStore::find(uint64_t key) const {
    const auto it = impl_->nodes_.find(key);
    return it == impl_->nodes_.end() ? nullptr : &it->second;
}

std::size_t AnalysisStore::size() const {
    auto held = lock();
    return impl_->nodes_.size();
}

std::optional<AnalysisNode> AnalysisStore::node(const chess::Board& board) const {
    auto held = lock();
    if (const auto* n = find(analysisKey(board))) return *n;
    return std::nullopt;
}

void AnalysisStore::forEachLocked(const std::function<void(uint64_t, const AnalysisNode&)>& f) const {
    for (const auto& [key, node] : impl_->nodes_) f(key, node);
}

uint64_t AnalysisStore::diskBytes() const {
    uint64_t total = 0;
    for (const char* name : {"analyses.db", "analyses.db-wal"}) {
        std::error_code ec;
        const auto size = fs::file_size(impl_->dir_ / name, ec);
        if (!ec) total += size;
    }
    return total;
}

std::string AnalysisStore::error() const {
    auto held = lock();
    return impl_->error_;
}

}  // namespace fcg::study
