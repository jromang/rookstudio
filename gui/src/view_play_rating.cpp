// The user's rating against engines (#217, mockup M28, Rating and Main; play_rating.hpp): the Play page's card above
// Play (the rating, "The history ›", "Count this game" and why a game would not count), "At your level" on the
// strength card, the history opened in place (the chart, the last counted games, what counts, the scale), the end of a
// counted game, Home's card, and a counted game's games opened on the Board.

#include <algorithm>
#include <cmath>
#include <ctime>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <study/import.hpp>
#include <study/imported_game.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "databases.hpp"
#include "engine_play.hpp"
#include "game_analysis.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "maia_play.hpp"
#include "play_rating.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::beginTinted;
using ui::chip;
using ui::endTinted;
using ui::primaryButton;
using ui::wrapped;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void heading(const char* text) {
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

// What the rating's figure says when hovered (point 16): the scales differ.
const char* scaleText() {
    return TR(
        "Glicko-2, as your puzzle rating, “±” says how sure it is. The opponent counts for its declared strength: an "
        "engine set to 1500 is not a player of 1500 (its scale is its authors', measured against other "
        "engines). So this rating reads “against engines”, apart from Lichess and the puzzles, on this computer "
        "only. Maia-3 counts for its strength measured against an engine set by its Elo, not for the rating it is "
        "given. Nothing is sent.");
}

// "± 70 · 23 games · +38 in 30 days" (the counts with `counts`).
std::string ratingLine(const EngineRating& r, int64_t now, bool counts) {
    const auto n = static_cast<uint64_t>(r.games.size());
    auto line =
        fmt::format("± {} · {}", shownRating(r.glicko.deviation),
                    counts ? trn("{} game counted", "{} games counted", n, n) : trn("{} game", "{} games", n, n));
    if (counts) line += " · " + trf("{} won, {} drawn, {} lost", r.won, r.drawn, r.lost);
    if (const auto change = ratingChange(r, now))
        line += " · " + trf("{} in {} days", ratingDelta(*change), RATING_DAYS);
    return line;
}

// The rating's curve, `size` large at the cursor: the rating before the first game, then after each.
void sparkline(const EngineRating& r, ImVec2 size, std::size_t first = 0) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size);
    if (first >= r.games.size()) return;
    std::vector<double> values{r.games[first].before};
    for (std::size_t i = first; i < r.games.size(); ++i) values.push_back(r.games[i].after);
    const auto [low_it, high_it] = std::minmax_element(values.begin(), values.end());
    const double low = *low_it, span = std::max(1.0, *high_it - low);
    std::vector<ImVec2> points;
    for (std::size_t i = 0; i < values.size(); ++i)
        points.emplace_back(at.x + size.x * static_cast<float>(i) / static_cast<float>(values.size() - 1),
                            at.y + size.y - 2.0f - static_cast<float>((values[i] - low) / span) * (size.y - 4.0f));
    auto* dl = ImGui::GetWindowDrawList();
    dl->AddPolyline(points.data(), static_cast<int>(points.size()), ui::ACCENT, ImDrawFlags_None, px(1.6f));
    dl->AddCircleFilled(points.back(), px(2.5f), ui::ACCENT);
}

const char* resultName(int score) { return score > 0 ? TR("won") : score < 0 ? TR("lost") : TR("drawn"); }

// The opponent as a row says it: "Maia-3 1900, counted for 1440" (#253: its strength measured against engines), "Maia
// 1600" for Maia 1 (before #252, counted for its rating), "Gaia 4.5.1 at 1550".
std::string opponentText(const RatedGame& g) {
    if (g.engine.rfind("Maia-3 ", 0) == 0) return trf("{}, counted for {}", g.engine, g.opponent);
    return g.engine.rfind("Maia ", 0) == 0 ? g.engine : trf("{} at {}", g.engine, g.opponent);
}

}  // namespace

// ---------------------------------------------------------------------------
// The rating

const EngineRating& App::engineRatingNow() {
    const auto& games = playedGames();
    if (!engine_rating_ || engine_rating_lines_ != games.size()) {
        engine_rating_       = engineRating(games);
        engine_rating_lines_ = games.size();
    }
    return *engine_rating_;
}

