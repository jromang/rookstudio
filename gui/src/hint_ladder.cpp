#include "hint_ladder.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <type_traits>

#include <fmt/include/fmt/format.h>
#include <commentary/endgame.hpp>
#include <commentary/eval.hpp>
#include <commentary/facts.hpp>
#include <commentary/line.hpp>
#include <commentary/position.hpp>

#include "board_text.hpp"
#include "endgames.hpp"
#include "i18n.hpp"
#include "mistakes.hpp"
#include "puzzles.hpp"

namespace fcg {

namespace {

namespace cf = commentary::fact;

// "26…Ne2+": the move numbered, in the interface's piece letters.
std::string numberedMove(const chess::Board& before, chess::Move move) {
    return fmt::format("{}{}{}", before.fullMoveNumber(), before.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(chess::uci::moveToSan(before, move)));
}

std::string squareText(chess::Square square) {
    return std::string(1, static_cast<char>('a' + square.index() % 8)) +
           std::string(1, static_cast<char>('1' + square.index() / 8));
}

// Where a move lands as one says it: castling's king on g or c, not on its rook's square as the library has it.
chess::Square landing(chess::Move move) {
    if (move.typeOf() != chess::Move::CASTLING) return move.to();
    const int rank = move.from().index() / 8;
    return chess::Square((move.to().index() > move.from().index() ? 6 : 2) + rank * 8);
}

// "the knight on d4": the piece standing on the move's square.
std::string pieceOn(const chess::Board& board, chess::Square square) {
    const auto at   = squareText(square);
    const auto type = board.at(square).type();
    if (type == chess::PieceType::PAWN) return trf("the pawn on {}", at);
    if (type == chess::PieceType::KNIGHT) return trf("the knight on {}", at);
    if (type == chess::PieceType::BISHOP) return trf("the bishop on {}", at);
    if (type == chess::PieceType::ROOK) return trf("the rook on {}", at);
    if (type == chess::PieceType::QUEEN) return trf("the queen on {}", at);
    if (type == chess::PieceType::KING) return trf("the king on {}", at);
    return at;
}

bool givesCheck(chess::Board board, chess::Move move) {
    board.makeMove(move);
    return board.inCheck();
}

commentary::Color colourOf(chess::Color c) {
    return c == chess::Color::WHITE ? commentary::Color::White : commentary::Color::Black;
}

std::string uciOf(chess::Move move) { return chess::uci::moveToUci(move, false); }

// The moves of `uci` that play from `start`, as the commentary's: up to the first that does not, `limit` at most.
std::vector<commentary::Move> commentaryLine(const commentary::Position& start, std::span<const std::string> uci,
                                             std::size_t limit = 12) {
    std::vector<commentary::Move> out;
    auto pos = start;
    for (const auto& u : uci) {
        if (out.size() >= limit) break;
        const auto mv = pos.parseUci(u);
        if (!mv) break;
        out.push_back(*mv);
        pos.playUnchecked(*mv);
    }
    return out;
}

// A fact's idea in a few words (English, to be translated), when it is one a hint can say without naming the move,
// with its rank among those a line has: the tactics first (0), then what is won or threatened (1), the endgames'
// technique (2), the plans (3). Null words for the others.
struct FactIdea {
    const char* words = nullptr;
    int rank          = 9;
    bool tactic       = false;  // said "with check" when the move checks
};
FactIdea factIdea(const commentary::Fact& fact) {
    return std::visit(
        [](const auto& f) -> FactIdea {
            using T = std::decay_t<decltype(f)>;
            if constexpr (std::is_same_v<T, cf::Mate>) {
                if (f.pattern == commentary::MatePattern::BackRank) return {N_("A back-rank mate"), 0};
                if (f.pattern == commentary::MatePattern::Smothered) return {N_("A smothered mate"), 0};
                if (f.pattern == commentary::MatePattern::Ladder) return {N_("A ladder mate"), 0};
                return {N_("A mate"), 0};
            }
            if constexpr (std::is_same_v<T, cf::Fork>) return {N_("A fork"), 0, true};
            if constexpr (std::is_same_v<T, cf::Pin>) return {N_("A pin"), 0};
            if constexpr (std::is_same_v<T, cf::Skewer>) return {N_("A skewer"), 0, true};
            if constexpr (std::is_same_v<T, cf::DiscoveredAttack>) return {N_("A discovered attack"), 0, true};
            if constexpr (std::is_same_v<T, cf::DoubleCheck>) return {N_("A double check"), 0};
            if constexpr (std::is_same_v<T, cf::Deflection>) return {N_("A deflection: draw a defender away"), 0, true};
            if constexpr (std::is_same_v<T, cf::Attraction>)
                return {N_("An attraction: lure a piece onto a square"), 0, true};
            if constexpr (std::is_same_v<T, cf::RemovesDefender>) return {N_("Take the defender first"), 0};
            if constexpr (std::is_same_v<T, cf::Overloaded>) return {N_("An overloaded defender"), 0};
            if constexpr (std::is_same_v<T, cf::Clearance>) return {N_("A clearance: free a square or a line"), 0};
            if constexpr (std::is_same_v<T, cf::Intermezzo>) return {N_("An in-between move"), 0};
            if constexpr (std::is_same_v<T, cf::Interference>)
                return {N_("An interference: cut a defender off"), 0, true};
            if constexpr (std::is_same_v<T, cf::XRay>) return {N_("An x-ray attack"), 0, true};
            if constexpr (std::is_same_v<T, cf::Desperado>) return {N_("A piece lost anyway: take what it can"), 0};
            if constexpr (std::is_same_v<T, cf::TearsShield>)
                return {N_("A sacrifice against the king's pawns"), 0, true};
            if constexpr (std::is_same_v<T, cf::GreekGift>) return {N_("The classic bishop sacrifice"), 0};
            if constexpr (std::is_same_v<T, cf::Trapped>) return {N_("A trapped piece"), 0};
            if constexpr (std::is_same_v<T, cf::Sacrifice>) return {N_("A sacrifice"), 0, true};
            if constexpr (std::is_same_v<T, cf::Breakthrough>) return {N_("A pawn breakthrough"), 0};
            if constexpr (std::is_same_v<T, cf::PerpetualCheck>) return {N_("A perpetual check"), 0};
            if constexpr (std::is_same_v<T, cf::Stalemate>) return {N_("A stalemate saves the game"), 0};
            if constexpr (std::is_same_v<T, cf::Hanging>) return {N_("A piece can be taken for nothing"), 1};
            if constexpr (std::is_same_v<T, cf::Promotes>) return {N_("A promotion"), 1};
            if constexpr (std::is_same_v<T, cf::Race>) return {N_("A pawn race"), 1};
            if constexpr (std::is_same_v<T, cf::ThreatensMate>) return {N_("Threaten mate"), 1};
            if constexpr (std::is_same_v<T, cf::WinsMaterial>) return {N_("Win material"), 1};
            if constexpr (std::is_same_v<T, cf::Simplifies>) return {N_("Trade down into a won ending"), 1};
            if constexpr (std::is_same_v<T, cf::ThreatensCapture>) return {N_("A threat"), 1};
            if constexpr (std::is_same_v<T, cf::Opposition>) return {N_("Take the opposition"), 2};
            if constexpr (std::is_same_v<T, cf::Outruns>) return {N_("The pawn runs: the king cannot catch it"), 2};
            if constexpr (std::is_same_v<T, cf::EntersSquare>) return {N_("The king steps into the pawn's square"), 2};
            if constexpr (std::is_same_v<T, cf::CutsOff>) return {N_("Cut the king off"), 2};
            if constexpr (std::is_same_v<T, cf::KeySquare>) return {N_("The king takes a key square"), 2};
            if constexpr (std::is_same_v<T, cf::Lucena>) return {N_("Build a bridge (Lucena)"), 2};
            if constexpr (std::is_same_v<T, cf::Philidor>) return {N_("Philidor's defence"), 2};
            if constexpr (std::is_same_v<T, cf::Zugzwang>) return {N_("Zugzwang: the other side must give way"), 2};
            if constexpr (std::is_same_v<T, cf::Castles>) return {N_("Bring the king to safety: castle"), 3};
            if constexpr (std::is_same_v<T, cf::Develops>) return {N_("Develop a piece"), 3};
            if constexpr (std::is_same_v<T, cf::PawnBreak>) return {N_("A pawn break"), 3};
            if constexpr (std::is_same_v<T, cf::KingAttack>) return {N_("Attack the king"), 3};
            if constexpr (std::is_same_v<T, cf::Outpost>) return {N_("An outpost for the knight"), 3};
            if constexpr (std::is_same_v<T, cf::RookOnOpenFile>) return {N_("A rook on an open file"), 3};
            if constexpr (std::is_same_v<T, cf::RookOnSeventh>) return {N_("A rook on the seventh rank"), 3};
            if constexpr (std::is_same_v<T, cf::DoubledRooks>) return {N_("Double the rooks"), 3};
            if constexpr (std::is_same_v<T, cf::Centralises>) return {N_("Bring a piece to the centre"), 3};
            if constexpr (std::is_same_v<T, cf::GainsSpace>) return {N_("Gain space"), 3};
            if constexpr (std::is_same_v<T, cf::PassedPawn>) return {N_("A passed pawn"), 3};
            if constexpr (std::is_same_v<T, cf::ActiveKing>) return {N_("Bring the king forward"), 3};
            return {};
        },
        fact);
}

// The idea of the facts good for `side`: the first by rank a hint can say, the most salient among those; with check
// when the move gives one and the fact is a tactic. Empty when none.
std::string factsIdea(const std::vector<commentary::Fact>& facts, commentary::Color side, bool check) {
    const commentary::Fact* best = nullptr;
    FactIdea chosen;
    for (const auto& f : facts) {
        const auto idea = factIdea(f);
        if (!idea.words) continue;
        if (const auto who = commentary::beneficiary(f); who && *who != side) continue;
        if (!best || idea.rank < chosen.rank ||
            (idea.rank == chosen.rank && commentary::salience(f) > commentary::salience(*best))) {
            best   = &f;
            chosen = idea;
        }
    }
    if (!best) return {};
    return check && chosen.tactic ? trf("{}, with check.", TR(chosen.words)) : fmt::format("{}.", TR(chosen.words));
}

// The idea of `move` from `board`, and of the line it starts (UCI, the move first), by the commentary's facts.
std::string lineIdea(const chess::Board& board, chess::Move move, std::span<const std::string> line) {
    const auto pos = commentary::Position::fromFen(board.getFen());
    if (!pos) return {};
    const auto side  = colourOf(board.sideToMove());
    const bool check = givesCheck(board, move);
    std::vector<std::string> uci(line.begin(), line.end());
    if (uci.empty() || uci.front() != uciOf(move)) uci.insert(uci.begin(), uciOf(move));
    const auto moves = commentaryLine(*pos, uci);
    if (moves.empty()) return {};
    if (moves.size() > 1)
        if (auto idea = factsIdea(commentary::lineFacts(*pos, moves), side, check); !idea.empty()) return idea;
    auto facts = commentary::moveFacts(*pos, moves.front());
    for (auto& f : commentary::endgameFacts(*pos, moves.front())) facts.push_back(std::move(f));
    return factsIdea(facts, side, check);
}

// What the side to move has more (or less) of after the line (UCI), in pawns, minor pieces, rooks and queens, against
// the start: at the line's last point where no capture follows, within its first 12 moves.
std::array<int, 4> materialAfter(const chess::Board& start, std::span<const std::string> line) {
    const auto side  = start.sideToMove();
    const auto count = [&](const chess::Board& b) {
        std::array<int, 4> out{};
        const chess::PieceType types[] = {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                                          chess::PieceType::ROOK, chess::PieceType::QUEEN};
        const int slot[]               = {0, 1, 1, 2, 3};
        for (int i = 0; i < 5; ++i)
            out[static_cast<std::size_t>(slot[i])] +=
                b.pieces(types[i], side).count() - b.pieces(types[i], ~side).count();
        return out;
    };
    const auto first = count(start);
    std::array<int, 4> settled{};
    auto board = start;
    for (std::size_t i = 0; i < line.size() && i < 12; ++i) {
        chess::Move m = chess::Move::NO_MOVE;
        try {
            m = chess::uci::uciToMove(board, line[i]);
        } catch (const std::exception&) {
        }
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (m == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), m) == legal.end()) break;
        const bool took = board.isCapture(m);
        board.makeMove(m);
        // Settled when the next move takes nothing; at the line's end, when its last move took nothing (a line cut
        // in the middle of an exchange says nothing yet).
        bool open = took;
        if (i + 1 < line.size() && i + 1 < 12) {
            open = false;
            try {
                const auto n = chess::uci::uciToMove(board, line[i + 1]);
                open         = n != chess::Move::NO_MOVE && board.isCapture(n);
            } catch (const std::exception&) {
            }
        }
        if (!open) {
            const auto now = count(board);
            for (std::size_t k = 0; k < 4; ++k) settled[k] = now[k] - first[k];
        }
    }
    return settled;
}

