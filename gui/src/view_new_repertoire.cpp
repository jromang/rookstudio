// A new repertoire (#177, mockup M23, board 3): a sheet in the Openings page's place, four ways to make one: proposed
// from the databases' games for a side and a style (study/repertoire_make.hpp), read from the user's own games, a
// starter one (starter_repertoires.hpp), or empty as before. Enter makes it, Escape goes back; the repertoire made is
// active and shown on the page with its coverage, and Ctrl+Z there takes it away.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // TableGetHoveredRow(): a click anywhere on a row of the previews

#include "app.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_api.hpp"
#include "mistakes.hpp"
#include "starter_repertoires.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

ImVec4 colour(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

// The moves of `line` from `from` on, numbered as one reads them: "1…e5 2.Nf3".
std::string movesText(const std::vector<std::string>& line, std::size_t from, std::size_t to = SIZE_MAX) {
    std::string out;
    to = std::min(to, line.size());
    for (std::size_t i = from; i < to; ++i) {
        if (!out.empty()) out += ' ';
        const auto number = std::to_string(i / 2 + 1);
        if (i % 2 == 0)
            out += number + "." + line[i];
        else if (i == from)
            out += number + "…" + line[i];
        else
            out += line[i];
    }
    return out;
}

std::string percent(double share) { return fmt::format("{} %", std::lround(100 * share)); }

const char* sideName(int side) { return side == 0 ? TR("White") : TR("Black"); }

// The styles, as the chips and the name say them, and their rules.
const char* styleChip(int style) {
    static const char* names[] = {N_("Solid"), N_("Sharp"), N_("Main lines"), N_("Side lines")};
    return TR(names[std::clamp(style, 0, 3)]);
}
const char* styleInName(int style) {
    static const char* names[] = {N_("solid"), N_("sharp"), N_("main lines"), N_("side lines")};
    return TR(names[std::clamp(style, 0, 3)]);
}
std::string styleRule(int style, int least) {
    const auto n = ui::exactCount(static_cast<uint64_t>(std::max(least, 1)));
    switch (style) {
        case 0:
            return trf(
                "Of the moves played in {} games or more, the half whose games are the least decisive (the "
                "fewest won by either side), and of them the best-scoring.",
                n);
        case 1:
            return trf(
                "Of the moves played in {} games or more, the half whose games are the most decisive, and of "
                "them the best-scoring.",
                n);
        case 2:
            return trf(
                "The most played of the moves played in {} games or more, unless it scores 4 points or more "
                "under the best of them: then the next most played that does not.",
                n);
        default:
            return trf(
                "Of the moves played in {} games or more, the best-scoring of those played in 2 to 20 % of "
                "the position's games; without one, the rule of the main lines.",
                n);
    }
}

// The first moves a proposal may start with: the style's choice, or moves given.
struct FirstMoves {
    const char* chip;
    std::vector<std::string> moves;
};
const std::vector<FirstMoves>& firstMoves(int side) {
    static const std::vector<FirstMoves> white{
        {N_("The style's choice"), {}}, {"1.e4", {"e4"}}, {"1.d4", {"d4"}}, {"1.c4", {"c4"}}, {"1.Nf3", {"Nf3"}}};
    static const std::vector<FirstMoves> black{{N_("Against everything"), {}},
                                               {N_("Against 1.e4"), {"e4"}},
                                               {N_("Against 1.d4"), {"d4"}},
                                               {N_("Against 1.c4"), {"c4"}}};
    return side == 0 ? white : black;
}

// The name of the position after `line`, when it is a named opening's.
std::string openingAfter(const std::vector<std::string>& line) {
    chess::Board board;
    for (const auto& san : line) {
        const auto move = chess::uci::parseSan(board, san);
        if (move == chess::Move::NO_MOVE) return {};
        board.makeMove<false>(move);
    }
    const auto& names = dossierOpenings();
    if (const auto at = names.at(board.hash())) return names[*at].name;
    return {};
}

// A card's heading, in the titles' weight.
void heading(const char* text) {
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

// A tooltip of a few lines, wrapped at a readable width.
void wrappedTooltip(const std::string& text) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(px(420));
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// A number at the right of its cell.
void rightText(const std::string& text) {
    const float w = ImGui::CalcTextSize(text.c_str()).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - w));
    ImGui::TextUnformatted(text.c_str());
}

// What a cell holds when it wraps: the text, wrapped at the cell's right.
void wrappedCell(const std::string& text, ImU32 tone = 0, bool grey = false) {
    ImGui::PushTextWrapPos(0.0f);
    if (tone)
        ImGui::TextColored(colour(tone), "%s", text.c_str());
    else if (grey)
        ImGui::TextDisabled("%s", text.c_str());
    else
        ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
}

// Numbers "347 · 101 · 167", at the right of their cell: as many as fit, then "…" (the row's tooltip lists them all).
void rightList(const std::vector<std::string>& parts) {
    const float room = ImGui::GetContentRegionAvail().x;
    std::string text;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto more = text + (i ? " · " : "") + parts[i];
        const bool last = i + 1 == parts.size();
        if (ImGui::CalcTextSize((last ? more : more + " · …").c_str()).x > room && !text.empty()) {
            text += " · …";
            break;
        }
        text = more;
    }
    rightText(text);
}

