#pragma once

// The rules of the variants Lichess plays (#215, mockup M28, board "Variants", points 8 and 9): three-check, king of
// the hill, racing kings, horde, antichess, atomic and crazyhouse, with standard chess and Chess960 through the same
// board. What a game of them needs: the start position, the legal moves (crazyhouse's drops among them), a move
// played, the end of the game and why (the third check, a king in the centre, a king exploded...), the draws as each
// variant has them, and the notation: SAN and UCI, FEN (three-check's checks, crazyhouse's reserve) and the PGN's
// Variant tag.
//
// Our own code, on chess.hpp's attack tables. The rules were read in Lichess's pages on its variants
// (lichess.org/variant and the page of each), in the variants' descriptions (Wikipedia's pages on them), and checked
// against Lichess's games (its monthly databases, CC0), as Lichess plays them today:
//
// - three-check: the third check given wins;
// - king of the hill: a king that reaches d4, e4, d5 or e5 wins;
// - racing kings: no move may give check, the first king on the 8th rank wins, but when White's king gets there first
//   Black has one more move, and a black king there too draws;
// - horde: White's 36 pawns and no king against Black's army; White's pawns on the first rank may also go two squares
//   (no en passant after it); White loses when nothing of it is left, Black when mated;
// - antichess: captures are compulsory, the king is a piece like the others (no check, no castling, a pawn may promote
//   to a king); a side with nothing left, or no move, wins;
// - atomic: a capture explodes the capturing piece and every piece on the squares around the capture's square but
//   the pawns, the piece taken being gone too (and only the pawns taken or taking); a king may not capture, the kings
//   may stand side by side (neither is then in check), a move that explodes one's own king is illegal, and one that
//   explodes the other king wins;
// - crazyhouse: a piece taken goes to the reserve of the side that took it, which may drop it on an empty square in
//   place of a move (a pawn not on the first or last rank); a promoted piece taken goes back as a pawn; no 50-move
//   rule.
//
// The draws: stalemate (a draw but in antichess, where it wins), the 50-move rule (none in crazyhouse), the material
// that leaves neither side a way to win as each variant has it, which Lichess applies by themselves, and the threefold
// repetition, which Lichess claims for its players. The figures of the tests are published perft figures and
// positions checked with python-chess, run beside RookStudio, never part of it: no code of python-chess,
// Fairy-Stockfish or Lichess (GPL and AGPL) is in this file.
//
// A move is a chess::Move, the 16 bits chess.hpp gives a move, so that a game's tree, its variations and every list of
// moves hold a variant's moves as they hold chess's. Two kinds of move are encoded where chess.hpp makes none: a drop
// (its square as both ends, the piece above them: dropMove()) and a pawn promoted to a king (antichess:
// kingPromotion()). chess.hpp knows neither: a board of a variant plays its moves on a VariantBoard, never on a
// chess::Board.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

#include "scan_board.hpp"

namespace fcg::study {

enum class Variant : uint8_t {
    Standard,
    Chess960,
    ThreeCheck,
    KingOfTheHill,
    RacingKings,
    Horde,
    Antichess,
    Atomic,
    Crazyhouse,
};
inline constexpr int VARIANT_COUNT = 9;

// The seven of Lichess's own, Chess960 and standard chess left out.
[[nodiscard]] constexpr bool lichessVariant(Variant v) noexcept {
    return v != Variant::Standard && v != Variant::Chess960;
}

// The name the PGN's Variant tag gives it, as Lichess writes it ("Three-check", "King of the Hill", "Racing Kings",
// "Horde", "Antichess", "Atomic", "Crazyhouse", "Chess960"); "Standard" for standard chess, which has no tag.
[[nodiscard]] std::string_view variantName(Variant v) noexcept;
// Its name in an engine's UCI_Variant option (Fairy-Stockfish's: "3check", "kingofthehill", "racingkings", "horde",
// "antichess", "atomic", "crazyhouse"; "chess" for standard chess and Chess960, the latter with UCI_Chess960).
[[nodiscard]] std::string_view uciVariantName(Variant v) noexcept;
// The variant a Variant tag names: Lichess's names and the usual other spellings of the same rules, in any case, with
// or without spaces and hyphens ("3-check", "threecheck", "KOTH", "kingofthehill", "Racing Kings", "anti chess",
// "Crazy House", "fischerandom", "Chess 960"), standard chess for "Standard", "Chess", "Normal", "From Position" and an
// empty one. nullopt for a name of other rules, among them those that differ in a detail from a variant here: FICS's
// suicide and giveaway, or losing chess, whose castling or stalemate are not antichess's.
[[nodiscard]] std::optional<Variant> variantOfTag(std::string_view value) noexcept;
// Its start position, as Lichess writes it.
[[nodiscard]] std::string_view variantStartFen(Variant v) noexcept;
// Whether a king can be in check in it: not in antichess, where the king is a piece like the others, nor in racing
// kings, where no move may give check.
[[nodiscard]] constexpr bool variantHasCheck(Variant v) noexcept {
    return v != Variant::Antichess && v != Variant::RacingKings;
}

// --- The moves of the variants in chess::Move ---

// A drop (crazyhouse): the piece of the side to move's reserve put on `square`, a pawn to a queen (PieceKind).
[[nodiscard]] constexpr chess::Move dropMove(int kind, int square) noexcept {
    return chess::Move(static_cast<uint16_t>(((kind + 1) << 12) | (square << 6) | square));
}
[[nodiscard]] constexpr bool isDrop(chess::Move move) noexcept {
    const int high = move.move() >> 12;
    return high >= 1 && high <= 5 && ((move.move() >> 6) & 63) == (move.move() & 63);
}
// The piece a drop puts (PAWN to QUEEN).
[[nodiscard]] constexpr int dropKind(chess::Move move) noexcept { return (move.move() >> 12) - 1; }
// A pawn promoted to a king (antichess).
[[nodiscard]] constexpr chess::Move kingPromotion(int from, int to) noexcept {
    return chess::Move(static_cast<uint16_t>(chess::Move::CASTLING | (1 << 12) | (from << 6) | to));
}
[[nodiscard]] constexpr bool isKingPromotion(chess::Move move) noexcept { return (move.move() >> 12) == 13; }

// The legal moves of a position, most a crazyhouse position may have.
struct VariantMoves {
    static constexpr int CAPACITY = 1024;
    std::array<chess::Move, CAPACITY> moves;
    int size = 0;