// The opponent's last move took on a square the side to move can take back on, and `best` does not: "Do not take back
// at once".
bool recaptureTrap(const chess::Board& board, std::optional<chess::Move> last, bool last_captured, chess::Move best) {
    if (!last || !last_captured) return false;
    const auto square = last->to();
    if (best.to() == square) return false;
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    return std::any_of(legal.begin(), legal.end(), [&](const chess::Move& m) { return m.to() == square; });
}

bool hasTheme(std::span<const std::string> themes, std::string_view key) {
    return std::find(themes.begin(), themes.end(), key) != themes.end();
}

// "There is a mate in 2."
std::string mateIn(int moves) {
    const auto n = static_cast<uint64_t>(std::max(1, moves));
    return trn("There is a mate in {} move.", "There is a mate in {} moves.", n, n);
}

void setMove(HintLadder& ladder, const chess::Board& board, chess::Move move, bool piece = true) {
    ladder.move      = move;
    ladder.move_text = numberedMove(board, move);
    if (!piece) return;
    // Castling: the king is the piece to play (the move's square is the king's in the library).
    ladder.piece      = move.from();
    ladder.piece_text = pieceOn(board, move.from());
}

int cpOf(const fastchess::Score& score) {
    if (score.isMate()) return score.value > 0 ? commentary::CP_CAP : -commentary::CP_CAP;
    return static_cast<int>(std::clamp<int64_t>(score.value, -commentary::CP_CAP, commentary::CP_CAP));
}

