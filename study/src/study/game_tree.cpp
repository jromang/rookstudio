#include "game_tree.hpp"

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "comment_langs.hpp"
#include "nags.hpp"

namespace fcg {

bool chessStart(std::string_view fen) noexcept {
    const auto board = fen.substr(0, fen.find(' '));
    int ranks = 0, white_kings = 0, black_kings = 0;
    for (const char c : board) {
        if (c == '[' || c == ']' || c == '~') return false;
        ranks += c == '/';
        white_kings += c == 'K';
        black_kings += c == 'k';
    }
    return ranks == 7 && white_kings == 1 && black_kings == 1;
}

namespace {

// A move chess.hpp makes: not a variant's drop nor a pawn promoted to a king.
bool chessMove(chess::Move move) noexcept { return !study::isDrop(move) && !study::isKingPromotion(move); }

}  // namespace

chess::Board boardAt(const ReplayGame& game, bool chess960, int ply) {
    chess::Board board;
    board.set960(chess960);
    if (!game.start_fen.empty() && !chessStart(game.start_fen)) return board;  // a variant's (#215)
    board.setFen(game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen);
    const int n = std::clamp(ply, 0, static_cast<int>(game.moves.size()));
    for (int i = 0; i < n; ++i) {
        const auto move = game.moves[static_cast<std::size_t>(i)].move;
        if (!chessMove(move)) break;  // a variant's move (#215): the position before it
        playMove(board, move);
    }
    return board;
}

bool isNullMove(chess::Move move) noexcept { return move == chess::Move::NULL_MOVE; }

void playMove(chess::Board& board, chess::Move move) {
    if (isNullMove(move))
        board.makeNullMove();
    else if (chessMove(move))  // a variant's drop or king promotion (#215) is no move of chess.hpp's: not made
        board.makeMove<true>(move);
}

std::string moveSan(const chess::Board& board, chess::Move move) {
    return isNullMove(move) ? std::string(NULL_MOVE_SAN) : chess::uci::moveToSan(board, move);
}

int playOnGame(ReplayGame& game, bool chess960, int ply, chess::Move move) {
    ply = std::clamp(ply, 0, static_cast<int>(game.moves.size()));
    if (ply < static_cast<int>(game.moves.size()) && game.moves[static_cast<std::size_t>(ply)].move == move)
        return ply + 1;
    const auto board = boardAt(game, chess960, ply);
    game.moves.resize(static_cast<std::size_t>(ply));
    ReplayMove played;
    played.move  = move;
    played.mover = board.sideToMove();
    played.san   = moveSan(board, move);
    game.moves.push_back(std::move(played));
    // The game's result is no longer this game's.
    game.result.clear();
    game.final_comment.clear();
    return ply + 1;
}

ReplayGame lineOf(const GameTree& tree, int line) {
    if (line < 0 || line >= static_cast<int>(tree.variations.size())) return tree.main;
    const auto& v = tree.variations[static_cast<std::size_t>(line)];
    auto game     = lineOf(tree, v.parent);
    game.moves.resize(std::min(game.moves.size(), static_cast<std::size_t>(std::max(0, v.from))));
    game.moves.insert(game.moves.end(), v.moves.begin(), v.moves.end());
    game.result.clear();
    game.final_comment.clear();
    game.pending = v.pending;  // the line's own moves waiting, not its parent's
    return game;
}

std::vector<chess::Move> movesFrom(const GameTree& tree, int line, int ply) {
    const auto shown = lineOf(tree, line);
    if (ply < 0 || ply > static_cast<int>(shown.moves.size())) return {};
    const auto n = static_cast<std::size_t>(ply);
    std::vector<chess::Move> out;
    for (int l = -1; l < static_cast<int>(tree.variations.size()); ++l) {
        const auto other = l == line ? shown : lineOf(tree, l);
        if (other.moves.size() <= n || other.start_fen != shown.start_fen) continue;
        const bool same =
            std::equal(shown.moves.begin(), shown.moves.begin() + static_cast<std::ptrdiff_t>(n), other.moves.begin(),
                       [](const auto& a, const auto& b) { return a.move == b.move; });
        const auto move = other.moves[n].move;
        if (same && std::find(out.begin(), out.end(), move) == out.end()) out.push_back(move);
    }
    return out;
}

int ownerOf(const GameTree& tree, int line, int ply) {
    while (line >= 0 && line < static_cast<int>(tree.variations.size()) &&
           ply < tree.variations[static_cast<std::size_t>(line)].from)
        line = tree.variations[static_cast<std::size_t>(line)].parent;
    return line < static_cast<int>(tree.variations.size()) ? line : -1;
}

int branchPly(const GameTree& tree, int line, int ply) {
    while (line >= 0 && line < static_cast<int>(tree.variations.size())) {
        const auto& v = tree.variations[static_cast<std::size_t>(line)];
        ply           = std::min(ply, v.from);
        line          = v.parent;
    }
    return ply;
}

std::vector<int> variationsAt(const GameTree& tree, int line, int ply) {
    std::vector<int> out;
    const int owner = ownerOf(tree, line, ply);
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        if (tree.variations[v].parent == owner && tree.variations[v].from == ply) out.push_back(static_cast<int>(v));
    return out;
}

std::optional<std::pair<int, int>> enterVariation(const GameTree& tree, int line, int ply) {
    // On a variation's first move: the next variation beside it.
    if (line >= 0 && line < static_cast<int>(tree.variations.size())) {
        const auto& v = tree.variations[static_cast<std::size_t>(line)];
        if (ply == v.from + 1) {
            const auto beside = variationsAt(tree, v.parent, v.from);
            const auto it     = std::find(beside.begin(), beside.end(), line);
            if (it != beside.end() && it + 1 != beside.end()) return std::pair{*(it + 1), ply};
        }
    }
    const auto here = variationsAt(tree, line, ply);
    if (here.empty()) return std::nullopt;
    return std::pair{here.front(), ply + 1};
}

std::optional<std::pair<int, int>> leaveVariation(const GameTree& tree, int line, int ply) {
    if (line < 0 || line >= static_cast<int>(tree.variations.size())) return std::nullopt;
    const auto& v = tree.variations[static_cast<std::size_t>(line)];
    return std::pair{v.parent, std::min(ply, v.from)};
}

std::vector<std::pair<int, int>> treeOrder(const GameTree& tree) {
    std::vector<std::pair<int, int>> out;
    const std::function<void(int)> walk = [&](int line) {
        const auto& moves = line < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(line)].moves;
        const int base    = line < 0 ? 0 : tree.variations[static_cast<std::size_t>(line)].from;
        for (int k = 0; k < static_cast<int>(moves.size()); ++k) {
            const int ply = base + k + 1;
            out.emplace_back(line, ply);
            for (std::size_t v = 0; v < tree.variations.size(); ++v)
                if (tree.variations[v].parent == line && tree.variations[v].from == ply - 1) walk(static_cast<int>(v));
        }
    };
    walk(-1);
    return out;
}

