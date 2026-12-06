#include "epd.hpp"

#include <algorithm>
#include <cctype>

#include "scan_board.hpp"

namespace fcg::study {

namespace {

std::string_view trimmed(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// A PGN tag's value: its backslashes and quotes escaped.
std::string quoted(std::string_view v) {
    std::string out;
    for (const char c : v) {
        if (c == '\\' || c == '"') out += '\\';
        out += c;
    }
    return out;
}

// An operand without its quotes.
std::string unquoted(std::string_view v) {
    v = trimmed(v);
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
    return std::string(v);
}

}  // namespace

bool positionsFile(std::string_view file_name) {
    const auto dot = file_name.rfind('.');
    if (dot == std::string_view::npos) return false;
    const auto ext = lower(file_name.substr(dot));
    return ext == ".epd" || ext == ".fen";
}

bool epdGame(std::string_view line, const std::string& name, uint64_t number, ImportedGame& out) {
    line = trimmed(line);
    if (line.empty() || line.front() == '#' || line.front() == '%') return false;
    // The position's four fields, then a FEN's two counters or the operations.
    std::vector<std::string_view> fields;
    std::size_t at = 0;
    while (fields.size() < 4 && at < line.size()) {
        while (at < line.size() && line[at] == ' ') ++at;
        const auto end = std::min(line.find(' ', at), line.size());
        if (end > at) fields.push_back(line.substr(at, end - at));
        at = end;
    }
    if (fields.size() < 4) return false;
    std::string_view rest = trimmed(line.substr(std::min(at, line.size())));
    std::string halfmove = "0", fullmove = "1";
    // A FEN line: its two counters.
    if (!rest.empty() && std::isdigit(static_cast<unsigned char>(rest.front()))) {
        const auto space = rest.find(' ');
        halfmove         = std::string(rest.substr(0, space));
        rest             = space == std::string_view::npos ? std::string_view{} : trimmed(rest.substr(space));
        if (!rest.empty() && std::isdigit(static_cast<unsigned char>(rest.front()))) {
            const auto sp = rest.find(' ');
            fullmove      = std::string(rest.substr(0, sp));
            rest          = sp == std::string_view::npos ? std::string_view{} : trimmed(rest.substr(sp));
        }
    }
    // The operations: "opcode operand…;", a quoted operand holding a ';' kept whole.
    std::string id, comments, others;
    while (!rest.empty()) {
        std::size_t end = 0;
        bool quote      = false;
        while (end < rest.size() && (quote || rest[end] != ';')) {
            if (rest[end] == '"') quote = !quote;
            ++end;
        }
        const auto op = trimmed(rest.substr(0, end));
        rest          = end < rest.size() ? trimmed(rest.substr(end + 1)) : std::string_view{};
        if (op.empty()) continue;
        const auto space   = op.find(' ');
        const auto code    = lower(op.substr(0, space));
        const auto operand = space == std::string_view::npos ? std::string_view{} : trimmed(op.substr(space));
        if (code == "id") {
            id = unquoted(operand);
        } else if (code == "hmvc") {
            halfmove = std::string(operand);
        } else if (code == "fmvn") {
            fullmove = std::string(operand);
        } else if (code.size() == 2 && code[0] == 'c' && std::isdigit(static_cast<unsigned char>(code[1]))) {
            if (!comments.empty()) comments += ' ';
            comments += unquoted(operand);
        } else {
            if (!others.empty()) others += "; ";
            others += std::string(op);
        }
    }
    const auto all_digits = [](const std::string& s) {
        return !s.empty() &&
               std::all_of(s.begin(), s.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
    };
    if (!all_digits(halfmove)) halfmove = "0";
    if (!all_digits(fullmove) || fullmove == "0") fullmove = "1";
    const std::string fen = std::string(fields[0]) + ' ' + std::string(fields[1]) + ' ' + std::string(fields[2]) + ' ' +
                            std::string(fields[3]) + ' ' + halfmove + ' ' + fullmove;
    ScanBoard check;
    if (!check.setFen(fen, false) && !check.setFen(fen, true)) return false;
    const auto event = id.empty() ? name + ' ' + std::to_string(number) : id;
    std::string pgn =
        "[Event \"" + quoted(event) + "\"]\n[Site \"?\"]\n[Date \"????.??.??\"]\n[Round \"" + std::to_string(number) +
        "\"]\n[White \"?\"]\n[Black \"?\"]\n[Result \"*\"]\n[SetUp \"1\"]\n[FEN \"" + quoted(fen) + "\"]\n\n";
    std::string comment = comments;
    if (!others.empty()) comment += (comment.empty() ? "" : " ") + others;
    std::erase_if(comment, [](char c) { return c == '{' || c == '}'; });
    if (!comment.empty()) pgn += "{" + comment + "} ";
    pgn += "*\n";
    out = ImportedGame{};
    return readImportedGame(pgn, out);
}

EpdGames epdGames(std::string_view text, const std::string& name) {
    EpdGames out;
    uint64_t number = 0;
    std::size_t at  = 0;
    while (at <= text.size()) {
        const auto end  = std::min(text.find('\n', at), text.size());
        const auto line = trimmed(text.substr(at, end - at));
        at              = end + 1;
        if (line.empty() || line.front() == '#' || line.front() == '%') {
            if (end >= text.size()) break;
            continue;
        }
        ImportedGame game;
        if (epdGame(line, name, number + 1, game)) {
            ++number;
            out.games.push_back(std::move(game));
        } else {
            ++out.unread;
        }
        if (end >= text.size()) break;
    }
    return out;
}

}  // namespace fcg::study