// Where a side stands with its best move, as the moment says it: "One move keeps the advantage."
std::string standingMoment(int best_cp) {
    if (best_cp >= 150) return TR("One move keeps a winning position.");
    if (best_cp >= 50) return TR("One move keeps the advantage.");
    if (best_cp >= -50) return TR("One move holds the balance.");
    return TR("One move limits the damage.");
}

// "Only one move keeps the advantage."
std::string onlyMoment(int best_cp) {
    if (best_cp >= 150) return TR("Only one move keeps the win.");
    if (best_cp >= 50) return TR("Only one move keeps the advantage.");
    if (best_cp >= -100) return TR("Only one move holds the balance.");
    return TR("Only one move holds on.");
}

const char* stepName(int step) {
    switch (step) {
        case HINT_MOMENT:
            return N_("the moment");
        case HINT_IDEA:
            return N_("the idea");
        case HINT_PIECE:
            return N_("the piece");
        default:
            return N_("the move");
    }
}

// The theme keys a hint names as the idea, the motifs first, each with its words; then the mates' patterns.
struct ThemeIdea {
    std::string_view key;
    const char* words;
};
constexpr ThemeIdea MOTIFS[] = {
    {"fork", N_("A fork")},
    {"pin", N_("A pin")},
    {"skewer", N_("A skewer")},
    {"discoveredAttack", N_("A discovered attack")},
    {"doubleCheck", N_("A double check")},
    {"deflection", N_("A deflection: draw a defender away")},
    {"attraction", N_("An attraction: lure a piece onto a square")},
    {"clearance", N_("A clearance: free a square or a line")},
    {"interference", N_("An interference: cut a defender off")},
    {"intermezzo", N_("An in-between move")},
    {"xRayAttack", N_("An x-ray attack")},
    {"capturingDefender", N_("Take the defender first")},
    {"hangingPiece", N_("A piece can be taken for nothing")},
    {"trappedPiece", N_("A trapped piece")},
    {"sacrifice", N_("A sacrifice")},
    {"quietMove", N_("A quiet move: neither a check nor a capture")},
    {"zugzwang", N_("Zugzwang: the other side must give way")},
    {"underPromotion", N_("A promotion, but not to a queen")},
    {"promotion", N_("A promotion")},
    {"advancedPawn", N_("An advanced pawn")},
    {"enPassant", N_("An en passant capture")},
    {"attackingF2F7", N_("An attack on f2 or f7")},
    {"exposedKing", N_("An exposed king")},
    {"kingsideAttack", N_("An attack on the king's wing")},
    {"queensideAttack", N_("An attack on the queen's wing")},
    {"castling", N_("Castling")},
    {"defensiveMove", N_("A defensive move")},
};
constexpr ThemeIdea MATES[] = {
    {"backRankMate", N_("A back-rank mate")},  {"smotheredMate", N_("A smothered mate")},
    {"anastasiaMate", N_("Anastasia's mate")}, {"arabianMate", N_("The Arabian mate")},
    {"bodenMate", N_("Boden's mate")},         {"doubleBishopMate", N_("A mate by the two bishops")},
    {"dovetailMate", N_("A dovetail mate")},   {"hookMate", N_("A hook mate")},
    {"killBoxMate", N_("A box mate")},         {"vukovicMate", N_("Vuković's mate")},
};

}  // namespace

