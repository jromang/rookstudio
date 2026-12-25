// The Export sheet's page layout (#221, mockup M34, board 3): three layouts ready (normal, compact, large print), the
// user's own kept under a name, and what each page says at its top and its foot; folded on a line of words. Each kind
// of document remembers its own. The rest of the sheet is view_export.cpp's.

#include <algorithm>
#include <cmath>
#include <ctime>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "i18n.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::string styleName(const std::string& name) {
    return name == "normal"    ? TR("Normal")
           : name == "compact" ? TR("Dense")
           : name == "large"   ? TR("Large print")
                               : name;
}

const char* marginsName(int margins) {
    return margins == 0 ? TR("narrow margins") : margins == 2 ? TR("wide margins") : TR("normal margins");
}

// Today, as its numbers: "2026-12-25".
std::string todayText() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return fmt::format("{:04}-{:02}-{:02}", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

}  // namespace

std::string App::pageKind() const {
    if (!export_ || export_settings_.format == static_cast<int>(ExportFormat::Sheet)) return "sheet";
    switch (export_->subject) {
        case ExportSheet::Subject::Repertoire:
            return "repertoire";
        case ExportSheet::Subject::Dossier:
            return "dossier";
        case ExportSheet::Subject::Report:
            return "report";
        case ExportSheet::Subject::Crosstable:
            return "crosstable";
        case ExportSheet::Subject::ScoreSheets:
            return "scoresheets";
        case ExportSheet::Subject::Exercises:
            return "sheet";
        default:
            return "game";
    }
}

publish::PageSetup App::pageSetup(const std::string& title) {
    const auto& st   = exportSettings();
    const auto style = pageStyle(st, pageKind());
    publish::PageSetup setup;
    setup.paper   = st.paper == 2                                              ? publish::PageSetup::Paper::A5
                    : (st.paper < 0 ? publish::systemLetter() : st.paper == 1) ? publish::PageSetup::Paper::Letter
                                                                               : publish::PageSetup::Paper::A4;
    setup.margin  = style.margins == 0 ? 28.0f : style.margins == 2 ? 62.0f : publish::PAGE_MARGIN;
    setup.binding = style.binding;
    setup.serif   = style.serif;
    setup.scale   = style.size / PAGE_TEXT_SIZE;
    setup.numbers = st.page_numbers;
    if (st.page_header) {
        setup.head_left  = st.page_header_text;
        setup.head_right = st.page_header_right == 1 ? todayText() : st.page_header_right == 2 ? title : std::string();
    }
    return setup;
}

std::string App::pageStyleKey() {
    const auto& st   = exportSettings();
    const auto style = pageStyle(st, pageKind());
    return fmt::format("{},{},{},{},{},{},{},{},{}", style.columns, style.margins, style.serif, style.binding,
                       style.size, st.page_header, st.page_header_text, st.page_header_right, st.page_numbers);
}

