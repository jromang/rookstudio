// The user's daily games in progress on chess.com (#238, mockup M39): asked for with the ratings (the Home page's
// chess.com card, once its first click was given), of every account of theirs, the ratings' alone or not, so that none
// escapes the fair play's lock (view_fair_play.cpp); listed in the card, those where it is their turn first; opened on
// the Board at their position. The move is played on chess.com: its public API takes none. Nothing tells of the games
// played live there.

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <tour/files.hpp>
#include <tour/util.hpp>

#include "app.hpp"
#include "board_variant.hpp"
#include "chesscom_daily.hpp"
#include "console.hpp"
#include "fair_play.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "refreshing.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr auto WHILE_ONE_LASTS = std::chrono::minutes(10);
constexpr auto AT_MOST         = std::chrono::minutes(1);  // when the Home page shows again and again
constexpr std::size_t FIRST    = 5;                        // the games listed before "All"
constexpr const char* KEPT     = "chesscom-playing.json";

}  // namespace

void App::loadChesscomDaily() {
    std::ifstream in(storage_.root() / KEPT, std::ios::binary);
    if (!in) return;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    chesscom_daily_ = chesscom::dailyFromJson(text);
}

void App::saveChesscomDaily() {
    if (options_.scripted) return;
    try {
        tour::replaceFile(storage_.root() / KEPT, chesscom::toJson(chesscom_daily_));
    } catch (const std::exception& e) {
        Console::instance().add(e.what(), true);
    }
}

bool App::playingOnChesscom(const std::string& opponent) const {
    if (opponent.empty()) return false;
    for (const auto& account : chesscom_daily_)
        for (const auto& g : account.games)
            if (lower(g.opponent) == lower(opponent)) return true;
    return false;
}

void App::pollChesscomDaily() {
    // The accounts asked for: every one of the user's, once they wanted their ratings shown.
    const auto wanted = [&](const std::string& account) { return !chesscom_shown_.empty() && chesscomMine(account); };
    if (std::erase_if(chesscom_daily_, [&](const auto& a) { return !wanted(a.account); }) > 0) saveChesscomDaily();
    if (isReady(chesscom_daily_job_)) {
        chesscom_daily_failure_ = {};
        for (auto& answer : chesscom_daily_job_.get()) {
            const auto account = answer.games.account;
            if (!wanted(account)) continue;
            if (answer.failure.failed()) chesscom_daily_failure_ = std::move(answer.failure);
            if (!answer.ended.empty()) {  // among their new games once chess.com files them; the ratings changed
                chesscom_ended_[account] = static_cast<int64_t>(std::time(nullptr));
                chesscom_stats_again_    = true;
            }
            const auto it = std::find_if(chesscom_daily_.begin(), chesscom_daily_.end(),
                                         [&](const auto& a) { return a.account == account; });
            if (it == chesscom_daily_.end())
                chesscom_daily_.push_back(std::move(answer.games));
            else
                *it = std::move(answer.games);
        }
        saveChesscomDaily();
    }
    // Back from chess.com, where a game was opened from here: the move played there shows.
    const bool away = ImGui::GetIO().AppFocusLost;
    if (chesscom_visited_ && away) chesscom_left_ = true;
    if (chesscom_left_ && !away) {
        chesscom_visited_ = chesscom_left_ = false;
        chesscom_daily_ask_now_            = true;
        chesscom_daily_asked_              = {};
    }
    const bool shown = std::exchange(chesscom_daily_ask_now_, false);
    if (chesscom_shown_.empty() || chesscom_names_.empty() || chesscom_daily_job_.valid()) return;
    // When the Home page shows; else while a game lasts, what was kept counting as old as it is.
    const auto now = std::chrono::steady_clock::now();
    const bool some =
        std::any_of(chesscom_daily_.begin(), chesscom_daily_.end(), [](const auto& a) { return !a.games.empty(); });
    int64_t oldest = static_cast<int64_t>(std::time(nullptr));
    for (const auto& a : chesscom_daily_) oldest = std::min(oldest, a.read_at);
    const bool stale =
        static_cast<int64_t>(std::time(nullptr)) - oldest >= std::chrono::seconds(WHILE_ONE_LASTS).count();
    if (!(shown && dueAfter(chesscom_daily_asked_, AT_MOST, now)) &&
        !(some && stale && dueAfter(chesscom_daily_asked_, WHILE_ONE_LASTS, now)))
        return;
    chesscom_daily_asked_ = now;
    std::vector<chesscom::DailyGames> before;
    for (const auto& name : chesscom_names_) {
        const auto it = std::find_if(chesscom_daily_.begin(), chesscom_daily_.end(),
                                     [&](const auto& a) { return a.account == name; });
        before.push_back(it == chesscom_daily_.end() ? chesscom::DailyGames{.account = name} : *it);
    }
    chesscom_daily_job_ = std::async(std::launch::async, [before = std::move(before), stop = jobs_.cancelFlag()] {
        std::vector<chesscom::DailyAnswer> answers;
        for (const auto& account : before) {
            if (*stop) break;
            answers.push_back(chesscom::fetchDaily(account, stop.get()));
        }
        return answers;
    });
}

