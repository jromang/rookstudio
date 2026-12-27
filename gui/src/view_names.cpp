// The user's names (#81, Settings › Your names): the names they play under, as their databases write them, and the
// accounts', the linked Lichess one and those they have on chess.com (#235), which count whole. A game where one of
// them plays is the user's: the exercises of their mistakes (mistakes_page.hpp), a player's dossier, an opening report,
// the Play page. Drawn on the Settings page and on the Training page's part "My mistakes" until the first is given.

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "chesscom.hpp"
#include "i18n.hpp"
#include "lichess_account.hpp"
#include "mistakes.hpp"
#include "mistakes_page.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::chip;
using ui::mix;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

}  // namespace

UserNames App::userNames() const {
    UserNames out(player_names_.begin(), player_names_.end());
    const auto account = [&out](const std::string& name) {
        if (!name.empty() && !isUserName(name, out)) out.emplace_back(name, true);
    };
    if (lichess_account_) account(lichess_account_->username);
    for (const auto& name : chesscom_names_) account(name);
    return out;
}

bool App::chesscomMine(const std::string& player) const {
    return std::find(chesscom_names_.begin(), chesscom_names_.end(), player) != chesscom_names_.end();
}

void App::setChesscomMine(const std::string& player, bool mine) {
    if (player.empty() || chesscomMine(player) == mine) return;
    if (mine)
        chesscom_names_.push_back(player);
    else
        std::erase(chesscom_names_, player);
    if (!options_.scripted) storage_.setChesscomNames(chesscom_names_);
    mistakes_->lookAgain();
}

void App::setPlayerNames(std::vector<std::string> names) {
    std::erase_if(names, [](const std::string& n) { return nameWords(n).empty(); });
    player_names_ = std::move(names);
    if (!options_.scripted) storage_.setPlayerNames(player_names_);
    mistakes_->lookAgain();  // the user's games looked for again at once
}

void App::drawPlayerNames(const char* id) {
    ImGui::PushID(id);
    std::optional<std::size_t> remove;
    for (std::size_t i = 0; i < player_names_.size(); ++i) {
        const auto label = player_names_[i] + "  ×";
        if (i > 0) ui::sameLineOrWrap(label.c_str());
        if (chip(label.c_str(), false, fmt::format("name{}", i).c_str())) remove = i;
        tip(TR("Click to take this name away."));
    }
    if (lichess_account_ && !lichess_account_->username.empty()) {
        const auto label = trf("{} (Lichess)", lichess_account_->username);
        if (!player_names_.empty()) ui::sameLineOrWrap(label.c_str());
        ImGui::BeginDisabled();
        (void)chip(label.c_str(), true, "lichess_name");
        ImGui::EndDisabled();
        tip(TR("The linked Lichess account's name counts by itself."));
    }
    // Their chess.com accounts, each with its games: there already, or to be brought (#235).
    std::string gone, games;
    for (const auto& name : chesscom_names_) {
        ImGui::PushID(name.c_str());
        const auto label = trf("{} (chess.com)", name) + "  ×";
        if (!player_names_.empty() || (lichess_account_ && !lichess_account_->username.empty()) ||
            name != chesscom_names_.front())
            ui::sameLineOrWrap(label.c_str());
        if (chip(label.c_str(), true, "chesscom_name")) gone = name;
        tip(TR("Your chess.com account. Click to take it away: its games stay in their database."));
        const auto* followed = chesscomFollowed(name);
        const int database   = followed ? databaseAt(followed->database) : -1;
        const char* action   = database >= 0 ? TR("Its games ›") : TR("Import its games…");
        ui::sameLineOrWrap(action);
        if (ImGui::Button(action)) {
            if (database >= 0) {
                page_        = Page::Databases;
                db_selected_ = database;
                db_list_     = true;
            } else {
                games = name;
            }
        }
        if (database < 0) tip(TR("Asks chess.com for the months you played, then shows what to import."));
        ImGui::PopID();
    }
    if (!gone.empty()) setChesscomMine(gone, false);
    if (!games.empty()) openChesscomSheet(games);
    if (remove) {
        auto names = player_names_;
        names.erase(names.begin() + static_cast<std::ptrdiff_t>(*remove));
        setPlayerNames(std::move(names));
    }
    ImGui::SetNextItemWidth(px(260));
    const bool entered =
        ImGui::InputTextWithHint("##player_name", TR("A name you play under, then Enter"), player_name_input_.data(),
                                 player_name_input_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const bool add = ImGui::Button(TR("Add##player_name"));
    if ((entered || add) && !nameWords(player_name_input_.data()).empty()) {
        auto names = player_names_;
        names.emplace_back(player_name_input_.data());
        setPlayerNames(std::move(names));
        player_name_input_.fill(0);
    }
    ImGui::SetNextItemWidth(px(260));
    const bool account =
        ImGui::InputTextWithHint("##chesscom_mine", TR("Your name on chess.com"), chesscom_mine_input_.data(),
                                 chesscom_mine_input_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const auto key         = chesscom::playerKey(chesscom_mine_input_.data());
    const bool add_account = ImGui::Button(TR("Add##chesscom_mine"));
    if ((account || add_account) && !key.empty()) {
        setChesscomMine(key, true);
        chesscom_mine_input_.fill(0);
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("nothing is asked of chess.com yet"));
    ImGui::PopID();
}

}  // namespace fcg
