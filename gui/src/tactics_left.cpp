#include "tactics_left.hpp"

#include <algorithm>
#include <cstdlib>

#include <fmt/include/fmt/format.h>
#include <study/merge_games.hpp>
#include <study/store.hpp>

#include "board_text.hpp"
#include "exercise_hunt.hpp"
#include "game_analysis.hpp"
#include "i18n.hpp"
#include "visit_cards.hpp"

namespace fcg {

namespace {

std::optional<chess::Move> legalMove(const chess::Board& board, const std::string& uci) {
    try {
        const auto move = chess::uci::uciToMove(board, uci);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end())
            return std::nullopt;
        return move;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool mates(chess::Board board, chess::Move move) {
    board.makeMove<true>(move);
    return board.isGameOver().first == chess::GameResultReason::CHECKMATE;
}

// "11.O-O", "11…c4": numbered, in the interface's piece letters.
std::string numbered(const chess::Board& before, chess::Move move) {
    return fmt::format("{}{}{}", before.fullMoveNumber(), before.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(chess::uci::moveToSan(before, move)));
}

// A score as the side to move's in centipawns (huntCp()) as White's: "+2.31", "−4.50", "#3", "#−3".
std::string whiteEval(int cp, chess::Color stm) {
    const int white = stm == chess::Color::WHITE ? cp : -cp;
    if (std::abs(white) >= HUNT_MATE - 1000) {
        const int moves = HUNT_MATE - std::abs(white);
        return white < 0 ? fmt::format("#−{}", moves) : fmt::format("#{}", moves);
    }
    if (white == 0) return "0.00";
    return fmt::format("{}{}.{:02}", white < 0 ? "−" : "+", std::abs(white) / 100, std::abs(white) % 100);
}

std::optional<int> lineCp(const AnalysisLine& line) {
    if (!line.score || line.pv.empty()) return std::nullopt;
    return huntCp(*line.score);
}

}  // namespace

void to_json(nlohmann::json& j, const TacticLeft& t) {
    j = {{"ply", t.ply},   {"number", t.number}, {"move", t.move},   {"win", t.win},  {"kind", t.kind},
         {"best", t.best}, {"next", t.next},     {"depth", t.depth}, {"line", t.line}};
    if (t.reply_cp) j["reply_cp"] = *t.reply_cp;
    if (!t.reply_line.empty()) j["reply_line"] = t.reply_line;
}

void from_json(const nlohmann::json& j, TacticLeft& t) {
    TacticLeft out;
    out.ply    = j.value("ply", 0);
    out.number = j.value("number", 0);
    out.move   = j.value("move", std::string());
    out.win    = j.value("win", std::string());
    out.kind   = j.value("kind", TacticKind::Medium);
    out.best   = j.value("best", 0);
    out.next   = j.value("next", 0);
    out.depth  = j.value("depth", 0);
    out.line   = j.value("line", std::vector<std::string>{});
    if (const auto it = j.find("reply_cp"); it != j.end() && it->is_number_integer()) out.reply_cp = it->get<int>();
    out.reply_line = j.value("reply_line", std::vector<std::string>{});
    t              = std::move(out);
}

// ---------------------------------------------------------------------------
// When, and which

bool tacticsWindow(int number, std::span<const TacticLeft> left, bool often) {
    if (number < TACTICS_FROM_MOVE || number > TACTICS_TO_MOVE) return false;
    if (left.empty()) return true;
    if (!often) return false;
    return number - left.back().number >= TACTICS_GAP;
}

bool tacticsContested(int cp) { return std::abs(cp) <= TACTICS_CONTESTED_CP; }

std::vector<std::string> tacticCandidates(const chess::Board& board, std::span<const AnalysisLine> look) {
    struct Seen {
        std::string uci;
        int cp = 0;
    };
    std::vector<Seen> seen;
    for (const auto& l : look) {
        const auto cp = lineCp(l);
        if (!cp || !legalMove(board, l.pv.front())) continue;
        if (std::any_of(seen.begin(), seen.end(), [&](const Seen& s) { return s.uci == l.pv.front(); })) continue;
        seen.push_back({l.pv.front(), *cp});
    }
    // The best-looking first, the engine's order kept between equals.
    std::stable_sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.cp > b.cp; });
    std::vector<std::string> out;
    for (const auto& s : seen)
        if (s.cp >= seen.front().cp - TACTICS_LOOK_CP) out.push_back(s.uci);
    return out;
}

