// "Report a problem…" (#228, mockup M34, board 7): a sheet in place of the page. The window as it was at the click, to
// draw on (window_marks.hpp), joined only when the user says so; the text of the issue, read before it goes; then
// GitHub's page in the browser, the picture in the clipboard to paste there: GitHub takes no picture from a program,
// and the program sends nothing itself.

#include <algorithm>
#include <array>
#include <fstream>

#include <SDL3/SDL_misc.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "clipboard_image.hpp"
#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "renderer.hpp"
#include "report.hpp"
#include "ui.hpp"
#include "view_report_problem.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr ImU32 RED = IM_COL32(209, 59, 46, 255);

}  // namespace

void App::reportProblem(const std::string& seen) {
    problem_       = std::make_shared<ProblemSheet>();
    problem_->seen = seen;
    problem_wait_  = 3;  // the menu or the palette it was asked from closes first
}

void App::takeWindowPicture(publish::Image picture) {
    problem_wait_ = 0;
    if (!problem_) return;
    auto& p   = *problem_;
    p.picture = std::move(picture);
    if (!p.picture.rgba.empty())
        p.texture = render::createTexture(p.picture.width, p.picture.height, p.picture.rgba.data());
    p.system_text = systemReport();
    p.log_lines   = report::lastLines(storage_.root() / "rookstudio.log", 80);
    p.shown       = true;
}

