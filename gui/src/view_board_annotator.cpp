// The annotator's tools on the Board (#183, mockup M24, board "Annotator", points 5 to 8), out of view_board.cpp so
// that it stays close to fastchess-gui's: the variations folded and unfolded (one, all, all but the line the cursor is
// on), a diagram marked after a move and drawn small in the notation, a null move played, the game started at a move,
// a variation's moves inserted into the line it leaves. Every change is undone by Ctrl+Z; folding is no change.

#include <algorithm>
#include <string>
#include <vector>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/nags.hpp>
#include <study/score_sheet.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "notation_view.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// A key's name for a hint, or nothing when it has none.
std::string keyHint(const char* id) {
    const auto key = keys::name(id);
    return key.empty() ? std::string() : " · " + key;
}

}  // namespace

void App::annotatorKeys() {
    if (keys::pressedAnywhere("fold_variation")) boardFoldHere();
    if (keys::pressedAnywhere("fold_others")) boardFoldOthers();
    if (keys::pressedAnywhere("diagram")) boardToggleDiagram();
    if (keys::pressedAnywhere("null_move")) boardNullMove();
}

void App::boardFoldVariation(int variation, bool folded) {
    auto& b = board_;
    if (variation < 0 || variation >= static_cast<int>(b.tree.variations.size())) return;
    b.tree.variations[static_cast<std::size_t>(variation)].folded = folded;
    if (!folded) return;
    // The cursor in it goes to the move it replaces, shown just before it: folded, it stays so.
    const auto [line, ply] = outOfFolds(b.tree, b.line, b.ply);
    if (line != b.line || ply != b.ply) {
        showBoardLine(line, ply);
        b.preview.reset();
    }
}

void App::boardFoldHere() {
    auto& b     = board_;
    const int v = cursorVariation(b.tree, b.line, b.ply);
    if (v < 0) {
        boardToast(TR("No variation to fold here"));
        return;
    }
    boardFoldVariation(v, !b.tree.variations[static_cast<std::size_t>(v)].folded);
}

void App::boardFoldAll(bool folded) {
    auto& b = board_;
    foldAll(b.tree, folded);
    if (!folded) return;
    const auto [line, ply] = outOfFolds(b.tree, b.line, b.ply);
    if (line != b.line || ply != b.ply) showBoardLine(line, ply);
}

void App::boardFoldOthers() {
    auto& b = board_;
    if (b.tree.variations.empty()) {
        boardToast(TR("No variation to fold here"));
        return;
    }
    foldAllBut(b.tree, b.ply > 0 ? ownerOf(b.tree, b.line, b.ply - 1) : -1);
}

