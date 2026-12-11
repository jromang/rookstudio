#pragma once

// A guided visit's wrong answers made exercises of the user's own (#94): apart from visit.hpp, which app.hpp includes,
// so that the mistakes' state (mistakes.hpp) changes without recompiling what includes App (#107).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <study/fsrs.hpp>

#include "game_analysis.hpp"
#include "mistakes.hpp"
#include "pgn_store.hpp"

namespace fcg {

// The card a wrong answer becomes: an exercise of the position before the game's move `ply` (the game's move leading to
// position `ply`), the review's best move to find, as the exercises of the user's mistakes are; marked a visit's, kept
// whatever the scans of the user's games find. None when the review does not name a legal best move there.
[[nodiscard]] std::optional<MistakeExercise> visitExercise(const ReplayGame& game, const GameReview& review,
                                                           std::size_t ply);

// Puts it in the record as a card of the day's queue: graded Again now, back within the day; an exercise of the same
// position already there keeps its own and its card gets the grade.
void addVisitCard(MistakeRecord& record, MistakeExercise exercise, int64_t now,
                  const study::fsrs::Scheduler& scheduler);

// A move missed while guessing a game's moves (#210, mockup M27, Guess), worth nothing in the end (shown with Space,
// or a second try that failed), comes back in the day's review as a guided visit's wrong answer does: the exercise of
// the position before the game's move `ply`, that move to find (or one the engine finds as good, at `movetime_ms` of
// `engine`), the user's guess as the move played, `line` the engine's answer to it; `game_cp`, `guess_cp` their scores
// for the side that played. Marked a visit's, so the scans of the user's games keep it. None for a Chess960 game, nor
// a guess that is the game's move or not legal there.
[[nodiscard]] std::optional<MistakeExercise> guessExercise(const ReplayGame& game, bool chess960, std::size_t ply,
                                                           const std::string& guess,
                                                           const std::vector<std::string>& line, int game_cp,
                                                           int guess_cp, const std::string& engine,
                                                           int64_t movetime_ms);
// Its card put in the record, graded Again, back within the day: false, the record unchanged, when its position has a
// card already (the same move of the same game missed again, or a mistake of the user's there): one card a move.
bool addGuessCard(MistakeRecord& record, MistakeExercise exercise, int64_t now,
                  const study::fsrs::Scheduler& scheduler);

// A tactic an engine left on purpose and the user missed (#216, tactics_left.hpp) comes back in the day's review the
// same way: the exercise of the position after the engine's move, the winning move to find (or one the analysis engine
// `engine` finds as good, at TACTICS_NODES), the user's reply as the move played (empty when the game ended there).
// Put in the record with addGuessCard(). None for a tactic found, in a Chess960 game, or one the game does not play.
struct TacticOutcome;
[[nodiscard]] std::optional<MistakeExercise> tacticExercise(const ReplayGame& game, bool chess960,
                                                            const TacticOutcome& outcome, const std::string& engine);

}  // namespace fcg
