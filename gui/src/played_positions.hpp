#pragma once

// The positions played with a goal that come back in the day's review (#208, mockup M27, Position and Main): each
// position before a mistake or a blunder of the user's in a position played against the engine becomes a card, one a
// position, kept in the profile's play/positions.json with its FSRS memory; on its day, it is played again from there
// against the engine with the same goal over GOAL_REVIEW_MOVES moves (the game against an engine of the Play page,
// view_play.cpp), and graded by how that went. A kind of training of the Training page's (training_kind.hpp) without
// a part of its own: its card "Play a position" on the Today part, after the guessing's, leads to the Play page's sheet
// with the Board's position; its cards come after the courses' in the day's review ("1 moment of a played position").
//
// What it needs of the program around it, it asks of its context (PlayedPositionsContext, app_context.hpp): App's, or
// a test's.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

#include <study/fsrs.hpp>

#include "app_context.hpp"
#include "position_goal.hpp"
#include "training_kind.hpp"

namespace fcg {

// A position of the day's review: where the user went wrong, with the goal they played for.
struct PositionCard {
    std::string fen;       // before the move: the card's key
    bool white    = true;  // the user's side, to move there
    PlayGoal goal = PlayGoal::Keep;
    std::string move;     // the move played, UCI
    std::string best;     // the engine's best there, UCI
    double loss     = 0;  // pawns, against the best
    int cp          = 0;  // the best move's evaluation, the user's point of view: the start of the game played again
    MoveGrade grade = MoveGrade::Mistake;
    std::string said;  // "11.Be3 (−1.35), the best 11.O-O-O", as the end and the review say it
    int64_t at = 0;    // when it was made
    study::fsrs::Card card;
    bool operator==(const PositionCard&) const = default;
};

// The cards a game makes: one for each of the user's moves graded a mistake or a blunder, the position before it, made
// due at once (FSRS's first step, graded Again), as the other kinds' missed questions are.
[[nodiscard]] std::vector<PositionCard> cardsOfGame(std::span<const GradedMove> moves, bool white, PlayGoal goal,
                                                    int64_t now, const study::fsrs::Scheduler& scheduler);
// How a card played again is graded: the goal reached without a mistake, a blunder nor a hint Good; reached otherwise
// Hard; not reached Again.
[[nodiscard]] study::fsrs::Rating playedRating(GoalState state, const GradeCounts& counts, int hints);

// The profile's cards, in play/positions.json.
class PositionCards {
   public:
    explicit PositionCards(std::filesystem::path folder) : folder_(std::move(folder)) {}

    [[nodiscard]] const std::vector<PositionCard>& all();
    [[nodiscard]] const PositionCard* find(const std::string& fen);
    // Kept, those whose position has a card already left out (the first one stays): how many were added.
    int add(std::span<const PositionCard> cards);
    // A card played again, graded at `now`.
    bool grade(const std::string& fen, study::fsrs::Rating rating, int64_t now,
               const study::fsrs::Scheduler& scheduler);
    // The cards due by `limit` (seconds since the epoch), the longest overdue first.
    [[nodiscard]] std::vector<const PositionCard*> due(int64_t limit);
    [[nodiscard]] std::size_t dueCount(int64_t limit);

   private:
    void load();
    bool save();

    std::filesystem::path folder_;
    std::optional<std::vector<PositionCard>> cards_;
};

class PlayedPositionsPage final : public TrainingKind {
   public:
    explicit PlayedPositionsPage(PlayedPositionsContext& app);

    [[nodiscard]] PositionCards& cards() { return cards_; }
    // A game with a goal ended: its mistakes made cards (how many), and the card it played again graded.
    int gameEnded(std::span<const GradedMove> moves, bool white, PlayGoal goal);
    void cardPlayed(const std::string& fen, GoalState state, const GradeCounts& counts, int hints);

    // The Today part's card "Play a position", after the guessing's (TrainingKind).
    [[nodiscard]] std::optional<TrainingPart> cardsAfter() const override { return TrainingPart::GuessMoves; }
    void drawTodayCards(TodayCards& cards) override;
    // The day's review: the cards due, one step each (a game each), after the courses.
    [[nodiscard]] std::optional<ReviewKind> reviewKind() const override { return ReviewKind::Played; }
    [[nodiscard]] ReviewCount reviewCount() override;
    [[nodiscard]] std::vector<std::size_t> reviewSteps() override;
    bool startReviewStep(std::size_t step) override;
    [[nodiscard]] std::string reviewNextLabel(std::size_t step) override;
    [[nodiscard]] std::string dueWords(std::size_t n) const override;
    // Its --focus word: played-review, the day's review of the played positions alone.
    void addFocusWords(FocusWords& words, const std::string& word) override;

    // Never a session of the Board's: its games are the Play page's (BoardSession, TrainingKind).
    [[nodiscard]] bool onBoard() const override { return false; }
    void drawHomeLine() override {}
    void sessionMove(chess::Move) override {}
    void drawSessionPage() override {}
    void sessionDropped() override {}
    void closeSession(bool) override {}
    [[nodiscard]] bool hidesAids() const override { return false; }
    [[nodiscard]] bool keptAside() const override { return false; }
    [[nodiscard]] const char* guideTopic() const override;

   private:
    PlayedPositionsContext& app_;
    PositionCards cards_;
    std::set<std::string> reviewed_;  // the cards played in the day's review under way
};

}  // namespace fcg
