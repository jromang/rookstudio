#include "variant.hpp"

#include <algorithm>
#include <cctype>

#include "variant_detail.hpp"
#include "zobrist.hpp"

// The board of the variants (variant.hpp): bitboards and a square table, chess.hpp's attack tables, copy-make. A move
// is legal when the position after it keeps the variant's rules (no king left in check, no king exploded, no check
// given in racing kings...); antichess's compulsory captures filter the list. Fast enough for a game, a PGN reader and
// a test's engine (millions of moves a second), not for a search.

namespace fcg::study {

namespace {

using namespace variant_detail;

inline int polyglotPiece(int side, int kind) noexcept { return 2 * kind + (side == WHITE_SIDE ? 1 : 0); }

constexpr uint64_t CENTRE = bit(27) | bit(28) | bit(35) | bit(36);  // d4, e4, d5, e5
constexpr uint64_t DARK   = 0xAA55AA55AA55AA55ull;                  // a1 is dark
constexpr uint64_t LIGHT  = ~DARK;

inline uint64_t rookAttacks(int square, uint64_t occupied) noexcept {
    return chess::attacks::rook(chess::Square(square), chess::Bitboard(occupied)).getBits();
}
inline uint64_t bishopAttacks(int square, uint64_t occupied) noexcept {
    return chess::attacks::bishop(chess::Square(square), chess::Bitboard(occupied)).getBits();
}
inline uint64_t knightAttacks(int square) noexcept { return chess::attacks::knight(chess::Square(square)).getBits(); }
inline uint64_t kingAttacks(int square) noexcept { return chess::attacks::king(chess::Square(square)).getBits(); }
inline uint64_t pawnAttacks(int side, int square) noexcept {
    return chess::attacks::pawn(side == WHITE_SIDE ? chess::Color::WHITE : chess::Color::BLACK, chess::Square(square))
        .getBits();
}

// The keys a position of a variant adds to Polyglot's: its reserve, its promoted pieces, its checks given. Made once
// by a fixed generator (SplitMix64), so that a position's key is the same in every run.
struct ExtraKeys {
    uint64_t pocket[2][5][33]{};  // [side][kind][count], none for 0
    uint64_t promoted[64]{};
    uint64_t checks[2][4]{};  // [side][count], none for 0
};
constexpr ExtraKeys makeExtraKeys() {
    ExtraKeys keys;
    uint64_t state  = 0x215215215215215ull;
    const auto next = [&state] {
        state += 0x9E3779B97F4A7C15ull;
        uint64_t z = state;
        z          = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z          = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    };
    for (auto& side : keys.pocket)
        for (auto& kind : side)
            for (int n = 1; n < 33; ++n) kind[n] = next();
    for (auto& k : keys.promoted) k = next();
    for (auto& side : keys.checks)
        for (int n = 1; n < 4; ++n) side[n] = next();
    return keys;
}
constexpr ExtraKeys EXTRA = makeExtraKeys();

inline chess::Move normalMove(int from, int to) noexcept {
    return chess::Move(static_cast<uint16_t>((from << 6) | to));
}
inline chess::Move promotionMove(int from, int to, int kind) noexcept {
    if (kind == KING) return kingPromotion(from, to);
    return chess::Move(static_cast<uint16_t>(chess::Move::PROMOTION | ((kind - KNIGHT) << 12) | (from << 6) | to));
}
inline chess::Move enPassantMove(int from, int to) noexcept {
    return chess::Move(static_cast<uint16_t>(chess::Move::ENPASSANT | (from << 6) | to));
}
inline chess::Move castlingMove(int king, int rook) noexcept {
    return chess::Move(static_cast<uint16_t>(chess::Move::CASTLING | (king << 6) | rook));
}

// The squares in a straight line between two squares of a rank, both ends in.
uint64_t span(int a, int b) noexcept {
    uint64_t out = 0;
    for (int s = std::min(a, b); s <= std::max(a, b); ++s) out |= bit(s);
    return out;
}

// Variant names as a tag may write them: lowercase, the spaces, hyphens, underscores and dots taken out.
std::string squeezed(std::string_view value) {
    std::string out;
    for (const char c : value) {
        if (c == ' ' || c == '-' || c == '_' || c == '.' || c == '\t') continue;
        out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

}  // namespace

// --- Names ---

std::string_view variantName(Variant v) noexcept {
    switch (v) {
        case Variant::Chess960:
            return "Chess960";
        case Variant::ThreeCheck:
            return "Three-check";
        case Variant::KingOfTheHill:
            return "King of the Hill";
        case Variant::RacingKings:
            return "Racing Kings";
        case Variant::Horde:
            return "Horde";
        case Variant::Antichess:
            return "Antichess";
        case Variant::Atomic:
            return "Atomic";
        case Variant::Crazyhouse:
            return "Crazyhouse";
        default:
            return "Standard";
    }
}

std::string_view uciVariantName(Variant v) noexcept {
    switch (v) {
        case Variant::ThreeCheck:
            return "3check";
        case Variant::KingOfTheHill:
            return "kingofthehill";
        case Variant::RacingKings:
            return "racingkings";
        case Variant::Horde:
            return "horde";
        case Variant::Antichess:
            return "antichess";
        case Variant::Atomic:
            return "atomic";
        case Variant::Crazyhouse:
            return "crazyhouse";
        default:
            return "chess";
    }
}

std::optional<Variant> variantOfTag(std::string_view value) noexcept {
    const auto name = squeezed(value);
    // Each accepted spelling names the same rules as Lichess's variant; names of rules that differ (FICS's "suicide"
    // and "giveaway", "losing chess", "losers") are not among them.
    struct Name {
        std::string_view name;
        Variant variant;
    };
    static constexpr Name NAMES[] = {
        {"", Variant::Standard},
        {"standard", Variant::Standard},
        {"chess", Variant::Standard},
        {"normal", Variant::Standard},
        {"fromposition", Variant::Standard},
        {"chess960", Variant::Chess960},
        {"960", Variant::Chess960},
        {"fischerandom", Variant::Chess960},
        {"fischerrandom", Variant::Chess960},
        {"fischerrandomchess", Variant::Chess960},
        {"threecheck", Variant::ThreeCheck},
        {"3check", Variant::ThreeCheck},
        {"threecheckchess", Variant::ThreeCheck},
        {"kingofthehill", Variant::KingOfTheHill},
        {"koth", Variant::KingOfTheHill},
        {"racingkings", Variant::RacingKings},
        {"horde", Variant::Horde},
        {"hordechess", Variant::Horde},
        {"antichess", Variant::Antichess},
        {"atomic", Variant::Atomic},
        {"atomicchess", Variant::Atomic},
        {"crazyhouse", Variant::Crazyhouse},
    };
    for (const auto& n : NAMES)
        if (n.name == name) return n.variant;
    return std::nullopt;
}

std::string_view variantStartFen(Variant v) noexcept {
    switch (v) {
        case Variant::ThreeCheck:
            return "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 +0+0";
        case Variant::RacingKings:
            return "8/8/8/8/8/8/krbnNBRK/qrbnNBRQ w - - 0 1";
        case Variant::Horde:
            return "rnbqkbnr/pppppppp/8/1PP2PP1/PPPPPPPP/PPPPPPPP/PPPPPPPP/PPPPPPPP w kq - 0 1";
        case Variant::Antichess:
            return "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 0 1";
        case Variant::Crazyhouse:
            return "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR[] w KQkq - 0 1";
        default:
            return "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    }
}

std::string_view GameEnd::result() const noexcept {
    switch (outcome) {
        case Outcome::WhiteWins:
            return "1-0";
        case Outcome::BlackWins:
            return "0-1";
        case Outcome::Draw:
            return "1/2-1/2";
        default:
            return "*";
    }
}

std::string_view endReasonText(EndReason reason) noexcept {
    switch (reason) {
        case EndReason::Checkmate:
            return "checkmate";
        case EndReason::Stalemate:
            return "stalemate";
        case EndReason::ThirdCheck:
            return "the third check";
        case EndReason::KingInCentre:
            return "a king in the centre";
        case EndReason::KingReachedGoal:
            return "a king on the eighth rank";
        case EndReason::BothKingsReachedGoal:
            return "both kings on the eighth rank";
        case EndReason::HordeDestroyed:
            return "nothing left of the horde";
        case EndReason::NoPiecesLeft:
            return "no pieces left";
        case EndReason::NoMove:
            return "no move left";
        case EndReason::KingExploded:
            return "a king exploded";
        case EndReason::InsufficientMaterial:
            return "insufficient material";
        case EndReason::FiftyMoves:
            return "the 50-move rule";
        case EndReason::Repetition:
            return "threefold repetition";
        default:
            return "";
    }
}

// --- The board ---

VariantBoard::VariantBoard(Variant variant) {
    const bool read = setFen(variantStartFen(variant), variant);
    (void)read;  // every start position reads
}

uint64_t VariantBoard::pawnAttackSquares(int side, int square) noexcept { return pawnAttacks(side, square); }

void VariantBoard::put(int square, int side, int kind) noexcept {
    if (board_[square]) remove(square);
    board_[square] = static_cast<uint8_t>(1 + kind + 6 * side);
    bb_[side][kind] |= bit(square);
    occ_[side] |= bit(square);
    key_ ^= zobrist::piece(polyglotPiece(side, kind), square);
}

void VariantBoard::remove(int square) noexcept {
    const auto piece = board_[square];
    if (!piece) return;
    const int side = sideOf(piece), kind = kindOf(piece);
    board_[square] = 0;
    bb_[side][kind] &= ~bit(square);
    occ_[side] &= ~bit(square);
    key_ ^= zobrist::piece(polyglotPiece(side, kind), square);
    if (promoted_ & bit(square)) setPromoted(square, false);
}

void VariantBoard::setPocket(int side, int kind, int n) noexcept {
    n = std::clamp(n, 0, 32);
    key_ ^= EXTRA.pocket[side][kind][pocket_[side][kind]] ^ EXTRA.pocket[side][kind][n];
    pocket_[side][kind] = static_cast<uint8_t>(n);
}

void VariantBoard::setChecks(int side, int n) noexcept {
    n = std::clamp(n, 0, 3);
    key_ ^= EXTRA.checks[side][checks_[side]] ^ EXTRA.checks[side][n];
    checks_[side] = static_cast<uint8_t>(n);
}

void VariantBoard::setPromoted(int square, bool on) noexcept {
    if (((promoted_ >> square) & 1) == (on ? 1u : 0u)) return;
    promoted_ ^= bit(square);
    key_ ^= EXTRA.promoted[square];
}

void VariantBoard::setEnPassant(int square) noexcept {
    if (ep_ >= 0) key_ ^= zobrist::enPassant(fileOf(ep_));
    ep_ = static_cast<int8_t>(square);
    if (ep_ >= 0) key_ ^= zobrist::enPassant(fileOf(ep_));
}

void VariantBoard::dropRight(int side, int which) noexcept {
    if (rook_[side][which] < 0) return;
    rook_[side][which] = -1;
    key_ ^= zobrist::castling(2 * side + which);
}

int VariantBoard::kingSquare(int side) const noexcept { return bb_[side][KING] ? lowest(bb_[side][KING]) : -1; }

bool VariantBoard::operator==(const VariantBoard& o) const noexcept {
    return variant_ == o.variant_ && std::equal(std::begin(board_), std::end(board_), std::begin(o.board_)) &&
           promoted_ == o.promoted_ && std::equal(&pocket_[0][0], &pocket_[0][0] + 10, &o.pocket_[0][0]) &&
           checks_[0] == o.checks_[0] && checks_[1] == o.checks_[1] && rook_[0][0] == o.rook_[0][0] &&
           rook_[0][1] == o.rook_[0][1] && rook_[1][0] == o.rook_[1][0] && rook_[1][1] == o.rook_[1][1] &&
           ep_ == o.ep_ && stm_ == o.stm_ && halfmove_ == o.halfmove_ && fullmove_ == o.fullmove_;
}

uint64_t VariantBoard::attackersTo(int square, int by, uint64_t occupied) const noexcept {
    return (pawnAttacks(1 - by, square) & bb_[by][PAWN]) | (knightAttacks(square) & bb_[by][KNIGHT]) |
           (bishopAttacks(square, occupied) & (bb_[by][BISHOP] | bb_[by][QUEEN])) |
           (rookAttacks(square, occupied) & (bb_[by][ROOK] | bb_[by][QUEEN])) | (kingAttacks(square) & bb_[by][KING]);
}

bool VariantBoard::attacked(int square, int by, uint64_t occupied) const noexcept {
    if (variant_ == Variant::Atomic) {
        // A king takes nothing in atomic: its own squares are no threat.
        return (attackersTo(square, by, occupied) & ~bb_[by][KING]) != 0;
    }
    return attackersTo(square, by, occupied) != 0;
}

// Whether `side`'s king is attacked as the variant counts it. In atomic, a king beside the other is never in check:
// taking it would explode the taker's king too.
bool VariantBoard::kingAttacked(int side) const noexcept {
    if (variant_ == Variant::Antichess) return false;
    const int king = kingSquare(side);
    if (king < 0) return false;
    if (variant_ == Variant::Atomic) {
        const int other = kingSquare(1 - side);
        if (other >= 0 && (kingAttacks(king) & bit(other))) return false;
    }
    return attacked(king, 1 - side, occupied());
}

bool VariantBoard::inCheck() const noexcept { return variantHasCheck(variant_) && kingAttacked(stm_); }

bool VariantBoard::isCapture(chess::Move move) const noexcept {
    const auto p = parts(move);
    switch (p.kind) {
        case MoveKind::EnPassant:
            return true;
        case MoveKind::Normal:
        case MoveKind::Promotion:
        case MoveKind::KingPromotion:
            return board_[p.to] != 0 && sideOf(board_[p.to]) != stm_;
        default:
            return false;
    }
}

// --- The moves ---

void VariantBoard::castlingMoves(VariantMoves& out) const {
    if (variant_ == Variant::Antichess || variant_ == Variant::RacingKings) return;
    const int us = stm_, them = 1 - us;
    const int king = kingSquare(us);
    if (king < 0 || kingAttacked(us)) return;
    const int back = us == WHITE_SIDE ? 0 : 56;
    for (int which = 0; which < 2; ++which) {
        const int rook = rook_[us][which];
        if (rook < 0) continue;
        const int king_to = back + (which == 0 ? 6 : 2), rook_to = back + (which == 0 ? 5 : 3);
        // Every square the king and the rook go through or to is empty, but for them.
        const uint64_t others = occupied() & ~bit(king) & ~bit(rook);
        if ((span(king, king_to) | span(rook, rook_to)) & others) continue;
        // The king goes through no square attacked; where it stops, the position after the move says.
        bool safe = true;
        for (uint64_t path = span(king, king_to) & ~bit(king) & ~bit(king_to); path && safe; path &= path - 1) {
            const int s = lowest(path);
            if (variant_ == Variant::Atomic) {
                const int other = kingSquare(them);
                if (other >= 0 && (kingAttacks(s) & bit(other))) continue;
            }
            safe = !attacked(s, them, occupied() & ~bit(king));
        }
        if (safe) out.push(castlingMove(king, rook));
    }
}

void VariantBoard::pseudoMoves(VariantMoves& out) const {
    const int us = stm_, them = 1 - us;
    const uint64_t own = occ_[us], enemy = occ_[them], all = own | enemy, empty = ~all;
    const bool antichess     = variant_ == Variant::Antichess;
    const int up             = us == WHITE_SIDE ? 8 : -8;
    const uint64_t last_rank = us == WHITE_SIDE ? RANK_8 : RANK_1;
    const auto add_pawn      = [&](int from, int to) {
        if (bit(to) & last_rank) {
            for (int kind = QUEEN; kind >= KNIGHT; --kind) out.push(promotionMove(from, to, kind));
            if (antichess) out.push(kingPromotion(from, to));
        } else {
            out.push(normalMove(from, to));
        }
    };
    for (uint64_t pawns = bb_[us][PAWN]; pawns; pawns &= pawns - 1) {
        const int from = lowest(pawns);
        const int one  = from + up;
        if (one >= 0 && one < 64 && (empty & bit(one))) {
            add_pawn(from, one);
            const int rank = us == WHITE_SIDE ? rankOf(from) : 7 - rankOf(from);
            // From the second rank, and in horde from White's first too.
            if (rank == 1 || (rank == 0 && variant_ == Variant::Horde && us == WHITE_SIDE)) {
                const int two = one + up;
                if (empty & bit(two)) out.push(normalMove(from, two));
            }
        }
        const uint64_t hits = pawnAttacks(us, from);
        for (uint64_t t = hits & enemy; t; t &= t - 1) add_pawn(from, lowest(t));
        if (ep_ >= 0 && (hits & bit(ep_))) out.push(enPassantMove(from, ep_));
    }
    for (uint64_t b = bb_[us][KNIGHT]; b; b &= b - 1) {
        const int from = lowest(b);
        for (uint64_t t = knightAttacks(from) & ~own; t; t &= t - 1) out.push(normalMove(from, lowest(t)));
    }
    for (uint64_t b = bb_[us][BISHOP]; b; b &= b - 1) {
        const int from = lowest(b);
        for (uint64_t t = bishopAttacks(from, all) & ~own; t; t &= t - 1) out.push(normalMove(from, lowest(t)));
    }
    for (uint64_t b = bb_[us][ROOK]; b; b &= b - 1) {
        const int from = lowest(b);
        for (uint64_t t = rookAttacks(from, all) & ~own; t; t &= t - 1) out.push(normalMove(from, lowest(t)));
    }
    for (uint64_t b = bb_[us][QUEEN]; b; b &= b - 1) {
        const int from = lowest(b);
        for (uint64_t t = (rookAttacks(from, all) | bishopAttacks(from, all)) & ~own; t; t &= t - 1)
            out.push(normalMove(from, lowest(t)));
    }
    // In atomic a king takes nothing: it would explode.
    const uint64_t king_targets = variant_ == Variant::Atomic ? empty : ~own;
    for (uint64_t b = bb_[us][KING]; b; b &= b - 1) {
        const int from = lowest(b);
        for (uint64_t t = kingAttacks(from) & king_targets; t; t &= t - 1) out.push(normalMove(from, lowest(t)));
    }
    castlingMoves(out);
    if (variant_ == Variant::Crazyhouse) {
        for (int kind = PAWN; kind <= QUEEN; ++kind) {
            if (!pocket_[us][kind]) continue;
            const uint64_t squares = kind == PAWN ? empty & ~RANK_1 & ~RANK_8 : empty;
            for (uint64_t t = squares; t; t &= t - 1) out.push(dropMove(kind, lowest(t)));
        }
    }
}

bool VariantBoard::legalAfter(chess::Move move) const {
    const int us = stm_, them = 1 - us;
    switch (variant_) {
        case Variant::Antichess:
            return true;
        case Variant::Horde:
            if (us == WHITE_SIDE) return true;  // White has no king
            break;
        default:
            break;
    }
    VariantBoard next = *this;
    next.apply(move, false);
    if (variant_ == Variant::Atomic) {
        if (!next.bb_[us][KING]) return false;   // its own king exploded
        if (!next.bb_[them][KING]) return true;  // the other's did: the game is won
        return !next.kingAttacked(us);
    }
    if (next.kingAttacked(us)) return false;
    // In racing kings no move gives check.
    if (variant_ == Variant::RacingKings && next.kingAttacked(them)) return false;
    return true;
}

bool VariantBoard::blackCanReachGoal() const {
    VariantMoves moves;
    pseudoMoves(moves);
    for (const auto m : moves) {
        const auto p = parts(m);
        if (p.kind == MoveKind::Normal && board_[p.from] == 1 + KING + 6 && rankOf(p.to) == 7 && legalAfter(m))
            return true;
    }
    return false;
}

bool VariantBoard::variantOver() const {
    switch (variant_) {
        case Variant::ThreeCheck:
            return checks_[0] >= 3 || checks_[1] >= 3;
        case Variant::KingOfTheHill:
            return ((bb_[0][KING] | bb_[1][KING]) & CENTRE) != 0;
        case Variant::RacingKings: {
            const bool white = bb_[WHITE_SIDE][KING] & RANK_8, black = bb_[BLACK_SIDE][KING] & RANK_8;
            if (black) return true;
            if (!white) return false;
            return stm_ == WHITE_SIDE || !blackCanReachGoal();
        }
        case Variant::Horde:
            return occ_[WHITE_SIDE] == 0;
        case Variant::Antichess:
            return occ_[0] == 0 || occ_[1] == 0;
        case Variant::Atomic:
            return !bb_[WHITE_SIDE][KING] || !bb_[BLACK_SIDE][KING];
        default:
            return false;
    }
}

void VariantBoard::legalMoves(VariantMoves& out) const {
    out.size = 0;
    if (variantOver()) return;
    VariantMoves pseudo;
    pseudoMoves(pseudo);
    bool capture = false;
    for (const auto m : pseudo) {
        if (!legalAfter(m)) continue;
        out.push(m);
        if (variant_ == Variant::Antichess && !capture && isCapture(m)) capture = true;
    }
    // Antichess: a side that can take must take.
    if (capture) {
        int kept = 0;
        for (int i = 0; i < out.size; ++i)
            if (isCapture(out.moves[static_cast<std::size_t>(i)]))
                out.moves[static_cast<std::size_t>(kept++)] = out.moves[static_cast<std::size_t>(i)];
        out.size = kept;
    }
}

std::vector<chess::Move> VariantBoard::legalMoves() const {
    VariantMoves moves;
    legalMoves(moves);
    return {moves.begin(), moves.end()};
}

bool VariantBoard::isLegal(chess::Move move) const {
    VariantMoves moves;
    legalMoves(moves);
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}

bool VariantBoard::hasLegalMove() const {
    VariantMoves moves;
    legalMoves(moves);
    return !moves.empty();
}

void VariantBoard::play(chess::Move move) { apply(move, true); }

void VariantBoard::apply(chess::Move move, bool exact_ep) {
    const int us = stm_, them = 1 - us;
    auto p = parts(move);
    // A move that is none here (a damaged record's): the side passes, the board kept whole.
    if (p.kind == MoveKind::Drop ? board_[p.to] || !pocket_[us][p.promotion]
                                 : p.kind != MoveKind::Null && (!board_[p.from] || sideOf(board_[p.from]) != us))
        p.kind = MoveKind::Null;
    if (p.kind == MoveKind::Castling && (kindOf(board_[p.from]) != KING || board_[p.to] != 1 + ROOK + 6 * us))
        p.kind = MoveKind::Null;
    setEnPassant(-1);
    bool reset = false;  // a capture or a pawn's move: the 50-move count starts again
    if (p.kind == MoveKind::Drop) {
        put(p.to, us, p.promotion);
        setPocket(us, p.promotion, pocket_[us][p.promotion] - 1);
    } else if (p.kind == MoveKind::Castling) {
        const int back       = us == WHITE_SIDE ? 0 : 56;
        const int short_side = fileOf(p.to) > fileOf(p.from) ? 1 : 0;
        remove(p.from);
        remove(p.to);
        put(back + (short_side ? 6 : 2), us, KING);
        put(back + (short_side ? 5 : 3), us, ROOK);
        dropRight(us, 0);
        dropRight(us, 1);
    } else if (p.kind != MoveKind::Null) {
        const uint8_t piece     = board_[p.from];
        const int kind          = kindOf(piece);
        const bool was_promoted = promoted_ & bit(p.from);
        // The squares something leaves or is taken from: the castling rights they held go.
        uint64_t touched = bit(p.from) | bit(p.to);
        int taken_square = -1;
        if (p.kind == MoveKind::EnPassant) {
            taken_square = p.to - (us == WHITE_SIDE ? 8 : -8);
        } else if (board_[p.to]) {
            taken_square = p.to;
        }
        if (taken_square >= 0) {
            touched |= bit(taken_square);
            if (variant_ == Variant::Crazyhouse) {
                const int taken = (promoted_ & bit(taken_square)) ? PAWN : kindOf(board_[taken_square]);
                if (taken != KING) setPocket(us, taken, pocket_[us][taken] + 1);
            }
            remove(taken_square);
            reset = true;
        }
        if (kind == PAWN) reset = true;
        remove(p.from);
        if (p.kind == MoveKind::Promotion || p.kind == MoveKind::KingPromotion) {
            put(p.to, us, p.promotion);
            if (variant_ == Variant::Crazyhouse) setPromoted(p.to, true);
        } else {
            put(p.to, us, kind);
            if (was_promoted) setPromoted(p.to, true);
        }
        // Atomic: the capture explodes the piece that took and every piece around but the pawns.
        if (variant_ == Variant::Atomic && taken_square >= 0) {
            remove(p.to);
            const uint64_t around = kingAttacks(p.to) & occupied() & ~(bb_[0][PAWN] | bb_[1][PAWN]);
            for (uint64_t b = around; b; b &= b - 1) remove(lowest(b));
            touched |= around;
        }
        // The castling rights of a rook that moved or went, or of a king that moved or exploded.
        for (int side = 0; side < 2; ++side) {
            for (int which = 0; which < 2; ++which) {
                if (rook_[side][which] >= 0 && (touched & bit(rook_[side][which]))) dropRight(side, which);
            }
        }
        if (kind == KING) {
            dropRight(us, 0);
            dropRight(us, 1);
        }
        for (int side = 0; side < 2; ++side) {
            if ((rook_[side][0] >= 0 || rook_[side][1] >= 0) && !bb_[side][KING]) {
                dropRight(side, 0);
                dropRight(side, 1);
            }
        }
        // A pawn that went two squares: the square behind it, while a pawn can take there.
        if (kind == PAWN && std::abs(p.to - p.from) == 16 &&
            !(variant_ == Variant::Horde && us == WHITE_SIDE && rankOf(p.from) == 0)) {
            const int behind = (p.from + p.to) / 2;
            if (pawnAttacks(us, behind) & bb_[them][PAWN]) setEnPassant(behind);
        }
    }
    halfmove_ = reset ? 0 : static_cast<uint16_t>(std::min(halfmove_ + 1, 9999));
    if (us == BLACK_SIDE) fullmove_ = static_cast<uint16_t>(std::min(fullmove_ + 1, 9999));
    stm_ = static_cast<uint8_t>(them);
    key_ ^= zobrist::whiteToMove();
    // Three-check: a move that gives check counts.
    if (variant_ == Variant::ThreeCheck && p.kind != MoveKind::Null && kingAttacked(them))
        setChecks(us, checks_[us] + 1);
    // The en passant square stays only when the side to move can take there, legally.
    if (ep_ >= 0 && exact_ep) {
        bool can = false;
        for (uint64_t b = pawnAttacks(us, ep_) & bb_[them][PAWN]; b && !can; b &= b - 1)
            can = variant_ == Variant::Antichess || legalAfter(enPassantMove(lowest(b), ep_));
        if (!can) setEnPassant(-1);
    }
}

// --- The end ---

GameEnd VariantBoard::end() const {
    const auto won = [](int side, EndReason why) {
        return GameEnd{side == WHITE_SIDE ? Outcome::WhiteWins : Outcome::BlackWins, why};
    };
    switch (variant_) {
        case Variant::ThreeCheck:
            if (checks_[WHITE_SIDE] >= 3) return won(WHITE_SIDE, EndReason::ThirdCheck);
            if (checks_[BLACK_SIDE] >= 3) return won(BLACK_SIDE, EndReason::ThirdCheck);
            break;
        case Variant::KingOfTheHill:
            if (bb_[WHITE_SIDE][KING] & CENTRE) return won(WHITE_SIDE, EndReason::KingInCentre);
            if (bb_[BLACK_SIDE][KING] & CENTRE) return won(BLACK_SIDE, EndReason::KingInCentre);
            break;
        case Variant::RacingKings: {
            const bool white = bb_[WHITE_SIDE][KING] & RANK_8, black = bb_[BLACK_SIDE][KING] & RANK_8;
            if (white && black) return {Outcome::Draw, EndReason::BothKingsReachedGoal};
            if (black) return won(BLACK_SIDE, EndReason::KingReachedGoal);
            if (white && (stm_ == WHITE_SIDE || !blackCanReachGoal()))
                return won(WHITE_SIDE, EndReason::KingReachedGoal);
            break;
        }
        case Variant::Horde:
            if (!occ_[WHITE_SIDE]) return won(BLACK_SIDE, EndReason::HordeDestroyed);
            break;
        case Variant::Antichess:
            if (!occ_[stm_]) return won(stm_, EndReason::NoPiecesLeft);
            if (!occ_[1 - stm_]) return won(1 - stm_, EndReason::NoPiecesLeft);  // a position set up so
            break;
        case Variant::Atomic:
            if (!bb_[WHITE_SIDE][KING]) return won(BLACK_SIDE, EndReason::KingExploded);
            if (!bb_[BLACK_SIDE][KING]) return won(WHITE_SIDE, EndReason::KingExploded);
            break;
        default:
            break;
    }
    if (!hasLegalMove()) {
        if (variant_ == Variant::Antichess) return won(stm_, EndReason::NoMove);
        if (inCheck()) return won(1 - stm_, EndReason::Checkmate);
        return {Outcome::Draw, EndReason::Stalemate};
    }
    if (insufficientMaterial()) return {Outcome::Draw, EndReason::InsufficientMaterial};
    if (halfmove_ >= 100 && variant_ != Variant::Crazyhouse) return {Outcome::Draw, EndReason::FiftyMoves};
    return {};
}

bool VariantBoard::insufficientMaterial() const noexcept {
    const uint64_t kings = bb_[0][KING] | bb_[1][KING];
    const uint64_t all   = occupied();
    const auto bishops   = [this](int side) { return bb_[side][BISHOP]; };
    switch (variant_) {
        case Variant::Standard:
        case Variant::Chess960: {
            const uint64_t heavy =
                bb_[0][PAWN] | bb_[1][PAWN] | bb_[0][ROOK] | bb_[1][ROOK] | bb_[0][QUEEN] | bb_[1][QUEEN];
            if (heavy) return false;
            const uint64_t knights     = bb_[0][KNIGHT] | bb_[1][KNIGHT];
            const uint64_t all_bishops = bishops(0) | bishops(1);
            if (count(knights | all_bishops) <= 1) return true;
            // Bishops alone, all on squares of one colour: no mate is possible.
            return !knights && (!(all_bishops & DARK) || !(all_bishops & LIGHT));
        }
        case Variant::ThreeCheck:
            return all == kings;  // any other piece can give check
        case Variant::Crazyhouse:
            return all == kings && std::all_of(&pocket_[0][0], &pocket_[0][0] + 10, [](uint8_t n) { return n == 0; });
        case Variant::Antichess: {
            // Only bishops, each side's on squares of a colour the other's never stand on: nothing can be taken
            // any more, and neither side can lose its pieces.
            if (all != (bishops(0) | bishops(1)) || !bishops(0) || !bishops(1)) return false;
            return (!(bishops(0) & DARK) && !(bishops(1) & LIGHT)) || (!(bishops(0) & LIGHT) && !(bishops(1) & DARK));
        }
        case Variant::Atomic:
            return cannotWin(WHITE_SIDE) && cannotWin(BLACK_SIDE);
        default:
            return false;  // king of the hill, racing kings: a king can always walk; horde: Black can always take
    }
}

bool VariantBoard::cannotWin(int side) const noexcept {
    const int them      = 1 - side;
    const uint64_t ours = occ_[side] & ~bb_[side][KING], theirs = occ_[them] & ~bb_[them][KING];
    switch (variant_) {
        case Variant::Standard:
        case Variant::Chess960: {
            if (!ours) return true;
            if (insufficientMaterial()) return true;
            // A single minor piece against a lone king cannot mate.
            const bool minor_only = !(ours & ~(bb_[side][KNIGHT] | bb_[side][BISHOP]));
            return minor_only && count(ours) == 1 && !theirs;
        }
        case Variant::ThreeCheck:
            return !ours;
        case Variant::Crazyhouse:
            return insufficientMaterial();
        case Variant::Antichess:
            return insufficientMaterial();
        case Variant::Horde: {
            if (side == BLACK_SIDE) return false;
            if (!occ_[WHITE_SIDE]) return true;
            // One piece, no pawn, against a lone king: nothing to mate with.
            return !bb_[WHITE_SIDE][PAWN] && count(occ_[WHITE_SIDE]) == 1 && !theirs;
        }
        case Variant::Atomic: {
            if (!bb_[them][KING]) return false;  // already won
            if (!ours) return true;              // a king alone takes nothing and mates nothing
            if (theirs) {
                // Pieces beside the other king can be blown up, unless only bishops remain that never meet: each
                // side's on squares of a colour the other's never stand on.
                const uint64_t all = occupied(), kings = bb_[0][KING] | bb_[1][KING];
                const uint64_t ob = bb_[side][BISHOP], tb = bb_[them][BISHOP];
                if (all == (ob | tb | kings) && ob && tb)
                    return (!(ob & DARK) && !(tb & LIGHT)) || (!(ob & LIGHT) && !(tb & DARK));
                return false;
            }
            // Against a lone king: a queen or a pawn (a queen to be) mates, a single knight, bishop or rook does not,
            // nor do two knights.
            if (bb_[side][QUEEN] || bb_[side][PAWN]) return false;
            if (count(ours) == 1) return true;
            return ours == bb_[side][KNIGHT] && count(ours) <= 2;
        }
        default:
            return false;
    }
}

GameEnd gameEnd(const VariantBoard& board, std::span<const uint64_t> earlier) {
    const auto end = board.end();
    if (end.over()) return end;
    if (repetitions(board.key(), earlier) >= 3) return {Outcome::Draw, EndReason::Repetition};
    return {};
}

int repetitions(uint64_t key, std::span<const uint64_t> earlier) noexcept {
    return 1 + static_cast<int>(std::count(earlier.begin(), earlier.end(), key));
}

uint64_t variantPerft(const VariantBoard& board, int depth) {
    if (depth <= 0) return 1;
    VariantMoves moves;
    board.legalMoves(moves);
    if (depth == 1) return static_cast<uint64_t>(moves.size);
    uint64_t nodes = 0;
    for (const auto m : moves) nodes += variantPerft(board.after(m), depth - 1);
    return nodes;
}

}  // namespace fcg::study
