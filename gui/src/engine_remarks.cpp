#include "engine_remarks.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

#include <fmt/include/fmt/format.h>
#include <commentary/attack.hpp>
#include <commentary/fact_types.hpp>
#include <commentary/line.hpp>
#include <commentary/material.hpp>
#include <commentary/openings.hpp>
#include <commentary/position.hpp>
#include <commentary/structure.hpp>
#include <commentary/threat.hpp>
#include <study/game_tree.hpp>

#include "board_text.hpp"
#include "exercise_hunt.hpp"
#include "i18n.hpp"

namespace fcg {

namespace cm = commentary;

// ---------------------------------------------------------------------------
// The phrasebook

namespace {

// Our own sentences, in English (translated where they are said). The engine speaks of itself as "I", of the user as
// "you"; a sentence names a piece, a square, the user's move or the opening's name ("{}"), never a move to play.
constexpr RemarkPhrase PHRASES[] = {
    // The opening, by what it is like (OpeningStyle); "{}" its name in the catalogue (in English, as the Board shows
    // it).
    {"opening.gambit.you.1", "opening.gambit.you", N_("{}: a pawn for the initiative. I accept it gladly.")},
    {"opening.gambit.you.2", "opening.gambit.you", N_("{}: you give material for time; let us see if it pays.")},
    {"opening.gambit.me.1", "opening.gambit.me", N_("{}: my pawn for your time. It will be lively.")},
    {"opening.gambit.me.2", "opening.gambit.me", N_("{}: I give a pawn; we shall see who is right.")},
    {"opening.gambit.1", "opening.gambit", N_("{}: a gambit on the board. It may get sharp.")},
    {"opening.gambit.2", "opening.gambit", N_("{}: a gambit, and the material is level for now.")},
    {"opening.open.1", "opening.open", N_("{}: the centre opens, the pieces will come out quickly.")},
    {"opening.open.2", "opening.open", N_("{}: open lines already; every tempo counts.")},
    {"opening.quiet.1", "opening.quiet", N_("{}: a quiet game. We are going to manoeuvre.")},
    {"opening.quiet.2", "opening.quiet", N_("{}: the centre is locked; plans will count more than tactics.")},
    {"opening.unbalanced.1", "opening.unbalanced", N_("{}: an unbalanced opening. Both of us have our chances.")},
    {"opening.unbalanced.2", "opening.unbalanced", N_("{}: a fighting choice. I like that.")},
    {"opening.flank.1", "opening.flank", N_("{}: a flexible start. Nothing is decided yet.")},
    {"opening.flank.2", "opening.flank", N_("{}: a quiet start; the pawns will tell where we go.")},
    {"opening.neutral.1", "opening.neutral", N_("{}. I know this one.")},
    {"opening.neutral.2", "opening.neutral", N_("{}: well-known ground.")},
    {"opening.neutral.3", "opening.neutral", N_("So, {}. Let us play.")},
    // A good move praised; "{}" the user's move.
    {"praise.only.1", "praise.only", N_("Well seen, {}: the only move.")},
    {"praise.only.2", "praise.only", N_("{}: precise. Nothing else held.")},
    {"praise.only.3", "praise.only", N_("{}! You found the one move.")},
    {"praise.only.4", "praise.only", N_("Good, {}. I hoped you would miss it.")},
    {"praise.sacrifice.1", "praise.sacrifice", N_("{}: a sacrifice, and it holds. Bold.")},
    {"praise.sacrifice.2", "praise.sacrifice", N_("You give material with {}, and I see no refutation.")},
    {"praise.sacrifice.3", "praise.sacrifice", N_("{}: a real sacrifice. I did not expect that.")},
    {"praise.found.1", "praise.found", N_("Well found, {}.")},
    {"praise.found.2", "praise.found", N_("{}: you saw it. Well played.")},
    {"praise.found.3", "praise.found", N_("{}: you did not miss that one.")},
    {"praise.fork", "praise.fork", N_("Well seen, {}: a fork.")},
    {"praise.pin", "praise.pin", N_("Well seen, {}: that pin hurts.")},
    {"praise.material", "praise.material", N_("Well seen, {}: I lose material.")},
    {"praise.mate", "praise.mate", N_("{}, and mate is coming. Well seen.")},
    {"praise.trapped", "praise.trapped", N_("Well seen, {}: my piece has nowhere to go.")},
    // Its mood, by the band its evaluation reaches and the way it went.
    {"mood.worse.1", "mood.worse", N_("I feel a little cramped.")},
    {"mood.worse.2", "mood.worse", N_("I do not like my position much.")},
    {"mood.worse.3", "mood.worse", N_("You are pressing; I must be careful.")},
    {"mood.worse.far.1", "mood.worse.far", N_("This is getting serious for me.")},
    {"mood.worse.far.2", "mood.worse.far", N_("I am in trouble, I admit.")},
    {"mood.worse.far.3", "mood.worse.far", N_("My position is falling apart.")},
    {"mood.recovering.1", "mood.recovering", N_("Still difficult, but I am breathing again.")},
    {"mood.recovering.2", "mood.recovering", N_("A little better for me now.")},
    {"mood.even.me.1", "mood.even.me", N_("I am back in the game.")},
    {"mood.even.me.2", "mood.even.me", N_("Balance again; I feel better.")},
    {"mood.better.1", "mood.better", N_("I like my position.")},
    {"mood.better.2", "mood.better", N_("Things are going my way.")},
    {"mood.better.3", "mood.better", N_("I feel comfortable here.")},
    {"mood.better.far.1", "mood.better.far", N_("I think I am winning.")},
    {"mood.better.far.2", "mood.better.far", N_("This looks very good for me.")},
    {"mood.better.far.3", "mood.better.far", N_("I am on top now.")},
    {"mood.less.1", "mood.less", N_("You are fighting back.")},
    {"mood.less.2", "mood.less", N_("Not as clear as I thought.")},
    {"mood.even.you.1", "mood.even.you", N_("You are back in the game.")},
    {"mood.even.you.2", "mood.even.you", N_("Balance again: well defended.")},
    // A fact said before the mood: "you", good for the user; "me", good for the engine. "{}" its square.
    {"fact.outpost.you", "fact.outpost.you", N_("Your knight on {} bothers me.")},
    {"fact.outpost.me", "fact.outpost.me", N_("My knight on {} is well placed.")},
    {"fact.seventh.you", "fact.seventh.you", N_("Your rook on {} is hurting me.")},
    {"fact.seventh.me", "fact.seventh.me", N_("My rook on {} is where I wanted it.")},
    {"fact.passed.you", "fact.passed.you", N_("Your passed pawn on {} worries me.")},
    {"fact.passed.me", "fact.passed.me", N_("My passed pawn on {} could go far.")},
    {"fact.attack.you", "fact.attack.you", N_("Your pieces are gathering around my king.")},
    {"fact.attack.me", "fact.attack.me", N_("My pieces are gathering near your king.")},
    {"fact.exposed.you", "fact.exposed.you", N_("My king feels exposed.")},
    {"fact.exposed.me", "fact.exposed.me", N_("Your king looks a little bare.")},
    {"fact.active.you", "fact.active.you", N_("Your pieces are more active than mine.")},
    {"fact.active.me", "fact.active.me", N_("My pieces have more room than yours.")},
    // A warning, when hints are allowed; "{}" the square of the piece. A sentence a piece: their words agree with it
    // in the other languages.
    {"warning.mate.1", "warning.mate", N_("Careful, your king is in danger.")},
    {"warning.mate.2", "warning.mate", N_("Look after your king.")},
    {"warning.knight.lost", "warning.knight.lost", N_("Careful, your knight on {} is no longer defended.")},
    {"warning.knight.alone", "warning.knight.alone", N_("Careful, nothing defends your knight on {}.")},
    {"warning.knight.attacked.1", "warning.knight.attacked", N_("Careful, your knight on {} is under attack.")},
    {"warning.knight.attacked.2", "warning.knight.attacked", N_("Watch your knight on {}.")},
    {"warning.bishop.lost", "warning.bishop.lost", N_("Careful, your bishop on {} is no longer defended.")},
    {"warning.bishop.alone", "warning.bishop.alone", N_("Careful, nothing defends your bishop on {}.")},
    {"warning.bishop.attacked.1", "warning.bishop.attacked", N_("Careful, your bishop on {} is under attack.")},
    {"warning.bishop.attacked.2", "warning.bishop.attacked", N_("Watch your bishop on {}.")},
    {"warning.rook.lost", "warning.rook.lost", N_("Careful, your rook on {} is no longer defended.")},
    {"warning.rook.alone", "warning.rook.alone", N_("Careful, nothing defends your rook on {}.")},
    {"warning.rook.attacked.1", "warning.rook.attacked", N_("Careful, your rook on {} is under attack.")},
    {"warning.rook.attacked.2", "warning.rook.attacked", N_("Watch your rook on {}.")},
    {"warning.queen.lost", "warning.queen.lost", N_("Careful, your queen on {} is no longer defended.")},
    {"warning.queen.alone", "warning.queen.alone", N_("Careful, nothing defends your queen on {}.")},
    {"warning.queen.attacked.1", "warning.queen.attacked", N_("Careful, your queen on {} is under attack.")},
    {"warning.queen.attacked.2", "warning.queen.attacked", N_("Watch your queen on {}.")},
};

bool used(const RemarkState& state, std::string_view id) {
    for (const auto& r : state.said)
        for (const auto& p : r.phrases)
            if (p == id) return true;
    return false;
}

// The sentence of `slot` to say: one the game has not said yet, chosen by its seed; none when it said them all.
const RemarkPhrase* pick(std::string_view slot, const RemarkState& state) {
    std::vector<const RemarkPhrase*> free;
    for (const auto& p : PHRASES)
        if (p.slot == slot && !used(state, p.id)) free.push_back(&p);
    if (free.empty()) return nullptr;
    const auto at = (static_cast<std::size_t>(state.seed) + state.said.size() * 7) % free.size();
    return free[at];
}

// The first of `slots` that has a sentence left.
const RemarkPhrase* pickFirst(std::initializer_list<std::string_view> slots, const RemarkState& state) {
    for (const auto slot : slots)
        if (const auto* p = pick(slot, state)) return p;
    return nullptr;
}

std::string say(const RemarkPhrase& p, const std::string& arg) { return trf(p.english, arg); }

const char* pieceWord(chess::PieceType piece) {
    if (piece == chess::PieceType::BISHOP) return "bishop";
    if (piece == chess::PieceType::ROOK) return "rook";
    if (piece == chess::PieceType::QUEEN) return "queen";
    return "knight";
}

// The slot of a fact said before a mood ("fact.outpost.you"), or with a praise ("praise.fork"); empty for none.
std::string factSlot(const NamedFact& f, bool praise) {
    const char* whose = f.engine ? "me" : "you";
    switch (f.fact) {
        case RemarkFact::Outpost:
            return praise ? "" : fmt::format("fact.outpost.{}", whose);
        case RemarkFact::RookSeventh:
            return praise ? "" : fmt::format("fact.seventh.{}", whose);
        case RemarkFact::PassedPawn:
            return praise ? "" : fmt::format("fact.passed.{}", whose);
        case RemarkFact::KingAttack:
            return praise ? "" : fmt::format("fact.attack.{}", whose);
        case RemarkFact::ExposedKing:
            return praise ? "" : fmt::format("fact.exposed.{}", whose);
        case RemarkFact::MoreActive:
            return praise ? "" : fmt::format("fact.active.{}", whose);
        case RemarkFact::Fork:
            return praise ? "praise.fork" : "";
        case RemarkFact::Pin:
            return praise ? "praise.pin" : "";
        case RemarkFact::WinsMaterial:
            return praise ? "praise.material" : "";
        case RemarkFact::Mate:
            return praise ? "praise.mate" : "";
        case RemarkFact::Trapped:
            return praise ? "praise.trapped" : "";
    }
    return {};
}

}  // namespace

std::span<const RemarkPhrase> remarkPhrases() { return PHRASES; }

const char* remarkKindName(RemarkKind kind) {
    switch (kind) {
        case RemarkKind::Opening:
            return TR("the opening");
        case RemarkKind::Praise:
            return TR("a good move praised");
        case RemarkKind::Mood:
            return TR("its mood");
        case RemarkKind::Warning:
            return TR("a warning");
    }
    return "";
}

void to_json(nlohmann::json& j, const RemarkState& s) {
    j = {{"said", s.said}, {"opening", s.opening}, {"seed", s.seed}};
    if (s.band) j["band"] = *s.band;
    if (s.mood) j["mood"] = *s.mood;
}

void from_json(const nlohmann::json& j, RemarkState& s) {
    s         = {};
    s.said    = j.value("said", std::vector<Remark>{});
    s.opening = j.value("opening", false);
    s.seed    = j.value("seed", uint32_t{0});
    if (const auto it = j.find("band"); it != j.end() && it->is_number_integer()) s.band = it->get<int>();
    if (const auto it = j.find("mood"); it != j.end() && it->is_number_integer()) s.mood = it->get<int>();
}

int moodBand(int cp, std::optional<int> band) {
    const auto plain = [](int v) {
        return v >= MOOD_FAR ? 2 : v >= MOOD_STEP ? 1 : v <= -MOOD_FAR ? -2 : v <= -MOOD_STEP ? -1 : 0;
    };
    const auto threshold = [](int k) { return std::abs(k) >= 2 ? MOOD_FAR : MOOD_STEP; };
    const int now        = plain(cp);
    if (!band || now == *band) return now;
    // Towards level, each threshold it stood beyond is crossed back only MOOD_MARGIN past it: the highest band whose
    // threshold the evaluation is still within the margin of holds.
    const int was = *band;
    if (was > 0 && now < was)
        for (int k = was; k >= std::max(now + 1, 1); --k)
            if (cp >= threshold(k) - MOOD_MARGIN) return k;
    if (was < 0 && now > was)
        for (int k = was; k <= std::min(now - 1, -1); ++k)
            if (cp <= -threshold(k) + MOOD_MARGIN) return k;
    return now;
}

const Remark* shownRemark(const RemarkState& state, int user_moves) {
    if (state.said.empty()) return nullptr;
    const auto& last = state.said.back();
    return user_moves - last.user_moves < REMARK_SHOWN && user_moves >= last.user_moves ? &last : nullptr;
}

// ---------------------------------------------------------------------------
// What a move brings

namespace {

std::optional<cm::Position> positionOf(const chess::Board& board) { return cm::Position::fromFen(board.getFen()); }

cm::Color colourOf(chess::Color c) { return c == chess::Color::WHITE ? cm::Color::White : cm::Color::Black; }

chess::PieceType pieceOf(cm::Role role) {
    switch (role) {
        case cm::Role::Bishop:
            return chess::PieceType::BISHOP;
        case cm::Role::Rook:
            return chess::PieceType::ROOK;
        case cm::Role::Queen:
            return chess::PieceType::QUEEN;
        case cm::Role::Pawn:
            return chess::PieceType::PAWN;
        case cm::Role::King:
            return chess::PieceType::KING;
        default:
            return chess::PieceType::KNIGHT;
    }
}

bool legal(const chess::Board& board, chess::Move move) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}

int legalCount(const chess::Board& board) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    return static_cast<int>(moves.size());
}

