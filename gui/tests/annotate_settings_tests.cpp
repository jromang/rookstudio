// What "Annotate the game" writes (#205): the settings as the commentary's options, and in one line.

#include <doctest/doctest.hpp>

#include <json.hpp>

#include "annotate_settings.hpp"

using namespace fcg;

TEST_CASE("annotate settings: the commentary's options, the line that sums them up, kept as JSON") {
    AnnotateSettings s;
    CHECK(
        annotateSummary(s) ==
        "Lines from the mistake ?, 8 plies, with the evaluation · alternatives · ! !! !? · tempting moves · threats · "
        "praise · mate threats · to the end");
    auto o = annotateOptions(s);
    CHECK(o.variations_from == commentary::Judgment::Mistake);
    CHECK(o.up_to == 0);
    CHECK(o.highlights[4]);
    CHECK(o.words.san("9.Bxh7+") == "9.Bxh7+");

    s.from          = 2;
    s.plies         = 4;
    s.line_eval     = false;
    s.marks         = false;
    s.refutations   = false;
    s.threats       = false;
    s.praise        = false;
    s.alternatives  = false;
    s.evals         = false;
    s.highlights[4] = false;
    s.highlights[3] = true;
    s.up_to         = 30;
    CHECK(annotateSummary(s) ==
          "Lines from the blunder ??, 4 plies · no evaluation after the moves · sharp positions · up to move 30");
    o = annotateOptions(s);
    CHECK(o.variations_from == commentary::Judgment::Blunder);
    CHECK(o.variation_plies == 4);
    CHECK(o.up_to == 60);
    CHECK_FALSE(o.evals);

    const nlohmann::json j = s;
    CHECK(j.get<AnnotateSettings>() == s);
    CHECK(nlohmann::json::object().get<AnnotateSettings>() == AnnotateSettings{});
}
