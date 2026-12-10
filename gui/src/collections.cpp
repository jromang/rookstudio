#include "collections.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>
#include <system_error>

#include <fmt/include/fmt/format.h>
#include <json.hpp>
#include <study/comment_langs.hpp>
#include <study/fsrs_json.hpp>
#include <study/pgn_reader.hpp>

#include "console.hpp"
#include "i18n.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

constexpr std::string_view START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

std::string_view trimmed(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

std::vector<std::string_view> words(std::string_view s) {
    std::vector<std::string_view> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        const auto start = i;
        while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        if (i > start) out.push_back(s.substr(start, i - start));
    }
    return out;
}

// A SAN move of the position, its marks (!, ?, +, #) aside; none when it is not one.
std::optional<chess::Move> sanMove(const chess::Board& board, std::string_view san) {
    std::string text(san);
    while (!text.empty() && std::string_view("!?").find(text.back()) != std::string_view::npos) text.pop_back();
    if (text.empty()) return std::nullopt;
    try {
        const auto move = chess::uci::parseSan(board, text);
        if (move == chess::Move::NO_MOVE) return std::nullopt;
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), move) == legal.end()) return std::nullopt;
        return move;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

// The EPD operations after the four fields: "bm Qg6; id \"WAC.001\";", as (opcode, operands), quotes kept.
std::vector<std::pair<std::string, std::string>> operations(std::string_view text) {
    std::vector<std::pair<std::string, std::string>> out;
    std::string current;
    bool quoted      = false;
    const auto flush = [&] {
        const auto op = trimmed(current);
        if (!op.empty()) {
            const auto space = op.find_first_of(" \t");
            out.emplace_back(std::string(op.substr(0, space)),
                             space == std::string_view::npos ? std::string() : std::string(trimmed(op.substr(space))));
        }
        current.clear();
    };
    for (const char c : text) {
        if (c == '"') quoted = !quoted;
        if (c == ';' && !quoted) {
            flush();
        } else {
            current += c;
        }
    }
    flush();
    return out;
}

std::string unquoted(std::string_view s) {
    s = trimmed(s);
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') s = s.substr(1, s.size() - 2);
    return std::string(s);
}

bool allDigits(std::string_view s) {
    return !s.empty() &&
           std::all_of(s.begin(), s.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
}

// A line of an EPD file or of a list of FEN: its exercise, or the reason it is left out. `operations` is set when the
// line has some.
std::optional<Exercise> exerciseLine(std::string_view line, std::size_t number, std::vector<RefusedLine>& refused,
                                     bool& has_operations) {
    const auto fields = words(line);
    if (fields.size() < 4) {
        refused.push_back({number, TR("it is not a position")});
        return std::nullopt;
    }
    // The four fields, then a FEN's two counters or EPD's operations.
    const auto rest = trimmed(line.substr(static_cast<std::size_t>(fields[3].data() - line.data()) + fields[3].size()));
    std::string halfmoves = "0", fullmoves = "1";
    const auto counters = words(rest);
    std::vector<std::pair<std::string, std::string>> ops;
    if (counters.size() >= 2 && allDigits(counters[0]) && allDigits(counters[1])) {
        halfmoves = std::string(counters[0]);
        fullmoves = std::string(counters[1]);
        ops = operations(rest.substr(static_cast<std::size_t>(counters[1].data() - rest.data()) + counters[1].size()));
    } else {
        ops = operations(rest);
    }
    for (const auto& [op, value] : ops) {
        if (op == "hmvc" && allDigits(value)) halfmoves = value;
        if (op == "fmvn" && allDigits(value)) fullmoves = value;
    }
    Exercise e;
    e.line = number;
    e.fen  = fmt::format("{} {} {} {} {} {}", fields[0], fields[1], fields[2], fields[3], halfmoves, fullmoves);
    if (const auto problem = positionProblem(e.fen); !problem.empty()) {
        refused.push_back({number, problem});
        return std::nullopt;
    }
    const chess::Board board(e.fen);
    for (const auto& [op, value] : ops) {
        if (op == "bm" || op == "am") {
            has_operations = true;
            auto& moves    = op == "bm" ? e.best : e.avoid;
            for (const auto san : words(value)) {
                const auto move = sanMove(board, san);
                if (!move) {
                    refused.push_back({number, trf("“{} {}” is not legal in this position", op, san)});
                    return std::nullopt;
                }
                moves.push_back(chess::uci::moveToUci(*move));
            }
        } else if (op == "id") {
            has_operations = true;
            e.name         = unquoted(value);
        } else if (op == "c0") {
            has_operations = true;
            e.comment      = unquoted(value);
        } else if (!op.empty()) {
            has_operations = true;
        }
    }
    return e;
}

std::size_t lineAt(std::string_view text, std::size_t offset) {
    return 1 +
           static_cast<std::size_t>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(offset), '\n'));
}

