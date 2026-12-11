#include "board_text.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <functional>
#include <sstream>
#include <string_view>
#include <vector>

#include <fmt/include/fmt/format.h>

#include <study/game_clean.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <tour/chess_text.hpp>
#include <tour/pgn_file.hpp>

#include "board_page.hpp"
#include "board_variant.hpp"
#include "i18n.hpp"

namespace fcg {

namespace {

std::vector<std::string_view> words(std::string_view text) {
    std::vector<std::string_view> out;
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
        const auto from = i;
        while (i < text.size() && !std::isspace(static_cast<unsigned char>(text[i]))) ++i;
        if (i > from) out.push_back(text.substr(from, i - from));
    }
    return out;
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

bool isNumber(std::string_view s) {
    return !s.empty() && s.size() <= 6 && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// The piece placement of a FEN: 7 slashes, digits and piece letters only.
bool looksLikePlacement(std::string_view s) {
    return std::count(s.begin(), s.end(), '/') == 7 && std::all_of(s.begin(), s.end(), [](char c) {
               return c == '/' || (c >= '1' && c <= '8') ||
                      std::string_view("pnbrqkPNBRQK").find(c) != std::string_view::npos;
           });
}

bool isUciMove(std::string_view s) {
    return (s.size() == 4 || s.size() == 5) && s[0] >= 'a' && s[0] <= 'h' && s[1] >= '1' && s[1] <= '8' &&
           s[2] >= 'a' && s[2] <= 'h' && s[3] >= '1' && s[3] <= '8' &&
           (s.size() == 4 || std::string_view("qrbn").find(s[4]) != std::string_view::npos);
}

bool isResult(std::string_view s) { return s == "1-0" || s == "0-1" || s == "1/2-1/2" || s == "*"; }

// A tag line somewhere in the text: it is a PGN.
bool hasTag(std::string_view text) {
    std::size_t at = 0;
    while (at < text.size()) {
        const auto end  = text.find('\n', at);
        const auto line = trim(text.substr(at, end == std::string_view::npos ? std::string_view::npos : end - at));
        if (line.size() > 4 && line.front() == '[' && line.back() == ']' &&
            std::isalpha(static_cast<unsigned char>(line[1])) && line.find('"') != std::string_view::npos) {
            return true;
        }
        if (end == std::string_view::npos) break;
        at = end + 1;
    }
    return false;
}

// The square's piece letter in a FEN's placement, ' ' for an empty square (index: a1 = 0 ... h8 = 63).
std::array<char, 64> placement(std::string_view fen) {
    std::array<char, 64> squares;
    squares.fill(' ');
    int rank = 7, file = 0;
    for (const char c : fen.substr(0, fen.find(' '))) {
        if (c == '/') {
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
        } else if (rank >= 0 && file < 8) {
            squares[static_cast<std::size_t>(rank * 8 + file)] = c;
            ++file;
        }
    }
    return squares;
}

}  // namespace

bool needsChess960(const std::string& fen) {
    const auto fields = words(fen);
    if (fields.size() < 3) return false;
    const auto castling = fields[2];
    if (castling == "-") return false;
    if (castling.find_first_not_of("KQkq") != std::string_view::npos) return true;
    const auto squares = placement(fen);
    const auto at      = [&](int file, int rank) { return squares[static_cast<std::size_t>(rank * 8 + file)]; };
    for (const char right : castling) {
        const bool white = right == 'K' || right == 'Q';
        const int rank   = white ? 0 : 7;
        const int rook   = right == 'K' || right == 'k' ? 7 : 0;
        if (at(4, rank) != (white ? 'K' : 'k') || at(rook, rank) != (white ? 'R' : 'r')) return true;
    }
    return false;
}

std::string positionProblem(const std::string& fen, bool chess960) {
    const auto squares = placement(fen);
    const auto count   = [&](char c) { return std::count(squares.begin(), squares.end(), c); };
    if (!looksLikePlacement(trim(fen).substr(0, trim(fen).find(' ')))) {
        return TR("Not a position: a FEN gives eight ranks of eight squares, then the side to move.");
    }
    if (count('K') != 1) return TR("White needs one king, and only one.");
    if (count('k') != 1) return TR("Black needs one king, and only one.");
    if (!tour::readableFen(fen)) {
        return TR(
            "Not a position: a FEN gives eight ranks of eight squares, the side to move (w or b), the castling "
            "rights (KQkq or -), the en passant square (or -) and two move counters.");
    }
    chess::Board board;
    board.set960(chess960);
    board.setFen(fen);
    if ((board.pieces(chess::PieceType::PAWN) &
         (chess::Bitboard(chess::Rank::RANK_1) | chess::Bitboard(chess::Rank::RANK_8))) != 0) {
        return TR("A pawn is on the first or the last rank.");
    }
    if (board.isAttacked(board.kingSq(~board.sideToMove()), board.sideToMove()))
        return TR("The side that is not to move is in check.");
    if (board.checkers().count() > 2) return TR("The side to move is in check by more than two pieces.");
    if (!tour::legalPosition(board)) return TR("Not a legal position.");
    return {};
}

std::optional<ReplayGame> readPgnGame(const std::string& pgn, std::string& error) {
    auto game = parseReplay(pgn);
    if (!game) {
        error = TR("No game in it, or a start position (its FEN tag) that cannot be played.");
        return std::nullopt;
    }
    if (game->start_fen.empty()) game->start_fen = std::string(chess::constants::STARTPOS);
    return game;
}

bool gameIsChess960(const ReplayGame& game) {
    auto variant = game.header("Variant");
    for (auto& c : variant) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return variant.find("960") != std::string::npos || variant.find("fischer") != std::string::npos;
}

BoardText readBoardText(std::string_view text, bool variants) {
    BoardText out;
    text = trim(text);
    if (text.empty()) {
        out.error = TR("Nothing to read: the text is empty.");
        return out;
    }

    // A FEN that can only be a variant's (#215): crazyhouse's reserve, three-check's checks.
    const auto first = text.substr(0, text.find('\n'));
    if (const auto variant = variants ? variantOfFen(trim(first)) : std::nullopt) {
        const auto board = study::VariantBoard::fromFen(trim(first), *variant);
        if (!board) {
            out.error = trf("Not a position of {}.", variantLabel(*variant));
            return out;
        }
        out.kind    = BoardText::Kind::Position;
        out.variant = *variant;
        out.fen     = board->fen();
        return out;
    }
    // A FEN, or an EPD line: its first four fields, then the move counters when it has them.
    const auto fields = words(first);
    if (!fields.empty() && looksLikePlacement(fields[0])) {
        std::string fen(fields[0]);
        fen += " " + std::string(fields.size() > 1 ? fields[1] : "w");
        fen += " " + std::string(fields.size() > 2 ? fields[2] : "-");
        fen += " " + std::string(fields.size() > 3 ? fields[3] : "-");
        if (fields.size() > 5 && isNumber(fields[4]) && isNumber(fields[5])) {
            fen += " " + std::string(fields[4]) + " " + std::string(fields[5]);
        } else {
            fen += " 0 1";
        }
        out.chess960 = needsChess960(fen);
        if (auto problem = positionProblem(fen, out.chess960); !problem.empty()) {
            out.error = std::move(problem);
            return out;
        }
        chess::Board board;
        board.set960(out.chess960);
        board.setFen(fen);
        out.kind = BoardText::Kind::Position;
        out.fen  = board.getFen();
        return out;
    }

    if (hasTag(text)) {
        out.kind = BoardText::Kind::Games;
        out.pgn  = std::string(text);
        return out;
    }

    // Moves without tags: numbers and a result aside, in UCI or in SAN.
    std::vector<std::string> moves;
    for (auto w : words(text)) {
        // "12." "12..." "1.e4"
        const auto dot = w.find_last_of('.');
        if (dot != std::string_view::npos && isNumber(w.substr(0, w.find('.')))) w = w.substr(dot + 1);
        if (w.empty() || isResult(w)) continue;
        moves.emplace_back(w);
    }
    if (moves.empty()) {
        out.error = TR("No position, game or move found in the text.");
        return out;
    }
    if (std::all_of(moves.begin(), moves.end(), [](const std::string& m) { return isUciMove(m); })) {
        chess::Board board;
        std::string movetext;
        for (const auto& m : moves) {
            const auto move = chess::uci::uciToMove(board, m);
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end()) {
                if (movetext.empty()) {
                    out.error = trf("{} is not a legal move from the initial position.", m);
                    return out;
                }
                break;  // the moves up to it
            }
            if (board.sideToMove() == chess::Color::WHITE) movetext += fmt::format("{}. ", board.fullMoveNumber());
            movetext += chess::uci::moveToSan(board, move) + " ";
            board.makeMove<true>(move);
        }
        out.kind = BoardText::Kind::Games;
        out.pgn  = "[Event \"?\"]\n\n" + movetext + "*\n";
        return out;
    }
    // SAN: a PGN without its tags.
    std::string error;
    const std::string pgn = "[Event \"?\"]\n\n" + std::string(text) + "\n";
    const auto game       = readPgnGame(pgn, error);
    if (!game || game->moves.empty()) {
        out.error = TR("No position, game or move found in the text.");
        return out;
    }
    out.kind = BoardText::Kind::Games;
    out.pgn  = pgn;
    return out;
}

std::string gamePgn(const ReplayGame& game, bool chess960) { return gamePgn(GameTree{game, {}}, chess960); }

std::string gamePgn(const GameTree& tree, bool chess960) { return gamePgn(tree, chess960, nullptr); }

std::string cleanedPgn(const std::string& pgn, unsigned parts, bool chess960, bool* taken, int cut_plies) {
    if (taken) *taken = false;
    // A variant's game (#215) read and written again by its rules: never cut at its first drop as chess's would be.
    auto read = study::readPgnGame(pgn, true);
    if (!read.tree) return pgn;
    const auto went = cleanTree(*read.tree, parts, CleanScope{-1, -1, cut_plies});
    int any         = went.variation_moves + went.cut_moves;
    for (const int n : went.of) any += n;
    if (any == 0) return pgn;
    if (taken) *taken = true;
    if (study::lichessVariant(read.variant)) return gamePgn(*read.tree, read.variant);
    return gamePgn(*read.tree, chess960);
}

std::string frenchSan(std::string san) {
    constexpr std::string_view english = "KQRBN", french = "RDTFC";
    const auto local = [&](char& c) {
        if (const auto i = english.find(c); i != std::string_view::npos) c = french[i];
    };
    if (!san.empty()) local(san[0]);
    if (const auto eq = san.find('='); eq != std::string::npos && eq + 1 < san.size()) local(san[eq + 1]);
    return san;
}

std::string gamePgn(const GameTree& tree, bool chess960, const std::function<std::string(int)>& annotate) {
    return study::writePgnGame(tree, study::PgnWriteOptions{chess960, annotate});
}

std::string gamePgn(const GameTree& tree, study::Variant variant, const std::function<std::string(int)>& annotate) {
    study::PgnWriteOptions options{variant == study::Variant::Chess960, annotate};
    if (study::lichessVariant(variant)) options.variant = variant;
    return study::writePgnGame(tree, options);
}

std::vector<Variation> readVariations(const std::string& pgn, const ReplayGame& /*main*/, bool /*chess960*/) {
    auto read = study::readPgnGame(pgn);
    return read.tree ? std::move(read.tree->variations) : std::vector<Variation>{};
}

}  // namespace fcg
