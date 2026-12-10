#include "calculation.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>

#include <fmt/include/fmt/format.h>
#include <study/fsrs_json.hpp>

#include "board_text.hpp"
#include "game_analysis.hpp"  // endScore()
#include "hint_ladder.hpp"
#include "piece_letters.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;
using fastchess::Score;
using fastchess::ScoreType;

namespace {

std::string uciOf(chess::Move move) { return chess::uci::moveToUci(move, false); }

bool legal(const chess::Board& board, chess::Move move) {
    if (move == chess::Move::NO_MOVE) return false;
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}

chess::Move moveOf(const chess::Board& board, const std::string& uci) {
    try {
        const auto m = chess::uci::uciToMove(board, uci);
        return legal(board, m) ? m : chess::Move::NO_MOVE;
    } catch (const std::exception&) {
        return chess::Move::NO_MOVE;
    }
}

bool over(const chess::Board& board) { return board.isGameOver().second != chess::GameResult::NONE; }

constexpr std::string_view ELLIPSIS = "\xE2\x80\xA6";

// A move's number before it, "33.", "33…", "33...", and dots alone ("...Rd1"): left aside. "0-0" is castling, "1-0" a
// result: kept for their readers.
std::string_view withoutNumber(std::string_view t) {
    std::size_t i = 0;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) ++i;
    std::size_t j    = i;
    bool dots        = false;
    const auto skipd = [&] {
        for (;;) {
            if (j < t.size() && t[j] == '.') {
                ++j;
                dots = true;
            } else if (t.substr(j, ELLIPSIS.size()) == ELLIPSIS) {
                j += ELLIPSIS.size();
                dots = true;
            } else {
                return;
            }
        }
    };
    skipd();
    if (i > 0 && !dots && j < t.size()) return t;  // "0-0", "1-0"
    return t.substr(j);
}

bool result(std::string_view t) {
    return t == "1-0" || t == "0-1" || t == "1/2-1/2" || t == "\xC2\xBD-\xC2\xBD" || t == "*";
}

// The signs after a move: + # ! ? left aside.
std::string_view withoutSigns(std::string_view t) {
    while (!t.empty() && (t.back() == '+' || t.back() == '#' || t.back() == '!' || t.back() == '?')) t.remove_suffix(1);
    return t;
}

// A SAN as the moves typed are matched: without its x, =, + and #; castling's 0 as O; a promotion's piece in capitals.
std::string plainSan(std::string_view san) {
    std::string out;
    for (const char c : san) {
        if (c == 'x' || c == '=' || c == '+' || c == '#' || c == ':') continue;
        out += c == '0' ? 'O' : c;
    }
    // "e8q": the piece a pawn promotes to, in capitals.
    if (out.size() >= 3 && (out[out.size() - 2] == '8' || out[out.size() - 2] == '1')) {
        char& p = out.back();
        if (p == 'q' || p == 'r' || p == 'n') p = static_cast<char>(std::toupper(static_cast<unsigned char>(p)));
        // 'b' stays a file: "b8b" is no move anyway.
    }
    return out;
}

// The first letter of a text, UTF-8 (the Russian piece letters are two bytes).
char32_t firstLetter(std::string_view t) {
    if (t.empty()) return 0;
    const auto b = static_cast<unsigned char>(t[0]);
    if (b < 0x80) return b;
    const int extra = b >= 0xF0 ? 3 : b >= 0xE0 ? 2 : 1;
    char32_t c      = b & (0x3F >> extra);
    for (int i = 1; i <= extra && static_cast<std::size_t>(i) < t.size(); ++i)
        c = (c << 6) | (static_cast<unsigned char>(t[static_cast<std::size_t>(i)]) & 0x3F);
    return c;
}

bool pieceLetter(char c) { return c == 'K' || c == 'Q' || c == 'R' || c == 'B' || c == 'N'; }

chess::PieceType pieceOf(char c) {
    switch (c) {
        case 'K':
            return chess::PieceType::KING;
        case 'Q':
            return chess::PieceType::QUEEN;
        case 'R':
            return chess::PieceType::ROOK;
        case 'B':
            return chess::PieceType::BISHOP;
        default:
            return chess::PieceType::KNIGHT;
    }
}

// What an English SAN typed (plainSan()) reads as on `board`.
TypedMoveRead readEnglish(const chess::Board& board, const std::string& typed) {
    TypedMoveRead out;
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    std::vector<chess::Move> exact;
    for (const auto& m : moves)
        if (plainSan(chess::uci::moveToSan(board, m)) == typed) exact.push_back(m);
    if (exact.size() == 1) {
        out.status = TypedStatus::Move;
        out.move   = exact.front();
        return out;
    }
    if (exact.size() > 1) {
        out.status  = TypedStatus::Ambiguous;
        out.options = exact;
        return out;
    }
    // A piece's move named with more or less than it needs: "Nbd2" where one knight goes there, "Nd2" where two do.
    if (typed.size() >= 3 && pieceLetter(typed[0])) {
        const auto target = typed.substr(typed.size() - 2);
        if (target[0] >= 'a' && target[0] <= 'h' && target[1] >= '1' && target[1] <= '8') {
            const auto from = typed.substr(1, typed.size() - 3);
            const int to    = (target[1] - '1') * 8 + (target[0] - 'a');
            std::vector<chess::Move> fit;
            for (const auto& m : moves) {
                if (m.typeOf() == chess::Move::CASTLING || m.to().index() != to) continue;
                if (board.at(m.from()).type() != pieceOf(typed[0])) continue;
                bool ok = true;
                for (const char c : from) {
                    if (c >= 'a' && c <= 'h' && static_cast<int>(m.from().file()) != c - 'a') ok = false;
                    if (c >= '1' && c <= '8' && static_cast<int>(m.from().rank()) != c - '1') ok = false;
                    if (!(c >= 'a' && c <= 'h') && !(c >= '1' && c <= '8')) ok = false;
                }
                if (ok) fit.push_back(m);
            }
            if (fit.size() == 1) {
                out.status = TypedStatus::Move;
                out.move   = fit.front();
                return out;
            }
            if (fit.size() > 1) {
                out.status  = TypedStatus::Ambiguous;
                out.options = fit;
                return out;
            }
        }
    }
    out.status = TypedStatus::Illegal;
    return out;
}

