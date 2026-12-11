#pragma once

// The achievements (#213, mockup M27, Achievements and Main; point 22 of its decisions), a kind of training of the
// Training page's (training_kind.hpp) without a session of its own: its part, last in the page's title ("12
// achievements of 33", the medals of each, where the user stands, "Hide the achievements"), its card under the Today
// part's (the last level earned, the nearest, "all the achievements"), its line on the Home page's "In progress" the
// day a level is earned ("New achievement: Endgames mastered, silver (12 without a fault)", gone once clicked or the
// next day; no sound, no window), its commands (Ctrl+K "Achievements", "Hide the achievements" or "Show the
// achievements") and --focus words.
//
// The figures are counted in the background (achievements.hpp: every record of the training read), at the first frame
// and each time the Training page or the Home page comes into sight; what they reach is earned then, and kept in the
// profile's achievements.json (not by a run for screenshots). Hidden, they show neither on Home nor on the Today part,
// and are still counted; the part stays, to show them again. Nothing new shows during a live game on Lichess (R17).

#include <cstdint>
#include <optional>
#include <string>

#include "achievements.hpp"
#include "app_context.hpp"
#include "jobs.hpp"
#include "training_kind.hpp"

namespace fcg {

class AchievementsPage final : public TrainingKind {
   public:
    explicit AchievementsPage(AchievementsContext& app);
    ~AchievementsPage() override;
    AchievementsPage(const AchievementsPage&)            = delete;
    AchievementsPage& operator=(const AchievementsPage&) = delete;

    // Once a frame: achievements.json read at the first; a count started at the first frame and each time the Training
    // page or Home comes into sight; a count's figures taken when it ends, the levels they reach earned and kept.
    void poll();
    // A count asked for now (the next poll() starts it once none runs).
    void recount() { recount_ = true; }

    // What it knows: the state kept (none before the first poll()), the figures of the last count (none before its
    // end); a count running, or ended and not taken by poll() yet.
    [[nodiscard]] const AchievementState* state() const { return state_ ? &*state_ : nullptr; }
    [[nodiscard]] const std::optional<AchievementFigures>& figures() const { return figures_; }
    [[nodiscard]] bool counting() const { return !job_.idle(); }
    // Hidden or shown again (kept); Home's line clicked (its levels shown, the part shown).
    void setHidden(bool hidden);
    void homeLineClicked();

    // The Training page's part, last (TrainingKind).
    [[nodiscard]] Part part() const override;
    void drawPart() override;
    void drawTodayStrip() override;
    void addCommands(const PaletteAdd& add, const std::string& training_view) override;
    // Its --focus words: achievements-hidden (the part, hidden, nothing kept), achievements-home (the Home page, its
    // line of the last level earned as if earned today, nothing kept). training-achievements is the page's.
    void addFocusWords(FocusWords& words, const std::string& word) override;
    // Home's line: a level earned today, not hidden, no live game on Lichess.
    [[nodiscard]] bool homeNews() override;
    void drawHomeNews() override;

    // Never a session of the Board's (BoardSession, TrainingKind).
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
    // The state kept, read at the first need.
    AchievementState& kept();
    void save();
    // Home's line: the level it says (the last earned, as if today, for achievements-home), how many more with it.
    [[nodiscard]] std::optional<EarnedLevel> homeLevel() const;
    void drawRow(const AchievementInfo& info);

    AchievementsContext& app_;
    std::optional<AchievementState> state_;
    std::optional<AchievementFigures> figures_;
    Job<AchievementFigures> job_;
    bool recount_ = true;   // a count wanted: the first, then each time the pages come into sight
    int sight_    = 0;      // the page shown at the last poll(): 1 the Training page, 2 Home, 0 another
    bool pretend_ = false;  // achievements-home: the last level earned shown on Home as if earned today
};

}  // namespace fcg
