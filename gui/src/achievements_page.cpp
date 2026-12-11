// The achievements (#213, mockup M27, Achievements and Main): the Training page's part, the Today part's card, the Home
// page's line, their commands and --focus words; counted in the background (achievements.hpp).

#include "achievements_page.hpp"

#include <algorithm>
#include <ctime>
#include <exception>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// A tooltip for the item just drawn, its lines wrapped.
void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// The medals' colours, the mockup's, the same in both themes.
ImU32 medalColour(int level) {
    switch (level) {
        case 1:
            return IM_COL32(0x9a, 0x5f, 0x2e, 255);  // bronze
        case 2:
            return IM_COL32(0x66, 0x70, 0x7b, 255);  // silver
        default:
            return IM_COL32(0xd4, 0xac, 0x2b, 255);  // gold
    }
}

// A medal's dot on the line, centred on a text line (`height` 0), or on a frame's height for a line aligned to the
// frames (AlignTextToFramePadding()).
void dot(int level, float height = 0) {
    const float d = px(12);
    const float h = height > 0 ? height : ImGui::GetTextLineHeight();
    const auto at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(d, h));
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(at.x + d * 0.5f, at.y + h * 0.5f), d * 0.5f, medalColour(level));
}

// A medal: its threshold in a pill, filled with its colour when earned, an outline otherwise.
void medal(int level, const std::string& text, bool earned) {
    const auto size = ImGui::CalcTextSize(text.c_str());
    const float w   = std::max(px(52), size.x + px(14));
    const float h   = ImGui::GetTextLineHeight() + px(6);
    const auto at   = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    auto* dl = ImGui::GetWindowDrawList();
    const ImVec2 to(at.x + w, at.y + h);
    ImU32 ink = 0;
    if (earned) {
        dl->AddRectFilled(at, to, medalColour(level), h * 0.5f);
        ink = level == 3 ? IM_COL32(0x1f, 0x23, 0x29, 255) : IM_COL32(255, 255, 255, 255);
    } else {
        dl->AddRectFilled(at, to, ImGui::GetColorU32(ImGuiCol_WindowBg), h * 0.5f);
        dl->AddRect(at, to, ImGui::GetColorU32(ImGuiCol_Border), h * 0.5f);
        ink = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    }
    dl->AddText(ImVec2(at.x + (w - size.x) * 0.5f, at.y + (h - size.y) * 0.5f), ink, text.c_str());
}

// The way to the next level: a bar, a sliver at least while the gold is not reached.
void bar(double share) {
    const float w = px(120), h = px(8);
    const float line = ImGui::GetTextLineHeight();
    const auto at    = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, line));
    auto* dl      = ImGui::GetWindowDrawList();
    const float y = at.y + (line - h) * 0.5f;
    dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + w, y + h), ImGui::GetColorU32(ImGuiCol_FrameBg), h * 0.5f);
    const float shown = share >= 1.0 ? 1.0f : std::max(0.04f, static_cast<float>(share));
    dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + w * shown, y + h), ui::ACCENT, h * 0.5f);
}

// When a level was earned, as one says it: "today", "yesterday" by the training day, else the day.
std::string whenText(int64_t at, int64_t now) {
    const int days = trainingDayNumber(now) - trainingDayNumber(at);
    if (days <= 0) return TR("today");
    if (days == 1) return TR("yesterday");
    return ui::dayText(static_cast<std::time_t>(at));
}

}  // namespace

AchievementsPage::AchievementsPage(AchievementsContext& app) : app_(app), job_(app.jobs()) {}

AchievementsPage::~AchievementsPage() = default;

const char* AchievementsPage::guideTopic() const { return guide::topics::Achievements; }

// ---------------------------------------------------------------------------
// The count, what is kept

AchievementState& AchievementsPage::kept() {
    if (!state_) state_ = readAchievementState(app_.profileDir());
    return *state_;
}

void AchievementsPage::save() {
    if (app_.scripted() || !state_) return;  // a run for screenshots leaves the profile as it was
    if (!writeAchievementState(app_.profileDir(), *state_))
        Console::instance().add(
            trf("The achievements could not be kept in {}", (app_.profileDir() / "achievements.json").string()), true);
}