TacticKind tacticKind(const chess::Board& board, chess::Move win, bool forced_mate) {
    if (forced_mate || mates(board, win)) return TacticKind::Easy;
    // A man left undefended: nothing of the side that just moved attacks the square it is taken on.
    const bool capture = board.isCapture(win);
    if (capture && !board.isAttacked(win.to(), ~board.sideToMove())) return TacticKind::Easy;
    auto after = board;
    after.makeMove<true>(win);
    if (capture || after.inCheck() || win.typeOf() == chess::Move::PROMOTION) return TacticKind::Medium;
    return TacticKind::Hard;
}

std::optional<TacticLeft> tacticAfter(const chess::Board& before, const std::string& move,
                                      std::span<const AnalysisLine> check) {
    const auto m = legalMove(before, move);
    if (!m || check.size() < 2) return std::nullopt;
    const auto best = lineCp(check[0]), next = lineCp(check[1]);
    if (!best || !next || *best < HUNT_WINS_BEST || *next > HUNT_WINS_NEXT) return std::nullopt;
    auto after = before;
    after.makeMove<true>(*m);
    const auto win = legalMove(after, check[0].pv.front());
    if (!win || check[1].pv.front() == check[0].pv.front()) return std::nullopt;
    // Not a move any player finds: taking back on the square just taken on, or a forced escape from check.
    if (huntRecapture(after, *m, before.isCapture(*m), *win) || huntForcedEscape(after)) return std::nullopt;
    TacticLeft t;
    t.number = static_cast<int>(before.fullMoveNumber());
    t.move   = move;
    t.win    = check[0].pv.front();
    t.kind   = tacticKind(after, *win, *best >= HUNT_MATE - 1000);
    t.best   = *best;
    t.next   = *next;
    t.depth  = static_cast<int>(check[0].depth);
    // Its line, as far as it plays.
    auto board = after;
    for (const auto& u : check[0].pv) {
        if (t.line.size() >= TACTICS_PLIES) break;
        const auto mv = legalMove(board, u);
        if (!mv) break;
        t.line.push_back(u);
        board.makeMove<true>(*mv);
    }
    return t;
}

std::vector<TacticLeft> findTactics(const chess::Board& board, std::span<const AnalysisLine> look,
                                    std::optional<TacticKind> kind, const TacticCheck& check, int* checked) {
    std::vector<TacticLeft> out;
    int n = 0;
    for (const auto& candidate : tacticCandidates(board, look)) {
        const auto lines = check(candidate);
        if (!lines) break;
        ++n;
        auto t = tacticAfter(board, candidate, *lines);
        if (!t) continue;
        if (!kind) {
            out.push_back(std::move(*t));
        } else if (t->kind == *kind) {
            out.push_back(std::move(*t));
            break;
        }
    }
    if (checked) *checked = n;
    return out;
}

std::optional<TacticLeft> chooseTactic(const chess::Board& board, std::span<const TacticLeft> left, bool often,
                                       TacticKind kind, const TacticSearches& searches) {
    if (!tacticsWindow(static_cast<int>(board.fullMoveNumber()), left, often)) return std::nullopt;
    const auto eval = searches.eval();
    if (!eval || !tacticsContested(*eval)) return std::nullopt;
    const auto look = searches.look();
    if (!look) return std::nullopt;
    auto found = findTactics(board, *look, kind, searches.check);
    if (found.empty()) return std::nullopt;
    return std::move(found.front());
}

// ---------------------------------------------------------------------------
// After the game

std::vector<TacticOutcome> tacticOutcomes(const ReplayGame& game, bool chess960, std::span<const TacticLeft> left) {
    std::vector<TacticOutcome> out;
    for (const auto& t : left) {
        if (t.ply < 0 || t.ply >= static_cast<int>(game.moves.size())) continue;
        const auto at = static_cast<std::size_t>(t.ply);
        // The game's move there is the one left (a move taken back and played otherwise is another game).
        if (chess::uci::moveToUci(game.moves[at].move, chess960) != t.move) continue;
        TacticOutcome o;
        o.tactic = t;
        if (at + 1 < game.moves.size()) {
            o.reply = chess::uci::moveToUci(game.moves[at + 1].move, chess960);
            o.found = o.reply == t.win;
        }
        out.push_back(std::move(o));
    }
    return out;
}