    [[nodiscard]] const chess::Move* begin() const noexcept { return moves.data(); }
    [[nodiscard]] const chess::Move* end() const noexcept { return moves.data() + size; }
    [[nodiscard]] bool empty() const noexcept { return size == 0; }
    void push(chess::Move move) noexcept { moves[static_cast<std::size_t>(size++)] = move; }
};

// --- The end of a game ---

enum class Outcome : uint8_t { None, WhiteWins, BlackWins, Draw };

enum class EndReason : uint8_t {
    None,
    Checkmate,
    Stalemate,             // a draw; in antichess, the side with no move wins (NoMove)
    ThirdCheck,            // three-check
    KingInCentre,          // king of the hill
    KingReachedGoal,       // racing kings: a king on the 8th rank, the other unable to follow
    BothKingsReachedGoal,  // racing kings: Black followed White there, a draw
    HordeDestroyed,        // horde: nothing of White is left
    NoPiecesLeft,          // antichess: the side to move has nothing left, and wins
    NoMove,                // antichess: the side to move has no move, and wins
    KingExploded,          // atomic
    InsufficientMaterial,  // neither side can win any more
    FiftyMoves,            // 50 moves of each side without a capture or a pawn move
    Repetition,            // the same position the third time (claimed)
};

struct GameEnd {
    Outcome outcome  = Outcome::None;
    EndReason reason = EndReason::None;

    [[nodiscard]] bool over() const noexcept { return outcome != Outcome::None; }
    [[nodiscard]] bool decisive() const noexcept {
        return outcome == Outcome::WhiteWins || outcome == Outcome::BlackWins;
    }
    // The PGN's result: "1-0", "0-1", "1/2-1/2", "*".
    [[nodiscard]] std::string_view result() const noexcept;
    bool operator==(const GameEnd&) const = default;
};

// Why a game ended, in English words, as a sentence ends: "checkmate", "the third check", "a king in the centre",
// "the king exploded"... (the interface translates them).
[[nodiscard]] std::string_view endReasonText(EndReason reason) noexcept;

// --- A position of a variant ---

// How a FEN writes what chess's has not (VariantBoard::fen()): as Lichess writes it, or as the variants' published
// standard and the engines that follow it do. They differ in three-check's checks only.
enum class FenForm : uint8_t { Lichess, Standard };

class VariantBoard {
   public:
    // The standard start, or the variant's.
    VariantBoard() : VariantBoard(Variant::Standard) {}
    explicit VariantBoard(Variant variant);

