#include "answer_store.hpp"

#include <memory>
#include <stdexcept>
#include <system_error>

#include <sqlite3.h>

#include <tour/files.hpp>

namespace fcg::study {

namespace fs = std::filesystem;

namespace {

constexpr const char* SCHEMA =
    "CREATE TABLE IF NOT EXISTS answers(kind TEXT NOT NULL, key TEXT NOT NULL, at INTEGER NOT NULL, body TEXT NOT NULL,"
    " PRIMARY KEY(kind, key)) WITHOUT ROWID";

struct Closer {
    void operator()(sqlite3* db) const noexcept { sqlite3_close(db); }
};
using Db = std::unique_ptr<sqlite3, Closer>;

struct Finalizer {
    void operator()(sqlite3_stmt* st) const noexcept { sqlite3_finalize(st); }
};
using Statement = std::unique_ptr<sqlite3_stmt, Finalizer>;

std::string reason(sqlite3* db, const fs::path& file) {
    return file.string() + ": " + (db ? sqlite3_errmsg(db) : "out of memory");
}

void exec(sqlite3* db, const char* sql, const fs::path& file) {
    char* message = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &message) != SQLITE_OK) {
        const std::string why = message ? message : sqlite3_errmsg(db);
        sqlite3_free(message);
        throw std::runtime_error(file.string() + ": " + why);
    }
}

// The database opened; with `create`, made with its table when it is not there. Throws std::runtime_error with the
// reason; nullptr when it is not there and `create` is false.
Db open(const fs::path& file, bool create) {
    std::error_code ec;
    if (!create && !fs::exists(file, ec)) return nullptr;
    if (create && file.has_parent_path()) fs::create_directories(file.parent_path(), ec);
    sqlite3* raw    = nullptr;
    const auto name = file.u8string();
    const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_NOMUTEX | (create ? SQLITE_OPEN_CREATE : 0);
    if (sqlite3_open_v2(reinterpret_cast<const char*>(name.c_str()), &raw, flags, nullptr) != SQLITE_OK) {
        const auto why = reason(raw, file);
        sqlite3_close(raw);
        throw std::runtime_error(why);
    }
    Db db(raw);
    sqlite3_busy_timeout(db.get(), 5000);  // another program, or a job of this one, writing
    // A cache: a power loss may lose the last answers, never leave the database damaged.
    exec(db.get(), tour::syncToDisk() ? "PRAGMA synchronous=NORMAL" : "PRAGMA synchronous=OFF", file);
    exec(db.get(), SCHEMA, file);
    return db;
}

Statement prepare(sqlite3* db, const char* sql, const fs::path& file) {
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &st, nullptr) != SQLITE_OK) throw std::runtime_error(reason(db, file));
    return Statement(st);
}

void bindText(sqlite3_stmt* st, int at, std::string_view text) {
    sqlite3_bind_text(st, at, text.data(), static_cast<int>(text.size()), SQLITE_TRANSIENT);
}

}  // namespace

std::optional<KeptAnswer> keptAnswer(const fs::path& file, std::string_view kind, std::string_view key,
                                     std::string* error) {
    if (error) error->clear();
    try {
        const auto db = open(file, false);
        if (!db) return std::nullopt;
        const auto st = prepare(db.get(), "SELECT at, body FROM answers WHERE kind=? AND key=?", file);
        bindText(st.get(), 1, kind);
        bindText(st.get(), 2, key);
        const int rc = sqlite3_step(st.get());
        if (rc == SQLITE_DONE) return std::nullopt;
        if (rc != SQLITE_ROW) throw std::runtime_error(reason(db.get(), file));
        KeptAnswer a;
        a.at = sqlite3_column_int64(st.get(), 0);
        if (const auto* text = sqlite3_column_text(st.get(), 1))
            a.body.assign(reinterpret_cast<const char*>(text),
                          static_cast<std::size_t>(sqlite3_column_bytes(st.get(), 1)));
        return a;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return std::nullopt;
    }
}

bool keepAnswer(const fs::path& file, std::string_view kind, std::string_view key, int64_t at, std::string_view body,
                std::string* error) {
    if (error) error->clear();
    try {
        const auto db = open(file, true);
        const auto st = prepare(db.get(), "INSERT OR REPLACE INTO answers(kind, key, at, body) VALUES(?,?,?,?)", file);
        bindText(st.get(), 1, kind);
        bindText(st.get(), 2, key);
        sqlite3_bind_int64(st.get(), 3, at);
        bindText(st.get(), 4, body);
        if (sqlite3_step(st.get()) != SQLITE_DONE) throw std::runtime_error(reason(db.get(), file));
        return true;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

std::size_t keptAnswers(const fs::path& file, std::string_view kind) {
    try {
        const auto db = open(file, false);
        if (!db) return 0;
        const auto st = prepare(db.get(), "SELECT count(*) FROM answers WHERE kind=?", file);
        bindText(st.get(), 1, kind);
        return sqlite3_step(st.get()) == SQLITE_ROW ? static_cast<std::size_t>(sqlite3_column_int64(st.get(), 0)) : 0;
    } catch (const std::exception&) {
        return 0;
    }
}

}  // namespace fcg::study
