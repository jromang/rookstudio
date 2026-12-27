// A game into a repertoire in one gesture (#178, mockup M23, board 5; study/repertoire_games.hpp): Alt+R on the Board
// page opens a panel above its tabs, in the page. In: the active repertoire, or another one, or a new one for a side;
// up to: the move where the game leaves the databases' theory (the first move their trees play in fewer than 10
// games), − and + to change it; what it adds, said before: the side's moves become the user's, the opponent's the
// replies prepared, and where the user has another move already, theirs stays and the game's is not taken. Enter adds
// it, Ctrl+Z (or Undo) takes it back while the panel shows, Escape closes it. A notation move's right button opens it
// up to that move; Ctrl+K "Add the game to the repertoire".

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

ImVec4 colour(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

// The moves of `sans` from `from` to `to`, numbered as one reads them ("6.Be2 cxd4 7.cxd4", "6…cxd4"), in the
// interface's piece letters.
std::string movesText(const std::vector<std::string>& sans, std::size_t from, std::size_t to) {
    std::string out;
    to = std::min(to, sans.size());
    for (std::size_t i = from; i < to; ++i) {
        if (!out.empty()) out += ' ';
        const auto number = std::to_string(i / 2 + 1);
        if (i % 2 == 0)
            out += number + "." + localSan(sans[i]);
        else if (i == from)
            out += number + "…" + localSan(sans[i]);
        else
            out += localSan(sans[i]);
    }
    return out;
}

// A move numbered alone: "8.Nc3", "6…cxd4".
std::string moveText(std::size_t ply, const std::string& san) {
    return std::to_string(ply / 2 + 1) + (ply % 2 == 0 ? "." : "…") + localSan(san);
}

// "6…cxd4", "6…cxd4 and 7…Nh6", "a, b and c": a few items in a sentence.
std::string listed(const std::vector<std::string>& items) {
    if (items.empty()) return {};
    if (items.size() == 1) return items[0];
    std::string head;
    for (std::size_t i = 0; i + 1 < items.size(); ++i) head += (i ? ", " : "") + items[i];
    return trf("{} and {}", head, items.back());
}

std::string lower(std::string text) {
    for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

}  // namespace

void App::openToRepertoire(std::optional<std::size_t> upto) {
    if (!chessBoard() || variantRefuses(VariantOff::Tree)) return;  // a repertoire is chess's (#215)
    const auto& b = board_;
    if (!boardPath() || b.game.moves.empty()) {
        boardToast(b.game.moves.empty() ? TR("No move to put into a repertoire yet")
                                        : TR("Only a game from the standard start goes into a repertoire"));
        return;
    }
    auto& t  = to_rep_;
    t        = ToRepertoire{};
    t.open   = true;
    t.opened = ImGui::GetFrameCount();
    chess::Board board;
    for (const auto& m : b.game.moves) {
        t.game.push_back(m.move);
        t.sans.push_back(chess::uci::moveToSan(board, m.move));
        board.makeMove<false>(m.move);
    }
    const auto white = b.tree.main.header("White"), black = b.tree.main.header("Black");
    if (!white.empty() && white != "?" && !black.empty() && black != "?")
        t.title = fmt::format("{} – {}", white, black);
    t.upto_chosen = upto.has_value();
    t.upto        = std::min(upto.value_or(20), t.game.size());
    // The repertoire: the active one, unless the user played the game with the other side (Settings › Your names):
    // then their first one of that side, or a new one.
    auto& r = repertoires();
    std::optional<chess::Color> side;
    for (const auto& name : userNames()) {
        if (lower(name.name) == lower(white)) side = chess::Color::WHITE;
        if (lower(name.name) == lower(black)) side = chess::Color::BLACK;
    }
    t.repertoire = r.active();
    if (side && (t.repertoire < 0 || r.entries()[static_cast<std::size_t>(t.repertoire)].side != *side)) {
        t.repertoire = *side == chess::Color::WHITE ? NEW_WHITE : NEW_BLACK;
        for (std::size_t i = 0; i < r.entries().size(); ++i)
            if (r.entries()[i].side == *side) {
                t.repertoire = static_cast<int>(i);
                break;
            }
    }
    if (t.repertoire == -1) t.repertoire = NEW_WHITE;
    page_ = Page::Board;
}

void App::addToRepertoire() {
    auto& t = to_rep_;
    if (!t.open || t.plan.empty()) return;
    auto& r           = repertoires();
    const bool made   = t.repertoire < 0;
    const auto side   = t.repertoire == NEW_BLACK ? chess::Color::BLACK : chess::Color::WHITE;
    std::size_t index = 0;
    try {
        index = made ? r.create(side == chess::Color::WHITE ? "White" : "Black", side)
                     : static_cast<std::size_t>(t.repertoire);
    } catch (const std::exception& e) {
        t.said = trf("The repertoire could not be made: {}", e.what());
        return;
    }
    if (index >= r.entries().size()) return;
    auto before      = r.entries()[index].lines;
    const auto plan  = t.plan;
    const auto added = r.addGame(index, t.game, plan);
    if (made) t.repertoire = static_cast<int>(index);
    t.plan_of.clear();
    if (added == 0) {
        t.said = TR("Nothing was added.");
        return;
    }
    t.undo = ToRepertoire::Undo{index, std::move(before), made};
    t.said = trf("{} added to “{}” · Ctrl+Z takes it back",
                 movesText(t.sans, plan.moves.front().ply, plan.moves.back().ply + 1), r.entries()[index].name);
}

void App::undoToRepertoire() {
    auto& t = to_rep_;
    if (!t.undo) return;
    auto undo = std::move(*t.undo);
    t.undo.reset();
    auto& r = repertoires();
    if (undo.index >= r.entries().size()) return;
    const auto name = r.entries()[undo.index].name;
    if (undo.made) {
        if (r.remove(undo.index)) {
            repertoireRemoved(undo.index);
            t.repertoire = r.active() >= 0 ? r.active() : NEW_WHITE;
            t.said       = trf("Taken back: “{}” is taken away.", name);
            t.plan_of.clear();
            return;
        }
    }
    r.restore(undo.index, std::move(undo.lines));
    t.said = trf("Taken back: “{}” is as it was.", name);
    t.plan_of.clear();
}

void App::drawToRepertoire() {
    auto& t = to_rep_;
    if (!t.open) return;
    auto& r       = repertoires();
    const auto& b = board_;
    // The line shown changed (another game opened, a move played): the panel follows it.
    {
        bool same = b.game.moves.size() == t.game.size();
        for (std::size_t i = 0; same && i < t.game.size(); ++i) same = b.game.moves[i].move == t.game[i];
        if (!same) {
            const auto keep = t.upto_chosen ? std::optional(t.upto) : std::nullopt;
            openToRepertoire(keep);
            if (!t.open) return;
        }
    }
    if (t.repertoire >= static_cast<int>(r.entries().size())) t.repertoire = r.active() >= 0 ? r.active() : NEW_WHITE;

    // Where the game leaves the theory of the databases the coverage is measured on (their opening trees).
    {
        auto& s = shelf();
        std::vector<study::TreeBase> bases;
        std::vector<std::string> names;
        std::string of = fmt::format("{}", t.game.size());
        for (const auto& m : t.sans) of += m;
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].source || coverage_left_.count(s.entries()[i].folder)) continue;
            if (const auto source = s.treeSource(i); source && source->tree) {
                bases.push_back({source->snapshot, source->tree});
                names.push_back(source->name);
                of += fmt::format("|{}:{}", s.entries()[i].folder.string(), source->snapshot->generation());
            }
        }
        if (of != t.theory_of) {
            t.theory_of    = of;
            t.theory_known = false;
            t.theory.reset();
            if (bases.empty()) {
                t.theory_known = true;
                t.theory_said  = TR("no database has its opening tree: up to move 10");
                if (!t.upto_chosen) t.upto = std::min<std::size_t>(20, t.game.size());
                to_rep_theory_job_.drop();
            } else {
                t.theory_said =
                    trf("the first move played in fewer than {} games of {}", study::THEORY_GAMES, listed(names));
                to_rep_theory_job_.start(
                    [bases, game = t.game] { return study::theoryEnd(study::treeMoves(bases), game); });
            }
        }
        if (to_rep_theory_job_.ready()) {
            try {
                t.theory = to_rep_theory_job_.take();
            } catch (const std::exception& e) {
                t.theory.reset();
                t.theory_said = trf("your databases' trees could not be read ({}): up to move 10", e.what());
            }
            t.theory_known = true;
            if (!t.upto_chosen)
                t.upto = t.theory ? std::min(*t.theory + 1, t.game.size()) : std::min<std::size_t>(20, t.game.size());
        }
    }

    // The keys, while no field has them: Escape closes, Enter adds, − and + one move fewer or more.
    const bool own_keys = keyboard::plain() && t.opened != ImGui::GetFrameCount();
    if (own_keys && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        t.open = false;
        return;
    }
    const auto step = [&](int by) {
        const auto next = static_cast<long long>(t.upto) + by;
        if (next < 1 || next > static_cast<long long>(t.game.size())) return;
        t.upto        = static_cast<std::size_t>(next);
        t.upto_chosen = true;
    };
    if (own_keys) {
        for (const ImWchar c : ImGui::GetIO().InputQueueCharacters) {
            if (c == '-') step(-1);
            if (c == '+') step(1);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract)) step(-1);
        if (ImGui::IsKeyPressed(ImGuiKey_KeypadAdd)) step(1);
    }

    // What it adds, planned again when the repertoire, its lines or the move change.
    const bool made_new = t.repertoire < 0;
    const auto side     = made_new ? (t.repertoire == NEW_BLACK ? chess::Color::BLACK : chess::Color::WHITE)
                                   : r.entries()[static_cast<std::size_t>(t.repertoire)].side;
    const auto plan_of =
        made_new ? fmt::format("new{}|{}", t.repertoire, t.upto)
                 : fmt::format("{}|{}|{}", r.entries()[static_cast<std::size_t>(t.repertoire)].file.string(),
                               r.entries()[static_cast<std::size_t>(t.repertoire)].revision, t.upto);
    if (plan_of != t.plan_of) {
        t.plan_of = plan_of;
        t.plan    = made_new ? study::planAddition(study::Repertoire(GameTree{}, side), t.game, t.upto)
                             : study::planAddition(r.map(static_cast<std::size_t>(t.repertoire)), t.game, t.upto);
    }
    const auto& plan = t.plan;
    if (own_keys && keyboard::enterPressed() && !plan.empty()) addToRepertoire();

    const ui::TopicRegion topic(guide::topics::ToRepertoire);
    const ui::Card card("##to_repertoire");
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
    // Its title, and ✕ at the right.
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(trf("To the repertoire · {}", keys::name("to_repertoire")).c_str());
    ImGui::PopFont();
    ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ImGui::GetFrameHeight()));
    if (ui::iconOnlyButton("##to_rep_close", ui::Icon::Close, TR("Close · Esc"))) {
        t.open = false;
        ImGui::PopTextWrapPos();
        return;
    }
    // The game: its players, its moves up to a little after the last one taken.
    {
        const auto shown = std::min(t.game.size(), std::max<std::size_t>(t.upto + 4, 16));
        auto moves       = movesText(t.sans, 0, shown) + (shown < t.game.size() ? " …" : "");
        ImGui::TextDisabled(
            "%s", (t.title.empty() ? trf("The game shown: {}", moves) : trf("{}, the game shown: {}", t.title, moves))
                      .c_str());
    }

    // Repertoire: the one it goes into (not "In": the opening report's share columns have that word); up to: the
    // move, − +.
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Repertoire"));
    ImGui::SameLine();
    const auto name_of = [&](int i) -> std::string {
        if (i == NEW_WHITE) return TR("A new repertoire for White");
        if (i == NEW_BLACK) return TR("A new repertoire for Black");
        const auto& e = r.entries()[static_cast<std::size_t>(i)];
        return fmt::format("{} · {}", e.side == chess::Color::WHITE ? TR("White") : TR("Black"), e.name);
    };
    ImGui::SetNextItemWidth(std::min(px(240), ImGui::GetContentRegionAvail().x));
    if (ImGui::BeginCombo("##to_rep_in", name_of(t.repertoire).c_str())) {
        for (int i = 0; i < static_cast<int>(r.entries().size()); ++i)
            if (ImGui::Selectable(fmt::format("{}##rep{}", name_of(i), i).c_str(), t.repertoire == i)) t.repertoire = i;
        for (const int i : {NEW_WHITE, NEW_BLACK})
            if (ImGui::Selectable(name_of(i).c_str(), t.repertoire == i)) t.repertoire = i;
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The repertoire it goes into: the active one at first, or one of the side you "
                                   "played in the game (Settings › Your names)."));
    const auto upto_text = t.upto == 0 ? std::string(TR("the start")) : moveText(t.upto - 1, t.sans[t.upto - 1]);
    const float upto_w   = ImGui::CalcTextSize(TR("up to")).x + ImGui::CalcTextSize(upto_text.c_str()).x +
                           ImGui::GetFrameHeight() * 2 + px(40);
    ui::sameLineOrWrap(upto_w);
    ImGui::TextDisabled("%s", TR("up to"));
    ImGui::SameLine();
    ImGui::TextUnformatted(upto_text.c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", t.upto_chosen ? TR("The last move put into the repertoire, chosen by you.")
                                              : TR("The last move put into the repertoire: at first, the move where "
                                                   "the game leaves your databases' theory."));
    ImGui::SameLine();
    if (ImGui::SmallButton("−##to_rep_less")) step(-1);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("One move fewer (−)"));
    ImGui::SameLine();
    if (ImGui::SmallButton("+##to_rep_more")) step(1);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("One move more (+)"));

    // The preview: what it adds, and what it leaves.
    {
        const ui::Tinted preview("##to_rep_preview", ui::ACCENT, ui::Tint{0.08f, 0.0f, true, ImVec2(12, 10)});
        ImGui::PushTextWrapPos(0.0f);  // at its own edge
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("Preview"));
        ImGui::PopFont();
        if (!t.theory_known && !t.upto_chosen) {
            ImGui::TextDisabled("%s", TR("Finding where the game leaves your databases' theory…"));
        } else if (plan.empty()) {
            if (!plan.kept) ImGui::TextWrapped("%s", TR("Nothing new: your lines have these moves already."));
        } else {
            std::vector<std::string> own;
            for (const auto& m : plan.moves)
                if (m.own) own.push_back(moveText(m.ply, m.san));
            const auto replies = plan.moves.size() - own.size();
            std::vector<std::string> parts;
            parts.push_back(trn("{} more position", "{} more positions", static_cast<int>(plan.positions),
                                ui::exactCount(plan.positions)));
            if (own.size() == 1)
                parts.push_back(trf("your move {}", own[0]));
            else if (own.size() > 1 && own.size() <= 4)
                parts.push_back(trf("your moves {}", listed(own)));
            else if (own.size() > 4)
                parts.push_back(trn("{} move of yours", "{} moves of yours", static_cast<int>(own.size()), own.size()));
            if (replies > 0)
                parts.push_back(trn("{} reply prepared", "{} replies prepared", static_cast<int>(replies),
                                    ui::exactCount(replies)));
            std::string said;
            for (const auto& p : parts) said += (said.empty() ? "" : ", ") + p;
            ImGui::TextWrapped(
                "%s",
                trf("{}: {}.", movesText(t.sans, plan.moves.front().ply, plan.moves.back().ply + 1), said).c_str());
            if (plan.ends_on_reply)
                ImGui::TextColored(colour(ui::WARN), "%s",
                                   trf("Your move after {} is still missing: a gap.",
                                       moveText(plan.moves.back().ply, plan.moves.back().san))
                                       .c_str());
        }
        if (plan.kept) {
            std::vector<std::string> yours;
            for (const auto& y : plan.kept->yours) yours.push_back(moveText(plan.kept->ply, y));
            ImGui::TextColored(colour(ui::WARN), "%s",
                               trf("At {}, you play {}: yours stays, and the game's move and those after it are not "
                                   "taken.",
                                   moveText(plan.kept->ply, plan.kept->game_move), listed(yours))
                                   .c_str());
        }
        ImGui::TextDisabled(
            "%s", trf("The moves of the repertoire's side ({}) become yours; the opponent's, replies you prepare. "
                      "Where you already have another move, yours stays and the game's is not taken: it is said here.",
                      side == chess::Color::WHITE ? TR("White") : TR("Black"))
                      .c_str());
        ImGui::PopTextWrapPos();
    }

    // Add · Enter, and what takes it back.
    if (ui::primaryButton(trf("Add · {}", TR("Enter")).c_str(), !plan.empty())) addToRepertoire();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", made_new ? TR("Makes the repertoire with these moves; Ctrl+Z takes it away")
                                         : TR("Adds these moves to the repertoire's PGN; Ctrl+Z takes them back"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", trf("Ctrl+Z takes it back · at first up to the move where the game leaves your "
                                  "databases' theory: {}",
                                  t.theory_said)
                                  .c_str());
    if (!t.said.empty()) {
        ImGui::TextColored(colour(ui::ACCENT), "%s", t.said.c_str());
        if (t.undo) {
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Undo"))) undoToRepertoire();
        }
    }
    ImGui::PopTextWrapPos();
}

}  // namespace fcg
