#include "databases.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>
#include <stdexcept>
#include <system_error>

#include <json.hpp>

#include <study/background.hpp>
#include <study/db_versions.hpp>
#include <study/names.hpp>
#include <tour/files.hpp>

#include "console.hpp"
#include "i18n.hpp"
#include "portable.hpp"
#include "trash.hpp"

namespace fs = std::filesystem;

namespace fcg {

namespace {

fs::path listFile(const fs::path& profile) { return profile / "databases.json"; }

// A folder's name for a database's: its letters, digits, spaces, dashes and underscores, others as underscores.
std::string folderName(const std::string& name) {
    std::string out;
    for (const unsigned char c : name)
        out += (c >= 0x80 || std::isalnum(c) || c == ' ' || c == '-' || c == '_') ? static_cast<char>(c) : '_';
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
    return out.empty() ? std::string("Database") : out;
}

uint64_t folderBytes(const fs::path& dir) {
    uint64_t bytes = 0;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        if (it->is_regular_file(ec)) bytes += it->file_size(ec);
    }
    return bytes;
}

std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

}  // namespace

std::string playersAndYear(std::string_view white, std::string_view black, uint32_t date) {
    std::string line = std::string(white) + " – " + std::string(black);
    if (const auto year = date >> 9) line += ", " + std::to_string(year);
    return line;
}

study::Filter quickFilter(std::string_view text) {
    study::Filter filter;
    std::string words;
    std::size_t at = 0;
    while (at < text.size()) {
        const auto start = text.find_first_not_of(" \t", at);
        if (start == std::string_view::npos) break;
        const auto end       = std::min(text.find_first_of(" \t", start), text.size());
        const auto word      = std::string(text.substr(start, end - start));
        at                   = end;
        const bool digits    = std::all_of(word.begin(), word.end(), [](char c) { return c >= '0' && c <= '9'; });
        const bool eco       = word.size() <= 3 && (word[0] >= 'A' && word[0] <= 'E') &&
                               std::all_of(word.begin() + 1, word.end(), [](char c) { return c >= '0' && c <= '9'; });
        const bool eco_lower = word.size() <= 3 && word.size() >= 2 && (word[0] >= 'a' && word[0] <= 'e') &&
                               std::all_of(word.begin() + 1, word.end(), [](char c) { return c >= '0' && c <= '9'; });
        if (digits && word.size() == 4 && word >= "1000" && word <= "2999") {
            filter.date_from = study::packDate(word + ".01.01");
            filter.date_to   = study::packDate(word + ".12.31");
        } else if (eco || eco_lower) {
            std::string code = word;
            code[0]          = static_cast<char>(std::toupper(static_cast<unsigned char>(code[0])));
            const auto low = code + std::string(3 - code.size(), '0'), high = code + std::string(3 - code.size(), '9');
            filter.eco_from = study::packEco(low);
            filter.eco_to   = study::packEco(high);
        } else if (word == "1-0") {
            filter.result = '1';
        } else if (word == "0-1") {
            filter.result = '0';
        } else if (word == "1/2" || word == "½" || word == "1/2-1/2" || word == "½-½") {
            filter.result = '=';
        } else {
            words += (words.empty() ? "" : " ") + word;
        }
    }
    filter.words = words;
    return filter;
}

std::string storeErrorText(study::StoreErrc code, const std::string& text) {
    switch (code) {
        case study::StoreErrc::ReadOnly:
            return TR("the database is read-only while another program writes to it");
        case study::StoreErrc::DiskFull:
            return TR("the disk is full");
        case study::StoreErrc::Cancelled:
            return TR("cancelled");
        case study::StoreErrc::Damaged:
            return TR("a file of the database is damaged");
        case study::StoreErrc::NotADatabase:
            return TR("the folder holds no database");
        case study::StoreErrc::NewerFormat:
            return TR("the database was written by a newer version of RookStudio");
        case study::StoreErrc::Busy:
            return TR("another program writes to the database");
        case study::StoreErrc::Other:
            break;
    }
    return text;
}

std::string storeErrorText(const std::exception& e) { return storeErrorText(study::errorCode(e), e.what()); }

std::string storeErrorText(const std::exception_ptr& e) {
    try {
        if (e) std::rethrow_exception(e);
    } catch (const std::exception& thrown) {
        return storeErrorText(thrown);
    } catch (...) {
    }
    return TR("an unknown error");
}

std::string loggedStoreError(std::string said, const std::exception& e) {
    if (study::errorCode(e) == study::StoreErrc::Other)
        Console::instance().add(said, true);  // the store's text is in it
    else
        Console::instance().add(said + " (" + e.what() + ")", true);
    return said;
}

StoreFailure loggedStoreFailure(std::string said, const std::exception& e) {
    return {loggedStoreError(std::move(said), e), study::errorCode(e)};
}

