// Spelling in the Board's comment field (#183, mockup M24, board "Annotator", point 9): the words hunspell does not
// know in the comment's language underlined while it is written (the tab's language, the interface's for a plain
// comment), a right click's close words, "Add to the dictionary" (a file per language in the profile) and "Ignore here"
// (the session); without a dictionary, a line under the field offers it, downloaded only when asked, its license and
// size shown first. Settings › Appearance › Spelling lists the dictionaries, each with its remove button.

#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

// The ids of the field's offer, past the fold marks' (board_page.hpp).
constexpr int SPELL_OFFER_ID = FOLD_IDS + (1 << 24);
constexpr int SPELL_LATER_ID = SPELL_OFFER_ID + 1;

std::string megabytes(uint64_t bytes) { return trf("{:.1f} MB", static_cast<double>(bytes) / 1e6); }

NotationItem chip(std::string text, ImU32 colour, int id, float indent) {
    NotationItem c;
    c.kind   = NotationItem::Kind::Text;
    c.chip   = id >= 0;
    c.text   = std::move(text);
    c.colour = colour;
    c.id     = id;
    c.indent = indent;
    return c;
}

}  // namespace

spelling::Dictionary* App::spellDictionary(const std::string& lang) {
    auto& s = spell_;
    // A download ended: its dictionary read at once, or why it failed said.
    if (spell_job_.ready()) {
        const auto error = spell_job_.take();
        if (error.empty()) {
            s.failed.erase(s.downloading);
            s.loaded.erase(s.downloading);
        } else {
            s.download_error = error == "cancelled" ? std::string() : error;
        }
        s.downloading.clear();
    }
    if (const auto it = s.loaded.find(lang); it != s.loaded.end()) return it->second.get();
    if (s.failed.count(lang) != 0 || (!s.downloading.empty() && s.downloading == lang)) return nullptr;
    const auto* info = spelling::dictionaryFor(lang);
    if (!info || !spelling::installed(storage_.root(), *info)) return nullptr;
    // Read in the background (a large one takes a moment), the user's words added to it.
    auto job = spell_loads_.find(info->lang.data());
    if (job == spell_loads_.end()) {
        job = spell_loads_.emplace(std::string(info->lang), Job<std::shared_ptr<spelling::Dictionary>>(jobs_)).first;
        job->second.start([profile = storage_.root(), code = std::string(info->lang)] {
            std::shared_ptr<spelling::Dictionary> d =
                spelling::Dictionary::load(spelling::affFile(profile, code), spelling::dicFile(profile, code));
            if (d)
                for (const auto& w : spelling::readPersonalWords(spelling::personalFile(profile, code))) d->add(w);
            return d;
        });
        return nullptr;
    }
    if (!job->second.ready()) return nullptr;
    auto d = job->second.take();
    spell_loads_.erase(job);
    if (!d) {
        s.failed.insert(lang);
        return nullptr;
    }
    ++s.generation;
    return (s.loaded[lang] = std::move(d)).get();
}

