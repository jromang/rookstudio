#include "game_compare.hpp"

#include <algorithm>
#include <map>

#include <fmt/include/fmt/format.h>

#include <chess.hpp>
#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>

#include "board_text.hpp"
#include "i18n.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

// Words joined as a sentence lists them: "a, b and c".
std::string listed(const std::vector<std::string>& parts) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i)
        out += (i == 0 ? "" : i + 1 == parts.size() ? std::string(TR(" and ")) : std::string(", ")) + parts[i];
    return out;
}

// A variation named by its first move: "11.h5".
std::string firstMoveOf(const GameTree& tree, int line, bool chess960) {
    if (line < 0 || line >= static_cast<int>(tree.variations.size())) return {};
    const auto& v = tree.variations[static_cast<std::size_t>(line)];
    return numberedPly(lineOf(tree, line), chess960, static_cast<std::size_t>(v.from) + 1);
}

std::string trimmed(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\n')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\n')) s.remove_suffix(1);
    return std::string(s);
}

// Whether `in` says `text` already (alike, or within it).
bool says(const std::string& in, const std::string& text) {
    const auto t = trimmed(text);
    return t.empty() || in.find(t) != std::string::npos;
}

// What `b`'s notes on a move have that `a`'s lack.
NotesMore notesMore(const MoveNotes& a, const MoveNotes& b) {
    NotesMore out;
    const auto texts = [&](const std::string& at, const LangTexts& al, const std::string& bt, const LangTexts& bl) {
        if (!says(at, bt)) ++out.comments;
        for (const auto& t : bl) {
            const auto it = std::find_if(al.begin(), al.end(),
                                         [&](const LangText& l) { return study::sameLanguage(l.lang, t.lang); });
            if (it == al.end() ? !trimmed(t.text).empty() : !says(it->text, t.text)) ++out.comments;
        }
    };
    texts(a.before, a.before_langs, b.before, b.before_langs);
    texts(a.after, a.after_langs, b.after, b.after_langs);
    texts(a.assistant, a.assistant_langs, b.assistant, b.assistant_langs);
    for (const auto nag : b.nags)
        if (std::find(a.nags.begin(), a.nags.end(), nag) == a.nags.end()) ++out.symbols;
    const auto marks = [&](const std::vector<BoardMark>& am, const std::vector<BoardMark>& bm) {
        for (const auto& m : bm)
            if (std::none_of(am.begin(), am.end(),
                             [&](const BoardMark& x) { return x.from == m.from && x.to == m.to; }))
                ++out.marks;
    };
    marks(a.arrows, b.arrows);
    marks(a.squares, b.squares);
    return out;
}

// `b`'s variations replacing the main line's move `ply` (from 1) that `a` lacks there: their first moves neither
// `a`'s move nor one of its variations'.
int variationsMore(const GameTree& a, const GameTree& b, std::size_t ply) {
    int out = 0;
    for (const auto& v : b.variations) {
        if (v.parent != -1 || v.from != static_cast<int>(ply) - 1 || v.moves.empty()) continue;
        const auto first = v.moves.front().move;
        bool there       = ply <= a.main.moves.size() && a.main.moves[ply - 1].move == first;
        for (const auto& w : a.variations)
            there = there || (w.parent == -1 && w.from == v.from && !w.moves.empty() && w.moves.front().move == first);
        if (!there) ++out;
    }
    return out;
}

std::vector<uint64_t> hashes(const ReplayGame& game, bool chess960) {
    std::vector<uint64_t> out;
    auto board = boardAt(game, chess960, 0);
    out.push_back(board.hash());
    for (const auto& m : game.moves) {
        playMove(board, m.move);
        out.push_back(board.hash());
    }
    return out;
}

// The SAN without its check or mate sign.
std::string bareSan(std::string san) {
    while (!san.empty() && (san.back() == '+' || san.back() == '#')) san.pop_back();
    return san;
}

// When the other game plays `game`'s move `ply` a little later (the same squares, the same side, three moves at most):
// how many moves later; 0 when it does not.
std::size_t playedLater(const ReplayGame& game, const ReplayGame& other, std::size_t ply) {
    if (ply == 0 || ply > game.moves.size()) return 0;
    const auto m = game.moves[ply - 1].move;
    for (std::size_t j = ply + 2; j <= other.moves.size() && j <= ply + 6; j += 2) {
        const auto o = other.moves[j - 1].move;
        if (o.from() == m.from() && o.to() == m.to()) return (j - ply) / 2;
    }
    return 0;
}

}  // namespace

