// FIDE's list browsed (#225, mockup M32, board "Players"): Maintenance › FIDE's rating list › Browse, or Ctrl+K "FIDE
// list", in place of the Databases page (Esc goes back). The month's list as the user downloaded it (never sent
// anywhere), its active players rated at a speed, ranked; chips for the user's federation or all, women, juniors (20
// and under), seniors (50 and over, 65 and over), the biggest rises; a speed menu that ranks. "Month" is the change
// since the month before, kept in short when a new list replaced it (study/fide_list.hpp). Enter opens a player's
// FIDE card, D their dossier when the databases have games of theirs, Ctrl+F finds a name. The rows are made in the
// background at each change (about 40 ms for a list of FIDE's size), the rows before shown meanwhile.

#include <algorithm>
#include <future>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <study/dossier.hpp>
#include <study/players.hpp>
#include <study/query.hpp>

#include "app.hpp"
#include "console.hpp"
#include "country_names.hpp"
#include "fide_rating_list.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The speed within a sentence.
const char* speedWord(int speed) { return speed == 1 ? TR("rapid") : speed == 2 ? TR("blitz") : TR("standard"); }

}  // namespace

std::shared_ptr<const study::FidePrevious> App::fidePrevious() {
    if (!fide_previous_read_) {
        fide_previous_read_ = true;
        const auto file     = fide::previousFile(storage_.root());
        std::error_code ec;
        if (std::filesystem::is_regular_file(file, ec)) {
            try {
                fide_previous_ = std::make_shared<const study::FidePrevious>(file);
            } catch (const std::exception& e) {
                Console::instance().add(trf("The month before FIDE's list cannot be read: {}", e.what()), true);
            }
        }
    }
    return fide_previous_;
}

std::string App::ownFederation() {
    if (own_federation_read_) return own_federation_;
    own_federation_read_ = true;
    own_federation_.clear();
    if (auto chosen = storage_.fideFederation(); !chosen.empty()) return own_federation_ = chosen;
    // The federation of the user's names on the list, when one player of the list has one of them.
    if (const auto list = fideList()) {
        for (const auto& name : player_names_) {
            const auto parts = study::nameParts(name);
            std::vector<std::string> found;
            for (const auto i : list->bySurname(parts.surname)) {
                const auto p = list->player(i);
                if (study::givenCompatible(study::nameParts(p.name).given, parts.given)) found.push_back(p.federation);
            }
            if (found.size() == 1 && !found.front().empty()) return own_federation_ = found.front();
        }
    }
    // Nothing else known: none rather than a guess; the chip asks for one.
    return own_federation_;
}

void App::openFideBrowse() {
    page_ = Page::Databases;
    if (!fide_browse_) fide_browse_ = FideBrowse{};
    fide_browse_->shown = true;
    fide_browse_->said.clear();
    if (dossier_) dossier_->shown = false;
}

bool App::openFideDossier(int64_t id, const std::string& name, int born) {
    // Their games: by their FIDE id in a table of names, or their name as the list writes it (as the dossier finds
    // them); else by a name their FIDE card was confirmed for, as a database writes it.
    study::DossierSubject subject;
    subject.name         = name;
    subject.fide         = id;
    subject.born         = born;
    auto& s              = shelf();
    const auto confirmed = fideCards().namesOf(id);
    std::string spelling;
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        const auto db = s.open(i);
        if (!db) continue;
        const auto snapshot = db->snapshot();
        if (!study::findSubject(s.entries()[i].name, snapshot, subject).spellings.empty()) {
            openDossier(std::move(subject));
            return true;
        }
        if (spelling.empty() && !confirmed.empty())
            for (uint32_t n = 0; n < snapshot->names() && spelling.empty(); ++n)
                if (std::find(confirmed.begin(), confirmed.end(), lichess::fideNameKey(snapshot->name(n))) !=
                    confirmed.end())
                    spelling = std::string(snapshot->name(n));
    }
    if (spelling.empty()) return false;
    subject.name = spelling;
    openDossier(std::move(subject));
    return true;
}