void App::drawFoldButtons() {
    auto& b = board_;
    if (b.tree.variations.empty()) return;
    struct Choice {
        std::string label;
        const char* tip;
        int what;  // 0 fold all, 1 all but this line, 2 unfold all
    };
    const Choice choices[] = {
        {TR("Fold all"),
         TR("Each variation shows its first move and what it hides. Other programs call it collapsing the "
            "variations."),
         0},
        {TR("All but this line") + keyHint("fold_others"),
         TR("Every variation folded but the line you are on, and those it is in."), 1},
        {TR("Unfold all"), TR("Every variation shown whole. Other programs call it expanding them."), 2},
    };
    const auto act = [&](int what) {
        if (what == 1)
            boardFoldOthers();
        else
            boardFoldAll(what == 0);
    };
    const auto& style  = ImGui::GetStyle();
    const char* label  = TR("Variations");
    const auto key     = keys::name("fold_variation");
    const auto key_tip = key.empty() ? std::string() : trf("{}: the variation you are in · a click on ▸ ▾", key);
    // On one line beside their label when they fit; else in a menu of that label, a click away.
    float row = ImGui::CalcTextSize(label).x;
    for (const auto& c : choices) row += px(4) + ImGui::CalcTextSize(c.label.c_str()).x + style.FramePadding.x * 2;
    if (row > ImGui::GetContentRegionAvail().x) {
        if (ImGui::SmallButton(fmt::format("{} ▾##fold_menu", label).c_str())) ImGui::OpenPopup("##fold_choices");
        if (!key_tip.empty()) ImGui::SetItemTooltip("%s", key_tip.c_str());
        ui::topic(guide::topics::AnnotatorTools);
        if (ImGui::BeginPopup("##fold_choices")) {
            for (const auto& c : choices) {
                if (ImGui::MenuItem(c.label.c_str())) act(c.what);
                ImGui::SetItemTooltip("%s", c.tip);
            }
            ImGui::EndPopup();
        }
        return;
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", label);
    if (!key_tip.empty()) ImGui::SetItemTooltip("%s", key_tip.c_str());
    ui::topic(guide::topics::AnnotatorTools);
    for (const auto& c : choices) {
        ImGui::SameLine(0, px(4));
        if (ImGui::SmallButton(c.label.c_str())) act(c.what);
        ImGui::SetItemTooltip("%s", c.tip);
        ui::topic(guide::topics::AnnotatorTools);
    }
}

void App::boardToggleDiagram() {
    auto& b = board_;
    if (b.ply <= 0) {
        boardToast(TR("A diagram goes after a move: go to one first"));
        return;
    }
    MoveNotes* notes = notesAt(b.tree, b.line, b.ply);
    if (!notes) return;
    auto before   = boardSnapshot();
    const bool on = std::find(notes->nags.begin(), notes->nags.end(), study::DIAGRAM_NAG) == notes->nags.end();
    toggleNag(notes->nags, study::DIAGRAM_NAG);
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
    if (on)
        boardToast(appearance::current().notation_diagrams == appearance::NotationDiagrams::None
                       ? TR("A diagram after this move, for the PDF ($220); the notation draws none (Settings › "
                            "Appearance) · Ctrl+Z")
                       : TR("A diagram after this move ($220 in the PGN) · the same key takes it off"));
    else
        boardToast(TR("No diagram after this move · Ctrl+Z brings it back"));
}

void App::boardNullMove() {
    auto& b = board_;
    if (!sheetBoard()) return;
    const auto board = boardAt(b.game, b.chess960, b.ply);
    if (board.inCheck()) {
        boardToast(TR("No null move in check: the side to move must answer the check"));
        return;
    }
    boardPlay(chess::Move(chess::Move::NULL_MOVE));
    boardToast(
        TR("Null move: the side to move passes, the other plays again to show its threat · Ctrl+Z takes it "
           "back"));
}

void App::boardStartHere(int ply) {
    auto& b = board_;
    if (!sheetBoard()) return;
    if (ply < 1 || ply > static_cast<int>(b.tree.main.moves.size())) {
        boardToast(TR("Only on the game's moves"));
        return;
    }
    auto before = boardSnapshot();
    MoveNotes marks;
    if (!startGameAt(b.tree, b.chess960, ply, &marks)) return;
    b.start_notes.arrows  = std::move(marks.arrows);
    b.start_notes.squares = std::move(marks.squares);
    boardChanged(std::move(before));
    b.preview.reset();
    showBoardLine(-1, 0);
    b.game = lineOf(b.tree, -1);
    boardToast(trn("The game starts here: {} move before it taken away · Ctrl+Z brings it back",
                   "The game starts here: {} moves before it taken away · Ctrl+Z brings them back", ply, ply));
}

void App::boardInsertVariation(int variation) {
    auto& b = board_;
    if (!sheetBoard() || variation < 0 || variation >= static_cast<int>(b.tree.variations.size())) return;
    const int from  = b.tree.variations[static_cast<std::size_t>(variation)].from;
    auto before     = boardSnapshot();
    const auto done = study::insertVariation(b.tree, variation, b.chess960);
    if (!done.line) return;
    boardChanged(std::move(before));
    b.preview.reset();
    b.game = lineOf(b.tree, *done.line);
    showBoardLine(*done.line, from + done.moves);  // the last move inserted
    b.repair_hidden     = false;                   // a move waiting: its repair panel
    const auto inserted = trn("{} move inserted", "{} moves inserted", done.moves, done.moves);
    boardToast(done.waiting > 0 ? inserted + " · " +
                                      trn("the rest replayed: {} move waits", "the rest replayed: {} moves wait",
                                          done.waiting, done.waiting) +
                                      " · " + TR("Ctrl+Z undoes it")
                                : inserted + " · " + TR("the rest replayed") + " · " + TR("Ctrl+Z undoes it"));
}

void App::annotatorMenuItems(int line, int ply) {
    if (!sheetBoard() || ply < 1) return;
    auto& b         = board_;
    const int owner = ownerOf(b.tree, line, ply - 1);
    ImGui::Separator();
    if (owner >= 0 && owner < static_cast<int>(b.tree.variations.size())) {
        const bool game = b.tree.variations[static_cast<std::size_t>(owner)].parent < 0;
        if (ImGui::MenuItem(game ? TR("Insert its moves into the game")
                                 : TR("Insert its moves into the line it "
                                      "leaves")))
            boardInsertVariation(owner);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
            ImGui::SetTooltip("%s", TR("Its moves come before those of the line it leaves, which are replayed after "
                                       "them: a move that no longer fits waits in orange, to be repaired · Ctrl+Z "
                                       "undoes it. Promote keeps the moves it replaces as a variation instead."));
    }
    ImGui::BeginDisabled(owner >= 0);
    if (ImGui::MenuItem(TR("The game starts here"))) boardStartHere(ply);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", owner >= 0 ? TR("Only on the game's moves")
                                           : TR("The moves before it are taken away: the position after it becomes "
                                                "the game's start (SetUp and FEN tags) · Ctrl+Z undoes it"));
}

