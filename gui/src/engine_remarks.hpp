#pragma once

// The opponent's remarks during a game against an engine (#220, mockup M28, Game and Main; point 25 of its
// decisions), without ImGui and without an engine: what a move brings (the opening named, the user's move the only one
// that holds or a sacrifice that works, the engine's evaluation, a piece of the user's left to its attack), whether a
// remark comes of it and which, and the phrasebook it is said from. The game's card and the bar over the board show
// them (view_play_remarks.cpp); they are never written in the saved game, spoken or sounded.
//
// The rule:
// 1. Only when the user asked for them on the Play page, in a game that does not count for the rating (a counted game
//    locks them), never while one of the user's games is played on Lichess. After a move of the engine that leaves the
//    user a tactic (#216), none until the user has replied: neither its mood nor a warning; the praise of the tactic
//    found comes after the reply, as any praise.
// 2. At most one every REMARK_GAP of the user's moves; none while the user's clock has less than REMARK_LEAST_MS.
// 3. Four kinds. After the user's move, a good move praised: the only one that holds (the best by ONLY_GAP or more
//    over the next, in a game not decided yet), a sacrifice that works (SACRIFICE_LEAST of material given by the
//    exchange values, its evaluation within SACRIFICE_KEEP of the best), or the tactic the engine left found. After the
//    engine's, the first that applies of: a warning, when hints are allowed in the game (a piece of the user's attacked
//    and undefended, or attacked by less than it is worth, or a mate threatened: the piece named, never a move); the
//    opening, once, when the catalogue names it; its mood, when its own evaluation crosses ±MOOD_STEP or ±MOOD_FAR,
//    either way, once a crossing, MOOD_MARGIN back across a threshold before it counts as crossed again.
// 4. The sentences are our own, a few of each kind, each said once a game at most, chosen by the game's seed; a fact of
//    the commentary's detectors (an outpost, a fork, a passed pawn…) joins the praise and the mood when there is one.
//    No language model: the facts come from the position, the evaluations from the searches already made.
//
// What it costs: the mood reads the engine's own search (its score, or Maia's value head), the facts the commentary's
// detectors on the position (well under a millisecond a move). The praise reads the analysis engine's search of the
// position while the user thinks (two lines, one thread, REMARK_SEARCH_MS at most, the warning's and the hints' own
// search when they run): without an analysis engine only the tactic found is praised.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <types/score.hpp>

#include "analysis.hpp"
#include "tactics_left.hpp"