// The rows of a scrolling table whose texts wrap, of different heights: those in sight drawn, the others left empty at
// the height they had when last drawn (a line at first), so that the scrollbar stays right; a click and the mouse over
// a row known by the table (the whole row, whatever it holds).
class SightRows {
   public:
    // Before the first row, each frame: the heights forgotten when the rows are others (`of`).
    void frame(const std::string& of, std::size_t rows) {
        if (of != of_ || heights_.size() != rows) {
            of_ = of;
            heights_.assign(rows, ImGui::GetTextLineHeightWithSpacing());
        }
        last_  = SIZE_MAX;
        drawn_ = false;
    }
    // Row `i` begun in its first cell: true when it is in sight, to be drawn.
    bool begin(std::size_t i) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        const float y = ImGui::GetCursorScreenPos().y;
        if (drawn_ && last_ + 1 == i) heights_[last_] = y - y_;
        y_     = y;
        last_  = i;
        drawn_ = ImGui::IsRectVisible(ImVec2(1, heights_[i]));
        if (!drawn_) ImGui::Dummy(ImVec2(0, std::max(0.0f, heights_[i] - ImGui::GetStyle().CellPadding.y * 2)));
        return drawn_;
    }
    // The mouse over the row being drawn (the table's last frame), highlighted; true when it was clicked.
    static bool hovered(bool& clicked) {
        clicked          = false;
        const int column = ImGui::TableGetHoveredColumn();  // none over the scrollbar
        const bool over  = ImGui::TableGetHoveredRow() == ImGui::TableGetRowIndex() && ImGui::IsWindowHovered() &&
                           column >= 0 && column < ImGui::TableGetColumnCount();
        if (!over) return false;
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, ImGui::GetColorU32(ImGuiCol_HeaderHovered));
        clicked = ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::IsMouseDragging(ImGuiMouseButton_Left);
        return true;
    }

   private:
    std::string of_;
    std::vector<float> heights_;
    std::size_t last_ = SIZE_MAX;
    bool drawn_       = false;
    float y_          = 0;
};

// A row of the proposal's preview: one of its rows, or several gaps after the same position together.
struct ShownRow {
    std::size_t first = 0, last = 0;  // its rows, [first, last)
};
std::vector<ShownRow> shownRows(const study::Proposal& p) {
    std::vector<ShownRow> out;
    for (std::size_t i = 0; i < p.rows.size();) {
        std::size_t j = i + 1;
        if (p.rows[i].why == study::ProposalWhy::Gap) {
            const auto& a = p.rows[i].line;
            while (j < p.rows.size() && p.rows[j].why == study::ProposalWhy::Gap && p.rows[j].line.size() == a.size() &&
                   std::equal(a.begin(), a.end() - 1, p.rows[j].line.begin()))
                ++j;
        }
        out.push_back({i, j});
        i = j;
    }
    return out;
}