// A line of UCI moves from `start` as the commentary reads it: up to its first move that is not legal there.
std::vector<cm::Move> commentaryLine(cm::Position pos, std::span<const std::string> uci) {
    std::vector<cm::Move> out;
    for (const auto& u : uci) {
        const auto m = pos.parseUci(u);
        if (!m) break;
        out.push_back(*m);
        pos.playUnchecked(*m);
    }
    return out;
}

// The fact of the user's line a praise names: a mate, a fork, a pin, a piece of the engine's trapped, material won;
// the first of those the line holds, good for the user.
std::optional<NamedFact> praiseFact(const chess::Board& before, std::span<const std::string> line) {
    const auto pos = positionOf(before);
    if (!pos || line.empty()) return std::nullopt;
    const auto moves = commentaryLine(*pos, line);
    if (moves.empty()) return std::nullopt;
    const auto user  = pos->turn();
    const auto facts = cm::lineFacts(*pos, moves);
    std::optional<NamedFact> found;
    int rank         = 100;
    const auto offer = [&](RemarkFact kind, int r) {
        if (r >= rank) return;
        rank  = r;
        found = NamedFact{kind, false, {}, true};
    };
    for (const auto& f : facts) {
        if (const auto* x = std::get_if<cm::fact::Mate>(&f); x && x->side == user) offer(RemarkFact::Mate, 0);
        if (const auto* x = std::get_if<cm::fact::Fork>(&f); x && x->attacker.color == user) offer(RemarkFact::Fork, 1);
        if (const auto* x = std::get_if<cm::fact::Pin>(&f); x && x->pinner.color == user) offer(RemarkFact::Pin, 2);
        if (const auto* x = std::get_if<cm::fact::Trapped>(&f); x && x->piece.color != user)
            offer(RemarkFact::Trapped, 3);
        if (const auto* x = std::get_if<cm::fact::WinsMaterial>(&f); x && x->side == user && x->pawns > 0)
            offer(RemarkFact::WinsMaterial, 4);
    }
    return found;
}

