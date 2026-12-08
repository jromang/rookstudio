#include "event_games.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>

#include <tour/pgn_file.hpp>

namespace fcg::study {

std::vector<EventRound> bergerRounds(int players) {
    std::vector<EventRound> rounds;
    if (players < 2) return rounds;
    // An odd number plays as one more, the extra one's opponent having a bye.
    const int n   = players % 2 == 0 ? players : players + 1;
    const int fix = n - 1;  // the player whose place stays (FIDE's "n")
    for (int r = 0; r < n - 1; ++r) {
        // The others turn: round r starts n/2 places further on than the one before.
        const int start = (r * (n / 2)) % (n - 1);
        const auto at   = [&](int k) { return (start + k) % (n - 1); };
        EventRound round;
        const auto add = [&](int white, int black) {
            if (white < players && black < players) round.push_back({white, black});
        };
        if (r % 2 == 0)
            add(at(0), fix);
        else
            add(fix, at(0));
        for (int k = 1; k < n / 2; ++k) add(at(k), at(n - 1 - k));
        rounds.push_back(std::move(round));
    }
    return rounds;
}

EventRound eloRound(const std::vector<EventPlayer>& players) {
    std::vector<int> order(players.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        const int ea = players[static_cast<std::size_t>(a)].elo, eb = players[static_cast<std::size_t>(b)].elo;
        if ((ea > 0) != (eb > 0)) return ea > 0;
        return ea > eb;
    });
    EventRound round;
    const std::size_t half = order.size() / 2;
    for (std::size_t i = 0; i < half; ++i) {
        const int top = order[i], bottom = order[i + half];
        if (i % 2 == 0)
            round.push_back({top, bottom});
        else
            round.push_back({bottom, top});
    }
    return round;
}

EventRound listedRound(int players) {
    EventRound round;
    for (int i = 0; i + 1 < players; i += 2) round.push_back({i, i + 1});
    return round;
}

EventRound nextSwissRound(const std::vector<EventPlayer>& players, const std::vector<EventRound>& past,
                          const std::vector<std::vector<char>>& results) {
    const auto n = players.size();
    std::vector<int> score(n, 0), whites(n, 0), last(n, 0);  // last: 1 White, -1 Black in the last round played
    std::vector<std::vector<bool>> met(n, std::vector<bool>(n, false));
    for (std::size_t r = 0; r < past.size(); ++r) {
        for (std::size_t b = 0; b < past[r].size(); ++b) {
            const auto [w, k] = past[r][b];
            if (w < 0 || k < 0 || static_cast<std::size_t>(w) >= n || static_cast<std::size_t>(k) >= n) continue;
            const char res = r < results.size() && b < results[r].size() ? results[r][b] : '*';
            met[static_cast<std::size_t>(w)][static_cast<std::size_t>(k)] = true;
            met[static_cast<std::size_t>(k)][static_cast<std::size_t>(w)] = true;
            ++whites[static_cast<std::size_t>(w)];
            last[static_cast<std::size_t>(w)] = 1;
            last[static_cast<std::size_t>(k)] = -1;
            if (res == '1') score[static_cast<std::size_t>(w)] += 2;
            if (res == '0') score[static_cast<std::size_t>(k)] += 2;
            if (res == '=') {
                ++score[static_cast<std::size_t>(w)];
                ++score[static_cast<std::size_t>(k)];
            }
        }
    }
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        const auto ua = static_cast<std::size_t>(a), ub = static_cast<std::size_t>(b);
        if (score[ua] != score[ub]) return score[ua] > score[ub];
        return players[ua].elo > players[ub].elo;
    });
    std::vector<bool> paired(n, false);
    EventRound round;
    for (std::size_t i = 0; i < n; ++i) {
        const auto a = static_cast<std::size_t>(order[i]);
        if (paired[a]) continue;
        std::optional<std::size_t> b;
        for (std::size_t j = i + 1; j < n && !b; ++j) {
            const auto c = static_cast<std::size_t>(order[j]);
            if (!paired[c] && !met[a][c]) b = c;
        }
        for (std::size_t j = i + 1; j < n && !b; ++j) {  // all met: the next one free
            const auto c = static_cast<std::size_t>(order[j]);
            if (!paired[c]) b = c;
        }
        if (!b) break;  // the last one: no game this round
        paired[a] = paired[*b] = true;
        bool a_white           = true;
        if (whites[a] != whites[*b])
            a_white = whites[a] < whites[*b];
        else if (last[a] != last[*b])
            a_white = last[a] < last[*b];
        round.push_back(a_white ? EventBoard{static_cast<int>(a), static_cast<int>(*b)}
                                : EventBoard{static_cast<int>(*b), static_cast<int>(a)});
    }
    return round;
}

