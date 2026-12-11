#pragma once

// A GameTree as PGN: the tags (the Seven Tag Roster first, then the others in their order), the moves with their
// notes and the engines' data, the variations nested in brackets, lines of at most 80 characters. What it writes,
// read back by readPgnGame(), gives the same tree, and written again the same text.

#include <functional>
#include <string>
#include <vector>

#include "game.hpp"
#include "variant.hpp"

namespace fcg::study {

struct PgnWriteOptions {
    bool chess960 = false;
    // Extra text after a move of the game (not of a variation), by its ply counted from 1: the analysis's symbols and
    // evaluations, for instance. Empty for none.
    std::function<std::string(int)> annotate;
    // The assistant's comments marked as its own (ASSISTANT_MARK); without, plain comments, for another program.
    bool assistant_mark = true;
    // One of Lichess's variants (#215): its moves written by its rules (variant.hpp), its name in the Variant tag, the
    // FEN tag when its start is not the variant's own (always for racing kings and horde, as Lichess writes them).
    // Chess960 is `chess960`'s.
    Variant variant = Variant::Standard;
};

[[nodiscard]] std::string writePgnGame(const GameTree& tree, const PgnWriteOptions& options = {});

// The tournament's comment of a move, without its braces, as the writer gives it right after the move: as it was read
// (ReplayMove::engine_comment) while the move's data is still what it says; else made from that data, in fastchess's
// style ("book", "+0.35/18 1.234s, n=…, pv=\"…\""); empty when the move has none.
[[nodiscard]] std::string engineComment(const ReplayMove& move);
// The comments after the move's first, each a comment of its own: its texts in their languages ("[%lang fr] Le seul
// coup"), then the assistant's, marked (#60, #190).
[[nodiscard]] std::vector<std::string> laterComments(const ReplayMove& move, bool assistant_mark = true);

}  // namespace fcg::study
