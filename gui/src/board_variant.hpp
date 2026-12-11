#pragma once

// A game of one of Lichess's variants on the Board (#215, mockup M28, board "Variants", points 8 to 10): its positions
// on the variant's board (study/variant.hpp), what the Board draws of them (crazyhouse's reserves, three-check's checks
// given, the king of the hill's distance to the centre), the moves a click or a typed text makes there (a drop among
// them), its end said with its reason, and what of the Board's chess stays off for it. Without ImGui, for the tests.
//
// A variant's moves are never given to a chess::Board (a drop would read a square's piece that is not there): every
// position of a variant's game is a VariantBoard. The Board's functions of chess's own (the analysis, the tree, the
// tablebases, the assistant, Lichess...) are kept from such a game by standardRules().

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <json.hpp>

#include <study/game.hpp>
#include <study/variant.hpp>

#include "i18n.hpp"
#include "piece_letters.hpp"

namespace fcg {

// Whether a board's rules are chess's, standard or Chess960: every function of the Board works there. False for a
// variant of Lichess's, which the Board replays and edits only.
[[nodiscard]] constexpr bool standardRules(study::Variant variant) noexcept { return !study::lichessVariant(variant); }

// The variant a game read is of, as the Board keeps it: Chess960 when `chess960` (its Variant tag), else `variant`.
[[nodiscard]] constexpr study::Variant boardVariant(bool chess960, study::Variant variant) noexcept {
    return chess960 ? study::Variant::Chess960 : study::lichessVariant(variant) ? variant : study::Variant::Standard;
}

// Its name as the interface says it, in its language ("Three-check", "King of the hill"...); Lichess's name, which the
// Variant tag holds, at the cursor (study::variantName()).
[[nodiscard]] std::string variantLabel(study::Variant variant);
// Its name inside a sentence, as a player says it: "three-check", "crazyhouse" (German keeps its capital), "Chess960".
[[nodiscard]] std::string variantInSentence(study::Variant variant);
// Its rule in one line, under the board: "The third check given wins."
[[nodiscard]] std::string variantRule(study::Variant variant);
// Why a function of chess's own is not there for a game of `variant`: "A crazyhouse game: the tree holds chess games
// only." `what` names the function, as one of VariantOff.
enum class VariantOff {
    Analysis,   // the engines' analysis, the threat, the review, the practical moves: an engine that knows it
    Tree,       // the opening tree, the references, the explorer, the opening names
    Questions,  // the assistant and its comments
    Endgames,   // the tablebases
    Training,   // sessions, exercises, mistakes, courses
    Lichess,    // its cloud, tables, studies, sharing, playing on from here
    Play,       // the Board's games between engines (the Play page plays the position on against one)
    Eboard,     // an electronic board: no drop on it
    Other,      // anything else of chess's
};
[[nodiscard]] std::string variantOffText(study::Variant variant, VariantOff what);

// A position of a game of any rules, as the notation walks through it: chess.hpp's board for chess and Chess960 (as
// before #215), a VariantBoard for a variant's game.
class GamePosition {
   public:
    GamePosition(const ReplayGame& game, bool chess960, study::Variant variant, int ply);
    [[nodiscard]] int fullMoveNumber() const;
    [[nodiscard]] chess::Color sideToMove() const;
    // A move's SAN in English letters ("--" for a null move).
    [[nodiscard]] std::string san(chess::Move move) const;
    void play(chess::Move move);
    // Chess's board: null for a variant's position, which has none.
    [[nodiscard]] const chess::Board* chessBoard() const { return variant_ ? nullptr : &chess_; }