    // A FEN of `variant`, read as Lichess writes it and in its other usual forms: three-check's checks given ("+1+0"
    // after the move numbers) or left ("2+3" after the en passant square), crazyhouse's reserve in brackets after the
    // board ("[NPp]") or as a ninth rank ("/NPp"), its promoted pieces marked "~"; castling rights in KQkq or by the
    // rooks' files. False, and the board unchanged, when it is no position of the variant (a king missing or too
    // many, a pawn on the first or last rank, the side not to move in check...).
    bool setFen(std::string_view fen, Variant variant);
    [[nodiscard]] static std::optional<VariantBoard> fromFen(std::string_view fen, Variant variant);
    // The position as Lichess writes it: castling rights in KQkq for rooks on their first files, by the rook's file
    // otherwise; the en passant square only when a pawn can take there; three-check's checks given after the move
    // numbers ("+1+0"); crazyhouse's reserve in brackets, White's pieces then Black's (pawns first), its promoted
    // pieces marked "~". With FenForm::Standard, as the variant engines read it (#215): the same, but three-check's
    // checks left, White's then Black's, after the en passant square ("2+3"), which the variants' published standard
    // (Fairy-Stockfish's "chess variant standards", FEN page) writes and Fairy-Stockfish reads.
    [[nodiscard]] std::string fen(FenForm form = FenForm::Lichess) const;
    // The same, without the move numbers (EPD's four fields, and the variant's).
    [[nodiscard]] std::string epd() const;

    [[nodiscard]] Variant variant() const noexcept { return variant_; }
    [[nodiscard]] bool chess960() const noexcept { return variant_ == Variant::Chess960; }
    [[nodiscard]] int sideToMove() const noexcept { return stm_; }  // WHITE_SIDE or BLACK_SIDE
    [[nodiscard]] chess::Color sideToMoveColor() const noexcept {
        return stm_ == WHITE_SIDE ? chess::Color::WHITE : chess::Color::BLACK;
    }
    [[nodiscard]] int fullMoveNumber() const noexcept { return fullmove_; }
    [[nodiscard]] int halfmoveClock() const noexcept { return halfmove_; }
    [[nodiscard]] int enPassantSquare() const noexcept { return ep_; }  // -1 for none
    // What stands on a square: 0 nothing, else 1 + kind + 6 for a black piece (as ScanBoard::on()).
    [[nodiscard]] uint8_t on(int square) const noexcept { return board_[square]; }
    [[nodiscard]] uint64_t pieces(int side, int kind) const noexcept { return bb_[side][kind]; }
    [[nodiscard]] uint64_t occupied(int side) const noexcept { return occ_[side]; }
    [[nodiscard]] uint64_t occupied() const noexcept { return occ_[0] | occ_[1]; }
    // Crazyhouse: the pieces of a side's reserve, PAWN to QUEEN; and whether the piece on a square was a pawn.
    [[nodiscard]] int inReserve(int side, int kind) const noexcept { return kind < KING ? pocket_[side][kind] : 0; }
    [[nodiscard]] bool promoted(int square) const noexcept { return (promoted_ >> square) & 1; }
    // Three-check: the checks a side has given.
    [[nodiscard]] int checksGiven(int side) const noexcept { return checks_[side]; }
    // The castling rook's square of a side, short (h side) or long (a side); -1 without that right.
    [[nodiscard]] int castlingRook(int side, bool short_side) const noexcept { return rook_[side][short_side ? 0 : 1]; }
    // The position's key: Polyglot's for the board, the castling rights, the en passant square and the side to move
    // (a standard position's is the one chess::Board::hash() gives it), the reserve, the promoted pieces and the checks
    // given besides. Positions with the same key are the same for the repetition.
    [[nodiscard]] uint64_t key() const noexcept { return key_; }

    // The legal moves of the side to move, none once the game is over by the variant's own end (a king in the centre,
    // the third check, a king exploded...).
    void legalMoves(VariantMoves& out) const;
    [[nodiscard]] std::vector<chess::Move> legalMoves() const;
    [[nodiscard]] bool isLegal(chess::Move move) const;
    [[nodiscard]] bool hasLegalMove() const;
    // Plays a legal move (a null move, chess::Move::NULL_MOVE, passes).
    void play(chess::Move move);
    // The position after a legal move.
    [[nodiscard]] VariantBoard after(chess::Move move) const {
        VariantBoard next = *this;
        next.play(move);
        return next;
    }

    // Whether the side to move's king is in check (never in antichess and racing kings; in atomic, not while the
    // kings stand side by side). A side with no king is never in check.
    [[nodiscard]] bool inCheck() const noexcept;
    // Whether the move takes something (en passant included), a drop never.
    [[nodiscard]] bool isCapture(chess::Move move) const noexcept;

    // The end the position itself says, the repetition left aside (gameEnd() has it): a mate or a stalemate, the
    // variant's own end, the material, the 50-move rule. None while the game goes on.
    [[nodiscard]] GameEnd end() const;
    // Whether neither side can win any more, as the variant has it: Lichess draws such a position by itself.
    [[nodiscard]] bool insufficientMaterial() const noexcept;
    // Whether `side` cannot win whatever is played (the other wins when its time runs out only if it can): sure when
    // true, a side that might win taken as one that can.
    [[nodiscard]] bool cannotWin(int side) const noexcept;