namespace {

// playInTree() once the move is made: `shown` is the line, `ply` the position it is played from.
std::pair<int, int> placeInTree(GameTree& tree, int line, int ply, const ReplayGame& shown, ReplayMove played) {
    const auto move = played.move;
    // The line's own next move.
    if (ply < static_cast<int>(shown.moves.size()) && shown.moves[static_cast<std::size_t>(ply)].move == move)
        return {line, ply + 1};
    // At its end, the line grows.
    if (ply == static_cast<int>(shown.moves.size())) {
        if (line < 0)
            tree.main.moves.push_back(std::move(played));
        else
            tree.variations[static_cast<std::size_t>(line)].moves.push_back(std::move(played));
        return {line, ply + 1};
    }
    // A variation from here that starts with it, else a new one.
    const int owner = ownerOf(tree, line, ply);
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        const auto& var = tree.variations[v];
        if (var.parent == owner && var.from == ply && !var.moves.empty() && var.moves.front().move == move)
            return {static_cast<int>(v), ply + 1};
    }
    tree.variations.push_back({owner, ply, {std::move(played)}, {}, false});
    return {static_cast<int>(tree.variations.size()) - 1, ply + 1};
}

}  // namespace

std::pair<int, int> playInTree(GameTree& tree, bool chess960, int line, int ply, chess::Move move) {
    const auto shown = lineOf(tree, line);
    ply              = std::clamp(ply, 0, static_cast<int>(shown.moves.size()));
    const auto board = boardAt(shown, chess960, ply);
    ReplayMove played;
    played.move  = move;
    played.san   = moveSan(board, move);
    played.mover = board.sideToMove();
    return placeInTree(tree, line, ply, shown, std::move(played));
}

