// A repertoire's tree on the Openings page (#180, mockup M23, board 4; study/repertoire_tree.hpp): the Tree tab, its
// rows the repertoire's lines, a branch each, the user's move last; ← → fold and unfold a branch, ↑ ↓ choose, Enter
// shows it on the Board, I (or the row's star) marks the user's move important, written as [%imp] in the repertoire's
// PGN, Ctrl+Z taking it back. Beside it, Train from here: the variation through the chosen row N times, its whole
// branch once, or its important moves first, a session of the repertoire's training (repertoire_training_page.hpp)
// whose answers grade the positions as any other's. The Training tab holds the Train card and the same panel; Ctrl+K
// reaches it from a position of the Board's.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner, RenderArrow

#include <study/scan_board.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "repertoire_training_page.hpp"
#include "training.hpp"
#include "training_page.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

ImVec4 colour(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

// The moves of `line` from `from` to `to`, numbered as one reads them ("3.Nc3 Bb4 4.e5", "5…Ba5 6.b4"), in the
// interface's piece letters; those marked in `stars` followed by a star.
std::string movesText(const std::vector<std::string>& line, std::size_t from, std::size_t to = SIZE_MAX,
                      const std::vector<bool>& stars = {}) {
    std::string out;
    to = std::min(to, line.size());
    for (std::size_t i = from; i < to; ++i) {
        if (!out.empty()) out += ' ';
        const auto number = std::to_string(i / 2 + 1);
        if (i % 2 == 0)
            out += number + "." + localSan(line[i]);
        else if (i == from)
            out += number + "…" + localSan(line[i]);
        else
            out += localSan(line[i]);
        if (i - from < stars.size() && stars[i - from]) out += " ★";
    }
    return out;
}

// The last plies of a line, "… 2.d4 d5 3.e5 c5", for a sentence; the whole line when it is short.
std::string lineEnd(const std::vector<std::string>& line, std::size_t plies = 8) {
    if (line.size() <= plies) return movesText(line, 0);
    auto from = line.size() - plies;
    if (from % 2 == 1) ++from;  // from White's move
    return "… " + movesText(line, from);
}

// A row's moves as the tree writes them: its important moves before its last of the user's followed by a star (the
// last has the row's own).
std::string rowText(const study::RepertoireRow& row) {
    const auto line  = row.line();
    const auto* last = row.last();
    std::vector<bool> stars;
    for (const auto& m : row.moves) stars.push_back(m.important && &m != last);
    return movesText(line, row.before.size(), SIZE_MAX, stars);
}

// A row's training, as its column says it: "2 to review", "3 new", "up to date".
std::string trainingText(const study::RowTraining& t, std::size_t positions) {
    if (positions == 0) return {};
    if (t.due > 0 && t.fresh > 0)
        return trf("{} · {}", trn("{} to review", "{} to review", t.due, ui::exactCount(t.due)),
                   trn("{} new", "{} new", t.fresh, ui::exactCount(t.fresh)));
    if (t.due > 0) return trn("{} to review", "{} to review", t.due, ui::exactCount(t.due));
    if (t.fresh > 0) return trn("{} new", "{} new", t.fresh, ui::exactCount(t.fresh));
    return TR("up to date");
}

// A tooltip of a few lines, wrapped at a readable width.
void wrappedTooltip(const std::string& text) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(px(420));
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// The card being drawn ringed in the accent, over its border: the part of the page that has the keys. Drawn in its
// own window, at its end, so that nothing of it covers the ring.
void keysRing(bool on) {
    if (!on) return;
    auto* dl        = ImGui::GetWindowDrawList();
    const auto min  = ImGui::GetWindowPos();
    const auto max  = ImVec2(min.x + ImGui::GetWindowSize().x, min.y + ImGui::GetWindowSize().y);
    const float out = px(2);
    dl->PushClipRect(min, max, false);
    dl->AddRect(ImVec2(min.x + out * 0.5f, min.y + out * 0.5f), ImVec2(max.x - out * 0.5f, max.y - out * 0.5f),
                ui::ACCENT, ImGui::GetStyle().ChildRounding, 0, out);
    dl->PopClipRect();
}

const char* IMPORTANT_TIP =
    N_("An important move comes back more often in the spaced repetition (SRS): it aims at a 95 % chance of "
       "remembering it instead of 90 %, and a mistake on it asks it again the same day. Other programs call it a key "
       "move. Written in the repertoire's PGN as [%imp], which other programs pass over.");

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Its rows

const std::vector<study::RepertoireRow>& App::repertoireRows(std::size_t index) {
    auto& t       = rep_tree_;
    const auto& e = repertoires().entries().at(index);
    if (t.file != e.file || t.revision != e.revision) {
        if (t.file != e.file) {
            t.folded.clear();
            t.chosen.clear();
            t.from       = 0;
            t.panel_keys = false;
        }
        t.file     = e.file;
        t.revision = e.revision;
        t.rows     = study::repertoireRows(repertoires().map(index));
        t.training_of.clear();
        // The row chosen, by its line; else the first.
        t.row      = 0;
        bool found = false;
        for (std::size_t r = 0; r < t.rows.size() && !t.chosen.empty(); ++r) {
            if (t.rows[r].line() != t.chosen) continue;
            t.row = r;
            found = true;
            break;
        }
        if (!found) t.from = 0;
    }
    return t.rows;
}

void App::chooseRepertoireRow(std::size_t row, std::size_t from) {
    auto& t = rep_tree_;
    if (row >= t.rows.size()) return;
    t.row    = row;
    t.from   = std::min(from, t.rows[row].moves.size());
    t.chosen = t.rows[row].line();
    t.scroll = true;
    // Its branches unfolded up to it.
    for (auto p = t.rows[row].parent; p != study::NO_ROW; p = t.rows[p].parent) t.folded.erase(t.rows[p].line());
}

// ---------------------------------------------------------------------------------------------------------------------
// Marks

void App::markRepertoireRow(std::size_t index) {
    auto& t          = rep_tree_;
    const auto& rows = repertoireRows(index);
    if (t.row >= rows.size()) return;
    const auto& row = rows[t.row];
    const auto* m   = row.last();
    if (!m) {
        t.said    = TR("No move of yours in this row: the line ends on your opponent's move.");
        t.said_at = ImGui::GetTime();
        return;
    }
    const auto at        = static_cast<std::size_t>(m - row.moves.data()) + row.before.size();
    const auto line      = row.line();
    const auto shown     = movesText(line, at, at + 1);
    const auto from      = m->from;
    const auto san       = m->san;
    const bool important = !m->important;
    auto& r              = repertoires();
    auto before          = r.entries()[index].lines;
    if (!r.setImportant(index, from, san, important)) return;
    t.undo    = std::pair{index, std::move(before)};
    t.said    = important ? trf("{}: an important move · Ctrl+Z takes it back", shown)
                          : trf("{}: no longer an important move · Ctrl+Z brings it back", shown);
    t.said_at = ImGui::GetTime();
}

void App::undoRepertoireMark() {
    auto& t = rep_tree_;
    if (!t.undo) return;
    if (t.undo->first < repertoires().entries().size()) repertoires().restore(t.undo->first, std::move(t.undo->second));
    t.undo.reset();
    t.said    = TR("The mark is taken back.");
    t.said_at = ImGui::GetTime();
}

// ---------------------------------------------------------------------------------------------------------------------
// Train from here

study::Drill App::repertoireDrill(std::size_t index) {
    const auto& rows = repertoireRows(index);
    const auto& t    = rep_tree_;
    if (t.row >= rows.size()) return {};
    return study::drillFrom(rep_training_->cards(index), rows, t.row, t.from,
                            static_cast<study::DrillWay>(std::clamp(t.way, 0, 2)), t.times);
}

void App::startTrainFromHere(std::size_t index) {
    auto drill = repertoireDrill(index);
    if (drill.cards.empty()) return;
    auto& t          = rep_tree_;
    t.panel_keys     = false;  // back from the session, the tree has the keys
    const auto& row  = t.rows[t.row];
    const auto start = row.lineTo(t.from);
    const auto what  = t.way == 0   ? trf("this variation, {} times", t.times)
                       : t.way == 1 ? std::string(TR("the whole branch, once"))
                                    : std::string(TR("its important moves first"));
    const auto label = start.empty() ? what : trf("from {}: {}", lineEnd(start, 4), what);
    rep_training_->startDrill(index, std::move(drill.cards), label);
}

void App::drawTrainFromHere(std::size_t index, bool keys) {
    auto& t          = rep_tree_;
    const auto& rows = repertoireRows(index);
    if (rows.empty()) {
        ImGui::TextDisabled("%s", TR("Nothing to train from yet: the repertoire has no line."));
        return;
    }
    t.row           = std::min(t.row, rows.size() - 1);
    const auto& row = rows[t.row];
    const auto lock = training_->lock();
    bool start      = false;
    const ui::TopicRegion topic(guide::topics::RepertoireTree);  // in the Training tab too

    // Its keys: ↑ ↓ the way, ← → the times, Enter starts, Escape or Tab back to the tree.
    if (keys && keyboard::plain()) {
        const auto owner = ImGui::GetID("##train_here_keys");
        for (const auto key : {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_LeftArrow, ImGuiKey_RightArrow,
                               ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Escape, ImGuiKey_Tab})
            ImGui::SetKeyOwner(key, owner);
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) t.way = std::min(t.way + 1, 2);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) t.way = std::max(t.way - 1, 0);
        if (t.way == 0 && ImGui::IsKeyPressed(ImGuiKey_RightArrow)) t.times = std::min(t.times + 1, 20);
        if (t.way == 0 && ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) t.times = std::max(t.times - 1, 1);
        if (keyboard::enterPressed() && ImGui::GetFrameCount() > t.keys_from + 1) start = true;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_Tab, false))
            t.panel_keys = false;
    }

    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Train from here"));
    ImGui::PopFont();
    if (ImGui::IsItemHovered())
        wrappedTooltip(
            TR("An exercise from the position chosen in the tree, before a game: graded like the "
               "repertoire's training (spaced repetition, SRS). Other programs call it drilling a line."));
    // What it says of the row chosen, made again when the repertoire, the row or the way changes.
    static struct {
        std::string of;
        std::size_t positions = 0, variation = 0, marked = 0, questions = 0, first = 0;
        std::vector<std::string> line;  // the variation's moves from the start
    } here;
    if (const auto of = fmt::format("{}|{}|{}|{}|{}|{}", t.file.string(), t.revision, t.row, t.from, t.way, t.times);
        of != here.of) {
        const auto& cards = rep_training_->cards(index);
        const auto drill  = repertoireDrill(index);
        here.of           = of;
        here.positions    = study::branchPositions(rows, t.row, t.from).size();
        here.variation    = study::variationPositions(rows, t.row, t.from).size();
        here.line         = study::variationLine(rows, t.row);
        here.marked       = study::drillFrom(cards, rows, t.row, t.from, study::DrillWay::Branch, 1).important;
        here.questions    = drill.cards.size();
        here.first        = drill.important;
    }
    const auto start_line = row.lineTo(t.from);
    const auto positions  = here.positions;
    ImGui::PushTextWrapPos();
    const auto where =
        start_line.empty() ? std::string(TR("From the start")) : trf("From the position after {}", lineEnd(start_line));
    ImGui::TextDisabled("%s", trf("{} ({})", where,
                                  trn("{} position of yours in the branch", "{} positions of yours in the branch",
                                      positions, ui::exactCount(positions)))
                                  .c_str());
    ImGui::PopTextWrapPos();
    if (ImGui::IsItemHovered() && !start_line.empty()) wrappedTooltip(movesText(start_line, 0));

    // The three ways, a card each.
    const auto marked          = here.marked;  // the branch's important positions, whatever the way chosen
    const std::string titles[] = {trf("This variation, {} times", t.times), TR("The whole branch, once"),
                                  TR("Its important moves first")};
    std::string said[3];
    said[0] = here.variation == 0
                  ? std::string(TR("No move of yours from here on this line."))
                  : trf("Locked on {}, your repertoire's first choice where your opponent has several replies: "
                        "{}, {} times in a row.",
                        movesText(here.line, start_line.size()),
                        trn("your {} move", "your {} moves", here.variation, here.variation), t.times);
    said[1] = trf("Each position of the branch where you move, once: {}.",
                  trn("{} position", "{} positions", positions, ui::exactCount(positions)));
    said[2] = marked == 0 ? std::string(TR("None marked in this branch yet: I or the star in the tree marks one."))
                          : trf("The branch's ★ positions first ({}), then the others.", ui::exactCount(marked));
    const float width = ImGui::GetContentRegionAvail().x;
    const float pad   = px(9);
    for (int i = 0; i < 3; ++i) {
        const ui::Id id(i);
        const bool chosen  = t.way == i;
        const auto at      = ImGui::GetCursorScreenPos();
        const float wrap   = width - pad * 2;
        const float said_h = ImGui::CalcTextSize(said[i].c_str(), nullptr, false, wrap).y;
        const float h      = pad * 2 + ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.y + said_h;
        if (ImGui::InvisibleButton("##way", ImVec2(width, h))) {
            t.way        = i;
            t.panel_keys = true;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) start = true;
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(at, ImVec2(at.x + width, at.y + h),
                          chosen ? ui::mix(ui::CARD_BG, ui::ACCENT, 0.18f) : ImGui::GetColorU32(ImGuiCol_FrameBg),
                          px(8));
        if (chosen) dl->AddRect(at, ImVec2(at.x + width, at.y + h), ui::ACCENT, px(8));
        ImGui::SetCursorScreenPos(ImVec2(at.x + pad, at.y + pad));
        ImGui::BeginGroup();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(titles[i].c_str());
        ImGui::PopFont();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + wrap);
        ImGui::TextDisabled("%s", said[i].c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + h + px(5)));
        ImGui::Dummy(ImVec2(0, 0));
    }
    // A variation's times, also ← → while the panel has the keys.
    if (t.way == 0) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Times"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(110));
        if (ImGui::InputInt("##train_here_times", &t.times, 1, 5)) t.times = std::clamp(t.times, 1, 20);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("How many times in a row (← → while Enter starts)"));
    }

    // Start · Enter · 25 questions.
    const auto n = here.questions;
    auto count   = trn("{} question", "{} questions", n, ui::exactCount(n));
    if (t.way == 2 && here.first > 0) count = trf("{}, {} marked first", count, ui::exactCount(here.first));
    const auto label = keys ? trf("Start · Enter · {}", count) : trf("Start · {}", count);
    if (ui::primaryButton(label.c_str(), n > 0 && lock.empty())) start = true;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", !lock.empty() ? lock.c_str()
                                : n == 0      ? TR("No position of yours to ask from here.")
                                : keys        ? TR("On the Board page, as the repertoire's training")
                                              : TR("On the Board page, as the repertoire's training. Tab gives this "
                                                   "panel the keys: Enter starts."));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", keys ? TR("↑ ↓ choose · ← → the times · Enter starts · Esc back to the tree")
                                   : TR("Tab: the keys here, Enter starts"));
    ImGui::TextDisabled("%s", TR("As the repertoire's training: your move asked, your opponent plays your repertoire's "
                                 "moves; Alt+H a hint, Space “I don't know”. An exercise from here counts in the "
                                 "spaced repetition like the others."));
    ImGui::PopTextWrapPos();
    ImGui::Dummy(ImVec2(0, px(4)));
    {
        const ui::Tinted box("##important_moves", ui::MUTED);
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("Important moves"));
        ImGui::PopFont();
        if (ImGui::IsItemHovered()) wrappedTooltip(TR(IMPORTANT_TIP));
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(
            TR("They come back more often: the spaced repetition aims at a 95 % chance of "
               "remembering them instead of 90 %, and a mistake on one asks it again the same day."));
        ImGui::TextDisabled("%s", TR("Also from the Board: Ctrl+K “Train the line from here” on a position of your "
                                     "repertoire, and Train from here after the star of the Tree tab adds a move."));
        ImGui::PopTextWrapPos();
    }
    if (start && n > 0 && lock.empty()) startTrainFromHere(index);
}