void App::spellField(NotationItem& field, std::vector<NotationItem>& after, float indent) {
    auto& b = board_;
    auto& s = spell_;
    if (!b.comment_edit) return;
    const auto& e     = *b.comment_edit;
    const auto lang   = tabLanguage(e, e.tab);
    const auto* info  = spelling::dictionaryFor(lang);
    const auto name   = i18n::nameOf(lang);
    const bool chosen = s.put_off.count(info ? std::string(info->lang) : lang) != 0;
    if (!info) {
        // Chinese has no dictionary of words; nor has a language the program does not offer one for.
        if (!chosen && !std::string_view(field.field).empty())
            after.push_back(chip(trf("No spelling dictionary for {}", name), ui::MUTED, -1, indent));
        return;
    }
    if (!spelling::installed(storage_.root(), *info)) {
        if (!s.downloading.empty() && s.downloading == info->lang) {
            const auto& st   = spell_job_.state();
            const auto total = std::max<uint64_t>(st.size.load(), 1);
            after.push_back(chip(trf("Downloading the {} dictionary… {} %", name,
                                     std::min<uint64_t>(100, st.bytes.load() * 100 / total)),
                                 ui::MUTED, -1, indent));
        } else if (!s.download_error.empty()) {
            after.push_back(chip(trf("The dictionary could not be downloaded: {} · try again…", s.download_error),
                                 ui::BAD, SPELL_OFFER_ID, indent));
        } else if (!chosen) {
            after.push_back(
                chip(trf("Check the spelling: download the {} dictionary ({})…", name, megabytes(info->size())),
                     ui::ACCENT, SPELL_OFFER_ID, indent));
            after.push_back(chip(TR("Not now"), ui::MUTED, SPELL_LATER_ID, indent));
        }
        return;
    }
    auto* dictionary = spellDictionary(std::string(info->lang));
    if (!dictionary) return;
    // Checked again only when the text, its language or the words known changed.
    const std::string text = field.field;
    std::vector<std::string> skip;
    for (const char* tag : {"White", "Black", "Annotator"})
        for (auto& w : spelling::nameWords(b.tree.main.header(tag))) skip.push_back(std::move(w));
    if (text != s.text || info->lang != s.lang || skip != s.skip || s.generation != s.checked_generation) {
        const auto start = std::chrono::steady_clock::now();
        s.unknown        = spelling::unknownWords(*dictionary, text, skip, s.ignored);
        s.ms             = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        s.text           = text;
        s.lang           = std::string(info->lang);
        s.skip           = std::move(skip);
        s.checked_generation = s.generation;
    }
    for (const auto& w : s.unknown) field.underlines.emplace_back(w.begin, w.end);
}

bool App::spellEvents(int clicked, int hovered, std::optional<std::size_t> right_click) {
    auto& b = board_;
    auto& s = spell_;
    if (!b.comment_edit) {
        s.menu.reset();
        s.card.clear();
        return false;
    }
    const auto lang = tabLanguage(*b.comment_edit, b.comment_edit->tab);
    if (hovered == SPELL_OFFER_ID)
        ImGui::SetTooltip("%s", TR("A free dictionary of the comment's language: its license and size show before "
                                   "anything is downloaded. Other programs call it the spelling checker."));
    else if (hovered == SPELL_LATER_ID)
        ImGui::SetTooltip("%s", TR("Not offered again until RookStudio is closed; Settings › Appearance › Spelling "
                                   "downloads it at any time."));
    if (clicked == SPELL_OFFER_ID) {
        if (const auto* info = spelling::dictionaryFor(lang)) {
            s.card = std::string(info->lang);
            s.download_error.clear();
            ImGui::OpenPopup("##spell_card");
        }
    } else if (clicked == SPELL_LATER_ID) {
        const auto* info = spelling::dictionaryFor(lang);
        s.put_off.insert(info ? std::string(info->lang) : lang);
        s.refocus = true;
        return true;
    }
    // A right click on a word underlined: its close words.
    if (right_click && !s.menu) {
        for (const auto& w : s.unknown) {
            if (*right_click < w.begin || *right_click >= w.end || w.end > s.text.size()) continue;
            SpellState::Menu m;
            m.begin = w.begin;
            m.end   = w.end;
            m.word  = s.text.substr(w.begin, w.end - w.begin);
            m.lang  = s.lang;
            if (const auto it = s.loaded.find(s.lang); it != s.loaded.end()) m.close = it->second->suggest(m.word, 5);
            s.menu = std::move(m);
            ImGui::OpenPopup("##spell_menu");
            break;
        }
    }
    return s.menu.has_value() || !s.card.empty();
}

