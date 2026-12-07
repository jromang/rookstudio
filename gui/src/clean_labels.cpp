#include "clean_labels.hpp"

#include <algorithm>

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
    }
    return "";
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
    return out;
}

}  // namespace fcg