// ---------------------------------------------------------------------------
// The ladder

bool HintLadder::has(int step) const {
    switch (step) {
        case HINT_MOMENT:
            return !moment.empty();
        case HINT_IDEA:
            return !idea.empty();
        case HINT_PIECE:
            return piece.has_value();
        case HINT_MOVE:
            return move.has_value();
        default:
            return false;
    }
}

int HintLadder::next(int step) const {
    for (int s = std::max(0, step) + 1; s <= HINT_MOVE; ++s)
        if (has(s)) return s;
    return 0;
}

bool HintLadder::climb() {
    const int s = next();
    if (s == 0) return false;
    shown = s;
    ++climbed;
    return true;
}

void HintLadder::climbTo(int step) {
    while (shown < step && climb()) {
    }
}

std::string HintLadder::buttonLabel() const {
    if (shown == 0) return TR("A hint · Alt+H");
    const int s = next();
    if (s == 0) return moveShown() ? TR("The move is shown") : TR("No more hints");
    return trf("Again · Alt+H ({})", TR(stepName(s)));
}

std::string HintLadder::title(int step) const {
    switch (step) {
        case HINT_MOMENT:
            return TR("1 · The moment");
        case HINT_IDEA:
            return TR("2 · The idea");
        case HINT_PIECE:
            return TR("3 · The piece");
        case HINT_MOVE:
            return TR("4 · The move");
        default:
            return {};
    }
}

