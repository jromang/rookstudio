// The human-like opponent (#129, mockup M28, Main and Human): the opponent's way of playing on the Play page (its
// chips and what each does), the rating bands on the strength card in place of the slider, Maia's networks offered in
// place where the band's is missing (Enter downloads the nine), and their card in the engine picker of the Engines
// page, with their removal. The networks' files and their download are maia_play.hpp's; what leaves the machine: the
// files asked of github.com, at the click (R16), nothing else.

#include <algorithm>
#include <cmath>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "endgames.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "maia_play.hpp"
#include "play_rules.hpp"
#include "tablebases.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::chip;
using ui::wrapped;

// "11.5 MB", "1.26 MB": decimal megabytes, the language's decimal mark.
std::string megabytes(uint64_t bytes, int decimals) {
    auto text = fmt::format("{:.{}f}", static_cast<double>(bytes) / 1e6, decimals);
    switch (i18n::language()) {
        case i18n::Language::French:
        case i18n::Language::German:
        case i18n::Language::Spanish:
        case i18n::Language::Italian:
        case i18n::Language::Portuguese:
        case i18n::Language::Russian:
            std::replace(text.begin(), text.end(), '.', ',');
            break;
        default:
            break;
    }
    return trf("{} MB", text);
}

void progressBar(float fraction, float width) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float h   = px(6);
    const float y   = at.y + (ImGui::GetFrameHeight() - h) / 2;
    auto* dl        = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + width, y + h), ImGui::GetColorU32(ImGuiCol_FrameBg), h / 2);
    if (fraction > 0)
        dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + width * std::min(1.0f, fraction), y + h), ui::ACCENT, h / 2);
    ImGui::Dummy(ImVec2(width, ImGui::GetFrameHeight()));
}

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

}  // namespace

// ---------------------------------------------------------------------------
// The band

std::optional<int> App::lichessRapidRating() const {
    if (!lichess_account_ || !lichess_profile_.value) return std::nullopt;
    for (const auto& speed : lichess_profile_.value->speeds)
        if (speed.key == "rapid" && speed.games > 0 && speed.rating > 0) return speed.rating;
    return std::nullopt;
}

int App::humanBand() { return playBand(playSettings().band, ratingAgainstEngines(), lichessRapidRating()); }

bool App::maiaPresent(int band) {
    if (!maia_.bands) maia_.bands = maiaBands(storage_.root());
    return std::find(maia_.bands->begin(), maia_.bands->end(), band) != maia_.bands->end();
}

// ---------------------------------------------------------------------------
// The download

void App::downloadMaiaNetworks(std::vector<int> bands) {
    auto& m = maia_;
    if (m.job.valid()) return;
    readPickerCatalogue(false);
    const auto* set = maiaSet(picker_.catalogue);
    if (!set) {
        m.result       = TR("The catalogue has no Maia networks: try again once RookStudio has read it.");
        m.result_error = true;
        return;
    }
    m.result.clear();
    m.result_error = false;
    m.result_file.clear();
    m.removing = false;
    m.progress = std::make_shared<NetworksProgress>();
    m.cancel   = std::make_shared<std::atomic<bool>>(false);
    m.job = std::async(std::launch::async,
                       [profile = storage_.root(), set = *set, bands = std::move(bands), progress = m.progress,
                        cancel = m.cancel] { return downloadMaia(profile, set, bands, progress.get(), cancel.get()); });
}

void App::pollMaiaDownload() {
    auto& m = maia_;
    if (!isReady(m.job)) return;
    const auto r = m.job.get();
    m.bands.reset();  // what is in the profile now
    if (r.cancelled) {
        m.result       = TR("Stopped: what came is kept, the next try goes on from there.");
        m.result_error = false;
    } else if (!r.ok) {
        m.result       = trf("The download stopped: {}", r.error);
        m.result_error = true;
        m.result_file  = r.net.path;
    } else {
        m.result       = r.bands.size() == 1 ? trf("Maia {} is in your profile: its SHA-256 checked.", r.bands.front())
                                             : trn("{} network is in your profile, each checked by its SHA-256.",
                                                   "{} networks are in your profile, each checked by its SHA-256.",
                                                   r.bands.size(), r.bands.size());
        m.result_error = false;
    }
}

