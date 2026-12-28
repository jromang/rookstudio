// The user's chess.com account on the Home page (#237, mockup M38): its ratings by speed, their figures, the curves
// read from its games in the user's databases, its new games told of and added in one click, a game prepared against
// someone who plays there (#236). Nothing is asked of chess.com before the user's first click; then when the page shows
// and what was read is ten minutes old. Kept a day in the profile, shown dated when chess.com cannot be reached.

#include <algorithm>
#include <chrono>
#include <ctime>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <tour/util.hpp>

#include "app.hpp"
#include "chesscom_profile.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "rating_tile.hpp"
#include "refreshing.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr auto STATS_EVERY = std::chrono::minutes(10);

const char* speedName(std::size_t speed) {
    static constexpr const char* NAMES[] = {N_("Bullet"), N_("Blitz"), N_("Rapid"), N_("Correspondence")};
    return TR(NAMES[std::min<std::size_t>(speed, 3)]);
}

int64_t today() { return nowSeconds() / 86400; }

// Why the ratings could not be read, a line of its own.
std::string statsSaid(const NetFailure& failure) {
    if (failure.kind == NetFailure::Kind::NotFound) return chesscom::monthsSaid(failure);
    if (auto own = siteSentence(failure, "chess.com"); !own.empty()) return own;
    return trf("The ratings could not be read: {}.", describe(failure));
}

}  // namespace

int App::chesscomBase(const std::string& player) {
    if (const auto* f = chesscomFollowed(player))
        if (const int at = databaseAt(f->database); at >= 0) return at;
    const auto name     = lower("chess.com · " + player);
    const auto& entries = shelf().entries();
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (!entries[i].source && lower(entries[i].name) == name) return static_cast<int>(i);
    return -1;
}

void App::pollChesscomStats() {
    const auto& player = chesscom_shown_;
    // An answer that came, for the account still shown.
    if (isReady(chesscom_stats_job_)) {
        auto answer = chesscom_stats_job_.get();
        if (chesscom_stats_of_ == player) {
            chesscom_stats_failure_ = std::move(answer.failure);
            if (answer.stats) {
                chesscom_stats_ = std::move(answer.stats);
                if (!options_.scripted) chesscom::keepStats(storage_.root(), *chesscom_stats_);
            }
        }
    }
    if (chesscom_stats_of_ != player && !chesscom_stats_job_.valid()) {  // another account: what was kept of it
        chesscom_stats_of_      = player;
        chesscom_stats_         = chesscom::keptStats(storage_.root(), player);
        chesscom_stats_failure_ = {};
        chesscom_stats_asked_   = {};
    }
    const auto now = std::chrono::steady_clock::now();
    if (chesscom_stats_of_ == player && !chesscom_stats_job_.valid() &&
        (chesscom_stats_again_ || dueAfter(chesscom_stats_asked_, STATS_EVERY, now)) &&
        (!chesscom_stats_ || chesscom_stats_again_ || chesscom_stats_failure_.failed() ||
         nowSeconds() - chesscom_stats_->read_at >= std::chrono::seconds(STATS_EVERY).count())) {
        chesscom_stats_asked_ = now;
        chesscom_stats_again_ = false;
        chesscom_stats_job_   = std::async(std::launch::async, [player, stop = jobs_.cancelFlag()] {
            return chesscom::fetchStats(player, stop.get());
        });
    }
    // The curves: from the account's games, read again when the database changes.
    if (isReady(chesscom_curves_job_)) chesscom_curves_ = chesscom_curves_job_.get();
    const int base = chesscomBase(player);
    if (base < 0) {
        if (!chesscom_curves_job_.valid()) {
            chesscom_curves_.reset();
            chesscom_curves_of_.clear();
        }
        return;
    }
    if (chesscom_curves_job_.valid() || !chesscom_stats_) return;
    const auto db = shelf().open(static_cast<std::size_t>(base));
    if (!db) return;
    std::array<std::string, 4> pages;
    for (std::size_t i = 0; i < pages.size(); ++i)
        if (const auto& s = chesscom_stats_->speeds[i]) pages[i] = s->best_game;
    const auto snapshot = db->snapshot();
    const auto of       = fmt::format("{}|{}|{}|{}|{}|{}|{}|{}", player,
                                      shelf().entries()[static_cast<std::size_t>(base)].folder.string(),
                                      snapshot->generation(), today(), pages[0], pages[1], pages[2], pages[3]);
    if (of == chesscom_curves_of_) return;
    if (chesscom_curves_of_.substr(0, chesscom_curves_of_.find('|')) != player) chesscom_curves_.reset();
    chesscom_curves_of_  = of;
    chesscom_curves_job_ = std::async(std::launch::async, [snapshot, player, pages, stop = jobs_.cancelFlag()] {
        study::enterBackground();
        return chesscom::ratingCurves(*snapshot, player, today() - 214, pages, *stop);
    });
}