void App::drawPageStyle() {
    auto& e         = *export_;
    auto& st        = exportSettings();
    const auto kind = pageKind();
    auto style      = pageStyle(st, kind);
    const auto set  = [&](const PageStyle& s) {
        style          = s;
        st.pages[kind] = s;
        keepExportSettings();
    };
    const bool columns = kind == "game";
    // Changed since the style of its name was taken.
    const auto* kept  = keptPageStyle(st, style.name);
    const auto asKept = [&](PageStyle s) {
        if (!columns) s.columns = style.columns;
        return s;
    };
    const bool changed = !kept || !(asKept(*kept) == style);
    ImGui::TextUnformatted(TR("Page layout"));
    bool first = true;
    std::string gone;  // one of the user's to take away
    for (const auto* list : {&readyPageStyles(), const_cast<const std::vector<PageStyle>*>(&st.page_styles)})
        for (const auto& s : *list) {
            const auto label = styleName(s.name);
            if (!first) ui::sameLineOrWrap(label.c_str());
            first = false;
            if (ui::chip(label.c_str(), !changed && s.name == style.name, ("page_" + s.name).c_str())) {
                set(s);
                return;
            }
            if (list != &readyPageStyles() && ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem(TR("Remove"))) gone = s.name;
                ImGui::EndPopup();
            }
        }
    if (!gone.empty()) {
        std::erase_if(st.page_styles, [&](const PageStyle& s) { return s.name == gone; });
        keepExportSettings();
        return;
    }
    // Its settings in a line, unfolded by a click.
    const int paper = st.paper < 0 ? (publish::systemLetter() ? 1 : 0) : st.paper;
    if (!e.page_details) e.page_details = st.format != static_cast<int>(ExportFormat::Sheet);
    const char* papers[] = {"A4", "Letter", "A5"};
    auto line            = fmt::format("{} · {} {:g} · {}", papers[std::clamp(paper, 0, 2)],
                                       style.serif ? "Source Serif" : "Inter", style.size, marginsName(style.margins));
    if (columns) line += " · " + trn("{} column", "{} columns", style.columns, style.columns);
    if (changed) line = trf("{} (changed)", styleName(style.name)) + " · " + line;
    ImGui::TextDisabled("%s", line.c_str());
    ui::sameLineOrWrap(TR("Change…"));
    if (ImGui::SmallButton(*e.page_details ? TR("Fold") : TR("Change…"))) e.page_details = !*e.page_details;
    if (!*e.page_details) return;

    const auto choice = [&](const char* id, const char* label, int value, const std::vector<std::string>& of) {
        const ui::Id scope(id);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        int chosen = value;
        for (std::size_t i = 0; i < of.size(); ++i) {
            ui::sameLineOrWrap(of[i].c_str());
            if (ui::chip(of[i].c_str(), value == static_cast<int>(i), of[i].c_str())) chosen = static_cast<int>(i);
        }
        return chosen;
    };
    if (const int p = choice("paper", TR("Paper:"), paper, {"A4", "Letter", "A5"}); p != paper) {
        st.paper = p;
        keepExportSettings();
    }
    if (columns)
        if (const int c = choice("columns", TR("Columns:"), style.columns - 1, {"1", "2"}); c != style.columns - 1) {
            style.columns = c + 1;
            set(style);
        }
    if (const int f = choice("font", TR("Font:"), style.serif ? 1 : 0, {"Inter", "Source Serif"});
        f != (style.serif ? 1 : 0)) {
        style.serif = f == 1;
        set(style);
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Text:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(150));
    float size = style.size;
    if (ImGui::SliderFloat("##page_size", &size, 7.0f, 18.0f, TR("%.1f points"))) {
        style.size     = std::round(size * 2) / 2;
        st.pages[kind] = style;
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) keepExportSettings();
    if (const int m = choice("margins", TR("Margins:"), style.margins, {TR("narrow"), TR("normal"), TR("wide")});
        m != style.margins) {
        style.margins = m;
        set(style);
    }
    if (ImGui::Checkbox(TR("10 mm more at the inner edge, to bind"), &style.binding)) set(style);
    // On every page, whatever the document.
    if (ImGui::Checkbox(TR("A header on every page"), &st.page_header)) keepExportSettings();
    if (st.page_header) {
        std::array<char, 120> text{};
        std::copy_n(st.page_header_text.begin(), std::min(st.page_header_text.size(), text.size() - 1), text.begin());
        ImGui::SetNextItemWidth(px(360));
        if (ImGui::InputTextWithHint("##page_header", TR("Your club, your course…"), text.data(), text.size()))
            st.page_header_text = text.data();
        if (ImGui::IsItemDeactivatedAfterEdit()) keepExportSettings();
        if (const int r = choice("header_right", TR("At the right:"), st.page_header_right,
                                 {TR("nothing"), TR("the date"), TR("the title")});
            r != st.page_header_right) {
            st.page_header_right = r;
            keepExportSettings();
        }
    }
    if (ImGui::Checkbox(TR("The number of each page"), &st.page_numbers)) keepExportSettings();
    if (!changed) return;
    if (!e.naming) {
        if (ImGui::SmallButton(TR("Keep this layout under a name…"))) {
            e.naming = true;
            e.page_name.fill(0);
        }
        return;
    }
    ImGui::SetNextItemWidth(px(200));
    if (ImGui::IsWindowAppearing() || !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
    const bool enter = ImGui::InputTextWithHint("##page_name", TR("Its name"), e.page_name.data(), e.page_name.size(),
                                                ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Keep")) || enter) {
        if (const std::string name = e.page_name.data(); keepPageStyle(st, style, name)) {
            style.name = name;
            set(style);
            e.naming = false;
        }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Cancel##page_name"))) e.naming = false;
}

}  // namespace fcg