void App::drawMaiaDownload(int band, bool enter, bool one) {
    auto& m = maia_;
    readPickerCatalogue(false);
    const auto* set = maiaSet(picker_.catalogue);
    if (!set) return;
    if (m.job.valid()) {
        if (ImGui::Button(TR("Cancel##maia"))) *m.cancel = true;
        ImGui::SameLine();
        progressBar(static_cast<float>(m.progress->fraction()),
                    std::max(px(80), ImGui::GetContentRegionAvail().x * 0.3f));
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", trf("Maia {} · downloaded at {} %, each file checked", m.progress->band.load(),
                                      static_cast<int>(m.progress->fraction() * 100))
                                      .c_str());
    } else if (one) {
        // The band's network alone, as the practical chances weigh with it (#129).
        const auto* file = set->band(band);
        if (file && !maiaPresent(band)) {
            const bool pressed = enter && keyboard::plain() && keyboard::enterPressed();
            if (ui::primaryButton(
                    fmt::format("{}###maia_one", trf("Download it · {}", megabytes(file->size, 2))).c_str()) ||
                pressed)
                downloadMaiaNetworks({band});
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", enter ? TR("Enter") : "");
            ImGui::PushTextWrapPos();
            wrapped(trf("From github.com/{}, nothing else is sent.", set->repo.substr(0, set->repo.find('/'))), true);
            ImGui::PopTextWrapPos();
        }
    } else {
        std::vector<int> missing;
        for (const auto& f : set->files)
            if (!maiaPresent(f.band)) missing.push_back(f.band);
        uint64_t left = 0;
        for (const int b : missing) left += set->band(b) ? set->band(b)->size : 0;
        if (!missing.empty()) {
            const auto nine = missing.size() == set->files.size()
                                  ? trf("Download the nine · {}", megabytes(set->bytes(), 1))
                                  : trn("Download the {} missing · {}", "Download the {} missing · {}", missing.size(),
                                        missing.size(), megabytes(left, 1));
            const bool pressed = enter && keyboard::plain() && keyboard::enterPressed();
            if (ui::primaryButton(fmt::format("{}###maia_all", nine).c_str()) || pressed) downloadMaiaNetworks(missing);
            const auto* one = set->band(band);
            if (one && !maiaPresent(band)) {
                ImGui::SameLine();
                if (ImGui::Button(
                        fmt::format("{}###maia_one", trf("Only {} · {}", band, megabytes(one->size, 2))).c_str()))
                    downloadMaiaNetworks({band});
            }
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", enter ? TR("Enter") : "");
            ImGui::PushTextWrapPos();
            wrapped(trf("From github.com/{}, nothing else is sent.", set->repo.substr(0, set->repo.find('/'))), true);
            ImGui::PopTextWrapPos();
        }
    }
    if (!m.job.valid() && !m.result.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::PushStyleColor(ImGuiCol_Text, m.result_error ? ui::BAD : ui::GOOD);
        wrapped(m.result);
        ImGui::PopStyleColor();
        if (m.result_error) ui::pathTooltip(m.result_file);
        ImGui::PopTextWrapPos();
    }
}

// ---------------------------------------------------------------------------
// The Play page