    // The king's square of a side, -1 for none (horde's White, an exploded king); antichess's first one.
    [[nodiscard]] int kingSquare(int side) const noexcept;

    bool operator==(const VariantBoard& other) const noexcept;

   private:
    explicit VariantBoard(std::nullptr_t) noexcept {}  // empty, nothing read
    [[nodiscard]] static uint64_t pawnAttackSquares(int side, int square) noexcept;
    void put(int square, int side, int kind) noexcept;
    void remove(int square) noexcept;
    void setPocket(int side, int kind, int count) noexcept;
    void setChecks(int side, int count) noexcept;
    void setPromoted(int square, bool on) noexcept;
    void setEnPassant(int square) noexcept;
    void dropRight(int side, int which) noexcept;
    [[nodiscard]] uint64_t attackersTo(int square, int by, uint64_t occupied) const noexcept;
    [[nodiscard]] bool attacked(int square, int by, uint64_t occupied) const noexcept;
    [[nodiscard]] bool kingAttacked(int side) const noexcept;
    [[nodiscard]] bool variantOver() const;
    [[nodiscard]] bool blackCanReachGoal() const;
    void pseudoMoves(VariantMoves& out) const;
    // Plays a move; with `exact_ep`, the en passant square kept only when a pawn can legally take there (what the
    // key and the FEN say), else as soon as a pawn stands beside (what a legality test needs to look at).
    void apply(chess::Move move, bool exact_ep);
    [[nodiscard]] bool legalAfter(chess::Move move) const;
    void castlingMoves(VariantMoves& out) const;
    [[nodiscard]] bool validPosition() const noexcept;
    [[nodiscard]] std::string boardFen() const;
    [[nodiscard]] std::string castlingFen() const;

    uint64_t bb_[2][6]{};
    uint64_t occ_[2]{};
    uint64_t promoted_ = 0;
    uint64_t key_      = 0;
    uint8_t board_[64]{};
    uint8_t pocket_[2][5]{};
    uint8_t checks_[2]{};
    int8_t rook_[2][2] = {{-1, -1}, {-1, -1}};  // [side][short, long]
    int8_t ep_         = -1;
    uint8_t stm_       = WHITE_SIDE;
    Variant variant_   = Variant::Standard;
    uint16_t halfmove_ = 0;
    uint16_t fullmove_ = 1;
};

// The end of a game at `board`, the keys of the positions before it given, oldest first: its end() and the third
// repetition of a position. The repetition is a draw a player may claim; Lichess claims it for its players unless
// they turned that off, and so does a game played here.
[[nodiscard]] GameEnd gameEnd(const VariantBoard& board, std::span<const uint64_t> earlier = {});
// How many times the position of key `key` stands among `earlier`, plus this one.
[[nodiscard]] int repetitions(uint64_t key, std::span<const uint64_t> earlier) noexcept;

// --- The notation ---

// A move in SAN, as Lichess writes it: drops "N@d4" and "P@d6", promotions "e8=Q" (antichess's "e8=K"), castling
// "O-O"; "#" after a move that ends the game with a win (a mate, the third check, a king in the centre or exploded,
// antichess's last piece taken...), "+" after a check where the variant has checks. "--" for the null move.
[[nodiscard]] std::string variantSan(const VariantBoard& board, chess::Move move);
// The same with the piece letters of another language: those of the king, the queen, the rook, the bishop and the
// knight, in that order (piece_letters.hpp gives them); a pawn dropped is then "@d6", without a letter.
[[nodiscard]] std::string variantSan(const VariantBoard& board, chess::Move move,
                                     const std::array<std::string_view, 5>& letters);
// The legal move a SAN names, as Lichess and others write them: "N@d4", "@d6" and "P@d6", "e8=Q" and "e8Q", "O-O" and
// "0-0", its signs (+ # ! ?) read or not. nullopt for none, or for a SAN that names several.
[[nodiscard]] std::optional<chess::Move> parseVariantSan(const VariantBoard& board, std::string_view san);
// A move in UCI as Fairy-Stockfish and Lichess write it: "e2e4", "e7e8q", antichess's "e7e8k", a drop "N@d4" (a pawn
// "P@d6"); castling as the king's two squares ("e1g1"), from the king to its rook in Chess960 ("e1h1").
[[nodiscard]] std::string variantUci(const VariantBoard& board, chess::Move move);
// The legal move a UCI move names, castling read in either of its forms. nullopt for none.
[[nodiscard]] std::optional<chess::Move> parseVariantUci(const VariantBoard& board, std::string_view uci);

// Leaf nodes of the legal move tree to `depth` (perft), to test the rules and measure them.
[[nodiscard]] uint64_t variantPerft(const VariantBoard& board, int depth);

}  // namespace fcg::study