std::string HintLadder::line(int step) const {
    if (!has(step)) return {};
    if (step > shown) return title(step);
    switch (step) {
        case HINT_MOMENT:
            return trf("1 · The moment: “{}”", moment);
        case HINT_IDEA:
            return trf("2 · The idea: “{}”", idea);
        case HINT_PIECE:
            return trf("3 · The piece: {}, ringed.", piece_text);
        case HINT_MOVE:
            return trf("4 · The move: {}, from {} to {}.", move_text, squareText(move->from()),
                       squareText(landing(*move)));
        default:
            return {};
    }
}

// ---------------------------------------------------------------------------
// The ladders

std::string lineIdeaText(const chess::Board& board, chess::Move move, std::span<const std::string> line) {
    return lineIdea(board, move, line);
}

std::string themesIdea(std::span<const std::string> themes, bool check) {
    std::string out;
    for (const auto& m : MOTIFS) {
        if (!hasTheme(themes, m.key)) continue;
        out = check && m.key != "doubleCheck" ? trf("{}, with check.", TR(m.words)) : fmt::format("{}.", TR(m.words));
        break;
    }
    for (const auto& m : MATES) {
        if (!hasTheme(themes, m.key)) continue;
        out += (out.empty() ? "" : " ") + fmt::format("{}.", TR(m.words));
        break;
    }
    return out;
}

HintLadder puzzleLadder(const PuzzlePlay& play, std::size_t step, std::span<const std::string> themes) {
    HintLadder out;
    // The board at the question, the opponent's last move and whether it took.
    auto board = play.before;
    std::optional<chess::Move> last;
    bool captured = false;
    if (!play.exercise()) {
        captured = board.isCapture(play.opponent);
        board.makeMove(play.opponent);
        last = play.opponent;
    }
    for (std::size_t i = 0; i < step && i < play.solution.size(); ++i) {
        captured = board.isCapture(play.solution[i]);
        last     = play.solution[i];
        board.makeMove(play.solution[i]);
    }
    const bool solution = step < play.solution.size();
    const auto move     = solution ? play.solution[step] : chess::Move{};
    std::vector<std::string> rest;
    for (std::size_t i = step; i < play.solution.size(); ++i) {
        rest.push_back(uciOf(play.solution[i]));
    }

    // The moment.
    const int left = static_cast<int>((play.solution.size() - std::min(step, play.solution.size()) + 1) / 2);
    const bool mate =
        std::any_of(themes.begin(), themes.end(), [](const std::string& t) { return t.rfind("mate", 0) == 0; });
    const bool holding = hasTheme(themes, "equality") || hasTheme(themes, "defensiveMove");
    if (mate && solution) {
        out.moment = mateIn(left);
    } else if (solution && recaptureTrap(board, last, captured, move)) {
        out.moment = holding ? TR("Do not take back at once: one move does better.")
                             : TR("Do not take back at once: one move wins more.");
    } else if (!themes.empty() && step == 0 && !play.exercise()) {
        out.moment = hasTheme(themes, "crushing")    ? TR("Your opponent just went wrong: one move wins decisively.")
                     : hasTheme(themes, "advantage") ? TR("Your opponent just went wrong: one move wins an advantage.")
                     : hasTheme(themes, "equality")  ? TR("Only one move holds the balance.")
                     : hasTheme(themes, "defensiveMove")
                         ? TR("Only one move holds: defend first.")
                         : TR("Your opponent just went wrong: one move takes advantage.");
    } else if (!themes.empty() && step > 0) {
        out.moment = holding ? TR("One move still holds.") : TR("The combination goes on: one move keeps it going.");
    } else if (solution) {
        // An exercise without themes: what its solution ends in.
        if (const auto pos = commentary::Position::fromFen(board.getFen())) {
            const auto moves = commentaryLine(*pos, rest, 24);
            const auto side  = colourOf(board.sideToMove());
            for (const auto& f : commentary::lineFacts(*pos, moves)) {
                if (const auto* m = std::get_if<cf::Mate>(&f); m && m->side == side) {
                    out.moment = mateIn(static_cast<int>(m->moves));
                    break;
                }
                if (const auto* w = std::get_if<cf::WinsMaterial>(&f); w && w->side == side && w->pawns >= 2)
                    out.moment = TR("One move wins material.");
            }
        }
    }
    if (!solution) return out;
    // The idea: the themes, else the facts of the solution.
    out.idea = themesIdea(themes, givesCheck(board, move));
    if (out.idea.empty()) out.idea = lineIdea(board, move, rest);
    setMove(out, board, move);
    return out;
}

