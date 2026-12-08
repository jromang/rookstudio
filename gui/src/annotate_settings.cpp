#include "annotate_settings.hpp"

#include <algorithm>

#include "board_text.hpp"
#include "i18n.hpp"

namespace fcg {

const char* highlightName(std::size_t index) {
    switch (index) {
        case 0:
            return TR("Pieces en prise");
        case 1:
            return TR("Material not taken");
        case 2:
            return TR("Trapped and pinned pieces");
        case 3:
            return TR("Sharp positions");
        case 4:
            return TR("Mate threats");
        case 5:
            return TR("Passed pawns");
        case 6:
            return TR("Double attacks");
        default:
            return TR("Strong pieces");
    }
}

commentary::AnnotateOptions annotateOptions(const AnnotateSettings& s) {
    commentary::AnnotateOptions o;
    o.variations_from = s.from <= 0   ? commentary::Judgment::Inaccuracy
                        : s.from == 1 ? commentary::Judgment::Mistake
                                      : commentary::Judgment::Blunder;
    o.variation_plies = static_cast<std::size_t>(std::clamp(s.plies, 1, 40));
    o.line_eval       = s.line_eval;
    o.evals           = s.evals;
    o.alternatives    = s.alternatives;
    o.marks           = s.marks;
    o.refutations     = s.refutations;
    o.threats         = s.threats;
    o.praise          = s.praise;
    o.highlights      = s.highlights;
    o.up_to           = s.up_to > 0 ? static_cast<std::size_t>(s.up_to) * 2 : 0;
    auto& w           = o.words;
    w.not_move        = TR("Not");
    w.alternative     = TR("or");
    w.threatening     = TR("threatening {}");
    w.only_win        = TR("The only winning move.");
    w.sacrifice       = TR("A sound sacrifice.");
    w.preferred       = TR("The first pass preferred {}.");
    w.try_works       = TR("A risky try: the reply played loses.");
    w.praise          = TR("{}: {} % accuracy, without a mistake.");
    w.white           = TR("White");
    w.black           = TR("Black");
    w.highlights = {TR("piece en prise"), TR("material not taken"), TR("trapped or pinned piece"), TR("sharp"),
                    TR("mate threat"),    TR("passed pawn"),        TR("double attack"),           TR("strong piece")};
    w.very_sharp = TR("very sharp");
    w.san        = [](const std::string& text) { return localLine(text); };
    w.language        = i18n::languageCode();  // the sentences marked with the language they are in (#190)
    return o;
}

std::string annotateSummary(const AnnotateSettings& s) {
    const char* froms[] = {TR("Lines from the inaccuracy ?!"), TR("Lines from the mistake ?"),
                           TR("Lines from the blunder ??")};
    std::string out     = froms[std::clamp(s.from, 0, 2)];
    out += ", " + trn("{} ply", "{} plies", s.plies, s.plies);
    if (s.line_eval) out += ", " + std::string(TR("with the evaluation"));
    const auto add = [&](const std::string& part) { out += " · " + part; };
    if (!s.evals) add(TR("no evaluation after the moves"));
    if (s.alternatives) add(TR("alternatives"));
    if (s.marks) add("! !! !?");
    if (s.refutations) add(TR("tempting moves"));
    if (s.threats) add(TR("threats"));
    if (s.praise) add(TR("praise"));
    const char* lower[] = {TR("pieces en prise"), TR("material not taken"), TR("trapped and pinned pieces"),
                           TR("sharp positions"), TR("mate threats"),       TR("passed pawns"),
                           TR("double attacks"),  TR("strong pieces")};
    std::string kinds;
    for (std::size_t i = 0; i < s.highlights.size(); ++i)
        if (s.highlights[i]) kinds += (kinds.empty() ? "" : ", ") + std::string(lower[i]);
    if (!kinds.empty()) add(kinds);
    add(s.up_to > 0 ? trf("up to move {}", s.up_to) : std::string(TR("to the end")));
    return out;
}

}  // namespace fcg
