#include "board_tournament.hpp"

#include <algorithm>
#include <ctime>
#include <system_error>

#include <fmt/include/fmt/format.h>
#include <chess.hpp>

#include <study/game_tree.hpp>
#include <tour/pgn_lines.hpp>
#include <tour/util.hpp>

namespace fcg {

namespace fs = std::filesystem;

namespace {

// The moves played from the position, or none when the tree does not hold the line shown (a game shown alone).
std::vector<chess::Move> candidatesOf(const ReplayGame& shown, const GameTree& tree, int line, int ply) {
    const auto held = lineOf(tree, line);
    const auto n    = static_cast<std::size_t>(ply);
    if (held.start_fen != shown.start_fen || held.moves.size() < n || shown.moves.size() < n ||
        !std::equal(shown.moves.begin(), shown.moves.begin() + static_cast<std::ptrdiff_t>(n), held.moves.begin(),
                    [](const auto& a, const auto& b) { return a.move == b.move; })) {
        if (n < shown.moves.size()) return {shown.moves[n].move};
        return {};
    }
    return movesFrom(tree, line, ply);
}

}  // namespace

std::vector<fastchess::book::Opening> boardOpenings(const ReplayGame& shown, const GameTree& tree, int line, int ply,
                                                    bool candidates) {
    ply = std::clamp(ply, 0, static_cast<int>(shown.moves.size()));
    fastchess::book::Opening base;
    base.fen_epd = shown.start_fen.empty() ? std::string(chess::constants::STARTPOS) : shown.start_fen;
    for (int i = 0; i < ply; ++i) base.moves.push_back(shown.moves[static_cast<std::size_t>(i)].move);

    std::vector<fastchess::book::Opening> out;
    if (candidates) {
        for (const auto& move : candidatesOf(shown, tree, line, ply)) {
            auto opening = base;
            opening.moves.push_back(move);
            out.push_back(std::move(opening));
        }
    }
    if (out.empty()) out.push_back(std::move(base));
    return out;
}

int boardCandidates(const ReplayGame& shown, const GameTree& tree, int line, int ply) {
    ply = std::clamp(ply, 0, static_cast<int>(shown.moves.size()));
    return static_cast<int>(candidatesOf(shown, tree, line, ply).size());
}

fs::path setBoardBook(MatchSetup& setup, const std::vector<fastchess::book::Opening>& openings, const fs::path& folder,
                      bool chess960, const std::string& white, const std::string& black) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    const auto now = std::time(nullptr);
    const auto tm  = localTime(now);
    char stamp[32];
    std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tm);
    auto book = folder / fmt::format("board-{}.pgn", stamp);
    for (int n = 2; fs::exists(book, ec); ++n) book = folder / fmt::format("board-{}-{}.pgn", stamp, n);
    (void)tour::writeOpeningsPgn(openings, book, chess960);

    setup.book            = book.string();
    setup.book_plies      = -1;
    setup.book_variations = false;
    setup.book_random     = false;  // in the order of the book: the game's move, then the variations'
    setup.book_start      = 1;
    setup.chess960        = chess960;
    if (!white.empty() && !black.empty()) {
        setup.format   = TournamentFormat::Match;
        setup.engine_a = white;
        setup.engine_b = black;
    }
    return book;
}

}  // namespace fcg
