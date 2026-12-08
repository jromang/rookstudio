#pragma once

// A review written into a game the way engine-annotated games look (the prototype's annotate.rs): each move's
// evaluation, the review's symbols (?!, ?, ??, the only move □, the novelty N), and after a mistake the line that
// should have been played, marked "better is" (⌓) and ending with how it leaves the game.
//
// It also praises and explains (#204, mockup M22, board 6), each word held to the analysis's figures: a best move hard
// to find (!: the first pass preferred another, and it leads the next by 10 points of expected score), a sound
// sacrifice or the only winning move (!!), a risky try that works (!?: not the best, less than an inaccuracy behind, a
// sacrifice or a check, and the reply played loses); at the key moments, the tempting move rightly avoided (a capture,
// a check, the first pass's choice) with the reply that refutes it, "Not 8.Bxh7+? Kxh7 9.Ng5+ Bxg5"; a new threat of
// mate or of a piece; a word at the head for a side that played at 90 % without a mistake. What it writes is chosen
// (#205): the loss a better line starts from and its length, the evaluations, the alternatives, the praise, eight
// kinds of highlights, up to which move.

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <study/game.hpp>

#include "difficulty.hpp"
#include "oracle.hpp"
#include "review.hpp"

namespace fcg::commentary {

// The highlights, a word at the move where each first appears (#205), in the settings' order.
enum class Highlight : uint8_t { Hanging, NotTaken, Trapped, Sharp, MateThreat, Passed, DoubleAttack, Strong };
inline constexpr std::size_t HIGHLIGHTS = 8;

// The words it writes, in the user's language: fmt patterns, "{}" where a move or a figure goes. English by default.
struct AnnotateWords {
    std::string not_move    = "Not";             // before a tempting move refuted
    std::string alternative = "or";              // before another move worth as much
    std::string threatening = "threatening {}";  // the threat's move
    std::string only_win    = "The only winning move.";
    std::string sacrifice   = "A sound sacrifice.";
    std::string preferred   = "The first pass preferred {}.";  // its move
    std::string try_works   = "A risky try: the reply played loses.";
    std::string praise      = "{}: {} % accuracy, without a mistake.";  // the side, its accuracy
    std::string white       = "White";
    std::string black       = "Black";
    std::array<std::string, HIGHLIGHTS> highlights{"piece en prise", "material not taken", "trapped or pinned piece",
                                                   "sharp",          "mate threat",        "passed pawn",
                                                   "double attack",  "strong piece"};
    std::string very_sharp = "very sharp";
    // The language these words are in, an ISO 639 code ("fr") (#190): a comment with languages marked gets the
    // sentences in its text of that language; a plain one, and any when this is empty, in its untagged text.
    std::string language;
    // A move as the interface writes it, numbered ("9.Bxh7+", "9…Kxh7"); the SAN as it is by default.
    std::function<std::string(const std::string& numbered_san)> san;
};

struct AnnotateOptions {
    std::size_t variation_plies = 8;                  // the better lines' length, at most
    Judgment variations_from    = Judgment::Mistake;  // the moves at least this bad get one
    bool line_eval              = true;               // a better line ends with its evaluation
    bool evals                  = true;               // each move's evaluation
    bool alternatives           = true;               // after a good move, another one worth as much
    bool marks                  = true;               // !, !! and !?
    bool refutations            = true;               // the tempting moves refuted (needs `oracle`)
    bool threats                = true;               // a move's new threat
    bool praise                 = true;               // a word at the head for a game well played
    std::array<bool, HIGHLIGHTS> highlights{false, false, false, false, true, false, false, false};
    std::size_t up_to = 0;  // the last ply annotated; 0: the game's end
    // Searches the tempting moves; none: they are not refuted. Called from the annotation's thread.
    const Oracle* oracle = nullptr;
    // Each position's difficulty for the side to move (#202), for the "sharp" highlight; empty when not known.
    std::vector<std::optional<Sharpness>> sharpness;
    AnnotateWords words;
};

// The options as they were before #205: the evaluations, the symbols and the better lines only.
[[nodiscard]] AnnotateOptions plainAnnotation();

// NAGs: "better is" (the prefix of the line that should have been played), only move, novelty.
inline constexpr uint8_t NAG_BETTER_IS = 142;
inline constexpr uint8_t NAG_ONLY_MOVE = 7;
inline constexpr uint8_t NAG_NOVELTY   = 146;

// Sets `nag` on a move, replacing a NAG of its exclusive group (a move's assessment $1 to $9, a position's $10 to
// $19); takes it off when it is there. The move's assessment first, then the position's, then the others in order.
void toggleNag(std::vector<uint8_t>& nags, uint8_t nag);

// Writes `report` into `game`, whose main line is `line`'s moves. What the user wrote is kept: a move with an
// assessment of its own keeps it, and a better line the game already has is not added again. Returns the variations
// added (indices into game.variations), the engine's, for them to be taken out again.
std::vector<int> annotate(GameTree& game, const MainLine& line, const GameReport& report, const Analyses& analyses,
                          const AnnotateOptions& options = {});

}  // namespace fcg::commentary
