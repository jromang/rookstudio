#pragma once

// The annotation symbols (NAGs, #182, mockup M19, board 1): the sign each standard one is shown and printed with, those
// shown before their move, the pairs of a side (White's even, Black's odd), and those typed after a move. The PGN
// standard's $1 to $139, and $140 to $154 as proposed with it (with the idea, better is, novelty...); a number past
// them means different things to different programs: shown as "$N", kept as it is.

#include <cstdint>
#include <optional>
#include <string_view>

namespace fcg::study {

// A diagram after the move (#183): the PDF draws one there, and the Board's notation a small one.
inline constexpr uint8_t DIAGRAM_NAG = 220;

// Its sign ("!", "⩲", "↑", "⌓"), empty for a number without one.
[[nodiscard]] std::string_view nagSign(uint8_t nag) noexcept;
// Shown before the move it is written after in PGN: with the idea, aimed against, better is, worse is, equivalent is,
// the editor's remark ($140 to $145).
[[nodiscard]] constexpr bool nagBefore(uint8_t nag) noexcept { return nag >= 140 && nag <= 145; }
// A judgement of the move ($1 to $9), of the position ($10 to $21): one of each at most on a move.
[[nodiscard]] constexpr bool nagJudgesMove(uint8_t nag) noexcept { return nag >= 1 && nag <= 9; }
[[nodiscard]] constexpr bool nagJudgesPosition(uint8_t nag) noexcept { return nag >= 10 && nag <= 21; }
// The other side's of a pair (zugzwang, space, development, initiative, attack, compensation, counterplay, time
// trouble...), none for a symbol of no side.
[[nodiscard]] std::optional<uint8_t> nagOtherSide(uint8_t nag) noexcept;
// Of a pair given by White's number, the side's (`black`: the odd one).
[[nodiscard]] constexpr uint8_t nagOfSide(uint8_t white_nag, bool black) noexcept {
    return static_cast<uint8_t>(white_nag + (black ? 1 : 0));
}
// What signs typed after a move make, "+=" for $14; and whether more signs may follow ("+" may begin "+=", "+-" or
// "+/-"): none, and no prefix, for signs that make nothing.
struct NagTyped {
    std::optional<uint8_t> nag;
    bool prefix = false;
};
[[nodiscard]] NagTyped nagTyped(std::string_view signs) noexcept;
// A sign typed as one character ("±", "∓", "∞") or one of those that begin a typed symbol.
[[nodiscard]] bool nagSignChar(char32_t c) noexcept;

}  // namespace fcg::study