void App::drawPlayWay(PlaySettings& s, bool& changed) {
    // F1: the section of the way chosen, and over each chip its own.
    const auto way_topic = [](PlayWay way) {
        switch (way) {
            case PlayWay::Human:
                return guide::topics::HumanLike;
            case PlayWay::Practical:
                return guide::topics::PracticalChances;
            case PlayWay::Tactics:
                return guide::topics::TacticsLeft;
            case PlayWay::Engine:
                break;
        }
        return guide::topics::PlayEngine;
    };
    const ui::TopicRegion topic(way_topic(s.way));
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Its way of playing"));
    ImGui::PopFont();
    bool first = true;
    for (const auto& w : playWays()) {
        const char* label = TR(w.label);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label).x + px(24), px(4));
        first = false;
        // The rules (#215): a way of chess's own greyed in a variant (Maia in Chess960 too), with why.
        const auto off = wayOff(s.rules, w.way);
        ImGui::BeginDisabled(!off.empty());
        if (chip(label, s.way == w.way && off.empty(), fmt::format("play_way{}", static_cast<int>(w.way)).c_str()) &&
            s.way != w.way) {
            s.way   = w.way;
            changed = true;
        }
        ImGui::EndDisabled();
        if (!off.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", off.c_str());
        ui::topic(way_topic(w.way));  // after its tooltip, which it ends with "F1: more in the guide"
    }
    ImGui::PushTextWrapPos();
    wrapped(trf(playWayInfo(s.way).text, humanBand()));
    ImGui::PopTextWrapPos();
    if (s.way == PlayWay::Tactics) drawPlayTactics(s, changed);  // the kind and how many (#216)
}

void App::drawPlayBands(PlaySettings& s, bool& changed) {
    const ui::TopicRegion topic(guide::topics::HumanLike);
    ui::beginCard("##play_strength");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Its strength"));
    ImGui::PopFont();
    const int band = humanBand();
    // At your level (#217, point 17): the band nearest the rating, following it; a band's chip leaves it.
    drawPlayBandLevelChip(s, changed);
    for (const int b : MAIA_BANDS) {
        const auto label = std::to_string(b);
        ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(4));
        if (chip(label.c_str(), b == band, fmt::format("play_band{}", b).c_str()) && (b != band || s.band == 0)) {
            s.band  = b;
            changed = true;
        }
        if (!maiaPresent(b)) tip(trf("Maia {}: not in your profile yet.", b));
    }
    // Where the band proposed comes from.
    const auto engines = ratingAgainstEngines();
    const auto rapid   = lichessRapidRating();
    const int proposed = proposedBand(engines, rapid);
    std::string from   = engines ? trf("The band nearest your rating against engines ({}), else your Lichess rapid "
                                       "rating, else 1500.",
                                       *engines)
                         : rapid ? trf("The band nearest your rating against engines, else your Lichess rapid rating "
                                       "({}), else 1500.",
                                       *rapid)
                                 : std::string(TR("The band nearest your rating against engines, else your Lichess "
                                                  "rapid rating, else 1500."));
    if (s.band != 0 && s.band != proposed) from += " " + trf("Proposed: {}; a chip chose {}.", proposed, s.band);
    ImGui::PushTextWrapPos();
    wrapped(from + " " +
                TR("These are Lichess ratings: those of the players whose games each band learnt from. Since it does "
                   "not search, the time control makes it neither stronger nor weaker."),
            true);
    ImGui::PopTextWrapPos();
    // Its network missing: offered here, in place (R7, R13).
    if (!maiaPresent(band)) {
        ImGui::Dummy(ImVec2(0, px(2)));
        ui::beginTinted("##maia_offer", ui::ACCENT);
        ImGui::PushTextWrapPos();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        wrapped(trf("Maia {} is not in your profile yet", band));
        ImGui::PopFont();
        wrapped(TR("Nine small networks, one a Lichess rating band, from their authors' release (CSSLab, GPL-3.0): "
                   "downloaded once with your agreement, each file checked by its SHA-256, kept in your profile; "
                   "never shipped with the program. No graphics card needed."),
                true);
        ImGui::PopTextWrapPos();
        drawMaiaDownload(band, playLock().empty());  // Enter downloads the nine
        ui::endTinted();
    } else if (!maia_.result.empty() || maia_.job.valid()) {
        drawMaiaDownload(band, false);  // the other bands still coming, or how the download ended
    }
    ui::endCard();
}

// ---------------------------------------------------------------------------
// An engine playing for practical chances (#129, point 5)

