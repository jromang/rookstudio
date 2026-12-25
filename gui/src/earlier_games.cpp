#include "earlier_games.hpp"

#include <algorithm>
#include <charconv>

#include <chess.hpp>

#include <study/game_tree.hpp>
#include <study/merge_games.hpp>
#include <study/pgn_reader.hpp>
#include <study/store.hpp>

#include "board_text.hpp"
#include "i18n.hpp"
#include "lichess_api.hpp"
#include "pgn_store.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

int number(const std::string& text) {
    int v              = 0;
    const auto [p, ec] = std::from_chars(text.data(), text.data() + text.size(), v);
    return ec == std::errc() ? v : 0;
}

int meanRating(int white, int black) {
    if (white > 0 && black > 0) return (white + black) / 2;
    return std::max(white, black);
}

// A FEN's position: its pieces, side, castling and en passant, without the move counters.
std::string positionOf(const std::string& fen) {
    std::size_t at = 0;
    for (int fields = 0; fields < 4 && at != std::string::npos; ++fields) at = fen.find(' ', at + (fields ? 1 : 0));
    return at == std::string::npos ? fen : fen.substr(0, at);
}

// A move as the walk writes it: castling as the king's two squares, "e1g1", where the explorer may write the king
// taking its rook, "e1h1".
std::string standardUci(const chess::Board& board, std::string uci) {
    if (uci.size() < 4) return uci;
    const chess::Square from(uci.substr(0, 2)), to(uci.substr(2, 2));
    if (!from.is_valid() || !to.is_valid()) return uci;
    const auto piece = board.at(from), target = board.at(to);
    if (piece.type() == chess::PieceType::KING && target.type() == chess::PieceType::ROOK &&
        piece.color() == target.color())
        uci[2] = uci[2] > uci[0] ? 'g' : 'c';
    return uci;
}

}  // namespace

commentary::EarlierOptions earlierOptions(const EarlierSettings& s, const ReplayGame& game) {
    commentary::EarlierOptions o;
    o.mode       = s.mode == 1 ? commentary::EarlierMode::Followed : commentary::EarlierMode::Departures;
    o.book_games = static_cast<uint32_t>(std::clamp(s.book_games, EARLIER_BOOK_MIN, EARLIER_BOOK_MAX));
    o.plies      = static_cast<std::size_t>(std::clamp(s.plies, EARLIER_PLIES_MIN, EARLIER_PLIES_MAX));
    o.date       = study::packDate(study::gameDate(game));
    o.rating     = meanRating(number(game.header("WhiteElo")), number(game.header("BlackElo")));
    o.white      = game.header("White");
    o.black      = game.header("Black");
    return o;
}

std::string earlierHead(const commentary::EarlierFindings& f, const ReplayGame& game, bool chess960,
                        const std::string& sources) {
    if (!f.reached) return {};
    const auto move = [&](std::size_t ply) { return localLine(commentary::numberedMove(game, chess960, ply)); };
    const auto n    = game.moves.size();
    const auto book = f.book_games;
    if (f.novelty) {
        const auto nov = move(*f.novelty);
        if (f.book_plies == 0) {
            if (*f.novelty == 0) return trf("Earlier games of {}: none played {}.", sources, nov);
            // Its first move played by fewer earlier games than theory takes (fewer than one: none).
            const auto least = f.theory_games;
            if (least <= 1)
                return trf("Earlier games of {}: none played {}; its novelty is {}.", sources, move(0), nov);
            return trn("Earlier games of {}: fewer than {} game played {}; its novelty is {}.",
                       "Earlier games of {}: fewer than {} games played {}; its novelty is {}.", least, sources,
                       ui::exactCount(least), move(0), nov);
        }
        const auto last = move(f.book_plies - 1);
        if (*f.novelty == f.book_plies)
            return trn("Earlier games of {}: {} game up to {}; the game leaves theory at {}.",
                       "Earlier games of {}: {} games up to {}; the game leaves theory at {}.", book, sources,
                       ui::exactCount(book), last, nov);
        return trn("Earlier games of {}: {} game up to {}; the game leaves theory at {}, its novelty is {}.",
                   "Earlier games of {}: {} games up to {}; the game leaves theory at {}, its novelty is {}.", book,
                   sources, ui::exactCount(book), last, move(f.book_plies), nov);
    }
    if (f.to_end)
        return trn("Earlier games of {}: the game follows them to its end ({} game).",
                   "Earlier games of {}: the game follows them to its end ({} games).", f.at_end, sources,
                   ui::exactCount(f.at_end));
    if (f.book_plies > 0 && f.book_plies < n)
        return trn("Earlier games of {}: {} game up to {}; the game leaves theory at {}.",
                   "Earlier games of {}: {} games up to {}; the game leaves theory at {}.", book, sources,
                   ui::exactCount(book), move(f.book_plies - 1), move(f.book_plies));
    return {};
}

