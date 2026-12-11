#pragma once

// A game's PGN into a GameTree: its tags, its moves with their notes (comments before and after, symbols, arrows and
// squares, clocks, evaluations, other [%...] commands kept verbatim), the engines' data of a tournament's comments,
// and its variations, nested to any depth. A game of one of Lichess's variants (its Variant tag) can be read by that
// variant's rules, its start position the variant's when it has no FEN tag.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "game.hpp"
#include "variant.hpp"

namespace fcg::study {

struct PgnRead {
    std::optional<GameTree> tree;  // none: no game in the text, or a start position that is no position
    bool chess960 = false;         // the Variant tag says so
    // The rules its moves were read by (#215): Chess960 with `chess960`, one of Lichess's variants when its Variant tag
    // names one and the reader was asked for them (variant.hpp), else standard chess.
    Variant variant = Variant::Standard;
    // The first problem met, empty when there was none. The moves read before it are kept: an illegal move ends its
    // line (the game, or the variation, whose other moves are left out).
    std::string error;
    std::size_t end = 0;  // where the game's text ends: the next game, if any, starts there
};

// The first game of `text`. With `variants`, a game of one of Lichess's variants is read by that variant's rules
// (#215); without, by chess's, as before: the Board and the programs' other readers hold chess games only until they
// learn the variants (a crazyhouse game then stops at its first drop).
[[nodiscard]] PgnRead readPgnGame(std::string_view text, bool variants = false);

// A text as UTF-8: as it is when it is valid UTF-8, else read as Windows-1252 (the code page of older PGN files).
[[nodiscard]] std::string utf8Text(std::string_view text);

// A comment's commands taken out into the move ([%clk], [%eval], [%emt], [%cal], [%csl]; any other kept verbatim in
// its notes), what is left of the text then going to its notes' comment after it, or, when it is a tournament's
// comment ("+0.35/18 1.234s, ..."), to its engine fields. A comment with the assistant's mark (ASSISTANT_MARK) goes
// to its own slot instead, beside the other. Returns that tournament comment's text, empty for another.
std::string applyMoveComment(std::string_view comment, ReplayMove& move);

}  // namespace fcg::study