void App::drawPlayChances(const EngineEntry& engine, bool enter) {
    const ui::TopicRegion topic(guide::topics::PracticalChances);
    ui::beginCard("##play_strength");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Its strength"));
    ImGui::PopFont();
    ImGui::PushTextWrapPos();
    wrapped(
        TR("Full strength: it does not try to play worse, only to choose, among the moves that are as good, the "
           "hardest one for you."));
    const int band    = humanBand();
    const bool weighs = maiaPresent(band);
    if (weighs)
        wrapped(trf("Your replies are weighed by Maia {}: each by the share of the players of {} who would play it.",
                    band, band),
                true);
    wrapped(TR("Its time: what it would take for the move anyway, a third to find the moves as good as its best, the "
               "rest to weigh your replies to each; with 5 pieces or fewer and the tables on your disk, an instant. It "
               "does not think on your time."),
            true);
    const bool lines = std::any_of(engine.uci_options.begin(), engine.uci_options.end(), [](const UciOptionInfo& o) {
        return o.name == "MultiPV" && o.type == "spin" && o.max != "1";
    });
    if (!lines) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        wrapped(
            trf("{} has no MultiPV setting: it cannot list the moves as good as its best, and plays its best "
                "move. An engine of the picker has one (Gaia, Stockfish…).",
                engine.name));
        ImGui::PopStyleColor();
    }
    ImGui::PopTextWrapPos();
    // Without the band's network each reply counts one, and a direct threat weighs too much (a pawn attacking a
    // knight: 39 replies of 42 "losing"): the network offered in place, as the human-like opponent offers it (R7,
    // R13). Nothing is downloaded before that gesture.
    if (!weighs) {
        ImGui::Dummy(ImVec2(0, px(2)));
        ui::beginTinted("##chances_maia", ui::ACCENT);
        ImGui::PushTextWrapPos();
        wrapped(
            trf("Weighed by Maia {}, your replies count by how often players of your level play them; without it "
                "each counts one, and a direct threat weighs too much.",
                band));
        ImGui::PopTextWrapPos();
        drawMaiaDownload(band, enter, true);
        ui::endTinted();
    } else if (!maia_.result.empty() || maia_.job.valid()) {
        drawMaiaDownload(band, false, true);  // how the download ended
    }
    ui::endCard();
}

void App::chancesSetup(BoardMatchSetup& setup) {
    auto& c = setup.chances;
    c.on    = true;
    // The user's replies weighed by the band's network, when it is in the profile; nothing is downloaded for it.
    if (const int band = humanBand(); maiaPresent(band)) c.maia = maiaNetwork(storage_.root(), band);
    // The disk's tables, from the game's thread under their lock: not while a tournament of this process holds them.
    const auto paths = endgameTablesPaths();
    if (!paths.empty() && diskTablesPieces() >= 3) {
        c.tables_off = chances_tables_off_;
        c.tables_off->store(diskTablesLocked());
        c.tables = [paths](const chess::Board& board) -> std::optional<lichess::Tablebase> {
            const auto lock = lockSyzygy();
            return probeDiskTables(board, paths, false);
        };
    }
}

// ---------------------------------------------------------------------------
// The engine picker's card