StoreFailure storeFailureOf(const std::exception& e) { return {storeErrorText(e), study::errorCode(e)}; }

TreesAnswer treesAt(std::vector<DatabaseShelf::TreeSource>& sources, uint64_t key) {
    TreesAnswer out;
    for (auto source = sources.begin(); source != sources.end();) {
        std::optional<study::TreeAnswer> one;
        try {
            if (source->tree && source->snapshot) one = source->tree->at(*source->snapshot, key);
        } catch (const std::exception& e) {
            auto said = loggedStoreFailure(
                trf("The opening tree of “{}” could not be read: {}.", source->name, storeErrorText(e)), e);
            if (out.error.empty()) out.error = std::move(said);
            source = sources.erase(source);
            continue;
        }
        if (one) {
            if (!out.answer) out.answer.emplace();
            out.answer->total.add(one->total);
            for (const auto& m : one->moves) {
                auto& moves = out.answer->moves;
                auto at     = std::find_if(moves.begin(), moves.end(),
                                           [&](const study::TreeMove& t) { return t.code == m.code; });
                if (at == moves.end()) at = moves.insert(moves.end(), {m.code, {}});
                at->stats.add(m.stats);
                out.by_database[m.code].push_back({source->name, m.stats.games});
            }
        }
        ++source;
    }
    if (out.answer)
        std::stable_sort(out.answer->moves.begin(), out.answer->moves.end(),
                         [](const study::TreeMove& x, const study::TreeMove& y) {
                             if ((x.code == study::TreeMove::END) != (y.code == study::TreeMove::END))
                                 return y.code == study::TreeMove::END;
                             return x.stats.games > y.stats.games;
                         });
    return out;
}

CoverageFailure coverageFailure(const DatabaseShelf& shelf, const std::vector<std::size_t>& databases,
                                std::size_t reading, const std::exception& e) {
    CoverageFailure out;
    const auto& entries = shelf.entries();
    if (reading < databases.size() && databases[reading] < entries.size()) {
        out.database = static_cast<int>(databases[reading]);
        out.error    = loggedStoreFailure(
            trf("The opening tree of “{}” could not be read: {}.", entries[databases[reading]].name, storeErrorText(e)),
            e);
    } else {
        out.error = loggedStoreFailure(trf("The coverage could not be measured: {}.", storeErrorText(e)), e);
    }
    return out;
}

DamageSummary damageSummary(const study::CheckReport& report, const study::Snapshot& snapshot) {
    DamageSummary out;
    for (const auto& bad : report.segments) {
        DamageSummary::Segment s;
        // seg-000007: 7.
        auto digits = bad.name.substr(std::min(bad.name.find_first_of("0123456789"), bad.name.size()));
        while (digits.size() > 1 && digits.front() == '0') digits.erase(0, 1);
        s.number = digits.empty() ? bad.name : digits;
        // "/…/seg-000007: damaged games" → "damaged games"; "cannot open /…/seg-000007/moves.bin" → "cannot open
        // moves.bin" (the folders' names may hold spaces, a drive's letter its colon).
        s.why = bad.error;
        if (const auto colon = s.why.rfind(": "); colon != std::string::npos) {
            s.why = s.why.substr(colon + 2);
        } else if (auto start = s.why.find_first_of("/\\"); start != std::string::npos) {
            if (start >= 2 && s.why[start - 1] == ':') start -= 2;
            s.why = s.why.substr(0, start) + s.why.substr(s.why.find_last_of("/\\") + 1);
        }
        s.names_lost = !bad.names_kept;
        s.missing    = bad.missing;
        out.segments.push_back(std::move(s));
    }
    // A damaged game of those segments: one they add, or one whose last version they hold (it cannot be read since
    // the database was opened). The ids are sorted: the games a segment adds are counted by halving, said each frame.
    std::vector<std::pair<study::GameId, study::GameId>> ranges;
    for (const auto& bad : report.segments)
        if (!bad.versions && bad.games > 0) ranges.emplace_back(bad.first, bad.first + bad.games);
    std::sort(ranges.begin(), ranges.end());
    auto at = report.damaged.begin();
    for (const auto& [from, to] : ranges) {
        for (const auto first = std::lower_bound(at, report.damaged.end(), from); at != first; ++at)
            ++(*at < snapshot.games() && !snapshot.readable(*at) ? out.in_segments : out.elsewhere);
        const auto last = std::lower_bound(at, report.damaged.end(), to);
        out.in_segments += static_cast<uint64_t>(last - at);
        at = last;
    }
    for (; at != report.damaged.end(); ++at)
        ++(*at < snapshot.games() && !snapshot.readable(*at) ? out.in_segments : out.elsewhere);
    for (const auto& [source, n] : report.damaged_sources) {
        out.sources.emplace_back(source, n);
        const fs::path file(std::u8string(source.begin(), source.end()));  // kept in UTF-8
        std::error_code ec;
        if (!source.empty() && fs::is_regular_file(file, ec)) out.files.push_back(file);
    }
    return out;
}

