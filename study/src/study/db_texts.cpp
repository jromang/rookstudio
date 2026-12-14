#include "db_texts.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <iterator>
#include <random>
#include <set>
#include <system_error>

#include <json.hpp>

#include <tour/files.hpp>

#include "import.hpp"
#include "pgn_lexer.hpp"

namespace fcg::study {

namespace fs = std::filesystem;

namespace {

std::string pathText(const fs::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

// A file read whole; nullopt when it cannot be.
std::optional<std::string> readAll(const fs::path& file, std::size_t most = std::string::npos) {
    tour::File in(tour::openFile(file, "rb"));
    if (!in) return std::nullopt;
    std::string out;
    char buffer[1 << 16];
    for (std::size_t n; out.size() < most && (n = std::fread(buffer, 1, sizeof buffer, in.get())) > 0;)
        out.append(buffer, n);
    if (out.size() > most) out.resize(most);
    return out;
}

std::string_view trimmed(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n'))
        s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n'))
        s.remove_suffix(1);
    return s;
}

std::string quotedField(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        if (c == ']' || c == '}' || c == '\n' || c == '\r') continue;  // would end the command, the comment or the line
        out += c;
    }
    return out + "\"";
}

// The next field of a command: a quoted text or a bare word.
std::optional<std::string> field(std::string_view& rest) {
    while (!rest.empty() && rest.front() == ' ') rest.remove_prefix(1);
    if (rest.empty()) return std::nullopt;
    std::string out;
    if (rest.front() == '"') {
        rest.remove_prefix(1);
        while (!rest.empty() && rest.front() != '"') {
            if (rest.front() == '\\' && rest.size() > 1) rest.remove_prefix(1);
            out += rest.front();
            rest.remove_prefix(1);
        }
        if (rest.empty()) return std::nullopt;
        rest.remove_prefix(1);
        return out;
    }
    while (!rest.empty() && rest.front() != ' ') {
        out += rest.front();
        rest.remove_prefix(1);
    }
    return out;
}

// Whether a FEN's placement reads as a board: eight ranks of eight squares, kings or not.
bool placementOf(std::string_view fen) {
    const auto space     = fen.find(' ');
    const auto placement = fen.substr(0, space);
    int ranks = 1, squares = 0;
    for (const char c : placement) {
        if (c == '/') {
            if (squares != 8) return false;
            ++ranks;
            squares = 0;
        } else if (c >= '1' && c <= '8') {
            squares += c - '0';
        } else if (std::string_view("pnbrqkPNBRQK").find(c) != std::string_view::npos) {
            ++squares;
        } else {
            return false;
        }
        if (squares > 8) return false;
    }
    return ranks == 8 && squares == 8;
}

// The end of a command that starts at `start` in `line`: its first ']' outside quotes; npos when it has none.
std::size_t commandEnd(std::string_view line, std::size_t start) {
    bool in_quotes = false;
    for (std::size_t i = start + 1; i < line.size(); ++i) {
        if (line[i] == '\\' && in_quotes) {
            ++i;
            continue;
        }
        if (line[i] == '"') in_quotes = !in_quotes;
        if (line[i] == ']' && !in_quotes) return i;
    }
    return std::string_view::npos;
}

// A line that opens or closes a block of code: ``` or ~~~ after three spaces at most.
bool fence(std::string_view line) {
    std::size_t i = 0;
    while (i < line.size() && i < 3 && line[i] == ' ') ++i;
    line.remove_prefix(i);
    return line.substr(0, 3) == "```" || line.substr(0, 3) == "~~~";
}

std::size_t codePoints(std::string_view s) {
    std::size_t n = 0;
    for (const char c : s) n += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    return n;
}

std::string unescapeTag(std::string_view value) {
    std::string out;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '\\' && i + 1 < value.size()) ++i;
        out += value[i];
    }
    return out;
}

}  // namespace

std::optional<std::size_t> DbTexts::intro() const {
    for (std::size_t i = 0; i < texts.size(); ++i)
        if (texts[i].intro) return i;
    return std::nullopt;
}

std::optional<std::size_t> DbTexts::find(std::string_view id) const {
    for (std::size_t i = 0; i < texts.size(); ++i)
        if (texts[i].id == id) return i;
    return std::nullopt;
}

