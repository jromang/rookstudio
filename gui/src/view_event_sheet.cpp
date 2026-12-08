// An event's games prepared, then typed one after the other (#166, mockup M24, board 2). On the Databases page, a sheet
// in place of the list (Ctrl+K "Prepare an event's games…"): the event, its site, the first round's date and the
// rounds' interval, the time control, the players with their Elo, and the pairings, a round robin by FIDE's Berger
// tables or round by round (a Swiss, its later rounds added by Ctrl+K "Add a round…"); a preview of a round; the games
// made empty with their headers, in one commit, Ctrl+Z taking them back while none has moves. On the Board, the strip
// above the notation says where the game is in the event; Ctrl+Enter saves it and opens the next one without moves;
// its grid of rounds and boards shows each game's state, a click opening it. The events are kept in the profile
// (events.json).

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include <study/event_games.hpp>
#include <study/imported_game.hpp>

#include "app.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "portable.hpp"
#include "storage.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr int INTERVAL_DAYS[] = {0, 1, 7};

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// A player's name as the grid writes it: the family name, before the comma.
std::string shortName(const std::string& name) { return name.substr(0, name.find(',')); }

std::string today() {
    const auto now = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
    const std::chrono::year_month_day ymd{now};
    char out[16];
    std::snprintf(out, sizeof out, "%04d.%02u.%02u", static_cast<int>(ymd.year()), static_cast<unsigned>(ymd.month()),
                  static_cast<unsigned>(ymd.day()));
    return out;
}

template <std::size_t N>
void setText(std::array<char, N>& buffer, const std::string& text) {
    buffer.fill(0);
    std::snprintf(buffer.data(), buffer.size(), "%s", text.c_str());
}

}  // namespace

void App::loadEvents() {
    if (events_loaded_) return;
    events_loaded_  = true;
    const auto json = readJson<nlohmann::json>(storage_.root() / "events.json");
    if (!json || !json->is_array()) return;
    for (const auto& j : *json) {
        try {
            EventRecord e;
            e.folder             = portable::resolved(j.at("folder").get<std::string>());
            e.database           = j.value("database", "");
            e.spec.event         = j.value("event", "");
            e.spec.site          = j.value("site", "");
            e.spec.first_date    = j.value("first_date", "");
            e.spec.time_control  = j.value("time_control", "");
            e.spec.interval_days = j.value("interval_days", 7);
            e.swiss              = j.value("swiss", false);
            for (const auto& p : j.at("players")) e.spec.players.push_back({p.value("name", ""), p.value("elo", 0)});
            for (const auto& r : j.at("rounds")) {
                study::EventRound round;
                for (const auto& b : r) round.push_back({b.at(0).get<int>(), b.at(1).get<int>()});
                e.rounds.push_back(std::move(round));
            }
            for (const auto& r : j.at("ids")) e.ids.push_back(r.get<std::vector<study::GameId>>());
            if (e.ids.size() == e.rounds.size()) events_.push_back(std::move(e));
        } catch (...) {
            // an event written by hand that does not read: left out
        }
    }
}

void App::saveEvents() const {
    if (options_.scripted) return;  // a run for screenshots leaves the profile as it was
    nlohmann::json all = nlohmann::json::array();
    for (const auto& e : events_) {
        nlohmann::json j;
        j["folder"]        = portable::stored(e.folder.string());
        j["database"]      = e.database;
        j["event"]         = e.spec.event;
        j["site"]          = e.spec.site;
        j["first_date"]    = e.spec.first_date;
        j["time_control"]  = e.spec.time_control;
        j["interval_days"] = e.spec.interval_days;
        j["swiss"]         = e.swiss;
        j["players"]       = nlohmann::json::array();
        for (const auto& p : e.spec.players) j["players"].push_back({{"name", p.name}, {"elo", p.elo}});
        j["rounds"] = nlohmann::json::array();
        for (const auto& r : e.rounds) {
            nlohmann::json round = nlohmann::json::array();
            for (const auto& b : r) round.push_back({b.white, b.black});
            j["rounds"].push_back(std::move(round));
        }
        j["ids"] = e.ids;
        all.push_back(std::move(j));
    }
    (void)writeJson(storage_.root() / "events.json", all);
}

