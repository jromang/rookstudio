#include "board_variant.hpp"

#include <algorithm>
#include <cctype>

#include <fmt/include/fmt/format.h>

#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>

#include "board_page.hpp"
#include "board_text.hpp"

namespace fcg {

using study::Variant;
using study::VariantBoard;

std::string variantLabel(Variant variant) {
    switch (variant) {
        case Variant::Standard:
            return TR("Standard");
        case Variant::Chess960:
            return "Chess960";
        case Variant::ThreeCheck:
            return TR("Three-check");
        case Variant::KingOfTheHill:
            return TR("King of the hill");
        case Variant::RacingKings:
            return TR("Racing kings");
        case Variant::Horde:
            return TR("Horde");
        case Variant::Antichess:
            return TR("Antichess");
        case Variant::Atomic:
            return TR("Atomic");
        case Variant::Crazyhouse:
            return TR("Crazyhouse");
    }
    return {};
}

std::string variantRule(Variant variant) {
    switch (variant) {
        case Variant::ThreeCheck:
            return TR("The third check given wins.");
        case Variant::KingOfTheHill:
            return TR("A king that reaches d4, e4, d5 or e5 wins.");
        case Variant::RacingKings:
            return TR("No check is allowed; the first king on the eighth rank wins.");
        case Variant::Horde:
            return TR("White's 36 pawns, without a king, against Black's army.");
        case Variant::Antichess:
            return TR("Captures are compulsory; whoever has nothing left wins.");
        case Variant::Atomic:
            return TR("A capture explodes the pieces around it, not the pawns.");
        case Variant::Crazyhouse:
            return TR("A piece taken goes to its taker's reserve, then is put on the board in place of a move.");
        default:
            return {};
    }
}

std::string variantInSentence(Variant variant) {
    // As a player says it: "a crazyhouse game", "Chess960" kept as it is.
    auto name = variantLabel(variant);
    if (variant != Variant::Chess960 && !name.empty() && i18n::language() != i18n::Language::German)
        name[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[0])));
    return name;
}

std::string variantOffText(Variant variant, VariantOff what) {
    // The variant's name in the sentence, as a player says it: "A crazyhouse game".
    const auto name = variantInSentence(variant);
    switch (what) {
        case VariantOff::Analysis:
            return trf(
                "A {} game is analysed by an engine that knows {}: Fairy-Stockfish, from the engine picker, or "
                "any engine whose UCI_Variant setting offers it.",
                name, name);
        case VariantOff::Tree:
            return trf("A {} game: the tree, the references and the opening names know chess only.", name);
        case VariantOff::Questions:
            return trf("A {} game: the assistant and its comments know chess only.", name);
        case VariantOff::Endgames:
            return trf("A {} game: the tablebases are for chess only.", name);
        case VariantOff::Training:
            return trf("A {} game: the training uses chess games only.", name);
        case VariantOff::Lichess:
            return trf("A {} game: Lichess's cloud, tables, studies and sharing are left out for now.", name);
        case VariantOff::Play:
            return trf(
                "A {} game: the Board's games between engines are chess only; the Play page plays it on "
                "against an engine that knows it.",
                name);
        case VariantOff::Eboard:
            return trf("A {} game: an electronic board shows no reserve nor its rules.", name);
        case VariantOff::Other:
            break;
    }
    return trf("A {} game: this is for chess only.", name);
}

GamePosition::GamePosition(const ReplayGame& game, bool chess960, Variant variant, int ply) {
    if (study::lichessVariant(variant))
        variant_ = variantBoardAt(game, variant, ply);
    else
        chess_ = boardAt(game, chess960, ply);
}

int GamePosition::fullMoveNumber() const { return variant_ ? variant_->fullMoveNumber() : chess_.fullMoveNumber(); }

chess::Color GamePosition::sideToMove() const { return variant_ ? variant_->sideToMoveColor() : chess_.sideToMove(); }