std::optional<int> App::ratingAgainstEngines() {
    const auto& r = engineRatingNow();
    if (!r.rated()) return std::nullopt;
    return shownRating(r.glicko.rating);
}

LevelRating App::playLevel() { return levelRating(engineRatingNow(), lichessRapidRating()); }

void App::syncPlayLevel(PlaySettings& s) {
    if (!s.at_level) return;
    const int level = playLevel().rating;
    if (s.elo != level) {
        s.elo = level;
        savePlaySettings();
    }
}

Strength App::playStrength(const PlaySettings& s, const EngineEntry* engine) {
    if (s.way == PlayWay::Human) return {0, 0, humanRating(), false, maia3Model()};  // its model: what it counts for
    if (s.way == PlayWay::Practical) return {0, 0, 0, true};
    if (!engine) return {};
    return strengthFor(s, *engine);
}

NotCounted App::playCountWhy(const PlaySettings& s, const EngineEntry* engine) {
    // Its start under its rules (#215): Chess960's, a pawn game's, a variant's, the Board's.
    const auto start = playStart(s, nullptr);
    return whyNotCounted(countFacts(s, playStrength(s, engine), start.fen.empty() ? "-" : start.fen, start.chess960));
}

// ---------------------------------------------------------------------------
// The Play page's card, above Play

void App::drawPlayRatingCard(PlaySettings& s, const EngineEntry* engine, bool& changed) {
    // Two rows, so that Play stays in sight at 1600 × 1000 (the handicap's card and the aids' say what a counted game
    // locks): the rating, its figures, its curve when there is room, "The history ›"; then "Count this game" and what
    // the opponent counts for, or why the game cannot count.
    const ui::TopicRegion topic(guide::topics::RatingAgainstEngines);
    const auto& r     = engineRatingNow();
    const int64_t now = epochNow();
    const ImU32 tone  = ui::ACCENT;
    beginTinted("##play_rating", tone, ui::Tint{0.08f, 0.55f, false, ImVec2(14, 8)});
    ImGui::PushTextWrapPos();
    const char* history   = TR("The history ›");
    const float history_w = ImGui::CalcTextSize(history).x;
    const float gap       = px(10);
    ImGui::AlignTextToFramePadding();
    heading(TR("Your rating against engines"));
    std::string line;
    if (r.rated()) {
        const auto figure = std::to_string(shownRating(r.glicko.rating));
        ImGui::SameLine(0, gap);
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.3f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(tone), "%s", figure.c_str());
        ImGui::PopFont();
        tip(scaleText());
        line = ratingLine(r, now, false);
    } else {
        const auto level = playLevel();
        line             = level.from == LevelRating::From::Lichess
                               ? trf("none yet: from your Lichess rapid rating ({})", level.rating)
                               : std::string(TR("none yet: from 1500"));
    }
    // The figures, then at the right the curve (when the row has room for it) and the history.
    const float right_edge = ImGui::GetContentRegionMax().x;
    const float spark_w    = r.games.size() >= 2 ? px(64) : 0.0f;
    ui::sameLineOrWrap(ImGui::CalcTextSize(line.c_str()).x + gap + history_w + px(8), px(8));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", line.c_str());
    if (!r.rated()) tip(TR("Your first counted game gives it."));
    ImGui::SameLine(0, gap);
    const bool spark = spark_w > 0 && ImGui::GetCursorPosX() + spark_w + gap + history_w <= right_edge;
    ImGui::SameLine(std::max(ImGui::GetCursorPosX(), right_edge - history_w - (spark ? spark_w + gap : 0.0f)));
    if (spark) {
        const float h = ImGui::GetFrameHeight();
        sparkline(r, ImVec2(spark_w, h * 0.8f));
        ImGui::SameLine(0, gap);
    }
    ImGui::AlignTextToFramePadding();
    if (ImGui::TextLink(fmt::format("{}##play_history", history).c_str())) {
        play_history_     = true;
        play_history_row_ = -1;
    }
    tip(TR(
        "Every counted game, their chart over 30 days or all of them, what counts and the scale. Esc brings you back "
        "here."));
    // Count this game (point 15): offered when the game can count, else said why, disabled.
    const auto why = playCountWhy(s, engine);
    const bool can = why == NotCounted::None;
    bool ticked    = can && s.count;
    // What the opponent counts for: an engine's UCI_Elo; Maia-3's rating and its model, its strength measured against
    // engines (#253).
    const auto strength = playStrength(s, engine);
    const bool human    = s.way == PlayWay::Human;
    ImGui::BeginDisabled(!can);
    if (ImGui::Checkbox(TR("Count this game##play_count"), &ticked) && can) {
        s.count = ticked;
        changed = true;
    }
    ImGui::EndDisabled();
    // Maia-3 of a model not measured (#253): which are.
    const auto models = countTip(why, s.way);
    tip(can ? TR("Ticked, the game counts for your rating against engines once it ends with a result: a "
                 "declared strength, 3 minutes a player or more, from the initial position. Until its end "
                 "it has no takeback, no hint, no warning, no remarks from its opponent and no “Show them”.")
        : models.empty() ? TR("This game cannot count: the words beside it say why.")
                         : models);
    ImGui::SameLine(0, px(8));
    // Unticked with the opponent's remarks asked for (#220): they are the aid that keeps it from counting.
    const auto unticked = can && !ticked ? NotCounted::Unchecked : why;
    const bool remarks     = s.remarks && can && !ticked;
    const std::string name = human ? strength.maia_model : engine ? engine->name : std::string();
    wrapped(countText(unticked, s.way, human ? strength.maia : strength.elo, name, remarks), !ticked);
    // Maia-3 (#253): how its strength was measured, how well it is known.
    if (const auto more = countTip(unticked, s.way, remarks); !more.empty()) tip(more);
    ImGui::PopTextWrapPos();
    endTinted();
}

