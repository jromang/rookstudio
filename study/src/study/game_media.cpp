#include "game_media.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <sstream>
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
    if (media.lesson) {
        const auto& l = *media.lesson;
        auto chapters = nlohmann::json::array();
        for (const auto& c : l.chapters) chapters.push_back({{"title", c.title}, {"time", c.time}});
        auto steps = nlohmann::json::array();
        for (const auto& step : l.steps) steps.push_back(stepJson(step));
        j["lesson"] = {{"voice", l.voice},
                       {"duration", std::round(l.duration * 1000) / 1000},
                       {"chapters", std::move(chapters)},
                       {"steps", std::move(steps)}};
    } else {
        j.erase("lesson");
    }
    return j;
}

std::string mediaText(const GameMedia& media) {
    auto j = mediaJson(media);
    // The steps one a line: the rest indented as usual, then the steps put in place of a mark.
    std::string steps;
    if (const auto it = j.find("lesson"); it != j.end() && it->contains("steps")) {
        const auto& all = (*it)["steps"];
        if (!all.empty()) {
            steps = "[\n";
            for (std::size_t i = 0; i < all.size(); ++i)
                steps += "   " + all[i].dump() + (i + 1 < all.size() ? ",\n" : "\n");
            steps += "  ]";
            (*it)["steps"] = "@steps@";
        }
    }
    auto text = j.dump(1);
    if (!steps.empty())
        if (const auto at = text.find("\"@steps@\""); at != std::string::npos) text.replace(at, 9, steps);
    return text + "\n";
}

std::string pathText(const MovePath& path) {
    std::string out;
    for (const auto& san : path) out += (out.empty() ? "" : " ") + san;
    return out;
}

MovePath pathFromText(std::string_view text) {
    MovePath out;
    std::istringstream in{std::string(text)};
    for (std::string san; in >> san;) out.push_back(std::move(san));
    return out;
}

std::string marksText(const std::vector<BoardMark>& marks) {
    std::string out;
    const auto square = [](int sq) {
        return std::string{static_cast<char>('a' + sq % 8), static_cast<char>('1' + sq / 8)};
    };
    for (const auto& m : marks) {
        if (m.from < 0 || m.from > 63 || m.to > 63) continue;
        out += (out.empty() ? "" : " ") + std::string(1, m.colour) + square(m.from) + (m.to >= 0 ? square(m.to) : "");
    }
    return out;
}

std::vector<BoardMark> marksFromText(std::string_view text) {
    std::vector<BoardMark> out;
    std::istringstream in{std::string(text)};
    const auto square = [](char f, char r) {
        return f >= 'a' && f <= 'h' && r >= '1' && r <= '8' ? (r - '1') * 8 + (f - 'a') : -1;
    };
    for (std::string w; in >> w;) {
        if (w.size() != 3 && w.size() != 5) continue;
        BoardMark m;
        m.colour = w[0];
        m.from   = static_cast<int8_t>(square(w[1], w[2]));
        if (w.size() == 5) m.to = static_cast<int8_t>(square(w[3], w[4]));
        if (m.from < 0 || (w.size() == 5 && m.to < 0)) continue;
        out.push_back(m);
    }
    return out;
}

nlohmann::json stepJson(const LessonStep& step) {
    nlohmann::json j = {{"t", std::round(step.time * 1000) / 1000},
                        {"k", step.kind == StepKind::Move    ? "move"
                              : step.kind == StepKind::Marks ? "marks"
                                                             : "show"}};
    if (!step.path.empty()) j["p"] = pathText(step.path);
    if (!step.arrows.empty()) j["a"] = marksText(step.arrows);
    if (!step.squares.empty()) j["s"] = marksText(step.squares);
    return j;
}

std::optional<LessonStep> stepFromJson(const nlohmann::json& j) {
    if (!j.is_object() || !j.contains("t") || !j["t"].is_number()) return std::nullopt;
    LessonStep step;
    step.time       = std::max(0.0, j["t"].get<double>());
    const auto kind = j.value("k", std::string("show"));
    step.kind       = kind == "move" ? StepKind::Move : kind == "marks" ? StepKind::Marks : StepKind::Show;
    step.path       = pathFromText(j.value("p", std::string()));
    step.arrows     = marksFromText(j.value("a", std::string()));
    step.squares    = marksFromText(j.value("s", std::string()));
    return step;
}