std::string GamePosition::san(chess::Move move) const {
    return variant_ ? moveSan(*variant_, move) : moveSan(chess_, move);
}

void GamePosition::play(chess::Move move) {
    if (variant_)
        variant_->play(move);
    else
        playMove(chess_, move);
}

VariantBoard boardPosition(const ReplayGame& game, Variant variant, int ply) {
    return variantBoardAt(game, variant, ply);
}

std::array<chess::Piece, 64> boardPieces(const VariantBoard& board) {
    static constexpr chess::PieceType TYPES[6] = {chess::PieceType::PAWN,   chess::PieceType::KNIGHT,
                                                  chess::PieceType::BISHOP, chess::PieceType::ROOK,
                                                  chess::PieceType::QUEEN,  chess::PieceType::KING};
    std::array<chess::Piece, 64> out;
    out.fill(chess::Piece::NONE);
    for (int sq = 0; sq < 64; ++sq) {
        const int on = board.on(sq);
        if (on == 0) continue;
        const int kind                    = (on - 1) % 6;
        const bool dark                   = on > 6;
        out[static_cast<std::size_t>(sq)] = chess::Piece(TYPES[kind], dark ? chess::Color::BLACK : chess::Color::WHITE);
    }
    return out;
}

std::optional<chess::Square> checkedKing(const VariantBoard& board) {
    if (!board.inCheck()) return std::nullopt;
    const int king = board.kingSquare(board.sideToMove());
    if (king < 0) return std::nullopt;
    return chess::Square(king);
}

chess::Square variantTarget(chess::Move move) {
    if (study::isDrop(move) || study::isKingPromotion(move)) return move.to();
    return shownTarget(move);
}

std::vector<chess::Move> movesFrom(const VariantBoard& board, chess::Square from) {
    study::VariantMoves legal;
    board.legalMoves(legal);
    std::vector<chess::Move> out;
    for (const auto m : legal)
        if (!study::isDrop(m) && m.from() == from) out.push_back(m);
    return out;
}

std::vector<chess::Move> dropsOf(const VariantBoard& board, int kind) {
    study::VariantMoves legal;
    board.legalMoves(legal);
    std::vector<chess::Move> out;
    for (const auto m : legal)
        if (study::isDrop(m) && study::dropKind(m) == kind) out.push_back(m);
    return out;
}

std::vector<chess::Move> clickMoves(const VariantBoard& board, std::optional<chess::Square> from,
                                    std::optional<int> drop, chess::Square square) {
    std::vector<chess::Move> out;
    if (drop) {
        for (const auto m : dropsOf(board, *drop))
            if (m.to() == square) out.push_back(m);
        return out;
    }
    if (!from) return out;
    for (const auto m : movesFrom(board, *from))
        if (variantTarget(m) == square) out.push_back(m);
    return out;
}

namespace {

// The pieces' English letters, the king's first, as pieceLetters() gives them.
const std::array<std::string_view, 5>& englishLetters() { return pieceLetters(i18n::Language::English); }

}  // namespace