std::string numberedPly(const ReplayGame& game, bool chess960, std::size_t ply) {
    if (ply == 0 || ply > game.moves.size()) return {};
    const auto board = boardAt(game, chess960, static_cast<int>(ply) - 1);
    return fmt::format("{}{}{}", board.fullMoveNumber(), board.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(game.moves[ply - 1].san));
}

std::string mergeName(const ReplayGame& game, const std::string& fallback) {
    auto date = game.header("Date");
    if (study::yearOf(date) == 0) date = game.header("UTCDate");
    const auto name = study::gameLabel(game.header("White"), game.header("Black"), study::yearOf(date), '*');
    return name.empty() ? fallback : name;
}

std::string mergeHeadline(const study::MergeResult& r) {
    std::vector<std::string> made;
    if (r.variations > 0) made.push_back(trn("{} new variation", "{} new variations", r.variations, r.variations));
    if (r.sub_variations > 0)
        made.push_back(trn("{} sub-variation", "{} sub-variations", r.sub_variations, r.sub_variations));
    std::vector<std::string> parts;
    if (!made.empty()) parts.push_back(listed(made));
    if (r.moves > 0) parts.push_back(trn("{} move added", "{} moves added", r.moves, ui::exactCount(r.moves)));
    std::vector<std::string> notes;
    if (r.comments > 0) notes.push_back(trn("{} comment", "{} comments", r.comments, r.comments));
    if (r.symbols > 0) notes.push_back(trn("{} symbol", "{} symbols", r.symbols, r.symbols));
    if (r.marks > 0) notes.push_back(trn("{} arrow or square", "{} arrows or squares", r.marks, r.marks));
    if (!notes.empty()) parts.push_back(trf("{} joined to the game's moves", listed(notes)));
    std::string body;
    for (std::size_t i = 0; i < parts.size(); ++i) body += (i == 0 ? "" : ", ") + parts[i];
    if (body.empty()) body = TR("nothing to add");
    return trn("{} game: {}", "{} games: {}", r.games.size(), r.games.size(), body);
}

std::string mergeDone(const study::MergeResult& r) {
    std::vector<std::string> made;
    if (r.variations > 0) made.push_back(trn("{} new variation", "{} new variations", r.variations, r.variations));
    if (r.sub_variations > 0)
        made.push_back(trn("{} sub-variation", "{} sub-variations", r.sub_variations, r.sub_variations));
    if (made.empty() && r.moves > 0) made.push_back(trn("{} move added", "{} moves added", r.moves, r.moves));
    const auto notes = r.comments + r.symbols + r.marks;
    if (notes > 0) made.push_back(trn("{} note joined", "{} notes joined", notes, notes));
    return made.empty() ? std::string(TR("nothing")) : listed(made);
}

std::string mergeGameLine(const study::MergeResult& r, std::size_t game, bool chess960,
                          const std::vector<std::string>& names) {
    if (game >= r.games.size()) return {};
    const auto& g     = r.games[game];
    const auto& tree  = r.tree;
    const auto name   = game < names.size() ? names[game] : g.label;
    const auto line   = lineOf(tree, g.line);
    const auto lineIs = [&](int l) {
        if (l < 0) return std::string(TR("the game"));
        return trf("the variation {}", firstMoveOf(tree, l, chess960));
    };
    std::string out;
    if (g.outcome == study::MergeOutcome::OtherStart)
        return trf("{} starts from another position: it is not merged.", name);
    if (g.copy) {
        NotesMore joined;
        joined.comments = static_cast<int>(g.comments);
        joined.symbols  = static_cast<int>(g.symbols);
        joined.marks    = static_cast<int>(g.marks);
        out = joined.any() ? trf("{} is a copy of the game, annotated by {}: {} joined, the second of two different "
                                 "comments after “{}:”.",
                                 name, g.annotator, notesMoreText(joined), g.annotator)
                           : trf("{} is a copy of the game: it has no note the game lacks.", name);
        if (g.lines > 0 && g.outcome != study::MergeOutcome::Variation)
            out += " " + trn("{} variation of its own is added at its branch point.",
                             "{} variations of its own are added at their branch points.", g.lines, g.lines);
    }
    const auto sep = out.empty() ? std::string() : std::string(" ");
    switch (g.outcome) {
        case study::MergeOutcome::Nothing:
            if (g.copy) return out;
            if (g.ply < static_cast<int>(line.moves.size()))
                return trf("{} follows {} up to {} and stops there: it adds nothing.", name, lineIs(g.line),
                           numberedPly(line, chess960, static_cast<std::size_t>(g.ply)));
            return trf("{} follows {} to its end: it adds nothing.", name, lineIs(g.line));
        case study::MergeOutcome::Extended:
            return out + sep +
                   trn("{} follows {} to its end and goes on: its {} move is added after it.",
                       "{} follows {} to its end and goes on: its {} moves are added after it.", g.moves, name,
                       lineIs(g.line), g.moves);
        case study::MergeOutcome::Variation:
            if (g.copy)
                return out + sep +
                       trf("It ends differently, at {}: added there as a variation, its players at its end.",
                           firstMoveOf(tree, g.added, chess960));
            return trf("{} leaves the game at {}: a new variation there, its players at its end.", name,
                       firstMoveOf(tree, g.added, chess960));
        case study::MergeOutcome::SubVariation: {
            const auto followed = g.followed >= 0 && static_cast<std::size_t>(g.followed) < names.size()
                                      ? trf("the variation of {}", names[static_cast<std::size_t>(g.followed)])
                                      : lineIs(g.line);
            return out + sep +
                   trf("{} follows {} up to {}, then leaves it: it is added there as a sub-variation, its players at "
                       "its end.",
                       name, followed, numberedPly(line, chess960, static_cast<std::size_t>(g.ply)));
        }
        case study::MergeOutcome::OtherStart:
            break;
    }
    return out;
}

