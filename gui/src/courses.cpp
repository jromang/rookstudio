#include "courses.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <tuple>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <study/fsrs_json.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>

#include "course_files.hpp"
#include "endgames.hpp"
#include "hint_ladder.hpp"
#include "profile_entries.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// The progress of a game

int CourseProgress::points() const {
    int n = 0;
    for (const auto& [ply, a] : answers) n += a.points;
    return n;
}

int CourseProgress::maxPoints() const {
    int n = 0;
    for (const auto& [ply, a] : answers) n += a.max;
    return n;
}

std::vector<int> CourseProgress::missed() const {
    std::vector<int> out;
    for (const auto& [ply, a] : answers)
        if (a.points == 0) out.push_back(ply);
    return out;
}

const char* stopsWord(study::CourseStops stops) {
    switch (stops) {
        case study::CourseStops::White:
            return "white";
        case study::CourseStops::Black:
            return "black";
        case study::CourseStops::Questions:
            return "questions";
        case study::CourseStops::Moments:
            break;
    }
    return "moments";
}

study::CourseStops stopsOfWord(std::string_view word) {
    if (word == "white") return study::CourseStops::White;
    if (word == "black") return study::CourseStops::Black;
    if (word == "questions") return study::CourseStops::Questions;
    return study::CourseStops::Moments;
}

std::optional<CourseProgress> readCourseProgress(const fs::path& file) {
    const auto j = readProfileJson(file);
    if (!j) return std::nullopt;
    CourseProgress out;
    ProfileEntries entries(file);
    bool whole = true;
    entries.entry("game", [&] {
        out.key          = j->value("key", std::string());
        out.course       = j->value("course", std::string());
        out.course_title = j->value("course_title", std::string());
        out.game         = j->value("game", 0);
        out.games        = std::max(1, j->value("games", 1));
        out.title        = j->value("title", std::string());
        out.pgn          = j->value("pgn", std::string());
        out.stops        = stopsOfWord(j->value("stops", std::string("moments")));
        out.clock_s      = std::max(0, j->value("clock", 0));
        out.questions    = std::max(0, j->value("questions", 0));
        out.next         = std::max(0, j->value("next", 0));
        out.started      = j->value("started", int64_t{0});
        out.updated      = j->value("updated", int64_t{0});
    });
    if (!entries.unread().empty() || out.key.empty() || out.pgn.empty()) whole = false;
    if (const auto it = j->find("answers"); it != j->end() && it->is_object())
        for (const auto& [ply, a] : it->items())
            entries.entry("answers/" + ply, [&] {
                CourseAnswer one;
                one.move                    = a.value("move", std::string());
                one.points                  = a.value("points", 0);
                one.max                     = a.value("max", 0);
                one.hints                   = a.value("hints", 0);
                one.at                      = a.value("at", int64_t{0});
                out.answers[std::stoi(ply)] = one;
            });
    if (const auto it = j->find("cards"); it != j->end() && it->is_object())
        for (const auto& [ply, c] : it->items())
            entries.entry("cards/" + ply, [&] {
                CourseCard one;
                one.card                  = c.get<study::fsrs::Card>();
                one.since                 = c.value("since", int64_t{0});
                out.cards[std::stoi(ply)] = one;
            });
    entries.sayUnread();
    if (!whole) return std::nullopt;
    return out;
}

bool writeCourseProgress(const fs::path& folder, const CourseProgress& p) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    nlohmann::json answers = nlohmann::json::object();
    for (const auto& [ply, a] : p.answers)
        answers[std::to_string(ply)] = {
            {"move", a.move}, {"points", a.points}, {"max", a.max}, {"hints", a.hints}, {"at", a.at}};
    nlohmann::json cards = nlohmann::json::object();
    for (const auto& [ply, c] : p.cards) {
        nlohmann::json one         = c.card;
        one["since"]               = c.since;
        cards[std::to_string(ply)] = std::move(one);
    }
    return writeJson(folder / (p.key + ".json"), {{"version", 1},
                                                  {"key", p.key},
                                                  {"course", p.course},
                                                  {"course_title", p.course_title},
                                                  {"game", p.game},
                                                  {"games", p.games},
                                                  {"title", p.title},
                                                  {"stops", stopsWord(p.stops)},
                                                  {"clock", p.clock_s},
                                                  {"questions", p.questions},
                                                  {"next", p.next},
                                                  {"started", p.started},
                                                  {"updated", p.updated},
                                                  {"answers", std::move(answers)},
                                                  {"cards", std::move(cards)},
                                                  {"pgn", p.pgn}});
}

