#include "striking.hpp"

#include <algorithm>

#include "scan_board.hpp"

namespace fcg::study {

namespace {

int material(const chess::Board& b, chess::Color c) {
    using chess::PieceType;
    return b.pieces(PieceType::PAWN, c).count() + 3 * b.pieces(PieceType::KNIGHT, c).count() +
           3 * b.pieces(PieceType::BISHOP, c).count() + 5 * b.pieces(PieceType::ROOK, c).count() +
           9 * b.pieces(PieceType::QUEEN, c).count();
}

int balance(const chess::Board& b, chess::Color c) { return material(b, c) - material(b, ~c); }

bool mated(const chess::Board& b) {
    if (!b.inCheck()) return false;
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, b);
    return moves.empty();
}

}  // namespace

std::vector<Striking> strikingCandidates(chess::Board start, const std::vector<chess::Move>& moves) {
    std::vector<chess::Board> at{start};
    at.reserve(moves.size() + 1);
    for (const auto& m : moves) {
        start.makeMove(m);
        at.push_back(start);
    }
    const std::size_t n = moves.size();
    const auto pos      = [&](std::size_t ply) -> const chess::Board& { return at[std::min(ply, n)]; };
    std::vector<Striking> out;
    std::array<std::size_t, 2> busy{0, 0};  // a side's plies already in a candidate
    for (std::size_t i = 0; i < n; ++i) {
        const auto& before = at[i];
        const auto side    = before.sideToMove();
        const int s        = side == chess::Color::WHITE ? WHITE_SIDE : BLACK_SIDE;
        if (i < busy[static_cast<std::size_t>(s)] || moves[i].typeOf() == chess::Move::PROMOTION) continue;
        const int b0 = balance(before, side);

        // A sacrifice: behind by two pawns or more after the opponent's reply, and still after the next one.
        const bool given = i + 2 <= n && balance(pos(i + 2), side) <= b0 - 2 && balance(pos(i + 4), side) <= b0 - 2;
        if (given) {
            const int after1 = balance(pos(i + 2), side);
            const int after2 = balance(pos(i + 4), side);
            Striking c;
            c.ply            = static_cast<uint32_t>(i);
            c.side           = s;
            c.given          = b0 - std::min(after1, after2);
            std::size_t last = i + 2;
            while (last + 2 <= n && balance(pos(last + 2), side) <= b0 - 2) last += 2;
            c.plies = static_cast<int>(last - i);
            for (std::size_t r = i + 1; r < last && r < n; r += 2)
                if (at[r].inCheck() || at[r].isCapture(moves[r])) ++c.forced;
            // The side that gave mates at the end of it.
            const auto& end = pos(last + 1);
            c.mate          = mated(end) && end.sideToMove() != side;
            out.push_back(c);
            busy[static_cast<std::size_t>(s)] = last;
            continue;
        }

        // A combination: checks and captures in a row, two of them at least, that win material or mate.
        std::size_t k = i;
        int length    = 0;
        bool mate     = false;
        bool checks   = false;  // recaptures alone are no combination
        while (k < n && (at[k].isCapture(moves[k]) || at[k + 1].inCheck())) {
            ++length;
            checks = checks || at[k + 1].inCheck();
            if (mated(at[k + 1])) {
                mate = true;
                break;
            }
            k += 2;
        }
        if (length >= 2 && checks) {
            // Measured after the reply to its last move; a mate ends it at once.
            const std::size_t end = std::min(mate ? k + 1 : k, n);
            const int won         = balance(pos(end), side) - b0;
            if (mate || won >= 2) {
                Striking c;
                c.ply         = static_cast<uint32_t>(i);
                c.side        = s;
                c.combination = true;
                c.given       = std::max(0, won);
                c.plies       = static_cast<int>(end - i);
                c.mate        = mate;
                for (std::size_t r = i + 1; r < end && r < n; r += 2)
                    if (at[r].inCheck() || at[r].isCapture(moves[r])) ++c.forced;
                out.push_back(c);
                busy[static_cast<std::size_t>(s)] = end;
                continue;
            }
        }
    }
    return out;
}

bool strikingConfirmed(const Striking& s, int eval_cp, int mate) {
    if (mate > 0) return true;
    if (mate < 0) return false;
    return s.combination ? eval_cp >= 100 : eval_cp >= -30;
}

int strikingScore(const Striking& s, int eval_cp, int mate) {
    int score = 0;
    if (s.combination) {
        score = std::min(s.given, 9) * 5 + std::min(s.plies, 10) * 3 + std::min(s.forced, 4) * 4 + (s.mate ? 9 : 0);
    } else {
        score = std::min(s.given, 9) * 6 + std::min(s.plies, 20) + std::min(s.forced, 4) * 4;
        if (mate > 0 || eval_cp >= 200) score += 10;
    }
    return std::clamp(score, 0, 100);
}

int interestOf(const HeaderNumbers& g) noexcept {
    int score = 0;
    if (g.result == '1' || g.result == '0') score += 25;
    if (g.white_elo && g.black_elo) {
        const int average = (g.white_elo + g.black_elo) / 2;
        score += std::clamp((average - 1900) / 15, 0, 30);
        const bool upset = (g.result == '1' && g.white_elo + 150 <= g.black_elo) ||
                           (g.result == '0' && g.black_elo + 150 <= g.white_elo);
        if (upset) score += 15;
    }
    if (g.flags & GAME_ANNOTATED) score += 20;
    if (g.plies >= 40 && g.plies <= 200) score += 10;
    return std::clamp(score, 0, 100);
}

}  // namespace fcg::study