void App::drawChesscomHomeCard() {
    if (chesscom_names_.empty()) return;
    if (!chesscom_shown_.empty() && !chesscomMine(chesscom_shown_)) {  // no longer the user's: another of theirs
        chesscom_shown_ = chesscom_names_.front();
        if (!options_.scripted) storage_.setChesscomRatings(chesscom_shown_);
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    const ui::TopicRegion topic(guide::topics::ChessComRatings);
    const ui::Card card("chess_chesscom");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("chess.com");
    ImGui::SameLine();
    const auto shown = chesscom_shown_.empty() ? chesscom_names_.front() : chesscom_shown_;
    if (chesscom_names_.size() > 1) {  // one account at a time, the others not asked for
        ImGui::SetNextItemWidth(px(200));
        if (ImGui::BeginCombo("##chesscom_account", shown.c_str())) {
            for (const auto& name : chesscom_names_)
                if (ImGui::Selectable(name.c_str(), name == shown) && !chesscom_shown_.empty()) {
                    chesscom_shown_ = name;
                    if (!options_.scripted) storage_.setChesscomRatings(name);
                }
            ImGui::EndCombo();
        }
    } else {
        ImGui::TextDisabled("· %s", shown.c_str());
    }
    if (chesscom_shown_.empty()) {
        if (ImGui::Button(TR("Show my ratings and my games"))) {
            chesscom_shown_ = shown;
            if (!options_.scripted) storage_.setChesscomRatings(shown);
        }
        const ui::TextWrap wrap;
        ImGui::TextDisabled("%s", trf("Asks chess.com for the public ratings of {} and for the games by correspondence "
                                      "in progress on all your accounts, without signing in; then when the Home page "
                                      "opens, and every ten minutes while a game is in progress.",
                                      shown)
                                      .c_str());
        ImGui::Dummy(ImVec2(0, px(4)));
        drawChesscomPrepInput();
        return;
    }
    drawChesscomRatings(shown);
}

void App::drawChesscomRatings(const std::string& player) {
    pollChesscomStats();
    const auto& failure = chesscom_stats_failure_;
    if (!chesscom_stats_ || chesscom_stats_of_ != player) {
        if (failure.failed()) {
            const ui::TextWrap wrap;
            drawRepairNotice(
                netNotice(failure, statsSaid(failure), retryState(Retry::ChesscomStats, failure.host),
                          failure.kind == NetFailure::Kind::NotFound ? Notice::Level::Warning : Notice::Level::Error),
                "chesscom_stats");
        } else {
            ImGui::TextDisabled("%s", TR("Asking chess.com…"));
        }
        drawChesscomDaily();
        ImGui::Dummy(ImVec2(0, px(4)));
        drawChesscomPrepInput();
        return;
    }
    const auto& stats = *chesscom_stats_;
    // How old what is shown is: said once it is not what chess.com just gave.
    ImGui::SameLine(0, px(12));
    ImGui::AlignTextToFramePadding();
    const auto age  = nowSeconds() - stats.read_at;
    const auto read = trf("read: {}", ui::dayText(stats.read_at));
    if (failure.failed()) {
        ImGui::TextDisabled("%s", (read + " · " + statsSaid(failure)).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Try again"))) chesscom_stats_asked_ = {};
    } else {
        ImGui::TextDisabled("%s", age < std::chrono::seconds(STATS_EVERY).count() ? TR("up to date") : read.c_str());
    }
    drawChesscomDaily();  // the games in progress first: what waits for the user (#238)
    if (!stats.any()) {
        ImGui::TextDisabled("%s", TR("No rated game on chess.com yet."));
        drawChesscomPrepInput();
        return;
    }

    // A tile per speed played; a click shows its figures.
    std::vector<std::size_t> played;
    for (std::size_t i = 0; i < stats.speeds.size(); ++i)
        if (stats.speeds[i]) played.push_back(i);
    if (chesscom_speed_ < 0 || chesscom_speed_ > 3 || !stats.speeds[static_cast<std::size_t>(chesscom_speed_)])
        chesscom_speed_ = static_cast<int>(played.front());
    const float gap = px(8);
    const auto n    = static_cast<float>(played.size());
    const float w   = std::max(px(110), (ImGui::GetContentRegionAvail().x - gap * (n - 1)) / std::max(n, 3.0f));
    // Lower while there is no curve to show.
    const bool curves =
        chesscom_curves_ && std::any_of(chesscom_curves_->speeds.begin(), chesscom_curves_->speeds.end(),
                                        [](const auto& c) { return c.size() >= 2; });
    const float h = curves ? px(104) : px(60);
    for (std::size_t k = 0; k < played.size(); ++k) {
        const auto i = played[k];
        if (k > 0) ImGui::SameLine(0, gap);
        const ui::Id id(static_cast<int>(i));
        const auto rating = chesscom::speedRating(
            i, *stats.speeds[i], chesscom_curves_ ? chesscom_curves_->speeds[i] : std::vector<lichess::RatingPoint>{});
        if (drawRatingTile(rating, speedName(i), today(), ImVec2(w, h), chesscom_speed_ == static_cast<int>(i)))
            chesscom_speed_ = static_cast<int>(i);
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    if (ImGui::BeginTable("##chesscom_boxes", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn();
        {
            const ui::Child box("##chesscom_figures", ImVec2(0, 0),
                                ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
            drawChesscomFigures(player);
        }
        ImGui::TableNextColumn();
        {
            const ui::Child box("##chesscom_prep", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
            drawChesscomPrepInput();
        }
        ImGui::EndTable();
    }
}

void App::drawChesscomFigures(const std::string& player) {
    const auto speed = static_cast<std::size_t>(chesscom_speed_);
    const auto& s    = *chesscom_stats_->speeds[speed];
    ImGui::TextUnformatted(trf("{} · its figures", speedName(speed)).c_str());
    const auto row = [](const char* name, const std::string& value) {
        ImGui::TextDisabled("%s", name);
        ImGui::SameLine(px(170));
        ImGui::TextUnformatted(value.c_str());
    };
    const int base = chesscomBase(player);
    if (s.best > 0) {
        row(TR("Best rating"),
            s.best_at > 0 ? trf("{}, on {}", ui::exactCount(static_cast<uint64_t>(s.best)), ui::dayText(s.best_at))
                          : ui::exactCount(static_cast<uint64_t>(s.best)));
        const auto game = chesscom_curves_ ? chesscom_curves_->pages[speed] : std::nullopt;
        const bool page = s.best_game.starts_with("https://www.chess.com/");
        if ((game && base >= 0) || page) {
            ui::sameLineOrWrap(TR("The game ›"));
            if (ImGui::SmallButton(TR("The game ›"))) {
                const auto db = game && base >= 0 ? shelf().open(static_cast<std::size_t>(base)) : nullptr;
                if (db && *game < db->snapshot()->games()) {  // in the user's games: on the board
                    const auto& entry = shelf().entries()[static_cast<std::size_t>(base)];
                    BoardOrigin origin;
                    origin.listed = std::make_shared<const std::vector<BoardOrigin::Listed>>(
                        1, BoardOrigin::Listed{
                               .folder = entry.folder, .name = entry.name, .snapshot = db->snapshot(), .id = *game});
                    origin.list_name = entry.name;
                    board_origin_    = std::move(origin);
                    openListRow(0);
                    return;
                }
                if (page) SDL_OpenURL(s.best_game.c_str());
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", game ? TR("Opens it on the Board page") : TR("Opens its page on chess.com"));
        }
    }
    row(TR("Results"),
        fmt::format("+{} ={} −{}", ui::exactCount(static_cast<uint64_t>(s.win)),
                    ui::exactCount(static_cast<uint64_t>(s.draw)), ui::exactCount(static_cast<uint64_t>(s.loss))));
    // A daily rating changes at other times than its games end: not said as one's.
    if (s.last > 0 && speed != 3) row(TR("Last game"), ui::dayText(s.last));

    // The user's games: what the curve is read from, the new ones added in one click.
    if (base < 0) {
        ImGui::TextDisabled("%s", TR("The curve is read from your games."));
        ui::sameLineOrWrap(TR("Import my games…"));
        if (ImGui::SmallButton(TR("Import my games…"))) openChesscomSheet(player);
        return;
    }
    const auto games = shelf().facts(static_cast<std::size_t>(base)).games;
    ImGui::TextUnformatted(trn("Your games: {} in “{}”", "Your games: {} in “{}”", games, ui::exactCount(games),
                               shelf().entries()[static_cast<std::size_t>(base)].name)
                               .c_str());
    if (drawChesscomWork(player, false)) return;
    const bool said    = twic_done_ && twic_done_->chesscom && twic_done_->chesscom->player == player;
    const auto* follow = chesscomFollowed(player);
    if (said && twic_done_->failed()) {
        drawChesscomReport();
        return;
    }
    // A daily game that ended (#238) is new too, until it is added; two days at most, should chess.com not file it.
    const auto ended = chesscom_ended_.find(player);
    const bool daily = follow && follow->choice.speeds[3] && ended != chesscom_ended_.end() &&
                       nowSeconds() - ended->second < 2 * 86400;
    if (follow && databaseAt(follow->database) >= 0 && (daily || chesscom::newGames(*chesscom_stats_, *follow))) {
        const auto since = std::max(follow->seen, follow->looked);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                           since > 0 ? trf("new games · last look: {}", ui::dayText(since)).c_str() : TR("new games"));
        ui::sameLineOrWrap(TR("Add them"));
        ImGui::BeginDisabled(chesscom_new_.has_value() || twic_add_.has_value());
        if (ImGui::SmallButton(TR("Add them"))) startChesscomNew(player);
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Asks chess.com for the months that changed, one at a time: what the Databases "
                                       "page's “Look for new games” does."));
    } else if (said && twic_done_->added > 0) {
        ui::inlineIcon(ui::Icon::Check, ui::GOOD);
        ImGui::SameLine();
        ImGui::TextUnformatted(
            trn("{} new game added.", "{} new games added.", twic_done_->added, ui::exactCount(twic_done_->added))
                .c_str());
    }
}

}  // namespace fcg
