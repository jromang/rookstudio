#include "clean_labels.hpp"

#include <algorithm>

#include <imgui.h>

#include "i18n.hpp"
#include "ui.hpp"

namespace fcg {

const char* cleanPartLabel(CleanPart part) {
    switch (part) {
        case CleanPart::Comments:
            return TR("Your comments");
        case CleanPart::Assistant:
            return TR("The assistant's comments");
        case CleanPart::Variations:
            return TR("The variations");
        case CleanPart::Symbols:
            return TR("The symbols");
        case CleanPart::Marks:
            return TR("The arrows and squares");
        case CleanPart::Evals:
            return TR("The evaluations");
        case CleanPart::Clocks:
            return TR("The clock times");
        case CleanPart::Questions:
            return TR("The training questions");
        case CleanPart::Critical:
            return TR("The critical positions");
        case CleanPart::LongVariations:
            return TR("Variations cut to");
    }
    return "";
}

std::string cutSummary(const CleanCount& count) {
    const int lines = count[CleanPart::LongVariations];
    if (lines == 0) return TR("nothing to cut");
    const auto ex = [](int v) { return ui::exactCount(static_cast<uint64_t>(std::max(v, 0))); };
    return trn("{} line cut", "{} lines cut", lines, ex(lines)) + ", " +
           trn("{} move removed", "{} moves removed", count.cut_moves, ex(count.cut_moves));
}

std::string cleanSummary(const CleanCount& count, unsigned parts) {
    std::string out;
    const auto add = [&](CleanPart part, std::string text) {
        if (!(parts & cleanBit(part)) || count[part] == 0) return;
        out += (out.empty() ? "" : ", ") + text;
    };
    const auto n  = [&](CleanPart part) { return count[part]; };
    const auto ex = [](int v) { return ui::exactCount(static_cast<uint64_t>(std::max(v, 0))); };
    add(CleanPart::Comments, trn("{} comment", "{} comments", n(CleanPart::Comments), ex(n(CleanPart::Comments))));
    add(CleanPart::Assistant, trn("{} comment of the assistant", "{} comments of the assistant",
                                  n(CleanPart::Assistant), ex(n(CleanPart::Assistant))));
    add(CleanPart::Variations,
        trn("{} variation", "{} variations", n(CleanPart::Variations), ex(n(CleanPart::Variations))) +
            trn(" ({} move)", " ({} moves)", count.variation_moves, ex(count.variation_moves)));
    add(CleanPart::Symbols, trn("{} symbol", "{} symbols", n(CleanPart::Symbols), ex(n(CleanPart::Symbols))));
    add(CleanPart::Marks,
        trn("{} arrow or square", "{} arrows and squares", n(CleanPart::Marks), ex(n(CleanPart::Marks))));
    add(CleanPart::Evals, trn("{} evaluation", "{} evaluations", n(CleanPart::Evals), ex(n(CleanPart::Evals))));
    add(CleanPart::Clocks, trn("{} clock time", "{} clock times", n(CleanPart::Clocks), ex(n(CleanPart::Clocks))));
    add(CleanPart::Questions,
        trn("{} training question", "{} training questions", n(CleanPart::Questions), ex(n(CleanPart::Questions))));
    add(CleanPart::Critical,
        trn("{} critical position", "{} critical positions", n(CleanPart::Critical), ex(n(CleanPart::Critical))));
    // The long variations cut (#183): nothing to cut once the variations go whole.
    if (!(parts & cleanBit(CleanPart::Variations))) add(CleanPart::LongVariations, cutSummary(count));
    return out;
}

bool drawCleanCut(unsigned& parts, int& plies, const CleanCount* count, const std::string& example, const char* id) {
    bool changed = false;
    ImGui::PushID(id);
    bool on = (parts & cleanBit(CleanPart::LongVariations)) != 0;
    if (ImGui::Checkbox(cleanPartLabel(CleanPart::LongVariations), &on)) {
        parts   = on ? parts | cleanBit(CleanPart::LongVariations) : parts & ~cleanBit(CleanPart::LongVariations);
        changed = true;
    }
    const char* tip =
        TR("A variation longer than this is cut after it; the variations that leave it after the cut go "
           "with it. The comments and symbols of the moves kept stay. Other programs call it pruning "
           "the analysis.");
    ImGui::SetItemTooltip("%s", tip);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6);
    if (ImGui::InputInt("##plies", &plies, 1, 2)) {
        plies   = std::clamp(plies, CUT_PLIES_MIN, CUT_PLIES_MAX);
        changed = true;
    }
    ImGui::SetItemTooltip("%s", tip);
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("plies:"));
    if (count) {
        ImGui::SameLine();
        const auto said = cutSummary(*count);
        if ((*count)[CleanPart::LongVariations] > 0 && !example.empty())
            ImGui::TextDisabled("%s (%s)", said.c_str(), example.c_str());
        else
            ImGui::TextDisabled("%s", said.c_str());
    }
    if (on && (parts & cleanBit(CleanPart::Variations))) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("· the variations go whole: nothing to cut"));
    }
    ImGui::PopID();
    return changed;
}

}  // namespace fcg
