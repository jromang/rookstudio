#pragma once

// The rules a game against an engine is played by (#215, mockup M28, boards Main and Variants, points 7, 8 and 11),
// without ImGui: the Play page's "The rules" chips (chess, Chess960 and Lichess's seven variants), the engines that
// play them (their UCI_Variant, or UCI_Chess960, as their handshake named them), what each set of rules turns off and
// why (one function a gate, greyed with its reason, never hidden), Chess960's start by its number, and the pawn games
// of "From", played under chess's rules.
//
// A variant's game is played by the game loop on the variant's own board (board_game.hpp): the engine is told the
// variant, nothing of chess's (Maia, the books, the goal, the hints, the warning, the remarks, the rating) meets it.

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <study/variant.hpp>

#include "engine_catalogue.hpp"
#include "engine_play.hpp"
#include "model.hpp"

namespace fcg {

// The rules the Play page offers, in the order of their chips: chess, Chess960, then Lichess's seven.
[[nodiscard]] std::span<const study::Variant> playRules();
// A chip's words: "Chess", "Chess960", "Three-check"…; at the cursor, Lichess's name and the rule.
[[nodiscard]] std::string rulesLabel(study::Variant rules);
[[nodiscard]] std::string rulesTip(study::Variant rules);

// Whether an engine plays a game of `rules`: chess, any; Chess960, one that names UCI_Chess960; a variant, one whose
// UCI_Variant lists it (as Fairy-Stockfish names it, uciVariantName()).
[[nodiscard]] bool enginePlays(const EngineEntry& engine, study::Variant rules);
// Why an engine that does not is greyed: "Gaia 4.5.1 plays chess and Chess960 only", "X plays chess only", "X does not
// play crazyhouse: its UCI_Variant setting does not offer it"; empty when it plays them.
[[nodiscard]] std::string enginePlaysText(const EngineEntry& engine, study::Variant rules);

// The gates: why `rules` turn something of the Play page off, said at the cursor of what is greyed; empty when it
// stays. A variant turns off what is chess's: the ways of playing but "An engine" (Maia learnt chess, the practical
// chances and the tactics left weigh chess positions), the engine's openings (books and databases hold chess), the
// goal, the handicap, the hints and the warning (the analysis engine judges chess), the opponent's remarks (chess's
// facts), "Count this game" (play_rating.hpp says it). Chess960 turns off what does not work there: Maia (it learnt
// from standard games), the openings (none for a shuffled start), the goal and the handicap; its hints, warning,
// practical chances, tactics left and remarks work on its positions.
[[nodiscard]] std::string wayOff(study::Variant rules, PlayWay way);
[[nodiscard]] std::string openingsOff(study::Variant rules);
[[nodiscard]] std::string goalOff(study::Variant rules);
[[nodiscard]] std::string handicapOff(study::Variant rules);
[[nodiscard]] std::string hintsOff(study::Variant rules);  // the ladder of hints and the warning before a losing move
[[nodiscard]] std::string remarksOff(study::Variant rules);
// A pawn game of "From" is chess: under other rules, greyed.
[[nodiscard]] std::string pawnGamesOff(study::Variant rules);
// The Board's position for these rules: a variant's game on the Board for its variant only, a chess position for
// chess and Chess960 (a Chess960 one for Chess960 too); why not otherwise.
[[nodiscard]] std::string boardPositionOff(study::Variant rules, study::Variant board_variant);

// What `rules` make of the settings of a game about to start: the ways, the openings, the goal, the handicap, the
// hints, the warning and the remarks they turn off, turned off (the Play page keeps the user's choice for chess).
void applyRules(PlaySettings& settings);

// The engine of `library` that plays the rules chosen: for a variant, the one last chosen for variants
// (`variant_engine`), else the chess one (`engine`), else the first that plays it; for chess and Chess960, the chess
// one when it plays them, else the first that does. None when none does.
[[nodiscard]] const EngineEntry* rulesEngine(const PlaySettings& settings, const std::vector<EngineEntry>& library);
// The Play page's choice as the rules show it, never saved so: the way of playing in effect ("An engine" where the
// rules turn the chosen one off) and the opponent that plays them.
[[nodiscard]] PlaySettings playView(const PlaySettings& saved, const std::vector<EngineEntry>& library);
// What the page changed of that view, `shown` as it was drawn from `saved` and `edited` after the user's gestures,
// written into `saved`: each field the user changed, the others as saved (another part of the program may have
// changed them meanwhile). The way and the opponent in effect stay unsaved; an opponent chosen under a variant goes to
// `variant_engine`, so that chess's choice is found as it was on going back to chess.
void keepPlayChoice(PlaySettings& saved, const PlaySettings& shown, const PlaySettings& edited);

// Chess960's start: position `number` (0 to 959, Scharnagl's numbering, 518 the usual one), or, -1, `drawn`.
[[nodiscard]] int chess960Number(int number, int drawn);
// "Chess960 · position 518", "Chess960 · a position at random".
[[nodiscard]] std::string chess960Text(int number);

// The pawn games of "From" (point 11): kings and pawns from the start's ranks, chess's rules, against any engine.
struct PawnGame {
    const char* id;    // kept in play.json
    const char* name;  // N_(): "Eight pawns against eight"
    const char* fen;
};
[[nodiscard]] std::span<const PawnGame> pawnGames();
[[nodiscard]] const PawnGame* pawnGame(std::string_view id);

// The start a game from "the start position" has under `rules`: chess's, Chess960's numbered one, the variant's own.
[[nodiscard]] std::string rulesStartFen(study::Variant rules, int chess960_number);

// The catalogue's engine that plays `rules` (its "variants"), for the offer in place of the Play page and the Board's
// analysis; none for chess and Chess960, or when none does.
[[nodiscard]] const catalogue::Engine* catalogueEngineFor(const catalogue::Catalogue& catalogue, study::Variant rules);
// The offer's words: "Fairy-Stockfish plays three-check: download it (2.3 MB, GPL-3.0)?"; the size of the file this
// machine would take, when known (0: left out). On a system its catalogue entry has no file for (macOS), that it
// publishes none and one the user has can be added by hand.
[[nodiscard]] std::string variantOfferText(const catalogue::Engine& engine, study::Variant rules, uint64_t bytes,
                                           bool platform);
// What the engine picker says of a catalogue engine of the variants without a build for this system (point 7:
// Fairy-Stockfish on macOS): one the user has can be added by hand.
[[nodiscard]] std::string noBuildText(const catalogue::Engine& engine);

}  // namespace fcg