void AchievementsPage::poll() {
    auto& state = kept();
    if (job_.ready()) {
        try {
            auto figures     = job_.take();
            const auto now   = app_.now();
            const bool first = !state.counted;
            bool changed     = settleDays(state, figures, trainingDayNumber(now));
            changed          = !earnLevels(state, figures, now).empty() || changed || first;
            figures_         = std::move(figures);
            if (changed) save();
        } catch (const std::exception& e) {
            Console::instance().add(trf("The achievements could not be counted: {}", e.what()), true);
        }
    }
    // Counted again each time the Training page or Home comes into sight: what a session just answered is there.
    const int sight = app_.trainingShown() ? 1 : app_.homePageShown() ? 2 : 0;
    if (sight != 0 && sight != sight_) recount_ = true;
    sight_ = sight;
    if (recount_ && !job_.running()) {
        recount_ = false;
        job_.start([profile = app_.profileDir()](Job<AchievementFigures>::State& task) {
            return countAchievements(profile, &task.cancel);
        });
    }
}

void AchievementsPage::setHidden(bool hidden) {
    kept().hidden = hidden;
    save();
}

std::optional<EarnedLevel> AchievementsPage::homeLevel() const {
    if (!state_ || state_->hidden) return std::nullopt;
    if (pretend_) {
        // achievements-home: the last level earned, given back or not, as if earned today.
        const EarnedLevel* last = nullptr;
        for (const auto& e : state_->earned)
            if (achievementOf(e.key) && (!last || e.at > last->at || (e.at == last->at && e.level >= last->level)))
                last = &e;
        if (!last) return std::nullopt;
        auto out  = *last;
        out.at    = app_.now();
        out.back  = false;
        out.shown = false;
        return out;
    }
    return newToday(*state_, app_.now());
}

bool AchievementsPage::homeNews() {
    if (app_.liveGameOn()) return false;  // nothing new on Home during a live game (R17); it waits for its end
    return homeLevel().has_value();
}

void AchievementsPage::homeLineClicked() {
    if (pretend_)
        pretend_ = false;
    else if (state_ && markShown(*state_, app_.now()))
        save();
    app_.showTrainingPage(TrainingPart::Achievements);
}

// ---------------------------------------------------------------------------
// The Training page's part

TrainingKind::Part AchievementsPage::part() const {
    return {TrainingPart::Achievements, TR("Achievements"), "achievements", guide::topics::Achievements};
}

void AchievementsPage::drawRow(const AchievementInfo& info) {
    const auto& f    = *figures_;
    const int value  = achievementValue(f, info.id);
    const int earned = state_->level(info.id);
    const auto now   = app_.now();
    const ui::Id id(info.key);
    ImGui::TableNextRow();
    // The achievement and what it counts.
    ImGui::TableNextColumn();
    ImGui::BeginGroup();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR(info.name));
    ImGui::PopFont();
    ImGui::SameLine(0, px(5));
    ImGui::TextDisabled("· %s", TR(info.what));
    ImGui::EndGroup();
    tip(TR(info.tip));
    // Its three levels, earned or not.
    ImGui::TableNextColumn();
    for (int level = 1; level <= LEVELS; ++level) {
        if (level > 1) ImGui::SameLine(0, px(8));
        const int threshold = info.thresholds[static_cast<std::size_t>(level - 1)];
        const auto* e       = state_->find(info.id, level);
        medal(level, ui::exactCount(static_cast<uint64_t>(threshold)), e != nullptr);
        const auto goal = trf("{}, {}", TR(levelName(level)), levelGoal(info.id, threshold));
        tip(!e        ? trf("Not yet: {}", goal)
            : e->back ? trf("Given at the first count, {}: {}", whenText(e->at, now), goal)
                      : trf("Earned {}: {}", whenText(e->at, now), goal));
    }
    // Where the user stands: the way to the next level, in words.
    ImGui::TableNextColumn();
    const int level = std::max(levelOf(info.id, value), earned);
    bar(level >= LEVELS ? 1.0 : levelOf(info.id, value) < level ? 0.0 : levelShare(info.id, value));
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", standingText(info.id, f, earned).c_str());
}