bool App::variationHead(std::vector<NotationItem>& items, int variation, const chess::Board& at, int depth,
                        float indent, bool letters) {
    const auto& var = board_.tree.variations[static_cast<std::size_t>(variation)];
    const ImU32 col = variationColour(depth);
    // On a line of its own: after a line of its own already (a diagram, a box, the field), nothing to break.
    using Kind = NotationItem::Kind;
    if (!items.empty() && items.back().kind != Kind::Break && items.back().kind != Kind::Diagram &&
        items.back().kind != Kind::Block && items.back().kind != Kind::Field) {
        NotationItem cut;
        cut.kind = NotationItem::Kind::Break;
        items.push_back(std::move(cut));
    }
    NotationItem mark;
    mark.kind   = NotationItem::Kind::Text;
    mark.fold   = var.folded;
    mark.colour = col;
    mark.indent = indent;
    mark.id     = FOLD_IDS + variation;
    items.push_back(std::move(mark));
    if (!var.folded) return false;
    // Folded: its first move, a click away, and what it hides.
    const auto& m = var.moves.front();
    NotationItem number;
    number.kind   = NotationItem::Kind::Number;
    number.text   = std::to_string(at.fullMoveNumber()) + (at.sideToMove() == chess::Color::WHITE ? "." : "…");
    number.colour = col;
    number.indent = indent;
    items.push_back(std::move(number));
    NotationItem first;
    first.text = isNullMove(m.move) ? std::string("—") : m.san.empty() ? moveSan(at, m.move) : m.san;
    if (letters && !isNullMove(m.move)) first.text = localSan(first.text);
    first.id     = (variation + 1) * 100000 + var.from + 1;
    first.colour = col;
    first.indent = indent;
    for (const uint8_t nag : m.notes.nags)
        if (nag >= 1 && nag <= 6) {
            first.mark        = nagText(nag);
            first.mark_colour = nagColour(nag);
        }
    items.push_back(std::move(first));
    // Every folded one's size from one walk of the tree a frame, however many are folded.
    static int sized_frame = -1;
    static std::vector<VariationSize> sizes;
    if (sized_frame != ImGui::GetFrameCount() || sizes.size() != board_.tree.variations.size()) {
        sizes       = variationSizes(board_.tree);
        sized_frame = ImGui::GetFrameCount();
    }
    const auto size = sizes[static_cast<std::size_t>(variation)];
    NotationItem hidden;
    hidden.kind   = NotationItem::Kind::Text;
    hidden.text   = "… (" + trn("{} move", "{} moves", size.moves, size.moves) +
                    (size.variations > 0
                         ? ", " + trn("{} variation inside", "{} variations inside", size.variations, size.variations)
                         : std::string()) +
                    ")";
    hidden.colour = ui::MUTED;
    hidden.indent = indent;
    hidden.id     = FOLD_IDS + variation;  // a click unfolds it
    items.push_back(std::move(hidden));
    return true;
}

bool App::diagramAfter(std::vector<NotationItem>& items, const chess::Board& after, const ReplayMove& move, bool key,
                       int id, float indent) {
    const auto shown = appearance::current().notation_diagrams;
    if (shown == appearance::NotationDiagrams::None) return false;
    const bool marked =
        std::find(move.notes.nags.begin(), move.notes.nags.end(), study::DIAGRAM_NAG) != move.notes.nags.end();
    if (!marked && !(key && shown == appearance::NotationDiagrams::KeyMoments)) return false;
    NotationItem d;
    d.kind                      = NotationItem::Kind::Diagram;
    d.diagram                   = after.getFen();
    d.diagram_atlas             = &atlas_;
    d.id                        = id;
    d.indent                    = indent;
    d.diagram_decor.flipped     = board_.flip;
    d.diagram_decor.eval_white  = -1.0f;
    d.diagram_decor.coordinates = false;
    if (!isNullMove(move.move)) d.diagram_decor.last_move = move.move;
    // The move's arrows and squares, as the PDF draws them.
    for (const auto& a : move.notes.arrows)
        if (a.from >= 0 && a.to >= 0)
            d.diagram_decor.arrows.push_back(
                {chess::Move::make<chess::Move::NORMAL>(chess::Square(a.from), chess::Square(a.to)),
                 markColour(a.colour, false)});
    for (const auto& sq : move.notes.squares)
        if (sq.from >= 0) d.diagram_decor.tints.push_back({chess::Square(sq.from), markColour(sq.colour, true)});
    items.push_back(std::move(d));
    return true;
}

}  // namespace fcg
