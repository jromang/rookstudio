#include <algorithm>
#include <cstdlib>
#include <string>

#include <fmt/include/fmt/format.h>
#include <chess.hpp>
#include <tour/pgn_file.hpp>

#include "import.hpp"
#include "scan_board.hpp"
#include "variant.hpp"

namespace fcg::study {

namespace {

// The legal move of `board` that the fast board's move names.
chess::Move chessMove(const chess::Board& board, const CodedMove& wanted) {
    chess::Movelist list;
    chess::movegen::legalmoves(list, board);
    for (const auto& m : list) {
        const bool castle = m.typeOf() == chess::Move::CASTLING;
        const int promotion =
            m.typeOf() == chess::Move::PROMOTION ? static_cast<int>(m.promotionType()) : static_cast<int>(NO_KIND);
        if (m.from().index() == wanted.from && m.to().index() == wanted.to && promotion == wanted.promotion &&
            castle == ((wanted.flags & (MOVE_SHORT_CASTLE | MOVE_LONG_CASTLE)) != 0))
            return m;
    }
    return chess::Move(chess::Move::NO_MOVE);
}

// The clock and the evaluation a game kept for a ply, as the comment they were read from: "{[%clk 1:12:00] [%eval
// 0.35]} ", empty when it kept neither. A game kept without its text (nothing else in its comments) writes them back
// so.
std::string plyNotes(const ImportedGame& game, uint32_t ply) {
    std::string out;
    if (ply < game.clocks.size() && game.clocks[ply] >= 0) {
        const int64_t ms = game.clocks[ply], s = ms / 1000;
        out += fmt::format("[%clk {}:{:02}:{:02}", s / 3600, (s / 60) % 60, s % 60);
        if (ms % 1000 != 0) out += fmt::format(".{:03}", ms % 1000);
        out += "]";
    }
    if (ply < game.evals.size() && game.evals[ply] != ImportedGame::NO_EVAL) {
        const int v = game.evals[ply];
        if (!out.empty()) out += ' ';
        if (v > 29000)
            out += fmt::format("[%eval #{}]", 30000 - v);
        else if (v < -29000)
            out += fmt::format("[%eval #-{}]", 30000 + v);
        else
            out += fmt::format("[%eval {}{}.{:02}]", v < 0 ? "-" : "", std::abs(v) / 100, std::abs(v) % 100);
    }
    return out.empty() ? out : "{" + out + "} ";
}

// A variant's game without its text (#215): its codes, chess::Move's two bytes each, played on its board and written
// as Lichess writes them, up to a code that is no legal move.
std::string variantMoves(const ImportedGame& game) {
    std::string moves;
    auto board = VariantBoard::fromFen(
        game.start_fen.empty() ? variantStartFen(game.variant) : std::string_view(game.start_fen), game.variant);
    if (!board) return moves;
    for (uint32_t ply = 0; ply < game.plies && 2 * ply + 1 < game.moves.size(); ++ply) {
        const chess::Move move(static_cast<uint16_t>(game.moves[2 * ply] << 8 | game.moves[2 * ply + 1]));
        if (!board->isLegal(move)) break;
        if (board->sideToMove() == WHITE_SIDE)
            moves += std::to_string(board->fullMoveNumber()) + ". ";
        else if (ply == 0)
            moves += std::to_string(board->fullMoveNumber()) + "... ";
        moves += variantSan(*board, move) + " ";
        moves += plyNotes(game, ply);
        board->play(move);
    }
    return moves;
}

}  // namespace

std::string importedPgn(const ImportedGame& game) {
    if (!game.text.empty()) return game.text;
    std::string out;
    for (const auto& [key, value] : game.tags) out += tour::pgnTagPair(key, value);
    out += "\n";
    const char* result = game.result == '1' ? "1-0" : game.result == '0' ? "0-1" : game.result == '=' ? "1/2-1/2" : "*";
    if (lichessVariant(game.variant)) return out + variantMoves(game) + result + "\n";
    const std::string fen = game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen;
    chess::Board board;
    board.set960(game.chess960);
    board.setFen(fen);
    ScanBoard scan;
    std::string moves;
    if (scan.setFen(fen, game.chess960)) {
        // A code no move of the position has, or one cut short: the game is damaged from there, written up to it as
        // the other decoders read it (decode() would make it a null move, "--").
        Cursor cursor(game.moves, game.plies);
        for (uint32_t ply = 0;; ++ply) {
            const int code = cursor.next(scan);
            if (code == Cursor::END) break;
            const auto coded = scan.decode(code);
            if (coded.flags & MOVE_NULL) {
                moves += (board.sideToMove() == chess::Color::WHITE ? std::to_string(board.fullMoveNumber()) + ". "
                                                                    : std::string()) +
                         "-- ";
                board.makeNullMove();
                scan.play(coded);
                continue;
            }
            const auto move = chessMove(board, coded);
            if (move == chess::Move(chess::Move::NO_MOVE)) break;
            if (board.sideToMove() == chess::Color::WHITE)
                moves += std::to_string(board.fullMoveNumber()) + ". ";
            else if (ply == 0)
                moves += std::to_string(board.fullMoveNumber()) + "... ";
            moves += chess::uci::moveToSan(board, move) + " ";
            moves += plyNotes(game, ply);
            board.makeMove(move);
            scan.play(coded);
        }
    }
    return out + moves + result + "\n";
}

}  // namespace fcg::study

namespace fcg::study {

void syncTextTags(ImportedGame& game) {
    if (game.text.empty()) return;
    // The tag pairs end at the first line that is not one (blank lines between them passed over).
    std::size_t at = 0, rest = 0;
    const auto& text = game.text;
    while (at < text.size()) {
        auto end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::size_t first = at;
        while (first < end && (text[first] == ' ' || text[first] == '\t' || text[first] == '\r')) ++first;
        if (first < end && text[first] != '[') break;
        at   = end + 1;
        rest = std::min(at, text.size());
    }
    std::string head;
    for (const auto& [key, value] : game.tags) head += tour::pgnTagPair(key, value);
    head += "\n";
    game.text = head + text.substr(rest);
}

bool setGameTag(ImportedGame& game, std::string_view key, const std::string& value) {
    // The result is also the game's own field (its column) and the last word of its text.
    bool result_changed = false;
    if (key == "Result") {
        const char r = value == "1-0" ? '1' : value == "0-1" ? '0' : (value == "1/2-1/2" || value == "½-½") ? '=' : '*';
        const char was = game.result;
        game.result    = r;
        result_changed = was != r;
        if (!game.text.empty() && was != r) {
            const auto token = [](char c) -> std::string {
                return c == '1' ? "1-0" : c == '0' ? "0-1" : c == '=' ? "1/2-1/2" : "*";
            };
            auto end             = game.text.find_last_not_of(" \t\r\n");
            const auto old_token = token(was);
            if (end != std::string::npos && end + 1 >= old_token.size() &&
                game.text.compare(end + 1 - old_token.size(), old_token.size(), old_token) == 0)
                game.text.replace(end + 1 - old_token.size(), old_token.size(), token(r));
        }
    }
    auto& tags    = game.tags;
    const auto it = std::find_if(tags.begin(), tags.end(), [&](const auto& t) { return t.first == key; });
    if (value.empty()) {
        if (it == tags.end()) return result_changed;
        tags.erase(it);
    } else if (it != tags.end()) {
        if (it->second == value) return result_changed;
        it->second = value;
    } else {
        tags.emplace_back(std::string(key), value);
    }
    syncTextTags(game);
    return true;
}

}  // namespace fcg::study