// What the user's move gives, by the exchange values: what the engine wins taking on its square, less what it took.
int32_t given(const chess::Board& before, chess::Move move) {
    const auto pos = positionOf(before);
    if (!pos) return 0;
    const auto m = pos->parseUci(chess::uci::moveToUci(move, false));
    if (!m) return 0;
    auto after = *pos;
    after.playUnchecked(*m);
    const int32_t took = m->capture() ? cm::exchangeValue(*m->capture()) : 0;
    return cm::see(after.board(), m->to(), !pos->turn()) - took;
}

}  // namespace

std::string openingFamily(const std::string& name) {
    // A gambit by its own name, wherever the catalogue puts it ("Zukertort Opening: Tennison Gambit").
    for (std::size_t at = 0; at < name.size();) {
        auto end = name.find_first_of(":,", at);
        if (end == std::string::npos) end = name.size();
        auto part = name.substr(at, end - at);
        while (!part.empty() && part.front() == ' ') part.erase(0, 1);
        if (part.find("Gambit") != std::string::npos) return part;
        at = end + 1;
    }
    const auto colon = name.find(':');
    return colon == std::string::npos ? name : name.substr(0, colon);
}

std::optional<OpeningSeen> openingSeen(const ReplayGame& game, int plies, bool user_white) {
    if (plies < OPENING_FROM || plies > OPENING_UNTIL || plies > static_cast<int>(game.moves.size()))
        return std::nullopt;
    auto pos = cm::Position::initial();
    if (!game.start_fen.empty()) {
        const auto start = cm::Position::fromFen(game.start_fen);
        if (!start || start->fen() != pos.fen()) return std::nullopt;
    }
    std::vector<cm::Move> moves;
    for (int i = 0; i < plies; ++i) {
        const auto m = pos.parseUci(chess::uci::moveToUci(game.moves[static_cast<std::size_t>(i)].move, false));
        if (!m) return std::nullopt;
        moves.push_back(*m);
        pos.playUnchecked(*m);
    }
    const auto code = cm::openingCode(moves);
    if (!code) return std::nullopt;
    // Before OPENING_BY, once the catalogue's name held over the last two plies: the game left its named lines.
    if (plies < OPENING_BY) {
        const auto earlier = cm::openingCode(std::span<const cm::Move>(moves).first(moves.size() - 2));
        if (!earlier || earlier->name != code->name) return std::nullopt;
    }
    OpeningSeen out;
    out.eco         = code->eco;
    out.name        = code->name;
    const auto& b   = pos.board();
    const auto user = user_white ? cm::Color::White : cm::Color::Black;
    if (code->name.find("Gambit") != std::string::npos) {
        out.style = OpeningStyle::Gambit;
        out.given = -cm::balance(b, user);
        return out;
    }
    const auto centre = (cm::Bitboard::file(cm::File::D) | cm::Bitboard::file(cm::File::E)) & b.pawns();
    if (centre.count() <= 2) {
        out.style = OpeningStyle::Open;
        return out;
    }
    // A white pawn on the d- or e-file with a black one right in front of it.
    for (const auto s : centre& b.white())
        if (const auto ahead = cm::offset(s, 8); ahead && (centre & b.black()).contains(*ahead)) {
            out.style = OpeningStyle::Quiet;
            return out;
        }
    if (!out.eco.empty() && out.eco[0] == 'A')
        out.style = OpeningStyle::Flank;
    else if (!out.eco.empty() && (out.eco[0] == 'B' || (out.eco[0] == 'C' && out.eco.size() >= 2 && out.eco[1] < '2')))
        out.style = OpeningStyle::Unbalanced;
    return out;
}