DatabaseShelf::DatabaseShelf(JobGroup& jobs, fs::path profile)
    : jobs_(jobs), profile_(std::move(profile)), import_(jobs), tree_job_(jobs) {
    std::ifstream in(listFile(profile_), std::ios::binary);
    if (in) {
        try {
            const auto json = nlohmann::json::parse(in);
            for (const auto& e : json) {
                DatabaseEntry entry;
                entry.name        = e.value("name", std::string{});
                entry.folder      = fs::path(portable::resolved(e.value("folder", std::string{})));
                entry.kind        = e.value("kind", std::string("games"));
                entry.description = e.value("description", std::string{});
                if (std::find(DATABASE_KINDS.begin(), DATABASE_KINDS.end(), entry.kind) == DATABASE_KINDS.end())
                    entry.kind = "games";
                if (!entry.folder.empty()) entries_.push_back(std::move(entry));
            }
        } catch (const nlohmann::json::exception&) {
        }
    }
    open_.resize(entries_.size());
    errors_.resize(entries_.size());
    facts_.resize(entries_.size());
    for (std::size_t i = 0; i < entries_.size(); ++i) links_.emplace_back(jobs_);
    try {
        std::ifstream in(profile_ / "versions" / "settings.json", std::ios::binary);
        if (in) daily_versions_ = nlohmann::json::parse(in).value("daily", false);
    } catch (const std::exception&) {
    }
}

void DatabaseShelf::save() const {
    auto json = nlohmann::json::array();
    for (const auto& e : entries_) {
        if (e.source) continue;
        nlohmann::json j{{"name", e.name}, {"folder", portable::stored(e.folder.string())}};
        if (e.kind != "games") j["kind"] = e.kind;
        if (!e.description.empty()) j["description"] = e.description;
        json.push_back(std::move(j));
    }
    tour::replaceFile(listFile(profile_), json.dump(2) + "\n");
}

std::size_t DatabaseShelf::scratch(const std::string& name) {
    for (std::size_t i = 0; i < entries_.size(); ++i)
        if (!entries_[i].source && entries_[i].kind == "scratch") return i;
    const auto made     = create(name);
    entries_[made].kind = "scratch";
    // First in the list.
    if (made > 0) {
        const auto at = static_cast<std::ptrdiff_t>(made);
        std::rotate(entries_.begin(), entries_.begin() + at, entries_.begin() + at + 1);
        std::rotate(open_.begin(), open_.begin() + at, open_.begin() + at + 1);
        std::rotate(errors_.begin(), errors_.begin() + at, errors_.begin() + at + 1);
        std::rotate(facts_.begin(), facts_.begin() + at, facts_.begin() + at + 1);
        std::rotate(links_.begin(), links_.begin() + at, links_.begin() + at + 1);
        if (auto* job = import(); job && job->index < made) ++job->index;
        if (!tree_job_.idle() && tree_job_.state().index != TreeJob::REMOVED && tree_job_.state().index < made)
            ++tree_job_.state().index;
        if (tree_again_ && *tree_again_ < made) ++*tree_again_;
    }
    save();
    return 0;
}

void DatabaseShelf::rename(std::size_t index, const std::string& wanted) {
    if (index >= entries_.size() || entries_[index].source) return;
    const auto name = trimmed(wanted);
    if (name.empty()) throw std::runtime_error("a database needs a name");
    auto& e = entries_[index];
    e.name  = name;
    // Its folder renamed too while nothing holds the database but the shelf (and released for the rename).
    const bool busy = (import() && import()->index == index) || (!tree_job_.idle() && tree_job_.state().index == index);
    if (!busy && (!open_[index] || open_[index].use_count() == 1)) {
        auto folder = e.folder.parent_path() / (folderName(name) + ".fcgdb");
        std::error_code ec;
        for (int n = 2; folder != e.folder && fs::exists(folder, ec); ++n)
            folder = e.folder.parent_path() / (folderName(name) + " " + std::to_string(n) + ".fcgdb");
        if (folder != e.folder) {
            open_[index].reset();
            trees_.erase(e.folder);
            fs::rename(e.folder, folder, ec);
            if (!ec) {
                const auto versions_before = versionsOf(index);
                const auto old             = e.folder;
                e.folder                   = folder;
                // Its versions follow it.
                std::error_code ec2;
                if (fs::exists(versions_before, ec2)) fs::rename(versions_before, versionsOf(index), ec2);
                (void)old;
            }
            facts_[index] = CachedFacts{};
        }
    }
    save();
}