std::vector<EventPlayer> readEventPlayers(std::string_view text) {
    std::vector<EventPlayer> out;
    std::size_t at = 0;
    while (at <= text.size()) {
        const auto end = std::min(text.find('\n', at), text.size());
        std::string line(text.substr(at, end - at));
        at              = end + 1;
        const auto trim = [](std::string& s) {
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
            std::size_t i = 0;
            while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
            s.erase(0, i);
        };
        trim(line);
        // A number in front: "1 ", "1. ", "1) ".
        std::size_t digits = 0;
        while (digits < line.size() && std::isdigit(static_cast<unsigned char>(line[digits]))) ++digits;
        if (digits > 0 && digits < line.size()) {
            std::size_t after = digits;
            if (line[after] == '.' || line[after] == ')') ++after;
            if (after < line.size() && std::isspace(static_cast<unsigned char>(line[after]))) {
                line.erase(0, after);
                trim(line);
            }
        }
        if (line.empty()) {
            if (end >= text.size()) break;
            continue;
        }
        EventPlayer p;
        // An Elo at its end: a number of three or four digits after a space.
        if (const auto space = line.find_last_of(" \t"); space != std::string::npos) {
            const auto last = line.substr(space + 1);
            if (last.size() >= 3 && last.size() <= 4 && std::all_of(last.begin(), last.end(), [](char c) {
                    return std::isdigit(static_cast<unsigned char>(c));
                })) {
                p.elo = std::stoi(last);
                line.erase(space);
                trim(line);
            }
        }
        p.name = line;
        if (!p.name.empty()) out.push_back(std::move(p));
        if (end >= text.size()) break;
    }
    return out;
}

std::optional<std::string> pgnTimeControl(std::string_view text) {
    std::string t;
    for (const char c : text)
        if (!std::isspace(static_cast<unsigned char>(c)))
            t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (t.empty()) return std::nullopt;
    if (t == "-" || t == "?") return t;
    // Several periods, or moves per period: written as the PGN writes them, kept.
    if (t.find('/') != std::string::npos || t.find(':') != std::string::npos) {
        if (t.find_first_not_of("0123456789+/:.") == std::string::npos) return t;
        return std::nullopt;
    }
    // Each part: a number and its unit (h, min, m, ', s, sec, ''), or none.
    const auto part = [](std::string_view p, bool base) -> std::optional<double> {
        if (p.empty()) return std::nullopt;
        // "1h30": hours and minutes.
        if (const auto h = p.find('h'); h != std::string_view::npos) {
            const auto hours = p.substr(0, h);
            const auto rest  = p.substr(h + 1);
            std::string mins;
            for (const char c : rest)
                if (std::isdigit(static_cast<unsigned char>(c))) mins += c;
            if (hours.empty() || hours.find_first_not_of("0123456789") != std::string_view::npos) return std::nullopt;
            return std::stod(std::string(hours)) * 3600 + (mins.empty() ? 0.0 : std::stod(mins) * 60);
        }
        std::size_t digits = 0;
        while (digits < p.size() && (std::isdigit(static_cast<unsigned char>(p[digits])) || p[digits] == '.')) ++digits;
        if (digits == 0) return std::nullopt;
        double v;
        try {
            v = std::stod(std::string(p.substr(0, digits)));
        } catch (...) {
            return std::nullopt;
        }
        const auto unit = p.substr(digits);
        if (unit == "min" || unit == "mn" || unit == "m" || unit == "'") return v * 60;
        if (unit == "s" || unit == "sec" || unit == "''" || unit == "\"") return v;
        if (!unit.empty()) return std::nullopt;
        // No unit: a base under 1000 is minutes, as players write "90+30"; an increment is seconds.
        return base && v < 1000 ? v * 60 : v;
    };
    const auto plus = t.find('+');
    const auto base = part(std::string_view(t).substr(0, plus), true);
    if (!base) return std::nullopt;
    std::string out = std::to_string(static_cast<long long>(std::llround(*base)));
    if (plus != std::string::npos) {
        const auto inc = part(std::string_view(t).substr(plus + 1), false);
        if (!inc) return std::nullopt;
        out += "+" + std::to_string(static_cast<long long>(std::llround(*inc)));
    }
    return out;
}

