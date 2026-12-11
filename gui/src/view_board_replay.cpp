// A game replayed by itself on the study Board (#196, mockup M20, board 6): Space or the play button under the board,
// a move every 1, 2, 4 or 8 seconds (a commented move twice as long), stopped by Escape, a move key or a click on the
// board. And the display: the games of a database's list (those chosen, else the list as filtered) replayed one after
// the other, the board large and the players above it, nothing to click; Space pauses, the right arrow goes to the
// next game, Escape ends it. Neither starts during a game played online or against an engine.

#include <algorithm>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/comment_langs.hpp>

#include "app.hpp"
#include "board_nav.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

}  // namespace

bool App::replayAllowed() const {
    return chessBoard() && !engine_game_ && !onlineShown() && !botShown() && liveGameOn() == nullptr &&
           !board_.editor && !board_.free_board;
}

void App::setReplay(bool on) {
    auto& b = board_;
    if (on && !replayAllowed()) return;
    b.replaying = on;
    if (!on) return;
    // From the start when the game is over, as a replay is wanted.
    if (b.ply >= static_cast<int>(b.game.moves.size())) b.ply = 0;
    b.replay_next = ImGui::GetTime() + 0.4;
}

void App::pollReplay() {
    auto& b = board_;
    if (!b.replaying && !display_) return;
    if (!replayAllowed()) {
        b.replaying = false;
        display_.reset();
        return;
    }
    // Stopped by the user: Escape, a move key; the display has its own keys.
    if (keyboard::available()) {
        if (display_) {
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                endDisplay();
                return;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) display_->paused = !display_->paused;
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) nextDisplayGame();
        } else {
            for (const auto key : {ImGuiKey_Escape, ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_Home,
                                   ImGuiKey_End, ImGuiKey_UpArrow, ImGuiKey_DownArrow}) {
                if (ImGui::IsKeyPressed(key, false)) {
                    b.replaying = false;
                    return;
                }
            }
        }
    }
    if (display_ && display_->paused) {
        b.replay_next = ImGui::GetTime() + 0.5;
        return;
    }
    const double now = ImGui::GetTime();
    if (now < b.replay_next) return;
    const int total   = static_cast<int>(b.game.moves.size());
    const double pace = std::clamp(b.settings.replay_pace, 1, 8);
    if (b.ply < total) {
        b.ply += 1;
        const auto& notes = b.game.moves[static_cast<std::size_t>(b.ply - 1)].notes;
        b.replay_next     = now + pace * (study::hasText(notes.after, notes.after_langs) ? 2.0 : 1.0);
        if (display_) display_->game_end = -1;
        return;
    }
    if (!display_) {
        b.replaying = false;
        return;
    }
    // The end of a game of the display: its last position a while, then the next game.
    if (display_->game_end < 0) {
        display_->game_end = now;
        b.replay_next      = now + std::max(4.0, pace * 2);
        return;
    }
    nextDisplayGame();
}

void App::startDisplay() {
    if (!db_view_ || !db_view_->snapshot || db_view_->ids.empty()) return;
    if (liveGameOn() || onlineShown() || engine_game_) {
        boardToast(TR("The display does not start while one of your games is played."));
        return;
    }
    Display d;
    // The games chosen in the list, else the list as it is filtered.
    const auto& entry = shelf().entries()[static_cast<std::size_t>(db_selected_)];
    if (!db_chosen_.empty() && db_chosen_of_ == entry.folder) {
        for (std::size_t row = 0; row < db_view_->ids.size(); ++row)
            if (std::binary_search(db_chosen_.begin(), db_chosen_.end(), db_view_->ids[row])) d.rows.push_back(row);
    }
    if (d.rows.empty())
        for (std::size_t row = 0; row < db_view_->ids.size(); ++row) d.rows.push_back(row);
    display_ = std::move(d);
    openListedGame(display_->rows.front());
    board_.ply = 0;
    page_      = Page::Board;
    if (!replayAllowed()) {
        display_.reset();
        return;
    }
    board_.replaying   = true;
    board_.replay_next = ImGui::GetTime() + 1.0;
}

void App::nextDisplayGame() {
    if (!display_) return;
    auto& d = *display_;
    if (d.at + 1 >= d.rows.size()) {
        if (!board_.settings.display_loop) {
            endDisplay();
            return;
        }
        d.at = 0;
    } else {
        ++d.at;
    }
    d.game_end = -1;
    openListRow(d.rows[d.at]);
    board_.ply         = 0;
    board_.replaying   = true;
    board_.replay_next = ImGui::GetTime() + 1.0;
}

