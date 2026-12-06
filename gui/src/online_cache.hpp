#pragma once

// Lichess's answers kept in the profile, so that a position is asked once: the tables' for good (their verdicts do not
// change), the cloud's a month (view_board_online.cpp), the explorer's (opening_report.cpp). They are kept in
// lichess-cache/answers.db (#230, study/answer_store.hpp); an answer kept before in a file of its own
// (lichess-cache/<kind>/<hash>.json) is read the first time it is needed and copied into the database, the file left
// where it is.

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "lichess_api.hpp"

namespace fcg {

// The database of the answers kept.
[[nodiscard]] std::filesystem::path lichessAnswersFile(const std::filesystem::path& root);

[[nodiscard]] std::optional<lichess::Tablebase> cachedTablebase(const std::filesystem::path& root,
                                                                const std::string& fen);
void keepTablebase(const std::filesystem::path& root, const std::string& fen, const lichess::Tablebase& t);
// The tables' main line from a position (lichess::tablebaseMainline()), kept for good too (#42).
[[nodiscard]] std::optional<std::vector<std::string>> cachedTablebaseLine(const std::filesystem::path& root,
                                                                          const std::string& fen);
void keepTablebaseLine(const std::filesystem::path& root, const std::string& fen, const std::vector<std::string>& line);

}  // namespace fcg
