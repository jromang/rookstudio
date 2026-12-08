#include "repertoire_watch.hpp"

#include <algorithm>
#include <fstream>
#include <system_error>

#include <chess.hpp>
#include <json.hpp>
#include <study/scan_board.hpp>
#include <tour/files.hpp>

namespace fs = std::filesystem;

namespace fcg {

namespace {

std::optional<nlohmann::json> readJson(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return std::nullopt;
    try {
        auto j = nlohmann::json::parse(in);
        if (j.is_object()) return j;
    } catch (const std::exception&) {
        // a file cut short: as if there were none
    }
    return std::nullopt;
}

void writeJson(const fs::path& file, const nlohmann::json& j) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    tour::replaceFile(file, j.dump(2) + "\n");
}

std::map<std::string, uint64_t> marksOf(const nlohmann::json& j, const char* key) {
    std::map<std::string, uint64_t> out;
    const auto it = j.find(key);
    if (it == j.end() || !it->is_object()) return out;
    for (const auto& [folder, games] : it->items())
        if (games.is_number_unsigned()) out[folder] = games.get<uint64_t>();
    return out;
}

}  // namespace

LinesSeen readLinesSeen(const fs::path& profile) {
    LinesSeen out;
    const auto j = readJson(profile / "repertoires" / "lines-seen.json");
    if (!j) return out;
    out.seen   = marksOf(*j, "seen");
    out.before = marksOf(*j, "before");
    if (const auto it = j->find("at"); it != j->end() && it->is_number_integer()) out.at = it->get<int64_t>();
    if (const auto it = j->find("before_at"); it != j->end() && it->is_number_integer())
        out.before_at = it->get<int64_t>();
    return out;
}

void writeLinesSeen(const fs::path& profile, const LinesSeen& seen) {
    nlohmann::json j = {{"seen", seen.seen}, {"before", seen.before}, {"at", seen.at}, {"before_at", seen.before_at}};
    writeJson(profile / "repertoires" / "lines-seen.json", j);
}

LinesSeen afterVisit(LinesSeen seen, const std::map<std::string, uint64_t>& games, int64_t now) {
    seen.before    = seen.seen;
    seen.before_at = seen.at;
    for (const auto& [folder, count] : games) seen.seen[folder] = count;
    seen.at = now;
    return seen;
}

uint64_t firstNew(const std::map<std::string, uint64_t>& marks, const std::string& folder, uint64_t games,
                  int64_t changed, int64_t now) {
    if (const auto it = marks.find(folder); it != marks.end()) return std::min(it->second, games);
    return changed > 0 && now - changed <= LINES_LATELY ? 0 : games;
}

FollowedPositions readFollowed(const fs::path& profile) {
    FollowedPositions out;
    const auto j = readJson(profile / "followed-positions.json");
    if (!j) return out;
    if (const auto it = j->find("positions"); it != j->end() && it->is_array())
        for (const auto& line : *it) {
            if (!line.is_array()) continue;
            std::vector<std::string> moves;
            for (const auto& m : line)
                if (m.is_string()) moves.push_back(m.get<std::string>());
            if (lineKey(moves)) out.lines.push_back(std::move(moves));
        }
    if (const auto it = j->find("repertoires"); it != j->end() && it->is_array())
        for (const auto& name : *it)
            if (name.is_string()) out.repertoires.push_back(name.get<std::string>());
    return out;
}

void writeFollowed(const fs::path& profile, const FollowedPositions& followed) {
    nlohmann::json j = {{"positions", followed.lines}, {"repertoires", followed.repertoires}};
    writeJson(profile / "followed-positions.json", j);
}

std::optional<uint64_t> lineKey(const std::vector<std::string>& line) {
    chess::Board board;
    for (const auto& san : line) {
        chess::Move move = chess::Move::NO_MOVE;
        try {
            move = chess::uci::parseSan(board, san);
        } catch (...) {
        }
        if (move == chess::Move::NO_MOVE) return std::nullopt;
        board.makeMove<false>(move);
    }
    study::ScanBoard scan;
    if (!scan.set(board)) return std::nullopt;
    return scan.key();
}

}  // namespace fcg