std::optional<LessonStep> stepFor(const std::optional<BoardShown>& last, const BoardShown& now, bool grew,
                                  double time) {
    if (last && *last == now) return std::nullopt;
    LessonStep step;
    step.time    = time;
    step.kind    = !last || last->path != now.path ? (grew ? StepKind::Move : StepKind::Show) : StepKind::Marks;
    step.path    = now.path;
    step.arrows  = now.arrows;
    step.squares = now.squares;
    return step;
}

std::optional<std::size_t> stepAt(const MediaLesson& lesson, double time) {
    const auto it = std::upper_bound(lesson.steps.begin(), lesson.steps.end(), time + 1e-6,
                                     [](double t, const LessonStep& s) { return t < s.time; });
    if (it == lesson.steps.begin()) return std::nullopt;
    return static_cast<std::size_t>(it - lesson.steps.begin() - 1);
}

std::optional<std::size_t> chapterAt(const MediaLesson& lesson, double time) {
    std::optional<std::size_t> out;
    for (std::size_t i = 0; i < lesson.chapters.size(); ++i)
        if (lesson.chapters[i].time <= time + 1e-6) out = i;
    return out;
}

std::vector<MediaMark> lessonMarks(const MediaLesson& lesson) {
    std::vector<MediaMark> out;
    std::map<MovePath, bool> seen;
    for (const auto& step : lesson.steps) {
        if (step.path.empty() || !seen.emplace(step.path, true).second) continue;
        out.push_back({step.path, step.time});
    }
    return out;
}

std::vector<bool> lessonMarksShown(const MediaLesson& lesson, const std::vector<MediaMark>& marks, double dwell) {
    std::map<MovePath, std::size_t> index;
    for (std::size_t i = 0; i < marks.size(); ++i) index.emplace(marks[i].path, i);
    std::vector<bool> out(marks.size(), false);
    const auto& steps = lesson.steps;
    std::map<MovePath, bool> seen;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const auto& step = steps[i];
        if (step.path.empty() || !seen.emplace(step.path, true).second) continue;  // its first visit only
        // How long the board stays on it: until it shows another position (its arrows drawn meanwhile count as
        // staying).
        double until = std::max(lesson.duration, step.time);
        for (std::size_t j = i + 1; j < steps.size(); ++j)
            if (steps[j].path != step.path) {
                until = steps[j].time;
                break;
            }
        if (until - step.time >= dwell - 1e-6)
            if (const auto it = index.find(step.path); it != index.end()) out[it->second] = true;
    }
    // The first move each chapter shows: its first step with a move, before the next chapter.
    for (std::size_t c = 0; c < lesson.chapters.size(); ++c) {
        const double from = lesson.chapters[c].time;
        const double to   = c + 1 < lesson.chapters.size() ? lesson.chapters[c + 1].time : 1e300;
        for (const auto& step : steps) {
            if (step.time < from - 1e-6 || step.path.empty()) continue;
            if (step.time >= to - 1e-6) break;
            if (const auto it = index.find(step.path); it != index.end()) out[it->second] = true;
            break;
        }
    }
    return out;
}

double LessonJournal::last() const {
    double t = base;
    for (const auto& c : chapters) t = std::max(t, c.time);
    for (const auto& s : steps) t = std::max(t, s.time);
    return t;
}

std::string journalHead(const LessonJournal& journal) {
    return nlohmann::json{{"journal", 1}, {"voice", journal.voice}, {"into", journal.into}, {"base", journal.base}}
               .dump() +
           "\n";
}

std::string journalLine(const LessonStep& step) { return stepJson(step).dump() + "\n"; }

std::string journalLine(const LessonChapter& chapter) {
    return nlohmann::json{{"chapter", chapter.title}, {"t", std::round(chapter.time * 1000) / 1000}}.dump() + "\n";
}

std::optional<LessonJournal> readJournal(const fs::path& folder) {
    std::ifstream in(folder / LESSON_JOURNAL, std::ios::binary);
    if (!in) return std::nullopt;
    LessonJournal journal;
    bool head = false;
    for (std::string line; std::getline(in, line);) {
        const auto j = nlohmann::json::parse(line, nullptr, false);
        if (j.is_discarded() || !j.is_object()) continue;  // a line cut short
        if (j.contains("journal")) {
            journal.voice = j.value("voice", std::string(LESSON_VOICE));
            journal.into  = j.value("into", journal.voice);
            journal.base  = j.value("base", 0.0);
            head          = true;
        } else if (j.contains("chapter") && j["chapter"].is_string()) {
            // A chapter named after it started: its line again, at the same time, with its title.
            const LessonChapter c{j["chapter"].get<std::string>(), j.value("t", 0.0)};
            if (!journal.chapters.empty() && std::abs(journal.chapters.back().time - c.time) < 1e-3)
                journal.chapters.back().title = c.title;
            else
                journal.chapters.push_back(c);
        } else if (auto step = stepFromJson(j)) {
            journal.steps.push_back(std::move(*step));
        }
    }
    // Names in the folder only.
    if (!head || fs::path(journal.voice).has_parent_path() || fs::path(journal.into).has_parent_path())
        return std::nullopt;
    return journal;
}