void App::drawFideBrowse() {
    auto& b = *fide_browse_;
    const ui::TopicRegion topic(guide::topics::FideBrowse);
    const bool popup  = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
    const bool typing = ImGui::GetIO().WantTextInput;

    // Where it is, and the way back: Esc, unless a name is being typed (Esc empties it first) or it closed the card
    // (ImGui closes a popup on Esc before the page reads it).
    const bool card_just_closed = b.popup_frame >= ImGui::GetFrameCount() - 1;
    bool escape                 = !popup && !card_just_closed && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (escape && typing && b.find[0] != 0) {
        b.find.fill(0);
        escape = false;
    }
    if (ui::iconButton("fide_browse_back", ui::Icon::Back, care_ ? TR("Maintenance") : TR("Databases")) || escape) {
        b.shown = false;
        if (b.cancel) *b.cancel = true;
        return;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("›");
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("FIDE's rating list"));
    ImGui::SameLine();
    ImGui::TextDisabled("›");
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("Browse"));
    ImGui::SameLine(0, px(16));
    ImGui::TextDisabled("%s", TR("Esc"));
    ImGui::SameLine();
    ui::guideLink("fide_browse_help", guide::topics::FideBrowse);

    const auto list = fideList();
    if (!list) {
        ImGui::Dummy(ImVec2(0, px(8)));
        ui::beginCard("fide_browse_none");
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(TR("No FIDE list in your profile yet."));
        ImGui::TextDisabled("%s", TR("Download it from Maintenance › FIDE's rating list (a zip of about 43 MB, once a "
                                     "month when you ask): it stays on your machine, never sent nor shared."));
        ImGui::PopTextWrapPos();
        if (ImGui::Button(TR("Maintenance"))) {
            b.shown = false;
            openCare(db_selected_, CarePart::Names);
        }
        ui::endCard();
        return;
    }
    const auto previous = fidePrevious();

    // The query: the rows made again in the background when it changes, those before shown meanwhile.
    study::FideBrowseQuery q;
    q.speed       = b.speed;
    q.federation  = b.own_federation ? ownFederation() : std::string();
    q.women       = b.women;
    q.age         = b.age;
    q.rises       = b.rises && previous;
    q.name        = study::foldText(b.find.data());
    const auto of = fmt::format("{}|{}|{}|{}|{}|{}|{}|{}|{}", list->info().month, previous ? previous->month() : "",
                                q.speed, q.federation, q.women, static_cast<int>(q.age), q.rises, q.name,
                                static_cast<const void*>(list.get()));
    if (b.job.valid() && b.job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto rows = b.job.get();
        if (b.job_of == of) {
            b.rows    = std::move(rows);
            b.rows_of = b.job_of;
            b.row     = std::min(b.row, b.rows.empty() ? std::size_t{0} : b.rows.size() - 1);
        }
    }
    if (b.rows_of != of && (!b.job.valid() || b.job_of != of)) {
        if (b.cancel) *b.cancel = true;  // the one before: its rows no longer wanted
        b.cancel = std::make_shared<std::atomic<bool>>(false);
        b.job_of = of;
        if (b.job.valid()) jobs_.park(std::move(b.job));
        b.job = std::async(std::launch::async, [list, previous, q, cancel = b.cancel] {
            return study::browseFideList(*list, previous.get(), q, cancel.get());
        });
        if (b.rows_of.empty() || b.rows_of.substr(0, b.rows_of.find('|')) != list->info().month) b.row = 0;
    }
    const bool making = b.rows_of != of;

    // Its title: the month, how many.
    ImGui::Dummy(ImVec2(0, px(4)));
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.2f);
    // Its own message, not the dossier's "FIDE's list of {}" within a sentence: a title may be capitalised.
    ImGui::TextUnformatted(trf("FIDE's rating list of {}", fide::monthText(list->info().month)).c_str());
    ImGui::PopFont();
    ImGui::SameLine(0, px(12));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", making && b.rows.empty()
                                  ? TR("Ranking…")
                                  : trn("{} active player rated in {}", "{} active players rated in {}", b.rows.size(),
                                        ui::exactCount(b.rows.size()), speedWord(b.speed))
                                        .c_str());

    // The chips: the user's federation or all, women, juniors, seniors, the biggest rises; the speed's menu.
    const auto fed = ownFederation();
    if (fed.empty()) b.own_federation = false;
    const auto fed_label = fed.empty() ? std::string(TR("Your federation…")) : federationLabel(fed);
    if (ui::chip(fed_label.c_str(), b.own_federation, "fed_own")) {
        if (fed.empty())
            ImGui::OpenPopup("##fide_federations");
        else
            b.own_federation = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Your federation: the one chosen with ▾, else that of your names (Settings › Your "
                                   "names) on the list; when neither is known, choose it here."));
    ImGui::SameLine(0, px(2));
    if (ImGui::SmallButton("▾##fed_menu")) ImGui::OpenPopup("##fide_federations");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Another federation, kept in your profile"));
    if (const ui::Popup menu("##fide_federations"); menu) {
        static std::array<char, 32> filter{};
        if (ImGui::IsWindowAppearing()) {
            filter.fill(0);
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(px(220));
        ImGui::InputTextWithHint("##fed_filter", TR("Filter: a code or a name"), filter.data(), filter.size());
        const auto folded = study::foldText(filter.data());
        ImGui::BeginChild("##fed_list", ImVec2(px(260), px(280)));
        for (const auto& code : list->federations()) {
            if (code.empty()) continue;
            const auto label = fmt::format("{} · {}", code, federationLabel(code));
            if (!folded.empty() && study::foldText(label).find(folded) == std::string::npos) continue;
            if (ImGui::Selectable(label.c_str(), code == fed)) {
                own_federation_      = code;
                own_federation_read_ = true;
                if (!options_.scripted) storage_.setFideFederation(code);
                b.own_federation = true;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndChild();
    }
    ImGui::SameLine();
    if (ui::chip(TR("All federations"), !b.own_federation, "fed_all")) b.own_federation = false;
    ImGui::SameLine();
    if (ui::chip(TR("Women"), b.women, "women")) b.women = !b.women;
    ImGui::SameLine();
    const auto age = [&](const char* label, study::FideAge a, const char* id, const char* tip) {
        if (ui::chip(label, b.age == a, id)) b.age = b.age == a ? study::FideAge::Any : a;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
        ImGui::SameLine();
    };
    age(TR("Juniors (20 and under)"), study::FideAge::Juniors, "juniors",
        TR("By FIDE's rule on the birth year: 20 or under in the list's year (born in it less 20, or after)."));
    age(TR("Seniors (50 and over)"), study::FideAge::Seniors50, "seniors50",
        TR("By FIDE's rule on the birth year: 50 or over in the list's year."));
    age(TR("Seniors (65 and over)"), study::FideAge::Seniors65, "seniors65",
        TR("By FIDE's rule on the birth year: 65 or over in the list's year."));
    ImGui::BeginDisabled(!previous);
    if (ui::chip(TR("The biggest rises"), b.rises && previous, "rises")) b.rises = !b.rises;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", previous ? trf("Since the list of {}: those not rated then left out.",
                                               fide::monthText(previous->month()))
                                               .c_str()
                                         : TR("No month before is kept yet: it is, in short, when the next list you "
                                              "download replaces this one. The rises and “Month” come then."));
    ImGui::SameLine(0, px(16));
    // FIDE's speeds, each its own message: "Standard" alone is also the variant and a profile, which a language may
    // say otherwise ("classical").
    const char* speeds[] = {TR("Standard rating"), TR("Rapid rating"), TR("Blitz rating")};
    float speeds_w       = px(120);
    for (const char* s : speeds)
        speeds_w = std::max(speeds_w,
                            ImGui::CalcTextSize(s).x + ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2);
    ImGui::SetNextItemWidth(speeds_w);
    ImGui::Combo("##fide_speed", &b.speed, speeds, 3);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The speed ranked: its active rated players, the highest first"));

    // Ctrl+F: a name.
    ImGui::SetNextItemWidth(std::min(px(320), ImGui::GetContentRegionAvail().x));
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_F) || std::exchange(b.find_focus, false))
        ImGui::SetKeyboardFocusHere();
    ImGui::InputTextWithHint("##fide_find", TR("Find a name · Ctrl+F"), b.find.data(), b.find.size());
    const bool list_keys = !typing || ImGui::IsItemActive();
    if (making) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("Ranking…"));
    }
    if (!b.said.empty()) {
        ImGui::SameLine(0, px(12));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", b.said.c_str());
    }

    // The table: a clipped list of the rows.
    std::optional<std::size_t> card, dossier;
    const auto& rows     = b.rows;
    const float help_h   = ImGui::GetTextLineHeightWithSpacing() * 2.8f;
    constexpr auto flags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                           ImGuiTableFlags_SizingFixedFit;
    if (ImGui::BeginTable("##fide_rows", 8, flags, ImVec2(0, -help_h))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(TR("Rank"), ImGuiTableColumnFlags_WidthFixed, px(64));
        ImGui::TableSetupColumn(TR("Name"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Title"), ImGuiTableColumnFlags_WidthFixed, px(48));
        ImGui::TableSetupColumn(TR("Born"), ImGuiTableColumnFlags_WidthFixed, px(48));
        ImGui::TableSetupColumn(TR("Std"), ImGuiTableColumnFlags_WidthFixed, px(52));
        ImGui::TableSetupColumn(TR("Rapid"), ImGuiTableColumnFlags_WidthFixed, px(52));
        ImGui::TableSetupColumn(TR("Blitz"), ImGuiTableColumnFlags_WidthFixed, px(52));
        ImGui::TableSetupColumn(TR("Month"), ImGuiTableColumnFlags_WidthFixed,
                                std::max(px(60), ImGui::CalcTextSize(TR("new entry")).x));
        ImGui::TableHeadersRow();
        if (ImGui::TableGetHoveredColumn() == 7 && ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", previous ? trf("The change since the list of {}, at the speed ranked",
                                                   fide::monthText(previous->month()))
                                                   .c_str()
                                             : TR("The change of a month comes with the next list you download"));
        if (!rows.empty() && list_keys && !popup) {
            const auto owner = ImGui::GetID("##fide_keys");
            for (const auto key : {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_PageUp, ImGuiKey_PageDown,
                                   ImGuiKey_Home, ImGuiKey_End, ImGuiKey_Enter, ImGuiKey_KeypadEnter})
                ImGui::SetKeyOwner(key, owner);
            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) b.row = std::min(b.row + 1, rows.size() - 1);
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && b.row > 0) --b.row;
            if (ImGui::IsKeyPressed(ImGuiKey_PageDown)) b.row = std::min(b.row + 20, rows.size() - 1);
            if (ImGui::IsKeyPressed(ImGuiKey_PageUp)) b.row = b.row > 20 ? b.row - 20 : 0;
            if (!typing && ImGui::IsKeyPressed(ImGuiKey_Home)) b.row = 0;
            if (!typing && ImGui::IsKeyPressed(ImGuiKey_End)) b.row = rows.size() - 1;
            if (keyboard::enterPressed()) card = b.row;
            if (!typing && !ImGui::GetIO().KeyCtrl && !ImGui::GetIO().KeyAlt && ImGui::IsKeyPressed(ImGuiKey_D, false))
                dossier = b.row;
        }
        const bool moved = ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_UpArrow) ||
                           ImGui::IsKeyPressed(ImGuiKey_PageDown) || ImGui::IsKeyPressed(ImGuiKey_PageUp) ||
                           ImGui::IsKeyPressed(ImGuiKey_Home) || ImGui::IsKeyPressed(ImGuiKey_End);
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(rows.size()));
        if (!rows.empty()) clipper.IncludeItemByIndex(static_cast<int>(b.row));
        while (clipper.Step()) {
            for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
                const auto& row = rows[static_cast<std::size_t>(r)];
                const auto p    = list->row(row.index);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(r);
                const bool chosen = static_cast<std::size_t>(r) == b.row;
                if (ImGui::Selectable(ui::exactCount(static_cast<uint64_t>(r) + 1).c_str(), chosen,
                                      ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                    b.row = static_cast<std::size_t>(r);
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) card = b.row;
                }
                if (chosen && moved) ImGui::SetScrollHereY();
                ImGui::PopID();
                ImGui::TableNextColumn();
                const auto name = list->name(row.index);
                ImGui::TextUnformatted(name.data(), name.data() + name.size());
                ImGui::TableNextColumn();
                if (const auto title = study::FideList::titleName(p.title); !title.empty())
                    ImGui::TextUnformatted(title.data(), title.data() + title.size());
                ImGui::TableNextColumn();
                if (p.born) ImGui::TextDisabled("%u", static_cast<unsigned>(p.born));
                for (int s = 0; s < 3; ++s) {
                    ImGui::TableNextColumn();
                    const auto rating = p.ratings[static_cast<std::size_t>(s)];
                    if (rating == 0)
                        ImGui::TextDisabled("–");
                    else if (s == b.speed)
                        ImGui::Text("%u", static_cast<unsigned>(rating));
                    else
                        ImGui::TextDisabled("%u", static_cast<unsigned>(rating));
                }
                ImGui::TableNextColumn();
                if (!previous)
                    ImGui::TextDisabled("–");
                else if (!row.known)
                    ImGui::TextDisabled("%s", TR("new entry"));
                else if (row.change > 0)
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::GOOD), "+%d", row.change);
                else if (row.change < 0)
                    ImGui::TextDisabled("−%d", -row.change);
                else
                    ImGui::TextDisabled("0");
            }
        }
        ImGui::EndTable();
    }
    if (rows.empty() && !making) ImGui::TextDisabled("%s", TR("No player of the list has what the chips ask."));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled(
        "%s", previous
                  ? trf("Enter: their FIDE card; D: their dossier, when your databases have games of theirs; Ctrl+F "
                        "finds a name. The list of {} is kept in short ({}) for “Month” and the rises.",
                        fide::monthText(previous->month()), formatBytes(fide::previousBytes(storage_.root())))
                        .c_str()
                  : TR("Enter: their FIDE card; D: their dossier, when your databases have games of theirs; Ctrl+F "
                       "finds a name. The month before is kept in short when the next list you download replaces "
                       "this one: “Month” and the rises come then."));
    ImGui::PopTextWrapPos();

    // A row opened: the card from the list (nothing asked), or the dossier.
    if (card && *card < rows.size()) {
        const auto i = rows[*card].index;
        const auto p = list->player(i);
        lichess::FideCard c;
        c.id         = p.id;
        c.name       = std::string(p.name);
        c.title      = p.title;
        c.federation = p.federation;
        c.year       = p.born;
        c.standard   = p.standard;
        c.rapid      = p.rapid;
        c.blitz      = p.blitz;
        c.inactive   = p.inactive;
        b.said.clear();
        showFideCard(std::move(c), std::string(p.name));
    }
    if (dossier && *dossier < rows.size()) {
        const auto p = list->player(rows[*dossier].index);
        b.said.clear();
        if (!openFideDossier(p.id, std::string(p.name), p.born))
            b.said =
                trf("No game of {} in your databases (by their FIDE id, their name, or a name confirmed on their "
                    "FIDE card).",
                    std::string(p.name));
    }
    drawFidePopup();
    if (ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) b.popup_frame = ImGui::GetFrameCount();
}

}  // namespace fcg
