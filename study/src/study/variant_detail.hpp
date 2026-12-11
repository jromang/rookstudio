#pragma once

// What the files of the variants' rules share (variant.cpp, variant_notation.cpp): squares, pieces and a move's parts.

#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

#include <chess.hpp>

#include "variant.hpp"

namespace fcg::study::variant_detail {

inline int lowest(uint64_t b) noexcept { return __builtin_ctzll(b); }
inline int count(uint64_t b) noexcept { return __builtin_popcountll(b); }
constexpr uint64_t bit(int square) noexcept { return uint64_t{1} << square; }
inline int fileOf(int square) noexcept { return square & 7; }
inline int rankOf(int square) noexcept { return square >> 3; }
inline int kindOf(uint8_t piece) noexcept { return (piece - 1) % 6; }
inline int sideOf(uint8_t piece) noexcept { return (piece - 1) / 6; }

constexpr uint64_t RANK_1 = 0xFFull;
constexpr uint64_t RANK_8 = 0xFFull << 56;
constexpr char LETTERS[]  = "PNBRQK";

inline std::string squareName(int square) {
    return {static_cast<char>('a' + fileOf(square)), static_cast<char>('1' + rankOf(square))};
}
// "e4" into 28; -1 for none.
inline int squareOf(std::string_view s) noexcept {
    if (s.size() != 2 || s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8') return -1;
    return (s[1] - '1') * 8 + (s[0] - 'a');
}
// A piece's letter, either case, into its kind; NO_KIND for none.
inline int kindOfLetter(char c) noexcept {
    switch (std::toupper(static_cast<unsigned char>(c))) {
        case 'P':
            return PAWN;
        case 'N':
            return KNIGHT;
        case 'B':
            return BISHOP;
        case 'R':
            return ROOK;
        case 'Q':
            return QUEEN;
        case 'K':
            return KING;
        default:
            return NO_KIND;
    }
}

// A move's parts, as variant.hpp encodes them.
enum class MoveKind : uint8_t { Normal, Promotion, EnPassant, Castling, Drop, KingPromotion, Null };
struct Parts {
    MoveKind kind;
    int from;
    int to;
    int promotion;  // the piece a pawn becomes, or the piece dropped; NO_KIND for another move
};
inline Parts parts(chess::Move move) noexcept {
    const int raw  = move.move();
    const int from = (raw >> 6) & 63, to = raw & 63;
    if (raw == chess::Move::NULL_MOVE) return {MoveKind::Null, from, to, NO_KIND};
    if (isDrop(move)) return {MoveKind::Drop, to, to, dropKind(move)};
    if (isKingPromotion(move)) return {MoveKind::KingPromotion, from, to, KING};
    switch (raw & 0xC000) {
        case chess::Move::PROMOTION:
            return {MoveKind::Promotion, from, to, ((raw >> 12) & 3) + KNIGHT};
        case chess::Move::ENPASSANT:
            return {MoveKind::EnPassant, from, to, NO_KIND};
        case chess::Move::CASTLING:
            return {MoveKind::Castling, from, to, NO_KIND};
        default:
            return {MoveKind::Normal, from, to, NO_KIND};
    }
}

}  // namespace fcg::study::variant_detail