namespace fcg {

enum class RemarkKind { Opening, Praise, Mood, Warning };
NLOHMANN_JSON_SERIALIZE_ENUM(RemarkKind, {{RemarkKind::Opening, "opening"},
                                          {RemarkKind::Praise, "praise"},
                                          {RemarkKind::Mood, "mood"},
                                          {RemarkKind::Warning, "warning"}})

// The game's card's words for a kind: "the opening", "a good move praised", "its mood", "a warning".
[[nodiscard]] const char* remarkKindName(RemarkKind kind);

inline constexpr int REMARK_GAP           = 3;      // the user's moves at least from one remark to the next
inline constexpr int64_t REMARK_LEAST_MS  = 30000;  // none while the user's clock has less
inline constexpr int REMARK_SHOWN         = 2;      // the user's moves a remark stays under the opponent's name
inline constexpr int MOOD_STEP            = 100;    // its mood's thresholds, centipawns of its own evaluation
inline constexpr int MOOD_FAR             = 300;
inline constexpr int MOOD_MARGIN          = 30;    // back across a threshold by this much before it counts again
inline constexpr int ONLY_GAP             = 100;   // the only move: the next best a pawn or more worse
inline constexpr int ONLY_WINDOW          = 400;   // …in a game not decided yet: the best within 4 pawns, no mate
inline constexpr int SACRIFICE_LEAST      = 150;   // a sacrifice: this much given by the exchange values (the exchange)
inline constexpr int SACRIFICE_KEEP       = 30;    // …its evaluation within this of the best
inline constexpr int PRAISE_DEPTH         = 10;    // the analysis's lines this deep at least to praise a move
inline constexpr int OPENING_FROM         = 6;     // the opening said from this ply, once the catalogue's name holds…
inline constexpr int OPENING_BY           = 20;    // …or from this one whatever it is…
inline constexpr int OPENING_UNTIL        = 30;    // …and never after this one
inline constexpr int64_t REMARK_SEARCH_MS = 3000;  // the analysis engine's search for the praise, while the user thinks

// A remark said: its kind, where (the moves played then, the number of the move it follows and whether it was
// Black's, the user's moves then), its sentences' ids in the phrasebook (none said twice in a game), its text in the
// interface's language.
struct Remark {
    RemarkKind kind = RemarkKind::Mood;
    int ply         = 0;
    int number      = 0;
    bool black      = false;
    int user_moves  = 0;
    std::vector<std::string> phrases;
    std::string text;
    bool operator==(const Remark&) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Remark, kind, ply, number, black, user_moves, phrases, text)

// What a game keeps of its remarks (kept with it in play/current.json): those said; where the engine's evaluation
// stands, by band (−2 at −MOOD_FAR or below, −1, 0, 1, 2 at MOOD_FAR or above, the margin kept), and the band its mood
// last said (its first evaluation's until one is said); the opening said (or its time past); the seed its sentences
// are chosen by.
struct RemarkState {
    std::vector<Remark> said;
    std::optional<int> band;
    std::optional<int> mood;
    bool opening                              = false;
    uint32_t seed                             = 0;
    bool operator==(const RemarkState&) const = default;
};
void to_json(nlohmann::json& j, const RemarkState& s);
void from_json(const nlohmann::json& j, RemarkState& s);

// The band of an evaluation `cp` (centipawns, the engine's side), from the band it stood in: a threshold crossed
// counts once the evaluation is MOOD_MARGIN past it on the way back.
[[nodiscard]] int moodBand(int cp, std::optional<int> band);

// The last remark while it shows under the opponent's name: said fewer than REMARK_SHOWN of the user's moves ago.
[[nodiscard]] const Remark* shownRemark(const RemarkState& state, int user_moves);

// ---------------------------------------------------------------------------
// What a move brings

// A fact of the commentary's detectors a remark may name: its kind, whom it is good for (`engine`: the engine), its
// square ("f5"; empty for one of the whole position), and whether it is new since the user's last move.
enum class RemarkFact {
    Outpost,       // a knight on an outpost
    RookSeventh,   // a rook on its seventh rank
    PassedPawn,    // a passed pawn on its fifth rank or beyond
    KingAttack,    // pieces gathered against the king
    ExposedKing,   // a king laid bare (good for the other side)
    MoreActive,    // more active pieces
    Fork,          // a fork, along the move's line
    Pin,           // a pin, along it
    WinsMaterial,  // material won once the captures settle
    Mate,          // a mate at the end of the line
    Trapped,       // a piece with nowhere to go (good for the other side)
};
struct NamedFact {
    RemarkFact fact = RemarkFact::Outpost;
    bool engine     = false;
    std::string square;
    bool fresh                              = false;
    bool operator==(const NamedFact&) const = default;
};

// The opening the catalogue (the Board's: Lichess's openings, commentary/openings.hpp) names, and what it is like: a
// gambit (by its name; `given`, the pawns the user is down then, the engine's when negative), open (the d- and e-files
// down to two pawns), quiet (a d- or e-pawn locked head to head), unbalanced (1.e4 met by another move than 1…e5, the
// ECO codes B and C00 to C19), a flank opening (ECO A), or none of those.
enum class OpeningStyle { Neutral, Gambit, Open, Quiet, Unbalanced, Flank };
struct OpeningSeen {
    std::string eco, name;  // "C50", "Italian Game: Giuoco Pianissimo"
    OpeningStyle style                        = OpeningStyle::Neutral;
    int given                                 = 0;
    bool operator==(const OpeningSeen&) const = default;
};
// The name a remark says: the family, before the catalogue's colon ("Italian Game"); a gambit by its own name
// ("Zukertort Opening: Tennison Gambit" says "Tennison Gambit").
[[nodiscard]] std::string openingFamily(const std::string& name);
// The opening of the game's first `plies` moves, when it is time to say it: from the usual start only, from
// OPENING_FROM plies once its name held over the last two (the game left the catalogue's lines), from OPENING_BY
// whatever it is, never after OPENING_UNTIL; none otherwise.
[[nodiscard]] std::optional<OpeningSeen> openingSeen(const ReplayGame& game, int plies, bool user_white);

// A good move of the user's: the only one that holds, a sacrifice that works, the tactic the engine left found.
enum class PraiseKind { OnlyMove, Sacrifice, Found };
struct PraiseSeen {
    PraiseKind kind = PraiseKind::OnlyMove;
    std::string san;  // the move, in the interface's piece letters
    std::optional<NamedFact> fact;
    bool operator==(const PraiseSeen&) const = default;
};
// The user's `move` on `before`: found, when it is the winning move of the tactic `left` the engine's move before it
// left (#216); else, by the analysis's lines of `before` (a whole search, MultiPV, the user's scores, PRAISE_DEPTH deep
// at least), a sacrifice that works or the only move that holds. Not a move taking back on the square `previous` took
// on, nor an escape from check with HUNT_ESCAPE_MOVES moves or fewer: anyone plays those. None otherwise.
[[nodiscard]] std::optional<PraiseSeen> praiseSeen(const chess::Board& before, chess::Move move,
                                                   std::optional<chess::Move> previous,
                                                   std::span<const AnalysisLine> lines, const TacticLeft* left);

// What the engine's move threatens the user with: a mate (the commentary's threats), or a piece it could win, the one
// it would win the most with by the exchange values (an undefended piece its whole value, a defended one what it is
// worth more than the piece taking it, THREAT_LEAST at least; undefended first at equal gain), whether it was defended
// before the move. None after a capture (the user's answer takes back, most often) or a check (answered anyway).
inline constexpr int THREAT_LEAST = 200;
struct WarningSeen {
    bool mate              = false;
    chess::PieceType piece = chess::PieceType::KNIGHT;
    std::string square;
    bool defended                             = false;
    bool was_defended                         = false;
    bool operator==(const WarningSeen&) const = default;
};
[[nodiscard]] std::optional<WarningSeen> warningSeen(const chess::Board& before, chess::Move move);

// The facts of the position `now` a mood may name (a knight on an outpost, a rook on the seventh rank, a passed pawn on
// its fifth rank or beyond, an attack on the king, a king laid bare, more active pieces), those not there in `earlier`
// (before the user's last move) first.
[[nodiscard]] std::vector<NamedFact> moodFacts(const chess::Board& now, const chess::Board& earlier,
                                               chess::Color engine);

// The engine's evaluation of its move, its side's, in centipawns: its search's score (a mate ±(HUNT_MATE − its
// moves)), else its win, draw and loss (Maia's value head) as the centipawns Lichess's win percentage gives them.
[[nodiscard]] std::optional<int> remarkCp(const std::optional<fastchess::Score>& score,
                                          const std::optional<std::array<int64_t, 3>>& wdl);

// ---------------------------------------------------------------------------
// Whether a remark comes, and which

// A moment of the game, after a move: the game's settings (the remarks asked for, a counted game, a game on Lichess
// going on, hints allowed), where it is, the user's clock (none without one), a tactic the engine's move just left,
// and what the move brings.
struct RemarkMoment {
    bool on         = false;
    bool counted    = false;
    bool online     = false;
    bool hints      = false;
    bool after_user = false;  // after the user's move; else after the engine's
    int ply         = 0;      // the moves played, that one included
    int number      = 0;      // the number of that move
    bool black      = false;  // that move Black's
    int user_moves  = 0;      // the user's moves played
    std::optional<int64_t> user_clock_ms;
    bool tactic_pending = false;
    std::optional<PraiseSeen> praise;
    std::optional<WarningSeen> warning;
    std::optional<OpeningSeen> opening;
    std::optional<int> engine_cp;
    std::vector<NamedFact> facts;
};
// The remark that comes at that moment, kept in `state`; none when none does. The mood follows the evaluation
// whether a remark comes or not.
[[nodiscard]] std::optional<Remark> remarkFor(const RemarkMoment& moment, RemarkState& state);

// The game as the remarks read it.
struct RemarkGame {
    bool on         = false;
    bool counted    = false;
    bool online     = false;
    bool hints      = false;
    bool user_white = true;
    bool chess960   = false;
    bool from_start = false;  // from the usual start without a handicap: its opening can be named
};
// The moment after the move `index` of `game` (from 0): the user's move praised by `lines` (the analysis's of the
// position before it, a whole search; empty without one) or as the tactic found; the engine's, its evaluation
// (`engine_cp`, by move, the engine's side; none where it has none), what it threatens, the opening, the position's
// facts. `tactics`: those the engine left so far (#216); `user_clock_ms`, the user's clock now.
[[nodiscard]] RemarkMoment remarkMoment(const RemarkGame& rg, const ReplayGame& game, int index,
                                        std::span<const std::optional<int>> engine_cp,
                                        std::span<const AnalysisLine> lines, std::span<const TacticLeft> tactics,
                                        std::optional<int64_t> user_clock_ms);

// ---------------------------------------------------------------------------
// The phrasebook

// A sentence: its id (said once a game), its slot (what it says: "mood.worse", "warning.knight.alone"…), its English
// (translated where it is said; "{}" the opening's name, the move, or the square).
struct RemarkPhrase {
    const char* id;
    const char* slot;
    const char* english;
};
[[nodiscard]] std::span<const RemarkPhrase> remarkPhrases();

}  // namespace fcg