void App::visitChesscom(const chesscom::DailyGame& game) {
    if (!game.page().starts_with("https://www.chess.com/")) return;
    chesscom_visited_ = true;
    SDL_OpenURL(game.page().c_str());
}

void App::openDailyGame(const chesscom::DailyGame& given) {
    const auto game   = given;  // the lists may be read again meanwhile
    const auto rules  = game.rules();
    const auto name   = trf("Game in progress on chess.com against {}", game.opponent);
    const auto serial = board_game_serial_;
    if (!game.pgn.empty()) readOnBoard(game.pgn, name);
    if (board_game_serial_ == serial)  // no move yet, or a text that does not read: its position
        openPositionOnBoard(game.fen, rules == study::Variant::Chess960, name, false,
                            study::lichessVariant(rules) ? rules : study::Variant::Standard);
    toStudyBoard();
    board_.flip = !game.white;
    board_.ply  = static_cast<int>(board_.game.moves.size());
}

void App::drawChesscomDaily() {
    // The Home page just showed: the games looked at again, if that was a while ago.
    const int frame = ImGui::GetFrameCount();
    if (!drawnLately(chesscom_daily_frame_, frame)) chesscom_daily_ask_now_ = true;
    chesscom_daily_frame_ = frame;
    const auto games      = chesscom::byUrgency(chesscom_daily_);
    if (games.empty()) return;
    const ui::TopicRegion topic(guide::topics::ChessComDaily);
    const ui::Child box("##chesscom_daily", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
    const auto turns =
        static_cast<uint64_t>(std::count_if(games.begin(), games.end(), [](const auto* g) { return g->my_turn; }));
    const auto count = static_cast<uint64_t>(games.size());
    ImGui::TextUnformatted(turns > 0 ? trn("Your turn in {} game", "Your turn in {} games", turns, turns).c_str()
                                     : trn("{} game in progress, your opponent to move",
                                           "{} games in progress, your opponents to move", count, count)
                                           .c_str());
    ImGui::SameLine(0, px(10));
    if (chesscom_daily_failure_.failed()) {  // the last list known, and the lock with it
        int64_t read = 0;
        for (const auto& a : chesscom_daily_) read = std::max(read, a.read_at);
        ImGui::TextDisabled(
            "%s",
            fmt::format("{} · {}", trf("read: {}", ui::dayText(read)), describe(chesscom_daily_failure_)).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Try again"))) {
            chesscom_daily_asked_   = {};
            chesscom_daily_ask_now_ = true;
        }
    } else {
        ImGui::TextDisabled("%s", TR("by correspondence"));
    }
    const auto now    = static_cast<int64_t>(std::time(nullptr));
    const auto& style = ImGui::GetStyle();
    const char* board = TR("On the Board");
    const char* site  = TR("chess.com ›");
    const auto width  = [&](const char* text) { return ImGui::CalcTextSize(text).x + style.FramePadding.x * 2; };
    const auto listed = chesscom_daily_all_ ? games.size() : std::min(games.size(), FIRST);
    const chesscom::DailyGame* open = nullptr;
    for (std::size_t i = 0; i < listed; ++i) {
        const auto& g = *games[i];
        const ui::Id id(g.id.c_str());
        turnChip(g);
        ImGui::SameLine();
        ImGui::TextUnformatted(opponentText(g).c_str());
        ImGui::SameLine();
        std::string what;
        const auto add = [&](const std::string& text) { what += (what.empty() ? "" : " · ") + text; };
        if (g.move() > 0) add(trf("move {}", g.move()));
        if (g.rules() != study::Variant::Standard) add(variantLabel(g.rules()));
        if (g.draw_offered) add(TR("draw offered"));
        if (chesscom_names_.size() > 1) add(g.account);
        ImGui::TextDisabled("%s", what.c_str());
        // On the right: the time left to move; the game here, and where it is played.
        const auto time   = g.move_by == 0 ? std::string(TR("on vacation"))
                            : g.my_turn    ? timeLeftText(g.secondsLeft(now))
                                           : std::string();
        const float right = (time.empty() ? 0.0f : ImGui::CalcTextSize(time.c_str()).x + style.ItemSpacing.x) +
                            width(board) + style.ItemSpacing.x + width(site);
        ImGui::SameLine();
        if (const float avail = ImGui::GetContentRegionAvail().x; avail > right)
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - right);
        else
            ImGui::NewLine();
        if (!time.empty()) {
            ImGui::TextDisabled("%s", time.c_str());
            ImGui::SameLine();
        }
        if (ImGui::SmallButton(board)) open = &g;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Its moves and its position, the engine locked on it: your databases' tree and "
                                       "your books stay open, as chess.com's rules allow."));
        ImGui::SameLine();
        if (ImGui::SmallButton(site)) visitChesscom(g);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Its page, in the browser: the move is played there"));
    }
    if (games.size() > FIRST &&
        ImGui::SmallButton(chesscom_daily_all_ ? TR("Fewer games") : trf("All of them ({})", games.size()).c_str()))
        chesscom_daily_all_ = !chesscom_daily_all_;
    if (open) openDailyGame(*open);
}

}  // namespace fcg