void App::drawRepertoireTraining(std::size_t index) {
    const ui::Child body("##rep_training", ImVec2(0, 0));
    auto& t        = rep_tree_;
    const bool had = t.panel_keys;  // the panel's keys from this frame's Tab on only: the same Tab gives them back
    if (!t.panel_keys && keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_Tab, false)) {
        ImGui::SetKeyOwner(ImGuiKey_Tab, ImGui::GetID("##rep_training_keys"));
        t.panel_keys = true;
    }
    // Its training card (#76, mockup M11, board 1), its module's (#107): what is due, the new positions, Start; Enter
    // its own unless Train from here has the keys.
    rep_training_->drawCard(index, !t.panel_keys);
    ImGui::Dummy(ImVec2(0, px(8)));
    const float w = std::min(ImGui::GetContentRegionAvail().x, px(640));
    {
        const ui::Card card("##train_here_card", ImVec2(w, 0));
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            t.panel_keys = true;
        drawTrainFromHere(index, had && t.panel_keys);
        keysRing(t.panel_keys);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The Tree tab

void App::drawRepertoireTree(std::size_t index, bool panel) {
    auto& t          = rep_tree_;
    const auto& e    = repertoires().entries()[index];
    const auto& rows = repertoireRows(index);
    if (rows.empty()) {
        ImGui::TextDisabled("%s", TR("No line yet: the star of the Board page's Tree tab adds a move, the opening "
                                     "report and the catalogue add theirs (To the repertoire)."));
        return;
    }
    t.row          = std::min(t.row, rows.size() - 1);
    const bool had = t.panel_keys;  // the panel's keys from this frame's Tab on only: the same Tab gives them back

    // Each row's training, counted again when the repertoire, the minute or the memories change.
    {
        const auto& memories = rep_training_->memories(index);
        int64_t stamp        = 0;
        for (const auto& [key, m] : memories) stamp += m.card.due + m.card.reps;
        const auto now = epochNow();
        const auto of  = fmt::format("{}|{}|{}|{}", e.revision, now / 60, memories.size(), stamp);
        if (of != t.training_of) {
            t.training    = study::rowsTraining(rows, rep_training_->cards(index), memories, trainingDay(now));
            t.training_of = of;
        }
    }

    // The rows shown: those under a folded row left out.
    std::vector<std::size_t> shown;
    std::vector<std::vector<std::string>> lines(rows.size());
    {
        int hidden = -1;  // the depth of the folded row whose branch is being passed over
        for (std::size_t r = 0; r < rows.size(); ++r) {
            if (hidden >= 0 && rows[r].depth > hidden) continue;
            hidden   = -1;
            lines[r] = rows[r].line();
            shown.push_back(r);
            if (!rows[r].children.empty() && t.folded.count(lines[r])) hidden = rows[r].depth;
        }
    }
    auto at = static_cast<std::size_t>(std::find(shown.begin(), shown.end(), t.row) - shown.begin());
    if (at == shown.size()) {  // under a branch folded since: its folded row
        auto r = t.row;
        while (rows[r].parent != study::NO_ROW && std::find(shown.begin(), shown.end(), r) == shown.end())
            r = rows[r].parent;
        chooseRepertoireRow(r);
        at = static_cast<std::size_t>(std::find(shown.begin(), shown.end(), t.row) - shown.begin());
    }
    const auto toggleFold = [&](std::size_t r) {
        if (rows[r].children.empty()) return;
        if (!t.folded.erase(rows[r].line())) t.folded.insert(rows[r].line());
    };

    // The keys, while the tree has them: ↑ ↓ choose, ← → fold and unfold, Enter the Board, I the mark, Tab the panel.
    bool to_board = false;
    if (!t.panel_keys && keyboard::plain() && !guide_.focused()) {
        const auto owner = ImGui::GetID("##rep_tree_keys");
        for (const auto key :
             {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_PageUp,
              ImGuiKey_PageDown, ImGuiKey_Home, ImGuiKey_End, ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Tab})
            ImGui::SetKeyOwner(key, owner);
        const int step = ImGui::IsKeyPressed(ImGuiKey_DownArrow)  ? 1
                         : ImGui::IsKeyPressed(ImGuiKey_UpArrow)  ? -1
                         : ImGui::IsKeyPressed(ImGuiKey_PageDown) ? 10
                         : ImGui::IsKeyPressed(ImGuiKey_PageUp)   ? -10
                         : ImGui::IsKeyPressed(ImGuiKey_Home)     ? -static_cast<int>(shown.size())
                         : ImGui::IsKeyPressed(ImGuiKey_End)      ? static_cast<int>(shown.size())
                                                                  : 0;
        if (step != 0 && at < shown.size()) {
            const auto next = std::clamp<std::ptrdiff_t>(static_cast<std::ptrdiff_t>(at) + step, 0,
                                                         static_cast<std::ptrdiff_t>(shown.size()) - 1);
            chooseRepertoireRow(shown[static_cast<std::size_t>(next)]);
        }
        const auto& row = rows[t.row];
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) {
            if (!row.children.empty() && !t.folded.count(row.line()))
                toggleFold(t.row);
            else if (row.parent != study::NO_ROW)
                chooseRepertoireRow(row.parent);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) {
            if (t.folded.count(row.line()))
                toggleFold(t.row);
            else if (!row.children.empty())
                chooseRepertoireRow(row.children.front());
        }
        if (keyboard::enterPressed()) to_board = true;
        if (ImGui::IsKeyPressed(ImGuiKey_I, false)) markRepertoireRow(index);
        if (panel && ImGui::IsKeyPressed(ImGuiKey_Tab, false)) t.panel_keys = true;
    }

    // The tree, Train from here beside it (under it when the page is narrow).
    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float avail_h = ImGui::GetContentRegionAvail().y;
    const float gap     = px(14);
    const bool beside   = panel && avail_w > px(860);
    const float panel_w = beside ? std::clamp(avail_w * 0.38f, px(330), px(440)) : 0.0f;
    const float tree_h  = panel && !beside ? std::max(px(220), avail_h * 0.5f) : std::max(px(220), avail_h);
    {
        const ui::Card card("##rep_tree", ImVec2(beside ? avail_w - panel_w - gap : 0, tree_h));
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            t.panel_keys = false;
        // Under the rows: what was marked, the keys, how a mark is written; as high as they wrap.
        const bool said = !t.said.empty() && ImGui::GetTime() - t.said_at < 8;
        const char* keys =
            TR("← → fold and unfold a branch · ↑ ↓ choose · Enter shows it on the Board · I marks "
               "your move important · Tab: Train from here");
        const char* written =
            TR("A mark is written in the repertoire's PGN as a command of the move's comment, "
               "[%imp], which other programs pass over.");
        const float wrap_w   = ImGui::GetContentRegionAvail().x;
        const auto& style    = ImGui::GetStyle();
        const float under_h  = ImGui::CalcTextSize(keys, nullptr, false, wrap_w).y +
                               ImGui::CalcTextSize(written, nullptr, false, wrap_w).y + style.ItemSpacing.y * 3 +
                               (said ? ImGui::GetFrameHeightWithSpacing() : 0.0f);
        const float table_h  = std::max(px(120), ImGui::GetContentRegionAvail().y - under_h);
        constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
        std::optional<std::size_t> clicked_star, double_clicked, novelties;
        if (const ui::Table table("##rep_tree_rows", 4, flags, ImVec2(0, table_h)); table) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("##star", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFrameHeight());
            ImGui::TableSetupColumn(TR("Line · your move last"), ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR("Positions"), ImGuiTableColumnFlags_WidthFixed, px(76));
            ImGui::TableSetupColumn(TR("Training"), ImGuiTableColumnFlags_WidthFixed, px(150));
            // The headers, each with its tooltip.
            ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
            const char* tips[] = {
                TR(IMPORTANT_TIP),
                TR("A row runs from where your opponent has several replies ready along the moves that follow alone, "
                   "and ends on your move; its branches are under it. ← → fold and unfold a branch."),
                TR("Your positions in the branch: those where it is your move, each once"),
                TR("Spaced repetition (SRS): the positions of the branch due today, and those never trained")};
            for (int c = 0; c < 4; ++c) {
                ImGui::TableSetColumnIndex(c);
                ImGui::TableHeader(ImGui::TableGetColumnName(c));
                if (ImGui::IsItemHovered()) wrappedTooltip(tips[c]);
            }
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(shown.size()));
            if (t.scroll && at < shown.size()) clipper.IncludeItemByIndex(static_cast<int>(at));
            while (clipper.Step()) {
                for (int k = clipper.DisplayStart; k < clipper.DisplayEnd; ++k) {
                    const auto r    = shown[static_cast<std::size_t>(k)];
                    const auto& row = rows[r];
                    const ui::Id id(static_cast<int>(r));
                    ImGui::TableNextRow();
                    // The row, the whole of it a target: a click chooses it, a double click shows it on the Board.
                    ImGui::TableSetColumnIndex(1);
                    const auto cell   = ImGui::GetCursorScreenPos();  // the column's: the row's target spans them all
                    const bool chosen = r == t.row;
                    if (ImGui::Selectable("##row", chosen,
                                          ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap |
                                              ImGuiSelectableFlags_AllowDoubleClick)) {
                        chooseRepertoireRow(r);
                        t.panel_keys = false;
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) double_clicked = r;
                    }
                    if (chosen && t.scroll) {
                        ImGui::SetScrollHereY(0.35f);
                        t.scroll = false;
                    }
                    if (ImGui::IsItemHovered() && !row.moves.empty())
                        ImGui::SetTooltip("%s", trf("{}\n{}\n{}", movesText(lines[r], 0),
                                                    TR("Enter or a double click shows it on the Board"),
                                                    TR("The right button: look for novelties in its branch"))
                                                    .c_str());
                    // Its branch's novelties (#179): the good moves your databases have rarely seen, searched.
                    if (ImGui::BeginPopupContextItem("##row_menu")) {
                        if (ImGui::MenuItem(TR("Look for novelties in this branch"))) novelties = r;
                        ImGui::EndPopup();
                    }
                    // Its indent, the arrow that folds it, its moves.
                    const auto min    = ImVec2(cell.x, ImGui::GetItemRectMin().y);
                    const float h     = ImGui::GetTextLineHeight();
                    const float x     = min.x + px(18) * static_cast<float>(row.depth);
                    const bool folded = !row.children.empty() && t.folded.count(lines[r]);
                    ImGui::SetCursorScreenPos(ImVec2(x, min.y));
                    if (!row.children.empty()) {
                        if (ImGui::InvisibleButton("##fold", ImVec2(h, h))) toggleFold(r);
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("%s", folded ? TR("Unfold the branch (→)") : TR("Fold the branch (←)"));
                        ImGui::RenderArrow(ImGui::GetWindowDrawList(), ImVec2(x + h * 0.15f, min.y + h * 0.1f),
                                           ImGui::GetColorU32(ImGuiCol_TextDisabled),
                                           folded ? ImGuiDir_Right : ImGuiDir_Down, 0.7f);
                        ImGui::SameLine(0, px(2));
                    } else {
                        ImGui::Dummy(ImVec2(h, h));
                        ImGui::SameLine(0, px(2));
                    }
                    const auto text = rowText(row);
                    if (row.gap) {
                        ImGui::TextColored(colour(ui::WARN), "%s", text.c_str());
                        ImGui::SameLine();
                        ImGui::TextDisabled("%s", TR("· no move of yours"));
                    } else {
                        ImGui::TextColored(chosen ? colour(ui::ACCENT) : ImGui::GetStyleColorVec4(ImGuiCol_Text), "%s",
                                           text.c_str());
                    }
                    if (row.joins && row.joined < rows.size()) {
                        // The row whose branch it joins, by its moves up to the position.
                        ImGui::SameLine();
                        const auto& there = rows[row.joined];
                        ImGui::TextDisabled(
                            "%s", trf("→ as {}", movesText(there.lineTo(row.joined_at), there.before.size())).c_str());
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("%s", trf("The same position as after {}: its branch goes on there.",
                                                        movesText(there.lineTo(row.joined_at), 0))
                                                        .c_str());
                    }
                    if (folded) {
                        ImGui::SameLine();
                        ImGui::TextDisabled(
                            "%s",
                            trn("· {} branch", "· {} branches", row.children.size(), row.children.size()).c_str());
                    }
                    // Its star: the user's last move of the row, marked important or not.
                    ImGui::TableSetColumnIndex(0);
                    if (const auto* m = row.last()) {
                        const auto pos = ImGui::GetCursorScreenPos();
                        if (ImGui::InvisibleButton("##star", ImVec2(h, h))) clicked_star = r;
                        const bool over = ImGui::IsItemHovered();
                        ui::drawIcon(ImGui::GetWindowDrawList(), ui::Icon::Star,
                                     ImVec2(pos.x + h * 0.5f, pos.y + h * 0.5f), h,
                                     m->important ? ui::WARN
                                     : over       ? ImGui::GetColorU32(ImGuiCol_Text)
                                                  : ui::mix(ui::CARD_BG, ui::MUTED, 0.55f));
                        if (over)
                            wrappedTooltip(m->important
                                               ? TR("An important move: a click (or I) takes the mark off.")
                                               : trf("{} {}", TR("Mark this move important (I)."), TR(IMPORTANT_TIP)));
                    }
                    ImGui::TableSetColumnIndex(2);
                    if (row.positions > 0) {
                        const auto n = ui::exactCount(row.positions);
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x -
                                             ImGui::CalcTextSize(n.c_str()).x);
                        ImGui::TextDisabled("%s", n.c_str());
                    }
                    ImGui::TableSetColumnIndex(3);
                    if (r < t.training.size()) {
                        const auto& tr = t.training[r];
                        const auto txt = trainingText(tr, row.positions);
                        if (tr.due > 0)
                            ImGui::TextColored(colour(ui::ACCENT), "%s", txt.c_str());
                        else
                            ImGui::TextDisabled("%s", txt.c_str());
                    }
                }
            }
        }
        if (clicked_star) {
            chooseRepertoireRow(*clicked_star);
            t.scroll = false;
            markRepertoireRow(index);
        }
        if (double_clicked) to_board = true;
        if (novelties) {
            chooseRepertoireRow(*novelties);
            (void)openNoveltiesFromBranch(index);
        }
        // What was marked, Undo; the keys.
        ImGui::PushTextWrapPos();
        if (said) {
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(colour(ui::ACCENT), "%s", t.said.c_str());
            if (t.undo) {
                ImGui::SameLine();
                if (ImGui::SmallButton(TR("Undo"))) undoRepertoireMark();
            }
        }
        ImGui::TextDisabled("%s", keys);
        ImGui::TextDisabled("%s", written);
        ImGui::PopTextWrapPos();
        keysRing(panel && !t.panel_keys);
    }
    if (to_board && t.row < rows.size()) showLineOnBoard(rows[t.row].line(), e.name);
    if (!panel) return;
    if (beside) ImGui::SameLine(0, gap);
    {
        const ui::Child column("##train_here_column", ImVec2(beside ? panel_w : 0, 0));
        {
            const ui::Card card("##train_here", ImVec2(0, 0));
            if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                t.panel_keys = true;
            drawTrainFromHere(index, had && t.panel_keys);
            keysRing(t.panel_keys);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// From the Board, and Ctrl+K

std::optional<std::pair<std::size_t, uint64_t>> App::boardRepertoirePosition() {
    const auto path = boardPath();
    if (!path) return std::nullopt;
    chess::Board board;
    for (const auto& m : *path) board.makeMove<false>(m);
    study::ScanBoard scan;
    if (!scan.set(board)) return std::nullopt;
    auto& r          = repertoires();
    const int active = r.active();
    if (active >= 0 && r.map(static_cast<std::size_t>(active)).at(scan.key()))
        return std::pair{static_cast<std::size_t>(active), scan.key()};
    for (std::size_t i = 0; i < r.entries().size(); ++i)
        if (r.map(i).at(scan.key())) return std::pair{i, scan.key()};
    return std::nullopt;
}

bool App::trainFromBoard(int way) {
    const auto at = boardRepertoirePosition();
    return at && showRepertoireTreeAt(at->first, at->second, way);
}

bool App::showRepertoireTreeAt(std::size_t index, uint64_t key, std::optional<int> way) {
    auto& r = repertoires();
    if (index >= r.entries().size()) return false;
    const auto& rows = repertoireRows(index);
    const auto place = study::rowAt(rows, key);
    if (!place) return false;
    if (r.active() != static_cast<int>(index)) {
        r.setActive(static_cast<int>(index));
        coverage_of_.clear();
    }
    page_          = Page::Openings;
    openings_part_ = OpeningsPart::Repertoires;
    new_rep_.open  = false;
    rep_tab_       = RepertoireTab::Tree;
    chooseRepertoireRow(place->first, place->second);
    rep_tree_.panel_keys = way.has_value();
    rep_tree_.keys_from  = ImGui::GetFrameCount();
    if (way) rep_tree_.way = std::clamp(*way, 0, 2);
    return true;
}

std::optional<App::BoardRepertoireMove> App::boardRepertoireMove() {
    auto& r         = repertoires();
    const auto path = boardPath();
    if (!path || path->empty() || r.active() < 0) return std::nullopt;
    const auto index = static_cast<std::size_t>(r.active());
    chess::Board before;
    for (std::size_t i = 0; i + 1 < path->size(); ++i) before.makeMove<false>((*path)[i]);
    if (before.sideToMove() != r.entries()[index].side) return std::nullopt;
    study::ScanBoard scan;
    if (!scan.set(before)) return std::nullopt;
    const auto* pos = r.map(index).at(scan.key());
    if (!pos) return std::nullopt;
    const auto san = chess::uci::moveToSan(before, path->back());
    for (const auto& m : pos->moves)
        if (m.san == san) return BoardRepertoireMove{index, scan.key(), san, m.important};
    return std::nullopt;
}

void App::addRepertoireTreeCommands(const PaletteAdd& add) {
    auto& r = repertoires();
    // From the Board's position, in a repertoire: Train from here at it; the user's move that leads there marked.
    if (page_ == Page::Board && chessBoard()) {
        if (boardRepertoirePosition()) {
            add(TR("Train the line from here"), TR("Openings"), [this] { trainFromBoard(0); });
            add(TR("Train the whole branch from here"), TR("Openings"), [this] { trainFromBoard(1); });
            add(TR("Train the important moves first, from here"), TR("Openings"), [this] { trainFromBoard(2); });
        }
        if (const auto m = boardRepertoireMove()) {
            add(m->important ? TR("My move is no longer important") : TR("Mark my move important"), TR("Openings"),
                [this, m = *m] {
                    auto& shelf = repertoires();
                    auto before = shelf.entries()[m.repertoire].lines;
                    if (!shelf.setImportant(m.repertoire, m.from, m.san, !m.important)) return;
                    rep_tree_.undo    = std::pair{m.repertoire, std::move(before)};
                    rep_tree_.said    = !m.important ? trf("{}: an important move", localSan(m.san))
                                                     : trf("{}: no longer an important move", localSan(m.san));
                    rep_tree_.said_at = ImGui::GetTime();
                    boardToast(trf("{} · “{}”", rep_tree_.said, shelf.entries()[m.repertoire].name));
                });
        }
    }
    // The Openings page's repertoire: its tabs; from the row chosen in its tree.
    if (page_ != Page::Openings || openings_part_ != OpeningsPart::Repertoires || new_rep_.open || r.active() < 0)
        return;
    const auto index = static_cast<std::size_t>(r.active());
    add(TR("The repertoire's tree"), TR("Openings"), [this] { rep_tab_ = RepertoireTab::Tree; });
    add(TR("The repertoire's coverage"), TR("Openings"), [this] { rep_tab_ = RepertoireTab::Coverage; });
    add(TR("The repertoire's training"), TR("Openings"), [this] { rep_tab_ = RepertoireTab::Training; });
    const auto& rows = repertoireRows(index);
    if (rows.empty()) return;
    const auto ways = [this](int way) {
        return [this, way] {
            if (rep_tab_ == RepertoireTab::Coverage || rep_tab_ == RepertoireTab::Lines) rep_tab_ = RepertoireTab::Tree;
            rep_tree_.way        = way;
            rep_tree_.panel_keys = true;
            rep_tree_.keys_from  = ImGui::GetFrameCount();
        };
    };
    add(TR("Train the line from here"), TR("Openings"), ways(0));
    add(TR("Train the whole branch from here"), TR("Openings"), ways(1));
    add(TR("Train the important moves first, from here"), TR("Openings"), ways(2));
    const auto row = std::min(rep_tree_.row, rows.size() - 1);
    if (const auto* m = rows[row].last())
        add(m->important ? TR("My move is no longer important · I") : TR("Mark my move important · I"), TR("Openings"),
            [this, index] {
                rep_tab_ = RepertoireTab::Tree;
                markRepertoireRow(index);
            });
}

}  // namespace fcg