bool DatabaseShelf::trash(std::size_t index, std::string& error) {
    if (index >= entries_.size() || entries_[index].source) return false;
    const auto entry    = entries_[index];
    const auto versions = versionsOf(index);
    remove(index);  // its import parked, its database let go
    removeDiscarded();
    if (trash::moveToTrash(entry.folder, error)) {
        study::removeFolder(versions);  // their links would keep its room taken
        return true;
    }
    // Refused: listed again where it was, nothing lost.
    try {
        const auto back            = add(entry.folder);
        entries_[back].name        = entry.name;
        entries_[back].kind        = entry.kind;
        entries_[back].description = entry.description;
        save();
    } catch (const std::exception&) {
    }
    return false;
}

bool DatabaseShelf::deleteForGood(std::size_t index, std::string& error) {
    if (index >= entries_.size() || entries_[index].source) return false;
    const auto folder   = entries_[index].folder;
    const auto versions = versionsOf(index);
    remove(index);
    removeDiscarded();
    if (!study::removeFolder(folder)) {
        error = "some of its files are still open: " + folder.string();
        return false;
    }
    study::removeFolder(versions);
    return true;
}

bool DatabaseShelf::noLinks(std::size_t index) const {
    return index < entries_.size() && no_links_.count(entries_[index].folder) > 0;
}

std::filesystem::path DatabaseShelf::versionsOf(std::size_t index) const {
    return profile_ / "versions" / entries_[index].folder.stem();
}

std::vector<DatabaseShelf::Version> DatabaseShelf::versions(std::size_t index) const {
    std::vector<Version> out;
    if (index >= entries_.size() || entries_[index].source) return out;
    std::error_code ec;
    for (fs::directory_iterator it(versionsOf(index), ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_directory(ec)) continue;
        Version v;
        v.folder = it->path();
        try {
            std::ifstream in(it->path() / "version.json", std::ios::binary);
            const auto j = nlohmann::json::parse(in);
            v.why        = j.value("why", std::string());
            v.what       = j.value("what", std::string());
            v.bytes      = j.value("bytes", uint64_t{0});
            v.at         = j.value("at", std::time_t{0});
            v.games      = j.value("games", uint64_t{0});
            v.ms         = j.value("ms", int64_t{0});
        } catch (const std::exception&) {
            continue;  // not one of ours
        }
        out.push_back(std::move(v));
    }
    std::sort(out.begin(), out.end(),
              [](const Version& a, const Version& b) { return a.ms != b.ms ? a.ms > b.ms : a.folder > b.folder; });
    return out;
}

bool DatabaseShelf::makeVersion(std::size_t index, const std::string& why, const std::string& what,
                                std::string* error) {
    if (index >= entries_.size() || entries_[index].source) return false;
    const auto db = open(index);
    if (!db) return false;
    const auto games = db->snapshot()->games() - db->snapshot()->deletedCount();
    if (games == 0) return false;  // nothing to keep
    const auto now = std::time(nullptr);
    char stamp[32]{};
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H%M%S", std::localtime(&now));
    auto dir = versionsOf(index) / (std::string(stamp) + " " + why);
    std::error_code exists_ec;
    for (int n = 2; fs::exists(dir, exists_ec); ++n)  // two in one second
        dir = versionsOf(index) / (std::string(stamp) + " " + why + " " + std::to_string(n));
    const auto made = study::linkFolder(entries_[index].folder, dir / "base.fcgdb", false);
    if (!made.error.empty()) {
        if (made.copied) no_links_.insert(entries_[index].folder);
        study::removeFolder(dir);
        if (error) *error = made.error;
        return false;
    }
    try {
        const auto ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
                .count();
        tour::replaceFile(
            dir / "version.json",
            nlohmann::json{
                {"why", why}, {"what", what}, {"at", now}, {"ms", ms}, {"games", games}, {"bytes", made.bytes}}
                .dump());
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
    // The last three kept, of the daily ones the last seven; what an earlier removal left (a file a database had open,
    // on Windows) removed now.
    std::size_t big = 0, daily = 0;
    for (const auto& v : versions(index))
        if (v.why == "daily" ? ++daily > 7 : ++big > 3) study::removeFolder(v.folder);
    std::error_code ec;
    for (fs::directory_iterator it(versionsOf(index), ec), end; !ec && it != end; it.increment(ec))
        if (it->is_directory(ec) && !fs::exists(it->path() / "version.json", ec)) study::removeFolder(it->path());
    return true;
}

std::size_t DatabaseShelf::restoreVersion(const Version& version, const std::string& wanted) {
    const auto [name, folder] = freeName(wanted);
    const auto made           = study::linkFolder(version.folder / "base.fcgdb", folder);
    if (!made.error.empty()) throw std::runtime_error(made.error);
    return addNamed(folder, name);
}

std::size_t DatabaseShelf::addNamed(const std::filesystem::path& folder, const std::string& name) {
    const auto index     = add(folder);
    entries_[index].name = name;
    save();
    return index;
}

void DatabaseShelf::setDailyVersions(bool on) {
    daily_versions_ = on;
    std::error_code ec;
    fs::create_directories(profile_ / "versions", ec);
    try {
        tour::replaceFile(profile_ / "versions" / "settings.json", nlohmann::json{{"daily", on}}.dump());
    } catch (const std::exception&) {
    }
    if (on) {
        daily_made_ = false;
        makeDailyVersions();
    }
}

void DatabaseShelf::makeDailyVersions() {
    if (daily_made_ || !daily_versions_) return;
    daily_made_    = true;
    const auto now = std::time(nullptr);
    const auto day = [](std::time_t t) {
        std::tm tm = *std::localtime(&t);
        return tm.tm_year * 400 + tm.tm_yday;
    };
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].source || entries_[i].kind == "scratch") continue;
        const auto all   = versions(i);
        const bool today = std::any_of(all.begin(), all.end(),
                                       [&](const Version& v) { return v.why == "daily" && day(v.at) == day(now); });
        // A day it changed: nothing since its last version, nothing to keep.
        const auto changed = facts(i).changed;
        const bool kept    = !all.empty() && changed != 0 && all.front().at >= changed;
        if (!today && !kept) (void)makeVersion(i, "daily");
    }
}