std::optional<PraiseSeen> praiseSeen(const chess::Board& before, chess::Move move, std::optional<chess::Move> previous,
                                     std::span<const AnalysisLine> lines, const TacticLeft* left) {
    if (!legal(before, move)) return std::nullopt;
    const auto uci = chess::uci::moveToUci(move, before.chess960());
    PraiseSeen out;
    out.san = localSan(chess::uci::moveToSan(before, move));
    // The tactic the engine left, found (#216).
    if (left && left->win == uci) {
        out.kind = PraiseKind::Found;
        out.fact = praiseFact(before, left->line);
        return out;
    }
    // Anyone plays these: taking back on the square just taken on, an escape from check with few moves.
    if (previous && before.isCapture(move) && move.to() == previous->to()) return std::nullopt;
    if (before.inCheck() && legalCount(before) <= HUNT_ESCAPE_MOVES) return std::nullopt;
    if (legalCount(before) < 2 || lines.size() < 2) return std::nullopt;
    const auto& best = lines[0];
    const auto& next = lines[1];
    if (!best.score || !next.score || best.pv.empty() || next.pv.empty()) return std::nullopt;
    if (best.depth < PRAISE_DEPTH || next.depth < PRAISE_DEPTH - 1) return std::nullopt;
    const AnalysisLine* played = nullptr;
    for (const auto& l : lines)
        if (!l.pv.empty() && l.pv.front() == uci && l.score) {
            played = &l;
            break;
        }
    if (!played) return std::nullopt;
    const int best_cp = huntCp(*best.score), next_cp = huntCp(*next.score), played_cp = huntCp(*played->score);
    // A sacrifice that works: material given, the evaluation kept, the position holding.
    if (given(before, move) >= SACRIFICE_LEAST && played->depth >= PRAISE_DEPTH - 1 &&
        played_cp >= best_cp - SACRIFICE_KEEP && played_cp >= -MOOD_STEP) {
        out.kind = PraiseKind::Sacrifice;
        out.fact = praiseFact(before, played->pv);
        return out;
    }
    // The only move that holds: the best, the next a pawn or more worse, in a game not decided yet.
    if (played == &best && best_cp - next_cp >= ONLY_GAP && std::abs(best_cp) <= ONLY_WINDOW) {
        out.kind = PraiseKind::OnlyMove;
        out.fact = praiseFact(before, played->pv);
        return out;
    }
    return std::nullopt;
}