int removeVariation(GameTree& tree, int line) {
    if (line < 0 || line >= static_cast<int>(tree.variations.size())) return -1;
    // It and those branching from it, from the last.
    std::vector<bool> gone(tree.variations.size(), false);
    gone[static_cast<std::size_t>(line)] = true;
    for (bool more = true; more;) {
        more = false;
        for (std::size_t v = 0; v < tree.variations.size(); ++v) {
            const int p = tree.variations[v].parent;
            if (!gone[v] && p >= 0 && gone[static_cast<std::size_t>(p)]) gone[v] = more = true;
        }
    }
    std::vector<int> index(tree.variations.size(), -1);
    std::vector<Variation> kept;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (gone[v]) continue;
        index[v] = static_cast<int>(kept.size());
        kept.push_back(tree.variations[v]);
    }
    for (auto& v : kept)
        if (v.parent >= 0) v.parent = index[static_cast<std::size_t>(v.parent)];
    const int parent = tree.variations[static_cast<std::size_t>(line)].parent;
    tree.variations  = std::move(kept);
    return parent < 0 ? -1 : index[static_cast<std::size_t>(parent)];
}

int promoteVariation(GameTree& tree, int line) {
    if (line < 0 || line >= static_cast<int>(tree.variations.size())) return -1;
    auto& v            = tree.variations[static_cast<std::size_t>(line)];
    const int parent   = v.parent;
    const int from     = v.from;
    auto& parent_moves = parent < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(parent)].moves;
    const int start    = parent < 0 ? 0 : tree.variations[static_cast<std::size_t>(parent)].from;
    const auto local   = static_cast<std::size_t>(std::clamp(from - start, 0, static_cast<int>(parent_moves.size())));
    std::vector<ReplayMove> tail(parent_moves.begin() + static_cast<std::ptrdiff_t>(local), parent_moves.end());
    parent_moves.resize(local);
    parent_moves.insert(parent_moves.end(), v.moves.begin(), v.moves.end());
    tree.variations[static_cast<std::size_t>(line)].moves = std::move(tail);
    // The moves waiting after a line's end follow it (#166).
    auto& parent_pending = parent < 0 ? tree.main.pending : tree.variations[static_cast<std::size_t>(parent)].pending;
    std::swap(parent_pending, tree.variations[static_cast<std::size_t>(line)].pending);
    // Those branching from the moves that changed line follow them.
    for (std::size_t i = 0; i < tree.variations.size(); ++i) {
        auto& o = tree.variations[i];
        if (static_cast<int>(i) == line) continue;
        if (o.parent == parent && o.from > from)
            o.parent = line;
        else if (o.parent == line)
            o.parent = parent;
    }
    if (parent < 0) tree.main.result.clear();
    return parent;
}

ReplayMove* moveAt(GameTree& tree, int line, int ply) {
    if (ply <= 0) return nullptr;
    const int owner = ownerOf(tree, line, ply - 1);
    auto& moves     = owner < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(owner)].moves;
    const int i     = ply - 1 - (owner < 0 ? 0 : tree.variations[static_cast<std::size_t>(owner)].from);
    if (i < 0 || i >= static_cast<int>(moves.size())) return nullptr;
    return &moves[static_cast<std::size_t>(i)];
}