void AchievementsPage::drawPart() {
    const ui::TopicRegion topic(guide::topics::Achievements);
    if (!state_ || !figures_) {
        ui::wrapped(TR("Counting what your training records hold…"), true);
        return;
    }
    const auto& s = *state_;
    const ui::Tinted card("##achievements", ui::ACCENT);
    // The levels earned, of each medal; hide them, or show them again.
    const auto counts = levelCounts(s);
    ImGui::AlignTextToFramePadding();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.15f);
    ImGui::TextUnformatted(trn("{} achievement of {}", "{} achievements of {}", static_cast<uint64_t>(counts.total()),
                               counts.total(), ACHIEVEMENTS * LEVELS)
                               .c_str());
    ImGui::PopFont();
    tip(
        TR("Eleven milestones of your training, three levels each: bronze, silver and gold, each a figure to aim "
           "at. Other programs call these badges."));
    for (int level = 1; level <= LEVELS; ++level) {
        ImGui::SameLine(0, px(16));
        dot(level, ImGui::GetFrameHeight());
        ImGui::SameLine(0, px(5));
        const int n         = level == 1 ? counts.bronze : level == 2 ? counts.silver : counts.gold;
        const char* counted = level == 1 ? N_("bronze {}") : level == 2 ? N_("silver {}") : N_("gold {}");
        ImGui::TextUnformatted(trf(counted, n).c_str());
    }
    const char* label = s.hidden ? TR("Show the achievements") : TR("Hide the achievements");
    const float width = ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2;
    ImGui::SameLine();
    if (const float room = ImGui::GetContentRegionAvail().x; room > width)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + room - width);
    if (ImGui::Button(label)) setHidden(!s.hidden);
    tip(s.hidden ? TR("They show on the Home page and on the Today card again.")
                 : TR("They no longer show on the Home page nor on the Today card; nothing is lost: they are still "
                      "counted, and this part stays to show them again."));
    if (s.hidden) {
        ImGui::Dummy(ImVec2(0, px(2)));
        const ui::Card note("##achievements_hidden");
        ui::wrapped(TR("The achievements no longer show on the Home page nor on the Today card; this part stays, to "
                       "show them again. They are still counted."),
                    true);
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    // One row each: the achievement and what it counts, its medals, where the user stands.
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(px(7), px(4)));
    if (const ui::Table table("##achievements_table", 3, ImGuiTableFlags_SizingStretchProp); table) {
        ImGui::TableSetupColumn(TR("Achievement"), ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableSetupColumn(TR("Bronze · silver · gold"), ImGuiTableColumnFlags_WidthFixed, px(210));
        ImGui::TableSetupColumn(TR("Where you stand"), ImGuiTableColumnFlags_WidthStretch, 1.3f);
        ImGui::TableNextRow();
        for (int c = 0; c < 3; ++c) {
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", ImGui::TableGetColumnName(c));
        }
        for (const auto& info : achievementCatalogue()) drawRow(info);
    }
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::wrapped(TR("Everything is counted on your computer, from the records your training already keeps (puzzles, "
                   "Woodpecker, endgames, cards, reviews, games guessed, courses, calculation); nothing leaves it, and "
                   "no account is needed. At the first count, what was already earned is given at once, without an "
                   "announcement. Kept in the profile's achievements.json."),
                true);
}

// ---------------------------------------------------------------------------
// The Today part's card