void mergeJournal(GameMedia& media, const LessonJournal& journal, double duration) {
    if (!media.lesson) media.lesson = MediaLesson{};
    auto& l       = *media.lesson;
    l.voice       = journal.into;
    l.duration    = duration;
    const auto in = [&](double t) { return t <= duration + 0.5; };
    for (const auto& c : journal.chapters)
        if (in(c.time)) l.chapters.push_back(c);
    for (const auto& step : journal.steps)
        if (in(step.time)) l.steps.push_back(step);
    std::stable_sort(l.chapters.begin(), l.chapters.end(),
                     [](const LessonChapter& a, const LessonChapter& b) { return a.time < b.time; });
    std::stable_sort(l.steps.begin(), l.steps.end(),
                     [](const LessonStep& a, const LessonStep& b) { return a.time < b.time; });
}

std::vector<fs::path> lessonFiles(const fs::path& folder, const GameMedia& media) {
    std::vector<fs::path> out;
    std::error_code ec;
    const auto add = [&](const fs::path& p) {
        if (fs::is_regular_file(p, ec) && std::find(out.begin(), out.end(), p) == out.end()) out.push_back(p);
    };
    if (media.lesson)
        add(folder / fs::path(std::u8string(media.lesson->voice.begin(), media.lesson->voice.end())).filename());
    add(folder / LESSON_VOICE);
    add(folder / LESSON_GROWING);
    add(folder / LESSON_JOURNAL);
    return out;
}

GameMedia mediaFromJson(const nlohmann::json& j) {
    GameMedia media;
    if (!j.is_object()) return media;
    media.other = j;
    media.other.erase("version");
    media.other.erase("video");
    media.other.erase("marks");
    media.other.erase("lesson");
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
    if (const auto it = j.find("lesson"); it != j.end() && it->is_object()) {
        MediaLesson l;
        l.voice    = it->value("voice", std::string(LESSON_VOICE));
        l.duration = it->value("duration", 0.0);
        if (const auto c = it->find("chapters"); c != it->end() && c->is_array())
            for (const auto& ch : *c)
                if (ch.is_object() && ch.contains("title") && ch["title"].is_string())
                    l.chapters.push_back({ch["title"].get<std::string>(), ch.value("time", 0.0)});
        if (const auto st = it->find("steps"); st != it->end() && st->is_array())
            for (const auto& step : *st)
                if (auto read = stepFromJson(step)) l.steps.push_back(std::move(*read));
        std::stable_sort(l.chapters.begin(), l.chapters.end(),
                         [](const LessonChapter& a, const LessonChapter& b) { return a.time < b.time; });
        std::stable_sort(l.steps.begin(), l.steps.end(),
                         [](const LessonStep& a, const LessonStep& b) { return a.time < b.time; });
        if (!fs::path(l.voice).has_parent_path() && !l.voice.empty()) media.lesson = std::move(l);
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
        out << mediaText(media);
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

bool ensurePath(GameTree& tree, bool chess960, const MovePath& path) {
    int line = -1, ply = 0;
    for (std::size_t i = 0; i < path.size(); ++i) {
        const MovePath prefix(path.begin(), path.begin() + static_cast<std::ptrdiff_t>(i) + 1);
        if (const auto place = pathPlace(tree, prefix)) {
            std::tie(line, ply) = *place;
            continue;
        }
        const auto board = boardAt(lineOf(tree, line), chess960, ply);
        chess::Move move = chess::Move::NO_MOVE;
        try {
            move = chess::uci::parseSan(board, path[i]);
        } catch (const std::exception&) {
            return false;  // not a move there
        }
        if (move == chess::Move::NO_MOVE) return false;
        std::tie(line, ply) = playInTree(tree, chess960, line, ply, move);
    }
    return true;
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