void App::drawProblem() {
    using Tool = WindowMark::Tool;
    if (problem_wait_ > 1) --problem_wait_;
    if (!problem_ || !problem_->shown) return;
    auto& p = *problem_;
    const ui::TopicRegion topic(guide::topics::Report);
    const bool typing = ImGui::GetIO().WantTextInput;
    if (!typing && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        problem_.reset();
        return;
    }
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.3f);
    ImGui::TextUnformatted(TR("Report a problem"));
    ImGui::PopFont();
    {
        const char* back = TR("Esc goes back");
        const float w    = ImGui::CalcTextSize(back).x + ImGui::GetFrameHeight() + px(8);
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(12), ImGui::GetContentRegionMax().x - w));
        ImGui::TextDisabled("%s", back);
        ImGui::SameLine();
        ui::guideLink("problem_help", guide::topics::Report);
    }
    const float avail   = ImGui::GetContentRegionAvail().x;
    const float right_w = std::min(px(400), avail * 0.4f);
    const float left_w  = avail - right_w - px(20);

    // The picture and its marks.
    ImGui::BeginGroup();
    if (p.texture != ImTextureID_Invalid) {
        struct Named {
            Tool tool;
            const char* name;
            ImGuiKey key;
            const char* letter;
        };
        const Named tools[] = {{Tool::Arrow, TR("Arrow"), ImGuiKey_A, "A"},
                               {Tool::Circle, TR("Circle"), ImGuiKey_C, "C"},
                               {Tool::Word, TR("Word"), ImGuiKey_W, "W"},
                               {Tool::Hide, TR("Hide"), ImGuiKey_H, "H"},
                               {Tool::Crop, TR("Keep a part"), ImGuiKey_K, "K"}};
        for (const auto& t : tools) {
            const auto label = fmt::format("{} · {}", t.name, t.letter);
            if (t.tool != Tool::Arrow) ui::sameLineOrWrap(label.c_str());
            if (ui::chip(label.c_str(), p.tool == t.tool, t.letter) ||
                (!typing && !ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(t.key, false)))
                p.tool = t.tool;
        }
        if (!typing) {
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) p.marks.undo();
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y)) p.marks.redo();
        }
        const char* undo = TR("Ctrl+Z takes the last mark back");
        ui::sameLineOrWrap(undo);
        ImGui::TextDisabled("%s", undo);
        const float most =
            std::max(px(200), ImGui::GetContentRegionAvail().y - ImGui::GetTextLineHeightWithSpacing() * 3);
        const float k =
            std::min(left_w / static_cast<float>(p.picture.width), most / static_cast<float>(p.picture.height));
        const ImVec2 size(static_cast<float>(p.picture.width) * k, static_cast<float>(p.picture.height) * k);
        const ImVec2 o = ImGui::GetCursorScreenPos();
        auto* dl       = ImGui::GetWindowDrawList();
        dl->AddImage(ImTextureRef(p.texture), o, ImVec2(o.x + size.x, o.y + size.y));
        dl->AddRect(o, ImVec2(o.x + size.x, o.y + size.y), ImGui::GetColorU32(ImGuiCol_Border));
        ImGui::InvisibleButton("##picture", size);
        const auto mouse   = ImGui::GetIO().MousePos;
        const auto clamped = [&](float v, float from, float room) { return std::clamp((v - from) / k, 0.0f, room); };
        const float mx     = clamped(mouse.x, o.x, static_cast<float>(p.picture.width));
        const float my     = clamped(mouse.y, o.y, static_cast<float>(p.picture.height));
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemActivated()) {
            if (p.tool == Tool::Word) {
                p.typing = WindowMark{Tool::Word, mx, my, mx, my, {}};
                p.word.fill(0);
                p.focus_word = true;
            } else {
                p.drawing = WindowMark{p.tool, mx, my, mx, my, {}};
            }
        }
        if (p.drawing) {
            p.drawing->x1 = mx;
            p.drawing->y1 = my;
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                // A click without a gesture marks nothing.
                if (std::hypot(p.drawing->x1 - p.drawing->x0, p.drawing->y1 - p.drawing->y0) > 8) {
                    p.marks.add(*p.drawing);
                    p.joined = true;
                }
                p.drawing.reset();
            }
        }
        // As the picture will have them.
        const float thick = markWidth(p.picture.width) * k;
        const auto at     = [&](float x, float y) { return ImVec2(o.x + x * k, o.y + y * k); };
        const auto draw   = [&](const WindowMark& m) {
            const ImVec2 a = at(m.x0, m.y0), b = at(m.x1, m.y1);
            const ImVec2 lo(std::min(a.x, b.x), std::min(a.y, b.y)), hi(std::max(a.x, b.x), std::max(a.y, b.y));
            switch (m.tool) {
                case Tool::Arrow: {
                    const auto head = arrowHead(m, markWidth(p.picture.width) * 6);
                    const ImVec2 h0 = at(head[0][0], head[0][1]), h1 = at(head[1][0], head[1][1]),
                                 h2 = at(head[2][0], head[2][1]);
                    dl->AddLine(a, ImVec2((h1.x + h2.x) / 2, (h1.y + h2.y) / 2), RED, thick);
                    dl->AddTriangleFilled(h0, h1, h2, RED);
                    break;
                }
                case Tool::Circle:
                    dl->AddEllipse(ImVec2((a.x + b.x) / 2, (a.y + b.y) / 2),
                                   ImVec2((hi.x - lo.x) / 2, (hi.y - lo.y) / 2), RED, 0, 72, thick);
                    break;
                case Tool::Word: {
                    const float em = thick * 6.5f;
                    const float w  = publish::textWidth(m.text, publish::FontId::SemiBold, em);
                    dl->AddRectFilled(ImVec2(a.x - em * 0.3f, a.y - em * 0.15f),
                                      ImVec2(a.x + w + em * 0.3f, a.y + em * 1.3f), IM_COL32(255, 255, 255, 235));
                    const auto& font = publish::Fonts::get().font(publish::FontId::SemiBold);
                    dl->AddText(ui::titleFont(), em * (font.ascent() - font.descent()),
                                ImVec2(a.x, a.y + em * (1 - font.ascent())), RED, m.text.c_str());
                    break;
                }
                case Tool::Hide:
                    dl->AddRectFilled(lo, hi, IM_COL32(40, 40, 40, 255));
                    break;
                case Tool::Crop:
                    dl->AddRect(lo, hi, ui::ACCENT, 0.0f, 0, 2.0f);
                    break;
            }
        };
        dl->PushClipRect(o, ImVec2(o.x + size.x, o.y + size.y), true);
        // What is hidden first, as in the picture.
        for (const auto& m : p.marks.all())
            if (m.tool == Tool::Hide) draw(m);
        for (const auto& m : p.marks.all())
            if (m.tool != Tool::Hide) draw(m);
        if (p.drawing) draw(*p.drawing);
        // Out of the last part kept: darkened.
        for (auto it = p.marks.all().rbegin(); it != p.marks.all().rend(); ++it)
            if (it->tool == Tool::Crop) {
                const ImVec2 a = at(std::min(it->x0, it->x1), std::min(it->y0, it->y1)),
                             b = at(std::max(it->x0, it->x1), std::max(it->y0, it->y1)), e(o.x + size.x, o.y + size.y);
                const ImU32 dark = IM_COL32(20, 24, 31, 150);
                dl->AddRectFilled(o, ImVec2(e.x, a.y), dark);
                dl->AddRectFilled(ImVec2(o.x, b.y), e, dark);
                dl->AddRectFilled(ImVec2(o.x, a.y), ImVec2(a.x, b.y), dark);
                dl->AddRectFilled(ImVec2(b.x, a.y), ImVec2(e.x, b.y), dark);
                break;
            }
        dl->PopClipRect();
        if (p.typing) {
            const ImVec2 after = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos(at(p.typing->x0, p.typing->y0));
            ImGui::SetNextItemWidth(px(240));
            if (std::exchange(p.focus_word, false)) ImGui::SetKeyboardFocusHere();
            const bool enter = ImGui::InputTextWithHint("##word", TR("Your words, then Enter"), p.word.data(),
                                                        p.word.size(), ImGuiInputTextFlags_EnterReturnsTrue);
            if (enter || ImGui::IsItemDeactivated()) {
                p.typing->text = p.word.data();
                if (!p.typing->text.empty() && !ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                    p.marks.add(*p.typing);
                    p.joined = true;
                }
                p.typing.reset();
            }
            ImGui::SetCursorScreenPos(after);
        }
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + left_w);
        ImGui::TextDisabled("%s",
                            TR("The window as it was when you asked. Drag for an arrow, a circle, a part to hide or "
                               "the part to keep; click for a word. What is hidden is no longer in the picture."));
        ImGui::PopTextWrapPos();
    } else {
        ImGui::TextDisabled("%s", TR("The window could not be read: the report goes without a picture."));
    }
    ImGui::EndGroup();
    ImGui::SameLine(0, px(20));

    // What goes.
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + right_w);
    if (p.texture != ImTextureID_Invalid) {
        ImGui::TextUnformatted(TR("Join the picture?"));
        if (ui::chip(TR("No, the text alone"), !p.joined, "join_no")) p.joined = false;
        ui::sameLineOrWrap(TR("Yes"));
        if (ui::chip(TR("Yes, as it is here"), p.joined, "join_yes")) p.joined = true;
        ImGui::Dummy(ImVec2(0, px(4)));
    }
    ImGui::TextUnformatted(TR("The text, ready to complete"));
    ImGui::TextDisabled("RookStudio %s", FCG_VERSION);
    ImGui::Checkbox(TR("The system and the graphics card"), &p.system);
    if (p.system) ImGui::TextDisabled("%s", p.system_text.c_str());
    ImGui::Checkbox(
        trn("The last {} line of the log", "The last {} lines of the log", p.log_lines.size(), p.log_lines.size())
            .c_str(),
        &p.log);
    if (p.log && !p.log_lines.empty()) {
        ImGui::SameLine();
        if (ImGui::SmallButton(p.read_log ? TR("Fold") : TR("Read them"))) p.read_log = !p.read_log;
        if (p.read_log) {
            if (ImGui::BeginChild("##log", ImVec2(right_w, px(180)), ImGuiChildFlags_Borders)) {
                ImGui::PushFont(ui::monoFont(), ImGui::GetFontSize() * 0.8f);
                for (const auto& line : p.log_lines) ImGui::TextUnformatted(line.c_str());
                ImGui::PopFont();
            }
            ImGui::EndChild();
        }
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    const bool go = ui::primaryButton(TR("Open the report on GitHub"), true, 0, ui::PrimaryHover::Translucent);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Enter"));
    if (go || (!typing && !p.typing && keyboard::enterPressed())) {
        report::Facts facts;
        facts.version = "RookStudio " FCG_VERSION;
        if (p.system) facts.system = p.system_text;
        if (p.log) facts.log = p.log_lines;
        facts.seen = p.seen;
        p.said.clear();
        bool picture = false;
        if (p.joined) {
            picture = copyImage(markedPicture(p.picture, p.marks.all()));
            if (picture)
                facts.seen += (facts.seen.empty() ? "" : "\n\n") + std::string(TR("[Paste the picture here: Ctrl+V]"));
            else
                p.said = TR("The clipboard refused the picture: save it, then drop the file on GitHub's page.");
        }
        const auto url = report::issueUrl(facts);
        if (!SDL_OpenURL(url.c_str())) {
            ImGui::SetClipboardText(url.c_str());
            p.said = TR("The browser could not be opened: the address of the new issue is on the clipboard.");
            Console::instance().add(p.said, true);
        } else if (picture) {
            p.said = TR("The picture is in the clipboard: on GitHub's page, click in the text and paste it (Ctrl+V).");
        }
    }
    if (p.joined) {
        if (ImGui::Button(TR("Save the picture…"))) {
            const auto start = (storage_.root() / "rookstudio-problem.png").u8string();
            dialogs_.saveFile(
                [this](const std::string& path) {
                    if (!problem_) return;
                    std::filesystem::path file = path;
                    if (file.extension().empty()) file += ".png";
                    std::ofstream out(file, std::ios::binary | std::ios::trunc);
                    out << publish::pngBytes(markedPicture(problem_->picture, problem_->marks.all()));
                    out.close();
                    problem_->said = out ? std::string(TR("The picture is saved."))
                                         : std::string(TR("The picture could not be saved: the folder is full or "
                                                          "read-only."));
                },
                {{TR("PNG image"), "png"}}, std::string(start.begin(), start.end()));
        }
        ImGui::TextDisabled("%s",
                            TR("GitHub takes no picture from a program: it goes in the clipboard, and you paste it in "
                               "the text of the report."));
    }
    ImGui::TextDisabled("%s", TR("RookStudio sends nothing: you do, on GitHub's page, once you have read it."));
    if (!p.said.empty()) ImGui::TextUnformatted(p.said.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
}

}  // namespace fcg