std::optional<WarningSeen> warningSeen(const chess::Board& before, chess::Move move) {
    if (!legal(before, move) || before.isCapture(move)) return std::nullopt;
    auto after = before;
    after.makeMove<true>(move);
    if (after.inCheck()) return std::nullopt;
    const auto pos = positionOf(after), was = positionOf(before);
    if (!pos || !was) return std::nullopt;
    const auto engine = colourOf(before.sideToMove()), user = !engine;
    // A mate it threatens: the commentary's threats.
    const auto threats = cm::threats(*pos, engine);
    if (!threats.empty() && std::holds_alternative<cm::fact::ThreatensMate>(threats.front())) {
        WarningSeen out;
        out.mate = true;
        return out;
    }
    // Else the piece it could win, by the exchange values: undefended, its whole value; defended, what it is worth
    // more than the piece that takes it. THREAT_LEAST at least, as the commentary's threats count one; the most first,
    // an undefended piece before a defended one of the same gain.
    const auto own_turn = pos->swappedTurn();
    if (!own_turn) return std::nullopt;
    const auto& b = pos->board();
    std::optional<WarningSeen> best;
    std::pair<int32_t, bool> best_key{};
    for (const auto& m : own_turn->legalMoves()) {
        const auto victim = m.capture();
        if (!victim || *victim == cm::Role::King || *victim == cm::Role::Pawn || m.isEnPassant()) continue;
        const bool defended = b.attacksTo(m.to(), user, b.occupied()).any();
        const int32_t gain =
            defended ? cm::exchangeValue(*victim) - cm::exchangeValue(m.role()) : cm::exchangeValue(*victim);
        if (gain < THREAT_LEAST) continue;
        const std::pair<int32_t, bool> key{gain, !defended};
        if (best && key <= best_key) continue;
        best_key = key;
        WarningSeen w;
        w.piece        = pieceOf(*victim);
        w.square       = cm::name(m.to());
        w.defended     = defended;
        const auto& wb = was->board();
        w.was_defended =
            wb.pieceAt(m.to()) == cm::Piece{user, *victim} && wb.attacksTo(m.to(), user, wb.occupied()).any();
        best = w;
    }
    return best;
}