fs::path textsFolder(const fs::path& database) { return database / fs::path(std::string(TEXTS_FOLDER)); }

fs::path textFile(const fs::path& database, std::string_view id) {
    return textsFolder(database) / fs::path(std::string(id) + ".md");
}

bool validTextId(std::string_view id) {
    if (id.empty() || id.size() > 64) return false;
    return std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

std::string newTextId(const fs::path& database) {
    static constexpr char LETTERS[] = "abcdefghijkmnpqrstuvwxyz23456789";  // no l, o, 0, 1: read back without doubt
    std::random_device device;
    std::mt19937_64 random((static_cast<uint64_t>(device()) << 32) ^ device());
    std::uniform_int_distribution<std::size_t> pick(0, sizeof LETTERS - 2);
    for (;;) {
        std::string id;
        for (int i = 0; i < 8; ++i) id += LETTERS[pick(random)];
        std::error_code ec;
        if (!fs::exists(textFile(database, id), ec)) return id;
    }
}

std::string firstHeading(std::string_view body) {
    bool code = false;
    for (std::size_t at = 0; at < body.size();) {
        auto end = body.find('\n', at);
        if (end == std::string_view::npos) end = body.size();
        auto line = body.substr(at, end - at);
        at        = end + 1;
        if (fence(line)) {
            code = !code;
            continue;
        }
        if (code) continue;
        line               = trimmed(line);
        std::size_t hashes = 0;
        while (hashes < line.size() && line[hashes] == '#') ++hashes;
        if (hashes == 0 || hashes > 6 || hashes >= line.size() || line[hashes] != ' ') continue;
        auto words = trimmed(line.substr(hashes));
        while (!words.empty() && words.back() == '#') words.remove_suffix(1);
        std::string out;
        for (const char c : trimmed(words))
            if (c != '*' && c != '_' && c != '`') out += c;
        return out;
    }
    return {};
}

DbTexts readTexts(const fs::path& database) {
    DbTexts out;
    const auto folder = textsFolder(database);
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return out;
    std::set<std::string> files;
    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        std::error_code e;
        if (!entry.is_regular_file(e)) continue;
        const auto name = entry.path().filename();
        if (name.extension() != ".md") continue;
        const auto id = pathText(name.stem());
        if (validTextId(id)) files.insert(id);
    }
    std::set<std::string> listed;
    if (const auto index = readAll(folder / std::string(TEXTS_INDEX))) {
        const auto j = nlohmann::json::parse(*index, nullptr, false);
        if (j.is_object())
            if (const auto it = j.find("texts"); it != j.end() && it->is_array())
                for (const auto& t : *it) {
                    if (!t.is_object()) continue;
                    DbText text;
                    if (const auto id = t.find("id"); id != t.end() && id->is_string())
                        text.id = id->get<std::string>();
                    if (!validTextId(text.id) || !files.count(text.id) || listed.count(text.id)) continue;
                    if (const auto title = t.find("title"); title != t.end() && title->is_string())
                        text.title = title->get<std::string>();
                    if (const auto intro = t.find("intro"); intro != t.end() && intro->is_boolean())
                        text.intro = intro->get<bool>();
                    listed.insert(text.id);
                    out.texts.push_back(std::move(text));
                }
    }
    for (const auto& id : files) {
        if (listed.count(id)) continue;
        DbText text;
        text.id = id;
        if (const auto body = readTextBody(database, id)) text.title = firstHeading(*body);
        if (text.title.empty()) text.title = id;
        out.texts.push_back(std::move(text));
    }
    bool intro = false;
    for (auto& t : out.texts) {
        if (t.intro && intro) t.intro = false;
        intro = intro || t.intro;
    }
    return out;
}

std::optional<std::string> readTextBody(const fs::path& database, std::string_view id, std::string* error) {
    if (!validTextId(id)) {
        if (error) *error = "not a text's name: " + std::string(id);
        return std::nullopt;
    }
    const auto file = textFile(database, id);
    auto body       = readAll(file);
    if (!body && error) *error = "cannot read " + pathText(file);
    return body;
}

