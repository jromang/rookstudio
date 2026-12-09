#include "position_match.hpp"

#include "dgt_protocol.hpp"

namespace fcg::eboard {

namespace {

// A copy of a board to play moves on: chess::Board has virtual functions but no virtual destructor, and nothing
// derives from this one.
struct PlayBoard final : chess::Board {
    PlayBoard(const chess::Board& board) : chess::Board(board) {}
};

chess::Piece pieceOf(std::uint8_t code) {
    using P = chess::Piece;
    switch (code) {
        case dgt::WPawn:
            return P::WHITEPAWN;
        case dgt::WKnight:
            return P::WHITEKNIGHT;
        case dgt::WBishop:
            return P::WHITEBISHOP;
        case dgt::WRook:
            return P::WHITEROOK;
        case dgt::WQueen:
            return P::WHITEQUEEN;
        case dgt::WKing:
            return P::WHITEKING;
        case dgt::BPawn:
            return P::BLACKPAWN;
        case dgt::BKnight:
            return P::BLACKKNIGHT;
        case dgt::BBishop:
            return P::BLACKBISHOP;
        case dgt::BRook:
            return P::BLACKROOK;
        case dgt::BQueen:
            return P::BLACKQUEEN;
        case dgt::BKing:
            return P::BLACKKING;
        default:
            return P::NONE;
    }
}

// The square of the board's field (0 = a8 ... 63 = h1), the board lying normally.
int squareOfField(int field) { return (7 - field / 8) * 8 + field % 8; }

std::vector<chess::Move> legalMoves(const chess::Board& board) {
    chess::Movelist list;
    chess::movegen::legalmoves(list, board);
    return {list.begin(), list.end()};
}

// The one legal move from `board` that leaves the pieces as `found`, if there is exactly one.
std::optional<chess::Move> oneMove(const chess::Board& board, const Squares& found) {
    std::optional<chess::Move> match;
    PlayBoard play(board);
    for (const auto move : legalMoves(board)) {
        play.makeMove(move);
        const bool fits = squaresOf(play) == found;
        play.unmakeMove(move);
        if (!fits) continue;
        if (match) return std::nullopt;  // two moves fit: not this one
        match = move;
    }
    return match;
}

// The two moves, one by each side, that leave the pieces as `found`, if exactly one pair does.
std::optional<std::vector<chess::Move>> twoMoves(const chess::Board& board, const Squares& found) {
    std::optional<std::vector<chess::Move>> match;
    PlayBoard play(board);
    for (const auto first : legalMoves(board)) {
        play.makeMove(first);
        if (const auto second = oneMove(play, found)) {
            if (match) {
                play.unmakeMove(first);
                return std::nullopt;
            }
            match = std::vector<chess::Move>{first, *second};
        }
        play.unmakeMove(first);
    }
    return match;
}

}  // namespace

Squares squaresOf(const chess::Board& board) {
    Squares squares;
    for (int sq = 0; sq < 64; ++sq) squares[std::size_t(sq)] = board.at(chess::Square(sq));
    return squares;
}

Squares fromBoard(const std::array<std::uint8_t, 64>& codes, Orientation orientation) {
    Squares squares;
    for (int field = 0; field < 64; ++field) {
        const int sq                                                            = squareOfField(field);
        squares[std::size_t(orientation == Orientation::Normal ? sq : 63 - sq)] = pieceOf(codes[std::size_t(field)]);
    }
    return squares;
}

std::optional<Orientation> orientationOf(const std::array<std::uint8_t, 64>& codes, const Squares& expected) {
    const bool normal  = fromBoard(codes, Orientation::Normal) == expected;
    const bool rotated = fromBoard(codes, Orientation::Rotated) == expected;
    if (normal == rotated) return std::nullopt;
    return normal ? Orientation::Normal : Orientation::Rotated;
}

std::vector<SquareDifference> differences(const Squares& wanted, const Squares& found) {
    std::vector<SquareDifference> list;
    for (int sq = 0; sq < 64; ++sq)
        if (wanted[std::size_t(sq)] != found[std::size_t(sq)])
            list.push_back({chess::Square(sq), wanted[std::size_t(sq)], found[std::size_t(sq)]});
    return list;
}

Reading read(const chess::Board& board, std::span<const Squares> before, const chess::Board* previous,
             const Squares& found) {
    Reading reading;
    if (squaresOf(board) == found) {
        reading.kind = Reading::Kind::InStep;
        return reading;
    }
    if (const auto move = oneMove(board, found)) {
        reading.kind  = Reading::Kind::Moves;
        reading.moves = {*move};
        return reading;
    }
    // The latest position first: a piece put back where it came from takes back one move, not three.
    for (std::size_t back = 1; back <= before.size(); ++back) {
        if (before[before.size() - back] == found) {
            reading.kind      = Reading::Kind::TakeBack;
            reading.take_back = int(back);
            return reading;
        }
    }
    if (previous) {
        if (const auto move = oneMove(*previous, found)) {
            reading.kind      = Reading::Kind::Replaced;
            reading.take_back = 1;
            reading.moves     = {*move};
            return reading;
        }
    }
    if (auto moves = twoMoves(board, found)) {
        reading.kind  = Reading::Kind::Moves;
        reading.moves = std::move(*moves);
        return reading;
    }
    return reading;
}

std::optional<ImpossibleMove> impossibleMove(const chess::Board& board, const std::vector<SquareDifference>& diff) {
    if (diff.size() != 2) return std::nullopt;
    for (int i = 0; i < 2; ++i) {
        const auto& from = diff[std::size_t(i)];
        const auto& to   = diff[std::size_t(1 - i)];
        if (from.wanted == chess::Piece::NONE || from.found != chess::Piece::NONE) continue;
        if (to.found != from.wanted || from.wanted.color() != board.sideToMove()) continue;
        return ImpossibleMove{from.wanted, from.square, to.square};
    }
    return std::nullopt;
}

}  // namespace fcg::eboard