std::vector<std::string> uciOf(const std::vector<ReplayMove>& moves) {
    std::vector<std::string> out;
    for (const auto& m : moves) out.push_back(chess::uci::moveToUci(m.move));
    return out;
}

void readPgnExercises(std::string_view text, ExerciseImport& out, const std::atomic<bool>* stop,
                      std::atomic<uint64_t>* progress, uint64_t base) {
    std::size_t at = 0;
    while (at < text.size()) {
        if (stop && stop->load()) return;
        // The next game's first tag or move: what is before (blank lines) is no game.
        while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at]))) ++at;
        if (at >= text.size()) break;
        const auto read = study::readPgnGame(text.substr(at));
        const auto line = lineAt(text, at);
        if (!read.tree) {
            // A FEN tag that is no position: said as the EPD's are.
            std::string why = read.error.empty() ? std::string(TR("no game")) : read.error;
            const auto game = text.substr(at, read.end > 0 ? read.end : std::string_view::npos);
            if (const auto tag = game.find("[FEN \""); tag != std::string_view::npos) {
                const auto start = tag + 6;
                const auto end   = game.find('"', start);
                if (end != std::string_view::npos)
                    if (auto problem = positionProblem(std::string(game.substr(start, end - start))); !problem.empty())
                        why = std::move(problem);
            }
            out.refused.push_back({line, why});
            if (read.end == 0) break;
            at += read.end;
            continue;
        }
        const auto& game = read.tree->main;
        Exercise e;
        e.line           = line;
        e.fen            = game.start_fen.empty() ? std::string(START_FEN) : game.start_fen;
        const auto event = game.header("Event");
        const auto round = game.header("Round");
        if (!event.empty() && event != "?") e.name = event;
        if (!round.empty() && round != "?" && round != "-") e.name += (e.name.empty() ? "" : " ") + round;
        e.comment = study::shownText(game.pre_comment, game.pre_langs, i18n::languageCode());  // #190
        if (const auto problem = positionProblem(e.fen); !problem.empty()) {
            out.refused.push_back({line, problem});
        } else {
            if (!game.moves.empty()) {
                // Each line from the position: the game's, then each variation's (its parent's moves before it).
                std::vector<std::vector<std::string>> lines{uciOf(game.moves)};
                for (const auto& v : read.tree->variations) {
                    const auto& parent = v.parent < 0 ? lines[0]
                                         : static_cast<std::size_t>(v.parent) + 1 < lines.size()
                                             ? lines[static_cast<std::size_t>(v.parent) + 1]
                                             : lines[0];
                    std::vector<std::string> line_moves(
                        parent.begin(),
                        parent.begin() + std::min<std::ptrdiff_t>(v.from, static_cast<std::ptrdiff_t>(parent.size())));
                    for (const auto& m : uciOf(v.moves)) line_moves.push_back(m);
                    lines.push_back(std::move(line_moves));
                }
                e.lines = std::move(lines);
            }
            out.exercises.push_back(std::move(e));
        }
        if (read.end == 0) break;
        at += read.end;
        if (progress) progress->store(base + at);
    }
}

}  // namespace

Exercise::Judge Exercise::judge() const {
    if (!lines.empty()) return Judge::Lines;
    if (!best.empty()) return Judge::Best;
    if (!avoid.empty()) return Judge::Avoid;
    return Judge::Engine;
}

