#include "engine_lines.hpp"

#include <algorithm>

#include <fmt/include/fmt/format.h>
#include <fmt/include/fmt/ranges.h>
#include <commentary/position.hpp>
#include <commentary/threat.hpp>

#include "board_page.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "live.hpp"
#include "practical.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

std::string uciOf(const chess::Board& board, chess::Move move) { return chess::uci::moveToUci(move, board.chess960()); }

// A move of `board` as the interface numbers it: "8.h4", "8…Bxg5".
std::string numberedMove(const chess::Board& board, chess::Move move) {
    return fmt::format("{}{}{}", board.fullMoveNumber(), board.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(chess::uci::moveToSan(board, move)));
}

// The legal move `uci` of `board`, if it is one.
std::optional<chess::Move> legalMove(const chess::Board& board, const std::string& uci) {
    const auto move = chess::uci::uciToMove(board, uci);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end()) return std::nullopt;
    return move;
}

// Centipawns as pawns: "1.07".
std::string pawns(int cp) { return fmt::format("{:.2f}", cp / 100.0); }

// "puts the knight en prise (8…Bxg5)", by the piece.
std::string enPrise(chess::PieceType type, const std::string& reply) {
    if (type == chess::PieceType::PAWN) return trf("puts the pawn en prise ({})", reply);
    if (type == chess::PieceType::KNIGHT) return trf("puts the knight en prise ({})", reply);
    if (type == chess::PieceType::BISHOP) return trf("puts the bishop en prise ({})", reply);
    if (type == chess::PieceType::ROOK) return trf("puts the rook en prise ({})", reply);
    return trf("puts the queen en prise ({})", reply);
}

// What the side that moved threatens after it, as its move would be: none when it threatened it already.
std::optional<std::pair<bool, std::string>> newThreat(const chess::Board& before, chess::Move move) {
    const auto pos = commentary::Position::fromFen(before.getFen());
    if (!pos) return std::nullopt;
    const auto side  = before.sideToMove() == chess::Color::WHITE ? commentary::Color::White : commentary::Color::Black;
    const auto first = [](const std::vector<commentary::Fact>& facts) -> std::optional<std::pair<bool, std::string>> {
        for (const auto& f : facts) {
            if (const auto* m = std::get_if<commentary::fact::ThreatensMate>(&f)) return std::pair{true, uci(m->mv)};
            if (const auto* c = std::get_if<commentary::fact::ThreatensCapture>(&f))
                return std::pair{false, uci(c->mv)};
        }
        return std::nullopt;
    };
    const auto already = first(commentary::threats(*pos, side));
    auto after         = *pos;
    const auto played  = after.parseUci(uciOf(before, move));
    if (!played) return std::nullopt;
    after.playUnchecked(*played);
    if (after.isCheck()) return std::nullopt;  // a check's threat is its own
    auto now = first(commentary::threats(after, side));
    if (!now || (already && already->second == now->second)) return std::nullopt;
    return now;
}

}  // namespace

chess::Board positionBoard(const AnalysisPosition& position) {
    chess::Board board;
    board.set960(position.chess960);
    board.setFen(position.fen.empty() ? std::string(chess::constants::STARTPOS) : position.fen);
    for (const auto& u : position.moves) {
        const auto m = legalMove(board, u);
        if (!m) break;
        board.makeMove<true>(*m);
    }
    return board;
}

std::vector<std::string> searchMovesWithout(const chess::Board& board, const std::vector<std::string>& excluded) {
    if (excluded.empty()) return {};
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::vector<std::string> out;
    for (const auto& m : legal) {
        auto u = uciOf(board, m);
        if (std::find(excluded.begin(), excluded.end(), u) == excluded.end()) out.push_back(std::move(u));
    }
    return out;
}

std::string moveDoes(const chess::Board& board, const AnalysisLine& line, int loss_cp) {
    if (line.pv.empty()) return {};
    const auto move = legalMove(board, line.pv.front());
    if (!move) return {};
    std::vector<std::string> words;
    const auto san = chess::uci::moveToSan(board, *move);
    if (move->typeOf() == chess::Move::CASTLING) words.emplace_back(TR("castles"));
    if (board.isCapture(*move)) words.emplace_back(TR("capture"));
    if (move->typeOf() == chess::Move::PROMOTION) words.emplace_back(TR("promotes"));
    if (san.find('#') != std::string::npos)
        words.emplace_back(TR("mate"));
    else if (san.find('+') != std::string::npos)
        words.emplace_back(TR("check"));

    auto after = board;
    after.makeMove<true>(*move);
    // A move that gives much back: what the engine answers.
    if (loss_cp >= 150 && line.pv.size() >= 2) {
        if (const auto reply = legalMove(after, line.pv[1])) {
            const auto moved = board.at(move->from()).type();
            // A piece put where it is taken; a capture taken back is an exchange, its refutation said in full.
            if (reply->to() == move->to() && after.isCapture(*reply) && !board.isCapture(*move) &&
                moved != chess::PieceType::KING) {
                words.push_back(enPrise(move->typeOf() == chess::Move::PROMOTION ? move->promotionType() : moved,
                                        numberedMove(after, *reply)));
            } else {
                auto refutation = localLine(pvToSan(after, {line.pv.begin() + 1, line.pv.end()}, 3));
                if (const auto dots = refutation.find("..."); dots != std::string::npos)
                    refutation.replace(dots, 3, "…");
                words.push_back(trf("refuted by {}", refutation));
            }
            return fmt::format("{}", fmt::join(words, ", "));
        }
    }
    if (const auto threat = newThreat(board, *move)) {
        // As it would be played were it its turn again.
        auto again = after;
        again.makeNullMove();
        if (const auto m = legalMove(again, threat->second)) {
            const auto shown = numberedMove(again, *m);
            // The move number is the next one of the side that moved.
            words.push_back(threat->first ? trf("threatens mate ({})", shown) : trf("threatens {}", shown));
        }
    }
    return fmt::format("{}", fmt::join(words, ", "));
}