std::vector<NamedFact> moodFacts(const chess::Board& now, const chess::Board& earlier, chess::Color engine) {
    const auto pos = positionOf(now);
    if (!pos) return {};
    const auto them = colourOf(engine);
    std::vector<cm::Fact> before;
    if (const auto e = positionOf(earlier)) before = cm::positionFacts(*e);
    std::vector<NamedFact> out;
    for (const auto& f : cm::positionFacts(*pos)) {
        std::optional<NamedFact> named;
        if (const auto* x = std::get_if<cm::fact::Outpost>(&f))
            named = NamedFact{RemarkFact::Outpost, x->knight.color == them, cm::name(x->knight.square)};
        else if (const auto* x = std::get_if<cm::fact::RookOnSeventh>(&f))
            named = NamedFact{RemarkFact::RookSeventh, x->rook.color == them, cm::name(x->rook.square)};
        else if (const auto* x = std::get_if<cm::fact::PassedPawn>(&f);
                 x && cm::advance(x->pawn.square, x->pawn.color) >= 4)
            named = NamedFact{RemarkFact::PassedPawn, x->pawn.color == them, cm::name(x->pawn.square)};
        else if (const auto* x = std::get_if<cm::fact::KingAttack>(&f))
            named = NamedFact{RemarkFact::KingAttack, x->side == them, {}};
        else if (const auto* x = std::get_if<cm::fact::ExposedKing>(&f))
            named = NamedFact{RemarkFact::ExposedKing, x->king.color != them, {}};
        else if (const auto* x = std::get_if<cm::fact::MoreActive>(&f))
            named = NamedFact{RemarkFact::MoreActive, x->side == them, {}};
        if (!named) continue;
        named->fresh = std::find(before.begin(), before.end(), f) == before.end();
        out.push_back(std::move(*named));
    }
    std::stable_partition(out.begin(), out.end(), [](const NamedFact& f) { return f.fresh; });
    return out;
}