// ---------------------------------------------------------------------------
// The shelf

void CourseShelf::load() {
    if (loaded_) return;
    loaded_ = true;
    std::error_code ec;
    for (fs::directory_iterator it(folder_, ec), end; !ec && it != end; it.increment(ec)) {
        const auto& path = it->path();
        if (path.extension() != ".json" || path.filename() == "choices.json") continue;
        if (auto p = readCourseProgress(path)) {
            auto key    = p->key;
            games_[key] = std::move(*p);
        }
    }
}

const std::map<std::string, CourseProgress>& CourseShelf::all() {
    load();
    return games_;
}

const CourseProgress* CourseShelf::find(const std::string& key) {
    load();
    const auto it = games_.find(key);
    return it == games_.end() ? nullptr : &it->second;
}

bool CourseShelf::put(CourseProgress progress, bool write) {
    load();
    const bool ok = !write || writeCourseProgress(folder_, progress);
    auto key      = progress.key;
    games_[key]   = std::move(progress);
    return ok;
}

std::vector<const CourseProgress*> CourseShelf::ofCourse(const std::string& course) {
    load();
    std::vector<const CourseProgress*> out;
    for (const auto& [key, p] : games_)
        if (p.course == course) out.push_back(&p);
    std::sort(out.begin(), out.end(), [](const auto* a, const auto* b) { return a->game < b->game; });
    return out;
}

std::vector<const CourseProgress*> CourseShelf::recent() {
    load();
    std::vector<const CourseProgress*> out;
    for (const auto& [key, p] : games_)
        if (!p.answers.empty()) out.push_back(&p);
    std::sort(out.begin(), out.end(), [](const auto* a, const auto* b) { return a->updated > b->updated; });
    return out;
}

std::vector<std::pair<std::string, int>> CourseShelf::dueCards(int64_t limit) {
    load();
    std::vector<std::tuple<int64_t, std::string, int>> due;
    for (const auto& [key, p] : games_)
        for (const auto& [ply, c] : p.cards)
            if (c.card.due <= limit) due.emplace_back(c.card.due, key, ply);
    std::sort(due.begin(), due.end());
    std::vector<std::pair<std::string, int>> out;
    for (auto& [at, key, ply] : due) out.emplace_back(std::move(key), ply);
    return out;
}

std::size_t CourseShelf::dueCount(int64_t limit) {
    load();
    std::size_t n = 0;
    for (const auto& [key, p] : games_)
        for (const auto& [ply, c] : p.cards)
            if (c.card.due <= limit) ++n;
    return n;
}

CourseCard missedCourseCard(int64_t now, const study::fsrs::Scheduler& scheduler) {
    CourseCard out;
    out.card  = scheduler.review(study::fsrs::Card{}, study::fsrs::Rating::Again, now);
    out.since = now;
    return out;
}

study::fsrs::Rating courseRating(int points, int max) {
    if (points <= 0) return study::fsrs::Rating::Again;
    return points >= max ? study::fsrs::Rating::Good : study::fsrs::Rating::Hard;
}

CourseChoices readCourseChoices(const fs::path& folder) {
    CourseChoices out;
    const auto file = folder / "choices.json";
    if (!fs::exists(file)) return out;
    const auto j = readProfileJson(file);
    if (!j) return out;
    ProfileEntries entries(file);
    entries.entry("stops", [&] { out.stops = stopsOfWord(j->value("stops", std::string("moments"))); });
    entries.entry("clock", [&] { out.clock_s = std::max(0, j->value("clock", 0)); });
    entries.sayUnread();
    return out;
}

void writeCourseChoices(const fs::path& folder, const CourseChoices& choices) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    (void)writeJson(folder / "choices.json", {{"stops", stopsWord(choices.stops)}, {"clock", choices.clock_s}});
}

// ---------------------------------------------------------------------------
// The courses shipped

const std::vector<ShippedCourse>& shippedCourses() {
    static const std::vector<ShippedCourse> courses = [] {
        std::vector<ShippedCourse> out;
        for (const auto& f : assets::courseFiles()) {
            ShippedCourse c;
            c.id    = f.id;
            c.title = f.title;
            const std::string_view text(reinterpret_cast<const char*>(f.data), *f.size);
            c.games   = study::splitPgnGames(text);
            c.lessons = text.find("[EndgameId \"") != std::string_view::npos;
            out.push_back(std::move(c));
        }
        return out;
    }();
    return courses;
}

const ShippedCourse* shippedCourse(std::string_view id) {
    for (const auto& c : shippedCourses())
        if (c.id == id) return &c;
    return nullptr;
}