void AchievementsPage::drawTodayStrip() {
    if (!state_ || !figures_ || state_->hidden) return;
    const auto& s  = *state_;
    const auto now = app_.now();
    const ui::TopicRegion topic(guide::topics::Achievements);
    ImGui::Dummy(ImVec2(0, px(4)));
    const ui::Tinted card("##achievements_today", ui::ACCENT, ui::Tint{0.08f, 0.55f, false, ImVec2(16, 12)});
    const auto start = ImGui::GetCursorScreenPos();
    {
        const ui::StyleColor accent(ImGuiCol_Text, ui::ACCENT);
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("Achievements"));
        ImGui::PopFont();
    }
    // The last level earned (those given at the first count are no news), the nearest, all of them.
    if (const auto* last = lastEarned(s)) {
        ImGui::SameLine(0, px(18));
        dot(last->level);
        ImGui::SameLine(0, px(6));
        ImGui::TextUnformatted(fmt::format("{} · {}", earnedText(*last), whenText(last->at, now)).c_str());
    } else if (s.earned.empty()) {
        ImGui::SameLine(0, px(18));
        ImGui::TextDisabled("%s", TR("none earned yet"));
    }
    if (const auto closest = nearestLevel(*figures_, s)) {
        const auto& info = achievementInfo(closest->id);
        const auto text  = trf("the nearest: {}, {} · {}/{}", TR(info.name), TR(levelName(closest->level)),
                               ui::exactCount(static_cast<uint64_t>(std::max(0, closest->value))),
                               ui::exactCount(static_cast<uint64_t>(closest->threshold)));
        ui::sameLineOrWrap(ImGui::CalcTextSize(text.c_str()).x, px(18));
        ImGui::TextDisabled("%s", text.c_str());
    }
    const auto all = trf("{} of {} · all the achievements", levelCounts(s).total(), ACHIEVEMENTS * LEVELS);
    const float w  = ImGui::CalcTextSize(all.c_str()).x;
    ui::sameLineOrWrap(w, px(18));
    if (const float room = ImGui::GetContentRegionAvail().x; room > w)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + room - w);
    {
        const ui::StyleColor accent(ImGuiCol_Text, ui::ACCENT);
        ImGui::TextUnformatted(all.c_str());
    }
    // The whole card leads to the part.
    const auto end = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(start);
    if (ImGui::InvisibleButton("##achievements_go",
                               ImVec2(std::max(1.0f, ImGui::GetContentRegionAvail().x),
                                      std::max(1.0f, end.y - start.y - ImGui::GetStyle().ItemSpacing.y))))
        app_.showTrainingPage(TrainingPart::Achievements);
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    tip(TR("Every achievement, its medals and where you stand. Other programs call these badges."));
}

// ---------------------------------------------------------------------------
// The Home page's line

void AchievementsPage::drawHomeNews() {
    const auto level = homeLevel();
    if (!level) return;
    const std::size_t more = pretend_ ? 0 : newTodayCount(*state_, app_.now());
    auto text              = newAchievementText(*level);
    if (more > 1) text += " · " + trf("and {} more", more - 1);
    // On a pale band of the accent, as news, a little apart from the lines above.
    ImGui::Dummy(ImVec2(0, px(2)));
    {
        const auto at = ImGui::GetCursorScreenPos();
        const float w = px(12) + px(6) + ImGui::CalcTextSize(text.c_str()).x;
        const float h = ImGui::GetTextLineHeight();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(at.x - px(8), at.y - px(4)),
                                                  ImVec2(at.x + w + px(8), at.y + h + px(4)),
                                                  ui::mix(ui::CARD_BG, ui::ACCENT, 0.12f), px(6));
    }
    dot(level->level);
    ImGui::SameLine(0, px(6));
    bool clicked = false;
    {
        const ui::StyleColor accent(ImGuiCol_Text, ui::ACCENT);
        clicked = ImGui::Selectable(fmt::format("{}###achievement_new", text).c_str(), false, 0,
                                    ImVec2(ImGui::CalcTextSize(text.c_str()).x, 0));
    }
    tip(
        TR("Said once, today: a click shows all the achievements and the line goes; it goes tomorrow anyway. No "
           "sound, no window."));
    ui::topic(guide::topics::Achievements);
    ImGui::Dummy(ImVec2(0, px(2)));
    if (clicked) homeLineClicked();
}

// ---------------------------------------------------------------------------
// The palette, the focus words

void AchievementsPage::addCommands(const PaletteAdd& add, const std::string& training_view) {
    add(TR("Achievements"), training_view, [this] { app_.showTrainingPage(TrainingPart::Achievements); });
    add(kept().hidden ? TR("Show the achievements") : TR("Hide the achievements"), TR("Training"), [this] {
        setHidden(!kept().hidden);
        app_.showTrainingPage(TrainingPart::Achievements);  // what changed, said in their part
    });
}

void AchievementsPage::addFocusWords(FocusWords& words, const std::string&) {
    words.on({"achievements-hidden"}, [&] {
        kept().hidden = true;  // not kept: a word for the captures
        app_.showTrainingPage(TrainingPart::Achievements);
    });
    words.on({"achievements-home"}, [&] {
        pretend_ = true;
        app_.showHomePage();
    });
}

}  // namespace fcg