void App::openEventSheet(std::optional<std::size_t> next_round_of) {
    loadEvents();
    auto& s = shelf();
    std::optional<std::size_t> index;
    if (next_round_of) {
        if (*next_round_of >= events_.size()) return;
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (s.entries()[i].folder == events_[*next_round_of].folder) index = i;
    } else if (db_selected_ >= 0 && db_selected_ < static_cast<int>(s.entries().size()) &&
               !s.entries()[static_cast<std::size_t>(db_selected_)].source) {
        index = static_cast<std::size_t>(db_selected_);
    } else {
        for (std::size_t i = 0; i < s.entries().size() && !index; ++i)
            if (!s.entries()[i].source) index = i;
    }
    if (!index) {
        sayListChange(TR("An event's games go into one of your databases: make one first (New database)."));
        page_ = Page::Databases;
        return;
    }
    EventSheet sheet;
    sheet.folder        = s.entries()[*index].folder;
    sheet.next_round_of = next_round_of;
    setText(sheet.date, today());
    if (next_round_of) {
        const auto& e = events_[*next_round_of];
        setText(sheet.event, e.spec.event);
        setText(sheet.site, e.spec.site);
        setText(sheet.date, e.spec.first_date);
        setText(sheet.time_control, e.spec.time_control);
        std::string players;
        for (const auto& p : e.spec.players) players += p.name + (p.elo > 0 ? " " + std::to_string(p.elo) : "") + "\n";
        setText(sheet.players, players);
        sheet.swiss = true;
    }
    event_sheet_ = std::move(sheet);
    db_selected_ = static_cast<int>(*index);
    db_list_     = true;
    page_        = Page::Databases;
}

std::vector<std::string> App::eventNameSuggestions(std::size_t index, std::string_view typed) {
    if (typed.size() < 2) return {};
    const auto db = shelf().open(index);
    if (!db) return {};
    const auto snapshot = db->snapshot();
    const auto start    = lower(typed);
    std::vector<std::string> found;
    for (uint32_t id = 0; id < snapshot->names() && found.size() < 200; ++id) {
        const auto name = snapshot->name(id);
        if (name.size() < start.size() || lower(name.substr(0, start.size())) != start) continue;
        found.emplace_back(name);
    }
    std::sort(found.begin(), found.end(),
              [](const auto& a, const auto& b) { return a.size() != b.size() ? a.size() < b.size() : a < b; });
    found.erase(std::unique(found.begin(), found.end()), found.end());
    if (found.size() > 6) found.resize(6);
    return found;
}