std::string positionProblem(const std::string& fen) {
    const auto fields = words(fen);
    if (fields.size() < 2) return TR("it is not a position");
    // The squares, read here: a malformed placement is never given to the board.
    int rank = 0, file = 0, white_kings = 0, black_kings = 0;
    bool edge_pawn = false;
    for (const char c : fields[0]) {
        if (c == '/') {
            if (file != 8) return TR("it is not a position");
            ++rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
        } else if (std::string_view("pnbrqkPNBRQK").find(c) != std::string_view::npos) {
            if (c == 'K') ++white_kings;
            if (c == 'k') ++black_kings;
            if ((c == 'p' || c == 'P') && (rank == 0 || rank == 7)) edge_pawn = true;
            ++file;
        } else {
            return TR("it is not a position");
        }
        if (file > 8) return TR("it is not a position");
    }
    if (rank != 7 || file != 8) return TR("it is not a position");
    if (fields[1] != "w" && fields[1] != "b") return TR("it is not a position");
    if (white_kings == 0) return TR("the position has no white king");
    if (black_kings == 0) return TR("the position has no black king");
    if (white_kings > 1 || black_kings > 1) return TR("the position has two kings of a colour");
    if (edge_pawn) return TR("a pawn stands on the first or the last rank");
    try {
        const chess::Board board(fen);
        const auto other = ~board.sideToMove();
        if (board.isAttacked(board.kingSq(other), board.sideToMove()))
            return TR("the side that does not move is in check");
    } catch (const std::exception&) {
        return TR("it is not a position");
    }
    return {};
}

std::size_t ExerciseImport::count(Exercise::Judge judge) const {
    return static_cast<std::size_t>(
        std::count_if(exercises.begin(), exercises.end(), [&](const Exercise& e) { return e.judge() == judge; }));
}

ExerciseImport readExercisesText(std::string_view text, std::string_view format) {
    ExerciseImport out;
    if (format == "PGN") {
        out.format      = "PGN";
        const auto utf8 = study::utf8Text(text);
        readPgnExercises(utf8, out, nullptr, nullptr, 0);
        return out;
    }
    bool has_operations = false;
    std::size_t number = 0, at = 0;
    while (at <= text.size()) {
        const auto end  = text.find('\n', at);
        const auto line = trimmed(text.substr(at, end == std::string_view::npos ? std::string_view::npos : end - at));
        ++number;
        if (!line.empty() && line.front() != '#' && line.front() != '%')
            if (auto e = exerciseLine(line, number, out.refused, has_operations))
                out.exercises.push_back(std::move(*e));
        if (end == std::string_view::npos) break;
        at = end + 1;
    }
    out.format = format == "EPD" || has_operations ? "EPD" : "FEN";
    return out;
}

ExerciseImport readExercisesFile(const fs::path& file, const std::atomic<bool>* stop, std::atomic<uint64_t>* progress) {
    std::ifstream in(file, std::ios::binary);
    std::stringstream buffer;
    buffer << in.rdbuf();
    const auto text = buffer.str();
    auto ext        = file.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
    if (ext == ".pgn") {
        ExerciseImport out;
        out.format      = "PGN";
        const auto utf8 = study::utf8Text(text);
        readPgnExercises(utf8, out, stop, progress, 0);
        if (progress) progress->store(text.size());
        return out;
    }
    auto out = readExercisesText(text, ext == ".epd" ? "EPD" : "");
    if (progress) progress->store(text.size());
    return out;
}

std::size_t Collection::done() const {
    return static_cast<std::size_t>(
        std::count_if(results.begin(), results.end(), [](const ExerciseResult& r) { return r.tries > 0; }));
}

std::size_t Collection::right() const {
    return static_cast<std::size_t>(std::count_if(
        results.begin(), results.end(), [](const ExerciseResult& r) { return r.tries > 0 && r.first_right; }));
}

