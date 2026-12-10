#include "course.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>

#include "comment_langs.hpp"
#include "game_tree.hpp"
#include "pgn_reader.hpp"

namespace fcg::study {

namespace {

constexpr std::string_view HEAD = "[%rs question";

// A text as a field writes it: quoted, `"` and `\` escaped, its spaces single, without what would end the command or
// the comment.
std::string quoted(std::string_view text) {
    std::string out = "\"";
    bool space      = false;
    for (const char c : text) {
        if (c == ']' || c == '}') continue;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            space = true;
            continue;
        }
        if (space && out.size() > 1) out += ' ';
        space = false;
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + "\"";
}

// A text as it reads back once written: its spaces single, trimmed, without `]` and `}`.
std::string tidyText(std::string_view text) {
    const auto q = quoted(text);
    std::string out;
    for (std::size_t i = 1; i + 1 < q.size(); ++i) {
        if (q[i] == '\\' && i + 2 < q.size()) ++i;
        out += q[i];
    }
    return out;
}

void skipSpaces(std::string_view& rest) {
    while (!rest.empty() && rest.front() == ' ') rest.remove_prefix(1);
}

// A quoted text at the front of `rest`, taken; none when its quote does not close.
std::optional<std::string> quotedText(std::string_view& rest) {
    if (rest.empty() || rest.front() != '"') return std::nullopt;
    std::string out;
    for (std::size_t i = 1; i < rest.size(); ++i) {
        if (rest[i] == '\\' && i + 1 < rest.size()) {
            out += rest[++i];
            continue;
        }
        if (rest[i] == '"') {
            rest.remove_prefix(i + 1);
            return out;
        }
        out += rest[i];
    }
    return std::nullopt;
}

// A word at the front of `rest` (up to a space), taken.
std::string_view word(std::string_view& rest) {
    const auto end = std::min(rest.find(' '), rest.size());
    const auto out = rest.substr(0, end);
    rest.remove_prefix(end);
    return out;
}

std::optional<int> number(std::string_view text) {
    int value       = 0;
    const auto* end = text.data() + text.size();
    const auto r    = std::from_chars(text.data(), end, value);
    if (r.ec != std::errc() || r.ptr != end) return std::nullopt;
    return value;
}

bool hasComment(const ReplayMove& m) {
    return hasText(m.notes.after, m.notes.after_langs) || hasText(m.notes.before, m.notes.before_langs);
}

uint64_t fnv(uint64_t h, std::string_view text) {
    for (const unsigned char c : text) {
        h ^= c;
        h *= 1099511628211ull;
    }
    h ^= 0xff;  // a field's end, so that "ab" + "c" and "a" + "bc" differ
    h *= 1099511628211ull;
    return h;
}

}  // namespace

std::string questionCommand(const CourseQuestion& q) {
    std::string out(HEAD);
    out += ' ' + std::to_string(std::clamp(q.points, 0, COURSE_MOST_POINTS));
    if (const auto hint = tidyText(q.hint); !hint.empty()) out += ' ' + quoted(hint);
    if (const auto solution = tidyText(q.solution); !solution.empty()) out += " solution=" + quoted(solution);
    if (q.seconds > 0) out += " time=" + std::to_string(q.seconds);
    for (const auto& e : q.extra) out += ' ' + e;
    return out + "]";
}

std::optional<CourseQuestion> readQuestion(std::string_view command) {
    if (command.substr(0, HEAD.size()) != HEAD || command.size() < HEAD.size() + 1 || command.back() != ']')
        return std::nullopt;
    auto rest = command.substr(HEAD.size(), command.size() - HEAD.size() - 1);
    if (!rest.empty() && rest.front() != ' ') return std::nullopt;  // "[%rs questions" is another command
    CourseQuestion q;
    skipSpaces(rest);
    // The points, when the first field is a number.
    {
        auto probe = rest;
        if (const auto points = number(word(probe))) {
            q.points = std::clamp(*points, 0, COURSE_MOST_POINTS);
            rest     = probe;
        }
    }
    skipSpaces(rest);
    // The hint, quoted.
    if (!rest.empty() && rest.front() == '"') {
        auto hint = quotedText(rest);
        if (!hint) return std::nullopt;
        q.hint = std::move(*hint);
    }
    // The fields.
    for (skipSpaces(rest); !rest.empty(); skipSpaces(rest)) {
        const auto eq = rest.find('=');
        const auto sp = rest.find(' ');
        if (eq == std::string_view::npos || (sp != std::string_view::npos && sp < eq)) {
            // A word that is no field: kept as written.
            q.extra.emplace_back(word(rest));
            continue;
        }
        const auto key = rest.substr(0, eq);
        auto value     = rest.substr(eq + 1);
        if (!value.empty() && value.front() == '"') {
            const auto before = value;
            auto text         = quotedText(value);
            if (!text) return std::nullopt;
            const auto raw = before.substr(0, before.size() - value.size());
            if (key == "solution")
                q.solution = std::move(*text);
            else
                q.extra.push_back(std::string(key) + "=" + std::string(raw));
            rest = value;
            continue;
        }
        rest.remove_prefix(eq + 1);
        const auto bare = word(rest);
        const auto n    = key == "time" ? number(bare) : std::nullopt;
        if (n && *n > 0)
            q.seconds = *n;
        else
            q.extra.push_back(std::string(key) + "=" + std::string(bare));
    }
    return q;
}

std::optional<CourseQuestion> questionOf(const MoveNotes& notes) {
    for (const auto& c : notes.commands)
        if (auto q = readQuestion(c)) return q;
    return std::nullopt;
}

bool setQuestion(MoveNotes& notes, const std::optional<CourseQuestion>& question) {
    auto& commands = notes.commands;
    const auto it  = std::find_if(commands.begin(), commands.end(),
                                  [](const std::string& c) { return readQuestion(c).has_value(); });
    if (!question) {
        if (it == commands.end()) return false;
        commands.erase(it);
        return true;
    }
    auto text = questionCommand(*question);
    if (it == commands.end()) {
        commands.push_back(std::move(text));
        return true;
    }
    if (*it == text) return false;
    *it = std::move(text);
    return true;
}

bool hasQuestions(const GameTree& tree) {
    return std::any_of(tree.main.moves.begin(), tree.main.moves.end(),
                       [](const ReplayMove& m) { return questionOf(m.notes).has_value(); });
}

std::vector<int> courseVariations(const GameTree& tree, int ply) {
    std::vector<int> out;
    for (const int v : variationsAt(tree, -1, ply))
        if (!tree.variations[static_cast<std::size_t>(v)].moves.empty()) out.push_back(v);
    return out;
}

bool annotatorMoment(const GameTree& tree, int ply) {
    if (ply < 0 || ply >= static_cast<int>(tree.main.moves.size())) return false;
    const auto& m = tree.main.moves[static_cast<std::size_t>(ply)];
    if (hasComment(m) || questionOf(m.notes)) return true;
    if (std::any_of(m.notes.nags.begin(), m.notes.nags.end(), [](uint8_t n) { return n >= 1 && n <= 6; })) return true;
    return !courseVariations(tree, ply).empty();
}

std::vector<CourseStop> courseStops(const GameTree& tree, CourseStops stops) {
    std::vector<CourseStop> out;
    const auto& moves = tree.main.moves;
    for (int ply = 0; ply < static_cast<int>(moves.size()); ++ply) {
        const auto& m = moves[static_cast<std::size_t>(ply)];
        if (isNullMove(m.move)) continue;  // a pass is no move to find
        const auto question = questionOf(m.notes);
        bool stop           = false;
        switch (stops) {
            case CourseStops::Moments:
                stop = annotatorMoment(tree, ply);
                break;
            case CourseStops::White:
                stop = m.mover == chess::Color::WHITE;
                break;
            case CourseStops::Black:
                stop = m.mover == chess::Color::BLACK;
                break;
            case CourseStops::Questions:
                stop = question.has_value();
                break;
        }
        if (!stop) continue;
        CourseStop s;
        s.ply      = ply;
        s.authored = question.has_value();
        if (question) s.question = *question;
        out.push_back(std::move(s));
    }
    return out;
}

CourseVerdict judgeCourseMove(const GameTree& tree, int ply, chess::Move move, int points) {
    CourseVerdict out;
    if (ply < 0 || ply >= static_cast<int>(tree.main.moves.size())) return out;
    if (tree.main.moves[static_cast<std::size_t>(ply)].move == move) {
        out.game_move = true;
        out.points    = std::max(0, points);
        return out;
    }
    // The annotator's variations in its place: the first that begins with the move and is not marked ? or ?? gives
    // half; one marked so is said, worth nothing.
    for (const int v : courseVariations(tree, ply)) {
        const auto& first = tree.variations[static_cast<std::size_t>(v)].moves.front();
        if (first.move != move) continue;
        const bool bad =
            std::any_of(first.notes.nags.begin(), first.notes.nags.end(), [](uint8_t n) { return n == 2 || n == 4; });
        if (out.variation < 0 || (out.marked_bad && !bad)) {
            out.variation  = v;
            out.marked_bad = bad;
        }
        if (!bad) break;
    }
    if (out.variation >= 0 && !out.marked_bad) out.points = std::max(0, points) / 2;
    return out;
}

uint64_t courseGameId(const GameTree& tree) {
    uint64_t h     = 14695981039346656037ull;
    const auto& g  = tree.main;
    const auto fen = g.start_fen.empty() ? std::string(chess::constants::STARTPOS) : g.start_fen;
    h              = fnv(h, fen);
    for (const auto& m : g.moves) h = fnv(h, chess::uci::moveToUci(m.move, false));
    for (const char* tag : {"White", "Black", "Event", "Date", "Round"}) h = fnv(h, g.header(tag));
    return h;
}

std::string courseGameKey(const GameTree& tree) {
    char out[17];
    std::snprintf(out, sizeof out, "%016llx", static_cast<unsigned long long>(courseGameId(tree)));
    return out;
}

std::vector<std::string> splitPgnGames(std::string_view text) {
    std::vector<std::string> out;
    for (std::size_t at = 0; at < text.size();) {
        const auto rest = text.substr(at);
        const auto read = readPgnGame(rest);
        if (!read.tree || read.end == 0) break;
        auto one = std::string(rest.substr(0, read.end));
        // Its spaces at both ends left out.
        while (!one.empty() && std::isspace(static_cast<unsigned char>(one.back()))) one.pop_back();
        std::size_t lead = 0;
        while (lead < one.size() && std::isspace(static_cast<unsigned char>(one[lead]))) ++lead;
        if (lead < one.size()) out.push_back(one.substr(lead));
        at += read.end;
    }
    return out;
}

}  // namespace fcg::study