bool App::drawEventSheet(std::size_t index) {
    if (!event_sheet_) return false;
    auto& s = shelf();
    if (index >= s.entries().size() || event_sheet_->folder != s.entries()[index].folder) return false;
    auto& sh = *event_sheet_;
    loadEvents();
    const ui::TopicRegion region(guide::topics::ScoreSheets);
    const bool next_round     = sh.next_round_of && *sh.next_round_of < events_.size();
    const EventRecord* record = next_round ? &events_[*sh.next_round_of] : nullptr;

    ImGui::TextUnformatted(next_round ? trf("Add a round to “{}”", record->spec.event).c_str()
                                      : TR("Prepare an event's games"));
    ImGui::SameLine();
    ImGui::TextDisabled(
        "%s", trf("into “{}” · nothing is written before Create · Escape goes back", s.entries()[index].name).c_str());
    // The event and its rounds.
    const float label_w = px(130);
    const float field_w = std::min(px(320), ImGui::GetContentRegionAvail().x - label_w - px(20));
    const auto field    = [&](const char* label, const char* id, char* buffer, std::size_t size, const char* tip,
                              const char* hint) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride)) ImGui::SetTooltip("%s", tip);
        ImGui::SameLine(label_w);
        ImGui::SetNextItemWidth(field_w);
        ImGui::BeginDisabled(next_round);
        if (sh.focus && std::string_view(id) == "##ev_event" && !next_round) ImGui::SetKeyboardFocusHere();
        ImGui::InputTextWithHint(id, hint, buffer, size);
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_NoNavOverride))
            ImGui::SetTooltip("%s", tip);
    };
    field(TR("Event"), "##ev_event", sh.event.data(), sh.event.size(), TR("The Event header of every game"),
          TR("Club championship 2024"));
    sh.focus = false;
    field(TR("Site"), "##ev_site", sh.site.data(), sh.site.size(), TR("The Site header of every game"), TR("Lyon"));
    field(TR("First round"), "##ev_date", sh.date.data(), sh.date.size(),
          TR("The first round's date, YYYY.MM.DD: each game's Date is its round's"), "2024.03.02");
    if (!next_round) {
        // The rounds' interval: one stop of Tab between the date and the time control.
        static const char* const intervals[] = {N_("all on one day"), N_("then every day"), N_("then every week")};
        ImGui::SameLine(0, px(10));
        ImGui::SetNextItemWidth(px(170));
        if (ImGui::BeginCombo("##ev_interval", TR(intervals[std::clamp(sh.interval, 0, 2)]))) {
            for (int i = 0; i < 3; ++i)
                if (ImGui::Selectable(TR(intervals[i]), sh.interval == i)) sh.interval = i;
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
            ImGui::SetTooltip("%s", TR("The rounds after the first: the same day, the next days, or a week apart"));
    }
    field(TR("Time control"), "##ev_tc", sh.time_control.data(), sh.time_control.size(),
          TR("As players write it (90 min + 30 s, 90+30) or as the PGN does (5400+30): the TimeControl header"),
          "90 min + 30 s");
    const auto tc = study::pgnTimeControl(sh.time_control.data());
    if (sh.time_control[0]) {
        ImGui::SameLine();
        if (tc)
            ImGui::TextDisabled("%s", trf("TimeControl “{}”", *tc).c_str());
        else
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                               TR("not read: 90 min + 30 s, 90+30 or 5400+30"));
    }

    // The players, one per line, with their Elo; Tab completes a name from the database's.
    const auto players = record ? record->spec.players : study::readEventPlayers(sh.players.data());
    ImGui::Spacing();
    ImGui::TextDisabled("%s", next_round ? trf("The players: {}", players.size()).c_str()
                                         : trn("The players, one per line, with their Elo (Tab completes a name from "
                                               "the database's) · {} player",
                                               "The players, one per line, with their Elo (Tab completes a name from "
                                               "the database's) · {} players",
                                               players.size(), players.size())
                                               .c_str());
    struct Completion {
        App* app;
        std::size_t index;
    } completion{this, index};
    const auto complete = [](ImGuiInputTextCallbackData* data) {
        if (data->EventFlag != ImGuiInputTextFlags_CallbackCompletion) return 0;
        auto* c = static_cast<Completion*>(data->UserData);
        const std::string text(data->Buf, static_cast<std::size_t>(data->BufTextLen));
        const auto cursor = static_cast<std::size_t>(data->CursorPos);
        const auto start  = text.rfind('\n', cursor == 0 ? 0 : cursor - 1);
        std::size_t from  = start == std::string::npos || cursor == 0 ? 0 : start + 1;
        auto end          = text.find('\n', from);
        if (end == std::string::npos) end = text.size();
        // The name being written: the line, a number in front of it and its Elo after it aside.
        std::string line = text.substr(from, end - from);
        std::size_t lead = 0;
        while (lead < line.size() && (std::isdigit(static_cast<unsigned char>(line[lead])) || line[lead] == '.' ||
                                      line[lead] == ')' || line[lead] == ' '))
            ++lead;
        std::string name = line.substr(lead);
        while (!name.empty() && (std::isdigit(static_cast<unsigned char>(name.back())) || name.back() == ' '))
            name.pop_back();
        auto& sheet = *c->app->event_sheet_;
        if (sheet.suggest_base.empty() || name.rfind(sheet.suggest_base, 0) != 0) sheet.suggest_base = name;
        const auto names = c->app->eventNameSuggestions(c->index, sheet.suggest_base);
        if (names.empty()) return 0;
        auto at            = std::find(names.begin(), names.end(), name);
        const auto& next   = at == names.end() || ++at == names.end() ? names.front() : *at;
        const auto at_name = static_cast<int>(from + lead);
        data->DeleteChars(at_name, static_cast<int>(name.size()));
        data->InsertChars(at_name, next.c_str());
        return 0;
    };
    ImGui::BeginDisabled(next_round);
    ImGui::InputTextMultiline("##ev_players", sh.players.data(), sh.players.size(),
                              ImVec2(std::min(px(460), ImGui::GetContentRegionAvail().x), px(150)),
                              ImGuiInputTextFlags_CallbackCompletion, complete, &completion);
    const bool players_active = ImGui::IsItemActive();
    if (players_active) {  // Enter writes a new line there, whatever the page claimed it for
        ImGui::SetKeyOwner(ImGuiKey_Enter, ImGui::GetItemID());
        ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, ImGui::GetItemID());
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("“Martin, Paul 1920”: a name, then its Elo when it has one. A number in front of "
                                   "a line is passed over. Tab completes the name from those of the database."));

    // The pairings.
    if (!next_round) {
        ImGui::Spacing();
        ImGui::TextDisabled("%s", TR("The pairings"));
        const int n      = static_cast<int>(players.size());
        const int rounds = n < 2 ? 0 : (n % 2 == 0 ? n - 1 : n);
        const int games  = n < 2 ? 0 : n * (n - 1) / 2;
        const auto robin =
            trf("{} · {}", TR("Round robin"),
                trf("Berger tables: {}, {}, all made at once", trn("{} round", "{} rounds", rounds, rounds),
                    trn("{} game", "{} games", games, games)));
        if (ImGui::RadioButton(robin.c_str(), !sh.swiss)) sh.swiss = false;
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
            ImGui::SetTooltip("%s", TR("Each player meets each other once, as FIDE's Berger tables pair them; with an "
                                       "odd number, one player rests each round. Called an all-play-all elsewhere."));
        if (ImGui::RadioButton(trf("{} · {}", TR("Round by round (a Swiss)"),
                                   TR("round 1 now; the next ones added when they are known (Ctrl+K “Add a round…”)"))
                                   .c_str(),
                               sh.swiss))
            sh.swiss = true;
        if (sh.swiss) {
            ImGui::Indent(px(24));
            if (ImGui::RadioButton(TR("Round 1 by Elo: the top half against the bottom half"), !sh.listed))
                sh.listed = false;
            ImGui::SameLine();
            if (ImGui::RadioButton(TR("as listed: 1–2, 3–4…"), sh.listed)) sh.listed = true;
            ImGui::Unindent(px(24));
        }
    }

    // The round previewed: a round robin's from its tables, a Swiss's made and changed by clicks.
    std::vector<study::EventRound> made;
    int first_round = 1;
    if (next_round) {
        first_round   = static_cast<int>(record->rounds.size()) + 1;
        const auto of = fmt::format("next|{}", record->rounds.size());
        if (sh.round_of != of) {
            sh.round_of = of;
            // The results so far, from the games' headers.
            std::vector<std::vector<char>> results;
            const auto db   = s.open(index);
            const auto snap = db ? db->snapshot() : nullptr;
            for (const auto& r : record->ids) {
                std::vector<char> row;
                for (const auto id : r) row.push_back(snap && id < snap->games() ? snap->row(id).result : '*');
                results.push_back(std::move(row));
            }
            sh.round = study::nextSwissRound(players, record->rounds, results);
        }
        made = {sh.round};
    } else if (sh.swiss) {
        const auto of = std::string(sh.players.data()) + (sh.listed ? "|listed" : "|elo");
        if (sh.round_of != of) {
            sh.round_of = of;
            sh.round    = sh.listed ? study::listedRound(static_cast<int>(players.size())) : study::eloRound(players);
            sh.picked   = -1;
        }
        made = {sh.round};
    } else {
        made = study::bergerRounds(static_cast<int>(players.size()));
    }
    int total_games = 0;
    for (const auto& r : made) total_games += static_cast<int>(r.size());
    if (!made.empty()) {
        sh.preview_round = std::clamp(sh.preview_round, 0, static_cast<int>(made.size()) - 1);
        ImGui::Spacing();
        const bool robin = !sh.swiss && !next_round;
        if (robin) {
            if (ImGui::SmallButton("◂##ev_prev") && sh.preview_round > 0) --sh.preview_round;
            ImGui::SameLine();
            ImGui::TextUnformatted(trf("Preview: round {} of {}", sh.preview_round + 1, made.size()).c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("▸##ev_next") && sh.preview_round + 1 < static_cast<int>(made.size()))
                ++sh.preview_round;
        } else {
            ImGui::TextUnformatted(trf("Preview: round {}, {} · a click on two players swaps them", first_round,
                                       next_round  ? TR("proposed by score")
                                       : sh.listed ? TR("as listed")
                                                   : TR("proposed by Elo"))
                                       .c_str());
        }
        auto& round = robin ? made[static_cast<std::size_t>(sh.preview_round)] : sh.round;
        if (ImGui::BeginTable("##ev_preview", robin ? 3 : 4, ImGuiTableFlags_SizingFixedFit,
                              ImVec2(std::min(px(500), ImGui::GetContentRegionAvail().x), 0))) {
            ImGui::TableSetupColumn(TR("Board"), ImGuiTableColumnFlags_WidthFixed, px(60));
            ImGui::TableSetupColumn(TR("White"), ImGuiTableColumnFlags_WidthFixed, px(200));
            ImGui::TableSetupColumn(TR("Black"), ImGuiTableColumnFlags_WidthFixed, px(200));
            if (!robin) ImGui::TableSetupColumn("##colours", ImGuiTableColumnFlags_WidthFixed, px(30));
            ImGui::TableHeadersRow();
            for (std::size_t bi = 0; bi < round.size(); ++bi) {
                auto& board = round[bi];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%zu", bi + 1);
                for (int side = 0; side < 2; ++side) {
                    ImGui::TableNextColumn();
                    const int p     = side == 0 ? board.white : board.black;
                    const auto name = p >= 0 && p < static_cast<int>(players.size())
                                          ? players[static_cast<std::size_t>(p)].name
                                          : "?";
                    if (robin) {
                        ImGui::TextUnformatted(name.c_str());
                        continue;
                    }
                    const int key = static_cast<int>(bi) * 2 + side;
                    if (ImGui::Selectable(fmt::format("{}##ev_p{}", name, key).c_str(), sh.picked == key)) {
                        if (sh.picked < 0) {
                            sh.picked = key;
                        } else {
                            // Two players swapped.
                            auto& a = sh.picked % 2 == 0 ? round[static_cast<std::size_t>(sh.picked / 2)].white
                                                         : round[static_cast<std::size_t>(sh.picked / 2)].black;
                            auto& c = side == 0 ? board.white : board.black;
                            std::swap(a, c);
                            sh.picked = -1;
                        }
                    }
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
                        ImGui::SetTooltip("%s", TR("A click picks the player; a click on another swaps the two"));
                }
                if (!robin) {
                    ImGui::TableNextColumn();
                    if (ImGui::SmallButton(fmt::format("⇄##ev_c{}", bi).c_str())) std::swap(board.white, board.black);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
                        ImGui::SetTooltip("%s", TR("The colours swapped on this board"));
                }
            }
            ImGui::EndTable();
        }
        if (robin && players.size() % 2 == 1)
            ImGui::TextDisabled("%s", TR("With an odd number of players, one rests each round: no game for them."));
        else if (!robin && players.size() % 2 == 1)
            ImGui::TextDisabled("%s", TR("With an odd number of players, the last one has no game this round."));
    }
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("Each game gets its headers: Event, Site, Date (its round's), Round, Board, White, "
                                 "Black, their Elo, TimeControl, Result “*”. They are added to the database, empty, "
                                 "ready to type."));
    ImGui::PopTextWrapPos();
    // What is missing, said before Create.
    std::string missing;
    if (!next_round && players.size() < 2)
        missing = TR("Two players at least, one per line.");
    else if (!next_round && !sh.event[0])
        missing = TR("The event's name, for the Event header.");
    else if (sh.time_control[0] && !tc)
        missing = TR("The time control is not read: write 90 min + 30 s, or 5400+30.");
    if (!missing.empty()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", missing.c_str());
    ImGui::BeginDisabled(!missing.empty() || total_games == 0);
    const auto label = sh.swiss || next_round
                           ? trn("Create the {} game of round {}", "Create the {} games of round {}", total_games,
                                 total_games, first_round)
                           : trn("Create the {} game", "Create the {} games", total_games, total_games);
    const bool enter = (!ImGui::GetIO().WantTextInput && keyboard::enterPressed()) ||
                       (players_active && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Enter));
    ImGui::PushStyleColor(ImGuiCol_Button, ui::ACCENT);
    const bool create = ImGui::Button(fmt::format("{} · {}", label, TR("Enter")).c_str()) ||
                        (missing.empty() && total_games > 0 && enter);
    ImGui::PopStyleColor();
    ImGui::EndDisabled();
    ImGui::SameLine();
    const bool back = ImGui::Button(fmt::format("{} · {}", TR("Cancel"), TR("Esc")).c_str()) ||
                      (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Ctrl+Z takes the games back while none has moves"));
    if (create) {
        createEventGames(index);
        return true;  // this frame's Enter was the sheet's
    }
    if (back) event_sheet_.reset();
    return true;
}