std::string linesText(const std::string& engine, const chess::Board& board, const std::vector<AnalysisLine>& lines,
                      const std::vector<std::string>& excluded, bool english) {
    const auto local = [&](const std::string& s) { return english ? s : localLine(s); };
    std::string out  = engine;
    if (!lines.empty())
        out += " · " + (english ? fmt::format("depth {}/{}", lines.front().depth, lines.front().seldepth)
                                : trf("depth {}/{}", lines.front().depth, lines.front().seldepth));
    out += " · " + board.getFen() + "\n";
    if (!excluded.empty()) {
        std::string moves;
        for (const auto& u : excluded)
            if (const auto m = legalMove(board, u))
                moves += (moves.empty() ? "" : ", ") +
                         local(fmt::format("{}{}{}", board.fullMoveNumber(),
                                           board.sideToMove() == chess::Color::WHITE ? "." : "...",
                                           chess::uci::moveToSan(board, *m)));
        out += (english ? "without " + moves : trf("without {}", moves)) + "\n";
    }
    for (const auto& l : lines) {
        if (!l.score || l.pv.empty()) continue;
        const auto score = ui::formatScore(whiteScore(*l.score, board.sideToMove()));
        out += score + "  " + local(pvToSan(board, l.pv, 12)) + "\n";
    }
    return out;
}

std::optional<commentary::Difficulty> linesDifficulty(const chess::Board& board, const std::vector<AnalysisLine>& lines,
                                                      const std::vector<std::pair<int, fastchess::Score>>& depths,
                                                      bool every) {
    commentary::DifficultyInput in;
    for (const auto& l : lines) {
        if (!l.score || l.pv.empty()) continue;
        in.scores.push_back(scoreCp(*l.score));
    }
    if (in.scores.empty()) return std::nullopt;
    for (const auto& [depth, score] : depths) in.depths.emplace_back(depth, scoreCp(score));
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    in.legal = static_cast<int>(legal.size());
    in.every = every || static_cast<int>(in.scores.size()) >= in.legal;
    return commentary::difficulty(in);
}

const char* sharpnessWord(commentary::Sharpness level) {
    switch (level) {
        case commentary::Sharpness::Calm:
            return TR("calm");
        case commentary::Sharpness::Technical:
            return TR("technical");
        case commentary::Sharpness::Sharp:
            return TR("sharp");
        case commentary::Sharpness::VerySharp:
            return TR("very sharp");
    }
    return "";
}

const char* sharpnessLabel(commentary::Sharpness level) {
    switch (level) {
        case commentary::Sharpness::Calm:
            return TR("Calm");
        case commentary::Sharpness::Technical:
            return TR("Technical");
        case commentary::Sharpness::Sharp:
            return TR("Sharp");
        case commentary::Sharpness::VerySharp:
            return TR("Very sharp");
    }
    return "";
}

std::string difficultySaid(const chess::Board& board, const std::vector<AnalysisLine>& lines,
                           const commentary::Difficulty& d, bool every) {
    const bool white = board.sideToMove() == chess::Color::WHITE;
    std::string out  = white ? TR("For White, to move:") : TR("For Black, to move:");
    std::vector<const AnalysisLine*> scored;
    for (const auto& l : lines)
        if (l.score && !l.pv.empty()) scored.push_back(&l);
    const auto moveOf = [&](int i) -> std::string {
        if (i < 0 || i >= static_cast<int>(scored.size())) return {};
        const auto m = legalMove(board, scored[static_cast<std::size_t>(i)]->pv.front());
        return m ? numberedMove(board, *m) : std::string();
    };
    if (d.forced) {
        out += " " + std::string(TR("a single legal move."));
    } else if (d.counted >= 2 || every) {
        if (every)
            out += " " + trn("{} move of {} holds", "{} moves of {} hold", d.holding, d.holding, d.counted);
        else if (d.more)
            out +=
                " " + trn("each of the {} move shown holds", "each of the {} moves shown holds", d.counted, d.counted);
        else
            out += " " + trn("{} move holds of the {} shown", "{} moves hold of the {} shown", d.holding, d.holding,
                             d.counted);
        if (d.holding == 1) out += ", " + moveOf(0);
        if (d.next >= 0) out += "; " + trf("the next one gives back {} ({})", pawns(d.next_loss), moveOf(d.next));
        out += ".";
    } else {
        out += " " + std::string(TR("one line shown: more lines (its menu) tell how many moves hold."));
    }
    if (d.swing_to > d.swing_from)
        out += " " + (d.swing >= commentary::SWING_SHARP ? trf("The evaluation swings ({} between depths {} and {}).",
                                                               pawns(d.swing), d.swing_from, d.swing_to)
                                                         : trf("The evaluation steady ({} between depths {} and {}).",
                                                               pawns(d.swing), d.swing_from, d.swing_to));
    return out;
}

}  // namespace fcg