HintLadder mistakeLadder(const MistakeExercise& e) {
    HintLadder out;
    const auto board = e.board();
    chess::Move best = chess::Move::NO_MOVE;
    try {
        best = chess::uci::uciToMove(board, e.best);
    } catch (const std::exception&) {
    }
    // The moment: the best move's score, and what the game's move cost.
    if (e.score) {
        if (e.score->isMate() && e.score->value > 0) {
            out.moment = mateIn(static_cast<int>(e.score->value));
        } else {
            const int best_cp = cpOf(*e.score);
            out.moment        = standingMoment(best_cp);
            if (e.after) {
                const int lost = best_cp + cpOf(*e.after);  // the score after it is the opponent's
                if (lost >= 50)
                    out.moment = trf("In the game your move cost {:.1f} pawns.", lost / 100.0) + " " + out.moment;
            }
        }
    }
    if (best == chess::Move::NO_MOVE) return out;
    // The idea: the facts of the review's best line, else the mistake's kind.
    std::vector<std::string> line;
    std::istringstream words(e.line);
    for (std::string w; words >> w;) line.push_back(w);
    out.idea = lineIdea(board, best, line);
    if (out.idea.empty() && !e.kind.empty()) {
        if (const auto theme = mistakeKindTheme(e.kind); !theme.empty()) {
            const std::string key(theme);
            out.idea = themesIdea(std::span<const std::string>(&key, 1), givesCheck(board, best));
        }
        if (out.idea.empty())
            if (const char* kind = mistakeKindName(e.kind); kind && *kind)
                out.idea = trf("What to work on here: {}.", TR(kind));
    }
    setMove(out, board, best);
    return out;
}

HintLadder repertoireLadder(const chess::Board& board, std::span<const std::string> sans, const std::string& comment,
                            bool important) {
    HintLadder out;
    if (sans.empty()) return out;
    const auto n = static_cast<uint64_t>(sans.size());
    out.moment   = n > 1 ? trf("Your repertoire has {} moves here: any of them is right.", n)
                         : std::string(TR("Your repertoire has one move here."));
    if (important) out.moment += " " + std::string(TR("It is marked important."));
    chess::Move move = chess::Move::NO_MOVE;
    try {
        move = chess::uci::parseSan(board, sans.front());
    } catch (const std::exception&) {
    }
    if (move == chess::Move::NO_MOVE) return out;
    out.idea = lineIdea(board, move, {});
    if (out.idea.empty() && !comment.empty()) {
        // The user's own note, unless it gives the move away.
        auto san = sans.front();
        while (!san.empty() && (san.back() == '+' || san.back() == '#' || san.back() == '!' || san.back() == '?'))
            san.pop_back();
        if (comment.find(san) == std::string::npos) out.idea = trf("Your note: {}", comment);
    }
    setMove(out, board, move);
    return out;
}

HintLadder endgameLadder(const chess::Board& board, const lichess::Tablebase& answer, const std::string& idea_en,
                         bool mate_goal) {
    HintLadder out;
    const auto verdict = outcomeResult(answer.outcome);
    if (verdict) {
        uint64_t keep = 0;
        for (const auto& m : answer.moves)
            if (moveResult(m) == verdict) ++keep;
        const auto mate = answer.dtm ? answer.dtm : mate_goal ? answer.dtz : std::nullopt;
        if (*verdict > 0) {
            out.moment = keep == 1 ? std::string(TR("A win, and only one move keeps it."))
                                   : trn("A win: {} move keeps it.", "A win: {} moves keep it.", keep, keep);
            if (mate && *mate != 0) {
                const auto n = static_cast<uint64_t>((std::abs(*mate) + 1) / 2);
                out.moment += " " + trn("Mate in {} move at best.", "Mate in {} moves at best.", n, n);
            }
        } else if (*verdict == 0) {
            out.moment = keep == 1 ? std::string(TR("A draw, and only one move holds it."))
                                   : trn("A draw: {} move holds it.", "A draw: {} moves hold it.", keep, keep);
        } else {
            out.moment = TR("The tables say it is lost: make it last.");
        }
    }
    if (answer.moves.empty()) return out;
    chess::Move move = chess::Move::NO_MOVE;
    try {
        move = chess::uci::uciToMove(board, answer.moves.front().uci);
    } catch (const std::exception&) {
    }
    if (!idea_en.empty())
        out.idea = TR(idea_en.c_str());
    else if (move != chess::Move::NO_MOVE)
        out.idea = lineIdea(board, move, {});
    if (move != chess::Move::NO_MOVE) setMove(out, board, move, false);
    return out;
}