// Why the proposal chose its move at a row.
std::string whyText(const study::ProposalRow& row, int style, int least) {
    using W       = study::ProposalWhy;
    const auto& c = row.candidates;
    std::string said;
    switch (row.why) {
        case W::Gap:
            return trf("a gap: no move of yours played in {} games", ui::exactCount(static_cast<uint64_t>(least)));
        case W::Thin:
            said =
                trf("the most played, in {} games (fewer than {}): the line ends here",
                    ui::exactCount(c.empty() ? 0 : c[row.chosen].games), ui::exactCount(static_cast<uint64_t>(least)));
            break;
        case W::Joined:
            return trf("the position after {}: answered there", movesText(row.joins, 0));
        case W::Given:
            said = TR("your choice");
            break;
        case W::Only:
            said = trf("the only move played in {} games or more", ui::exactCount(static_cast<uint64_t>(least)));
            break;
        case W::Fallback:
            said = TR("none in 2 to 20 % of the games: the most played");
            break;
        case W::Rule: {
            std::size_t best = 0;
            for (std::size_t i = 1; i < c.size(); ++i)
                if (c[i].score > c[best].score) best = i;
            const auto& m = c[row.chosen];
            if (style == 2) {
                if (row.chosen != 0)
                    said = trf("{} is played more but scores {}, 4 points or more under the best", c[0].san,
                               percent(c[0].score));
                else if (best == row.chosen)
                    said = TR("the most played, and the best score");
                else
                    said = trf("the most played; {} scores {}", c[best].san, percent(c[best].score));
            } else if (style == 0 || style == 1) {
                said = style == 0 ? trf("the best of the least decisive: {} decisive", percent(m.decisive))
                                  : trf("the best of the most decisive: {} decisive", percent(m.decisive));
                if (best != row.chosen)
                    said += trf("; {} scores {}, {} decisive", c[best].san, percent(c[best].score),
                                percent(c[best].decisive));
            } else {
                const auto name = openingAfter(row.line);
                said = name.empty() ? trf("{} of the games, {}", percent(m.share), percent(m.score))
                                    : trf("{}: {} of the games, {}", name, percent(m.share), percent(m.score));
            }
            break;
        }
    }
    if (!row.joins.empty()) said += " · " + trf("then as after {}", movesText(row.joins, 0));
    return said;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The sheet

void App::openNewRepertoire(int way) {
    if (page_ != Page::Openings) page_ = Page::Openings;
    openings_part_  = OpeningsPart::Repertoires;
    new_rep_.open   = true;
    new_rep_.opened = ImGui::GetFrameCount();
    if (way >= 0) new_rep_.way = std::clamp(way, 0, 3);
    new_rep_.focus_name = way == 3;
}

void App::repertoireRemoved(std::size_t index) {
    // The undos that name a repertoire by its place: dropped for this one, moved up for those after it.
    const auto fix = [&](std::size_t& i) {
        if (i == index) return false;
        if (i > index) --i;
        return true;
    };
    if (star_undo_ && !fix(star_undo_->index)) star_undo_.reset();
    if (rep_tree_.undo && !fix(rep_tree_.undo->first)) rep_tree_.undo.reset();
    if (catalogue_.undo && !fix(catalogue_.undo->first)) catalogue_.undo.reset();
    if (opening_report_ && opening_report_->undo && !fix(opening_report_->undo->first)) opening_report_->undo.reset();
    if (to_rep_.undo && !fix(to_rep_.undo->index)) to_rep_.undo.reset();  // #178
    if (to_rep_.repertoire >= 0) {
        auto chosen        = static_cast<std::size_t>(to_rep_.repertoire);
        to_rep_.repertoire = fix(chosen) ? static_cast<int>(chosen) : repertoires().active();
        to_rep_.plan_of.clear();
    }
    coverage_of_.clear();
}

void App::undoNewRepertoire() {
    auto& r = repertoires();
    for (std::size_t i = 0; i < r.entries().size(); ++i) {
        if (r.entries()[i].file != new_rep_.made) continue;
        const auto name = r.entries()[i].name;
        if (!r.remove(i)) {
            new_rep_.said =
                trf("“{}” could not be taken away: its file stays ({}).", name, new_rep_.made.parent_path().string());
            return;
        }
        repertoireRemoved(i);
        new_rep_.said = trf("“{}” is taken away.", name);
        break;
    }
    new_rep_.made.clear();
    new_rep_.said_at = ImGui::GetTime();
}

void App::makeNewRepertoire() {
    auto& n          = new_rep_;
    std::string name = n.name.data();
    GameTree lines;
    chess::Color side = chess::Color::WHITE;
    switch (n.way) {
        case 0:
            // Not one made for settings since changed, while the new one is being made.
            if (!n.proposal || n.asked.empty() || n.proposal->lines.main.moves.empty() || rep_proposal_job_.running())
                return;
            lines = n.proposal->lines;
            side  = n.side == 0 ? chess::Color::WHITE : chess::Color::BLACK;
            lines.main.pre_comment =
                trf("Proposed from your databases: {}, up to move {}, a move played in {} games or "
                    "more.",
                    styleInName(n.style), n.last_move, ui::exactCount(static_cast<uint64_t>(n.least_games)));
            break;
        case 1:
            if (!n.own || n.own->lines.main.moves.empty() || rep_own_job_.running()) return;
            lines                  = n.own->lines;
            side                   = n.own_side == 0 ? chess::Color::WHITE : chess::Color::BLACK;
            lines.main.pre_comment = trn("Read from your games: {} game.", "Read from your games: {} games.",
                                         n.own->games, ui::exactCount(n.own->games));
            break;
        case 2: {
            const auto& starters = starterRepertoires();
            const auto i = static_cast<std::size_t>(std::clamp(n.starter, 0, static_cast<int>(starters.size()) - 1));
            lines        = starterLines(i).lines;
            side         = starters[i].side;
            if (name.empty()) name = TR(starters[i].title);
            break;
        }
        default:
            side = rep_side_ == 1 ? chess::Color::BLACK : chess::Color::WHITE;
            name = rep_name_.data();
            break;
    }
    auto& r           = repertoires();
    std::size_t index = 0;
    try {
        index = r.create(name, side, std::move(lines));
    } catch (const std::exception& e) {
        n.said    = trf("Not made: {}.", e.what());
        n.said_at = ImGui::GetTime();
        return;
    }
    n.made    = r.entries()[index].file;
    rep_tab_  = RepertoireTab::Coverage;  // shown with its coverage, as said (#180)
    n.said = trf("“{}” is made, active, its coverage measured below · Ctrl+Z takes it away", r.entries()[index].name);
    n.said_at = ImGui::GetTime();
    n.open    = false;
    rep_name_.fill(0);
    coverage_of_.clear();
}

void App::pollNewRepertoire() {
    auto& n      = new_rep_;
    auto& shelf_ = shelf();

    // Proposed: the trees of the databases chosen with the page's chips, and Lichess's masters when asked.
    if (rep_proposal_job_.ready()) {
        try {
            n.proposal = rep_proposal_job_.take();
        } catch (const std::exception& e) {
            n.proposal.reset();
            n.masters_said = loggedStoreError(trf("A database's tree could not be read: {}.", storeErrorText(e)), e);
        }
        const auto& state = rep_proposal_job_.state();
        if (state.masters_failed)
            n.masters_said =
                trf("Lichess's masters left out of part of it: {}.", lichess::describe(state.masters_error));
    }
    if (n.way == 0) {
        std::vector<study::TreeBase> bases;
        const bool masters = n.masters && lichess_account_ && lichess_.explorer && !liveGameOn();
        std::string of =
            fmt::format("{}|{}|{}|{}|{}|{}", n.side, n.style, n.from, n.last_move, n.least_games, masters ? 1 : 0);
        for (std::size_t i = 0; i < shelf_.entries().size(); ++i) {
            const auto& e = shelf_.entries()[i];
            if (e.source || coverage_left_.count(e.folder)) continue;
            if (const auto source = shelf_.treeSource(i); source && source->tree) {
                bases.push_back({source->snapshot, source->tree});
                of += fmt::format("|{}:{}", e.folder.string(), source->snapshot->generation());
            }
        }
        if (bases.empty() && !masters) {
            n.proposal.reset();
            n.asked.clear();
        } else if (of != n.asked) {
            n.asked = of;
            n.masters_said.clear();
            study::ProposalOptions o;
            o.side                  = n.side == 0 ? chess::Color::WHITE : chess::Color::BLACK;
            o.style                 = static_cast<study::RepertoireStyle>(n.style);
            o.last_move             = std::clamp(n.last_move, 1, 40);
            o.least_games           = static_cast<uint64_t>(std::max(n.least_games, 1));
            o.from                  = firstMoves(n.side)
                                          .at(static_cast<std::size_t>(
                                              std::clamp(n.from, 0, static_cast<int>(firstMoves(n.side).size()) - 1)))
                                          .moves;
            const std::string token = masters ? lichess_account_->token : std::string();
            rep_proposal_job_.start([bases = std::move(bases), o, token,
                                     cache = masters_cache_](Job<study::Proposal, ProposalProgress>::State& state) {
                auto moves = study::treeMoves(bases);
                if (!token.empty())
                    moves = study::withExtraMoves(
                        std::move(moves),
                        [&state, token, cache](const std::string& fen) -> std::optional<std::vector<study::ExtraMove>> {
                            {
                                const std::lock_guard lock(cache->mutex);
                                if (const auto it = cache->moves.find(fen); it != cache->moves.end()) return it->second;
                            }
                            if (state.masters_failed || state.cancel) return std::nullopt;
                            lichess::ExplorerQuery q;
                            q.source    = lichess::ExplorerSource::Masters;
                            q.fen       = fen;
                            q.token     = token;
                            q.moves     = 30;
                            q.top_games = 0;
                            ++state.masters_asked;
                            const auto answer = lichess::explorer(q, &state.cancel);
                            if (!answer.value) {
                                state.masters_error  = static_cast<const lichess::Failure&>(answer);
                                state.masters_failed = true;
                                return std::nullopt;
                            }
                            chess::Board board;
                            board.setFen(fen);
                            std::vector<study::ExtraMove> out;
                            for (const auto& m : answer.value->moves) {
                                chess::Move move = chess::Move::NO_MOVE;
                                try {
                                    move = chess::uci::uciToMove(board, m.uci);
                                } catch (...) {
                                }
                                if (move != chess::Move::NO_MOVE) out.push_back({move, m.white, m.draws, m.black});
                            }
                            const std::lock_guard lock(cache->mutex);
                            cache->moves[fen] = out;
                            return out;
                        });
                return study::proposeRepertoire(moves, o, state.cancel, &state.asked);
            });
        }
    }

    // Read from the user's games: first how many each database holds, then the games of those chosen.
    const auto names = userNames();
    if (rep_own_count_job_.ready()) {
        n.own_counts     = rep_own_count_job_.take();
        n.own_counted_of = n.own_counting;
    }
    if (n.way == 1 && !names.empty()) {
        std::string of;
        for (const auto& name : names) of += name + "\n";
        std::vector<std::pair<std::size_t, std::shared_ptr<const study::Snapshot>>> snapshots;
        for (std::size_t i = 0; i < shelf_.entries().size(); ++i) {
            const auto db = shelf_.open(i);
            if (!db) continue;
            auto snapshot = db->snapshot();
            if (!snapshot) continue;
            of += fmt::format("{}:{}|", shelf_.entries()[i].folder.string(), snapshot->generation());
            snapshots.emplace_back(i, std::move(snapshot));
        }
        if (of != n.own_counted_of && (!rep_own_count_job_.running() || of != n.own_counting)) {
            n.own_counting = of;
            rep_own_count_job_.start([snapshots = std::move(snapshots),
                                      names](Job<std::vector<std::pair<std::size_t, study::OwnGames>>>::State& state) {
                std::vector<std::pair<std::size_t, study::OwnGames>> out;
                const auto user = [&](std::string_view name) { return isUserName(name, names); };
                for (const auto& [index, snapshot] : snapshots) {
                    const auto counted = study::countOwnGames(*snapshot, user, state.cancel);
                    if (counted.white + counted.black > 0) out.emplace_back(index, counted);
                }
                return out;
            });
        }
    }
    if (rep_own_job_.ready()) n.own = rep_own_job_.take();
    if (n.way == 1 && !names.empty() && n.own_counted_of == n.own_counting) {
        std::vector<std::shared_ptr<const study::Snapshot>> chosen;
        std::string of = fmt::format("{}|{}|{}|", n.own_side, n.own_last_move, n.own_least);
        for (const auto& name : names) of += name + "\n";
        for (const auto& [index, counted] : n.own_counts) {
            if (index >= shelf_.entries().size() || n.own_left.count(shelf_.entries()[index].folder)) continue;
            const auto db = shelf_.open(index);
            if (!db) continue;
            auto snapshot = db->snapshot();
            of += fmt::format("{}:{}|", shelf_.entries()[index].folder.string(), snapshot->generation());
            chosen.push_back(std::move(snapshot));
        }
        if (chosen.empty()) {
            n.own.reset();
            n.own_asked.clear();
        } else if (of != n.own_asked) {
            n.own_asked = of;
            study::OwnOptions o;
            o.side        = n.own_side == 0 ? chess::Color::WHITE : chess::Color::BLACK;
            o.last_move   = std::clamp(n.own_last_move, 1, 40);
            o.least_games = static_cast<uint64_t>(std::max(n.own_least, 1));
            rep_own_job_.start([chosen = std::move(chosen), names,
                                o](Job<study::OwnRepertoire, study::JobProgress>::State& state) {
                return study::readOwnRepertoire(
                    chosen, [&](std::string_view name) { return isUserName(name, names); }, o, state.cancel, &state);
            });
        }
    }
}

void App::drawNewRepertoire() {
    auto& n = new_rep_;
    pollNewRepertoire();
    // Escape goes back to the page, Enter makes the repertoire (also from the name's field).
    if (keyboard::available() && !guide_.focused() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        n.open = false;
        return;
    }
    const bool enter =
        keyboard::available() && !guide_.focused() && keyboard::enterPressed() && ImGui::GetFrameCount() > n.opened + 1;

    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("›");
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("New repertoire"));
    ImGui::SameLine(0, px(16));
    ImGui::TextDisabled("%s", TR("Esc goes back · Enter makes it"));

    // Where it comes from: four chips.
    static const char* ways[] = {N_("Proposed from your databases"), N_("Read from your games"),
                                 N_("A starter repertoire"), N_("Empty, as before")};
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ui::sameLineOrWrap(TR(ways[i]));
        if (ui::chip(TR(ways[i]), n.way == i, fmt::format("nr_way{}", i).c_str())) n.way = i;
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    const bool wide = ImGui::GetContentRegionAvail().x > px(880);
    switch (n.way) {
        case 0:
            drawNewProposed(wide);
            break;
        case 1:
            drawNewOwn(wide);
            break;
        case 2:
            drawNewStarter();
            break;
        default:
            drawNewEmpty();
            break;
    }
    if (enter) makeNewRepertoire();
}