void App::endDisplay() {
    display_.reset();
    board_.replaying = false;
}

void App::drawReplayControls() {
    auto& b = board_;
    if (!chessBoard()) return;
    ImGui::BeginDisabled(!replayAllowed());
    if (ImGui::Button(b.replaying ? "❚❚##replay" : "▶##replay")) setReplay(!b.replaying);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", replayAllowed() ? TR("The game replayed by itself from the move shown · Space. Escape, "
                                                     "a move key or a click on the board stops it.")
                                                : TR("Not while one of your games is played."));
    ImGui::SameLine(0, px(2));
    ImGui::SetNextItemWidth(ImGui::CalcTextSize("8 s").x + ImGui::GetFrameHeight() + px(8));
    const auto pace = fmt::format("{} s", b.settings.replay_pace);
    if (ImGui::BeginCombo("##replay_pace", pace.c_str(), ImGuiComboFlags_NoArrowButton)) {
        for (const int s : {1, 2, 4, 8}) {
            if (ImGui::Selectable(fmt::format("{} s##pace{}", s, s).c_str(), b.settings.replay_pace == s)) {
                b.settings.replay_pace = s;
                saveBoardSettings();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("%s", TR("The time each move stays when the game replays by itself; a commented move twice "
                                   "as long."));
    ImGui::SameLine();
}

void App::drawDisplay() {
    auto& b            = board_;
    const auto& d      = *display_;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const auto& tree   = b.tree.main;
    const auto header  = [&](const char* key) {
        auto v = tree.header(key);
        return v == "?" ? std::string() : v;
    };
    // What is shown: the game's place in the list, its players, its event; the keys.
    std::string where = trf("Game {} of {}", d.at + 1, d.rows.size());
    for (const auto& part : {header("Event"), header("Site"), header("Date")})
        if (!part.empty()) where += " · " + part;
    const float text = ImGui::GetTextLineHeightWithSpacing();
    const float size = std::floor(std::max(px(200), std::min(avail.x, avail.y - text * 5)));
    const float left = std::floor((avail.x - size) / 2);
    const auto line  = [&](const std::string& s, bool strong) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (avail.x - ImGui::CalcTextSize(s.c_str()).x) / 2));
        if (strong) ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.3f);
        ImGui::TextUnformatted(s.c_str());
        if (strong) ImGui::PopFont();
    };
    const auto name = [&](const char* side) {
        auto n         = header(side);
        const auto elo = header(side == std::string_view("White") ? "WhiteElo" : "BlackElo");
        if (n.empty()) n = side == std::string_view("White") ? TR("White") : TR("Black");
        return elo.empty() ? n : fmt::format("{} ({})", n, elo);
    };
    line(where, false);
    line(name(b.flip ? "White" : "Black"), true);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + left);
    BoardDecor decor;
    decor.flipped    = b.flip;
    decor.eval_white = -1.0f;
    chessBoardDisplay(decor);
    if (b.variantGame()) {
        // A variant's game of the list (#215): its own board, its moves never chess.hpp's.
        const auto board = boardPosition(b.game, b.variant, b.ply);
        if (b.ply > 0) {
            const auto m    = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
            decor.last_move = chess::Move::make<chess::Move::NORMAL>(m.from(), m.to());
        }
        drawBoard(atlas_, boardPieces(board), size, decor, checkedKing(board));
    } else {
        const auto board = boardAt(b.game, b.chess960, b.ply);
        if (b.ply > 0) decor.last_move = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
        boardSlide(board, decor);
        drawBoard(atlas_, board, size, decor);
    }
    line(name(b.flip ? "Black" : "White"), true);
    // The move shown, and the keys.
    std::string move = b.ply > 0 ? fmt::format("{}{} {}", (b.ply + 1) / 2, b.ply % 2 ? "." : "…",
                                               localSan(b.game.moves[static_cast<std::size_t>(b.ply - 1)].san))
                                 : std::string(TR("Start"));
    if (d.paused) move += " · " + std::string(TR("paused"));
    line(move, false);
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    line(TR("Space: pause · →: the next game · Escape: end of the display"), false);
    ImGui::PopStyleColor();
}

}  // namespace fcg