int tacticsFound(std::span<const TacticOutcome> outcomes) {
    return static_cast<int>(
        std::count_if(outcomes.begin(), outcomes.end(), [](const TacticOutcome& o) { return o.found; }));
}

TacticGain tacticGain(const chess::Board& after, const TacticLeft& t) {
    const auto win = legalMove(after, t.win);
    if (win && mates(after, *win)) return TacticGain::Mates;
    if (t.best >= HUNT_MATE - 1000) return TacticGain::Mate;
    const auto themes = exerciseThemes(after, t.line.empty() ? std::vector<std::string>{t.win} : t.line);
    const auto has    = [&](const char* key) { return std::find(themes.begin(), themes.end(), key) != themes.end(); };
    if (has("queenWon")) return TacticGain::Queen;
    if (has("rookWon")) return TacticGain::Rook;
    if (has("pieceWon")) return TacticGain::Piece;
    if (has("materialWon")) return TacticGain::Material;
    return TacticGain::Evaluation;
}

std::string tacticKindName(TacticKind kind) {
    switch (kind) {
        case TacticKind::Easy:
            return TR("easy");
        case TacticKind::Medium:
            return TR("medium");
        case TacticKind::Hard:
            return TR("hard");
    }
    return {};
}

std::string tacticKindMeans(TacticKind kind) {
    switch (kind) {
        case TacticKind::Easy:
            return TR("the winning move takes a man left undefended, or mates");
        case TacticKind::Medium:
            return TR("a check or a capture that starts a combination");
        case TacticKind::Hard:
            return TR("a quiet move");
    }
    return {};
}

std::string tacticKindText(TacticKind kind) {
    switch (kind) {
        case TacticKind::Easy:
            return TR("easy, a man left undefended taken, or a mate");
        case TacticKind::Medium:
            return TR("medium, a check or a capture that starts a combination");
        case TacticKind::Hard:
            return TR("hard, a quiet move");
    }
    return {};
}

std::string tacticEvalText(const TacticLeft& t, chess::Color user) { return whiteEval(t.best, user); }

std::string tacticWinText(const chess::Board& after, const TacticLeft& t) {
    const auto win = legalMove(after, t.win);
    return win ? numbered(after, *win) + "!" : t.win;
}

std::string tacticMoveText(const chess::Board& before, const TacticLeft& t) {
    const auto move = legalMove(before, t.move);
    return move ? numbered(before, *move) : t.move;
}

std::string tacticGainText(TacticGain gain, const std::string& eval) {
    switch (gain) {
        case TacticGain::Mates:
            return TR("mates");
        case TacticGain::Mate:
            return trf("mates by force ({})", eval);
        case TacticGain::Queen:
            return trf("wins the queen ({})", eval);
        case TacticGain::Rook:
            return trf("wins a rook ({})", eval);
        case TacticGain::Piece:
            return trf("wins a piece ({})", eval);
        case TacticGain::Material:
            return trf("wins material ({})", eval);
        case TacticGain::Evaluation:
            return trf("wins ({})", eval);
    }
    return {};
}

std::string tacticComment(const chess::Board& after, const TacticLeft& t, chess::Color user) {
    const auto win  = tacticWinText(after, t);
    const auto move = win.empty() || win.back() != '!' ? win : win.substr(0, win.size() - 1);
    const auto eval = tacticEvalText(t, user);
    switch (tacticGain(after, t)) {
        case TacticGain::Mates:
            return trf("Left on purpose: {} mated.", move);
        case TacticGain::Mate:
            return trf("Left on purpose: {} mated by force ({}).", move, eval);
        case TacticGain::Queen:
            return trf("Left on purpose: {} won the queen ({}).", move, eval);
        case TacticGain::Rook:
            return trf("Left on purpose: {} won a rook ({}).", move, eval);
        case TacticGain::Piece:
            return trf("Left on purpose: {} won a piece ({}).", move, eval);
        case TacticGain::Material:
            return trf("Left on purpose: {} won material ({}).", move, eval);
        case TacticGain::Evaluation:
            break;
    }
    return trf("Left on purpose: {} was winning ({}).", move, eval);
}