void App::drawSpellPopups() {
    auto& b = board_;
    auto& s = spell_;
    // The words close to the one underlined, the user's dictionary, or ignored for the session.
    if (s.menu) {
        if (!ImGui::BeginPopup("##spell_menu")) {
            s.menu.reset();
            s.refocus = true;
        } else {
            const auto m = *s.menu;
            ImGui::TextDisabled("%s", m.word.c_str());
            ImGui::Separator();
            std::optional<std::string> replace;
            for (const auto& c : m.close)
                if (ImGui::MenuItem(c.c_str())) replace = c;
            if (m.close.empty()) ImGui::TextDisabled("%s", TR("No close word"));
            ImGui::Separator();
            bool done = false;
            if (ImGui::MenuItem(TR("Add to the dictionary"))) {
                (void)spelling::addPersonalWord(spelling::personalFile(storage_.root(), m.lang), m.word);
                if (const auto it = s.loaded.find(m.lang); it != s.loaded.end()) it->second->add(m.word);
                ++s.generation;
                done = true;
            }
            ImGui::SetItemTooltip("%s",
                                  trf("Kept in your profile, for every comment in {}", i18n::nameOf(m.lang)).c_str());
            ui::topic(guide::topics::AnnotatorTools);
            if (ImGui::MenuItem(TR("Ignore here"))) {
                s.ignored.insert(m.word);
                ++s.generation;
                done = true;
            }
            ImGui::SetItemTooltip("%s", TR("Not underlined again until RookStudio is closed"));
            ui::topic(guide::topics::AnnotatorTools);
            if (replace && b.comment_edit) {
                std::string text = b.comment_edit->text.data();
                if (m.end <= text.size() && text.substr(m.begin, m.end - m.begin) == m.word) {
                    text.replace(m.begin, m.end - m.begin, *replace);
                    auto& buf    = b.comment_edit->text;
                    const auto n = std::min(text.size(), buf.size() - 1);
                    std::copy_n(text.begin(), n, buf.begin());
                    buf[n] = 0;
                }
                done = true;
            }
            if (done || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                ImGui::CloseCurrentPopup();
                s.menu.reset();
                s.refocus = true;
            }
            ImGui::EndPopup();
        }
    }
    // Before a download: what the dictionary is, its license and size; nothing leaves before Download.
    if (!s.card.empty()) {
        if (!ImGui::BeginPopup("##spell_card")) {
            s.card.clear();
            s.refocus = true;
        } else {
            const auto* info = spelling::dictionaryFor(s.card);
            bool close       = info == nullptr;
            if (info) {
                ImGui::TextUnformatted(trf("The {} dictionary", i18n::nameOf(info->lang)).c_str());
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28);
                ImGui::TextDisabled("%s", std::string(info->source).c_str());
                ImGui::TextUnformatted(trf("License: {} · {}", info->licence, megabytes(info->size())).c_str());
                ui::topic(guide::topics::AnnotatorTools);
                ImGui::TextDisabled("%s", TR("Downloaded from GitHub (the wooorm/dictionaries collection, at a fixed "
                                             "version, checked) into your profile; nothing else leaves the "
                                             "machine. Settings › Appearance › Spelling removes it."));
                ImGui::PopTextWrapPos();
                if (ImGui::Button(fmt::format("{} · {}", TR("Download"), TR("Enter")).c_str()) ||
                    keyboard::enterPressed()) {
                    startSpellDownload(*info);
                    close = true;
                }
                ImGui::SameLine();
                if (ImGui::Button(fmt::format("{} · {}", TR("Not now"), TR("Esc")).c_str()) ||
                    ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                    s.put_off.insert(std::string(info->lang));
                    close = true;
                }
            }
            if (close) {
                ImGui::CloseCurrentPopup();
                s.card.clear();
                s.refocus = true;
            }
            ImGui::EndPopup();
        }
    }
}

