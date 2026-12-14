#include "theme_labels.hpp"

#include "i18n.hpp"

namespace fcg {

const char* themeName(study::Theme theme) {
    using T = study::Theme;
    switch (theme) {
        case T::KingAttack:
            return TR("Attack on the king");
        case T::OppositeCastling:
            return TR("Opposite castling");
        case T::WinningSacrifice:
            return TR("Winning sacrifice");
        case T::Gambit:
            return TR("Gambit");
        case T::IsolatedQueenPawn:
            return TR("Isolated d-pawn");
        case T::Carlsbad:
            return TR("Carlsbad");
        case T::Maroczy:
            return TR("Maroczy bind");
        case T::Hedgehog:
            return TR("Hedgehog");
        case T::MinorityAttack:
            return TR("Minority attack");
        case T::BishopPair:
            return TR("Bishop pair");
        case T::OppositeBishops:
            return TR("Opposite-coloured bishops");
        case T::Fianchetto:
            return TR("Fianchetto");
        case T::OpenCentre:
            return TR("Open centre");
        case T::ClosedCentre:
            return TR("Closed centre");
        case T::QueenlessMiddlegame:
            return TR("Middlegame without queens");
        case T::RookEndgame:
            return TR("Rook endgame");
        case T::MinorPieceEndgame:
            return TR("Minor-piece endgame");
        case T::PawnEndgame:
            return TR("Pawn endgame");
    }
    return "";
}

const char* themeGroupName(study::ThemeGroup group) {
    using G = study::ThemeGroup;
    switch (group) {
        case G::Attack:
            return TR("The attack");
        case G::Material:
            return TR("Material given");
        case G::Pawns:
            return TR("The pawns");
        case G::Pieces:
            return TR("The pieces");
        case G::Centre:
            return TR("The centre");
        case G::Queenless:
            return TR("Without the queens");
        case G::Endgames:
            return TR("The endgames");
    }
    return "";
}

const char* themeRule(study::Theme theme) {
    using T = study::Theme;
    switch (theme) {
        case T::KingAttack:
            return TR(
                "Three of a side's pieces or more, its queen among them, attack the squares around the other "
                "king (where it stands and next to it) for three moves in a row, between moves 9 and 40.");
        case T::OppositeCastling:
            return TR("White castled on one wing and Black on the other, the queens still on the board.");
        case T::WinningSacrifice:
            return TR(
                "A capture or a check by a side at most a pawn behind, after which it stays two pawns or more "
                "behind for the opponent's next two replies (a minor piece counts 3, a rook 5, a queen 9), "
                "followed by a check of its own within two moves, in a game it won within twenty moves.");
        case T::Gambit:
            return TR(
                "In its first ten moves a side pushed a pawn that was taken at once, and was still a pawn or "
                "more behind five moves later.");
        case T::IsolatedQueenPawn:
            return TR(
                "A pawn on d4 (d5 for Black) without a c- or e-pawn of its side, the other side having no "
                "d-pawn but a c- or e-pawn, kept eight moves in a row between moves 12 and 30.");
        case T::Carlsbad:
            return TR(
                "d4 against d5, the side without its c-pawn (its e-pawn at home or a step up) against the side "
                "without its e-pawn (its c-pawn at home or a step up), for five moves in a row.");
        case T::Maroczy:
            return TR(
                "Pawns on c4 and e4 without a d-pawn, against a d-pawn on d6 or d7, no c-pawn and no e-pawn "
                "past e5, for five moves in a row.");
        case T::Hedgehog:
            return TR(
                "Pawns on a6, b6, d6 and e6 (a3, b3, d3 and e3 for White) without a c-pawn, against pawns on "
                "c4 and e4 and no d-pawn, for five moves in a row.");
        case T::MinorityAttack:
            return TR(
                "After a Carlsbad structure, its side without the c-pawn brings its b-pawn to b5 (b4 for "
                "Black) while d4 still faces d5 and the other's c-pawn is at home or a step up.");
        case T::BishopPair:
            return TR(
                "A side keeps both its bishops against an opponent without both, for ten moves in a row from "
                "move 11.");
        case T::OppositeBishops:
            return TR("Each side has one bishop, on squares of opposite colours, for five moves in a row.");
        case T::Fianchetto:
            return TR(
                "A bishop on its knight's second square (g2, b2, g7 or b7) behind the knight's pawn a step up, "
                "for five moves in a row.");
        case T::OpenCentre:
            return TR("No pawn on the d- and e-files, for eight moves in a row between moves 9 and 40.");
        case T::ClosedCentre:
            return TR(
                "White's d- and e-pawns each blocked by a black pawn right in front of it, for eight moves in a "
                "row between moves 9 and 40.");
        case T::QueenlessMiddlegame:
            return TR(
                "No queen on the board from before move 26, each side keeping two rooks and a minor piece or as "
                "much (13 in pieces), the material even within a pawn, for five moves in a row.");
        case T::RookEndgame:
            return TR(
                "Kings, rooks and pawns alone, a rook each at least, for two moves in a row or at the game's "
                "end.");
        case T::MinorPieceEndgame:
            return TR(
                "Kings, bishops, knights and pawns alone, a minor piece each at least, for two moves in a row "
                "or at the game's end.");
        case T::PawnEndgame:
            return TR("Kings and pawns alone, for two moves in a row or at the game's end.");
    }
    return "";
}

std::string themeNames(const std::vector<study::Theme>& themes) {
    std::string out;
    for (const auto t : themes) out += (out.empty() ? "" : " · ") + std::string(themeName(t));
    return out;
}

}  // namespace fcg