GameTree tacticsTree(ReplayGame game, bool chess960, std::span<const TacticOutcome> outcomes) {
    const auto setTag = [&](const std::string& key, const std::string& value) {
        for (auto& [k, v] : game.headers)
            if (k == key) {
                v = value;
                return;
            }
        game.headers.emplace_back(key, value);
    };
    setTag("Chances", std::to_string(outcomes.size()));
    setTag("ChancesFound", std::to_string(tacticsFound(outcomes)));
    GameTree tree{std::move(game), {}};
    auto& main = tree.main;
    chess::Board board;
    board.set960(chess960);
    board.setFen(main.start_fen.empty() ? std::string(chess::constants::STARTPOS) : main.start_fen);
    std::vector<chess::Board> before;
    for (const auto& m : main.moves) {
        before.push_back(board);
        board.makeMove<true>(m.move);
    }
    before.push_back(board);
    for (const auto& o : outcomes) {
        const auto at = static_cast<std::size_t>(o.tactic.ply);
        if (at >= main.moves.size()) continue;
        const auto& after = before[at + 1];
        const auto user   = after.sideToMove();
        auto& notes       = main.moves[at].notes.after;
        notes += (notes.empty() ? "" : " ") + tacticComment(after, o.tactic, user);
        // A missed one: its winning line in place of the user's reply.
        if (o.found || o.reply.empty() || at + 1 >= main.moves.size()) continue;
        Variation v;
        v.parent   = -1;
        v.from     = static_cast<int>(at) + 1;
        auto board = after;
        for (const auto& u : o.tactic.line) {
            const auto mv = legalMove(board, u);
            if (!mv) break;
            ReplayMove m;
            m.move  = *mv;
            m.mover = board.sideToMove();
            m.san   = chess::uci::moveToSan(board, *mv);
            board.makeMove<true>(*mv);
            v.moves.push_back(std::move(m));
        }
        if (!v.moves.empty()) tree.variations.push_back(std::move(v));
    }
    return tree;
}

int tacticVariation(const GameTree& tree, const TacticOutcome& o) {
    for (std::size_t i = 0; i < tree.variations.size(); ++i) {
        const auto& v = tree.variations[i];
        if (v.parent == -1 && v.from == o.tactic.ply + 1 && !v.moves.empty()) return static_cast<int>(i);
    }
    return -1;
}

// ---------------------------------------------------------------------------
// The day's review

std::optional<MistakeExercise> tacticExercise(const ReplayGame& game, bool chess960, const TacticOutcome& o,
                                              const std::string& engine) {
    const auto at = static_cast<std::size_t>(o.tactic.ply);
    if (chess960 || o.found || at >= game.moves.size()) return std::nullopt;
    const auto start = game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen;
    chess::Board board(start);
    std::vector<std::string> moves;
    for (std::size_t i = 0; i <= at; ++i) {
        moves.push_back(chess::uci::moveToUci(game.moves[i].move));
        board.makeMove(game.moves[i].move);
    }
    if (!legalMove(board, o.tactic.win)) return std::nullopt;
    MistakeExercise e;
    e.key          = board.hash();
    e.start_fen    = start;
    e.moves        = std::move(moves);
    e.game_key     = reviewKey(game);
    e.white        = game.header("White");
    e.black        = game.header("Black");
    e.event        = game.header("Event");
    e.site         = game.header("Site");
    e.date         = study::gameDate(game);
    e.time_control = game.header("TimeControl");
    e.packed_date  = study::packDate(e.date);
    e.played       = o.reply;
    e.judgement    = Judgement::Blunder;  // a win of 2 pawns or more let go
    e.visit        = true;                // kept whatever the scans of the user's games find
    e.engine       = engine;
    e.nodes        = TACTICS_NODES;
    e.best         = o.tactic.win;
    for (const auto& m : o.tactic.line) e.line += (e.line.empty() ? "" : " ") + m;
    if (e.line.empty()) e.line = e.best;
    const auto score = [](int cp) {
        if (std::abs(cp) >= HUNT_MATE - 1000) {
            const int moves = HUNT_MATE - std::abs(cp);
            return fastchess::Score{fastchess::ScoreType::MATE, cp > 0 ? moves : -moves};
        }
        return fastchess::Score{fastchess::ScoreType::CP, cp};
    };
    e.score = score(o.tactic.best);
    if (o.tactic.reply_cp) {
        e.after = score(-*o.tactic.reply_cp);  // the engine's, to move after the user's reply
        for (const auto& m : o.tactic.reply_line) e.reply += (e.reply.empty() ? "" : " ") + m;
    }
    return e;
}

}  // namespace fcg