std::size_t Collection::count(Exercise::Judge judge) const {
    return static_cast<std::size_t>(
        std::count_if(exercises.begin(), exercises.end(), [&](const Exercise& e) { return e.judge() == judge; }));
}

std::string collectionId(std::string_view name, const std::vector<std::string>& taken) {
    std::string base;
    for (const char c : name) {
        const auto u = static_cast<unsigned char>(c);
        if (std::isalnum(u) && u < 128)
            base += static_cast<char>(std::tolower(u));
        else if (!base.empty() && base.back() != '-')
            base += '-';
        if (base.size() >= 40) break;
    }
    while (!base.empty() && base.back() == '-') base.pop_back();
    if (base.empty()) base = "collection";
    auto id = base;
    for (int n = 2; std::find(taken.begin(), taken.end(), id) != taken.end(); ++n) id = fmt::format("{}-{}", base, n);
    return id;
}

namespace {

nlohmann::json toJson(const Collection& c) {
    nlohmann::json exercises = nlohmann::json::array();
    for (const auto& e : c.exercises) exercises.push_back(exerciseJson(e));
    nlohmann::json results = nlohmann::json::array();
    for (const auto& r : c.results)
        results.push_back({{"tries", r.tries}, {"first_right", r.first_right}, {"last", r.last}});
    nlohmann::json cards = nlohmann::json::object();
    for (const auto& [index, card] : c.cards) cards[std::to_string(index)] = card;
    return {{"name", c.name},         {"origin", c.origin}, {"format", c.format},
            {"imported", c.imported}, {"review", c.review}, {"next", c.next},
            {"exercises", exercises}, {"results", results}, {"cards", cards}};
}

}  // namespace

nlohmann::json exerciseJson(const Exercise& e) {
    nlohmann::json j = {{"fen", e.fen}, {"line", e.line}};
    if (!e.name.empty()) j["name"] = e.name;
    if (!e.comment.empty()) j["comment"] = e.comment;
    if (!e.best.empty()) j["best"] = e.best;
    if (!e.avoid.empty()) j["avoid"] = e.avoid;
    if (!e.lines.empty()) j["lines"] = e.lines;
    // A database's exercise (#212): its fields only when there, so that the other files stay as they were.
    if (e.game) {
        nlohmann::json g = {
            {"folder", e.game->folder}, {"database", e.game->database}, {"id", e.game->id}, {"ply", e.game->ply}};
        if (!e.game->white.empty()) g["white"] = e.game->white;
        if (!e.game->black.empty()) g["black"] = e.game->black;
        if (!e.game->event.empty()) g["event"] = e.game->event;
        if (!e.game->date.empty()) g["date"] = e.game->date;
        if (!e.game->result.empty()) g["result"] = e.game->result;
        j["game"] = std::move(g);
    }
    const auto score = [](const ExerciseScore& s) {
        return s.mate != 0 ? nlohmann::json{{"mate", s.mate}} : nlohmann::json{{"cp", s.cp}};
    };
    if (!e.kind.empty()) j["kind"] = e.kind;
    if (e.best_score) j["best_score"] = score(*e.best_score);
    if (e.next_score) j["next_score"] = score(*e.next_score);
    if (!e.next.empty()) j["next"] = e.next;
    if (!e.played.empty()) j["played"] = e.played;
    if (!e.solution.empty()) j["solution"] = e.solution;
    if (!e.themes.empty()) j["themes"] = e.themes;
    return j;
}