HintLadder analysedLadder(const chess::Board& board, std::optional<chess::Move> last, bool last_took,
                          std::span<const AnalysisLine> lines, std::optional<int> before_cp) {
    HintLadder out;
    if (lines.empty() || lines.front().pv.empty() || !lines.front().score) return out;
    chess::Move best = chess::Move::NO_MOVE;
    try {
        best = chess::uci::uciToMove(board, lines.front().pv.front());
    } catch (const std::exception&) {
    }
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    if (best == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), best) == legal.end()) return out;
    const auto& score = *lines.front().score;
    const int best_cp = cpOf(score);
    std::optional<int> second;
    if (lines.size() > 1 && lines[1].score && !lines[1].pv.empty()) second = cpOf(*lines[1].score);
    const bool trap = recaptureTrap(board, last, last_took, best) && (!second || best_cp - *second >= 100);
    if (score.isMate() && score.value > 0) {
        out.moment = mateIn(static_cast<int>(score.value));
    } else if (before_cp && best_cp - *before_cp >= 150) {
        out.moment = trap ? std::string(TR("Your opponent just went wrong. Do not take back at once: one move wins "
                                           "more."))
                          : std::string(TR("Your opponent just went wrong: one move takes advantage."));
    } else if (trap) {
        out.moment = TR("Do not take back at once: one move wins more.");
    } else if (second && best_cp - *second >= 150) {
        out.moment = onlyMoment(best_cp);
    } else if (second && best_cp - *second < 30) {
        out.moment = TR("Several moves are about as good: no tactic to find here.");
    } else {
        out.moment = standingMoment(best_cp);
    }
    out.idea = lineIdea(board, best, lines.front().pv);
    setMove(out, board, best);
    return out;
}

HintLadder moveLadder(const chess::Board& board, chess::Move move) {
    HintLadder out;
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    if (std::find(legal.begin(), legal.end(), move) == legal.end()) return out;
    out.idea = lineIdea(board, move, {});
    setMove(out, board, move);
    return out;
}

// ---------------------------------------------------------------------------
// What the steps cost

PuzzleHintCost puzzleHintCost(int shown) {
    if (shown >= HINT_PIECE) return PuzzleHintCost::Missed;
    if (shown >= HINT_MOMENT) return PuzzleHintCost::Hard;
    return PuzzleHintCost::None;
}

study::fsrs::Rating puzzleReviewGrade(bool solved, int shown) {
    if (!solved) return study::fsrs::Rating::Again;
    switch (puzzleHintCost(shown)) {
        case PuzzleHintCost::None:
            return study::fsrs::Rating::Good;
        case PuzzleHintCost::Hard:
            return study::fsrs::Rating::Hard;
        case PuzzleHintCost::Missed:
            break;
    }
    return study::fsrs::Rating::Again;
}

study::fsrs::Rating hintedGrade(bool right, int shown, double seconds) {
    if (!right || shown >= HINT_MOVE) return study::fsrs::Rating::Again;
    return study::gradeOf(true, shown > 0, seconds);
}

int hintedPoints(int points, int steps) { return std::max(0, points - std::max(0, steps)); }

std::string hintCostText(HintKind kind, int shown) {
    switch (kind) {
        case HintKind::Puzzle:
            if (shown >= HINT_PIECE) return TR("After the piece or the move, the puzzle counts as missed.");
            if (shown >= HINT_MOMENT)
                return TR(
                    "Solved now, it counts as hard and your rating does not rise; the piece or the move would "
                    "make it missed.");
            return TR(
                "The moment and the idea: solved, but hard, and your rating does not rise. The piece and the "
                "move: missed.");
        case HintKind::Woodpecker:
            if (shown >= HINT_PIECE)
                return TR("After the piece or the move, the puzzle counts as missed in this cycle.");
            return TR("The moment and the idea leave it right in the cycle; the piece and the move make it missed.");
        case HintKind::Mistake:
        case HintKind::Repertoire:
            if (shown >= HINT_MOVE) return TR("After the move, the answer comes back to review soon.");
            if (shown >= HINT_MOMENT) return TR("The answer counts as hard now; the move would bring it back soon.");
            return TR("The moment, the idea and the piece make the answer hard; the move brings it back soon.");
        case HintKind::Endgame:
            if (shown >= HINT_MOVE) return TR("After the move, this endgame no longer counts as done without help.");
            return TR("The moment and the idea are free; the move means it is no longer done without help.");
        case HintKind::EngineGame:
            return trf("{} hints a game: a position where you open the ladder counts as one, written in the game.",
                       GAME_HINTS);
    }
    return {};
}

// ---------------------------------------------------------------------------
// The warning before a losing move

int warningCp(const fastchess::Score& score) { return cpOf(score); }

std::optional<ExpectedResult> expectedResult(int cp) {
    const double e = commentary::expected(cp);
    if (e > 90.0) return ExpectedResult::Win;
    if (e < 10.0) return ExpectedResult::Loss;
    if (e >= 30.0 && e <= 70.0) return ExpectedResult::Draw;
    return std::nullopt;
}

bool warnsBeforeMove(int best_cp, int played_cp) {
    const auto best = expectedResult(best_cp), played = expectedResult(played_cp);
    if (played == ExpectedResult::Win) return false;  // it keeps a win: no warning, whatever it gives up
    if (best_cp - played_cp >= WARN_LOSS_CP) return true;
    // The result it changes: a win into a draw or a loss, a draw into a loss.
    if (best == ExpectedResult::Win && (played == ExpectedResult::Draw || played == ExpectedResult::Loss)) return true;
    return best == ExpectedResult::Draw && played == ExpectedResult::Loss;
}