// ---------------------------------------------------------------------------
// At your level (point 17)

void App::drawPlayLevelChip(PlaySettings& s, const EngineEntry& engine, bool& changed) {
    const auto range = eloRange(engine);
    if (!range) return;  // an engine set by nodes: no Elo to set
    const ui::TopicRegion topic(guide::topics::RatingAgainstEngines);
    const auto level = playLevel();
    const auto elo   = levelElo(level.rating, *range);
    const bool on    = s.at_level && !s.full;
    const auto label = trf("At your level · {}", level.rating);
    if (chip(label.c_str(), on, "play_at_level") && !on) {
        s.method   = StrengthMode::Elo;
        s.at_level = true;
        s.full     = false;
        s.elo      = level.rating;
        changed    = true;
    }
    tip(scaleText());
    ImGui::SameLine(0, px(8));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("or the slider"));
    ImGui::PushTextWrapPos();
    if (on) {
        std::string text =
            TR("“At your level” follows your rating against engines: after each counted game, the next one's "
               "strength moves with it.");
        if (elo.clamped)
            text += " " + (level.rating < range->min
                               ? trf("{} plays no lower than {}: it plays at {}.", engine.name, range->min, elo.elo)
                               : trf("{} plays no higher than {}: it plays at {}.", engine.name, range->max, elo.elo));
        if (level.from == LevelRating::From::Lichess)
            text += " " + trf("No counted game yet: it uses your Lichess rapid rating ({}) until then.", level.rating);
        else if (level.from == LevelRating::From::Default)
            text += " " + std::string(TR("No counted game yet: it uses 1500 until then."));
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(text);
        ImGui::PopStyleColor();
    }
    ImGui::PopTextWrapPos();
}

void App::drawPlayHumanLevelChip(PlaySettings& s, bool& changed) {
    const ui::TopicRegion topic(guide::topics::RatingAgainstEngines);
    const auto level = playLevel();
    const bool on    = s.band == 0;  // the rating proposed follows the user's (#129, #252)
    const auto label = trf("At your level · {}", level.rating);
    if (chip(label.c_str(), on, "play_band_level") && !on) {
        s.band  = 0;
        changed = true;
    }
    tip(
        trf("Maia-3 at your rating ({}), to the nearest {}: {}. While chosen, Maia-3's rating follows yours after "
            "each counted game; moving the slider leaves it.",
            level.rating, MAIA_RATING_STEP, maiaRating(level.rating)));
}

// ---------------------------------------------------------------------------
// The history, in place of the Play page's columns