namespace {

std::vector<std::string> strings(const nlohmann::json& j, const char* key) {
    std::vector<std::string> out;
    if (const auto it = j.find(key); it != j.end() && it->is_array())
        for (const auto& s : *it)
            if (s.is_string()) out.push_back(s.get<std::string>());
    return out;
}

Collection fromJson(const nlohmann::json& j, std::string id) {
    Collection c;
    c.id       = std::move(id);
    c.name     = j.value("name", c.id);
    c.origin   = j.value("origin", "");
    c.format   = j.value("format", "");
    c.imported = j.value("imported", int64_t{0});
    c.review   = j.value("review", false);
    c.next     = j.value("next", std::size_t{0});
    if (const auto it = j.find("exercises"); it != j.end() && it->is_array())
        for (const auto& x : *it)
            if (auto e = exerciseOf(x)) c.exercises.push_back(std::move(*e));
    if (const auto it = j.find("results"); it != j.end() && it->is_array())
        for (const auto& r : *it)
            if (r.is_object())
                c.results.push_back({r.value("tries", 0), r.value("first_right", false), r.value("last", int64_t{0})});
    c.results.resize(c.exercises.size());
    if (const auto it = j.find("cards"); it != j.end() && it->is_object())
        for (const auto& [key, card] : it->items()) {
            try {
                const auto index = std::stoul(key);
                if (index < c.exercises.size()) c.cards[index] = card.get<study::fsrs::Card>();
            } catch (const std::exception&) {
            }
        }
    c.next = std::min(c.next, c.exercises.size());
    return c;
}

}  // namespace

std::optional<Exercise> exerciseOf(const nlohmann::json& x) {
    if (!x.is_object()) return std::nullopt;
    Exercise e;
    e.fen     = x.value("fen", "");
    e.name    = x.value("name", "");
    e.comment = x.value("comment", "");
    e.line    = x.value("line", std::size_t{0});
    e.best    = strings(x, "best");
    e.avoid   = strings(x, "avoid");
    if (const auto lines = x.find("lines"); lines != x.end() && lines->is_array())
        for (const auto& l : *lines)
            if (l.is_array()) {
                std::vector<std::string> moves;
                for (const auto& m : l)
                    if (m.is_string()) moves.push_back(m.get<std::string>());
                e.lines.push_back(std::move(moves));
            }
    // A database's exercise (#212).
    if (const auto g = x.find("game"); g != x.end() && g->is_object()) {
        ExerciseGame game;
        game.folder   = g->value("folder", "");
        game.database = g->value("database", "");
        game.id       = g->value("id", uint64_t{0});
        game.ply      = g->value("ply", 0);
        game.white    = g->value("white", "");
        game.black    = g->value("black", "");
        game.event    = g->value("event", "");
        game.date     = g->value("date", "");
        game.result   = g->value("result", "");
        e.game        = std::move(game);
    }
    const auto score = [&](const char* key) -> std::optional<ExerciseScore> {
        const auto s = x.find(key);
        if (s == x.end() || !s->is_object()) return std::nullopt;
        return ExerciseScore{s->value("cp", 0), s->value("mate", 0)};
    };
    e.kind       = x.value("kind", "");
    e.best_score = score("best_score");
    e.next_score = score("next_score");
    e.next       = x.value("next", "");
    e.played     = x.value("played", "");
    e.solution   = strings(x, "solution");
    e.themes     = strings(x, "themes");
    if (!positionProblem(e.fen).empty()) return std::nullopt;
    return e;
}

std::vector<Collection> readCollections(const fs::path& folder) {
    std::vector<Collection> out;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        if (entry.path().extension() != ".json") continue;
        std::ifstream in(entry.path(), std::ios::binary);
        const auto j = nlohmann::json::parse(in, nullptr, false);
        if (!j.is_object()) {
            Console::instance().add(trf("{}: the collection could not be read and was left out", entry.path().string()),
                                    true);
            continue;
        }
        try {
            out.push_back(fromJson(j, entry.path().stem().string()));
        } catch (const std::exception& e) {
            Console::instance().add(
                trf("{}: the collection could not be read and was left out ({})", entry.path().string(), e.what()),
                true);
        }
    }
    std::sort(out.begin(), out.end(), [](const Collection& a, const Collection& b) { return a.name < b.name; });
    return out;
}

bool writeCollection(const fs::path& folder, const Collection& collection) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / (collection.id + ".json"), toJson(collection));
}

bool removeCollection(const fs::path& folder, const std::string& id) {
    std::error_code ec;
    return fs::remove(folder / (id + ".json"), ec);
}

