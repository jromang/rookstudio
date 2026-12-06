#pragma once

// Answers of a service kept in the profile (#230): Lichess's tables, cloud and explorer, a body of text by kind and
// key with when it was kept, in a SQLite database (lichess-cache/answers.db) rather than a file per position. Each call
// opens the database and closes it: the answers are asked one position at a time, from the window and from jobs, and
// nothing stays open between them (a profile's folder can go, a test's scratch folder on Windows). A write is a
// transaction, whole or not at all after a crash; two programs on one profile wait for each other (a busy timeout), and
// neither loses an answer. A database that cannot be opened or read gives no answer: the service is asked again.

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace fcg::study {

struct KeptAnswer {
    int64_t at = 0;  // when it was kept, seconds since the epoch
    std::string body;
};

// The answer of `kind` and `key` in the database `file`; none when it is not there, nor when the database is not there
// or cannot be read (`error`, when given, says why: empty for an answer not kept).
[[nodiscard]] std::optional<KeptAnswer> keptAnswer(const std::filesystem::path& file, std::string_view kind,
                                                   std::string_view key, std::string* error = nullptr);
// Keeps it, replacing the one kept before; the database and its folder made when they are not there. False when it
// cannot be written, the reason in `error` when given.
bool keepAnswer(const std::filesystem::path& file, std::string_view kind, std::string_view key, int64_t at,
                std::string_view body, std::string* error = nullptr);
// How many answers of `kind` the database holds (0 when it cannot be read).
[[nodiscard]] std::size_t keptAnswers(const std::filesystem::path& file, std::string_view kind);

}  // namespace fcg::study