std::string copyAnnotator(const ReplayGame& game, const std::string& database, std::optional<uint32_t> id, int number) {
    if (const auto a = game.header("Annotator"); !a.empty() && a != "?") return a;
    if (!database.empty() && id) return fmt::format("{} #{}", database, ui::exactCount(*id + 1));
    return trf("Copy {}", number);
}

std::vector<std::string> copyAnnotators(const ReplayGame& base, const std::vector<GameTree>& games,
                                        const std::vector<std::string>& databases,
                                        const std::vector<std::optional<uint32_t>>& ids) {
    std::vector<std::string> out(games.size());
    int copies = 1;
    for (std::size_t i = 0; i < games.size(); ++i) {
        if (!study::sameStart(base, games[i].main) || !study::isCopyOf(base, games[i].main)) continue;
        out[i] = copyAnnotator(games[i].main, i < databases.size() ? databases[i] : std::string(),
                               i < ids.size() ? ids[i] : std::nullopt, ++copies);
    }
    return out;
}

GameComparison compareGames(const GameTree& a, const GameTree& b, bool chess960) {
    GameComparison c;
    const auto& am = a.main.moves;
    const auto& bm = b.main.moves;
    c.a_plies      = am.size();
    c.b_plies      = bm.size();
    const auto n   = std::min(am.size(), bm.size());
    while (c.shared < n && am[c.shared].move == bm[c.shared].move) ++c.shared;
    const auto ha = hashes(a.main, chess960), hb = hashes(b.main, chess960);
    const auto most = std::max(c.a_plies, c.b_plies);
    c.differ.assign(most, false);
    for (std::size_t q = 1; q <= most; ++q) c.differ[q - 1] = q > c.a_plies || q > c.b_plies || ha[q] != hb[q];
    if (c.shared < n) c.parting = c.shared + 1;
    // Where they meet again: the first position of A's line after the parting that B reaches, at any ply after it.
    if (c.parting) {
        std::map<uint64_t, std::size_t> in_b;
        for (std::size_t j = *c.parting; j <= c.b_plies; ++j) in_b.emplace(hb[j], j);
        for (std::size_t i = *c.parting; i <= c.a_plies; ++i)
            if (const auto it = in_b.find(ha[i]); it != in_b.end()) {
                c.meeting = GameComparison::Meeting{i, it->second};
                break;
            }
    }
    // What each has more on the moves they share.
    c.b_more.assign(most, NotesMore{});
    c.a_more.assign(most, NotesMore{});
    for (std::size_t q = 1; q <= c.shared; ++q) {
        auto bm_more       = notesMore(am[q - 1].notes, bm[q - 1].notes);
        auto am_more       = notesMore(bm[q - 1].notes, am[q - 1].notes);
        bm_more.variations = variationsMore(a, b, q);
        am_more.variations = variationsMore(b, a, q);
        c.b_more[q - 1]    = bm_more;
        c.a_more[q - 1]    = am_more;
        c.b_total += bm_more;
        c.a_total += am_more;
    }
    if (!says(a.main.pre_comment, b.main.pre_comment)) ++c.b_total.comments;
    if (!says(b.main.pre_comment, a.main.pre_comment)) ++c.a_total.comments;
    return c;
}