namespace {

std::string sanOf(const chess::Board& board, const std::string& uci) {
    try {
        const auto move = chess::uci::uciToMove(board, uci);
        return chess::uci::moveToSan(board, move);
    } catch (const std::exception&) {
        return uci;
    }
}

std::string quotedEpd(const std::string& s) {
    std::string out = "\"";
    for (const char c : s) out += c == '"' ? '\'' : c;
    return out + "\"";
}

// Moves from `board` in PGN: "12. Qg6 fxg6 13. Bxg6", the first one numbered whoever plays it.
std::string pgnMoves(chess::Board board, const std::vector<std::string>& moves, std::size_t from) {
    std::string out;
    for (std::size_t i = from; i < moves.size(); ++i) {
        const bool white = board.sideToMove() == chess::Color::WHITE;
        if (white || i == from) out += fmt::format("{}{} ", board.fullMoveNumber(), white ? "." : "...");
        chess::Move move;
        try {
            move = chess::uci::uciToMove(board, moves[i]);
        } catch (const std::exception&) {
            break;
        }
        out += chess::uci::moveToSan(board, move) + " ";
        board.makeMove(move);
    }
    return std::string(trimmed(out));
}

}  // namespace

std::string collectionEpd(const Collection& collection) {
    std::string out;
    for (const auto& e : collection.exercises) {
        const auto fields = words(e.fen);
        if (fields.size() < 4) continue;
        const chess::Board board(e.fen);
        std::string line = fmt::format("{} {} {} {}", fields[0], fields[1], fields[2], fields[3]);
        auto best        = e.best;
        if (best.empty() && !e.lines.empty() && !e.lines[0].empty()) best.push_back(e.lines[0][0]);
        if (!best.empty()) {
            line += " bm";
            for (const auto& m : best) line += " " + sanOf(board, m);
            line += ";";
        }
        if (!e.avoid.empty()) {
            line += " am";
            for (const auto& m : e.avoid) line += " " + sanOf(board, m);
            line += ";";
        }
        if (!e.name.empty()) line += " id " + quotedEpd(e.name) + ";";
        if (!e.comment.empty()) line += " c0 " + quotedEpd(e.comment) + ";";
        // A database's exercise (#212): its themes, their keys as Lichess writes its puzzles' themes.
        if (!e.themes.empty()) {
            std::string themes;
            for (const auto& t : e.themes) themes += (themes.empty() ? "" : " ") + t;
            line += (e.comment.empty() ? " c0 " : " c1 ") + quotedEpd(themes) + ";";
        }
        out += line + "\n";
    }
    return out;
}