void App::drawNewName(const std::string& proposed, const char* button, bool can, bool& make) {
    auto& n = new_rep_;
    if (std::string(n.name.data()) == n.name_of && proposed != n.name_of) {
        n.name.fill(0);
        proposed.copy(n.name.data(), n.name.size() - 1);
        n.name_of = proposed;
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Its name"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(240));
    if (ImGui::InputText("##nr_name", n.name.data(), n.name.size(), ImGuiInputTextFlags_EnterReturnsTrue) && can)
        make = true;
    ImGui::SameLine();
    if (ui::primaryButton(trf("{} · Enter", button).c_str(), can)) make = true;
}

void App::drawNewProposed(bool wide) {
    auto& n      = new_rep_;
    auto& shelf_ = shelf();
    bool make    = false;
    // The settings.
    const float settings_w = ImGui::GetContentRegionAvail().x > px(1180) ? px(360) : px(300);
    ImGui::BeginChild("##nr_settings", ImVec2(wide ? settings_w : 0, wide ? 0 : px(330)),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PushTextWrapPos();
    heading(TR("Proposed from your databases"));
    ImGui::TextDisabled("%s", TR("The side"));
    for (int s = 0; s < 2; ++s) {
        if (s > 0) ImGui::SameLine();
        if (ui::chip(sideName(s), n.side == s, fmt::format("nr_side{}", s).c_str()) && n.side != s) {
            n.side = s;
            n.from = 0;
        }
    }
    ImGui::TextDisabled("%s", TR("Its first moves"));
    const auto& firsts = firstMoves(n.side);
    for (std::size_t i = 0; i < firsts.size(); ++i) {
        const char* label = i == 0 || n.side == 1 ? TR(firsts[i].chip) : firsts[i].chip;
        if (i > 0) ui::sameLineOrWrap(label);
        if (ui::chip(label, n.from == static_cast<int>(i), fmt::format("nr_from{}", i).c_str()))
            n.from = static_cast<int>(i);
    }
    ImGui::TextDisabled("%s", TR("The style"));
    for (int s = 0; s < 4; ++s) {
        if (s > 0) ui::sameLineOrWrap(styleChip(s));
        if (ui::chip(styleChip(s), n.style == s, fmt::format("nr_style{}", s).c_str())) n.style = s;
        if (ImGui::IsItemHovered()) wrappedTooltip(styleRule(s, n.least_games));
    }
    ImGui::TextDisabled("%s", styleRule(n.style, n.least_games).c_str());
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Up to move"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(56));
    if (ImGui::InputInt("##nr_last", &n.last_move, 0, 0)) n.last_move = std::clamp(n.last_move, 1, 30);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Your moves up to this one"));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("At least"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(80));
    if (ImGui::InputInt("##nr_least", &n.least_games, 0, 0)) n.least_games = std::clamp(n.least_games, 1, 100000000);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("games a move"));
    // Measured on: the databases with a tree (the page's chips), and Lichess's masters when the account is linked.
    ImGui::TextDisabled("%s", TR("Measured on"));
    bool any = false;
    for (std::size_t i = 0; i < shelf_.entries().size(); ++i) {
        const auto& e = shelf_.entries()[i];
        if (e.source) continue;
        const auto source = shelf_.treeSource(i);
        if (!source || !source->tree) continue;
        const bool on    = !coverage_left_.count(e.folder);
        const auto label = fmt::format("{} · {}", e.name, ui::exactCount(source->snapshot->games()));
        if (any) ui::sameLineOrWrap(label.c_str());
        any = true;
        if (ui::chip(label.c_str(), on, fmt::format("nr_db{}", i).c_str())) {
            if (on)
                coverage_left_.insert(e.folder);
            else
                coverage_left_.erase(e.folder);
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Its opening tree, on this machine: the Openings page's coverage is measured on "
                                       "the same databases"));
    }
    const bool linked         = lichess_account_ && lichess_.explorer;
    const char* masters_label = TR("Masters (Lichess)");
    if (any) ui::sameLineOrWrap(masters_label);
    if (linked && !liveGameOn()) {
        if (ui::chip(masters_label, n.masters, "nr_masters")) n.masters = !n.masters;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Lichess's explorer of the masters' games, added to your databases': a request "
                                       "for each position, its FEN with your token, nothing of your databases"));
    } else {
        ImGui::BeginDisabled();
        ui::chip(masters_label, false, "nr_masters");
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", liveGameOn()
                                        ? TR("Not during your live game on Lichess")
                                        : TR("Lichess's explorer needs your account linked: the Lichess page"));
    }
    if (!any) ImGui::TextDisabled("%s", TR("No database with an opening tree: import games on the Databases page."));
    if (!linked)
        ImGui::TextDisabled("%s", TR("Lichess's masters are left out: their explorer needs your Lichess account linked "
                                     "(the Lichess page)."));
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::TextDisabled("%s", TR("Your moves only: at each reply of the opponent played in 5 % of the games or more, "
                                 "one move of yours, chosen by the style. The replies after which no move of yours is "
                                 "played often enough are gaps, as the page shows them."));
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
    if (wide) ImGui::SameLine(0, px(16));

    // The preview.
    ImGui::BeginChild("##nr_preview", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding);
    const auto& p = n.proposal;
    heading(TR("Preview"));
    ImGui::SameLine();
    const bool running = rep_proposal_job_.running();
    if (running) {
        const auto& state = rep_proposal_job_.state();
        ImGui::TextDisabled("%s", state.masters_asked > 0
                                      ? trf("Asking Lichess: {} positions so far…", state.masters_asked.load()).c_str()
                                      : TR("Proposing…"));
    } else if (p) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled(
            "%s", trf("against the replies played in 5 % of the games or more · up to move {} · {} · {} · {}",
                      n.last_move, trn("{} position", "{} positions", p->positions, ui::exactCount(p->positions)),
                      trn("{} line ends on a move of fewer games", "{} lines end on a move of fewer games", p->thin,
                          ui::exactCount(p->thin)),
                      trn("{} gap", "{} gaps", p->gaps, ui::exactCount(p->gaps)))
                      .c_str());
        ImGui::PopTextWrapPos();
    }
    if (!n.masters_said.empty()) ImGui::TextColored(colour(ui::WARN), "%s", n.masters_said.c_str());
    // Room for the name and the button, and for the sentence after them, under them when the preview is narrow.
    float footer = ImGui::GetFrameHeightWithSpacing() * 2 + px(12);
    if (ImGui::GetContentRegionAvail().x < px(1000)) footer += ImGui::GetTextLineHeightWithSpacing() * 2;
    if (!p && !running) {
        ImGui::TextDisabled("%s", TR("Nothing to propose without a database with a tree."));
    } else if (p && !running) {
        if (p->rows.empty())
            ImGui::TextDisabled("%s", trf("No move of yours is played in {} games here: fewer games a move, or more "
                                          "databases.",
                                          ui::exactCount(static_cast<uint64_t>(n.least_games)))
                                          .c_str());
        const auto shown   = shownRows(*p);
        const float height = std::max(px(120), ImGui::GetContentRegionAvail().y - footer);
        if (!p->rows.empty() &&
            ImGui::BeginTable("##nr_rows", 4,
                              ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp,
                              ImVec2(0, height))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(TR("Line"), ImGuiTableColumnFlags_WidthStretch, 1.7f);
            ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(84));
            ImGui::TableSetupColumn(TR("Score"), ImGuiTableColumnFlags_WidthFixed, px(56));
            ImGui::TableSetupColumn(TR("Why this move"), ImGuiTableColumnFlags_WidthStretch, 2.5f);
            ImGui::TableHeadersRow();
            static SightRows sight;
            sight.frame(n.asked, shown.size());
            for (std::size_t k = 0; k < shown.size(); ++k) {
                if (!sight.begin(k)) continue;
                const auto& s   = shown[k];
                const auto& row = p->rows[s.first];
                const bool gap  = row.why == study::ProposalWhy::Gap;
                ImGui::PushID(static_cast<int>(k));
                std::string moves, list;
                std::vector<std::string> games;
                for (std::size_t j = s.first; j < s.last; ++j) {
                    const auto& r = p->rows[j];
                    const auto m  = movesText(r.line, j == s.first ? r.shown : r.line.size() - 1);
                    moves += (j > s.first ? " · " : "") + m;
                    if (r.why == study::ProposalWhy::Joined) continue;
                    const auto n_games = gap ? r.games : r.candidates[r.chosen].games;
                    games.push_back(ui::exactCount(n_games));
                    list += "\n" + trn("{}: {} game", "{}: {} games", n_games, m, ui::exactCount(n_games));
                }
                const auto why = gap && s.last - s.first > 1 ? trf("gaps: no move of yours played in {} games",
                                                                   ui::exactCount(static_cast<uint64_t>(n.least_games)))
                                                             : whyText(row, n.style, n.least_games);
                bool clicked   = false;
                if (SightRows::hovered(clicked)) {
                    ImGui::SetTooltip("%s%s", gap && s.last - s.first > 1 ? list.substr(1).append("\n").c_str() : "",
                                      TR("A click shows the line on the board, the tree beside it"));
                    if (clicked) showLineOnBoard(row.line, TR("New repertoire"));
                }
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + px(16) * static_cast<float>(row.depth));
                wrappedCell(moves, gap ? ui::WARN : 0);
                ImGui::TableNextColumn();
                rightList(games);
                ImGui::TableNextColumn();
                if (!gap && row.why != study::ProposalWhy::Joined && row.candidates[row.chosen].score >= 0)
                    rightText(percent(row.candidates[row.chosen].score));
                ImGui::TableNextColumn();
                wrappedCell(why, gap ? ui::WARN : 0, !gap);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    }
    ImGui::Separator();
    const auto from = firstMoves(n.side).at(
        static_cast<std::size_t>(std::clamp(n.from, 0, static_cast<int>(firstMoves(n.side).size()) - 1)));
    const auto proposed = n.from == 0 ? trf("{} · {}", sideName(n.side), styleInName(n.style))
                                      : trf("{} · {} · {}", sideName(n.side), n.side == 1 ? TR(from.chip) : from.chip,
                                            styleInName(n.style));
    drawNewName(proposed, TR("Create it"), p && !running && !p->lines.main.moves.empty(), make);
    const char* after = TR("it opens on the page, its gaps shown, ready to edit; Ctrl+Z undoes it.");
    ui::sameLineOrWrap(std::min(ImGui::CalcTextSize(after).x, px(200)));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", after);
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
    if (make) makeNewRepertoire();
}

