#include "engine_downloads.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <optional>
#include <regex>
#include <system_error>
#include <utility>

#include <fmt/include/fmt/format.h>
#include <study/sources.hpp>
#include <tour/files.hpp>
#include <tour/util.hpp>

#include "archives.hpp"
#include "console.hpp"
#include "i18n.hpp"
#include "model.hpp"
#include "profile_entries.hpp"

namespace fcg::catalogue {

namespace fs = std::filesystem;

namespace {

HttpResult apiGet(std::string_view api, const std::string& path) {
    HttpRequest request;
    request.url       = std::string(api) + path;
    request.method    = "GET";
    request.timeout_s = 20;
    request.headers   = {{"Accept", "application/vnd.github+json"}, {"X-GitHub-Api-Version", "2022-11-28"}};
    // In the host's turn: GitHub asks its API's clients for one request at a time.
    return politeRequest(request);
}

// Why GitHub's answer is not one to read: its kind; no answer leaves the network's words in the log.
void refused(const HttpResult& r, const std::string& url, const Engine& engine, Releases& out) {
    out.repo   = engine.repo;
    out.status = r.status;
    if (r.status == 0) {
        out.failure = GitHubFailure::Offline;
        Console::instance().add(fmt::format("GET {}: {}", url, r.error.empty() ? "no answer" : r.error), true,
                                "network");
    } else if (r.status == 429 || (r.status == 403 && r.body.find("rate limit") != std::string::npos)) {
        out.failure = GitHubFailure::RateLimited;
    } else if (r.status == 404) {
        out.failure = GitHubFailure::NoRepository;
    } else {
        out.failure = GitHubFailure::Refused;
    }
}

// The name a file of an archive is written under: its last part, as a file name on every system.
std::optional<std::string> programName(std::string_view path) {
    const auto slash = path.find_last_of("/\\");
    const auto name  = std::string(slash == std::string_view::npos ? path : path.substr(slash + 1));
    if (name.empty() || name == "." || name == "..") return std::nullopt;
    return tour::fileNameOf(name);
}

}  // namespace

std::string describe(const Releases& releases) {
    switch (releases.failure) {
        case GitHubFailure::None:
            return {};
        case GitHubFailure::Offline:
            return TR("GitHub cannot be reached");
        case GitHubFailure::RateLimited:
            return TR(
                "GitHub refuses more requests from this address for now (60 an hour without an account): try "
                "again later");
        case GitHubFailure::NoRepository:
            return trf("GitHub has no repository {}", releases.repo);
        case GitHubFailure::Refused:
            return trf("GitHub answered {} for {}", releases.status, releases.repo);
    }
    return {};
}

Releases fetchReleases(const Engine& engine, const CpuFeatures& cpu, std::string_view api) {
    Releases out;
    const auto latest_path = "/repos/" + engine.repo + "/releases/latest";
    const auto latest      = apiGet(api, latest_path);
    if (latest.status == 200) {
        if (auto release = parseRelease(latest.body)) {
            out.list.push_back(std::move(*release));
            const auto pick = pickBuild(engine, out.list, cpu);
            // The latest is the engine's and has a file for this machine, or the engine has none for this system.
            // Otherwise an earlier release may have one: the engine's when the latest is a side release, one whose
            // files came, one for an older processor.
            if (pick.error == PickError::None || pick.error == PickError::NoPlatform) return out;
        }
    } else if (latest.status != 404) {  // 404: no release is marked latest (none, or pre-releases only)
        refused(latest, std::string(api) + latest_path, engine, out);
        return out;
    }
    // A side release (another network, a tool), or files not sent yet: the releases before.
    const auto list_path = "/repos/" + engine.repo + "/releases?per_page=20";
    const auto list      = apiGet(api, list_path);
    if (list.status != 200) {
        if (out.list.empty()) refused(list, std::string(api) + list_path, engine, out);
        return out;
    }
    if (auto all = parseReleases(list.body); !all.empty()) out.list = std::move(all);
    return out;
}

fs::path enginesFolder(const fs::path& profile) { return profile / "engines"; }

namespace {

nlohmann::json releaseJson(const Release& r) {
    nlohmann::json assets = nlohmann::json::array();
    for (const auto& a : r.assets) {
        assets.push_back(
            {{"name", a.name}, {"size", a.size}, {"sha256", a.sha256}, {"url", a.url}, {"uploaded", a.uploaded}});
    }
    return {{"tag", r.tag},
            {"published", r.published},
            {"draft", r.draft},
            {"prerelease", r.prerelease},
            {"assets", std::move(assets)}};
}

std::optional<Release> releaseOf(const nlohmann::json& j) {
    if (!j.is_object()) return std::nullopt;
    Release r;
    r.tag        = j.value("tag", "");
    r.published  = j.value("published", "");
    r.draft      = j.value("draft", false);
    r.prerelease = j.value("prerelease", false);
    if (const auto it = j.find("assets"); it != j.end() && it->is_array()) {
        for (const auto& a : *it) {
            if (!a.is_object()) continue;
            r.assets.push_back({a.value("name", ""), a.value("size", uint64_t{0}), a.value("sha256", ""),
                                a.value("url", ""), a.value("uploaded", false)});
        }
    }
    if (r.tag.empty()) return std::nullopt;
    return r;
}

// A file of the profile, whole: empty when it cannot be read.
std::string readWhole(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

bool youngerThan(const fs::path& file, std::chrono::seconds age) {
    std::error_code ec;
    const auto written = fs::last_write_time(file, ec);
    if (ec) return false;
    return fs::file_time_type::clock::now() - written < age;
}

}  // namespace

Catalogue currentCatalogue(const fs::path& profile, bool fetch, std::string_view url) {
    const auto kept = enginesFolder(profile) / "catalogue.json";
    if (youngerThan(kept, std::chrono::hours(24))) {
        if (auto catalogue = parseCatalogue(readWhole(kept))) return *catalogue;
    }
    if (fetch) {
        HttpRequest request;
        request.url       = std::string(url);
        request.method    = "GET";
        request.timeout_s = 20;
        const auto answer = politeRequest(request);
        if (answer.status == 200) {
            if (auto catalogue = parseCatalogue(answer.body)) {
                std::error_code ec;
                fs::create_directories(kept.parent_path(), ec);
                tour::replaceFile(kept, answer.body);
                return *catalogue;
            }
        }
    }
    return builtInCatalogue();
}

std::optional<std::vector<Release>> keptReleases(const fs::path& profile, std::string_view id,
                                                 std::chrono::seconds max_age) {
    const auto file = enginesFolder(profile) / "releases" / (tour::fileNameOf(std::string(id)) + ".json");
    if (!youngerThan(file, max_age)) return std::nullopt;
    // Release by release (#143): one with a value of another type is set aside and said, rather than json's type_error
    // escaping to the page that asked; a file cut short is kept aside and said, and asked of GitHub again.
    const auto j = readProfileJson(file, nlohmann::json::value_t::array);
    if (!j) return std::nullopt;
    ProfileEntries entries(file);
    std::vector<Release> out;
    for (std::size_t i = 0; i < j->size(); ++i) {
        entries.entry(fmt::format("#{}", i + 1), [&] {
            if (auto release = releaseOf((*j)[i])) out.push_back(std::move(*release));
        });
    }
    entries.sayUnread();
    return out;
}

void keepReleases(const fs::path& profile, std::string_view id, const std::vector<Release>& list) {
    const auto folder = enginesFolder(profile) / "releases";
    std::error_code ec;
    fs::create_directories(folder, ec);
    nlohmann::json j = nlohmann::json::array();
    for (const auto& r : list) j.push_back(releaseJson(r));
    tour::replaceFile(folder / (tour::fileNameOf(std::string(id)) + ".json"), j.dump());
}

fs::path versionFolder(const fs::path& profile, std::string_view id, std::string_view version) {
    return enginesFolder(profile) / tour::fileNameOf(std::string(id)) / tour::fileNameOf(std::string(version));
}

std::mutex& installedMutex() {
    static std::mutex m;
    return m;
}

std::vector<Installed> loadInstalled(const fs::path& profile) {
    std::vector<Installed> out;
    // Engine by engine (#143): one with a value of another type is set aside and said, the others kept, the file as it
    // was kept beside it, which the next install writes without it; a file cut short is kept aside and said. Read as
    // the pages show the engines, again and again: said once while the file stays as it is.
    const auto file = enginesFolder(profile) / "installed.json";
    const auto j    = readProfileJson(file, nlohmann::json::value_t::array);
    if (!j) return out;
    ProfileEntries entries(file);
    for (std::size_t i = 0; i < j->size(); ++i) {
        const auto& e = (*j)[i];
        const auto id = e.is_object() ? e.find("id") : e.end();
        const auto name =
            e.is_object() && id != e.end() && id->is_string() ? id->get<std::string>() : fmt::format("#{}", i + 1);
        entries.entry(name, [&] {
            auto installed = e.get<Installed>();
            if (!installed.id.empty() && !installed.program.empty()) out.push_back(std::move(installed));
        });
    }
    entries.sayUnread();
    return out;
}

bool saveInstalled(const fs::path& profile, const std::vector<Installed>& installed, std::string* error) {
    std::error_code ec;
    fs::create_directories(enginesFolder(profile), ec);
    try {
        tour::replaceFile(enginesFolder(profile) / "installed.json", nlohmann::json(installed).dump(2) + "\n");
        return true;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

Extracted extractProgram(const fs::path& archive, std::string_view inside, const fs::path& folder) {
    std::regex re;
    try {
        re = std::regex(std::string(inside), std::regex::ECMAScript);
    } catch (const std::regex_error&) {
        return {{}, "the program's path in the catalogue is not a regular expression"};
    }
    std::error_code ec;
    fs::create_directories(folder, ec);
    Extracted out{{}, "the program is not in the archive"};
    const auto error = archives::readFiles(
        archive, [&](std::string_view name) { return std::regex_match(name.begin(), name.end(), re); },
        [&](const std::string& name, study::ByteSource& in, uint64_t size) {
            const auto file_name = programName(name);
            if (!file_name) {
                out.error = "the program's path in the archive does not end with a file's name";
            } else {
                out.error = archives::writeFile(in, size, folder / *file_name);
                if (out.error.empty()) out.program = folder / *file_name;
            }
            return false;  // the first one is the program
        });
    if (!error.empty()) return {{}, error};
    return out;
}

InstallResult installEngine(const fs::path& profile, const Engine& engine, const Pick& pick, DownloadProgress* progress,
                            const std::atomic<bool>* cancel) {
    InstallResult out;
    if (pick.choices.empty()) {
        out.error = pick.error == PickError::None ? "nothing to download" : pick.message();
        return out;
    }
    std::error_code ec;
    fs::path folder;
    for (const auto& choice : pick.choices) {
        folder          = versionFolder(profile, engine.id, choice.version);
        const auto file = folder / tour::fileNameOf(choice.asset.name);
        const auto got  = politeDownload(choice.asset.url, file, progress, cancel, choice.asset.sha256);
        if (!got.ok) {
            // The network or the disk: another file would fare no better. Said by its kind, the file beside (#141).
            out.cancelled = got.failure.cancelled();
            out.net       = got.failure;
            out.error     = out.cancelled ? got.error : describe(got.failure);
            return out;
        }
        if (choice.asset.sha256.empty() && choice.asset.size > 0 && fs::file_size(file, ec) != choice.asset.size) {
            fs::remove(file, ec);
            out.error = choice.asset.name + " downloaded is not of the size GitHub gives";
            return out;
        }
        fs::path program = file;
        if (!choice.build.inside.empty()) {
            const auto extracted = extractProgram(file, regexOf(choice.build.inside), folder);
            fs::remove(file, ec);
            if (!extracted.error.empty()) {
                out.failed.push_back(choice.asset.name + ": " + extracted.error);
                continue;
            }
            program = extracted.program;
        }
#ifndef _WIN32
        fs::permissions(program,
                        fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec | fs::perms::others_read |
                            fs::perms::others_exec,
                        fs::perm_options::replace, ec);
#endif
        EngineEntry entry;
        entry.name     = engine.name;
        entry.cmd      = fs::absolute(program, ec).string();
        entry.protocol = "uci";
        auto probe     = probeEngine(entry, cancel);
        if (cancel && cancel->load()) {
            fs::remove(program, ec);
            out.cancelled = true;
            out.error     = "cancelled";
            return out;
        }
        if (!probe.ok) {
            fs::remove(program, ec);
            out.failed.push_back(choice.asset.name + ": " +
                                 (probe.error.empty() ? std::string("it does not answer uci") : probe.error));
            continue;
        }
        Installed installed{engine.id,      choice.version, choice.tag,    choice.asset.name, choice.asset.sha256,
                            choice.licence, entry.cmd,      probe.id_name, probe.id_author,   nowSeconds()};
        const std::lock_guard lock(installedMutex());
        auto list = loadInstalled(profile);
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [&](const Installed& i) { return i.id == engine.id && i.version == choice.version; }),
                   list.end());
        list.push_back(installed);
        std::string error;
        if (!saveInstalled(profile, list, &error)) {
            out.error = "the engine is installed, but its list cannot be written: " + error;
            return out;
        }
        out.ok     = true;
        out.engine = std::move(installed);
        out.probe  = std::move(probe);
        return out;
    }
    if (fs::is_empty(folder, ec)) fs::remove(folder, ec);
    std::string why;
    for (const auto& f : out.failed) why += (why.empty() ? "" : "; ") + f;
    out.error = "none of its files for this machine started: " + why;
    return out;
}

}  // namespace fcg::catalogue