void DatabaseShelf::setKind(std::size_t index, std::string kind) {
    if (index >= entries_.size() || entries_[index].source) return;
    if (std::find(DATABASE_KINDS.begin(), DATABASE_KINDS.end(), kind) == DATABASE_KINDS.end()) return;
    entries_[index].kind = std::move(kind);
    save();
}

void DatabaseShelf::setDescription(std::size_t index, std::string description) {
    if (index >= entries_.size() || entries_[index].source) return;
    entries_[index].description = std::move(description);
    save();
}

std::pair<std::string, std::filesystem::path> DatabaseShelf::freeName(const std::string& wanted) const {
    auto base = trimmed(wanted);
    if (base.empty()) base = "Database";
    auto name = base;
    for (int n = 2;
         std::any_of(entries_.begin(), entries_.end(), [&](const DatabaseEntry& e) { return e.name == name; }); ++n)
        name = base + " (" + std::to_string(n) + ")";
    const auto dir = profile_ / "databases";
    auto folder    = dir / (folderName(name) + ".fcgdb");
    std::error_code ec;
    for (int n = 2; fs::exists(folder, ec); ++n) folder = dir / (folderName(name) + " " + std::to_string(n) + ".fcgdb");
    fs::create_directories(dir, ec);
    return {name, folder};
}

std::size_t DatabaseShelf::create(const std::string& wanted) {
    const auto [name, folder] = freeName(wanted);
    auto db                   = study::Database::create(folder);
    const auto own = static_cast<std::ptrdiff_t>(
        std::count_if(entries_.begin(), entries_.end(), [](const DatabaseEntry& e) { return !e.source; }));
    entries_.insert(entries_.begin() + own, DatabaseEntry{name, folder, std::nullopt, "games", {}});
    open_.insert(open_.begin() + own, std::move(db));
    errors_.insert(errors_.begin() + own, StoreFailure{});
    facts_.insert(facts_.begin() + own, CachedFacts{});
    links_.insert(links_.begin() + own, Link(jobs_));
    if (auto* job = import(); job && job->index >= static_cast<std::size_t>(own)) ++job->index;
    save();
    return static_cast<std::size_t>(own);
}

std::size_t DatabaseShelf::add(const fs::path& folder) {
    std::error_code ec;
    const auto it = std::find_if(entries_.begin(), entries_.end(),
                                 [&](const DatabaseEntry& e) { return fs::equivalent(e.folder, folder, ec); });
    if (it != entries_.end()) return static_cast<std::size_t>(it - entries_.begin());
    if (!fs::is_regular_file(folder / "manifest.json", ec))
        throw std::runtime_error(folder.string() + " is not a database (it has no manifest.json)");
    auto name      = folder.stem().string();
    const auto own = static_cast<std::ptrdiff_t>(
        std::count_if(entries_.begin(), entries_.end(), [](const DatabaseEntry& e) { return !e.source; }));
    entries_.insert(entries_.begin() + own,
                    DatabaseEntry{name.empty() ? folder.string() : name, folder, std::nullopt, "games", {}});
    open_.insert(open_.begin() + own, nullptr);
    errors_.insert(errors_.begin() + own, StoreFailure{});
    facts_.insert(facts_.begin() + own, CachedFacts{});
    links_.insert(links_.begin() + own, Link(jobs_));
    if (auto* job = import(); job && job->index >= static_cast<std::size_t>(own)) ++job->index;
    save();
    return static_cast<std::size_t>(own);
}