namespace {

std::string pgnTag(const std::string& value) {
    std::string out;
    for (const char c : value) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

// "+0.93", "#3", "#-2": a score as the collection's table says it.
std::string scoreText(const ExerciseScore& s) {
    return s.mate != 0 ? fmt::format("#{}", s.mate) : fmt::format("{:+.2f}", s.cp / 100.0);
}

// A database's exercise as its game up to the position, the move played there, and the engine's solution as its
// variation; empty when its game is not given back, or no longer reaches the position.
std::string gameExercisePgn(const Exercise& e, const ExerciseGames& games) {
    if (!e.game || !games) return {};
    const auto text = games(e);
    if (!text) return {};
    chess::Board board(text->start_fen.empty() ? std::string(START_FEN) : text->start_fen);
    const chess::Board start = board;
    for (const auto& u : text->moves) {
        chess::Move move;
        try {
            move = chess::uci::uciToMove(board, u);
        } catch (const std::exception&) {
            return {};
        }
        board.makeMove(move);
    }
    // The position reached is the exercise's (its squares, side, castling and en passant).
    const auto fields = [](const std::string& fen) {
        auto w = words(fen);
        if (w.size() > 4) w.resize(4);
        return std::vector<std::string>(w.begin(), w.end());
    };
    if (fields(board.getFen()) != fields(e.fen)) return {};
    std::string out;
    bool result_tag    = false;
    std::string result = "*";
    for (const auto& [name, value] : text->tags) {
        if (name == "FEN" || name == "SetUp") continue;
        if (name == "Result") {
            result_tag = true;
            result     = value.empty() ? "*" : value;
        }
        out += fmt::format("[{} \"{}\"]\n", name, pgnTag(value));
    }
    if (!result_tag) out += "[Result \"*\"]\n";
    if (!text->start_fen.empty()) out += fmt::format("[FEN \"{}\"]\n[SetUp \"1\"]\n", text->start_fen);
    out += "\n";
    std::string moves = pgnMoves(start, text->moves, 0);
    // The move played, the solution as its variation, with what the engine says of both.
    std::string said;
    if (e.best_score && e.next_score)
        said = trf("{}: {}, the next {}", e.kind == "saves" ? TR("One move saves the game") : TR("One move wins"),
                   scoreText(*e.best_score), scoreText(*e.next_score));
    const auto played = e.played.empty() ? std::string() : pgnMoves(board, {e.played}, 0);
    const auto line   = pgnMoves(board, e.solution.empty() ? e.best : e.solution, 0);
    if (!played.empty()) {
        moves += (moves.empty() ? "" : " ") + played;
        if (!said.empty()) moves += " {" + said + "}";
        if (!line.empty()) moves += " (" + line + ")";
    } else if (!line.empty()) {
        if (!said.empty()) moves += (moves.empty() ? "{" : " {") + said + "}";
        moves += (moves.empty() ? "" : " ") + line;
    }
    out += moves + (moves.empty() ? "" : " ") + result + "\n\n";
    return out;
}

}  // namespace

std::string collectionPgn(const Collection& collection, const ExerciseGames& games) {
    std::string out;
    for (const auto& e : collection.exercises) {
        if (auto game = gameExercisePgn(e, games); !game.empty()) {
            out += game;
            continue;
        }
        out += fmt::format("[Event \"{}\"]\n", e.name.empty() ? collection.name : e.name);
        // A database's exercise whose game is not there: its players, its position, its solution as its moves.
        if (e.game) {
            if (!e.game->white.empty()) out += fmt::format("[White \"{}\"]\n", pgnTag(e.game->white));
            if (!e.game->black.empty()) out += fmt::format("[Black \"{}\"]\n", pgnTag(e.game->black));
            if (!e.game->date.empty()) out += fmt::format("[Date \"{}\"]\n", pgnTag(e.game->date));
            out += fmt::format("[FEN \"{}\"]\n[SetUp \"1\"]\n\n", e.fen);
            const auto line = pgnMoves(chess::Board(e.fen), e.solution.empty() ? e.best : e.solution, 0);
            out += line + (line.empty() ? "" : " ") + "*\n\n";
            continue;
        }
        out += fmt::format("[FEN \"{}\"]\n[SetUp \"1\"]\n\n", e.fen);
        const chess::Board start(e.fen);
        if (!e.comment.empty()) out += "{" + e.comment + "} ";
        if (e.lines.empty()) {
            out += "*\n\n";
            continue;
        }
        // The game's line, each other line as a variation where it leaves it.
        const auto& main   = e.lines[0];
        chess::Board board = start;
        std::string text;
        bool numbered = true;  // the first move, and Black's after a variation, take their number
        for (std::size_t i = 0; i < main.size(); ++i) {
            const bool white = board.sideToMove() == chess::Color::WHITE;
            if (white || numbered) text += fmt::format("{}{} ", board.fullMoveNumber(), white ? "." : "...");
            numbered = false;
            chess::Move move;
            try {
                move = chess::uci::uciToMove(board, main[i]);
            } catch (const std::exception&) {
                break;
            }
            text += chess::uci::moveToSan(board, move);
            for (std::size_t k = 1; k < e.lines.size(); ++k) {
                const auto& other = e.lines[k];
                std::size_t d     = 0;
                while (d < main.size() && d < other.size() && main[d] == other[d]) ++d;
                if (d == i && d < other.size()) {
                    text += " (" + pgnMoves(board, other, i) + ")";
                    numbered = true;
                }
            }
            board.makeMove(move);
            text += " ";
        }
        text = std::string(trimmed(text));
        out += text + " *\n\n";
    }
    return out;
}

}  // namespace fcg