void App::startSpellDownload(const spelling::DictionaryInfo& info) {
    auto& s = spell_;
    if (!s.downloading.empty()) return;
    s.downloading = std::string(info.lang);
    s.download_error.clear();
    s.failed.erase(s.downloading);
    Console::instance().add(trf("Downloading the {} spelling dictionary ({}) from GitHub", i18n::nameOf(info.lang),
                                megabytes(info.size())));
    spell_job_.start([profile = storage_.root(), info](TaskState<DownloadProgress>& st) -> std::string {
        const auto aff = politeDownload(std::string(info.aff.url), spelling::affFile(profile, info.lang), nullptr,
                                        &st.cancel, info.aff.sha256);
        if (!aff.ok) return aff.error.empty() ? std::string("failed") : aff.error;
        const auto dic = politeDownload(std::string(info.dic.url), spelling::dicFile(profile, info.lang), &st,
                                        &st.cancel, info.dic.sha256);
        if (!dic.ok) return dic.error.empty() ? std::string("failed") : dic.error;
        return {};
    });
}

void App::removeSpellDictionary(const spelling::DictionaryInfo& info) {
    auto& s = spell_;
    const std::string lang(info.lang);
    s.loaded.erase(lang);
    spell_loads_.erase(lang);
    std::error_code ec;
    std::filesystem::remove(spelling::affFile(storage_.root(), lang), ec);
    std::filesystem::remove(spelling::dicFile(storage_.root(), lang), ec);
    ++s.generation;
}

void App::drawSpellingSettings(float label) {
    auto& s = spell_;
    (void)spellDictionary({});  // a download that ended
    ImGui::Spacing();
    ui::label(TR("Spelling"), label);
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("The comments' words checked as you write them, in their language: a free dictionary "
                                 "for each, downloaded only when you ask. Moves, squares and the players' names are "
                                 "never underlined."));
    ui::topic(guide::topics::AnnotatorTools);
    ImGui::PopTextWrapPos();
    if (ImGui::BeginTable("##spell_dictionaries", 4, ImGuiTableFlags_SizingFixedFit)) {
        for (const auto& info : spelling::dictionaries()) {
            ImGui::PushID(info.lang.data());
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(i18n::ownName(info.lang).c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s · %s", megabytes(info.size()).c_str(), std::string(info.licence).c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", std::string(info.source).c_str());
            ImGui::TableNextColumn();
            const bool here = spelling::installed(storage_.root(), info);
            if (s.downloading == info.lang) {
                const auto& st   = spell_job_.state();
                const auto total = std::max<uint64_t>(st.size.load(), 1);
                ImGui::ProgressBar(static_cast<float>(st.bytes.load()) / static_cast<float>(total),
                                   ImVec2(ImGui::GetFontSize() * 8, 0));
                ImGui::TableNextColumn();
                if (ImGui::SmallButton(TR("Cancel"))) spell_job_.cancel();
            } else if (here) {
                ImGui::TextUnformatted(TR("Installed"));
                ImGui::TableNextColumn();
                if (ImGui::SmallButton(TR("Remove"))) removeSpellDictionary(info);
                ImGui::SetItemTooltip("%s", TR("Its files leave your profile; the words you added stay, for a later "
                                               "download."));
            } else {
                ImGui::TextDisabled("%s", TR("Not downloaded"));
                ImGui::TableNextColumn();
                ImGui::BeginDisabled(!s.downloading.empty());
                if (ImGui::SmallButton(TR("Download"))) startSpellDownload(info);
                ImGui::EndDisabled();
                ImGui::SetItemTooltip(
                    "%s", trf("{}\nLicense: {} · from GitHub (wooorm/dictionaries), checked", info.source, info.licence)
                              .c_str());
            }
            ImGui::PopID();
        }
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(i18n::ownName("zh").c_str());
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", TR("No dictionary: Chinese is not written in words between spaces"));
        ImGui::EndTable();
    }
    if (!s.download_error.empty())
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s",
                           trf("The dictionary could not be downloaded: {}", s.download_error).c_str());
    ImGui::EndGroup();
}

}  // namespace fcg