std::string numberedText(const chess::Board& board, std::string_view shown) {
    return fmt::format("{}{}{}", board.fullMoveNumber(), board.sideToMove() == chess::Color::WHITE ? "." : "…", shown);
}

std::string sanOf(const chess::Board& board, chess::Move move) { return localSan(chess::uci::moveToSan(board, move)); }

// An engine's line as the verdict writes it: five moves, or a mate within seven.
constexpr std::size_t SHORT_LINE = 5;
constexpr std::size_t MATE_LINE  = 7;
std::vector<std::string> shortLine(chess::Board board, const std::vector<std::string>& uci) {
    std::vector<std::string> out;
    for (const auto& u : uci) {
        const auto m = moveOf(board, u);
        if (m == chess::Move::NO_MOVE || out.size() >= MATE_LINE) break;
        out.push_back(u);
        board.makeMove<true>(m);
    }
    if (out.size() > SHORT_LINE && board.isGameOver().first != chess::GameResultReason::CHECKMATE)
        out.resize(SHORT_LINE);
    return out;
}

std::string sideName(chess::Color side) {
    return side == chess::Color::WHITE ? std::string(TR("White")) : std::string(TR("Black"));
}

// A comparable value of a score for the side it is about: a mate sooner is better, being mated later is better.
int64_t rankOf(const Score& s) {
    if (s.isMate()) return s.value > 0 ? 1000000 - s.value : -1000000 - s.value;
    return std::clamp<int64_t>(s.value, -900000, 900000);
}

bool mates(const Score& s) { return s.isMate() && s.value > 0; }
bool mated(const Score& s) { return s.isMate() && s.value <= 0; }

}  // namespace

// ---------------------------------------------------------------------------
// Modes and sources

const char* calcModeKey(CalcMode mode) {
    switch (mode) {
        case CalcMode::Candidates:
            return "candidates";
        case CalcMode::Blind:
            return "blind";
        default:
            return "lines";
    }
}

std::optional<CalcMode> calcModeOf(std::string_view key) {
    if (key == "candidates") return CalcMode::Candidates;
    if (key == "lines") return CalcMode::Lines;
    if (key == "blind") return CalcMode::Blind;
    return std::nullopt;
}

std::string calcModeName(CalcMode mode) {
    switch (mode) {
        case CalcMode::Candidates:
            return TR("the candidates only");
        case CalcMode::Blind:
            return TR("a blind line");
        default:
            return TR("the candidates then the lines");
    }
}

const char* calcSourceKey(CalcSource source) {
    switch (source) {
        case CalcSource::Puzzles:
            return "puzzles";
        case CalcSource::Collection:
            return "collection";
        case CalcSource::Mistakes:
            return "mistakes";
        default:
            return "position";
    }
}