void App::createEventGames(std::size_t index) {
    if (!event_sheet_) return;
    auto sh = std::move(*event_sheet_);
    event_sheet_.reset();
    auto& s       = shelf();
    const auto db = s.open(index);
    if (!db) return;
    if (db->readOnly()) {
        sayListChange(trf("“{}” is written by another program: no game made in it.", s.entries()[index].name));
        return;
    }
    loadEvents();
    const bool next_round = sh.next_round_of && *sh.next_round_of < events_.size();
    EventRecord record;
    if (next_round) {
        record = events_[*sh.next_round_of];
    } else {
        record.folder             = s.entries()[index].folder;
        record.database           = s.entries()[index].name;
        record.spec.event         = sh.event.data();
        record.spec.site          = sh.site.data();
        record.spec.first_date    = sh.date.data();
        record.spec.time_control  = study::pgnTimeControl(sh.time_control.data()).value_or("");
        record.spec.interval_days = INTERVAL_DAYS[std::clamp(sh.interval, 0, 2)];
        record.spec.players       = study::readEventPlayers(sh.players.data());
        record.swiss              = sh.swiss;
    }
    std::vector<study::EventRound> rounds = next_round || sh.swiss
                                                ? std::vector<study::EventRound>{sh.round}
                                                : study::bergerRounds(static_cast<int>(record.spec.players.size()));
    const int first_round                 = static_cast<int>(record.rounds.size()) + 1;
    const auto t0                         = std::chrono::steady_clock::now();
    auto games                            = study::eventGames(record.spec, rounds, first_round);
    study::Database::Appended added;
    try {
        added = db->append(std::move(games), true);
    } catch (const std::exception& e) {
        db_message_ = loggedStoreFailure(
            trf("The games could not be added to “{}”: {}.", s.entries()[index].name, storeErrorText(e)), e);
        return;
    }
    const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    Console::instance().add(fmt::format("Event “{}”: {} games made in {:.1f} ms", record.spec.event, added.added, ms));
    // Their numbers, in the order made: round after round, board after board.
    study::GameId id = added.first;
    for (const auto& r : rounds) {
        std::vector<study::GameId> ids;
        for (std::size_t b = 0; b < r.size(); ++b) ids.push_back(id++);
        record.rounds.push_back(r);
        record.ids.push_back(std::move(ids));
    }
    if (next_round)
        events_[*sh.next_round_of] = record;
    else
        events_.push_back(record);
    saveEvents();
    ListUndo undo;
    undo.target      = s.entries()[index].folder;
    undo.added       = {{added.first, added.first + added.added}};
    undo.while_empty = true;
    undo.what        = trn("{} game of “{}” made", "{} games of “{}” made", added.added, ui::exactCount(added.added),
                           record.spec.event);
    db_undo_         = std::move(undo);
    sayListChange(
        trf("{}: Ctrl+Z takes them back while none has moves. Ctrl+K “Type the next game of {}” opens the "
            "first on the Board.",
            db_undo_->what, record.spec.event));
}

