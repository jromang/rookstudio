// The author's questions on the Board (#130, mockup M27, Course, point 8), out of view_board.cpp so that it stays
// close to fastchess-gui's: a question asked at a move of the game (the move to find), from the notation's right click
// or Ctrl+K, edited in a box under the notation; written in the move's comment as [%rs question …] (study's
// course.hpp), which another program keeps in the comment. Every change is undone by Ctrl+Z, as the other notes'.

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/course.hpp>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

template <std::size_t N>
void copyTo(std::array<char, N>& to, const std::string& text) {
    to.fill(0);
    std::memcpy(to.data(), text.data(), std::min(text.size(), N - 1));
}

// The rows of the box: its title, the four fields, its keys.
constexpr int EDITOR_ROWS = 6;

}  // namespace

void App::questionMenuItem(int ply) {
    if (!sheetBoard() || ply < 1 || ply > static_cast<int>(board_.tree.main.moves.size())) return;
    const bool has = study::questionOf(board_.tree.main.moves[static_cast<std::size_t>(ply - 1)].notes).has_value();
    if (ImGui::MenuItem(has ? TR("Edit the question…") : TR("Ask a question here…"))) openQuestionEditor(ply);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("This move to find, when the game is studied as a course: its points, a hint, a "
                                   "solution text, a clock. Written in the move's comment; other programs keep it "
                                   "there."));
}

void App::openQuestionEditor(int ply) {
    if (variantRefuses(VariantOff::Questions)) return;  // a variant's game (#215)
    auto& b = board_;
    if (!sheetBoard() || ply < 1 || ply > static_cast<int>(b.tree.main.moves.size())) {
        boardToast(TR("A question goes on a move of the game, not of a variation"));
        return;
    }
    showBoardLine(-1, ply);
    const auto& notes = b.tree.main.moves[static_cast<std::size_t>(ply - 1)].notes;
    const auto kept   = study::questionOf(notes);
    const auto q      = kept.value_or(study::CourseQuestion{});
    QuestionEdit e;
    e.ply = ply;
    copyTo(e.points, std::to_string(q.points));
    copyTo(e.hint, q.hint);
    copyTo(e.solution, q.solution);
    copyTo(e.seconds, q.seconds > 0 ? std::to_string(q.seconds) : std::string());
    e.existed = kept.has_value();
    // A new question: its hint written at once. One kept: shown first, Enter keeps it, Del takes it away.
    e.focus        = !e.existed;
    question_edit_ = e;
    b.comment_edit.reset();
}

float App::questionEditorHeight() const {
    if (!question_edit_ || !chessBoard() || board_.game_tab != 0) return 0.0f;
    const auto& style = ImGui::GetStyle();
    return EDITOR_ROWS * ImGui::GetFrameHeightWithSpacing() + 2 * style.WindowPadding.y + style.ItemSpacing.y;
}

void App::keepQuestion(bool remove) {
    if (!question_edit_) return;
    auto& b      = board_;
    const auto e = *question_edit_;
    question_edit_.reset();
    MoveNotes* notes = notesAt(b.tree, -1, e.ply);
    if (!notes) return;
    std::optional<study::CourseQuestion> q;
    if (!remove) {
        study::CourseQuestion made;
        // What the author did not change is kept as it was (the fields of a later version among them).
        if (const auto kept = study::questionOf(*notes)) made = *kept;
        made.points   = std::clamp(std::atoi(e.points.data()), 0, study::COURSE_MOST_POINTS);
        made.hint     = e.hint.data();
        made.solution = e.solution.data();
        made.seconds  = std::max(0, std::atoi(e.seconds.data()));
        q             = std::move(made);
    }
    auto before = boardSnapshot();
    if (!study::setQuestion(*notes, q)) return;
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
    boardToast(remove      ? TR("The question taken away · Ctrl+Z brings it back")
               : e.existed ? TR("The question changed · Ctrl+Z undoes it")
                           : TR("A question here: a blue “?” before the move · Ctrl+Z takes it away"));
}

void App::drawQuestionEditor() {
    if (!question_edit_) return;
    auto& e = *question_edit_;
    auto& b = board_;
    if (e.ply < 1 || e.ply > static_cast<int>(b.tree.main.moves.size())) {
        question_edit_.reset();
        return;
    }
    const ui::TopicRegion topic(guide::topics::CourseQuestions);
    const float height = questionEditorHeight();
    ImGui::PushStyleColor(ImGuiCol_Border, ui::ACCENT);
    ImGui::BeginChild("##question_editor", ImVec2(0, height), ImGuiChildFlags_Borders);
    const auto before = boardAt(b.tree.main, b.chess960, e.ply - 1);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                       trf("? {} · the move to find", ui::numbered(before, b.tree.main.moves[e.ply - 1].move)).c_str());
    bool keep         = false;
    const float label = px(170);
    const auto row    = [&](const char* name, const char* id, char* buf, std::size_t size, float width, int flags) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(name);
        ImGui::SameLine(label);
        ImGui::SetNextItemWidth(width > 0 ? width : -1.0f);
        if (ImGui::InputText(id, buf, size, flags | ImGuiInputTextFlags_EnterReturnsTrue)) keep = true;
    };
    row(TR("Points"), "##q_points", e.points.data(), e.points.size(), px(60), ImGuiInputTextFlags_CharsDecimal);
    if (std::exchange(e.focus, false)) ImGui::SetKeyboardFocusHere();
    row(TR("Hint (costs a point)"), "##q_hint", e.hint.data(), e.hint.size(), 0, 0);
    row(TR("Solution text"), "##q_solution", e.solution.data(), e.solution.size(), 0, 0);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Shown after the answer in place of the move's comment; empty, the comment is the "
                                   "solution."));
    row(TR("Clock (seconds)"), "##q_clock", e.seconds.data(), e.seconds.size(), px(90),
        ImGuiInputTextFlags_CharsDecimal);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Empty: no clock but the course's, when it has one."));
    // Its keys: Enter keeps it (in a field too), Esc leaves it as it was, Del takes it away while no field is written.
    const bool idle   = keyboard::available();
    const bool cancel = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (idle && keyboard::enterPressed()) keep = true;
    const bool remove = e.existed && idle && ImGui::IsKeyPressed(ImGuiKey_Delete, false);
    if (ui::primaryButton((std::string(TR("Keep")) + " · " + TR("Enter")).c_str())) keep = true;
    ImGui::SameLine();
    const bool cancel_click = ImGui::Button((std::string(TR("Cancel")) + " · Esc").c_str());
    bool remove_click       = false;
    if (e.existed) {
        ImGui::SameLine();
        remove_click = ImGui::Button((std::string(TR("Remove the question")) + " · " + TR("Del")).c_str());
    }
    const char* written = TR("Written in the move's comment: [%rs question …]");
    ui::sameLineOrWrap(written);
    ImGui::TextDisabled("%s", written);
    ImGui::EndChild();
    ImGui::PopStyleColor();
    if (cancel || cancel_click)
        question_edit_.reset();
    else if (remove || remove_click)
        keepQuestion(true);
    else if (keep)
        keepQuestion(false);
}

}  // namespace fcg
