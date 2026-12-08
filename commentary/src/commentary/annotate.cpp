#include "annotate.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <set>

#include <fmt/include/fmt/format.h>
#include <chess.hpp>
#include <study/comment_langs.hpp>
#include <study/striking.hpp>

#include "eval.hpp"
#include "line.hpp"
#include "material.hpp"
#include "position.hpp"
#include "threat.hpp"

namespace fcg::commentary {

namespace {

bool isMoveAssessment(uint8_t n) noexcept { return n >= 1 && n <= 9; }
bool isPositionAssessment(uint8_t n) noexcept { return n >= 10 && n <= 19; }

// Adds `n` unless it, or a NAG `excludes` takes, is there already.
void addIfMissing(std::vector<uint8_t>& nags, uint8_t n, bool (*excludes)(uint8_t) noexcept = nullptr) {
    for (const auto x : nags)
        if (x == n || (excludes && excludes(x))) return;
    toggleNag(nags, n);
}

// White's score as the mover's, the way a game holds it: centipawns, or a mate in moves (positive: the mover mates).
fastchess::Score forMover(const Score& white, chess::Color mover) {
    const int64_t v = mover == chess::Color::WHITE ? white.value : -int64_t{white.value};
    return {white.kind == Score::Kind::Mate ? fastchess::ScoreType::MATE : fastchess::ScoreType::CP, v};
}

// The engine's best line from the position before the move `index` of the main line, as a variation: none when it
// is the move played, when the game has that line already, or when the engine has none.
std::optional<int> betterLine(GameTree& game, const MainLine& line, std::size_t index, const Analyses& analyses,
                              std::size_t plies, bool line_eval, const EngineLine* which = nullptr,
                              const std::string& before = {}) {
    if (index >= line.moves().size() || index >= analyses.size() || !analyses[index]) return std::nullopt;
    const auto* best = which ? which : analyses[index]->best();
    if (!best || best->moves.empty() || plies == 0 || best->moves[0] == line.moves()[index]) return std::nullopt;
    const auto first = uci(best->moves[0]);
    for (const auto& v : game.variations)
        if (v.parent == -1 && v.from == static_cast<int>(index) && !v.moves.empty() &&
            chess::uci::moveToUci(v.moves[0].move) == first)
            return std::nullopt;
    chess::Board board(line.positions()[index].fen());
    Variation variation;
    variation.parent = -1;
    variation.from   = static_cast<int>(index);
    for (std::size_t i = 0; i < std::min(plies, best->moves.size()); ++i) {
        const auto move = chess::uci::uciToMove(board, uci(best->moves[i]));
        if (move == chess::Move::NO_MOVE) break;
        ReplayMove played;
        played.san   = chess::uci::moveToSan(board, move);
        played.move  = move;
        played.mover = board.sideToMove();
        board.makeMove(move);
        variation.moves.push_back(std::move(played));
    }
    if (variation.moves.empty()) return std::nullopt;
    if (before.empty())
        addIfMissing(variation.moves.front().notes.nags, NAG_BETTER_IS);
    else  // a new line's comment: plain, as no language is marked there (#190)
        variation.moves.front().notes.before = before;
    addIfMissing(variation.moves.back().notes.nags, positionNag(best->whiteExpected()), isPositionAssessment);
    // How it leaves the game, as a figure too (#205).
    if (line_eval) {
        auto& last          = variation.moves.back();
        last.score          = forMover(best->score, last.mover);
        last.depth          = static_cast<int>(best->depth);
        last.notes.eval_tag = true;
    }
    game.variations.push_back(std::move(variation));
    return static_cast<int>(game.variations.size() - 1);
}

// A move as the words write it, numbered: "9.Bxh7+", "9…Kxh7".
std::string numbered(const Position& before, const Move& m, const AnnotateWords& words) {
    const auto text =
        fmt::format("{}{}{}", before.fullmoves(), before.turn() == Color::White ? "." : "…", before.sanPlus(m));
    return words.san ? words.san(text) : text;
}

std::string said(const std::string& pattern, const std::string& value) {
    try {
        return fmt::format(fmt::runtime(pattern), value);
    } catch (...) {
        return pattern;
    }
}

// Adds `text` to a move's comment, after what is there, unless it says it already. A plain comment stays plain
// (#190): the words join its untagged text, unless the comment has languages marked already, when they go to their
// own language `lang`.
void addWords(MoveNotes& notes, const std::string& text, const std::string& lang = {}) {
    if (text.empty() || notes.after.find(text) != std::string::npos) return;
    if (!lang.empty() && !notes.after_langs.empty()) {
        for (const auto& l : notes.after_langs)
            if (l.lang == lang && l.text.find(text) != std::string::npos) return;
        study::addLangText(notes.after_langs, lang, text);
        return;
    }
    notes.after += (notes.after.empty() ? "" : " ") + text;
}

// The threat a move makes that its side did not have before it: a mate, or a piece (not a pawn) to win. The move
// that would carry it out, and whether it mates.
std::optional<std::pair<Move, bool>> newThreat(const Position& before, const Move& played) {
    const auto side  = before.turn();
    const auto first = [](const std::vector<Fact>& facts) -> std::optional<std::pair<Move, bool>> {
        for (const auto& f : facts) {
            if (const auto* m = std::get_if<fact::ThreatensMate>(&f)) return std::pair{m->mv, true};
            if (const auto* c = std::get_if<fact::ThreatensCapture>(&f); c && c->target.role != Role::Pawn)
                return std::pair{c->mv, false};
        }
        return std::nullopt;
    };
    auto after = before;
    after.playUnchecked(played);
    if (after.isCheck()) return std::nullopt;  // a check's threat is the check
    auto now = first(threats(after, side));
    if (!now) return std::nullopt;
    if (const auto was = first(threats(before, side)); was && uci(was->first) == uci(now->first)) return std::nullopt;
    return now;
}

// The tempting moves of a position, the most tempting first: the first pass's choice, then the checks, then the
// captures, the most valuable taken first; neither the move played nor the best one.
std::vector<Move> temptingMoves(const Position& pos, const PositionAnalysis& analysis, const Move& played) {
    const auto* best = analysis.best();
    const auto skip  = [&](const Move& m) {
        return uci(m) == uci(played) || (best && !best->moves.empty() && uci(m) == uci(best->moves.front()));
    };
    std::vector<Move> out;
    if (analysis.early && !skip(*analysis.early)) out.push_back(*analysis.early);
    std::vector<Move> checks, captures;
    for (const auto& m : pos.legalMoves()) {
        if (skip(m) || (analysis.early && uci(m) == uci(*analysis.early))) continue;
        auto after = pos;
        after.playUnchecked(m);
        if (after.isCheck())
            checks.push_back(m);
        else if (m.isCapture())
            captures.push_back(m);
    }
    std::stable_sort(captures.begin(), captures.end(),
                     [](const Move& a, const Move& b) { return value(*a.capture()) > value(*b.capture()); });
    out.insert(out.end(), checks.begin(), checks.end());
    out.insert(out.end(), captures.begin(), captures.end());
    return out;
}

// What one fact is, for the highlights: its kind, and a key so that each is said once.
std::optional<std::pair<Highlight, std::string>> highlightOf(const Fact& f) {
    const auto at = [](const Placed& p) { return std::to_string(static_cast<int>(p.square)); };
    if (const auto* h = std::get_if<fact::Hanging>(&f)) return std::pair{Highlight::Hanging, at(h->piece)};
    if (const auto* t = std::get_if<fact::Trapped>(&f)) return std::pair{Highlight::Trapped, "t" + at(t->piece)};
    if (const auto* p = std::get_if<fact::Pin>(&f)) return std::pair{Highlight::Trapped, "p" + at(p->pinned)};
    if (const auto* p = std::get_if<fact::PassedPawn>(&f))
        return std::pair{Highlight::Passed, std::to_string(static_cast<int>(p->pawn.square) % 8) +
                                                (p->pawn.color == Color::White ? "w" : "b")};
    if (const auto* k = std::get_if<fact::Fork>(&f)) return std::pair{Highlight::DoubleAttack, at(k->attacker)};
    if (std::holds_alternative<fact::DoubleCheck>(f)) return std::pair{Highlight::DoubleAttack, std::string("+")};
    if (const auto* o = std::get_if<fact::Outpost>(&f)) return std::pair{Highlight::Strong, "o" + at(o->knight)};
    if (const auto* r = std::get_if<fact::RookOnSeventh>(&f)) return std::pair{Highlight::Strong, "r" + at(r->rook)};
    return std::nullopt;
}

}  // namespace

void toggleNag(std::vector<uint8_t>& nags, uint8_t nag) {
    if (const auto it = std::find(nags.begin(), nags.end(), nag); it != nags.end()) {
        nags.erase(it);
        return;
    }
    if (isMoveAssessment(nag)) std::erase_if(nags, isMoveAssessment);
    if (isPositionAssessment(nag)) std::erase_if(nags, isPositionAssessment);
    nags.push_back(nag);
    std::stable_sort(nags.begin(), nags.end(), [](uint8_t a, uint8_t b) {
        const auto rank = [](uint8_t n) { return isMoveAssessment(n) ? 0 : isPositionAssessment(n) ? 1 : 2; };
        return rank(a) != rank(b) ? rank(a) < rank(b) : a < b;
    });
}

AnnotateOptions plainAnnotation() {
    AnnotateOptions o;
    o.line_eval    = false;
    o.alternatives = false;
    o.marks        = false;
    o.refutations  = false;
    o.threats      = false;
    o.praise       = false;
    o.highlights.fill(false);
    return o;
}

std::vector<int> annotate(GameTree& game, const MainLine& line, const GameReport& report, const Analyses& analyses,
                          const AnnotateOptions& options) {
    std::vector<int> added;
    auto& moves          = game.main.moves;
    const auto& words    = options.words;
    const std::size_t to = options.up_to == 0 ? moves.size() : std::min(options.up_to, moves.size());
    std::array<std::set<std::string>, HIGHLIGHTS> said_once;  // each highlight once
    bool sharp_before = false;                                // the stretch of sharp positions said at its start
    std::map<std::size_t, const MoveReport*> by_ply;
    for (const auto& m : report.moves) by_ply[m.ply] = &m;
    // The game's sacrifices and combinations by the material (#170): the plies they start at.
    std::set<std::size_t> sacrificed;
    if (options.marks && !line.positions().empty()) {
        std::vector<chess::Move> played_moves;
        for (const auto& mv : moves) played_moves.push_back(mv.move);
        for (const auto& s : study::strikingCandidates(chess::Board(line.positions().front().fen()), played_moves))
            sacrificed.insert(s.ply);
    }

    for (const auto& m : report.moves) {
        if (m.ply == 0 || m.ply > to || m.ply > line.moves().size()) continue;
        const std::size_t index = m.ply - 1;
        auto& move              = moves[index];
        const auto& before      = line.positions()[index];
        const auto& played      = line.moves()[index];
        const auto* here        = index < analyses.size() && analyses[index] ? &*analyses[index] : nullptr;
        // The evaluation after the move, unless the game has another one of its own: a tournament engine's, in either
        // style of its comments (its ChessBase style's [%eval] kept with them, #87).
        const auto* after = m.ply < analyses.size() && analyses[m.ply] ? analyses[m.ply]->best() : nullptr;
        if (options.evals && after && (!move.score || (move.notes.eval_tag && move.engine_comment.empty()))) {
            move.score          = forMover(after->score, move.mover);
            move.depth          = static_cast<int>(after->depth);
            move.notes.eval_tag = true;
        }
        if (m.novelty) addIfMissing(move.notes.nags, NAG_NOVELTY);

        // The good moves' marks (#204), held to the analysis's figures.
        std::optional<uint8_t> mark;
        std::string why;
        const auto facts = options.marks || std::any_of(options.highlights.begin(), options.highlights.end(),
                                                        [](bool on) { return on; })
                               ? moveFacts(before, played)
                               : std::vector<Fact>{};
        if (options.marks && !m.judgment && !m.book) {
            const bool sacrifice =
                sacrificed.contains(index) || std::any_of(facts.begin(), facts.end(), [&](const Fact& f) {
                    const auto* s = std::get_if<fact::Sacrifice>(&f);
                    return s && s->side == m.mover;
                });
            const bool only_win = m.only_move && m.win_after >= 75.0 && m.win_after - m.only_gap < 60.0;
            const bool early    = here && here->early && uci(*here->early) != uci(played);
            auto gives_check    = before;
            gives_check.playUnchecked(played);
            const auto next = by_ply.find(m.ply + 1);
            const bool punished =
                next != by_ply.end() && next->second->judgment && *next->second->judgment >= Judgment::Mistake;
            if ((sacrifice && (m.played_best || m.loss() < 2.0)) || only_win) {
                mark = 3;  // !!
                if (only_win) why += words.only_win;
                if (sacrifice) why += (why.empty() ? "" : " ") + words.sacrifice;
            } else if (m.played_best && early && m.only_gap >= 10.0) {
                mark = 1;  // !
            } else if (!m.played_best && (sacrifice || gives_check.isCheck()) && punished) {
                mark = 5;  // !?
                why  = words.try_works;
            }
            if (mark && *mark != 5 && early)
                why += (why.empty() ? "" : " ") + said(words.preferred, numbered(before, *here->early, words));
        }
        const std::optional<uint8_t> symbol = m.judgment    ? std::optional<uint8_t>(nag(*m.judgment))
                                              : mark        ? mark
                                              : m.only_move ? std::optional<uint8_t>(NAG_ONLY_MOVE)
                                                            : std::nullopt;
        if (symbol && std::none_of(move.notes.nags.begin(), move.notes.nags.end(), isMoveAssessment)) {
            toggleNag(move.notes.nags, *symbol);
            if (mark) addWords(move.notes, why, words.language);
        }
        if (m.judgment && *m.judgment >= options.variations_from)
            if (const auto v = betterLine(game, line, index, analyses, options.variation_plies, options.line_eval))
                added.push_back(*v);

        // After a good move, another one worth as much: the engine's second line within 3 points of the first.
        if (options.alternatives && !m.judgment && m.played_best && here && here->second() &&
            !here->second()->moves.empty()) {
            const auto* best   = here->best();
            const auto* second = here->second();
            const double gap   = forSide(best->whiteExpected(), m.mover) - forSide(second->whiteExpected(), m.mover);
            if (gap <= 3.0)
                if (const auto v = betterLine(game, line, index, analyses, options.variation_plies, options.line_eval,
                                              second, words.alternative))
                    added.push_back(*v);
        }

        // At a key moment, the tempting move rightly avoided, with the reply that refutes it (#204).
        if (options.refutations && options.oracle && here && !m.judgment && !m.book && (m.key || m.only_move || mark)) {
            int searched = 0;
            for (const auto& tempting : temptingMoves(before, *here, played)) {
                if (searched++ >= 3) break;
                const Move only[] = {tempting};
                const auto answer = options.oracle->search(before, only);
                if (!answer || answer->moves.empty() || uci(answer->moves.front()) != uci(tempting)) continue;
                const double lost = m.win_before - expected(cappedCp(answer->score));
                if (lost < 10.0) continue;
                EngineLine refuted;
                refuted.moves    = answer->moves;
                const bool white = m.mover == Color::White;
                refuted.score    = {answer->score.kind, white ? answer->score.value : -answer->score.value};
                refuted.depth    = answer->depth;
                // The move and the reply that refutes it, four plies at most: the point, not the game.
                if (const auto v =
                        betterLine(game, line, index, analyses, std::clamp<std::size_t>(options.variation_plies, 2, 4),
                                   options.line_eval, &refuted, words.not_move)) {
                    auto& first = game.variations[static_cast<std::size_t>(*v)].moves.front();
                    std::erase_if(first.notes.nags, isMoveAssessment);
                    toggleNag(first.notes.nags, 2);  // ?
                    added.push_back(*v);
                }
                break;
            }
        }

        // The move's new threat: a mate, or a piece.
        const auto threat = (options.threats || options.highlights[static_cast<std::size_t>(Highlight::MateThreat)]) &&
                                    (!m.judgment || *m.judgment < Judgment::Mistake)
                                ? newThreat(before, played)
                                : std::nullopt;
        if (threat && options.threats) {
            auto again = before;
            again.playUnchecked(played);
            if (const auto turned = again.swappedTurn()) {
                // Its number: the side's next move.
                auto text = fmt::format("{}{}{}", before.fullmoves() + 1, m.mover == Color::White ? "." : "…",
                                        turned->sanPlus(threat->first));
                if (words.san) text = words.san(text);
                addWords(move.notes, said(words.threatening, text), words.language);
            }
        }

        // The highlights asked for, each where it first appears.
        std::vector<std::string> tags;
        const auto tag = [&](Highlight kind, const std::string& key, const std::string& word) {
            const auto k = static_cast<std::size_t>(kind);
            if (!options.highlights[k] || !said_once[k].insert(key).second) return;
            if (std::find(tags.begin(), tags.end(), word) == tags.end()) tags.push_back(word);
        };
        for (const auto& f : facts)
            if (const auto h = highlightOf(f))
                tag(h->first, h->second, words.highlights[static_cast<std::size_t>(h->first)]);
        if (threat && threat->second)
            tag(Highlight::MateThreat, uci(threat->first) + std::to_string(m.ply), words.highlights[4]);
        // Material not taken: what the move before left en prise, which this one did not take.
        if (index > 0 && options.highlights[static_cast<std::size_t>(Highlight::NotTaken)]) {
            for (const auto& f : moveFacts(line.positions()[index - 1], line.moves()[index - 1])) {
                const auto* h = std::get_if<fact::Hanging>(&f);
                if (h && h->piece.color != m.mover && h->piece.role != Role::Pawn &&
                    !(played.isCapture() && played.to() == h->piece.square))
                    tag(Highlight::NotTaken, std::to_string(static_cast<int>(h->piece.square)) + std::to_string(m.ply),
                        words.highlights[1]);
            }
        }
        // A stretch of sharp positions, at its first.
        if (index < options.sharpness.size()) {
            const auto level = options.sharpness[index];
            const bool sharp = level && (*level == Sharpness::Sharp || *level == Sharpness::VerySharp);
            if (sharp && !sharp_before)
                tag(Highlight::Sharp, std::to_string(m.ply),
                    *level == Sharpness::VerySharp ? words.very_sharp : words.highlights[3]);
            sharp_before = sharp;
        }
        if (!tags.empty()) {
            std::string text;
            for (const auto& t : tags) text += (text.empty() ? "" : " · ") + t;
            addWords(move.notes, "[" + text + "]", words.language);
        }
    }

    // A word at the head for a side that played at 90 % or more without a mistake.
    if (options.praise && report.complete) {
        std::string head;
        for (const auto side : {Color::White, Color::Black}) {
            const auto& s = report.side(side);
            if (!s.accuracy || *s.accuracy < 90.0 || s.mistakes + s.blunders > 0) continue;
            std::string text;
            try {
                text = fmt::format(fmt::runtime(words.praise), side == Color::White ? words.white : words.black,
                                   static_cast<int>(*s.accuracy + 0.5));
            } catch (...) {
                continue;
            }
            head += (head.empty() ? "" : " ") + text;
        }
        // In the words' language when the game's comment has languages marked already, else plain (#190).
        if (!head.empty() && !words.language.empty() && !game.main.pre_langs.empty()) {
            auto& langs = game.main.pre_langs;
            auto it = std::find_if(langs.begin(), langs.end(), [&](const auto& l) { return l.lang == words.language; });
            if (it == langs.end())
                langs.push_back({words.language, head});
            else if (it->text.find(head) == std::string::npos)
                it->text = head + (it->text.empty() ? "" : " " + it->text);
        } else if (!head.empty() && game.main.pre_comment.find(head) == std::string::npos) {
            game.main.pre_comment = head + (game.main.pre_comment.empty() ? "" : " " + game.main.pre_comment);
        }
    }
    return added;
}

}  // namespace fcg::commentary
