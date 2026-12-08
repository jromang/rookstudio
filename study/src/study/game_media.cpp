#include "game_media.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <system_error>

#include "game_tree.hpp"

namespace fcg::study {

namespace fs = std::filesystem;

namespace {

std::string text(const fs::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

}  // namespace

nlohmann::json mediaJson(const GameMedia& media) {
    nlohmann::json j = media.other.is_object() ? media.other : nlohmann::json::object();
    j["version"]     = std::max(media.version, MEDIA_VERSION);
    if (media.video) {
        j["video"] = {
            {"file", media.video->file}, {"linked", media.video->linked}, {"duration", media.video->duration}};
    } else {
        j.erase("video");
    }
    auto marks = nlohmann::json::array();
    for (const auto& m : media.marks) marks.push_back({{"path", m.path}, {"time", m.time}});
    j["marks"] = std::move(marks);
    return j;
}

GameMedia mediaFromJson(const nlohmann::json& j) {
    GameMedia media;
    if (!j.is_object()) return media;
    media.other = j;
    media.other.erase("version");
    media.other.erase("video");
    media.other.erase("marks");
    if (const auto it = j.find("version"); it != j.end() && it->is_number_integer()) media.version = it->get<int>();
    if (const auto it = j.find("video"); it != j.end() && it->is_object()) {
        MediaVideo v;
        v.file     = it->value("file", std::string());
        v.linked   = it->value("linked", false);
        v.duration = it->value("duration", 0.0);
        if (!v.file.empty()) media.video = std::move(v);
    }
    if (const auto it = j.find("marks"); it != j.end() && it->is_array()) {
        for (const auto& m : *it) {
            if (!m.is_object() || !m.contains("path") || !m["path"].is_array()) continue;
            MediaMark mark;
            for (const auto& san : m["path"])
                if (san.is_string()) mark.path.push_back(san.get<std::string>());
            mark.time = m.value("time", 0.0);
            if (!mark.path.empty() && mark.path.size() == m["path"].size()) media.marks.push_back(std::move(mark));
        }
        std::stable_sort(media.marks.begin(), media.marks.end(),
                         [](const MediaMark& a, const MediaMark& b) { return a.time < b.time; });
    }
    return media;
}

fs::path mediaRoot(const fs::path& database) {
    auto p = database;
    if (p.filename().empty()) p = p.parent_path();  // a folder written with its separator at the end
    return p.parent_path() / (p.filename().u8string() + u8".media");
}

fs::path mediaFolder(const fs::path& root, std::string_view id) {
    return root / fs::path(std::u8string(id.begin(), id.end()));
}

std::string mediaId(const ReplayGame& game) {
    const auto id = game.header(std::string(MEDIA_TAG));
    return validMediaId(id) ? id : std::string();
}

void setMediaId(ReplayGame& game, std::string_view id) {
    std::erase_if(game.headers, [](const auto& h) { return h.first == MEDIA_TAG; });
    if (!id.empty()) game.headers.emplace_back(std::string(MEDIA_TAG), std::string(id));
}

bool validMediaId(std::string_view id) {
    if (id.empty() || id.size() > 64) return false;
    return std::all_of(id.begin(), id.end(),
                       [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'; });
}

std::string newMediaId(const fs::path& root) {
    static constexpr char LETTERS[] = "abcdefghijkmnpqrstuvwxyz23456789";  // no l, o, 0, 1: read back without doubt
    std::random_device device;
    std::mt19937_64 random((static_cast<uint64_t>(device()) << 32) ^ device());
    std::uniform_int_distribution<std::size_t> pick(0, sizeof LETTERS - 2);
    for (;;) {
        std::string id;
        for (int i = 0; i < 8; ++i) id += LETTERS[pick(random)];
        std::error_code ec;
        if (!fs::exists(mediaFolder(root, id), ec)) return id;
    }
}

std::optional<GameMedia> readMedia(const fs::path& folder, std::string* error) {
    const auto file = folder / MEDIA_FILE;
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        if (error) *error = "cannot read " + text(file);
        return std::nullopt;
    }
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto j = nlohmann::json::parse(bytes, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        if (error) *error = text(file) + " is not a media file";
        return std::nullopt;
    }
    return mediaFromJson(j);
}

bool writeMedia(const fs::path& folder, const GameMedia& media, std::string* error) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    const auto file = folder / MEDIA_FILE;
    auto temporary  = file;
    temporary += ".new";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out << mediaJson(media).dump(1) << '\n';
        out.close();
        if (!out) {
            if (error) *error = "cannot write " + text(temporary);
            fs::remove(temporary, ec);
            return false;
        }
    }
    fs::rename(temporary, file, ec);
    if (ec) {
        if (error) *error = "cannot write " + text(file) + ": " + ec.message();
        fs::remove(temporary, ec);
        return false;
    }
    return true;
}

fs::path videoPath(const fs::path& folder, const MediaVideo& video) {
    const fs::path file(std::u8string(video.file.begin(), video.file.end()));
    return video.linked ? file : folder / file.filename();
}

bool copyMediaFolder(const fs::path& from, const fs::path& to, std::string* error) {
    std::error_code ec;
    if (fs::exists(to, ec)) {
        if (error) *error = text(to) + " is there already";
        return false;
    }
    fs::create_directories(to.parent_path(), ec);
    fs::copy(from, to, fs::copy_options::recursive, ec);
    if (ec) {
        if (error) *error = "cannot copy " + text(from) + " to " + text(to) + ": " + ec.message();
        fs::remove_all(to, ec);
        return false;
    }
    return true;
}

bool moveMediaFolder(const fs::path& from, const fs::path& to, std::string* error) {
    std::error_code ec;
    if (fs::exists(to, ec)) {
        if (error) *error = text(to) + " is there already";
        return false;
    }
    fs::create_directories(to.parent_path(), ec);
    fs::rename(from, to, ec);
    if (!ec) return true;
    // Another file system: copied, then removed.
    if (!copyMediaFolder(from, to, error)) return false;
    fs::remove_all(from, ec);
    return true;
}

std::optional<std::string> carryMedia(const fs::path& from, const fs::path& root, bool move, std::string* error) {
    const auto id   = text(from.filename());
    const bool here = from.parent_path() == root;
    if (here && move) return id;
    auto new_id = id;
    auto to     = mediaFolder(root, id);
    std::error_code ec;
    if (here || fs::exists(to, ec)) {
        new_id = newMediaId(root);
        to     = mediaFolder(root, new_id);
    }
    const bool ok = move ? moveMediaFolder(from, to, error) : copyMediaFolder(from, to, error);
    if (!ok) return std::nullopt;
    return new_id;
}

MovePath movePath(const GameTree& tree, int line, int ply) {
    MovePath out;
    if (ply <= 0) return out;
    const auto moves = lineOf(tree, line).moves;
    const auto n     = std::min<std::size_t>(static_cast<std::size_t>(ply), moves.size());
    for (std::size_t i = 0; i < n; ++i) out.push_back(moves[i].san);
    return out;
}

namespace {

// Every line's moves from the start, in SAN: the game first, then its variations in their order.
std::vector<std::pair<int, std::vector<std::string>>> lineSans(const GameTree& tree) {
    std::vector<std::pair<int, std::vector<std::string>>> out;
    for (int line = -1; line < static_cast<int>(tree.variations.size()); ++line) {
        std::vector<std::string> sans;
        for (const auto& m : lineOf(tree, line).moves) sans.push_back(m.san);
        out.emplace_back(line, std::move(sans));
    }
    return out;
}

std::optional<std::pair<int, int>> placeIn(const GameTree& tree,
                                           const std::vector<std::pair<int, std::vector<std::string>>>& lines,
                                           const MovePath& path) {
    if (path.empty()) return std::nullopt;
    for (const auto& [line, sans] : lines) {
        if (sans.size() < path.size() || !std::equal(path.begin(), path.end(), sans.begin())) continue;
        const int ply = static_cast<int>(path.size());
        return std::pair{ownerOf(tree, line, ply - 1), ply};
    }
    return std::nullopt;
}

}  // namespace

std::optional<std::pair<int, int>> pathPlace(const GameTree& tree, const MovePath& path) {
    return placeIn(tree, lineSans(tree), path);
}

std::vector<std::optional<std::pair<int, int>>> markPlaces(const GameTree& tree, const std::vector<MediaMark>& marks) {
    std::vector<std::optional<std::pair<int, int>>> out;
    if (marks.empty()) return out;
    const auto lines = lineSans(tree);
    for (const auto& m : marks) out.push_back(placeIn(tree, lines, m.path));
    return out;
}

void setMark(GameMedia& media, MovePath path, double time) {
    removeMark(media, path);
    MediaMark mark{std::move(path), std::max(0.0, time)};
    const auto at = std::upper_bound(media.marks.begin(), media.marks.end(), mark.time,
                                     [](double t, const MediaMark& m) { return t < m.time; });
    media.marks.insert(at, std::move(mark));
}

bool removeMark(GameMedia& media, const MovePath& path) {
    return std::erase_if(media.marks, [&](const MediaMark& m) { return m.path == path; }) > 0;
}

std::optional<std::size_t> markBefore(const GameMedia& media,
                                      const std::vector<std::optional<std::pair<int, int>>>& places, double time) {
    std::optional<std::size_t> found;
    for (std::size_t i = 0; i < media.marks.size() && i < places.size(); ++i) {
        if (media.marks[i].time > time + 1e-6) break;
        if (places[i]) found = i;
    }
    return found;
}

}  // namespace fcg::study