std::vector<TypedMove> typedMoves(const VariantBoard& board, std::string_view typed, i18n::Language language) {
    std::string t(typed);
    while (!t.empty() && (t.back() == '!' || t.back() == '?')) t.pop_back();
    for (auto& c : t)
        if (c == '0') c = 'O';
    if (t.empty()) return {};
    const auto& letters = pieceLetters(language);
    std::vector<TypedMove> local, english;
    study::VariantMoves legal;
    board.legalMoves(legal);
    for (const auto m : legal) {
        TypedMove tm;
        tm.move  = m;
        tm.san   = study::variantSan(board, m);
        tm.shown = study::variantSan(board, m, letters);
        // In English letters as the notation writes them: "P@d6", and "@d6" read as well.
        const auto plain = study::variantSan(board, m, englishLetters());
        if (tm.shown.rfind(t, 0) == 0)
            local.push_back(std::move(tm));
        else if (tm.san.rfind(t, 0) == 0 || plain.rfind(t, 0) == 0)
            english.push_back(std::move(tm));
    }
    // Forward first, as chess's typed moves are offered: "e" e4 before e3, a drop on the furthest rank first.
    const auto forward = [&](std::vector<TypedMove>& list) {
        const auto rank = [&](const TypedMove& m) {
            const int r = static_cast<int>(m.move.to().rank());
            return board.sideToMove() == study::WHITE_SIDE ? r : 7 - r;
        };
        std::stable_sort(list.begin(), list.end(),
                         [&](const TypedMove& a, const TypedMove& b) { return rank(a) > rank(b); });
    };
    forward(local);
    forward(english);
    local.insert(local.end(), std::make_move_iterator(english.begin()), std::make_move_iterator(english.end()));
    return local;
}

std::optional<chess::Move> typedMove(const VariantBoard& board, std::string_view typed, i18n::Language language) {
    for (const auto as : {language, i18n::Language::English}) {
        auto san = englishTyped(typed, as);
        std::erase_if(san, [](char c) { return c == '!' || c == '?'; });  // a symbol typed after it
        if (const auto m = study::parseVariantSan(board, san)) return m;
    }
    return std::nullopt;
}

std::vector<std::string> variantLineSan(VariantBoard board, const std::vector<std::string>& pv, std::size_t max) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < pv.size() && i < max; ++i) {
        const auto move = study::parseVariantUci(board, pv[i]);
        if (!move) break;
        out.push_back(study::variantSan(board, *move));
        board.play(*move);
    }
    return out;
}

study::GameEnd lineEnd(const ReplayGame& game, Variant variant) {
    auto board = boardPosition(game, variant, 0);
    std::vector<uint64_t> keys;
    keys.reserve(game.moves.size());
    for (const auto& m : game.moves) {
        if (!board.isLegal(m.move)) break;  // a line the rules end before (never so for a game they read)
        keys.push_back(board.key());
        board.play(m.move);
    }
    return study::gameEnd(board, keys);
}

std::string endReasonWords(study::EndReason reason) {
    // The reasons in the interface's words (study::endReasonText()'s).
    switch (reason) {
        case study::EndReason::Checkmate:
            return TR("checkmate");
        case study::EndReason::Stalemate:
            return TR("stalemate");
        case study::EndReason::ThirdCheck:
            return TR("the third check");
        case study::EndReason::KingInCentre:
            return TR("a king in the centre");
        case study::EndReason::KingReachedGoal:
            return TR("a king on the eighth rank");
        case study::EndReason::BothKingsReachedGoal:
            return TR("both kings on the eighth rank");
        case study::EndReason::HordeDestroyed:
            return TR("nothing left of the horde");
        case study::EndReason::NoPiecesLeft:
            return TR("no pieces left");
        case study::EndReason::NoMove:
            return TR("no move left");
        case study::EndReason::KingExploded:
            return TR("a king exploded");
        case study::EndReason::InsufficientMaterial:
            return TR("insufficient material");
        case study::EndReason::FiftyMoves:
            return TR("the 50-move rule");
        case study::EndReason::Repetition:
            return TR("threefold repetition");
        case study::EndReason::None:
            break;
    }
    return {};
}

std::string variantEndText(const ReplayGame& game, Variant variant) {
    std::string text = variantLabel(variant);
    const auto end   = lineEnd(game, variant);
    auto result      = game.result;
    if ((result.empty() || result == "*") && end.over()) result = std::string(end.result());
    if (!result.empty() && result != "*") text += " · " + result;
    if (!end.over()) return text;
    const auto words = endReasonWords(end.reason);
    return words.empty() ? text : text + " · " + words;
}