std::optional<CalcSource> calcSourceOf(std::string_view key) {
    if (key == "puzzles") return CalcSource::Puzzles;
    if (key == "collection") return CalcSource::Collection;
    if (key == "mistakes") return CalcSource::Mistakes;
    if (key == "position") return CalcSource::Position;
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// The exercise

chess::Board CalcExercise::before() const {
    chess::Board b;
    if (!b.setFen(fen)) return chess::Board();
    return b;
}

std::optional<chess::Move> CalcExercise::lastMove() const {
    if (last.empty()) return std::nullopt;
    const auto b = before();
    const auto m = moveOf(b, last);
    if (m == chess::Move::NO_MOVE) return std::nullopt;
    return m;
}

chess::Board CalcExercise::board() const {
    auto b = before();
    if (const auto m = lastMove()) b.makeMove<true>(*m);
    return b;
}

nlohmann::json calcExerciseJson(const CalcExercise& e) {
    nlohmann::json j = {{"id", e.id}, {"source", calcSourceKey(e.source)}, {"fen", e.fen}, {"title", e.title}};
    if (!e.last.empty()) j["last"] = e.last;
    if (e.rating > 0) j["rating"] = e.rating;
    if (!e.themes.empty()) j["themes"] = e.themes;
    if (!e.solution.empty()) j["solution"] = e.solution;
    if (!e.collection.empty()) {
        j["collection"] = e.collection;
        j["place"]      = e.place;
    }
    if (e.mistake != 0) j["mistake"] = fmt::format("{:016x}", e.mistake);
    return j;
}

std::optional<CalcExercise> calcExerciseOf(const nlohmann::json& j) {
    if (!j.is_object()) return std::nullopt;
    try {
        CalcExercise e;
        e.id         = j.at("id").get<std::string>();
        e.source     = calcSourceOf(j.value("source", "position")).value_or(CalcSource::Position);
        e.fen        = j.at("fen").get<std::string>();
        e.title      = j.value("title", std::string());
        e.last       = j.value("last", std::string());
        e.rating     = j.value("rating", 0);
        e.themes     = j.value("themes", std::vector<std::string>{});
        e.solution   = j.value("solution", std::vector<std::string>{});
        e.collection = j.value("collection", std::string());
        e.place      = j.value("place", std::size_t{0});
        if (const auto k = j.value("mistake", std::string()); !k.empty())
            e.mistake = std::strtoull(k.c_str(), nullptr, 16);
        chess::Board b;
        if (e.id.empty() || !b.setFen(e.fen)) return std::nullopt;
        if (!e.last.empty() && !e.lastMove()) return std::nullopt;
        return e;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<CalcExercise> positionExercise(const std::string& fen, const std::string& last,
                                             const std::string& title) {
    CalcExercise e;
    e.source = CalcSource::Position;
    e.fen    = fen;
    e.last   = last;
    e.title  = title;
    chess::Board b;
    if (!b.setFen(fen)) return std::nullopt;
    if (!last.empty() && !e.lastMove()) return std::nullopt;
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, e.board());
    if (moves.empty()) return std::nullopt;
    e.id = "fen:" + e.board().getFen();
    return e;
}

// ---------------------------------------------------------------------------
// The moves typed

TypedMoveRead readTypedMove(const chess::Board& board, std::string_view token, i18n::Language language) {
    const auto t = withoutSigns(withoutNumber(token));
    TypedMoveRead out;
    if (t.empty()) return out;
    std::vector<i18n::Language> tried;
    std::optional<TypedMoveRead> ambiguous;
    for (const auto as : {language, notationLanguage(), i18n::language(), i18n::Language::English}) {
        if (std::find(tried.begin(), tried.end(), as) != tried.end()) continue;
        tried.push_back(as);
        const auto read = readEnglish(board, plainSan(englishTyped(t, as)));
        if (read.status == TypedStatus::Move) return read;
        if (read.status == TypedStatus::Ambiguous && !ambiguous) ambiguous = read;
    }
    if (ambiguous) return *ambiguous;
    // A text that begins as a move does, in one of the languages: a move, that cannot be played here.
    const char32_t first = firstLetter(t);
    const bool begins    = std::any_of(tried.begin(), tried.end(), [&](auto as) { return beginsMove(first, as); });
    out.status           = begins ? TypedStatus::Illegal : TypedStatus::NotAMove;
    return out;
}

TypedLine readTypedLine(const chess::Board& start, std::string_view text, i18n::Language language,
                        const chess::Board* before, chess::Move candidate) {
    TypedLine out;
    auto board     = start;
    bool first     = true;
    std::size_t at = 0;
    while (at < text.size()) {
        // The next word: spaces, commas and semicolons between them.
        while (at < text.size() && (std::isspace(static_cast<unsigned char>(text[at])) || text[at] == ',' ||
                                    text[at] == ';' || text[at] == '(' || text[at] == ')'))
            ++at;
        std::size_t end = at;
        while (end < text.size() && !std::isspace(static_cast<unsigned char>(text[end])) && text[end] != ',' &&
               text[end] != ';' && text[end] != '(' && text[end] != ')')
            ++end;
        const auto word = text.substr(at, end - at);
        at              = end;
        if (word.empty()) continue;
        if (result(word)) continue;
        const auto move_text = withoutNumber(word);
        if (withoutSigns(move_text).empty()) continue;  // a number alone, "…"
        if (first && before && candidate != chess::Move::NO_MOVE) {
            const auto again = readTypedMove(*before, move_text, language);
            if (again.status == TypedStatus::Move && again.move == candidate &&
                readTypedMove(board, move_text, language).status != TypedStatus::Move) {
                out.repeated = true;
                first        = false;
                continue;
            }
        }
        first             = false;
        const auto shown  = std::string(withoutSigns(move_text));
        const auto number = numberedText(board, shown);
        if (over(board)) {
            out.error    = trf("{}: the game is over before it", number);
            out.error_at = out.moves.size();
            return out;
        }
        const auto read = readTypedMove(board, move_text, language);
        if (read.status == TypedStatus::Move) {
            out.moves.push_back(read.move);
            board.makeMove<true>(read.move);
            continue;
        }
        out.error_at = out.moves.size();
        if (read.status == TypedStatus::Ambiguous) {
            std::string options;
            for (const auto& m : read.options) options += (options.empty() ? "" : ", ") + sanOf(board, m);
            out.error = trf("{}: say which piece ({})", number, options);
        } else if (read.status == TypedStatus::NotAMove) {
            out.error = trf("“{}” is not a move", shown);
        } else {
            out.error = trf("{} cannot be played here", number);
        }
        return out;
    }
    return out;
}

std::string calcLineText(const chess::Board& start, const std::vector<chess::Move>& moves) {
    std::string out;
    auto board = start;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        if (!legal(board, moves[i])) break;
        const auto san = sanOf(board, moves[i]);
        if (i == 0 || board.sideToMove() == chess::Color::WHITE)
            out += (out.empty() ? "" : " ") + numberedText(board, san);
        else
            out += " " + san;
        board.makeMove<true>(moves[i]);
    }
    return out;
}

std::string calcLineText(const chess::Board& start, const std::vector<std::string>& uci) {
    std::vector<chess::Move> moves;
    auto board = start;
    for (const auto& u : uci) {
        const auto m = moveOf(board, u);
        if (m == chess::Move::NO_MOVE) break;
        moves.push_back(m);
        board.makeMove<true>(m);
    }
    return calcLineText(start, moves);
}

// ---------------------------------------------------------------------------
// Scores and verdicts

const char* calcVerdictKey(CalcVerdict verdict) {
    switch (verdict) {
        case CalcVerdict::Mate:
            return "mate";
        case CalcVerdict::Wins:
            return "wins";
        case CalcVerdict::Equal:
            return "equal";
        case CalcVerdict::Loses:
            return "loses";
        default:
            return "";
    }
}

CalcVerdict calcVerdictOf(std::string_view key) {
    if (key == "mate") return CalcVerdict::Mate;
    if (key == "wins") return CalcVerdict::Wins;
    if (key == "equal") return CalcVerdict::Equal;
    if (key == "loses") return CalcVerdict::Loses;
    return CalcVerdict::None;
}

std::string calcVerdictName(CalcVerdict verdict, chess::Color side) {
    const bool white = side == chess::Color::WHITE;
    switch (verdict) {
        case CalcVerdict::Mate:
            return TR("mate");
        case CalcVerdict::Wins:
            return white ? TR("White wins") : TR("Black wins");
        case CalcVerdict::Equal:
            return TR("equal");
        case CalcVerdict::Loses:
            return white ? TR("White loses") : TR("Black loses");
        default:
            return TR("no verdict");
    }
}

Score parentScore(const Score& child) {
    if (child.isMate()) return Score{ScoreType::MATE, child.value <= 0 ? -child.value + 1 : -child.value};
    return Score{ScoreType::CP, -child.value};
}

Score userScore(const Score& score, bool user_to_move) {
    if (user_to_move) return score;
    if (score.isMate()) return Score{ScoreType::MATE, score.value == 0 ? 1 : -score.value};
    return Score{ScoreType::CP, -score.value};
}

bool keepsResult(const Score& best, const Score& move) {
    if (mates(best)) return mates(move);
    if (mated(best)) return rankOf(move) >= rankOf(best);
    if (mates(move)) return true;
    if (mated(move)) return false;
    return move.value >= best.value - CALC_GOOD_CP;
}

bool keepsDefence(const Score& best, const Score& move) {
    if (keepsResult(best, move)) return true;
    const auto wins = [](const Score& s) { return mates(s) || (!s.isMate() && s.value >= CALC_WIN_CP); };
    return !best.isMate() && wins(best) && wins(move);
}

bool verdictHolds(CalcVerdict verdict, const Score& user) {
    switch (verdict) {
        case CalcVerdict::Mate:
            return mates(user);
        case CalcVerdict::Wins:
            return mates(user) || (!user.isMate() && user.value >= CALC_EDGE_CP);
        case CalcVerdict::Equal:
            return !user.isMate() && std::abs(user.value) < CALC_WIN_CP;
        case CalcVerdict::Loses:
            return mated(user) || (!user.isMate() && user.value <= -CALC_EDGE_CP);
        default:
            return false;
    }
}

CalcVerdict engineVerdict(const Score& user) {
    if (mates(user)) return CalcVerdict::Mate;
    if (mated(user)) return CalcVerdict::Loses;
    if (user.value >= (CALC_WIN_CP + CALC_EDGE_CP) / 2) return CalcVerdict::Wins;
    if (user.value <= -(CALC_WIN_CP + CALC_EDGE_CP) / 2) return CalcVerdict::Loses;
    return CalcVerdict::Equal;
}

std::string calcScoreText(const Score& user) {
    if (user.isMate()) {
        const auto n = static_cast<uint64_t>(std::max<int64_t>(1, std::abs(user.value)));
        return user.value > 0 ? trn("mate in {}", "mate in {}", n, n) : trn("mated in {}", "mated in {}", n, n);
    }
    return fmt::format("{:+.2f}", static_cast<double>(user.value) / 100.0);
}

// ---------------------------------------------------------------------------
// The judge

int CalcReport::found() const {
    return static_cast<int>(std::count_if(candidates.begin(), candidates.end(), [](const auto& c) { return c.good; }));
}

bool CalcReport::bestFound() const {
    return std::any_of(candidates.begin(), candidates.end(), [](const auto& c) { return c.best; });
}

CalcJudge::CalcJudge(chess::Board start, CalcAnswer answer) : start_(std::move(start)), answer_(std::move(answer)) {}

void CalcJudge::give(uint64_t key, std::vector<CalcSearch> lines) {
    if (lines.empty()) lines.push_back(CalcSearch{});
    searches_[key] = std::move(lines);
}

void CalcJudge::take(const CalcJudge& other) {
    for (const auto& [key, lines] : other.searches_) searches_.emplace(key, lines);
}

std::optional<CalcJudge::Query> CalcJudge::next() const {
    auto w = walk(false);
    if (w.missing.empty()) return std::nullopt;
    return w.missing.front();
}

std::vector<CalcJudge::Query> CalcJudge::ahead() const { return walk(true).missing; }

CalcReport CalcJudge::report() const {
    auto w = walk(false);
    return w.report ? *w.report : CalcReport{};
}

CalcJudge::Walk CalcJudge::walk(bool ahead) const {
    Walk w;
    const auto need = [&](const std::vector<chess::Move>& path, int lines,
                          const chess::Board& board) -> const std::vector<CalcSearch>* {
        const auto key = board.hash();
        if (const auto it = searches_.find(key); it != searches_.end()) return &it->second;
        if (std::none_of(w.missing.begin(), w.missing.end(), [&](const Query& q) { return q.key == key; }))
            w.missing.push_back(Query{path, lines, key});
        return nullptr;
    };
    CalcReport r;
    r.mode  = answer_.mode;
    r.hints = answer_.hints;
    // The exercise's position: its best moves.
    const auto* root = need({}, CALC_ROOT_LINES, start_);
    if (!root && !ahead) return w;
    if (root && !root->empty()) {
        r.best       = root->front().pv.empty() ? std::string() : root->front().pv.front();
        r.best_score = root->front().score;
        for (const auto& line : *root) {
            if (line.pv.empty()) continue;
            r.scores.emplace(line.pv.front(), line.score);
            if (keepsResult(r.best_score, line.score) &&
                std::find(r.good.begin(), r.good.end(), line.pv.front()) == r.good.end())
                r.good.push_back(line.pv.front());
        }
    }
    // The candidates: the blind line's first move is its one.
    std::vector<chess::Move> candidates = answer_.candidates;
    std::vector<std::vector<chess::Move>> lines;
    if (answer_.mode == CalcMode::Blind) {
        candidates.clear();
        if (!answer_.lines.empty() && !answer_.lines.front().empty()) {
            candidates.push_back(answer_.lines.front().front());
            lines.emplace_back(answer_.lines.front().begin() + 1, answer_.lines.front().end());
        }
    } else if (answer_.mode == CalcMode::Lines) {
        lines = answer_.lines;
        lines.resize(candidates.size());
    }
    for (const auto c : candidates) {
        if (!legal(start_, c)) continue;
        CalcCandidateVerdict v;
        v.move     = c;
        auto after = start_;
        after.makeMove<true>(c);
        const auto uci = uciOf(c);
        bool known     = false;
        if (const auto end = endScore(after)) {
            v.score = parentScore(*end);
            known   = true;
        } else if (root) {
            for (const auto& line : *root)
                if (!line.pv.empty() && line.pv.front() == uci) {
                    v.score = line.score;
                    known   = true;
                    break;
                }
        }
        if (!known) {
            const auto* s = need({c}, 1, after);
            if (!s) {
                if (!ahead) return w;
                continue;
            }
            v.score = parentScore(s->front().score);
        }
        if (!root) continue;
        v.good        = keepsResult(r.best_score, v.score);
        v.best        = uci == r.best;
        r.scores[uci] = v.score;
        if (v.good && std::find(r.good.begin(), r.good.end(), uci) == r.good.end()) r.good.push_back(uci);
        r.candidates.push_back(v);
    }
    // The lines, each followed as far as it is right.
    const auto user = start_.sideToMove();
    for (std::size_t i = 0; i < lines.size() && i < candidates.size(); ++i) {
        CalcLineVerdict v;
        v.candidate = candidates[i];
        v.moves     = lines[i];
        v.said      = i < answer_.verdicts.size() ? answer_.verdicts[i] : CalcVerdict::None;
        if (!legal(start_, v.candidate)) continue;
        auto board = start_;
        board.makeMove<true>(v.candidate);
        std::vector<chess::Move> path{v.candidate};
        if (over(board)) {
            v.no_line = true;
            r.lines.push_back(v);
            continue;
        }
        v.max        = CALC_LINE_POINTS;
        bool unknown = false;  // a search the walk ahead went past
        for (std::size_t k = 0; k < v.moves.size(); ++k) {
            const auto m = v.moves[k];
            if (!legal(board, m)) break;
            const bool user_moves = board.sideToMove() == user;
            const auto* s         = need(path, 1, board);
            bool good             = true;
            if (!s) {
                if (!ahead) return w;
                unknown = true;
            } else {
                const auto& best = s->front();
                if (best.pv.empty() || best.pv.front() != uciOf(m)) {
                    auto next = board;
                    next.makeMove<true>(m);
                    std::optional<Score> score;
                    if (const auto end = endScore(next)) {
                        score = parentScore(*end);
                    } else {
                        auto longer = path;
                        longer.push_back(m);
                        if (const auto* t = need(longer, 1, next))
                            score = parentScore(t->front().score);
                        else if (!ahead)
                            return w;
                        else
                            unknown = true;
                    }
                    if (score) good = user_moves ? keepsResult(best.score, *score) : keepsDefence(best.score, *score);
                }
                if (!good) {
                    v.stop        = k;
                    v.stop_user   = user_moves;
                    v.engine_line = best.pv;
                    v.at          = userScore(best.score, user_moves);
                    break;
                }
            }
            board.makeMove<true>(m);
            path.push_back(m);
            ++v.correct;
        }
        if (!v.stop) {
            v.complete = true;
            if (const auto end = endScore(board)) {
                v.ends = true;
                v.at   = userScore(*end, board.sideToMove() == user);
            } else if (const auto* s = need(path, 1, board)) {
                v.at          = userScore(s->front().score, board.sideToMove() == user);
                v.engine_line = s->front().pv;
            } else if (!ahead) {
                return w;
            } else {
                unknown = true;
            }
        }
        if (unknown) continue;
        v.engine        = engineVerdict(v.at);
        v.verdict_right = v.said != CalcVerdict::None && verdictHolds(v.said, v.at);
        if (v.verdict_right)
            v.points = v.complete && v.ends && !v.moves.empty()
                           ? CALC_LINE_POINTS
                           : std::min<int>(CALC_LINE_POINTS, static_cast<int>(v.correct));
        r.lines.push_back(v);
    }
    if (!w.missing.empty() || ahead) return w;
    // The points.
    if (answer_.mode == CalcMode::Blind) {
        r.candidate_max = 2;
    } else {
        r.candidate_max = static_cast<int>(std::min(r.good.size(), CALC_CANDIDATES)) + 1;
    }
    r.candidate_points = r.found() + (r.bestFound() ? 1 : 0);
    for (const auto& l : r.lines) {
        r.line_points += l.points;
        r.line_max += l.max;
    }
    r.max    = r.candidate_max + r.line_max;
    r.points = std::max(0, r.candidate_points + r.line_points - r.hints);
    w.report = std::move(r);
    return w;
}

// ---------------------------------------------------------------------------
// What the verdict says

std::string calcPointsText(int points, int max) {
    return trn("{} point of {}", "{} points of {}", static_cast<uint64_t>(std::max(0, points)), points, max);
}

std::string calcPartsText(const CalcReport& r) {
    std::string out = r.mode == CalcMode::Blind ? trf("first move {} of {}", r.candidate_points, r.candidate_max)
                                                : trf("candidates {} of {}", r.candidate_points, r.candidate_max);
    if (r.mode != CalcMode::Candidates) out += " · " + trf("lines {} of {}", r.line_points, r.line_max);
    if (r.hints > 0)
        out += " · " + trn("{} hint −{}", "{} hints −{}", static_cast<uint64_t>(r.hints), r.hints, r.hints);
    return out;
}

namespace {

std::string movesWithScores(const chess::Board& start, const std::vector<std::string>& uci,
                            const std::map<std::string, Score>& scores) {
    std::string out;
    for (const auto& u : uci) {
        const auto m = moveOf(start, u);
        if (m == chess::Move::NO_MOVE) continue;
        out += (out.empty() ? "" : ", ") + numberedText(start, sanOf(start, m));
        if (const auto it = scores.find(u); it != scores.end()) out += " (" + calcScoreText(it->second) + ")";
    }
    return out;
}

}  // namespace

std::string calcCandidatesText(const chess::Board& start, const CalcReport& r) {
    auto scores = r.scores;
    if (!r.best.empty() && !scores.contains(r.best)) scores[r.best] = r.best_score;
    const auto best = movesWithScores(start, {r.best}, scores);
    std::vector<std::string> found, missing, wrong;
    for (const auto& c : r.candidates) (c.good ? found : wrong).push_back(uciOf(c.move));
    for (const auto& g : r.good)
        if (std::find(found.begin(), found.end(), g) == found.end()) missing.push_back(g);
    std::string out;
    if (r.mode == CalcMode::Blind) {
        if (r.candidates.empty()) return TR("Your line has no first move.");
        const auto first = movesWithScores(start, {uciOf(r.candidates.front().move)}, scores);
        if (r.bestFound())
            out = trf("Your first move, {}, is the best.", first);
        else if (r.found() > 0)
            out = trf("Your first move, {}, is good; the best is {}.", first, best);
        else
            out = trf("Your first move, {}, is not good: the best is {}.", first, best);
        return out;
    }
    if (found.empty()) {
        out = r.candidates.empty() ? trf("No candidate: the best is {}.", best)
                                   : trf("None of your candidates is good: the best is {}.", best);
    } else if (missing.empty()) {
        out = found.size() == 1
                  ? trf("You found the only good move, {}.", movesWithScores(start, found, scores))
                  : trf("You found the {} good moves: {}.", found.size(), movesWithScores(start, found, scores));
    } else {
        out = trf("You found {} of the {} good moves: {}.", found.size(), r.good.size(),
                  movesWithScores(start, found, scores));
        if (!r.bestFound()) out += " " + trf("The best is {}.", best);
    }
    // The good moves not found, the best said already.
    std::vector<std::string> others = missing;
    others.erase(std::remove(others.begin(), others.end(), r.best), others.end());
    if (!others.empty()) out += " " + trf("The other good moves: {}.", movesWithScores(start, others, scores));
    if (!wrong.empty()) {
        std::string list;
        const auto opponent = sideName(~start.sideToMove());
        for (const auto& u : wrong) {
            const auto m = moveOf(start, u);
            if (m == chess::Move::NO_MOVE) continue;
            const auto it = scores.find(u);
            list += (list.empty() ? "" : "; ") + numberedText(start, sanOf(start, m));
            if (it == scores.end()) continue;
            if (mated(it->second))
                list += ", " + trf("and {} mates", opponent);
            else
                list += " " + calcScoreText(it->second);
        }
        out += " " + (found.empty() ? trf("Your candidates: {}.", list) : trf("The others are not good: {}.", list));
    }
    if (r.good.size() == 1) out += " " + std::string(TR("The engine sees no other move within 0.3 pawn of the best."));
    return out;
}

std::vector<chess::Move> calcLineEnd(const CalcLineVerdict& line, CalcMode) {
    std::vector<chess::Move> out{line.candidate};
    const std::size_t n = line.stop ? *line.stop : line.moves.size();
    out.insert(out.end(), line.moves.begin(), line.moves.begin() + static_cast<std::ptrdiff_t>(n));
    return out;
}

std::string calcLineTitle(const chess::Board& start, const CalcLineVerdict& line, CalcMode) {
    std::vector<chess::Move> all{line.candidate};
    all.insert(all.end(), line.moves.begin(), line.moves.end());
    const auto candidate = calcLineText(start, std::vector<chess::Move>{line.candidate});
    const auto points    = trn("{} point", "{} points", static_cast<uint64_t>(line.points), line.points);
    if (line.no_line) return trf("{} · the game ends there: nothing to calculate", candidate);
    if (line.stop) {
        auto board = start;
        for (std::size_t i = 0; i < all.size() && i <= *line.stop; ++i) board.makeMove<true>(all[i]);
        const auto stop = numberedText(board, sanOf(board, line.moves[*line.stop]));
        return trf("{} · your line stops at {} · {}", candidate, stop, points);
    }
    if (line.moves.empty()) return trf("{} · no line typed · {}", candidate, points);
    const auto text = calcLineText(start, all);
    if (line.verdict_right) return trf("{} · right to the end · {}", text, points);
    if (line.said == CalcVerdict::None) return trf("{} · right, but no verdict · {}", text, points);
    return trf("{} · right, but not your verdict · {}", text, points);
}

std::string calcLineExplanation(const chess::Board& start, const CalcLineVerdict& line, CalcMode mode) {
    if (line.no_line) return {};
    const auto user = start.sideToMove();
    const auto end  = calcLineEnd(line, mode);
    auto board      = start;
    for (const auto& m : end) board.makeMove<true>(m);
    std::string out;
    const auto score_for = [&](const Score& s) {
        if (s.isMate()) {
            const auto n = static_cast<uint64_t>(std::max<int64_t>(1, std::abs(s.value)));
            return s.value > 0 ? trn("{} mates in {}", "{} mates in {}", n, sideName(user), n)
                               : trn("{} mates in {}", "{} mates in {}", n, sideName(~user), n);
        }
        return trf("{} for {}", calcScoreText(s), sideName(user));
    };
    if (line.stop) {
        const auto played = line.moves[*line.stop];
        const auto mover  = sideName(board.sideToMove());
        const auto better = moveOf(board, line.engine_line.empty() ? std::string() : line.engine_line.front());
        const auto text   = calcLineText(board, shortLine(board, line.engine_line));
        if (better == chess::Move::NO_MOVE || text.empty()) {
            out = trf("{} is not the best here.", numberedText(board, sanOf(board, played)));
        } else if (board.isCapture(played) && !board.isCapture(better)) {
            out = trf("{} does not take: {}.", mover, text);
        } else if (line.stop_user) {
            out = trf("Better: {}.", text);
        } else {
            out = trf("{} has better: {}.", mover, text);
        }
        if (!line.stop_user && better != chess::Move::NO_MOVE) {
            auto after = board;
            after.makeMove<true>(better);
            const bool check = after.inCheck();
            if (board.isCapture(played) && check)
                out += " " + std::string(TR("You expected the capture; the best defence is a check."));
            else if (check)
                out += " " + std::string(TR("The best defence is a check."));
        }
        out += " " + trf("There: {}.", score_for(line.at));
    } else if (line.ends) {
        const auto [reason, result] = board.isGameOver();
        out = reason == chess::GameResultReason::CHECKMATE ? std::string(TR("Checkmate."))
                                                           : std::string(TR("The game is drawn there."));
    } else if (!line.engine_line.empty()) {
        out = trf("{}, {}.", calcLineText(board, shortLine(board, line.engine_line)), score_for(line.at));
    } else {
        out = trf("{}.", score_for(line.at));
    }
    if (!line.verdict_right && line.said != CalcVerdict::None)
        out += " " + trf("You thought: {}.", calcVerdictName(line.said, user));
    else if (line.said == CalcVerdict::None && !line.moves.empty())
        out += " " + std::string(TR("A line's points need its verdict."));
    // The idea of a line right to its end, from the commentary's facts: "A pin." (a mate's says nothing more than the
    // checkmate said).
    if (line.complete && line.verdict_right && !line.moves.empty()) {
        std::vector<std::string> uci{uciOf(line.candidate)};
        for (const auto& m : line.moves) uci.push_back(uciOf(m));
        if (const auto idea = lineIdeaText(start, line.candidate, uci);
            !idea.empty() && !(line.ends && idea == fmt::format("{}.", TR("A mate"))))
            out += " " + idea;
    }
    return out;
}

// ---------------------------------------------------------------------------
// The profile

CalcResult calcResultOf(const CalcExercise& e, const CalcReport& r, int64_t at, int64_t ms, bool review) {
    CalcResult out;
    out.at               = at;
    out.id               = e.id;
    out.source           = e.source;
    out.mode             = r.mode;
    out.fen              = e.fen;
    out.last             = e.last;
    out.points           = r.points;
    out.max              = r.max;
    out.candidate_points = r.candidate_points;
    out.candidate_max    = r.candidate_max;
    out.line_points      = r.line_points;
    out.line_max         = r.line_max;
    out.hints            = r.hints;
    out.found            = r.found();
    out.best             = r.bestFound();
    out.lines =
        static_cast<int>(std::count_if(r.lines.begin(), r.lines.end(), [](const auto& l) { return !l.moves.empty(); }));
    out.solved = !r.missed();
    out.review = review;
    out.ms     = ms;
    out.rating = e.rating;
    out.themes = e.themes;
    return out;
}

nlohmann::json calcResultJson(const CalcResult& r) {
    nlohmann::json j = {{"at", r.at},
                        {"id", r.id},
                        {"source", calcSourceKey(r.source)},
                        {"mode", calcModeKey(r.mode)},
                        {"fen", r.fen},
                        {"points", r.points},
                        {"max", r.max},
                        {"candidates", {r.candidate_points, r.candidate_max}},
                        {"lines", {r.line_points, r.line_max}},
                        {"found", r.found},
                        {"best", r.best},
                        {"typed", r.lines},
                        {"solved", r.solved},
                        {"ms", r.ms}};
    if (!r.last.empty()) j["last"] = r.last;
    if (r.hints > 0) j["hints"] = r.hints;
    if (r.review) j["review"] = true;
    if (r.rating > 0) j["rating"] = r.rating;
    if (!r.themes.empty()) j["themes"] = r.themes;
    return j;
}

std::optional<CalcResult> calcResultRead(const nlohmann::json& j) {
    try {
        CalcResult r;
        r.at     = j.at("at").get<int64_t>();
        r.id     = j.at("id").get<std::string>();
        r.source = calcSourceOf(j.value("source", "position")).value_or(CalcSource::Position);
        r.mode   = calcModeOf(j.value("mode", "lines")).value_or(CalcMode::Lines);
        r.fen    = j.value("fen", std::string());
        r.last   = j.value("last", std::string());
        r.points = j.value("points", 0);
        r.max    = j.value("max", 0);
        if (const auto c = j.value("candidates", std::vector<int>{}); c.size() == 2) {
            r.candidate_points = c[0];
            r.candidate_max    = c[1];
        }
        if (const auto l = j.value("lines", std::vector<int>{}); l.size() == 2) {
            r.line_points = l[0];
            r.line_max    = l[1];
        }
        r.hints  = j.value("hints", 0);
        r.found  = j.value("found", 0);
        r.best   = j.value("best", false);
        r.lines  = j.value("typed", 0);
        r.solved = j.value("solved", false);
        r.review = j.value("review", false);
        r.ms     = j.value("ms", int64_t{0});
        r.rating = j.value("rating", 0);
        r.themes = j.value("themes", std::vector<std::string>{});
        return r;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void appendCalcResult(const fs::path& folder, const CalcResult& result) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    (void)appendJsonLine(folder / "results.jsonl", calcResultJson(result));
}

std::vector<CalcResult> readCalcResults(const fs::path& folder) {
    std::vector<CalcResult> out;
    (void)forEachJsonLine(folder / "results.jsonl", [&](const nlohmann::json& j) {
        if (auto r = calcResultRead(j)) out.push_back(std::move(*r));
    });
    return out;
}

CalcTotals calcTotals(const std::vector<CalcResult>& results) {
    CalcTotals t;
    for (const auto& r : results) {
        ++t.tried;
        if (r.solved) ++t.solved;
        t.points += r.points;
    }
    return t;
}

CalcCard missedCalcCard(const CalcExercise& exercise, int64_t now, int64_t day_end,
                        const study::fsrs::Scheduler& scheduler) {
    CalcCard out;
    out.exercise = exercise;
    out.since    = now;
    out.card     = scheduler.review(study::fsrs::Card{}, study::fsrs::Rating::Again, now);
    out.card.due = std::max(out.card.due, day_end + 1);  // the next training day, not again at once
    return out;
}

study::fsrs::Rating calcRating(const CalcReport& r) {
    if (r.missed()) return study::fsrs::Rating::Again;
    if (r.hints > 0 || r.points * 4 < r.max * 3) return study::fsrs::Rating::Hard;
    return study::fsrs::Rating::Good;
}

std::map<std::string, CalcCard> readCalcCards(const fs::path& folder) {
    std::map<std::string, CalcCard> out;
    std::ifstream in(folder / "cards.json", std::ios::binary);
    if (!in) return out;
    const auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return out;
    for (const auto& c : j.value("cards", nlohmann::json::array())) {
        try {
            const auto e = calcExerciseOf(c.at("exercise"));
            if (!e) continue;
            CalcCard card;
            card.exercise = *e;
            card.card     = c.at("card").get<study::fsrs::Card>();
            card.since    = c.value("since", int64_t{0});
            out[e->id]    = std::move(card);
        } catch (const std::exception&) {
            // A card of another shape is left out; the next save writes the others.
        }
    }
    return out;
}

bool writeCalcCards(const fs::path& folder, const std::map<std::string, CalcCard>& cards) {
    auto list = nlohmann::json::array();
    for (const auto& [id, c] : cards)
        list.push_back({{"exercise", calcExerciseJson(c.exercise)}, {"card", c.card}, {"since", c.since}});
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / "cards.json", {{"version", 1}, {"cards", std::move(list)}});
}

std::vector<const CalcCard*> calcCardsDue(const std::map<std::string, CalcCard>& cards, int64_t limit) {
    std::vector<const CalcCard*> out;
    for (const auto& [id, c] : cards)
        if (c.card.due <= limit) out.push_back(&c);
    std::stable_sort(out.begin(), out.end(), [](const auto* a, const auto* b) { return a->card.due < b->card.due; });
    return out;
}

CalcChoice readCalcChoice(const fs::path& folder) {
    CalcChoice out;
    std::ifstream in(folder / "choice.json", std::ios::binary);
    if (!in) return out;
    const auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return out;
    try {
        out.from       = calcSourceOf(j.value("from", "puzzles")).value_or(CalcSource::Puzzles);
        out.collection = j.value("collection", std::string());
        out.mode       = calcModeOf(j.value("mode", "lines")).value_or(CalcMode::Lines);
    } catch (const std::exception&) {
        return CalcChoice{};
    }
    if (out.from == CalcSource::Position) out.from = CalcSource::Puzzles;
    return out;
}

bool writeCalcChoice(const fs::path& folder, const CalcChoice& c) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / "choice.json",
                     {{"from", calcSourceKey(c.from)}, {"collection", c.collection}, {"mode", calcModeKey(c.mode)}});
}

