#include "board_overlays.hpp"

#include <algorithm>
#include <map>

namespace fcg::overlays {

namespace {

using chess::Bitboard;
using chess::Color;
using chess::PieceType;
using chess::Square;

// The squares of a bitboard.
std::vector<Square> squares(Bitboard bb) {
    std::vector<Square> out;
    while (bb) out.emplace_back(static_cast<int>(bb.pop()));
    return out;
}

// The cheapest of the men of `color` attacking `square`; 0 when none does.
int cheapestAttacker(const chess::Board& board, Color color, Square square) {
    int best = 0;
    for (const auto from : squares(chess::attacks::attackers(board, color, square))) {
        const int v = value(board.at(from).type());
        if (best == 0 || v < best) best = v;
    }
    return best;
}

}  // namespace

int value(PieceType type) {
    switch (static_cast<int>(type)) {
        case static_cast<int>(PieceType::underlying::PAWN):
            return 1;
        case static_cast<int>(PieceType::underlying::KNIGHT):
        case static_cast<int>(PieceType::underlying::BISHOP):
            return 3;
        case static_cast<int>(PieceType::underlying::ROOK):
            return 5;
        case static_cast<int>(PieceType::underlying::QUEEN):
            return 9;
        default:
            return 100;
    }
}

std::vector<Attack> attacked(const chess::Board& board) {
    std::vector<Attack> out;
    for (const auto sq : squares(board.occ())) {
        const auto piece = board.at(sq);
        if (piece.type() == PieceType::KING) continue;
        const Color own   = piece.color();
        const int against = cheapestAttacker(board, ~own, sq);
        if (against == 0) continue;
        const bool defended = chess::attacks::attackers(board, own, sq).count() > 0;
        out.push_back({sq, !defended || against < value(piece.type())});
    }
    return out;
}

std::vector<Square> loose(const chess::Board& board) {
    std::vector<Square> out;
    for (const auto sq : squares(board.occ())) {
        const auto piece = board.at(sq);
        if (piece.type() == PieceType::KING) continue;
        if (chess::attacks::attackers(board, piece.color(), sq).count() == 0) out.push_back(sq);
    }
    return out;
}

std::array<int, 64> control(const chess::Board& board) {
    std::array<int, 64> out{};
    for (int i = 0; i < 64; ++i) {
        const Square sq(i);
        out[static_cast<std::size_t>(i)] = chess::attacks::attackers(board, Color::WHITE, sq).count() -
                                           chess::attacks::attackers(board, Color::BLACK, sq).count();
    }
    return out;
}

std::array<int, 64> mobility(const chess::Board& board) {
    std::array<int, 64> out;
    out.fill(-1);
    const auto count = [&](const chess::Board& b) {
        chess::Movelist moves;
        chess::movegen::legalmoves(moves, b);
        for (const auto sq : squares(b.us(b.sideToMove()))) out[static_cast<std::size_t>(sq.index())] = 0;
        for (const auto& m : moves) ++out[static_cast<std::size_t>(m.from().index())];
    };
    count(board);
    auto other = board;
    other.makeNullMove();
    count(other);
    return out;
}

std::vector<Square> weak(const chess::Board& board, Color color) {
    std::vector<Square> out;
    const bool white = color == Color::WHITE;
    const auto own   = board.pieces(PieceType::PAWN, color);
    for (const int rank : white ? std::array{2, 3} : std::array{5, 4}) {
        for (int file = 0; file < 8; ++file) {
            bool covered = false;
            for (const int f : {file - 1, file + 1}) {
                if (f < 0 || f > 7) continue;
                // A pawn of its own behind the square on a file beside can still come to attack it.
                for (int r = white ? 1 : 6; white ? r < rank : r > rank; r += white ? 1 : -1) {
                    if (own.check(Square(chess::File(f), chess::Rank(r)).index())) covered = true;
                }
            }
            if (!covered) out.emplace_back(chess::File(file), chess::Rank(rank));
        }
    }
    return out;
}

std::vector<PawnMark> pawns(const chess::Board& board) {
    std::vector<PawnMark> out;
    for (const Color color : {Color::WHITE, Color::BLACK}) {
        const auto own   = board.pieces(PieceType::PAWN, color);
        const auto other = board.pieces(PieceType::PAWN, ~color);
        const auto on    = [](Bitboard bb, int file, int rank) {
            return file >= 0 && file < 8 && bb.check(Square(chess::File(file), chess::Rank(rank)).index());
        };
        for (const auto sq : squares(own)) {
            const int file = static_cast<int>(sq.file()), rank = static_cast<int>(sq.rank());
            bool beside = false, doubled = false, blocked = false;
            for (int r = 0; r < 8; ++r) {
                beside           = beside || on(own, file - 1, r) || on(own, file + 1, r);
                doubled          = doubled || (r != rank && on(own, file, r));
                const bool ahead = color == Color::WHITE ? r > rank : r < rank;
                if (ahead) blocked = blocked || on(other, file - 1, r) || on(other, file, r) || on(other, file + 1, r);
            }
            if (!beside) out.push_back({sq, PawnKind::Isolated});
            if (doubled) out.push_back({sq, PawnKind::Doubled});
            if (!blocked) out.push_back({sq, PawnKind::Passed});
        }
    }
    return out;
}

std::vector<Square> path(chess::Board start, const std::vector<chess::Move>& moves, Square square) {
    // Each piece of the start given a number, followed move by move; its squares kept.
    std::array<int, 64> id;
    id.fill(-1);
    std::map<int, std::vector<Square>> trail;
    int next = 0;
    for (const auto sq : squares(start.occ())) {
        id[static_cast<std::size_t>(sq.index())] = next;
        trail[next++].push_back(sq);
    }
    const auto go = [&](Square from, Square to) {
        const int who                              = id[static_cast<std::size_t>(from.index())];
        id[static_cast<std::size_t>(from.index())] = -1;
        id[static_cast<std::size_t>(to.index())]   = who;
        if (who >= 0 && trail[who].back() != to) trail[who].push_back(to);
    };
    for (const auto& m : moves) {
        const auto from = m.from(), to = m.to();
        if (m.typeOf() == chess::Move::CASTLING) {
            // Stored as the king taking its rook: the king to the g or c file, the rook to the f or d file.
            const bool king_side = to.file() > from.file();
            const auto rank      = from.rank();
            const Square king_to(king_side ? chess::File::FILE_G : chess::File::FILE_C, rank);
            const Square rook_to(king_side ? chess::File::FILE_F : chess::File::FILE_D, rank);
            const int king                             = id[static_cast<std::size_t>(from.index())];
            const int rook                             = id[static_cast<std::size_t>(to.index())];
            id[static_cast<std::size_t>(from.index())] = id[static_cast<std::size_t>(to.index())] = -1;
            id[static_cast<std::size_t>(king_to.index())]                                         = king;
            id[static_cast<std::size_t>(rook_to.index())]                                         = rook;
            if (king >= 0 && trail[king].back() != king_to) trail[king].push_back(king_to);
            if (rook >= 0 && trail[rook].back() != rook_to) trail[rook].push_back(rook_to);
        } else {
            if (m.typeOf() == chess::Move::ENPASSANT) {
                const Square taken(to.file(), from.rank());
                id[static_cast<std::size_t>(taken.index())] = -1;
            }
            go(from, to);
        }
        start.makeMove(m);
    }
    const int who = id[static_cast<std::size_t>(square.index())];
    if (who < 0) return {square};
    return trail[who];
}

MoveVerdict verdictOf(int loss) {
    if (loss <= 30) return MoveVerdict::Good;
    if (loss <= 100) return MoveVerdict::Playable;
    return MoveVerdict::Bad;
}

}  // namespace fcg::overlays