int centreDistance(const VariantBoard& board, int side) {
    const int king = board.kingSquare(side);
    if (king < 0) return -1;
    const int file = king % 8, rank = king / 8;
    const auto away = [](int x) { return x < 3 ? 3 - x : x > 4 ? x - 4 : 0; };
    return std::max(away(file), away(rank));
}

std::string variantPlayerText(const VariantBoard& board, int side) {
    switch (board.variant()) {
        case Variant::ThreeCheck: {
            const int given = std::clamp(board.checksGiven(side), 0, 3);
            std::string dots;
            for (int i = 0; i < 3; ++i) dots += i < given ? "●" : "○";
            return trf("checks given {}", dots);
        }
        case Variant::KingOfTheHill: {
            const int d = centreDistance(board, side);
            if (d < 0) return {};
            if (d == 0) return TR("king in the centre");
            return trn("king {} square from the centre", "king {} squares from the centre", d, d);
        }
        default:
            return {};
    }
}

void putRecentPgn(nlohmann::json& entry, const GameTree& tree, bool chess960, Variant variant) {
    if (study::lichessVariant(variant)) {
        entry["pgn"]         = "";
        entry["variant_pgn"] = gamePgn(tree, variant);
        entry["variant"]     = std::string(study::variantName(variant));
    } else {
        entry["pgn"] = gamePgn(tree, chess960);
    }
}

std::optional<RecentPgn> readRecentPgn(const nlohmann::json& entry) {
    const auto variant_pgn = entry.value("variant_pgn", std::string());
    auto read              = variant_pgn.empty() ? study::readPgnGame(entry.value("pgn", std::string()))
                                                 : study::readPgnGame(variant_pgn, true);
    if (!read.tree) return std::nullopt;
    RecentPgn out;
    out.tree     = std::move(*read.tree);
    out.chess960 = entry.value("chess960", read.chess960);
    out.variant  = boardVariant(out.chess960, read.variant);
    return out;
}

std::optional<Variant> variantOfFen(std::string_view fen) {
    const auto space = fen.find(' ');
    auto board       = fen.substr(0, space);
    // A placement of men first: its ranks, crazyhouse's promoted pieces marked '~', its reserve in brackets after
    // them or as a ninth rank. Anything else (a PGN's tag pair, words) is no FEN.
    const auto men = [](std::string_view s, bool digits) {
        return std::all_of(s.begin(), s.end(), [&](char c) {
            return std::string_view("pnbrqkPNBRQK~").find(c) != std::string_view::npos || c == '/' ||
                   (digits && c >= '1' && c <= '8');
        });
    };
    bool reserve = false;
    if (const auto open = board.find('['); open != std::string_view::npos) {
        if (board.back() != ']' || !men(board.substr(open + 1, board.size() - open - 2), false)) return std::nullopt;
        board   = board.substr(0, open);
        reserve = true;
    }
    const auto ranks = std::count(board.begin(), board.end(), '/');
    if (!men(board, true) || ranks < 7 || ranks > 8) return std::nullopt;
    if (reserve || ranks == 8) return Variant::Crazyhouse;
    if (space == std::string_view::npos) return std::nullopt;
    // Three-check's checks: "+1+0" (given) after the move numbers, or "3+3" (left) after the en passant square.
    std::vector<std::string_view> fields;
    for (std::size_t at = space + 1; at < fen.size();) {
        const auto end = std::min(fen.find(' ', at), fen.size());
        if (end > at) fields.push_back(fen.substr(at, end - at));
        at = end + 1;
    }
    const auto checks = [](std::string_view f) {
        const auto plus = f.find('+', 1);
        if (f.empty() || plus == std::string_view::npos) return false;
        return std::all_of(f.begin(), f.end(), [](char c) { return c == '+' || (c >= '0' && c <= '3'); });
    };
    for (const auto f : fields)
        if (checks(f)) return Variant::ThreeCheck;
    return std::nullopt;
}

}  // namespace fcg