void App::drawNewOwn(bool wide) {
    auto& n                = new_rep_;
    auto& shelf_           = shelf();
    bool make              = false;
    const auto names       = userNames();
    const float settings_w = ImGui::GetContentRegionAvail().x > px(1180) ? px(360) : px(300);
    ImGui::BeginChild("##nr_own_settings", ImVec2(wide ? settings_w : 0, wide ? 0 : px(280)),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PushTextWrapPos();
    heading(TR("Read from your games"));
    ImGui::TextDisabled("%s", TR("The databases of your games, under your names (Settings › Your names)"));
    if (names.empty()) {
        ImGui::TextColored(colour(ui::WARN), "%s", TR("Your names first: RookStudio knows your games by them."));
        if (ImGui::SmallButton(TR("Settings › Your names"))) page_ = Page::Settings;
    } else if (n.own_counted_of != n.own_counting || rep_own_count_job_.running()) {
        ImGui::TextDisabled("%s", TR("Looking for your games…"));
    } else if (n.own_counts.empty()) {
        std::string all;
        for (const auto& name : names) all += (all.empty() ? "" : ", ") + name;
        ImGui::TextColored(colour(ui::WARN), "%s", trf("None of your databases holds a game of {}.", all).c_str());
        if (ImGui::SmallButton(TR("Settings › Your names"))) page_ = Page::Settings;
    } else {
        bool first = true;
        for (const auto& [index, counted] : n.own_counts) {
            if (index >= shelf_.entries().size()) continue;
            const auto& e = shelf_.entries()[index];
            const bool on = !n.own_left.count(e.folder);
            const auto label =
                fmt::format("{} · {}", e.name, ui::exactCount(n.own_side == 0 ? counted.white : counted.black));
            if (!first) ui::sameLineOrWrap(label.c_str());
            first = false;
            if (ui::chip(label.c_str(), on, fmt::format("nr_own{}", index).c_str())) {
                if (on)
                    n.own_left.insert(e.folder);
                else
                    n.own_left.erase(e.folder);
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", trf("Your games with White: {}; with Black: {}", ui::exactCount(counted.white),
                                            ui::exactCount(counted.black))
                                            .c_str());
        }
    }
    ImGui::TextDisabled("%s", TR("The side"));
    for (int s = 0; s < 2; ++s) {
        if (s > 0) ImGui::SameLine();
        if (ui::chip(sideName(s), n.own_side == s, fmt::format("nr_own_side{}", s).c_str())) n.own_side = s;
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Up to move"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(56));
    if (ImGui::InputInt("##nr_own_last", &n.own_last_move, 0, 0)) n.own_last_move = std::clamp(n.own_last_move, 1, 30);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("At least"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(56));
    if (ImGui::InputInt("##nr_own_least", &n.own_least, 0, 0)) n.own_least = std::clamp(n.own_least, 1, 1000);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("of your games at a position"));
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::TextDisabled("%s",
                        TR("What you actually play: at each position, your most played move; another you play in "
                           "a quarter of your games there is kept as a variation. The opponent's moves met in 5 % "
                           "of your games or more are followed. Nothing is invented: a gap stays a gap."));
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
    if (wide) ImGui::SameLine(0, px(16));

    ImGui::BeginChild("##nr_own_preview", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding);
    const auto& o = n.own;
    if (rep_own_job_.running()) {
        const auto& state = rep_own_job_.state();
        const auto total  = std::max<uint64_t>(state.total, 1);
        ImGui::TextDisabled("%s", trf("Reading your games… {} %", 100 * state.done / total).c_str());
    } else if (o) {
        ImGui::TextUnformatted(
            (n.own_side == 0
                 ? trn("With White: {} game read", "With White: {} games read", o->games, ui::exactCount(o->games))
                 : trn("With Black: {} game read", "With Black: {} games read", o->games, ui::exactCount(o->games)))
                .c_str());
        if (!o->first.empty()) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", trf("your first move: {}, in {} of them",
                                          n.own_side == 0 ? "1." + o->first : "1…" + o->first, percent(o->first_share))
                                          .c_str());
        }
    } else {
        ImGui::TextDisabled("%s", TR("Choose the databases of your games."));
    }
    const float footer = ImGui::GetFrameHeightWithSpacing() * 2 + px(12);
    if (o && !rep_own_job_.running()) {
        if (o->rows.empty())
            ImGui::TextDisabled("%s", TR("Too few of your games with this side to read a move: fewer games, or more "
                                         "databases."));
        const float height =
            std::max(px(120), ImGui::GetContentRegionAvail().y - footer - ImGui::GetTextLineHeightWithSpacing() * 2);
        if (!o->rows.empty() &&
            ImGui::BeginTable("##nr_own_rows", 4,
                              ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp,
                              ImVec2(0, height))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(TR("What you play"), ImGuiTableColumnFlags_WidthStretch, 2.4f);
            ImGui::TableSetupColumn(TR("Times"), ImGuiTableColumnFlags_WidthFixed, px(96));
            ImGui::TableSetupColumn(TR("Your score"), ImGuiTableColumnFlags_WidthFixed, px(72));
            ImGui::TableSetupColumn("##state", ImGuiTableColumnFlags_WidthStretch, 1.4f);
            ImGui::TableHeadersRow();
            static SightRows sight;
            sight.frame(n.own_asked, o->rows.size());
            for (std::size_t k = 0; k < o->rows.size(); ++k) {
                if (!sight.begin(k)) continue;
                const auto& row = o->rows[k];
                ImGui::PushID(static_cast<int>(k));
                // "3.e5 f6 · 3…c5": the opponent's move and the user's most played, then the others.
                std::string moves, list;
                std::vector<std::string> times;
                const std::size_t ply = row.line.size();
                for (std::size_t i = 0; i < row.moves.size(); ++i) {
                    auto with = row.line;
                    with.push_back(row.moves[i].san);
                    moves += i == 0 ? movesText(with, row.shown) : " · " + movesText(with, ply, ply + 1);
                    times.push_back(ui::exactCount(row.moves[i].games));
                    list += trn("{}: {} time", "{}: {} times", row.moves[i].games, movesText(with, ply, ply + 1),
                                ui::exactCount(row.moves[i].games)) +
                            "\n";
                }
                if (row.moves.empty()) moves = movesText(row.line, row.shown);
                bool clicked = false;
                if (SightRows::hovered(clicked)) {
                    ImGui::SetTooltip("%s%s", list.c_str(),
                                      TR("A click shows the line on the board, the tree beside it"));
                    if (clicked) {
                        auto line = row.line;
                        if (!row.moves.empty()) line.push_back(row.moves[0].san);
                        showLineOnBoard(line, TR("Your games"));
                    }
                }
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + px(16) * static_cast<float>(row.depth));
                wrappedCell(moves);
                ImGui::TableNextColumn();
                if (row.joins.empty()) rightList(times);
                ImGui::TableNextColumn();
                if (row.joins.empty() && row.score >= 0) rightText(percent(row.score));
                ImGui::TableNextColumn();
                if (!row.joins.empty()) {
                    wrappedCell(trf("the position after {}", movesText(row.joins, 0)), 0, true);
                } else if (row.settled) {
                    ImGui::TextDisabled("%s", TR("settled"));
                } else {
                    const auto unsettled = row.moves.size() == 2
                                               ? std::string(TR("two moves: to settle"))
                                               : trn("{} move, none settled", "{} moves, none settled",
                                                     row.moves.size(), row.moves.size());
                    wrappedCell(unsettled, ui::WARN);
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s",
                            trf("In orange: the positions where you hesitate, to settle ({}). “Create it” makes the "
                                "repertoire of your most played moves, a second one kept where you play it often.",
                                ui::exactCount(o->unsettled))
                                .c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::Separator();
    drawNewName(trf("{} · as I play", sideName(n.own_side)), TR("Create it"),
                o && !rep_own_job_.running() && !o->lines.main.moves.empty(), make);
    ImGui::EndChild();
    if (make) makeNewRepertoire();
}

void App::drawNewStarter() {
    auto& n              = new_rep_;
    bool make            = false;
    const auto& starters = starterRepertoires();
    ImGui::BeginChild("##nr_starters", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
    heading(TR("Starter repertoires, to adopt and then edit"));
    const float avail = ImGui::GetContentRegionAvail().x;
    const int columns = avail > px(780) ? 3 : avail > px(500) ? 2 : 1;
    const float gap   = px(10);
    const float card  = (avail - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    // ← → ↑ ↓ choose a card while no field has the keys.
    if (keyboard::plain() && !ImGui::GetIO().WantTextInput) {
        const int count = static_cast<int>(starters.size());
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) n.starter = std::min(n.starter + 1, count - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) n.starter = std::max(n.starter - 1, 0);
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) n.starter = std::min(n.starter + columns, count - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) n.starter = std::max(n.starter - columns, 0);
    }
    // The cards as tall as the longest of their texts, wrapped to their width.
    const float pad = px(10);
    float tallest   = 0;
    for (const auto& s : starters)
        tallest = std::max(tallest, ImGui::CalcTextSize(TR(s.lines), nullptr, false, card - pad * 2).y);
    const float h = pad * 2 + tallest + ImGui::GetTextLineHeightWithSpacing() * 2 + ImGui::GetStyle().ItemSpacing.y;
    for (std::size_t i = 0; i < starters.size(); ++i) {
        const auto& s    = starters[i];
        const auto& read = starterLines(i);
        if (i % static_cast<std::size_t>(columns) != 0) ImGui::SameLine(0, gap);
        ImGui::PushID(static_cast<int>(i));
        const bool chosen = n.starter == static_cast<int>(i);
        const auto at     = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##card", ImVec2(card, h))) n.starter = static_cast<int>(i);
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            n.starter = static_cast<int>(i);
            make      = true;
        }
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(at, ImVec2(at.x + card, at.y + h),
                          chosen ? ui::mix(ui::CARD_BG, ui::ACCENT, 0.18f) : ImGui::GetColorU32(ImGuiCol_FrameBg),
                          px(8));
        if (chosen) dl->AddRect(at, ImVec2(at.x + card, at.y + h), ui::ACCENT, px(8));
        ImGui::SetCursorScreenPos(ImVec2(at.x + pad, at.y + pad));
        ImGui::BeginGroup();  // its lines start at the card's left
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + card - pad * 2);
        heading(TR(s.title));
        ImGui::TextUnformatted(TR(s.lines));
        ImGui::TextDisabled(
            "%s",
            trf("{}, up to move {}", trn("{} position", "{} positions", read.positions, ui::exactCount(read.positions)),
                read.last_move)
                .c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos(ImVec2(at.x + card, at.y));
        ImGui::Dummy(ImVec2(0, h));
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s",
                        TR("Written for RookStudio from Lichess's named openings (CC0) and kept in the program: each "
                           "is adopted as a copy of your own, and its coverage is measured at once on your "
                           "databases. ← → choose, Enter adopts."));
    ImGui::PopTextWrapPos();
    ImGui::Separator();
    const auto i = static_cast<std::size_t>(std::clamp(n.starter, 0, static_cast<int>(starters.size()) - 1));
    drawNewName(TR(starters[i].title), TR("Adopt it"), true, make);
    ImGui::EndChild();
    if (make) makeNewRepertoire();
}

void App::drawNewEmpty() {
    auto& n   = new_rep_;
    bool make = false;
    ImGui::BeginChild("##nr_empty", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
    heading(TR("An empty repertoire, as before"));
    ImGui::TextDisabled("%s", TR("Its moves come from the star of the Board page's Tree tab, or from the opening "
                                 "report and the catalogue (To the repertoire)."));
    ImGui::SetNextItemWidth(px(260));
    if (n.focus_name || ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    n.focus_name = false;
    if (ImGui::InputTextWithHint("##rep_name", TR("Its name"), rep_name_.data(), rep_name_.size(),
                                 ImGuiInputTextFlags_EnterReturnsTrue))
        make = true;
    ImGui::SameLine();
    for (int s = 0; s < 2; ++s) {
        ImGui::SameLine();
        if (ui::chip(sideName(s), rep_side_ == s, fmt::format("nr_empty_side{}", s).c_str())) rep_side_ = s;
    }
    ImGui::SameLine();
    if (ui::primaryButton(trf("{} · Enter", TR("Create it")).c_str())) make = true;
    ImGui::EndChild();
    if (make) makeNewRepertoire();
}

}  // namespace fcg
