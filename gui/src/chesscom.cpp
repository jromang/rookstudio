#include "chesscom.hpp"

#include <algorithm>
#include <cctype>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <study/variant.hpp>

#include "https.hpp"
#include "i18n.hpp"

namespace fcg::chesscom {

namespace {
std::string& server() {
    static std::string base = "https://api.chess.com";
    return base;
}

// A GET of the API, `etag` sent as If-None-Match when there is one: chess.com then answers 304, without a body, when
// nothing changed.
HttpResult ask(const std::string& url, const std::string& etag, const std::atomic<bool>* cancel) {
    HttpRequest request;
    request.url    = url;
    request.method = "GET";
    request.headers.emplace_back("Accept", "application/json");
    if (!etag.empty()) request.headers.emplace_back("If-None-Match", etag);
    return politeRequest(request, cancel);
}

// The value of a tag line ("[Variant \"Chess960\"]"), empty when it is another tag's.
std::string_view tagValue(std::string_view line, std::string_view tag) {
    if (line.size() < tag.size() + 4 || line[0] != '[' || line.substr(1, tag.size()) != tag ||
        line[tag.size() + 1] != ' ')
        return {};
    const auto open = line.find('"'), close = line.rfind('"');
    return open == close ? std::string_view() : line.substr(open + 1, close - open - 1);
}

// The game's PGN with its Variant tag as the program reads it and chess.com's accuracies, and one empty line after it.
std::string pgnOf(std::string_view text, study::Variant variant, const nlohmann::json& accuracies) {
    std::vector<std::string> tags;
    bool named = variant == study::Variant::Standard, accuracy[2] = {false, false};
    std::size_t at = 0;
    while (at < text.size() && text[at] == '[') {
        const auto end = std::min(text.find('\n', at), text.size());
        auto line      = text.substr(at, end - at);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        at = std::min(end + 1, text.size());
        if (line.starts_with("[Variant ")) {
            if (named || study::variantOfTag(tagValue(line, "Variant")) != variant) continue;
            named = true;
        }
        accuracy[0] = accuracy[0] || line.starts_with("[WhiteAccuracy ");
        accuracy[1] = accuracy[1] || line.starts_with("[BlackAccuracy ");
        tags.emplace_back(line);
    }
    if (!named) tags.push_back(fmt::format("[Variant \"{}\"]", study::variantName(variant)));
    for (int side = 0; side < 2; ++side) {
        const char* key = side == 0 ? "white" : "black";
        if (accuracy[side] || !accuracies.is_object() || !accuracies.contains(key) || !accuracies[key].is_number())
            continue;
        tags.push_back(
            fmt::format("[{}Accuracy \"{}\"]", side == 0 ? "White" : "Black", accuracies[key].get<double>()));
    }
    auto moves = text.substr(at);
    while (!moves.empty() && std::isspace(static_cast<unsigned char>(moves.front()))) moves.remove_prefix(1);
    while (!moves.empty() && std::isspace(static_cast<unsigned char>(moves.back()))) moves.remove_suffix(1);
    std::string out;
    for (const auto& tag : tags) out += tag + "\n";
    return out + "\n" + std::string(moves) + "\n\n";
}
}  // namespace

std::string gamePgn(std::string_view text, study::Variant variant) { return pgnOf(text, variant, {}); }

void setServer(std::string base) { server() = std::move(base); }

std::string playerKey(std::string_view name) {
    std::string key;
    for (const char c : name) {
        const auto u = static_cast<unsigned char>(c);
        if (std::isspace(u)) continue;
        if (!std::isalnum(u) && c != '-' && c != '_') return {};
        key += static_cast<char>(std::tolower(u));
    }
    return key.size() > 50 ? std::string() : key;
}

std::string archivesUrl(const std::string& player) { return server() + "/pub/player/" + player + "/games/archives"; }

std::string monthUrl(const std::string& player, const std::string& month) {
    return server() + "/pub/player/" + player + "/games/" + month;
}

std::vector<std::string> parseArchives(std::string_view json) {
    std::vector<std::string> out;
    try {
        const auto j = nlohmann::json::parse(json);
        if (!j.contains("archives") || !j["archives"].is_array()) return {};
        for (const auto& url : j["archives"]) {
            if (!url.is_string()) continue;
            const auto text = url.get<std::string>();
            // ".../games/2026/10": its last two parts.
            const auto last = text.rfind('/');
            if (last == std::string::npos || last < 5) continue;
            const auto before = text.rfind('/', last - 1);
            if (before == std::string::npos) continue;
            const auto month = text.substr(before + 1);
            if (month.size() == 7 && month[4] == '/' && std::all_of(month.begin(), month.end(), [](char c) {
                    return c == '/' || std::isdigit(static_cast<unsigned char>(c));
                }))
                out.push_back(month);
        }
    } catch (const std::exception&) {
        return {};
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

bool Choice::widens(const Choice& before) const noexcept {
    for (std::size_t i = 0; i < speeds.size(); ++i)
        if (speeds[i] && !before.speeds[i]) return true;
    return variants && !before.variants;
}

uint64_t LeftOut::total() const noexcept {
    return speeds[0] + speeds[1] + speeds[2] + speeds[3] + variants + bughouse + unread;
}

LeftOut& LeftOut::operator+=(const LeftOut& other) noexcept {
    for (std::size_t i = 0; i < speeds.size(); ++i) speeds[i] += other.speeds[i];
    variants += other.variants;
    bughouse += other.bughouse;
    unread += other.unread;
    return *this;
}

std::optional<Month> monthGames(std::string_view json, const Choice& choice, int64_t since) {
    Month out;
    try {
        const auto j = nlohmann::json::parse(json);
        if (!j.is_object() || !j.contains("games") || !j["games"].is_array()) return std::nullopt;
        for (const auto& game : j["games"]) {
            if (!game.is_object()) continue;
            const auto ended = game.value("end_time", int64_t{0});
            const auto rules = game.value("rules", std::string("chess"));
            const auto pgn   = game.value("pgn", std::string());
            const auto speed = static_cast<std::size_t>(
                std::find(SPEEDS.begin(), SPEEDS.end(), game.value("time_class", std::string())) - SPEEDS.begin());
            const auto variant = study::variantOfTag(rules);
            out.last           = std::max(out.last, ended);
            uint64_t* left     = nullptr;
            if (rules == "bughouse")
                left = &out.left.bughouse;
            else if (!variant || pgn.empty())
                left = &out.left.unread;
            else if (*variant != study::Variant::Standard && !choice.variants)
                left = &out.left.variants;
            else if (speed < SPEEDS.size() && !choice.speeds[speed])  // a speed not known yet is kept
                left = &out.left.speeds[speed];
            if (left) {
                if (ended == 0 || ended > since) ++*left;
                continue;
            }
            out.pgn += pgnOf(pgn, *variant, game.value("accuracies", nlohmann::json()));
            ++out.games;
        }
    } catch (const std::exception&) {
        return std::nullopt;
    }
    return out;
}

bool Followed::holds(const Choice& wanted, std::string_view folder) const {
    return !database.empty() && database == folder && !wanted.widens(choice);
}

void Followed::restart(const Choice& wanted, std::string folder) {
    *this = Followed{.name = std::move(name), .database = std::move(folder), .choice = wanted};
}

void Followed::add(const std::string& month, const std::string& month_etag, int64_t last) {
    months.insert(month);
    if (month == *months.rbegin()) etag = month_etag;
    seen = std::max(seen, last);
}

void Followed::merge(const Followed& other) {
    if (!other.months.empty() && (months.empty() || *other.months.rbegin() >= *months.rbegin())) etag = other.etag;
    months.insert(other.months.begin(), other.months.end());
    if (!other.list_etag.empty()) list_etag = other.list_etag;
    seen   = std::max(seen, other.seen);
    looked = std::max(looked, other.looked);
}

namespace {

nlohmann::json listOf(const std::vector<Followed>& players) {
    nlohmann::json list = nlohmann::json::array();
    for (const auto& p : players) {
        // What is left out, so that a file without them (written before #239) wants every game.
        nlohmann::json without = nlohmann::json::array();
        for (std::size_t i = 0; i < SPEEDS.size(); ++i)
            if (!p.choice.speeds[i]) without.push_back(SPEEDS[i]);
        if (!p.choice.variants) without.push_back("variants");
        list.push_back({{"name", p.name},
                        {"database", p.database},
                        {"months", p.months},
                        {"without", without},
                        {"list_etag", p.list_etag},
                        {"etag", p.etag},
                        {"seen", p.seen},
                        {"looked", p.looked}});
    }
    return list;
}

std::vector<Followed> listFrom(const nlohmann::json& j, const char* name) {
    std::vector<Followed> out;
    if (!j.is_object() || !j.contains(name) || !j[name].is_array()) return out;
    try {
        for (const auto& p : j[name]) {
            Followed f;
            f.name      = p.value("name", std::string());
            f.database  = p.value("database", std::string());
            f.list_etag = p.value("list_etag", std::string());
            f.etag      = p.value("etag", std::string());
            f.seen      = p.value("seen", int64_t{0});
            f.looked    = p.value("looked", int64_t{0});
            if (p.contains("months") && p["months"].is_array())
                for (const auto& m : p["months"])
                    if (m.is_string()) f.months.insert(m.get<std::string>());
            if (p.contains("without") && p["without"].is_array())
                for (const auto& w : p["without"]) {
                    if (w == "variants") f.choice.variants = false;
                    for (std::size_t i = 0; i < SPEEDS.size(); ++i)
                        if (w == SPEEDS[i]) f.choice.speeds[i] = false;
                }
            if (!f.name.empty()) out.push_back(std::move(f));
        }
    } catch (const std::exception&) {
        return {};
    }
    return out;
}

}  // namespace

std::string toJson(const Players& players) {
    return nlohmann::json{{"players", listOf(players.followed)}, {"prepared", listOf(players.prepared)}}.dump(2);
}

Players fromJson(std::string_view text) {
    const auto j = nlohmann::json::parse(text, nullptr, false);
    return {listFrom(j, "players"), listFrom(j, "prepared")};
}

std::vector<std::string> monthsToAsk(const std::vector<std::string>& listed, const std::set<std::string>& added) {
    std::vector<std::string> out;
    for (const auto& m : listed)
        if (!added.count(m)) out.push_back(m);
    if (!added.empty()) {
        const auto& newest = *added.rbegin();
        if (std::find(listed.begin(), listed.end(), newest) != listed.end() &&
            std::find(out.begin(), out.end(), newest) == out.end())
            out.insert(std::lower_bound(out.begin(), out.end(), newest), newest);
    }
    return out;
}

Months fetchMonths(const std::string& player, const std::atomic<bool>* cancel, const std::string& etag) {
    const auto url    = archivesUrl(player);
    const auto answer = ask(url, etag, cancel);
    Months out;
    if (answer.status == 304 && !etag.empty()) {
        out.unchanged = true;
        out.etag      = etag;
        return out;
    }
    out.failure = netFailureOf(answer, url);
    if (out.failure.kind != NetFailure::Kind::None) return out;
    out.months = parseArchives(answer.body);
    out.etag   = httpHeader(answer.head, "ETag").value_or("");
    return out;
}

MonthAnswer fetchMonth(const std::string& player, const std::string& month, const Choice& choice, int64_t since,
                       const std::string& etag, const std::atomic<bool>* cancel) {
    const auto url    = monthUrl(player, month);
    const auto answer = ask(url, etag, cancel);
    MonthAnswer out;
    if (answer.status == 304 && !etag.empty()) {
        out.unchanged = true;
        out.etag      = etag;
        return out;
    }
    out.failure = netFailureOf(answer, url);
    if (out.failure.kind != NetFailure::Kind::None) return out;
    if (auto read = monthGames(answer.body, choice, since)) {
        out.month = std::move(*read);
        out.etag  = httpHeader(answer.head, "ETag").value_or("");
    } else {
        out.failure.kind   = NetFailure::Kind::Unexpected;
        out.failure.detail = "not a month of games from " + url;
    }
    return out;
}

std::string monthsSaid(const NetFailure& failure) {
    if (failure.kind == NetFailure::Kind::NotFound) return TR("chess.com knows no player of that name.");
    if (auto own = siteSentence(failure, "chess.com"); !own.empty()) return own;
    return fmt::format("HTTP {}", failure.status);
}

}  // namespace fcg::chesscom
