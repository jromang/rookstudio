#include "chesscom_daily.hpp"

#include <algorithm>
#include <ctime>
#include <limits>
#include <tuple>
#include <utility>

#include <json.hpp>
#include <study/variant.hpp>
#include <tour/util.hpp>

#include "chesscom.hpp"
#include "https.hpp"

namespace fcg::chesscom {

namespace {

// The value of a tag of a PGN, empty without it.
std::string tagOf(std::string_view pgn, std::string_view tag) {
    const auto open = std::string("[") + std::string(tag) + " \"";
    const auto at   = pgn.find(open);
    if (at == std::string_view::npos) return {};
    const auto from = at + open.size();
    const auto to   = pgn.find("\"]", from);
    return to == std::string_view::npos ? std::string() : std::string(pgn.substr(from, to - from));
}

int ratingOf(const std::string& text) {
    int v = 0;
    for (const char c : text) {
        if (c < '0' || c > '9' || v > 9999) return 0;
        v = v * 10 + (c - '0');
    }
    return v;
}

// A player of the list: ".../pub/player/name".
std::string nameOf(const nlohmann::json& game, const char* side) {
    const auto it = game.find(side);
    if (it == game.end() || !it->is_string()) return {};
    const auto url = it->get<std::string>();
    return lower(url.substr(url.rfind('/') == std::string::npos ? 0 : url.rfind('/') + 1));
}

std::optional<DailyGame> readGame(const nlohmann::json& j, const std::string& account) {
    const auto variant = study::variantOfTag(j.value("rules", std::string("chess")));
    if (!variant) return std::nullopt;  // bughouse, or rules the program does not know
    DailyGame g;
    g.account        = account;
    g.id             = j.at("url").get<std::string>();
    g.fen            = j.at("fen").get<std::string>();
    g.speed          = "correspondence";
    g.variant        = *variant == study::Variant::Standard ? "standard" : std::string(study::variantName(*variant));
    const auto white = nameOf(j, "white"), black = nameOf(j, "black");
    if ((white == account) == (black == account)) return std::nullopt;
    g.white            = white == account;
    g.my_turn          = j.at("turn").get<std::string>() == (g.white ? "white" : "black");
    g.move_by          = j.value("move_by", int64_t{0});
    g.rated            = j.value("rated", false);
    const auto drawing = j.value("draw_offer", std::string());
    g.draw_offered     = !drawing.empty() && drawing != (g.white ? "white" : "black");
    const auto pgn     = j.value("pgn", std::string());
    g.pgn              = gamePgn(pgn, *variant);
    g.opponent         = tagOf(pgn, g.white ? "Black" : "White");
    if (lower(g.opponent) != (g.white ? black : white)) g.opponent = g.white ? black : white;
    g.opponent_rating = ratingOf(tagOf(pgn, g.white ? "BlackElo" : "WhiteElo"));
    return g;
}

}  // namespace

std::string dailyUrl(const std::string& player) {
    const auto months = archivesUrl(player);  // ".../pub/player/NAME/games/archives"
    return months.substr(0, months.size() - std::string_view("/archives").size());
}

std::optional<std::vector<DailyGame>> parseDaily(std::string_view json, const std::string& account) {
    const auto j = nlohmann::json::parse(json, nullptr, false);
    if (!j.is_object() || !j.contains("games") || !j["games"].is_array()) return std::nullopt;
    std::vector<DailyGame> out;
    for (const auto& game : j["games"]) {
        try {
            if (auto g = readGame(game, account)) out.push_back(std::move(*g));
        } catch (const nlohmann::json::exception&) {
            // not a game as the API writes one: left out
        }
    }
    return out;
}

DailyAnswer fetchDaily(const DailyGames& before, const std::atomic<bool>* cancel) {
    DailyAnswer out;
    out.games = before;
    HttpRequest request;
    request.url    = dailyUrl(before.account);
    request.method = "GET";
    request.headers.emplace_back("Accept", "application/json");
    if (!before.etag.empty()) request.headers.emplace_back("If-None-Match", before.etag);
    const auto answer = politeRequest(request, cancel);
    const auto now    = static_cast<int64_t>(std::time(nullptr));
    if (answer.status == 304 && !before.etag.empty()) {
        out.games.read_at = now;
        return out;
    }
    out.failure = netFailureOf(answer, request.url);
    if (out.failure.kind != NetFailure::Kind::None) return out;
    auto games = parseDaily(answer.body, before.account);
    if (!games) {
        out.failure.kind   = NetFailure::Kind::Unexpected;
        out.failure.detail = "not a list of games from " + request.url;
        return out;
    }
    for (const auto& g : before.games)
        if (std::none_of(games->begin(), games->end(), [&](const auto& x) { return x.id == g.id; }))
            out.ended.push_back(g.id);
    out.games.games   = std::move(*games);
    out.games.etag    = httpHeader(answer.head, "ETag").value_or("");
    out.games.read_at = now;
    return out;
}

std::vector<const DailyGame*> byUrgency(const std::vector<DailyGames>& accounts) {
    std::vector<const DailyGame*> out;
    for (const auto& a : accounts)
        for (const auto& g : a.games) out.push_back(&g);
    const auto rank = [](const DailyGame* g) {
        return std::tuple{!g->my_turn, g->move_by > 0 ? g->move_by : std::numeric_limits<int64_t>::max()};
    };
    std::stable_sort(out.begin(), out.end(), [&](const auto* a, const auto* b) { return rank(a) < rank(b); });
    return out;
}

std::string toJson(const std::vector<DailyGames>& accounts) {
    nlohmann::json list = nlohmann::json::array();
    for (const auto& a : accounts) {
        nlohmann::json games = nlohmann::json::array();
        for (const auto& g : a.games)
            games.push_back({{"page", g.id},
                             {"fen", g.fen},
                             {"variant", g.variant},
                             {"white", g.white},
                             {"my_turn", g.my_turn},
                             {"move_by", g.move_by},
                             {"rated", g.rated},
                             {"draw_offered", g.draw_offered},
                             {"opponent", g.opponent},
                             {"opponent_rating", g.opponent_rating},
                             {"pgn", g.pgn}});
        list.push_back({{"account", a.account}, {"etag", a.etag}, {"read_at", a.read_at}, {"games", games}});
    }
    return nlohmann::json{{"accounts", list}}.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
}

std::vector<DailyGames> dailyFromJson(std::string_view text) {
    std::vector<DailyGames> out;
    const auto j = nlohmann::json::parse(text, nullptr, false);
    if (!j.is_object() || !j.contains("accounts") || !j["accounts"].is_array()) return out;
    for (const auto& a : j["accounts"]) {
        try {
            DailyGames d;
            d.account = a.at("account").get<std::string>();
            d.read_at = a.value("read_at", int64_t{0});
            d.etag    = a.value("etag", std::string());
            for (const auto& x : a.at("games")) {
                DailyGame g;
                g.account         = d.account;
                g.id              = x.at("page").get<std::string>();
                g.fen             = x.at("fen").get<std::string>();
                g.speed           = "correspondence";
                g.variant         = x.value("variant", std::string("standard"));
                g.white           = x.value("white", true);
                g.my_turn         = x.value("my_turn", false);
                g.move_by         = x.value("move_by", int64_t{0});
                g.rated           = x.value("rated", false);
                g.draw_offered    = x.value("draw_offered", false);
                g.opponent        = x.value("opponent", std::string());
                g.opponent_rating = x.value("opponent_rating", 0);
                g.pgn             = x.value("pgn", std::string());
                d.games.push_back(std::move(g));
            }
            out.push_back(std::move(d));
        } catch (const nlohmann::json::exception&) {
            // not an account as it is written: chess.com is asked again
        }
    }
    return out;
}

}  // namespace fcg::chesscom