void App::drawPlayHistory() {
    const ui::TopicRegion topic(guide::topics::RatingAgainstEngines);
    const auto& io    = ImGui::GetIO();
    const auto& r     = engineRatingNow();
    const int64_t now = epochNow();
    if ((!io.WantTextInput && keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) ||
        ImGui::TextLink(TR("‹ The Play page##history_back"))) {
        play_history_ = false;
        play_history_said_.clear();
        return;
    }
    ImGui::SameLine(0, px(6));
    ImGui::TextDisabled("%s", TR("Esc"));
    if (!play_history_said_.empty()) {
        ImGui::SameLine(0, px(16));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", play_history_said_.c_str());
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    const std::size_t first = firstShown(r, now, play_history_days_);
    const std::size_t n     = r.games.size();
    // The keys: a counted game chosen by the arrows, Enter opens it.
    if (n > first && !io.WantTextInput && keyboard::plain()) {
        const int lo = static_cast<int>(first), hi = static_cast<int>(n) - 1;
        int row         = play_history_row_;
        const bool back = ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow);  // older
        const bool on   = ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_UpArrow);
        if (back) row = row < lo || row > hi ? hi : std::max(lo, row - 1);
        if (on) row = row < lo || row > hi ? hi : std::min(hi, row + 1);
        play_history_row_ = row;
        if (keyboard::enterPressed() && row >= lo && row <= hi) {
            openRatedGame(static_cast<std::size_t>(row));
            return;
        }
    }
    std::optional<std::size_t> open;
    if (!ImGui::BeginTable("##history_columns", 2, ImGuiTableFlags_SizingStretchProp)) return;
    ImGui::TableSetupColumn("##left", ImGuiTableColumnFlags_WidthStretch, 1.25f);
    ImGui::TableSetupColumn("##right", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    if (!r.rated()) {
        // Before any counted game: what counts and how to start.
        ui::beginTinted("##history_none", ui::ACCENT);
        ImGui::PushTextWrapPos();
        heading(TR("Your rating against engines: none yet"));
        const auto level = playLevel();
        wrapped(
            level.from == LevelRating::From::Lichess
                ? trf("It starts from your Lichess rapid rating ({}); your first counted game gives it.", level.rating)
                : std::string(TR("It starts from 1500; your first counted game gives it.")));
        wrapped(
            TR("To start: an engine set by its Elo, or Maia-3 at a rating; 3 minutes a player or more; “Count this "
               "game” left ticked on the Play page; then Play (Enter). Ctrl+K “Play a counted game at your level” does "
               "it in one go."),
            true);
        if (primaryButton(TR("Play a counted game at your level"))) playCountedAtLevel();
        ImGui::PopTextWrapPos();
        ui::endTinted();
    } else {
        // The rating, its curve and its marks.
        ui::beginTinted("##history_rating", ui::ACCENT);
        ImGui::PushTextWrapPos();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.9f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%d", shownRating(r.glicko.rating));
        ImGui::PopFont();
        tip(scaleText());
        const auto line = ratingLine(r, now, true);
        ImGui::SameLine(0, px(12));
        ImGui::TextDisabled("%s", line.c_str());
        {
            const char* thirty = TR("30 days");
            const char* all    = TR("all time");
            const float w      = ImGui::CalcTextSize(thirty).x + ImGui::CalcTextSize(all).x + px(48);
            ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(8), ImGui::GetContentRegionMax().x - w));
            if (chip(thirty, play_history_days_ == RATING_DAYS, "history_30")) play_history_days_ = RATING_DAYS;
            ImGui::SameLine(0, px(4));
            if (chip(all, play_history_days_ == 0, "history_all")) play_history_days_ = 0;
        }
        // The chart: the rating before the first game shown, then a mark after each.
        const float w   = ImGui::GetContentRegionAvail().x;
        const float h   = px(200);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##history_chart", ImVec2(w, h));
        const bool hovered = ImGui::IsItemHovered();
        auto* dl           = ImGui::GetWindowDrawList();
        dl->AddRectFilled(at, ImVec2(at.x + w, at.y + h), ImGui::GetColorU32(ImGuiCol_WindowBg), px(6));
        if (first >= n) {
            const char* none = TR("No counted game in the last 30 days.");
            const ImVec2 ts  = ImGui::CalcTextSize(none);
            dl->AddText(ImVec2(at.x + (w - ts.x) / 2, at.y + (h - ts.y) / 2), ui::MUTED, none);
        } else {
            std::vector<double> values{r.games[first].before};
            for (std::size_t i = first; i < n; ++i) values.push_back(r.games[i].after);
            const auto [lo_it, hi_it] = std::minmax_element(values.begin(), values.end());
            const double span_raw     = *hi_it - *lo_it;
            const double step         = span_raw <= 150 ? 25 : span_raw <= 300 ? 50 : span_raw <= 600 ? 100 : 200;
            const double lo           = std::floor((*lo_it - step * 0.2) / step) * step;
            const double hi           = std::max(lo + step, std::ceil((*hi_it + step * 0.2) / step) * step);
            const float label_w       = ImGui::CalcTextSize("0000").x + px(10);
            const float x0 = at.x + label_w, x1 = at.x + w - px(12), y0 = at.y + px(12), y1 = at.y + h - px(12);
            const auto y_of = [&](double v) { return y1 - static_cast<float>((v - lo) / (hi - lo)) * (y1 - y0); };
            for (double v = lo; v <= hi + 0.5; v += step) {
                const float y = y_of(v);
                dl->AddLine(ImVec2(x0, y), ImVec2(x1, y), ImGui::GetColorU32(ImGuiCol_Separator), 1.0f);
                const auto label = std::to_string(static_cast<int>(v));
                dl->AddText(ImVec2(at.x + px(6), y - ImGui::GetTextLineHeight() / 2), ui::MUTED, label.c_str());
            }
            std::vector<ImVec2> points;
            for (std::size_t i = 0; i < values.size(); ++i)
                points.emplace_back(
                    values.size() == 1 ? x0
                                       : x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(values.size() - 1),
                    y_of(values[i]));
            dl->AddPolyline(points.data(), static_cast<int>(points.size()), ui::ACCENT, ImDrawFlags_None, px(2));
            // The marks, one a counted game; the one under the mouse or chosen larger.
            std::optional<std::size_t> under;
            if (hovered) {
                const ImVec2 m = ImGui::GetMousePos();
                float best     = px(10);
                for (std::size_t k = 1; k < points.size(); ++k) {
                    const float d = std::hypot(points[k].x - m.x, points[k].y - m.y);
                    if (d < best) {
                        best  = d;
                        under = first + k - 1;
                    }
                }
            }
            for (std::size_t k = 1; k < points.size(); ++k) {
                const std::size_t i = first + k - 1;
                const bool marked   = (under && *under == i) || play_history_row_ == static_cast<int>(i);
                const float radius  = marked ? px(5.5f) : k + 1 == points.size() ? px(4.5f) : px(3.2f);
                const auto& g       = r.games[i];
                const ImU32 col     = g.score > 0 ? ui::ACCENT : g.score < 0 ? ui::WARN : ui::MUTED;
                dl->AddCircleFilled(points[k], radius, col);
                if (marked) dl->AddCircle(points[k], radius + px(2), ImGui::GetColorU32(ImGuiCol_Text), 0, px(1.2f));
            }
            if (under) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                const auto& g = r.games[*under];
                ImGui::SetTooltip("%s", trf("{} · {} · {} · {} ({}) · a click opens it on the Board",
                                            ui::dayText(static_cast<std::time_t>(g.at)), opponentText(g),
                                            resultName(g.score), shownRating(g.after), ratingDelta(g.after - g.before))
                                            .c_str());
                if (ImGui::IsItemClicked()) open = *under;
            }
        }
        wrapped(TR("One mark for each counted game: a click on one, or the arrows then Enter, opens its game on the "
                   "Board."),
                true);
        ImGui::PopTextWrapPos();
        ui::endTinted();

        // The last counted games, the latest first.
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::beginCard("##history_games");
        ImGui::PushTextWrapPos();
        heading(TR("The last counted games"));
        constexpr std::size_t ROWS = 10;
        if (first >= n) {
            wrapped(TR("None in the last 30 days: “all time” shows the others."), true);
        } else if (ImGui::BeginTable(
                       "##history_rows", 6,
                       ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings)) {
            ImGui::TableSetupColumn(TR("When"), ImGuiTableColumnFlags_WidthStretch, 0.9f);
            ImGui::TableSetupColumn(TR("Against"), ImGuiTableColumnFlags_WidthStretch, 2.2f);
            ImGui::TableSetupColumn(TR("Time control"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn(TR("Result"), ImGuiTableColumnFlags_WidthStretch, 0.8f);
            ImGui::TableSetupColumn(TR("You"), ImGuiTableColumnFlags_WidthStretch, 0.7f);
            ImGui::TableSetupColumn(TR("After"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableHeadersRow();
            std::size_t shown = 0;
            for (std::size_t i = n; i-- > first && shown < ROWS; ++shown) {
                const auto& g = r.games[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                const ui::Id id(static_cast<int>(i));
                const bool chosen = play_history_row_ == static_cast<int>(i);
                if (ImGui::Selectable(ui::dayText(static_cast<std::time_t>(g.at)).c_str(), chosen,
                                      ImGuiSelectableFlags_SpanAllColumns))
                    open = i;
                if (chosen && ImGui::IsWindowAppearing()) ImGui::SetScrollHereY();
                tip(TR("A click opens this game on the Board."));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(opponentText(g).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(timeControlText(g.clock).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(resultName(g.score));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(g.white ? TR("White") : TR("Black"));
                ImGui::TableNextColumn();
                const auto after = fmt::format("{} ({})", shownRating(g.after), ratingDelta(g.after - g.before));
                if (i + 1 == n)
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", after.c_str());
                else
                    ImGui::TextUnformatted(after.c_str());
            }
            ImGui::EndTable();
            if (n - first > ROWS)
                wrapped(trn("And {} earlier: the chart has a mark for it.",
                            "And {} earlier: the chart has a mark for each.", static_cast<uint64_t>(n - first - ROWS),
                            n - first - ROWS),
                        true);
        }
        wrapped(TR("They stay in “My games against engines”, with their WhiteElo and BlackElo tags: your rating then, "
                   "what the opponent counted for."),
                true);
        ImGui::PopTextWrapPos();
        ui::endCard();
    }

    // What counts, the scale, at your level.
    ImGui::TableNextColumn();
    ImGui::PushTextWrapPos();
    ui::beginCard("##history_counts");
    heading(TR("What counts"));
    wrapped(
        TR("A game played to its end against a declared strength: an engine set by its UCI_Elo, or Maia-3 at a "
           "rating; 3 minutes a player at least (its base plus 40 times its increment), the same for both, from the "
           "initial position; “Count this game” ticked on the Play page."));
    wrapped(
        TR("Ticked, the aids are locked for the game: no takeback, no hint, no warning, no remarks from the "
           "opponent, no “Show them”. The pause hides the board."));
    wrapped(TR("Not counted: full strength or nodes a move (its strength is not known), practical chances, tactics "
               "left, a goal, a handicap, unequal clocks, a start other than the initial position (Chess960 included), "
               "a variant, a game stopped; nor a game on Lichess."),
            true);
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::beginCard("##history_scale");
    heading(TR("The scale"));
    wrapped(
        TR("Glicko-2, as your puzzle rating. At the start, your Lichess rapid rating when an account is linked, "
           "else 1500; “±” says how sure it is, wide during the first games."));
    wrapped(
        TR("The opponent counts for its declared strength. An engine set to 1500 is not a player of 1500 (its scale "
           "is its authors', measured against other engines). Maia-3's rating is a Lichess one: it counts for its "
           "strength measured against an engine set by its Elo (set to 1900, the 5M counts for 1440). Your rating "
           "reads “against engines”, apart from Lichess and the puzzles, on this computer only."));
    wrapped(TR("Nothing is sent; no account."), true);
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::beginTinted("##history_level", ui::ACCENT);
    heading(TR("At your level"));
    wrapped(
        TR("The chip “At your level” of the strength card sets the opponent to your rating: the engine's UCI_Elo, "
           "or Maia-3's rating to the nearest 50. Chosen, it follows the rating after each counted game; the slider "
           "leaves it."));
    {
        auto& s          = playSettings();
        const bool human = s.way == PlayWay::Human;
        const bool on    = human ? s.band == 0 : s.at_level && !s.full;
        if (on) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
            wrapped(human ? trf("Chosen: the next game is against {}.", maiaName(humanRating()))
                          : trf("Chosen: the next game is against {} at {}.", s.engine, playLevel().rating));
            ImGui::PopStyleColor();
        } else if (ImGui::Button(trf("Choose it · {}", playLevel().rating).c_str())) {
            if (human) {
                s.band = 0;
            } else {
                s.method   = StrengthMode::Elo;
                s.at_level = true;
                s.full     = false;
                s.elo      = playLevel().rating;
            }
            savePlaySettings();
        }
    }
    ui::endTinted();
    ImGui::PopTextWrapPos();
    ImGui::EndTable();
    if (open) openRatedGame(*open);
}

void App::openRatedGame(std::size_t index) {
    const auto& r = engineRatingNow();
    if (index >= r.games.size()) return;
    const auto g      = r.games[index];
    auto& sh          = shelf();
    play_history_row_ = static_cast<int>(index);
    play_history_said_.clear();
    for (std::size_t i = 0; i < sh.entries().size(); ++i) {
        const auto& e = sh.entries()[i];
        if (e.source || e.name != g.database) continue;
        std::shared_ptr<study::Database> db;
        try {
            db = sh.open(i);
        } catch (const std::exception&) {
        }
        if (!db) break;
        const auto snapshot = db->snapshot();
        const auto total    = snapshot->games();
        // Its number first, then the others from the last: the database may have changed since.
        std::vector<uint64_t> ids;
        if (g.game >= 0 && static_cast<uint64_t>(g.game) < total) ids.push_back(static_cast<uint64_t>(g.game));
        for (uint64_t k = total; k-- > 0;)
            if (static_cast<int64_t>(k) != g.game) ids.push_back(k);
        for (const auto id : ids) {
            if (snapshot->deleted(id)) continue;
            const auto pgn = study::importedPgn(snapshot->game(id));
            std::string error;
            const auto read = readPgnGame(pgn, error);
            if (!read || reviewKey(*read) != g.key) continue;
            readOnBoard(pgn, trf("{}, game {}", e.name, ui::exactCount(id + 1)));
            BoardOrigin origin;
            origin.folder = e.folder;
            origin.name   = e.name;
            origin.id     = id;
            board_origin_ = std::move(origin);
            board_.ply    = static_cast<int>(board_.game.moves.size());
            return;
        }
        break;
    }
    play_history_said_ = g.database.empty() ? std::string(TR("This game was not saved in a database."))
                                            : trf("This game is no longer in “{}”.", g.database);
}

// ---------------------------------------------------------------------------
// Ctrl+K: a counted game at your level

void App::playCountedAtLevel() {
    auto& s = playSettings();
    // An engine set by its Elo, the way "An engine" whichever was chosen (practical chances and tactics left cannot
    // count; Maia-3 counts, but tops out near 1600 against engines, #253); the engine chosen, else the library's first
    // with an Elo setting.
    s.way              = PlayWay::Engine;
    s.full             = false;
    s.method           = StrengthMode::Elo;
    s.at_level         = true;
    const auto* chosen = engineNamed(s.engine);
    if (!chosen || chosen->inactive || !eloRange(*chosen))
        for (const auto& e : engines_)
            if (!e.inactive && eloRange(e)) {
                s.engine = e.name;
                break;
            }
    s.count = true;
    syncPlayLevel(s);
    savePlaySettings();
    page_              = Page::Play;
    play_part_         = 0;
    play_history_      = false;
    const auto* engine = engineNamed(s.engine);
    const auto why     = playCountWhy(s, engine);
    if (why != NotCounted::None) {
        // Something else of the choice keeps it from counting: said on the Play page, nothing started.
        play_error_ = countText(why, s.way, 0, s.engine) + " " + TR("Change it here, then Play.");
        return;
    }
    (void)startEngineGame();
}

// ---------------------------------------------------------------------------
// The end of a counted game

void App::drawRatedEnd() {
    const auto& g = *engine_game_;
    if (g.record.rated.on) {
        const ui::TopicRegion topic(guide::topics::RatingAgainstEngines);
        const auto& rated = g.record.rated;
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.25f);
        ImGui::TextColored(
            ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
            fmt::format("{} ({})", shownRating(rated.after), ratingDelta(rated.after - rated.before)).c_str());
        ImGui::PopFont();
        tip(scaleText());
        ImGui::SameLine(0, px(8));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", trf("your rating against engines · ± {} · {} counted for {}",
                                      shownRating(rated.deviation), g.kept.engine, rated.opponent)
                                      .c_str());
    } else if (g.kept.counted) {
        wrapped(TR("Not counted for your rating: the game did not end with a result."), true);
    }
}

// ---------------------------------------------------------------------------
// Home

void App::drawEngineRatingTile(float w, float h) {
    const auto& r   = engineRatingNow();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##engine_rating_tile", ImVec2(w, h))) {
        page_             = Page::Play;
        play_part_        = 0;
        play_history_     = true;
        play_history_row_ = -1;
    }
    const bool hovered = ImGui::IsItemHovered();
    auto* dl           = ImGui::GetWindowDrawList();
    dl->AddRectFilled(at, ImVec2(at.x + w, at.y + h), ui::CARD_BG, px(8));
    dl->AddRect(at, ImVec2(at.x + w, at.y + h), hovered ? ui::ACCENT : ui::CARD_BD, px(8), 0, px(1));
    const float pad = px(10);
    dl->AddText(ImVec2(at.x + pad, at.y + px(6)), ui::MUTED, TR("Against engines"));
    const auto games = trn("{} game", "{} games", static_cast<uint64_t>(r.games.size()), r.games.size());
    const ImVec2 gs  = ImGui::CalcTextSize(games.c_str());
    dl->AddText(ImVec2(at.x + w - pad - gs.x, at.y + px(6)), ui::MUTED, games.c_str());
    const auto rating = std::to_string(shownRating(r.glicko.rating));
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.45f);
    dl->AddText(ImVec2(at.x + pad, at.y + px(24)), ImGui::GetColorU32(ImGuiCol_Text), rating.c_str());
    ImGui::PopFont();
    // Its curve over the last games (twenty at most), as the Lichess ratings' beside it: in orange while it goes down.
    const auto change = ratingChange(r, epochNow());
    if (r.games.size() >= 2) {
        const std::size_t from = r.games.size() > 20 ? r.games.size() - 20 : 0;
        std::vector<double> values{r.games[from].before};
        for (std::size_t i = from; i < r.games.size(); ++i) values.push_back(r.games[i].after);
        const auto [lo_it, hi_it] = std::minmax_element(values.begin(), values.end());
        const double lo = *lo_it, span = std::max(1.0, *hi_it - lo);
        const float x0 = at.x + pad, x1 = at.x + w - pad, y0 = at.y + px(56), y1 = at.y + px(80);
        std::vector<ImVec2> line;
        for (std::size_t i = 0; i < values.size(); ++i)
            line.emplace_back(x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(values.size() - 1),
                              y1 - static_cast<float>((values[i] - lo) / span) * (y1 - y0));
        dl->AddPolyline(line.data(), static_cast<int>(line.size()), change && *change <= -0.5 ? ui::WARN : ui::ACCENT,
                        ImDrawFlags_None, px(2));
    }
    if (change) {
        const auto text = trf("{} in {} days", ratingDelta(*change), RATING_DAYS);
        dl->AddText(ImVec2(at.x + pad, at.y + px(84)),
                    *change >= 0.5    ? ui::GOOD
                    : *change <= -0.5 ? ui::WARN
                                      : ui::MUTED,
                    text.c_str());
    }
    if (hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        ImGui::TextUnformatted(TR("Your rating against engines: a click opens its history on the Play page."));
        ImGui::TextDisabled("%s", scaleText());
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void App::drawEngineRatingHome() {
    const ui::TopicRegion topic(guide::topics::RatingAgainstEngines);
    ImGui::Dummy(ImVec2(0, px(6)));
    drawEngineRatingTile(std::min(px(220), ImGui::GetContentRegionAvail().x), px(104));
}

}  // namespace fcg
