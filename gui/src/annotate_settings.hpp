#pragma once

// What "Annotate the game" writes (#205, mockup M22, board 6): the user's choices, kept with the Board's settings and
// shown in one line under the button (R8); the analysis queue writes with the same ones (#199). Without ImGui.

#include <array>
#include <string>

#include <commentary/annotate.hpp>
#include <json.hpp>

namespace fcg {

struct AnnotateSettings {
    int from          = 1;  // a better line from: 0 an inaccuracy ?!, 1 a mistake ?, 2 a blunder ??
    int plies         = 8;  // its length, at most
    bool line_eval    = true;
    bool evals        = true;
    bool alternatives = true;
    bool marks        = true;
    bool refutations  = true;
    bool threats      = true;
    bool praise       = true;
    std::array<bool, commentary::HIGHLIGHTS> highlights{false, false, false, false, true, false, false, false};
    int up_to                                      = 0;  // the last move annotated, by its number; 0: the game's end
    bool operator==(const AnnotateSettings&) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AnnotateSettings, from, plies, line_eval, evals, alternatives, marks,
                                                refutations, threats, praise, highlights, up_to)

// The commentary's options for them, its words in the interface's language and its moves in its piece letters.
[[nodiscard]] commentary::AnnotateOptions annotateOptions(const AnnotateSettings& settings);

// The settings in one line: "Lines from the mistake ?, 8 plies, with the evaluation · ! !! !? · tempting moves ·
// threats · mate threats · to the end".
[[nodiscard]] std::string annotateSummary(const AnnotateSettings& settings);

// A highlight's name in the settings ("Pieces en prise"), by its index.
[[nodiscard]] const char* highlightName(std::size_t index);

}  // namespace fcg