bool writeTexts(const fs::path& database, const DbTexts& texts, std::string* error) {
    auto list = nlohmann::json::array();
    for (const auto& t : texts.texts) {
        nlohmann::json j = {{"id", t.id}, {"title", t.title}};
        if (t.intro) j["intro"] = true;
        list.push_back(std::move(j));
    }
    const nlohmann::json j = {{"version", TEXTS_VERSION}, {"texts", std::move(list)}};
    try {
        tour::replaceFile(textsFolder(database) / std::string(TEXTS_INDEX),
                          j.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n");
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
    return true;
}

bool saveText(const fs::path& database, DbTexts& texts, const DbText& text, std::string_view body, std::string* error) {
    if (!validTextId(text.id)) {
        if (error) *error = "not a text's name: " + text.id;
        return false;
    }
    DbTexts next = texts;
    if (const auto at = next.find(text.id))
        next.texts[*at] = text;
    else
        next.texts.push_back(text);
    if (text.intro)
        for (auto& t : next.texts) t.intro = t.id == text.id;
    try {
        tour::replaceFile(textFile(database, text.id), body);
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
    if (!writeTexts(database, next, error)) return false;
    texts = std::move(next);
    return true;
}

bool removeText(const fs::path& database, DbTexts& texts, std::string_view id, std::string* error) {
    const auto at = texts.find(id);
    if (!at) return true;
    DbTexts next = texts;
    next.texts.erase(next.texts.begin() + static_cast<std::ptrdiff_t>(*at));
    // The file first: an index that still names it is read without it; a file left would come back unnamed.
    std::error_code ec;
    fs::remove(textFile(database, id), ec);
    if (!writeTexts(database, next, error)) return false;
    texts = std::move(next);
    return true;
}

bool moveText(DbTexts& texts, std::size_t from, std::size_t to) {
    if (from >= texts.texts.size() || to >= texts.texts.size()) return false;
    if (from == to) return true;
    auto t = std::move(texts.texts[from]);
    texts.texts.erase(texts.texts.begin() + static_cast<std::ptrdiff_t>(from));
    texts.texts.insert(texts.texts.begin() + static_cast<std::ptrdiff_t>(to), std::move(t));
    return true;
}

void setIntroduction(DbTexts& texts, std::optional<std::size_t> index) {
    for (std::size_t i = 0; i < texts.texts.size(); ++i) texts.texts[i].intro = index && *index == i;
}

std::string diagramToken(std::string_view fen) { return "[diagram " + std::string(trimmed(fen)) + "]"; }

std::optional<std::string> readDiagramToken(std::string_view line) {
    line                            = trimmed(line);
    constexpr std::string_view head = "[diagram ";
    if (line.substr(0, head.size()) != head || line.back() != ']') return std::nullopt;
    const auto fen = trimmed(line.substr(head.size(), line.size() - head.size() - 1));
    if (!placementOf(fen)) return std::nullopt;
    return std::string(fen);
}

std::string positionLinkCommand(const PositionLink& link) {
    return "[%rs position " + quotedField(link.label) + " " + quotedField(link.fen) + "]";
}

std::optional<PositionLink> readPositionLink(std::string_view command) {
    constexpr std::string_view head = "[%rs position ";
    if (command.substr(0, head.size()) != head || command.empty() || command.back() != ']') return std::nullopt;
    auto rest        = command.substr(head.size(), command.size() - head.size() - 1);
    const auto label = field(rest);
    const auto fen   = field(rest);
    if (!label || !fen || !placementOf(*fen)) return std::nullopt;
    return PositionLink{*label, *fen};
}

std::vector<TextToken> textTokens(std::string_view body) {
    std::vector<TextToken> out;
    bool code = false;
    for (std::size_t at = 0; at < body.size();) {
        auto end = body.find('\n', at);
        if (end == std::string_view::npos) end = body.size();
        const auto start = at;
        auto line        = body.substr(at, end - at);
        at               = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (fence(line)) {
            code = !code;
            continue;
        }
        if (code) continue;
        if (auto fen = readDiagramToken(line)) {
            TextToken t;
            t.kind  = TextToken::Kind::Diagram;
            t.begin = start;
            t.end   = start + line.size();
            t.fen   = std::move(*fen);
            out.push_back(std::move(t));
            continue;
        }
        bool in_code = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '`') {
                in_code = !in_code;
                continue;
            }
            if (in_code || line[i] != '[' || line.substr(i, 5) != "[%rs ") continue;
            const auto close = commandEnd(line, i);
            if (close == std::string_view::npos) break;
            const auto command = line.substr(i, close - i + 1);
            TextToken t;
            t.begin = start + i;
            t.end   = start + close + 1;
            if (auto game = readGameLink(command)) {
                t.kind  = TextToken::Kind::Game;
                t.label = game->label;
                t.game  = std::move(*game);
                out.push_back(std::move(t));
            } else if (auto position = readPositionLink(command)) {
                t.kind  = TextToken::Kind::Position;
                t.label = std::move(position->label);
                t.fen   = std::move(position->fen);
                out.push_back(std::move(t));
            }
            i = close;
        }
    }
    return out;
}

std::string introductionPgn(std::string_view title, std::string_view body) {
    std::string event;
    for (const char c : title) {
        if (c == '"' || c == '\\') event += '\\';
        if (c == '\n' || c == '\r') continue;
        event += c;
    }
    std::string text;
    for (const char c : trimmed(body)) text += c == '}' ? ')' : c;
    return "[Event \"" + event +
           "\"]\n[Site \"?\"]\n[Date \"????.??.??\"]\n[Round \"-\"]\n[White \"?\"]\n[Black \"?\"]\n[Result "
           "\"*\"]\n\n{\n" +
           text + "\n}\n*\n";
}

std::optional<PgnIntroduction> pgnIntroduction(std::string_view head) {
    PgnLexer lex(head);
    std::string event, comment;
    bool tags = false;
    for (;;) {
        const auto word = lex.next();
        if (word.kind == PgnToken::Tag) {
            if (!comment.empty()) return std::nullopt;  // another game's: the first one had no result
            tags = true;
            if (word.text == "Event") event = unescapeTag(word.value);
            continue;
        }
        if (word.kind == PgnToken::Comment) {
            if (!comment.empty()) comment += "\n\n";
            comment += word.text;
            continue;
        }
        if (word.kind != PgnToken::Result) return std::nullopt;  // moves, or the text's end
        if (!tags) return std::nullopt;
        // The comment's lines as written, without carriage returns, its empty lines around it left out.
        std::string body;
        for (std::size_t i = 0; i < comment.size(); ++i)
            if (!(comment[i] == '\r' && i + 1 < comment.size() && comment[i + 1] == '\n')) body += comment[i];
        while (!body.empty() &&
               (body.back() == ' ' || body.back() == '\t' || body.back() == '\n' || body.back() == '\r'))
            body.pop_back();
        std::size_t first = 0;
        for (std::size_t i = 0; i < body.size(); ++i) {
            if (body[i] == '\n') first = i + 1;
            if (body[i] != ' ' && body[i] != '\t' && body[i] != '\n' && body[i] != '\r') break;
        }
        body.erase(0, first);
        const auto tokens      = textTokens(body);
        const bool long_enough = codePoints(body) >= INTRO_MIN_CHARS || !firstHeading(body).empty() ||
                                 std::any_of(tokens.begin(), tokens.end(),
                                             [](const TextToken& t) { return t.kind == TextToken::Kind::Diagram; });
        if (!long_enough) return std::nullopt;
        PgnIntroduction out;
        const auto named = trimmed(event);
        out.title        = named.empty() || named == "?" ? firstHeading(body) : std::string(named);
        out.body         = std::move(body);
        out.game_bytes   = lex.offset();
        return out;
    }
}

std::optional<PgnIntroduction> fileIntroduction(const fs::path& file) {
    auto ext = pathText(file.extension());
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    std::string head;
    try {
        if (ext == ".pgn" || ext == ".txt") {
            const auto read = readAll(file, std::size_t{1} << 20);
            if (!read) return std::nullopt;
            head = *read;
        } else {
            const std::atomic<bool> cancel{false};
            for (const auto& line : readLines(file, 1, 4000, cancel)) head += line + "\n";
        }
    } catch (const std::exception&) {
        return std::nullopt;
    }
    return pgnIntroduction(head);
}

}  // namespace fcg::study