MoveNotes* notesAt(GameTree& tree, int line, int ply) {
    auto* move = moveAt(tree, line, ply);
    return move ? &move->notes : nullptr;
}

std::pair<int, int> truncateAt(GameTree& tree, int line, int ply) {
    if (ply <= 0) return {line, ply};
    int owner       = ownerOf(tree, line, ply - 1);
    const int local = ply - 1 - (owner < 0 ? 0 : tree.variations[static_cast<std::size_t>(owner)].from);
    if (owner >= 0 && local == 0) return {removeVariation(tree, owner), ply - 1};
    auto& moves = owner < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(owner)].moves;
    if (local < 0 || local >= static_cast<int>(moves.size())) return {line, ply};
    moves.resize(static_cast<std::size_t>(local));
    // The moves waiting after its end go with the moves after them (#166).
    (owner < 0 ? tree.main.pending : tree.variations[static_cast<std::size_t>(owner)].pending).clear();
    // The variations branching from the moves taken away after the first, and theirs.
    std::vector<bool> gone(tree.variations.size(), false);
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        gone[v] = tree.variations[v].parent == owner && tree.variations[v].from > ply - 1;
    for (bool more = true; more;) {
        more = false;
        for (std::size_t v = 0; v < tree.variations.size(); ++v) {
            const int p = tree.variations[v].parent;
            if (!gone[v] && p >= 0 && gone[static_cast<std::size_t>(p)]) gone[v] = more = true;
        }
    }
    std::vector<int> index(tree.variations.size(), -1);
    std::vector<Variation> kept;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (gone[v]) continue;
        index[v] = static_cast<int>(kept.size());
        kept.push_back(std::move(tree.variations[v]));
    }
    for (auto& v : kept)
        if (v.parent >= 0) v.parent = index[static_cast<std::size_t>(v.parent)];
    tree.variations = std::move(kept);
    if (owner >= 0) owner = index[static_cast<std::size_t>(owner)];
    // An alternative to the first move taken away: the line now, the variation it leaves empty gone.
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (tree.variations[v].parent != owner || tree.variations[v].from != ply - 1) continue;
        promoteVariation(tree, static_cast<int>(v));
        owner = removeVariation(tree, static_cast<int>(v));
        break;
    }
    return {owner, ply - 1};
}

void toggleNag(std::vector<uint8_t>& nags, uint8_t nag) {
    const auto move_nag     = [](uint8_t n) { return study::nagJudgesMove(n); };
    const auto position_nag = [](uint8_t n) { return study::nagJudgesPosition(n); };
    if (const auto it = std::find(nags.begin(), nags.end(), nag); it != nags.end()) {
        nags.erase(it);
        return;
    }
    if (move_nag(nag)) std::erase_if(nags, move_nag);
    if (position_nag(nag)) std::erase_if(nags, position_nag);
    // A side's symbol takes the other side's place (the initiative is one side's).
    if (const auto other = study::nagOtherSide(nag)) std::erase(nags, *other);
    nags.push_back(nag);
    std::stable_sort(nags.begin(), nags.end(), [&](uint8_t a, uint8_t b) {
        const auto rank = [&](uint8_t n) { return move_nag(n) ? 0 : position_nag(n) ? 1 : 2; };
        return rank(a) != rank(b) ? rank(a) < rank(b) : a < b;
    });
}

void toggleMark(MoveNotes& notes, char colour, int from, int to) {
    auto& marks = from == to ? notes.squares : notes.arrows;
    const BoardMark mark{colour, static_cast<int8_t>(from), static_cast<int8_t>(from == to ? -1 : to)};
    const auto it = std::find_if(marks.begin(), marks.end(),
                                 [&](const BoardMark& m) { return m.from == mark.from && m.to == mark.to; });
    if (it == marks.end())
        marks.push_back(mark);
    else if (it->colour == colour)
        marks.erase(it);
    else
        it->colour = colour;
}

VariationSize variationSize(const GameTree& tree, int line) {
    VariationSize out;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (!within(tree, static_cast<int>(v), line)) continue;
        out.moves += static_cast<int>(tree.variations[v].moves.size());
        if (static_cast<int>(v) != line) ++out.variations;
    }
    return out;
}