commentary::EarlierWords earlierWords(std::string head, std::vector<std::string> bases) {
    commentary::EarlierWords w;
    w.head       = std::move(head);
    w.so_far     = TR("so far: {}");
    w.last_known = TR("{}: the last game known here");
    w.language   = i18n::languageCode();  // where languages are marked already (#190)
    w.bases      = std::move(bases);
    return w;
}

std::string earlierButton(const commentary::EarlierWritten& w, int mode) {
    const int n = mode == 1 ? w.comments : w.references;
    if (n > 0 && w.novelty)
        return mode == 1 ? trn("Write {} comment and N", "Write {} comments and N", n, n)
                         : trn("Write {} reference and N", "Write {} references and N", n, n);
    if (n > 0)
        return mode == 1 ? trn("Write {} comment", "Write {} comments", n, n)
                         : trn("Write {} reference", "Write {} references", n, n);
    if (w.novelty) return TR("Write N");
    if (w.head) return TR("Write the first comment");
    return TR("Nothing to write");
}

commentary::OuterSource mastersSource(std::shared_ptr<MastersAsking> asking) {
    commentary::OuterSource s;
    s.name = "Lichess Masters";
    s.at   = [asking](const std::string& fen) -> std::optional<commentary::OuterAnswer> {
        lichess::ExplorerQuery q;
        q.source    = lichess::ExplorerSource::Masters;
        q.fen       = fen;
        q.moves     = 50;  // the game's move among them, however rare
        q.top_games = 15;
        q.token     = asking->token;
        if (asking->year > 1) q.until = std::to_string(asking->year - 1);  // the years before the game's
        const auto a = lichess::explorer(q, asking->cancel);
        if (!a.value) {
            std::lock_guard lock(asking->mutex);
            asking->failure = a;
            return std::nullopt;
        }
        commentary::OuterAnswer out;
        const chess::Board board(fen);
        out.games = a.value->white + a.value->draws + a.value->black;
        for (const auto& m : a.value->moves)
            out.moves.emplace_back(standardUci(board, m.uci), m.white + m.draws + m.black);
        for (const auto& g : a.value->top_games) {
            commentary::OuterGame o;
            o.id     = g.id;
            o.white  = g.white;
            o.black  = g.black;
            o.year   = g.year;
            o.month  = g.month.size() >= 7 ? number(g.month.substr(5, 2)) : 0;
            o.rating = meanRating(g.white_rating, g.black_rating);
            o.result = g.winner == 'w' ? '1' : g.winner == 'b' ? '0' : '=';
            o.uci    = standardUci(board, g.uci);
            out.games_listed.push_back(std::move(o));
        }
        return out;
    };
    s.moves = [asking](const commentary::OuterGame& g, const std::string& fen,
                       std::size_t plies) -> std::vector<std::string> {
        const auto a = lichess::mastersGame(g.id, asking->token, asking->cancel);
        if (!a.value) {
            std::lock_guard lock(asking->mutex);
            asking->failure = a;
            return {};
        }
        const auto read = study::readPgnGame(*a.value);
        if (!read.tree) return {};
        const auto& main = read.tree->main;
        auto board       = boardAt(main, read.chess960, 0);
        const auto here  = positionOf(fen);
        for (std::size_t i = 0; i <= main.moves.size(); ++i) {
            if (positionOf(board.getFen()) == here) {
                std::vector<std::string> out;
                for (std::size_t k = i; k < main.moves.size() && out.size() < plies; ++k)
                    out.push_back(chess::uci::moveToUci(main.moves[k].move, read.chess960));
                return out;
            }
            if (i < main.moves.size()) playMove(board, main.moves[i].move);
        }
        return {};
    };
    return s;
}

bool annotateWithEarlier(const EarlierBatch& batch, study::GameId id, study::ImportedGame& game) {
    if (study::lichessVariant(game.variant)) return false;  // a variant's game: the earlier games are chess's (#215)
    auto read = study::readPgnGame(study::importedPgn(game));
    if (!read.tree || read.tree->main.moves.empty()) return false;
    auto& tree = *read.tree;
    auto o     = earlierOptions(batch.settings, tree.main);
    o.confirm  = false;  // many games: the trees alone, no search of every game for each novelty
    if (batch.self) o.itself.emplace_back(*batch.self, id);
    const auto found = commentary::findEarlierGames(tree.main, game.chess960, batch.bases, o);
    if (!found.reached) return false;
    std::vector<std::string> names;
    for (const auto& b : batch.bases) names.push_back(b.name);
    const auto written = commentary::writeEarlierGames(
        tree, game.chess960, found, earlierWords(earlierHead(found, tree.main, game.chess960, batch.sources), names));
    if (!written.any()) return false;
    study::ImportedGame fresh;
    if (!study::readImportedGame(gamePgn(tree, game.chess960), fresh)) return false;
    game = std::move(fresh);
    return true;
}

}  // namespace fcg