namespace {

// A tag's value in a game's text, read from its tags alone.
std::string tagOf(std::string_view pgn, std::string_view tag) {
    const auto head = "[" + std::string(tag) + " \"";
    const auto at   = pgn.find(head);
    if (at == std::string_view::npos) return {};
    const auto from = at + head.size();
    const auto end  = pgn.find('"', from);
    return end == std::string_view::npos ? std::string() : std::string(pgn.substr(from, end - from));
}

}  // namespace

std::vector<std::string> lessonGames(std::string_view endgame) {
    std::vector<std::pair<int, std::string>> found;
    for (const auto& c : shippedCourses()) {
        if (!c.lessons) continue;
        for (const auto& g : c.games)
            if (tagOf(g, "EndgameId") == endgame) found.emplace_back(std::atoi(tagOf(g, "Round").c_str()), g);
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::string> out;
    for (auto& [round, g] : found) out.push_back(std::move(g));
    return out;
}

std::vector<std::string> lessonEndgames() {
    static const std::vector<std::string> endgames = [] {
        std::vector<std::string> out;
        for (const auto& e : endgameCatalogue())
            if (!lessonGames(e.id).empty()) out.emplace_back(e.id);
        return out;
    }();
    return endgames;
}

std::map<std::string, std::size_t> shippedSizes() {
    std::map<std::string, std::size_t> out;
    for (const auto& f : assets::courseFiles()) out[f.id] = *f.size;
    return out;
}

std::string courseGameTitle(const ReplayGame& game) {
    const auto named = [](const std::string& name) {
        return !name.empty() && name != "?" && name != "White" && name != "Black";
    };
    const auto white = game.header("White"), black = game.header("Black");
    auto event = game.header("Event");
    if (event == "?") event.clear();
    auto year = game.header("Date").substr(0, 4);
    if (year.find('?') != std::string::npos) year.clear();
    std::string where = event;
    if (!year.empty() && where.find(year) == std::string::npos) where += (where.empty() ? "" : " ") + year;
    if (named(white) && named(black))
        return where.empty() ? white + " – " + black : white + " – " + black + ", " + where;
    return where.empty() ? std::string("?") : where;
}

// ---------------------------------------------------------------------------
// A game played as a course

CourseGame::CourseGame(GameTree tree, bool chess960, CourseProgress progress)
    : tree_(std::move(tree)), chess960_(chess960), progress_(std::move(progress)) {
    stops_              = study::courseStops(tree_, progress_.stops);
    progress_.questions = static_cast<int>(stops_.size());
    progress_.next      = std::clamp(progress_.next, 0, progress_.questions);
    // Where it stopped: the first question not answered from there, else from the start.
    index_ = -1;
    for (int pass = 0; pass < 2 && index_ < 0; ++pass)
        for (int i = pass == 0 ? progress_.next : 0; i < static_cast<int>(stops_.size()); ++i)
            if (!progress_.answers.contains(stops_[static_cast<std::size_t>(i)].ply)) {
                index_ = i;
                break;
            }
    seek(index_ > 0 ? stops_[static_cast<std::size_t>(index_ - 1)].ply : 0);
}

void CourseGame::seek(int from_ply) { read_from_ = std::max(0, from_ply); }

void CourseGame::setChoices(study::CourseStops stops, int clock_s) {
    const int asked     = current() ? current()->ply : 0;  // at the end: from the start, what is not answered
    progress_.stops     = stops;
    progress_.clock_s   = std::max(0, clock_s);
    stops_              = study::courseStops(tree_, stops);
    progress_.questions = static_cast<int>(stops_.size());
    if (reviewing()) return;
    index_ = -1;
    for (int i = 0; i < static_cast<int>(stops_.size()); ++i) {
        const auto ply = stops_[static_cast<std::size_t>(i)].ply;
        if (ply >= asked && !progress_.answers.contains(ply)) {
            index_ = i;
            break;
        }
    }
    progress_.next = index_ < 0 ? progress_.questions : index_;
}

void CourseGame::reviewOnly(std::vector<int> plies) {
    reviewing_ = true;
    only_      = std::move(plies);
    only_at_   = 0;
    // A ply that is no question with the choices made now (a card of another choice) is asked all the same.
    for (const int ply : only_) {
        if (ply < 0 || ply >= static_cast<int>(tree_.main.moves.size())) continue;
        if (std::any_of(stops_.begin(), stops_.end(), [&](const auto& s) { return s.ply == ply; })) continue;
        study::CourseStop s;
        s.ply = ply;
        if (const auto q = study::questionOf(tree_.main.moves[static_cast<std::size_t>(ply)].notes)) {
            s.question = *q;
            s.authored = true;
        }
        stops_.insert(std::upper_bound(stops_.begin(), stops_.end(), ply,
                                       [](int p, const study::CourseStop& st) { return p < st.ply; }),
                      std::move(s));
    }
    only_.erase(std::remove_if(only_.begin(), only_.end(),
                               [&](int ply) { return ply < 0 || ply >= static_cast<int>(tree_.main.moves.size()); }),
                only_.end());
    index_ = -1;
    if (!only_.empty())
        for (int i = 0; i < static_cast<int>(stops_.size()); ++i)
            if (stops_[static_cast<std::size_t>(i)].ply == only_.front()) index_ = i;
    seek(index_ > 0 ? stops_[static_cast<std::size_t>(index_ - 1)].ply : 0);
}

const study::CourseStop* CourseGame::current() const {
    if (index_ < 0 || index_ >= static_cast<int>(stops_.size())) return nullptr;
    return &stops_[static_cast<std::size_t>(index_)];
}

int CourseGame::questionNumber() const {
    if (reviewing()) return static_cast<int>(only_at_) + 1;
    return index_ < 0 ? progress_.questions : index_ + 1;
}

int CourseGame::questionCount() const {
    return reviewing() ? static_cast<int>(only_.size()) : static_cast<int>(stops_.size());
}

int CourseGame::seconds() const {
    const auto* s = current();
    if (!s) return 0;
    if (s->question.seconds > 0) return s->question.seconds;
    return progress_.clock_s;
}

study::CourseVerdict CourseGame::answer(std::optional<chess::Move> move, int hints, int64_t now,
                                        const study::fsrs::Scheduler& scheduler) {
    const auto* s = current();
    if (!s) return {};
    const int max = s->question.points;
    study::CourseVerdict verdict;
    if (move) verdict = study::judgeCourseMove(tree_, s->ply, *move, max);
    last_points_ = hintedPoints(verdict.points, hints);
    last_max_    = max;
    if (reviewing()) {
        // A card's question asked again: graded by its points.
        if (const auto it = progress_.cards.find(s->ply); it != progress_.cards.end())
            it->second.card = scheduler.review(it->second.card, courseRating(last_points_, max), now);
    } else if (!progress_.answers.contains(s->ply)) {
        // The first answer is the one kept; a question missed comes back in the day's review.
        CourseAnswer a;
        a.move                    = move ? chess::uci::moveToUci(*move, chess960_) : std::string();
        a.points                  = last_points_;
        a.max                     = max;
        a.hints                   = hints;
        a.at                      = now;
        progress_.answers[s->ply] = a;
        if (last_points_ == 0 && !progress_.cards.contains(s->ply))
            progress_.cards[s->ply] = missedCourseCard(now, scheduler);
        progress_.next = index_ + 1;
    }
    if (progress_.started == 0) progress_.started = now;
    progress_.updated = now;
    return verdict;
}

bool CourseGame::next() {
    if (index_ < 0) return false;
    const int from = stops_[static_cast<std::size_t>(index_)].ply + 1;
    if (reviewing()) {
        ++only_at_;
        index_ = -1;
        if (only_at_ < only_.size())
            for (int i = 0; i < static_cast<int>(stops_.size()); ++i)
                if (stops_[static_cast<std::size_t>(i)].ply == only_[only_at_]) index_ = i;
        if (index_ >= 0) seek(index_ > 0 ? stops_[static_cast<std::size_t>(index_ - 1)].ply : 0);
        return index_ >= 0;
    }
    int found = -1;
    for (int i = index_ + 1; i < static_cast<int>(stops_.size()); ++i)
        if (!progress_.answers.contains(stops_[static_cast<std::size_t>(i)].ply)) {
            found = i;
            break;
        }
    index_ = found;
    seek(from - 1);  // from the question just answered: its move and its comment read again
    return index_ >= 0;
}

std::optional<CourseGame> openCourseGame(const std::string& pgn, const std::optional<CourseProgress>& kept,
                                         const CourseChoices& choices) {
    auto read = study::readPgnGame(pgn);
    if (!read.tree || read.tree->main.moves.empty()) return std::nullopt;
    CourseProgress progress;
    if (kept) {
        progress = *kept;
    } else {
        progress.key     = study::courseGameKey(*read.tree);
        progress.title   = courseGameTitle(read.tree->main);
        progress.stops   = choices.stops;
        progress.clock_s = choices.clock_s;
    }
    progress.pgn = pgn;
    return CourseGame(std::move(*read.tree), read.chess960, std::move(progress));
}

}  // namespace fcg