// ---------------------------------------------------------------------------
// The sources

int puzzleSolverMoves(const study::Puzzle& puzzle) { return static_cast<int>(puzzle.moves.size() / 2); }

bool calcPuzzle(const study::Puzzle& puzzle) {
    if (puzzleSolverMoves(puzzle) < CALC_SOLVER_MOVES) return false;
    chess::Board board;
    if (!board.setFen(puzzle.fen)) return false;
    for (const auto& u : puzzle.moves) {
        const auto m = moveOf(board, u);
        if (m == chess::Move::NO_MOVE) return false;
        board.makeMove<true>(m);
    }
    return true;
}

std::optional<study::Puzzle> pickCalcPuzzle(const study::PuzzleStore& store, int rating,
                                            const std::set<std::string>& seen, uint64_t seed) {
    const auto skip = [&](const std::string& id) { return seen.contains(id); };
    std::vector<int> lists;
    for (const auto* theme : {"long", "veryLong"})
        if (const auto l = store.themeList(theme)) lists.push_back(*l);
    lists.push_back(-1);  // a store without those themes: any puzzle long enough
    for (std::size_t k = 0; k < lists.size(); ++k) {
        const std::size_t n = lists[k] < 0 ? 200 : 16;
        for (const auto number : store.pick(lists[k], rating, n, skip, seed + k)) {
            auto p = store.puzzle(number);
            if (calcPuzzle(p)) return p;
        }
    }
    return std::nullopt;
}

std::optional<CalcExercise> puzzleExercise(const study::Puzzle& p) {
    if (p.moves.empty()) return std::nullopt;
    CalcExercise e;
    e.id     = "lichess:" + p.id;
    e.source = CalcSource::Puzzles;
    e.fen    = p.fen;
    e.last   = p.moves.front();
    e.solution.assign(p.moves.begin() + 1, p.moves.end());
    e.rating = p.rating;
    e.themes = p.themes;
    e.title  = trf("Lichess {} (CC0) · {}", p.id, p.rating);
    chess::Board b;
    if (!b.setFen(e.fen) || !e.lastMove()) return std::nullopt;
    return e;
}

}  // namespace fcg