std::string roundDate(std::string_view first, int round, int interval_days) {
    const std::string date(first);
    if (round <= 1 || interval_days <= 0) return date;
    if (date.size() != 10 || date[4] != '.' || date[7] != '.' || date.find('?') != std::string::npos) return date;
    try {
        const int y = std::stoi(date.substr(0, 4)), m = std::stoi(date.substr(5, 2)), d = std::stoi(date.substr(8, 2));
        const std::chrono::year_month_day ymd{std::chrono::year{y}, std::chrono::month{static_cast<unsigned>(m)},
                                              std::chrono::day{static_cast<unsigned>(d)}};
        if (!ymd.ok()) return date;
        const auto later =
            std::chrono::year_month_day{std::chrono::sys_days{ymd} + std::chrono::days{interval_days * (round - 1)}};
        char out[16];
        std::snprintf(out, sizeof out, "%04d.%02u.%02u", static_cast<int>(later.year()),
                      static_cast<unsigned>(later.month()), static_cast<unsigned>(later.day()));
        return out;
    } catch (...) {
        return date;
    }
}

std::vector<ImportedGame> eventGames(const EventSpec& spec, const std::vector<EventRound>& rounds, int first_round) {
    std::vector<ImportedGame> out;
    const auto& players = spec.players;
    for (std::size_t r = 0; r < rounds.size(); ++r) {
        const int round = first_round + static_cast<int>(r);
        for (std::size_t b = 0; b < rounds[r].size(); ++b) {
            const auto [w, k] = rounds[r][b];
            if (w < 0 || k < 0 || static_cast<std::size_t>(w) >= players.size() ||
                static_cast<std::size_t>(k) >= players.size())
                continue;
            const auto& white = players[static_cast<std::size_t>(w)];
            const auto& black = players[static_cast<std::size_t>(k)];
            std::string pgn;
            pgn += tour::pgnTagPair("Event", spec.event.empty() ? "?" : spec.event);
            pgn += tour::pgnTagPair("Site", spec.site.empty() ? "?" : spec.site);
            pgn += tour::pgnTagPair(
                "Date", spec.first_date.empty() ? "????.??.??" : roundDate(spec.first_date, round, spec.interval_days));
            pgn += tour::pgnTagPair("Round", std::to_string(round));
            pgn += tour::pgnTagPair("White", white.name);
            pgn += tour::pgnTagPair("Black", black.name);
            pgn += tour::pgnTagPair("Result", "*");
            if (white.elo > 0) pgn += tour::pgnTagPair("WhiteElo", std::to_string(white.elo));
            if (black.elo > 0) pgn += tour::pgnTagPair("BlackElo", std::to_string(black.elo));
            if (!spec.time_control.empty()) pgn += tour::pgnTagPair("TimeControl", spec.time_control);
            pgn += tour::pgnTagPair("Board", std::to_string(b + 1));
            pgn += "\n*\n";
            ImportedGame game;
            if (readImportedGame(pgn, game)) out.push_back(std::move(game));
        }
    }
    return out;
}

}  // namespace fcg::study