std::optional<int> remarkCp(const std::optional<fastchess::Score>& score,
                            const std::optional<std::array<int64_t, 3>>& wdl) {
    if (score && score->type != fastchess::ScoreType::ERR) return huntCp(*score);
    if (!wdl) return std::nullopt;
    const auto total = (*wdl)[0] + (*wdl)[1] + (*wdl)[2];
    if (total <= 0) return std::nullopt;
    const double expected =
        std::clamp((static_cast<double>((*wdl)[0]) + 0.5 * static_cast<double>((*wdl)[1])) / static_cast<double>(total),
                   0.001, 0.999);
    // Lichess's win percentage, 50 + 50 (2 / (1 + e^(−0.00368208 cp)) − 1), read back.
    const double x = 2.0 * expected - 1.0;
    return static_cast<int>(std::lround(std::log((1.0 + x) / (1.0 - x)) / 0.00368208));
}

// ---------------------------------------------------------------------------
// Whether a remark comes, and which

std::optional<Remark> remarkFor(const RemarkMoment& m, RemarkState& state) {
    if (!m.on || m.counted || m.online) return std::nullopt;
    // A tactic left (#216): nothing until the user has replied, its evaluation not read either.
    if (m.tactic_pending) return std::nullopt;
    if (!m.after_user && m.engine_cp) {
        state.band = moodBand(*m.engine_cp, state.band);
        if (!state.mood) state.mood = state.band;
    }
    if (m.ply > OPENING_UNTIL) state.opening = true;  // its time past
    if (m.user_clock_ms && *m.user_clock_ms < REMARK_LEAST_MS) return std::nullopt;
    if (!state.said.empty() && m.user_moves - state.said.back().user_moves < REMARK_GAP) return std::nullopt;

    Remark r;
    r.ply           = m.ply;
    r.number        = m.number;
    r.black         = m.black;
    r.user_moves    = m.user_moves;
    const auto done = [&](RemarkKind kind, const RemarkPhrase& p, const std::string& text) {
        r.kind = kind;
        r.phrases.insert(r.phrases.begin(), p.id);
        r.text = text;
        state.said.push_back(r);
        return std::optional<Remark>(r);
    };

    if (m.after_user) {
        if (!m.praise) return std::nullopt;
        const auto& p     = *m.praise;
        const auto slot   = p.kind == PraiseKind::Found       ? "praise.found"
                            : p.kind == PraiseKind::Sacrifice ? "praise.sacrifice"
                                                              : "praise.only";
        const auto fact   = p.fact ? factSlot(*p.fact, true) : std::string();
        const auto* chose = fact.empty() ? pick(slot, state) : pickFirst({fact, slot}, state);
        if (!chose) return std::nullopt;
        return done(RemarkKind::Praise, *chose, say(*chose, p.san));
    }

    // A warning, when hints are allowed: the piece named, never a move.
    if (m.hints && m.warning) {
        const auto& w             = *m.warning;
        const RemarkPhrase* chose = nullptr;
        if (w.mate) {
            chose = pick("warning.mate", state);
        } else {
            const std::string base = fmt::format("warning.{}.", pieceWord(w.piece));
            const auto lost = base + "lost", alone = base + "alone", attacked = base + "attacked";
            chose = !w.defended && w.was_defended ? pickFirst({lost, alone, attacked}, state)
                    : !w.defended                 ? pickFirst({alone, attacked}, state)
                                                  : pick(attacked, state);
        }
        if (chose) return done(RemarkKind::Warning, *chose, say(*chose, w.square));
    }

    // The opening, once.
    if (m.opening && !state.opening) {
        const auto& o = *m.opening;
        std::string_view slot;
        switch (o.style) {
            case OpeningStyle::Gambit:
                slot = o.given > 0 ? "opening.gambit.you" : o.given < 0 ? "opening.gambit.me" : "opening.gambit";
                break;
            case OpeningStyle::Open:
                slot = "opening.open";
                break;
            case OpeningStyle::Quiet:
                slot = "opening.quiet";
                break;
            case OpeningStyle::Unbalanced:
                slot = "opening.unbalanced";
                break;
            case OpeningStyle::Flank:
                slot = "opening.flank";
                break;
            case OpeningStyle::Neutral:
                slot = "opening.neutral";
                break;
        }
        if (const auto* chose = pickFirst({slot, "opening.neutral"}, state)) {
            state.opening = true;
            return done(RemarkKind::Opening, *chose, say(*chose, openingFamily(o.name)));
        }
    }

    // Its mood: the band its evaluation reached, against the one it last said.
    if (state.band && state.mood && *state.band != *state.mood) {
        const int from = *state.mood, to = *state.band;
        const bool better = to > from;
        std::string_view slot;
        if (better)
            slot = to == 2 ? "mood.better.far" : to == 1 ? "mood.better" : to == 0 ? "mood.even.me" : "mood.recovering";
        else
            slot = to == -2 ? "mood.worse.far" : to == -1 ? "mood.worse" : to == 0 ? "mood.even.you" : "mood.less";
        state.mood        = state.band;
        const auto* chose = pick(slot, state);
        if (!chose) return std::nullopt;
        // A fact of the position on the side the evaluation went, the new ones first.
        for (const auto& f : m.facts) {
            if (f.engine != better) continue;
            const auto fs = factSlot(f, false);
            if (fs.empty()) continue;
            if (const auto* fact = pick(fs, state)) {
                r.phrases.push_back(fact->id);
                return done(RemarkKind::Mood, *chose, trf("{0} {1}", say(*fact, f.square), say(*chose, {})));
            }
        }
        return done(RemarkKind::Mood, *chose, say(*chose, {}));
    }
    return std::nullopt;
}