std::string warningText(const chess::Board& before, chess::Move move, std::span<const std::string> refutation,
                        int best_cp, int played_cp) {
    const auto played = numberedMove(before, move);
    // The engine's answer: its reply alone when it takes the piece just moved, else up to three moves.
    auto board = before;
    board.makeMove(move);
    std::string answer;
    std::vector<std::string> line{uciOf(move)};
    for (std::size_t i = 0; i < refutation.size() && i < 3; ++i) {
        chess::Move m = chess::Move::NO_MOVE;
        try {
            m = chess::uci::uciToMove(board, refutation[i]);
        } catch (const std::exception&) {
        }
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (m == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), m) == legal.end()) break;
        const bool took = board.isCapture(m);
        answer += (answer.empty() ? "" : " ") + (answer.empty() || board.sideToMove() == chess::Color::WHITE
                                                     ? numberedMove(board, m)
                                                     : localSan(chess::uci::moveToSan(board, m)));
        line.push_back(refutation[i]);
        board.makeMove(m);
        if (i == 0 && took && m.to() == move.to()) break;
    }
    // What it loses: a mate allowed, the material the line wins for the other side, else the result spoiled.
    std::string what;
    if (played_cp <= -commentary::CP_CAP) {
        what = TR("allows a mate");
    } else {
        std::vector<std::string> all{uciOf(move)};
        all.insert(all.end(), refutation.begin(), refutation.end());
        const auto net = materialAfter(before, all);
        // Pawns, minor pieces, rooks, queens: what the mover has more of (or less) once the captures settle.
        const int value = net[0] + 3 * net[1] + 5 * net[2] + 9 * net[3];
        if (value <= -1) {
            if (net[3] < 0 && value <= -5)
                what = TR("loses the queen");
            else if (net[2] < 0 && net[1] > 0 && value >= -3)
                what = TR("loses the exchange");
            else if (net[2] < 0)
                what = TR("loses a rook");
            else if (net[1] <= -2)
                what = TR("loses two pieces");
            else if (net[1] < 0)
                what = TR("loses a piece");
            else if (net[0] < 0)
                what = trn("loses {} pawn", "loses {} pawns", static_cast<uint64_t>(-net[0]), -net[0]);
        }
    }
    if (what.empty()) {
        const auto b = expectedResult(best_cp), p = expectedResult(played_cp);
        if (b == ExpectedResult::Win && p != ExpectedResult::Win)
            what = TR("lets the win go");
        else if (p == ExpectedResult::Loss && b != ExpectedResult::Loss && best_cp - played_cp < WARN_LOSS_CP)
            what = TR("turns the draw into a loss");
        else
            what = trf("loses {:.1f} pawns", (best_cp - played_cp) / 100.0);
    }
    return answer.empty() ? trf("{} {}.", played, what) : trf("{} {}: {}.", played, what, answer);
}

std::string refutationText(const chess::Board& before, chess::Move guess, std::span<const std::string> refutation,
                           int game_cp, int guess_cp, const std::string& eval) {
    auto board = before;
    board.makeMove(guess);
    std::string line;
    for (std::size_t i = 0; i < refutation.size() && i < 4; ++i) {
        chess::Move m = chess::Move::NO_MOVE;
        try {
            m = chess::uci::uciToMove(board, refutation[i]);
        } catch (const std::exception&) {
        }
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (m == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), m) == legal.end()) break;
        line += (line.empty() ? "" : " ") + (line.empty() || board.sideToMove() == chess::Color::WHITE
                                                 ? numberedMove(board, m)
                                                 : localSan(chess::uci::moveToSan(board, m)));
        board.makeMove(m);
    }
    if (line.empty()) return {};
    // What it loses, when the line says it: a mate allowed, or material that makes most of what the guess loses.
    std::string what;
    if (guess_cp <= -commentary::CP_CAP && game_cp > -commentary::CP_CAP) {
        what = TR("allows a mate");
    } else {
        std::vector<std::string> all{uciOf(guess)};
        all.insert(all.end(), refutation.begin(), refutation.end());
        const auto net  = materialAfter(before, all);
        const int value = net[0] + 3 * net[1] + 5 * net[2] + 9 * net[3];
        if (value <= -1 && -value * 100 * 2 >= game_cp - guess_cp) {
            if (net[3] < 0 && value <= -5)
                what = TR("loses the queen");
            else if (net[2] < 0 && net[1] > 0 && value >= -3)
                what = TR("loses the exchange");
            else if (net[2] < 0)
                what = TR("loses a rook");
            else if (net[1] <= -2)
                what = TR("loses two pieces");
            else if (net[1] < 0)
                what = TR("loses a piece");
            else if (net[0] < 0)
                what = trn("loses {} pawn", "loses {} pawns", static_cast<uint64_t>(-net[0]), -net[0]);
        }
    }
    if (what.empty()) return fmt::format("{} ({})", line, eval);
    return trf("{} {}: {} ({})", numberedMove(before, guess), what, line, eval);
}

}  // namespace fcg