void DatabaseShelf::remove(std::size_t index) {
    if (index >= entries_.size() || entries_[index].source) return;
    // Its import is cancelled and parked: its task ends on its own, holding the database (#105).
    if (auto* job = import(); job && job->index == index)
        import_.drop();
    else if (job && job->index > index)
        --job->index;
    // Its opening tree's build is cancelled and kept until it ends, for no database: one build at a time. Those of
    // the databases after it, running or asked for, follow their database (#101).
    if (!tree_job_.idle() && tree_job_.state().index == index) {
        tree_job_.cancel();
        tree_job_.state().index = TreeJob::REMOVED;
    } else if (!tree_job_.idle() && tree_job_.state().index != TreeJob::REMOVED && tree_job_.state().index > index) {
        --tree_job_.state().index;
    }
    if (tree_again_ && *tree_again_ == index)
        tree_again_.reset();
    else if (tree_again_ && *tree_again_ > index)
        --*tree_again_;
    const auto at = static_cast<std::ptrdiff_t>(index);
    entries_.erase(entries_.begin() + at);
    open_.erase(open_.begin() + at);
    errors_.erase(errors_.begin() + at);
    facts_.erase(facts_.begin() + at);
    links_.erase(links_.begin() + at);
    save();
}

void DatabaseShelf::discard(std::size_t index) {
    if (index >= entries_.size() || entries_[index].source) return;
    const auto folder    = entries_[index].folder;
    const auto* job      = import();
    const bool importing = job && job->index == index;  // its task holds the database, and may still write there
    const std::weak_ptr<study::Database> held = open_[index];
    trees_.erase(folder);
    remove(index);  // closed: its lock let go
    if (importing) {
        // The import, parked, holds the database: its folder goes once the task let go of it (removeDiscarded()).
        discarded_.push_back({folder, held});
        return;
    }
    std::error_code ec;
    fs::remove_all(folder, ec);
}

void DatabaseShelf::removeDiscarded() {
    // Tried again while something still maps their files (Windows refuses to remove them then).
    std::erase_if(discarded_, [](const Discarded& d) {
        if (!d.db.expired()) return false;
        std::error_code ec;
        fs::remove_all(d.folder, ec);
        return !ec;
    });
}

DatabaseShelf::~DatabaseShelf() { removeDiscarded(); }

void DatabaseShelf::setLinked(const std::vector<std::pair<std::string, study::LinkedSource>>& sources) {
    // The user's own first, as they are; then the sources, those listed already keeping what they hold.
    std::vector<DatabaseEntry> entries;
    std::vector<std::shared_ptr<study::Database>> open;
    std::vector<StoreFailure> errors;
    std::vector<CachedFacts> facts;
    std::vector<Link> links;
    links.reserve(entries_.size() + sources.size());
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].source) continue;
        entries.push_back(std::move(entries_[i]));
        open.push_back(std::move(open_[i]));
        errors.push_back(std::move(errors_[i]));
        facts.push_back(facts_[i]);
        links.push_back(std::move(links_[i]));
    }
    const auto cache = profile_ / "cache" / "linked";
    for (const auto& [name, source] : sources) {
        const auto it = std::find_if(entries_.begin(), entries_.end(), [&](const DatabaseEntry& e) {
            return e.source && e.source->kind == source.kind && e.source->path == source.path;
        });
        if (it != entries_.end()) {
            const auto i = static_cast<std::size_t>(it - entries_.begin());
            entries.push_back(std::move(entries_[i]));
            entries.back().name = name;
            open.push_back(std::move(open_[i]));
            errors.push_back(std::move(errors_[i]));
            facts.push_back(facts_[i]);
            links.push_back(std::move(links_[i]));
        } else {
            entries.push_back({name, cache / (study::linkedKey(source) + ".fcgdb"), source, "games", {}});
            open.emplace_back();
            errors.emplace_back();
            facts.emplace_back();
            links.emplace_back(jobs_);
        }
    }
    // Those no longer listed go with links_: their refresh cancelled and parked, never waited for.
    entries_ = std::move(entries);
    open_    = std::move(open);
    errors_  = std::move(errors);
    facts_   = std::move(facts);
    links_   = std::move(links);
}

void DatabaseShelf::refresh(std::size_t index) {
    if (index >= entries_.size() || !entries_[index].source) return;
    auto& link = links_[index];
    if (link.refreshed || !link.refresh.idle()) return;
    if (!open(index) || !link.db) return;
    link.refreshed = true;
    link.refresh.start([db = link.db](TaskState<>& job) {
        study::enterBackground();
        return db->refresh(job.cancel);
    });
}