RemarkMoment remarkMoment(const RemarkGame& rg, const ReplayGame& game, int index,
                          std::span<const std::optional<int>> engine_cp, std::span<const AnalysisLine> lines,
                          std::span<const TacticLeft> tactics, std::optional<int64_t> user_clock_ms) {
    RemarkMoment m;
    m.on      = rg.on;
    m.counted = rg.counted;
    m.online  = rg.online;
    m.hints   = rg.hints;
    if (index < 0 || index >= static_cast<int>(game.moves.size())) return m;
    const auto user   = rg.user_white ? chess::Color::WHITE : chess::Color::BLACK;
    const auto& move  = game.moves[static_cast<std::size_t>(index)];
    const auto before = boardAt(game, rg.chess960, index);
    m.after_user      = move.mover == user;
    m.ply             = index + 1;
    m.number          = static_cast<int>(before.fullMoveNumber());
    m.black           = move.mover == chess::Color::BLACK;
    for (int i = 0; i <= index; ++i)
        if (game.moves[static_cast<std::size_t>(i)].mover == user) ++m.user_moves;
    m.user_clock_ms = user_clock_ms;
    if (!m.on || m.counted || m.online) return m;  // nothing to read
    if (m.after_user) {
        const TacticLeft* left = nullptr;
        for (const auto& t : tactics)
            if (t.ply == index - 1) left = &t;
        std::optional<chess::Move> previous;
        if (index > 0) previous = game.moves[static_cast<std::size_t>(index - 1)].move;
        m.praise = praiseSeen(before, move.move, previous, lines, left);
        return m;
    }
    m.tactic_pending = std::any_of(tactics.begin(), tactics.end(), [&](const TacticLeft& t) { return t.ply == index; });
    if (m.tactic_pending) return m;
    if (index < static_cast<int>(engine_cp.size())) m.engine_cp = engine_cp[static_cast<std::size_t>(index)];
    if (rg.hints) m.warning = warningSeen(before, move.move);
    if (rg.from_start) m.opening = openingSeen(game, index + 1, rg.user_white);
    if (!rg.chess960) {
        auto now = before;
        now.makeMove<true>(move.move);
        m.facts = moodFacts(now, boardAt(game, rg.chess960, std::max(0, index - 1)), before.sideToMove());
    }
    return m;
}

}  // namespace fcg
