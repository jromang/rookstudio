#include "novelties.hpp"

#include <algorithm>
#include <limits>

namespace fcg::study {

std::vector<NoveltySpot> lineSpots(const chess::Board& start, std::span<const chess::Move> line, chess::Color side,
                                   int from_move) {
    std::vector<NoveltySpot> out;
    chess::Board board = start;
    std::vector<chess::Move> path;
    for (std::size_t i = 0;; ++i) {
        if (board.sideToMove() == side && static_cast<int>(board.fullMoveNumber()) >= from_move)
            out.push_back({path, board});
        if (i >= line.size()) break;
        board.makeMove<false>(line[i]);
        path.push_back(line[i]);
    }
    return out;
}

int defaultFromMove(const chess::Board& start, std::span<const chess::Move> line, chess::Color side) {
    const auto all = lineSpots(start, line, side, 0);
    if (all.empty()) return 1;
    const int last = static_cast<int>(all.back().board.fullMoveNumber());
    return std::min(NOVELTY_FROM_MOVE, last);
}

std::vector<NoveltySpot> branchSpots(const std::vector<RepertoireRow>& rows, std::size_t row, std::size_t from,
                                     int from_move) {
    std::vector<NoveltySpot> out;
    for (const auto& p : branchPositions(rows, row, from)) {
        NoveltySpot spot;
        bool legal = true;
        for (const auto& san : p.line) {
            try {
                const auto move = chess::uci::parseSan(spot.board, san);
                if (move == chess::Move::NO_MOVE) {
                    legal = false;
                    break;
                }
                spot.board.makeMove<false>(move);
                spot.path.push_back(move);
            } catch (...) {
                legal = false;
                break;
            }
        }
        if (legal && static_cast<int>(spot.board.fullMoveNumber()) >= from_move) out.push_back(std::move(spot));
    }
    return out;
}

std::vector<std::size_t> titlePlies(std::span<const std::vector<chess::Move>> paths) {
    std::vector<std::size_t> out(paths.size(), 1);
    // The last `k` moves of a path, as their codes.
    const auto tail = [&](std::size_t i, std::size_t k) {
        const auto& p = paths[i];
        std::vector<uint16_t> codes;
        for (std::size_t j = p.size() - std::min(k, p.size()); j < p.size(); ++j) codes.push_back(p[j].move());
        return codes;
    };
    std::vector<bool> done(paths.size(), false);
    for (std::size_t i = 0; i < paths.size(); ++i) {
        if (done[i] || paths[i].empty()) continue;
        // Those whose title is the same: the same last move at the same ply.
        std::vector<std::size_t> group{i};
        for (std::size_t j = i + 1; j < paths.size(); ++j)
            if (!done[j] && paths[j].size() == paths[i].size() && tail(j, 1) == tail(i, 1)) group.push_back(j);
        for (const auto g : group) done[g] = true;
        if (group.size() < 2) continue;
        const std::size_t length = paths[i].size();
        std::size_t k            = std::min<std::size_t>(2, length);  // back to the side's move before
        for (;; ++k) {
            bool apart = true;
            for (std::size_t a = 0; a < group.size() && apart; ++a)
                for (std::size_t b = a + 1; b < group.size() && apart; ++b)
                    apart = tail(group[a], k) != tail(group[b], k);
            if (apart || k >= length) break;
        }
        for (const auto g : group) out[g] = k;
    }
    return out;
}

int64_t comparable(int cp, int mate) {
    constexpr int64_t MATE = 1'000'000;
    if (mate > 0) return MATE - mate;
    if (mate < 0) return -MATE - mate;
    return cp;
}

uint64_t explorerGames(const HumanMoves& answer, uint16_t move, bool& at_most) {
    at_most        = false;
    uint64_t least = std::numeric_limits<uint64_t>::max();
    for (const auto& [code, games] : answer.moves) {
        if (code == move) return games;
        least = std::min(least, games);
    }
    if (answer.moves.size() < EXPLORER_MOVES) return 0;
    at_most = true;
    return least;
}

std::vector<NoveltyCandidate> noveltyCandidates(std::span<const SearchedMove> searched, const NoveltySources& sources,
                                                const NoveltyRules& rules) {
    std::vector<NoveltyCandidate> out;
    if (searched.empty()) return out;
    int64_t best = std::numeric_limits<int64_t>::min();
    for (const auto& s : searched) best = std::max(best, comparable(s.cp, s.mate));
    for (std::size_t i = 0; i < searched.size(); ++i) {
        const auto& s = searched[i];
        NoveltyCandidate c;
        c.searched     = s;
        c.best         = i == 0;
        const auto gap = best - comparable(s.cp, s.mate);
        if (gap > 2 * static_cast<int64_t>(rules.window_cp)) continue;
        c.gap_cp    = static_cast<int>(gap);
        c.in_window = gap <= rules.window_cp;
        for (const auto& [code, games] : sources.moves)
            if (code == s.move.move()) c.games += games;
        if (sources.lichess) c.lichess = explorerGames(*sources.lichess, s.move.move(), c.lichess_at_most);
        if (c.total() > rules.rare) continue;
        out.push_back(c);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const NoveltyCandidate& a, const NoveltyCandidate& b) { return a.gap_cp < b.gap_cp; });
    return out;
}

std::optional<GamesMove> gamesMove(const NoveltySources& sources) {
    std::optional<GamesMove> out;
    for (const auto& [code, games] : sources.moves)
        if (games > 0 && (!out || games > out->games)) out = GamesMove{code, games, false};
    if (out || !sources.lichess) return out;
    for (const auto& [code, games] : sources.lichess->moves)
        if (games > 0 && (!out || games > out->games)) out = GamesMove{code, games, true};
    return out;
}

NoveltyHold noveltyHold(bool live_game, std::span<const uint64_t> in_progress, std::span<const uint64_t> positions) {
    if (live_game) return NoveltyHold::LiveGame;
    for (const auto key : positions)
        if (std::binary_search(in_progress.begin(), in_progress.end(), key)) return NoveltyHold::GameInProgress;
    return NoveltyHold::None;
}

bool asksExplorer(bool chosen, bool linked, bool live_game) { return chosen && linked && !live_game; }

int nightSeconds(std::size_t positions) {
    const auto share = NIGHT_SECONDS / static_cast<int64_t>(std::max<std::size_t>(1, positions));
    return static_cast<int>(std::clamp<int64_t>(share, NIGHT_LEAST, NIGHT_MOST));
}

}  // namespace fcg::study