bool DatabaseShelf::refreshing(std::size_t index) {
    if (index >= links_.size() || links_[index].refresh.idle()) return false;
    auto& link = links_[index];
    if (link.refresh.running()) return true;
    try {
        const auto done = link.refresh.take();
        if (!done.error.empty()) errors_[index] = {done.error};
        if (done.rebuilt) open_[index] = link.db->database();  // a database read again from the start
    } catch (const std::exception& e) {
        // Said as its errors are, on the list of databases.
        errors_[index] = loggedStoreFailure(
            trf("“{}” could not be brought up to date: {}.", entries_[index].name, storeErrorText(e)), e);
    }
    facts_[index].generation = ~uint64_t{0};
    return false;
}

std::shared_ptr<study::Database> DatabaseShelf::open(std::size_t index) {
    if (index >= entries_.size()) return nullptr;
    if (!open_[index] && errors_[index].empty()) {
        try {
            if (const auto& source = entries_[index].source) {
                links_[index].db = study::LinkedDatabase::open(profile_ / "cache" / "linked", *source);
                open_[index]     = links_[index].db->database();
            } else {
                try {
                    open_[index] = study::Database::open(entries_[index].folder);
                } catch (const tour::FolderBusy&) {
                    // Another program writes to it (another RookStudio importing): read as it commits.
                    open_[index] = study::Database::openReadOnly(entries_[index].folder);
                }
            }
        } catch (const std::exception& e) {
            errors_[index] = storeFailureOf(e);
        }
    }
    if (entries_[index].source && links_[index].db) open_[index] = links_[index].db->database();
    return open_[index];
}

DatabaseFacts DatabaseShelf::facts(std::size_t index) {
    DatabaseFacts out;
    const auto db = open(index);
    if (!db) {
        out.error = index < errors_.size() ? errors_[index] : StoreFailure{};
        return out;
    }
    const auto snapshot = db->snapshot();
    auto& cached        = facts_[index];
    if (cached.generation == snapshot->generation() && cached.facts.read_only == db->readOnly()) return cached.facts;
    out.read_only  = db->readOnly();
    out.games      = snapshot->games() - snapshot->deletedCount();
    out.unreadable = snapshot->unreadableGames();
    out.names = snapshot->names();
    out.bytes = folderBytes(entries_[index].folder);
    std::error_code ec;
    const auto written = std::filesystem::last_write_time(entries_[index].folder / "manifest.json", ec);
    // The file clock's duration is not the system clock's everywhere (libc++ counts it in __int128 nanoseconds).
    if (!ec)
        out.changed =
            std::chrono::system_clock::to_time_t(std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                std::chrono::file_clock::to_sys(written)));
    try {
        const auto tree = study::Tree::open(entries_[index].folder);
        out.tree        = tree && !tree->stale(*snapshot) && tree->games() == snapshot->games();
    } catch (const std::exception&) {
        out.tree = false;
    }
    cached = {snapshot->generation(), out};
    return out;
}

std::optional<DatabaseShelf::TreeSource> DatabaseShelf::treeSource(std::size_t index) {
    const auto db = open(index);
    if (!db) return std::nullopt;
    const auto snapshot = db->snapshot();
    auto& cached        = trees_[entries_[index].folder];
    if (cached.generation != snapshot->generation() || (!cached.tree && !entries_[index].source)) {
        cached.generation = snapshot->generation();
        cached.tree.reset();
        if (!entries_[index].source) {
            try {
                auto tree = study::Tree::open(entries_[index].folder);
                if (tree && !tree->stale(*snapshot))
                    cached.tree = std::move(tree);
                else if (tree && !(!tree_job_.idle() && tree_job_.state().index == index) && tree_again_ != index)
                    rebuildTree(index);  // a game saved or deleted since: built again in the background
            } catch (const std::exception&) {
            }
        }
    }
    return TreeSource{entries_[index].name, snapshot, cached.tree};
}

