#include "plays_like.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "dossier.hpp"
#include "query.hpp"

namespace fcg::study {

PlaysLikeClass playsLikeClass(std::string_view time_control, std::string_view event) {
    if (const auto p = firstTimePeriod(time_control)) {
        if (p->moves == 1 && p->base >= 86400) return PlaysLikeClass::None;  // correspondence: days a move
        const double seconds = p->base + 40 * p->increment;
        return seconds < 179 ? PlaysLikeClass::None : seconds < 479 ? PlaysLikeClass::Blitz : PlaysLikeClass::Slow;
    }
    const auto words = foldText(event);
    if (words.find("bullet") != std::string::npos) return PlaysLikeClass::None;
    if (words.find("blitz") != std::string::npos) return PlaysLikeClass::Blitz;
    return PlaysLikeClass::Slow;
}

const plays_like::Calibration& playsLikeCalibration(PlaysLikeClass speed) {
    return speed == PlaysLikeClass::Blitz ? plays_like::BLITZ : plays_like::SLOW;
}

std::optional<PlaysLikeSums> playsLikeSums(const Maia3Net& net, std::span<const chess::Move> moves, bool white,
                                           int opponent, const std::atomic<bool>* cancel) {
    // As fcg-study-bench plays-like reads a side (the figures the study was made from).
    PlaysLikeSums out;
    const chess::Board start;
    chess::Board board = start;
    const auto side    = white ? chess::Color::WHITE : chess::Color::BLACK;
    std::vector<int> indices;
    for (std::size_t ply = 0; ply < moves.size(); ++ply) {
        if (cancel && cancel->load(std::memory_order_relaxed)) return std::nullopt;
        const auto move = moves[ply];
        if (board.sideToMove() == side) {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            const int played = maia3MoveIndex(board, move);
            if (legal.size() >= 2 && played >= 0) {
                indices.clear();
                for (const auto& l : legal) indices.push_back(maia3MoveIndex(board, l));
                const auto input = maia3Input(start, moves.first(ply));
                for (std::size_t r = 0; r < plays_like::GRID.size(); ++r) {
                    const auto computed = net.compute(input, plays_like::GRID[r], opponent);
                    const auto& logits  = computed.moves;
                    double top          = -1e30;
                    for (const int i : indices)
                        if (i >= 0) top = std::max(top, static_cast<double>(logits[static_cast<std::size_t>(i)]));
                    double sum = 0;
                    for (const int i : indices)
                        if (i >= 0) sum += std::exp(static_cast<double>(logits[static_cast<std::size_t>(i)]) - top);
                    out.sums[r] += static_cast<double>(logits[static_cast<std::size_t>(played)]) - top - std::log(sum);
                }
                ++out.moves;
            }
        }
        board.makeMove<true>(move);
    }
    return out;
}

double playsLikeRaw(std::span<const double, plays_like::GRID.size()> sums) {
    // The natural cubic spline: its second derivatives (c, a half of them) from the tridiagonal system, the ends zero.
    constexpr std::size_t n = plays_like::GRID.size();
    std::array<double, n> x{}, h{}, c{};
    for (std::size_t i = 0; i < n; ++i) x[i] = plays_like::GRID[i];
    for (std::size_t i = 0; i + 1 < n; ++i) h[i] = x[i + 1] - x[i];
    {
        std::array<double, n> diag{}, rhs{}, upper{};
        diag[0] = 1;
        for (std::size_t i = 1; i + 1 < n; ++i) {
            diag[i]  = 2 * (h[i - 1] + h[i]);
            upper[i] = h[i];
            rhs[i]   = 3 * ((sums[i + 1] - sums[i]) / h[i] - (sums[i] - sums[i - 1]) / h[i - 1]);
        }
        diag[n - 1] = 1;
        // Forward elimination (the lower diagonal is h[i - 1] on the inner rows, zero on the last), then back.
        for (std::size_t i = 1; i < n; ++i) {
            const double lower = i + 1 < n ? h[i - 1] : 0.0;
            const double m     = lower / diag[i - 1];
            diag[i] -= m * upper[i - 1];
            rhs[i] -= m * rhs[i - 1];
        }
        c[n - 1] = rhs[n - 1] / diag[n - 1];
        for (std::size_t i = n - 1; i-- > 0;) c[i] = (rhs[i] - upper[i] * c[i + 1]) / diag[i];
    }
    double best = x[0], best_value = -1e300;
    for (int r = plays_like::GRID.front(); r <= plays_like::GRID.back(); r += plays_like::STEP) {
        std::size_t i = 0;
        while (i + 2 < n && r > x[i + 1]) ++i;  // the interval r is in (its left knot at or below it)
        const double dx    = r - x[i];
        const double b     = (sums[i + 1] - sums[i]) / h[i] - h[i] * (2 * c[i] + c[i + 1]) / 3;
        const double d     = (c[i + 1] - c[i]) / (3 * h[i]);
        const double value = sums[i] + b * dx + c[i] * dx * dx + d * dx * dx * dx;
        if (value > best_value) {
            best_value = value;
            best       = r;
        }
    }
    return best;
}

int playsLikeMargin(const plays_like::Calibration& calibration, int games, double rating) {
    if (games <= 0) return 0;
    double margin = 1.96 * std::sqrt(calibration.sigma_p * calibration.sigma_p +
                                     calibration.sigma_g * calibration.sigma_g / static_cast<double>(games));
    if (rating < plays_like::WIDER_UNDER) margin *= plays_like::WIDER;
    return static_cast<int>(std::lround(margin / 10)) * 10;
}

std::optional<PlaysLike> playsLike(PlaysLikeClass speed, std::span<const double, plays_like::GRID.size()> sums,
                                   int games) {
    if (speed == PlaysLikeClass::None || games < plays_like::MIN_GAMES) return std::nullopt;
    const auto& cal = playsLikeCalibration(speed);
    PlaysLike out;
    out.speed           = speed;
    out.games           = games;
    const double rating = (playsLikeRaw(sums) - cal.a) / cal.b;
    out.margin          = playsLikeMargin(cal, games, rating);
    if (rating > cal.high) {
        out.beyond = 1;
        out.rating = cal.high;
    } else if (rating < cal.low) {
        out.beyond = -1;
        out.rating = cal.low;
    } else {
        out.rating = static_cast<int>(std::lround(rating / 10)) * 10;
    }
    return out;
}

}  // namespace fcg::study