void App::drawMaiaPickerCard() {
    const ui::TopicRegion topic(guide::topics::HumanLike);
    readPickerCatalogue(false);
    const auto* set = maiaSet(picker_.catalogue);
    if (!set) return;
    auto& m = maia_;
    pollMaiaDownload();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(ui::CARD_BG));
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(14), px(12)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(10));
    if (m.scroll) {
        ImGui::SetScrollHereY(0.0f);
        m.scroll = false;
    }
    ImGui::BeginChild("##maia_card", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY,
                      ImGuiWindowFlags_NoScrollbar);
    // Its name and what it is, its source and licence at the right.
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.08f);
    ImGui::TextUnformatted(set->name.c_str());
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                       trf("human-like moves, from {} to {}", set->files.front().band, set->files.back().band).c_str());
    const auto source = fmt::format("{} · {} · {}", set->repo.substr(0, set->repo.find('/')), set->licence, set->tag);
    ImGui::SameLine(
        std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(source.c_str()).x));
    ImGui::TextColored(ui::MUTED4, "%s", source.c_str());
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(
        TR("Nine small networks, one a Lichess rating band, each learnt from the games of its band's "
           "players: it plays the move one of them would play, mistakes included, and the same "
           "move every time in the same position."));
    ImGui::PopTextWrapPos();
    // The bands, their sizes, those in the profile.
    const int columns = std::max(
        1, std::min(static_cast<int>(set->files.size()), static_cast<int>(ImGui::GetContentRegionAvail().x / px(62))));
    if (ImGui::BeginTable("##maia_bands", columns, ImGuiTableFlags_SizingStretchSame)) {
        for (const auto& f : set->files) {
            ImGui::TableNextColumn();
            const bool have = maiaPresent(f.band);
            const auto at   = ImGui::GetCursorScreenPos();
            const float w   = ImGui::GetContentRegionAvail().x;
            const float h   = ImGui::GetTextLineHeight() * 2 + px(8);
            ImGui::GetWindowDrawList()->AddRectFilled(
                at, ImVec2(at.x + w, at.y + h),
                have ? ui::mix(ui::GOOD, ui::CARD_BG, 0.85f) : ui::mix(ui::ACCENT, ui::CARD_BG, 0.88f), px(6));
            const auto top    = std::to_string(f.band);
            const auto bottom = have ? std::string(TR("in your profile")) : megabytes(f.size, 2);
            ImGui::SetCursorScreenPos(ImVec2(at.x + (w - ImGui::CalcTextSize(top.c_str()).x) / 2, at.y + px(4)));
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", top.c_str());
            ImGui::SetCursorScreenPos(ImVec2(at.x + (w - ImGui::CalcTextSize(bottom.c_str()).x) / 2,
                                             at.y + px(4) + ImGui::GetTextLineHeight()));
            ImGui::TextColored(ui::MUTED4, "%s", bottom.c_str());
            ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + h + px(2)));
            ImGui::Dummy(ImVec2(w, 0));
        }
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos(0);
    ImGui::TextColored(ui::MUTED4, "%s",
                       trf("{} in all · each file checked by its SHA-256 · kept in your profile · no graphics card "
                           "needed",
                           megabytes(set->bytes(), 1))
                           .c_str());
    ImGui::PopTextWrapPos();
    // Its download, or what the profile has and its removal (R5: what goes said before it goes).
    const auto have = maia_.bands ? *maia_.bands : maiaBands(storage_.root());
    if (m.removing) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::PushTextWrapPos(0);
        wrapped(trn("Delete the {} network from your profile ({})? It can be downloaded again.",
                    "Delete the {} networks from your profile ({})? They can be downloaded again.", have.size(),
                    have.size(), megabytes(maiaBytes(storage_.root()), 1)));
        ui::pathTooltip(maiaFolder(storage_.root()));
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        if (ImGui::Button(TR("Delete them##maia"))) {
            std::string error;
            if (!removeMaiaNetworks(storage_.root(), error)) {
                m.result       = trf("Cannot delete the networks: {}", error);
                m.result_error = true;
            } else {
                m.result       = TR("The networks are deleted from your profile.");
                m.result_error = false;
            }
            m.bands.reset();
            m.removing = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(TR("Keep them##maia")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) m.removing = false;
    } else {
        drawMaiaDownload(have.empty() ? MAIA_DEFAULT_BAND : humanBand(), false);
        if (!have.empty() && !m.job.valid()) {
            if (have.size() == set->files.size()) {
                ImGui::BeginDisabled();
                ImGui::Button(TR("In your profile##maia"));
                ImGui::EndDisabled();
                ImGui::SameLine();
            }
            if (ImGui::Button(TR("Remove…##maia"))) m.removing = true;
            tip(
                TR("The networks deleted from your profile, after a word on what goes; the human-like opponent then "
                   "offers them again."));
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

}  // namespace fcg