std::optional<App::EventPlace> App::boardEventPlace() const {
    if (!board_origin_ || board_origin_->linked) return std::nullopt;
    for (std::size_t e = 0; e < events_.size(); ++e) {
        if (events_[e].folder != board_origin_->folder) continue;
        for (std::size_t r = 0; r < events_[e].ids.size(); ++r)
            for (std::size_t b = 0; b < events_[e].ids[r].size(); ++b)
                if (events_[e].ids[r][b] == board_origin_->id) return EventPlace{e, r, b};
    }
    return std::nullopt;
}

void App::openEventGame(std::size_t event, std::size_t round, std::size_t board) {
    if (event >= events_.size() || round >= events_[event].ids.size() || board >= events_[event].ids[round].size())
        return;
    const auto& e = events_[event];
    auto& s       = shelf();
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].folder != e.folder) continue;
        const auto db = s.open(i);
        if (!db) return;
        const auto snap = db->snapshot();
        const auto id   = e.ids[round][board];
        if (id >= snap->games() || snap->deleted(id)) {
            boardToast(trf("Round {}, board {} of “{}” is no longer in “{}”", round + 1, board + 1, e.spec.event,
                           s.entries()[i].name));
            return;
        }
        BoardOrigin origin;
        origin.folder = e.folder;
        origin.name   = s.entries()[i].name;
        origin.id     = id;
        // A game left with changes not saved comes back with them.
        if (const auto copy = changedCopyOf(origin.folder, id)) {
            restoreRecentGame(*copy);
            board_origin_ = std::move(origin);
            page_         = Page::Board;
            return;
        }
        readOnBoard(study::importedPgn(snap->game(id)),
                    trf("{} · round {}, board {}", e.spec.event, round + 1, board + 1));
        board_origin_ = std::move(origin);
        board_.ply    = static_cast<int>(board_.game.moves.size());
        page_         = Page::Board;
        if (!views_.empty() && !view().holds(views::PageId::Board)) toStudyBoard();
        return;
    }
}