std::vector<VariationSize> variationSizes(const GameTree& tree) {
    const auto n = tree.variations.size();
    std::vector<VariationSize> out(n);
    for (std::size_t v = 0; v < n; ++v) {
        const int moves = static_cast<int>(tree.variations[v].moves.size());
        out[v].moves += moves;
        for (int p = tree.variations[v].parent; p >= 0 && p < static_cast<int>(n);
             p     = tree.variations[static_cast<std::size_t>(p)].parent) {
            out[static_cast<std::size_t>(p)].moves += moves;
            out[static_cast<std::size_t>(p)].variations += 1;
        }
    }
    return out;
}

int cursorVariation(const GameTree& tree, int line, int ply) {
    const int owner = ply > 0 ? ownerOf(tree, line, ply - 1) : -1;
    if (owner >= 0) return owner;
    // On the game's moves: those shown after the cursor's move first, in their order; else the last before it.
    int after = -1, before = -1;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        const auto& var = tree.variations[v];
        if (var.parent != -1) continue;
        if (var.from >= ply - 1) {
            if (after < 0 || var.from < tree.variations[static_cast<std::size_t>(after)].from)
                after = static_cast<int>(v);
        } else if (before < 0 || var.from >= tree.variations[static_cast<std::size_t>(before)].from) {
            before = static_cast<int>(v);
        }
    }
    return after >= 0 ? after : before;
}

bool within(const GameTree& tree, int line, int ancestor) {
    for (int l = line;; l = tree.variations[static_cast<std::size_t>(l)].parent) {
        if (l == ancestor) return true;
        if (l < 0 || l >= static_cast<int>(tree.variations.size())) return false;
    }
}

void foldAll(GameTree& tree, bool folded) {
    for (auto& v : tree.variations) v.folded = folded;
}

void foldAllBut(GameTree& tree, int line) {
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        tree.variations[v].folded = !within(tree, line, static_cast<int>(v));
}

bool unfoldTo(GameTree& tree, int line) {
    bool any = false;
    for (int l = line; l >= 0 && l < static_cast<int>(tree.variations.size());
         l     = tree.variations[static_cast<std::size_t>(l)].parent) {
        auto& v  = tree.variations[static_cast<std::size_t>(l)];
        any      = any || v.folded;
        v.folded = false;
    }
    return any;
}

std::pair<int, int> outOfFolds(const GameTree& tree, int line, int ply) {
    const int owner = ply > 0 ? ownerOf(tree, line, ply - 1) : -1;
    int outer       = -1;
    for (int l = owner; l >= 0 && l < static_cast<int>(tree.variations.size());
         l     = tree.variations[static_cast<std::size_t>(l)].parent)
        if (tree.variations[static_cast<std::size_t>(l)].folded) outer = l;
    if (outer < 0) return {line, ply};
    const auto& v    = tree.variations[static_cast<std::size_t>(outer)];
    const int length = static_cast<int>(lineOf(tree, v.parent).moves.size());
    return {v.parent, std::clamp(v.from + 1, 0, length)};
}