bool DatabaseShelf::startImport(std::size_t index, const fs::path& file, const std::string& password,
                                std::vector<uint64_t> forget) {
    if (!import_.idle() || index >= entries_.size() || entries_[index].source) return false;
    const auto db = open(index);
    if (!db || db->readOnly()) return false;
    (void)makeVersion(index, "import", file.filename().string());  // #157: what it was before, restored in one gesture
    const auto games_before = db->snapshot()->games();
    // The task holds the database and what it tells: removed meanwhile, the database is let go once it ended.
    auto& state   = import_.start([db, file, password, forget = std::move(forget), games_before](Import& job) {
        study::enterBackground();
        study::ChessBaseOptions chessbase;
        chessbase.password = password;
        ImportDone done;
        done.report = study::importInto(*db, file, study::ImportOptions{}, job.progress, job.cancel, false,
                                        std::size_t{1} << 18, chessbase, forget);
        // The new spellings of the players of the table of names join them by themselves (M13, board 1); then the
        // same games come from another source: told in the report, merged on a click.
        if (!job.cancel && done.report.added > 0) {
            try {
                if (auto table = study::joinNewSpellings(*db->snapshot(), games_before))
                    db->setPlayers(std::move(*table));
            } catch (const std::exception&) {
            }
            job.looking     = true;
            done.duplicates = study::findDuplicates(db->snapshot(), games_before, job.duplicates_progress, job.cancel);
        }
        // The opening tree of every game committed, a cancelled import's too, unless the import was cancelled.
        if (!job.cancel && done.report.added > 0) {
            job.building = true;
            study::buildTree(*db, *db->snapshot(), study::TreeOptions{}, job.tree, job.cancel);
        }
        return done;
    });
    state.index   = index;
    state.file    = file;
    state.started = std::chrono::steady_clock::now();
    return true;
}

std::optional<study::DatabaseImport> DatabaseShelf::finishedImport() {
    if (!import_.ready()) return std::nullopt;
    const auto index = import_.state().index;
    ImportDone done;
    try {
        done = import_.take();
    } catch (const std::exception& e) {
        // Its task stopped (looking for the duplicates, building the tree): its report says why as it says a refusal
        // of the disk, on the page and in the log, the games committed before staying.
        done.report.error      = e.what();
        done.report.error_code = study::errorCode(e);
    }
    if (index < facts_.size()) facts_[index].generation = ~uint64_t{0};  // its tree now
    import_duplicates_ = std::move(done.duplicates);
    return std::move(done.report);
}

void DatabaseShelf::cancelImport() {
    if (!import_.idle()) import_.cancel();
}

void DatabaseShelf::keepReadOnlyCurrent() {
    const auto now  = std::chrono::steady_clock::now();
    const bool read = now - read_only_read_ >= std::chrono::seconds(2);
    const bool try_ = now - read_only_tried_ >= std::chrono::seconds(5);
    if (!read && !try_) return;
    if (read) read_only_read_ = now;
    if (try_) {
        read_only_tried_ = now;
        removeDiscarded();
    }
    for (std::size_t i = 0; i < open_.size() && i < entries_.size(); ++i) {
        if (!open_[i] || !open_[i]->readOnly() || entries_[i].source) continue;
        if (try_) {
            try {
                open_[i] = study::Database::open(entries_[i].folder);  // let go: written again here
                trees_.erase(entries_[i].folder);
                continue;
            } catch (const std::exception&) {
            }
        }
        if (read && open_[i]->refresh()) trees_.erase(entries_[i].folder);
    }
}

void DatabaseShelf::rebuildTree(std::size_t index) {
    if (index >= entries_.size() || entries_[index].source) return;
    if (const auto db = open(index); !db || db->readOnly()) return;  // the other program builds it
    if (!import_.idle() || !tree_job_.idle()) {  // after it: a build running started from the snapshot before this edit
        tree_again_ = index;
        return;
    }
    const auto db = open(index);
    if (!db) return;
    auto& state = tree_job_.start([db](TreeJob& job) {
        study::enterBackground();
        return study::buildTree(*db, *db->snapshot(), study::TreeOptions{}, job.progress, job.cancel);
    });
    state.index = index;
}

bool DatabaseShelf::pollTreeJob() {
    bool ended = false;
    if (tree_job_.ready()) {
        const auto index = tree_job_.state().index;
        // A build that failed leaves the tree stale, built again at the next edit: the page has no place for why, the
        // log says it.
        const auto name = index < entries_.size() ? entries_[index].name : std::string();
        try {
            const auto built = tree_job_.take();
            if (!built.error.empty())
                Console::instance().add(trf("The opening tree of “{}” could not be built: {}.", name, built.error),
                                        true);
        } catch (const std::exception& e) {
            (void)loggedStoreError(trf("The opening tree of “{}” could not be built: {}.", name, storeErrorText(e)), e);
        }
        if (index < facts_.size()) facts_[index].generation = ~uint64_t{0};  // its tree now
        if (index < entries_.size()) trees_.erase(entries_[index].folder);
        ended = true;
    }
    if (tree_job_.idle() && import_.idle() && tree_again_) {
        const auto index = *tree_again_;
        tree_again_.reset();
        rebuildTree(index);
    }
    return ended;
}

void DatabaseShelf::cancelTreeJob() {
    if (!tree_job_.idle()) tree_job_.cancel();
    tree_again_.reset();
}

void DatabaseShelf::cancelAll() {
    cancelImport();
    cancelTreeJob();
    for (auto& link : links_)
        if (!link.refresh.idle()) link.refresh.cancel();
}

}  // namespace fcg