std::vector<std::size_t> differenceStops(const GameComparison& c) {
    std::vector<std::size_t> out;
    for (std::size_t q = 1; q <= c.differ.size(); ++q) {
        const bool starts = c.differ[q - 1] && (q == 1 || !c.differ[q - 2]);
        const bool notes  = q <= c.shared && (c.b_more[q - 1].any() || c.a_more[q - 1].any());
        if (starts || notes) out.push_back(q);
    }
    return out;
}

std::optional<std::size_t> nextDifference(const std::vector<std::size_t>& stops, std::size_t from, bool forward) {
    if (stops.empty()) return std::nullopt;
    if (forward) {
        const auto it = std::upper_bound(stops.begin(), stops.end(), from);
        return it == stops.end() ? stops.front() : *it;
    }
    const auto it = std::lower_bound(stops.begin(), stops.end(), from);
    return it == stops.begin() ? stops.back() : *std::prev(it);
}

std::string notesMoreText(const NotesMore& m) {
    std::vector<std::string> parts;
    if (m.comments > 0) parts.push_back(trn("{} comment", "{} comments", m.comments, m.comments));
    if (m.variations > 0) parts.push_back(trn("{} variation", "{} variations", m.variations, m.variations));
    if (m.symbols > 0) parts.push_back(trn("{} symbol", "{} symbols", m.symbols, m.symbols));
    if (m.marks > 0) parts.push_back(trn("{} arrow or square", "{} arrows or squares", m.marks, m.marks));
    return listed(parts);
}

std::string compareBanner(const GameComparison& c, const ReplayGame& a, const ReplayGame& b, bool chess960) {
    if (c.parting) {
        const auto p  = *c.parting;
        const auto at = trf("{} (A) / {} (B)", numberedPly(a, chess960, p), numberedPly(b, chess960, p));
        if (c.meeting)
            return trf(
                "They part at {}, and meet again after {} (A) / {} (B): the same position by another order of "
                "moves.",
                at, numberedPly(a, chess960, c.meeting->a), numberedPly(b, chess960, c.meeting->b));
        auto out = trf("They part at {}, and do not meet again.", at);
        if (const auto later = playedLater(a, b, p); later > 0)
            out += " " + trf("B plays {} {}.", localSan(bareSan(a.moves[p - 1].san)),
                             trn("{} move later", "{} moves later", later, later));
        else if (const auto later_a = playedLater(b, a, p); later_a > 0)
            out += " " + trf("A plays {} {}.", localSan(bareSan(b.moves[p - 1].san)),
                             trn("{} move later", "{} moves later", later_a, later_a));
        return out;
    }
    std::string out;
    if (c.a_plies == c.b_plies)
        out = TR("The same moves");
    else if (c.a_plies < c.b_plies)
        out = c.a_plies == 0 ? std::string(TR("A has no moves"))
                             : trf("The same moves up to {}, where A ends", numberedPly(a, chess960, c.a_plies));
    else
        out = c.b_plies == 0 ? std::string(TR("B has no moves"))
                             : trf("The same moves up to {}, where B ends", numberedPly(b, chess960, c.b_plies));
    const auto b_more = notesMoreText(c.b_total), a_more = notesMoreText(c.a_total);
    if (!b_more.empty() && !a_more.empty())
        return out + ": " + trf("B has {} that A lacks; A has {} that B lacks.", b_more, a_more);
    if (!b_more.empty()) return out + ": " + trf("B has {} that A lacks.", b_more);
    if (!a_more.empty()) return out + ": " + trf("A has {} that B lacks.", a_more);
    return out + TR(", and the same notes.");
}

std::vector<CompareRow> compareRows(const ReplayGame& game, bool chess960, std::size_t plies) {
    std::vector<CompareRow> rows;
    const auto start = boardAt(game, chess960, 0);
    const int offset = start.sideToMove() == chess::Color::WHITE ? 0 : 1;
    const int first  = start.fullMoveNumber();
    for (std::size_t q = 1; q <= plies; ++q) {
        const auto index = static_cast<int>(q) - 1 + offset;
        const auto row   = static_cast<std::size_t>(index / 2);
        if (rows.size() <= row) rows.push_back(CompareRow{first + static_cast<int>(row), 0, 0});
        (index % 2 == 0 ? rows[row].white : rows[row].black) = q;
    }
    return rows;
}

}  // namespace fcg