namespace {

// startGameAt() once the new start's FEN is known.
bool startGameFrom(GameTree& tree, int ply, const std::string& fen, MoveNotes* marks) {
    auto& main       = tree.main;
    const auto& last = main.moves[static_cast<std::size_t>(ply - 1)];
    // The comment after the last move taken away says what the new start is about: the game's comment now.
    if (study::hasText(last.notes.after, last.notes.after_langs)) {
        main.pre_comment = last.notes.after;
        main.pre_langs   = last.notes.after_langs;
    }
    if (marks) {
        marks->arrows  = last.notes.arrows;
        marks->squares = last.notes.squares;
    }
    main.moves.erase(main.moves.begin(), main.moves.begin() + ply);
    main.start_fen = fen;
    const auto set = [&](const char* name, const std::string& value) {
        for (auto& [key, v] : main.headers)
            if (key == name) {
                v = value;
                return;
            }
        main.headers.emplace_back(name, value);
    };
    set("SetUp", "1");
    set("FEN", main.start_fen);
    // The variations that left the game before the new start go, with theirs; the others count from it.
    std::vector<bool> gone(tree.variations.size(), false);
    for (bool more = true; more;) {
        more = false;
        for (std::size_t v = 0; v < tree.variations.size(); ++v) {
            const auto& var = tree.variations[v];
            const bool go   = var.parent < 0 ? var.from < ply : gone[static_cast<std::size_t>(var.parent)];
            if (go && !gone[v]) gone[v] = more = true;
        }
    }
    std::vector<int> index(tree.variations.size(), -1);
    std::vector<Variation> kept;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (gone[v]) continue;
        index[v] = static_cast<int>(kept.size());
        kept.push_back(std::move(tree.variations[v]));
        kept.back().from -= ply;
    }
    for (auto& v : kept)
        if (v.parent >= 0) v.parent = index[static_cast<std::size_t>(v.parent)];
    tree.variations = std::move(kept);
    return true;
}

}  // namespace

bool startGameAt(GameTree& tree, bool chess960, int ply, MoveNotes* marks) {
    if (ply < 1 || ply > static_cast<int>(tree.main.moves.size())) return false;
    return startGameFrom(tree, ply, boardAt(tree.main, chess960, ply).getFen(), marks);
}

// --- A game of a variant (#215) ---

study::VariantBoard variantBoardAt(const ReplayGame& game, study::Variant variant, int ply) {
    auto board = game.start_fen.empty() ? std::nullopt : study::VariantBoard::fromFen(game.start_fen, variant);
    if (!board) board = study::VariantBoard(variant);
    const int n = std::clamp(ply, 0, static_cast<int>(game.moves.size()));
    for (int i = 0; i < n; ++i) board->play(game.moves[static_cast<std::size_t>(i)].move);
    return *board;
}

std::string moveSan(const study::VariantBoard& board, chess::Move move) {
    return isNullMove(move) ? std::string(NULL_MOVE_SAN) : study::variantSan(board, move);
}

int playOnGame(ReplayGame& game, study::Variant variant, int ply, chess::Move move) {
    if (!study::lichessVariant(variant)) return playOnGame(game, variant == study::Variant::Chess960, ply, move);
    ply = std::clamp(ply, 0, static_cast<int>(game.moves.size()));
    if (ply < static_cast<int>(game.moves.size()) && game.moves[static_cast<std::size_t>(ply)].move == move)
        return ply + 1;
    const auto board = variantBoardAt(game, variant, ply);
    game.moves.resize(static_cast<std::size_t>(ply));
    ReplayMove played;
    played.move  = move;
    played.mover = board.sideToMoveColor();
    played.san   = moveSan(board, move);
    game.moves.push_back(std::move(played));
    game.result.clear();
    game.final_comment.clear();
    return ply + 1;
}

std::pair<int, int> playInTree(GameTree& tree, study::Variant variant, int line, int ply, chess::Move move) {
    if (!study::lichessVariant(variant)) return playInTree(tree, variant == study::Variant::Chess960, line, ply, move);
    const auto shown = lineOf(tree, line);
    ply              = std::clamp(ply, 0, static_cast<int>(shown.moves.size()));
    const auto board = variantBoardAt(shown, variant, ply);
    ReplayMove played;
    played.move  = move;
    played.san   = moveSan(board, move);
    played.mover = board.sideToMoveColor();
    return placeInTree(tree, line, ply, shown, std::move(played));
}

bool startGameAt(GameTree& tree, study::Variant variant, int ply, MoveNotes* marks) {
    if (!study::lichessVariant(variant)) return startGameAt(tree, variant == study::Variant::Chess960, ply, marks);
    if (ply < 1 || ply > static_cast<int>(tree.main.moves.size())) return false;
    return startGameFrom(tree, ply, variantBoardAt(tree.main, variant, ply).fen(), marks);
}

}  // namespace fcg