bool App::typeNextEventGame(std::size_t event, bool after_board) {
    loadEvents();
    if (event >= events_.size()) return false;
    const auto& e = events_[event];
    auto& s       = shelf();
    std::shared_ptr<const study::Snapshot> snap;
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (s.entries()[i].folder == e.folder)
            if (const auto db = s.open(i)) snap = db->snapshot();
    if (!snap) return false;
    // In round and board order, from the game on the Board when it is one of the event's.
    std::vector<std::pair<std::size_t, std::size_t>> order;
    for (std::size_t r = 0; r < e.ids.size(); ++r)
        for (std::size_t b = 0; b < e.ids[r].size(); ++b) order.emplace_back(r, b);
    std::size_t start = 0;
    const auto place  = boardEventPlace();
    if (after_board && place && place->event == event) {
        for (std::size_t k = 0; k < order.size(); ++k)
            if (order[k] == std::pair{place->round, place->board}) start = k + 1;
    }
    for (std::size_t n = 0; n < order.size(); ++n) {
        const auto [r, b] = order[(start + n) % order.size()];
        if (place && place->event == event && place->round == r && place->board == b) continue;
        const auto id = e.ids[r][b];
        if (id >= snap->games() || snap->deleted(id) || snap->row(id).plies > 0) continue;
        if (changedCopyOf(e.folder, id)) continue;  // begun, its changes not saved: in the recent games
        openEventGame(event, r, b);
        return true;
    }
    return false;
}