   private:
    chess::Board chess_;
    std::optional<study::VariantBoard> variant_;
};

// The position after the first `ply` moves of a game of `variant` (its start, its variant's own when the game has
// none): chess's and Chess960's too.
[[nodiscard]] study::VariantBoard boardPosition(const ReplayGame& game, study::Variant variant, int ply);
// Its pieces as the board draws them (a1 first), and the square of a king in check.
[[nodiscard]] std::array<chess::Piece, 64> boardPieces(const study::VariantBoard& board);
[[nodiscard]] std::optional<chess::Square> checkedKing(const study::VariantBoard& board);

// The square a variant's move shows on: a drop's, antichess's promotion to a king's own, else as chess's (castling on
// the king's square, shownTarget()).
[[nodiscard]] chess::Square variantTarget(chess::Move move);
// The legal moves of the piece on `from`, drops left out; castling as chess.hpp writes it (the king takes its rook),
// variantTarget() giving the king's square.
[[nodiscard]] std::vector<chess::Move> movesFrom(const study::VariantBoard& board, chess::Square from);
// The legal drops of a piece of the side to move's reserve (crazyhouse), PAWN to QUEEN.
[[nodiscard]] std::vector<chess::Move> dropsOf(const study::VariantBoard& board, int kind);
// The moves a click on `square` plays, a piece picked on `from` (a square of the board) or `drop` (a kind of the
// reserve): one, or several promotions to choose from (antichess's to a king among them), or none.
[[nodiscard]] std::vector<chess::Move> clickMoves(const study::VariantBoard& board, std::optional<chess::Square> from,
                                                  std::optional<int> drop, chess::Square square);

// An engine's line (UCI, drops "N@d4") from `board`, each move in SAN as Lichess writes it (#215, the analysis of a
// variant's game): at most `max` moves, up to the first that is not legal there.
[[nodiscard]] std::vector<std::string> variantLineSan(study::VariantBoard board, const std::vector<std::string>& pv,
                                                      std::size_t max);

// The legal moves a text typed may be on a variant's board, as typedMoves() offers chess's: in the letters of
// `language` ("C@d4", "@d6"), then in English ones ("N@d4", "P@d6", "@d6").
[[nodiscard]] std::vector<TypedMove> typedMoves(const study::VariantBoard& board, std::string_view typed,
                                                i18n::Language language);
// The move a text typed and confirmed names: in the letters of `language`, else in English ones; nullopt for none.
[[nodiscard]] std::optional<chess::Move> typedMove(const study::VariantBoard& board, std::string_view typed,
                                                   i18n::Language language);

// The end of a game's line on its last position, the positions before it given for the repetition: none while it
// goes on.
[[nodiscard]] study::GameEnd lineEnd(const ReplayGame& game, study::Variant variant);
// Why a game ended, in the interface's words: "checkmate", "the third check", "a king exploded"…; empty for none.
[[nodiscard]] std::string endReasonWords(study::EndReason reason);
// The end as the Board says it after the moves: "Crazyhouse · 1-0 · checkmate", "Three-check · the third check" (its
// result when the game has none); the variant and its result only when the rules see no end ("Atomic · 0-1").
[[nodiscard]] std::string variantEndText(const ReplayGame& game, study::Variant variant);

// What the Board says under a player's name (#215): three-check's checks given ("checks given ●○○"), the king of the
// hill's distance from the centre ("king 2 squares from the centre"); empty for the other variants.
[[nodiscard]] std::string variantPlayerText(const study::VariantBoard& board, int side);
// The king of the hill: the squares a king needs to reach d4, e4, d5 or e5; -1 without a king.
[[nodiscard]] int centreDistance(const study::VariantBoard& board, int side);

// A FEN that can only be a variant's (#215): crazyhouse's reserve ("[Nn]", or a ninth rank), three-check's checks
// ("+1+0" after the move numbers, or "3+3" after the en passant square); nullopt for any other, chess's then.
[[nodiscard]] std::optional<study::Variant> variantOfFen(std::string_view fen);

// A recent game's PGN as recent.json keeps it (view_board_tree.cpp): chess's and Chess960's under "pgn", as before; a
// variant's under "variant_pgn" with its Variant tag, its variant named under "variant" and "pgn" left empty, so that
// a program that knows no variant lets the game go rather than read it as chess.
void putRecentPgn(nlohmann::json& entry, const GameTree& tree, bool chess960, study::Variant variant);
// The game read back from such an entry, by its rules; none when it does not read.
struct RecentPgn {
    GameTree tree;
    bool chess960          = false;
    study::Variant variant = study::Variant::Standard;  // boardVariant()'s
};
[[nodiscard]] std::optional<RecentPgn> readRecentPgn(const nlohmann::json& entry);

}  // namespace fcg