void App::drawEventStrip() {
    if (!chessBoard()) return;
    loadEvents();
    const auto place = boardEventPlace();
    if (!place) return;
    const auto& e = events_[place->event];
    auto& s       = shelf();
    std::shared_ptr<const study::Snapshot> snap;
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (s.entries()[i].folder == e.folder)
            if (const auto db = s.open(i)) snap = db->snapshot();
    if (!snap) return;
    std::size_t total = 0, typed = 0;
    for (const auto& r : e.ids)
        for (const auto id : r) {
            ++total;
            if (id < snap->games() && !snap->deleted(id) && snap->row(id).plies > 0) ++typed;
        }
    const auto& board = e.rounds[place->round][place->board];
    const auto name   = [&](int p) {
        return p >= 0 && p < static_cast<int>(e.spec.players.size()) ? e.spec.players[static_cast<std::size_t>(p)].name
                                                                     : std::string("?");
    };
    const ui::TopicRegion region(guide::topics::ScoreSheets);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, (ui::ACCENT & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 36));
    ImGui::BeginChild("##event_strip", ImVec2(0, 0),
                      ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PushTextWrapPos(0.0f);  // long names wrap within the strip, never past its edge
    ImGui::TextUnformatted(trf("{} · round {}, board {} · {} – {}", e.spec.event, place->round + 1, place->board + 1,
                               name(board.white), name(board.black))
                               .c_str());
    ImGui::PopTextWrapPos();
    const auto count = trf("{} of {} typed", typed, total);
    ui::sameLineOrWrap(ImGui::CalcTextSize(count.c_str()).x);
    ImGui::TextDisabled("%s", count.c_str());
    const char* rounds = event_grid_open_ ? TR("Rounds ▾") : TR("Rounds ▸");
    ui::sameLineOrWrap(rounds);
    if (ImGui::SmallButton(rounds)) event_grid_open_ = !event_grid_open_;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("Each game of the event by round and board: a click opens it"));
    const auto next = trf("{} · Ctrl+Enter", TR("Save and next"));
    ui::sameLineOrWrap(next.c_str());
    if (ImGui::SmallButton(next.c_str())) {
        if (board_.changes.any()) (void)saveBoardToDatabase();
        if (!board_.changes.any() && !typeNextEventGame(place->event, true))
            boardToast(trf("Every game of “{}” has its moves", e.spec.event));
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s",
                          TR("Saves the game into the database and opens the next one without moves, in round and "
                             "board order · the result: 1-0, 0-1 or 1/2 typed in the move field · Ctrl+← Ctrl+→ "
                             "the game before, after"));
    if (event_grid_open_) {
        std::size_t boards = 0;
        for (const auto& r : e.ids) boards = std::max(boards, r.size());
        if (ImGui::BeginTable("##event_grid", static_cast<int>(boards) + 1,
                              ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoPadOuterX)) {
            ImGui::TableSetupColumn("##round", ImGuiTableColumnFlags_WidthFixed, px(64));
            for (std::size_t b = 0; b < boards; ++b)
                ImGui::TableSetupColumn(trf("Board {}", b + 1).c_str(), ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();
            std::optional<std::pair<std::size_t, std::size_t>> open;
            for (std::size_t r = 0; r < e.ids.size(); ++r) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", trf("Round {}", r + 1).c_str());
                for (std::size_t b = 0; b < boards; ++b) {
                    ImGui::TableNextColumn();
                    if (b >= e.ids[r].size()) continue;
                    const auto id       = e.ids[r][b];
                    const bool shown    = r == place->round && b == place->board;
                    const bool has      = id < snap->games() && !snap->deleted(id) && snap->row(id).plies > 0;
                    const auto& pairing = e.rounds[r][b];
                    const auto text     = fmt::format("{} – {}##g{}_{}", shortName(name(pairing.white)),
                                                      shortName(name(pairing.black)), r, b);
                    if (has && !shown) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetColorU32(ImGuiCol_TextDisabled));
                    if (ImGui::Selectable(text.c_str(), shown)) open = std::pair{r, b};
                    if (has && !shown) ImGui::PopStyleColor();
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
                        ImGui::SetTooltip("%s", (shown ? TR("On the Board")
                                                 : has ? TR("Typed · a click opens it")
                                                       : TR("To type · a click opens it")));
                }
            }
            ImGui::EndTable();
            if (open) openEventGame(place->event, open->first, open->second);
        }
        ImGui::TextDisabled("%s", TR("Grey: typed · highlighted: on the Board · plain: to type"));
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void App::eventKeys() {
    const auto place = boardEventPlace();
    if (!place) return;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Enter) ||
        ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_KeypadEnter)) {
        if (board_.changes.any()) (void)saveBoardToDatabase();
        if (!board_.changes.any() && !typeNextEventGame(place->event, true))
            boardToast(trf("Every game of “{}” has its moves", events_[place->event].spec.event));
        return;
    }
    // The game before or after, in round and board order.
    const auto& e = events_[place->event];
    std::vector<std::pair<std::size_t, std::size_t>> order;
    for (std::size_t r = 0; r < e.ids.size(); ++r)
        for (std::size_t b = 0; b < e.ids[r].size(); ++b) order.emplace_back(r, b);
    const auto at = std::find(order.begin(), order.end(), std::pair{place->round, place->board});
    if (at == order.end()) return;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_LeftArrow) && at != order.begin())
        openEventGame(place->event, std::prev(at)->first, std::prev(at)->second);
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_RightArrow) && std::next(at) != order.end())
        openEventGame(place->event, std::next(at)->first, std::next(at)->second);
}

}  // namespace fcg
