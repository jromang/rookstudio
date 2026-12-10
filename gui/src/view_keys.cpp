// Settings > Keys (#226, mockup M20, board 7): each command's key changed, its conflicts said before anything changes,
// keys given to any command of Ctrl+K, the list copied or saved as a page to print; and every setting, or a section's,
// back to its default, what changes shown first and Ctrl+Z giving yours back.

#include <algorithm>
#include <fstream>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "palette.hpp"
#include "storage.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The key pressed this frame with its modifiers, the modifiers alone, the mouse and the gamepad left out.
std::optional<ImGuiKeyChord> pressedChord() {
    const auto& io = ImGui::GetIO();
    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
        const auto key = static_cast<ImGuiKey>(k);
        if ((key >= ImGuiKey_LeftCtrl && key <= ImGuiKey_RightSuper) || key >= ImGuiKey_GamepadStart ||
            (key >= ImGuiKey_MouseLeft && key <= ImGuiKey_MouseWheelY))
            continue;
        if (!ImGui::IsKeyPressed(key, false)) continue;
        ImGuiKeyChord mods = 0;
        if (io.KeyCtrl) mods |= ImGuiMod_Ctrl;
        if (io.KeyShift) mods |= ImGuiMod_Shift;
        if (io.KeyAlt) mods |= ImGuiMod_Alt;
        if (io.KeySuper) mods |= ImGuiMod_Super;
        return mods | key;
    }
    return std::nullopt;
}

const char* onOff(bool on) { return on ? TR("on") : TR("off"); }

}  // namespace

void App::loadKeys() {
    if (const auto j = readJson<nlohmann::json>(storage_.root() / "keys.json")) keys::set(keys::fromJson(*j));
}

void App::saveKeys() { (void)writeJson(storage_.root() / "keys.json", keys::toJson(keys::current())); }

void App::keyToast(std::string text) {
    key_toast_      = std::move(text);
    key_toast_time_ = ImGui::GetTime();
}

void App::runPaletteKeys() {
    // A key being captured is the Keys page's: left for another page, it is dropped and the keys answer again.
    if (keys_capture_ && (page_ != Page::Settings || !chessBoard())) keys_capture_.reset();
    keys::setCapturing(keys_capture_.has_value());
    if (keys::capturing() || keys::current().palette.empty() || ImGui::IsPopupOpen("##palette")) return;
    for (const auto& k : keys::current().palette) {
        if (!keyboard::shortcut(k.chord)) continue;
        auto entries = paletteEntries();
        // By its name and its place; else by its name alone, its place having another name now.
        for (int pass = 0; pass < 2; ++pass) {
            for (auto& e : entries) {
                if (e.label == k.label && (pass == 1 || e.where == k.where)) {
                    e.run();
                    return;
                }
            }
        }
        keyToast(trf("{}: “{}” cannot be done here now.", keyboard::name(k.chord), k.label));
        return;
    }
}

void App::drawKeyToast() {
    if (key_toast_.empty() || ImGui::GetTime() - key_toast_time_ > 3.5) return;
    const auto* vp  = ImGui::GetMainViewport();
    auto* dl        = ImGui::GetForegroundDrawList();
    const ImVec2 ts = ImGui::CalcTextSize(key_toast_.c_str());
    const ImVec2 p0(vp->WorkPos.x + (vp->WorkSize.x - ts.x) / 2 - px(12),
                    vp->WorkPos.y + vp->WorkSize.y - ts.y - px(40));
    dl->AddRectFilled(p0, ImVec2(p0.x + ts.x + px(24), p0.y + ts.y + px(12)), IM_COL32(20, 24, 32, 225), px(8));
    dl->AddText(ImVec2(p0.x + px(12), p0.y + px(6)), IM_COL32(240, 243, 248, 255), key_toast_.c_str());
}

void App::drawKeysSettings(float label) {
    ImGui::PushID("keys");
    if (scroll_to_keys_) {
        ImGui::SetScrollHereY(0.0f);
        scroll_to_keys_ = false;
    }
    ui::label(TR("Keys"), label);
    ui::topic(guide::topics::YourKeys);
    ImGui::BeginGroup();
    auto bindings = keys::current();
    bool changed  = false;

    // A new key being captured: for a command, or for one of Ctrl+K.
    const bool capturing = keys_capture_.has_value();
    keys::setCapturing(capturing);
    if (capturing) {
        auto& cap         = *keys_capture_;
        const auto* cmd   = cap.palette ? nullptr : keys::command(cap.id);
        const auto scope  = cmd ? cmd->scope : keys::Scope::Everywhere;
        const auto what   = cmd ? std::string(TR(cmd->label)) : cap.label;
        const ImU32 frame = ui::ACCENT;
        ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(frame));
        ui::beginCard("key_capture");
        ImGui::TextUnformatted(trf("“{}”: press its new key (Escape: nothing changes)", what).c_str());
        if (!cap.pending) {
            if (const auto chord = pressedChord()) {
                if (*chord == ImGuiKey_Escape) {
                    keys_capture_.reset();
                } else if (const auto why = keys::refused(*chord, scope); !why.empty()) {
                    cap.said = fmt::format("{} · {}", keyboard::name(*chord), why);
                } else {
                    cap.pending = *chord;
                    cap.said.clear();
                }
            }
        }
        if (keys_capture_ && cap.pending) {
            // Its conflicts said before anything changes.
            const auto* other     = keys::conflict(cap.palette ? std::string_view{} : cap.id, *cap.pending);
            const auto* other_cmd = keys::paletteConflict(*cap.pending, cap.label, cap.where);
            const bool apply_now  = !other && !other_cmd;
            bool take             = apply_now;
            if (!apply_now) {
                const auto who = other ? fmt::format("{} ({})", TR(other->label), TR(keys::scopeName(other->scope)))
                                       : fmt::format("{} ({})", other_cmd->label, other_cmd->where);
                ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
                ImGui::TextUnformatted(
                    trf("{} is already the key of “{}”.", keyboard::name(*cap.pending), who).c_str());
                ImGui::PopStyleColor();
                if (ImGui::Button(TR("Take it from it"))) take = true;
                ImGui::SameLine();
                if (ImGui::Button(TR("Cancel##key"))) keys_capture_.reset();
            }
            if (take && keys_capture_) {
                const auto chord = *cap.pending;
                if (other) bindings.keys[other->id] = 0;
                if (other_cmd) {
                    const auto label_of = other_cmd->label, where_of = other_cmd->where;
                    std::erase_if(bindings.palette,
                                  [&](const auto& p) { return p.label == label_of && p.where == where_of; });
                }
                if (cap.palette) {
                    std::erase_if(bindings.palette,
                                  [&](const auto& p) { return p.label == cap.label && p.where == cap.where; });
                    bindings.palette.push_back({cap.label, cap.where, chord});
                } else if (cmd && cmd->chord == chord) {
                    bindings.keys.erase(cap.id);
                } else {
                    bindings.keys[cap.id] = chord;
                }
                keys_said_ = trf("“{}”: {}", what, keyboard::name(chord));
                keys_capture_.reset();
                changed = true;
            }
        }
        if (keys_capture_ && !cap.said.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
            ImGui::TextWrapped("%s", cap.said.c_str());
            ImGui::PopStyleColor();
        }
        if (keys_capture_ && !cap.pending && ImGui::Button(TR("Cancel##capture"))) keys_capture_.reset();
        ui::endCard();
        ImGui::PopStyleColor();
    }

    // The search, the list copied or saved as a page.
    ImGui::SetNextItemWidth(px(260));
    ImGui::InputTextWithHint("##keys_search", TR("A command or a key…"), keys_search_.data(), keys_search_.size());
    ImGui::SameLine();
    if (ImGui::Button(TR("Copy the list"))) {
        ImGui::SetClipboardText(keys::listText().c_str());
        keys_said_ = TR("The list of the keys is in the clipboard.");
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Save the list as a page…"))) {
        dialogs_.saveFile(
            [this](const std::string& path) {
                std::ofstream out(path, std::ios::binary);
                out << keys::listHtml();
                keys_said_ = out ? trf("The list of the keys is in {}.", path)
                                 : trf("{} could not be written: is its folder writable?", path);
            },
            {{TR("Web page"), "html"}}, (storage_.root() / "keys.html").string());
    }
    ImGui::SetItemTooltip("%s", TR("A page your browser prints."));

    // The commands, by where they act.
    const std::string query = keys_search_.data();
    const auto matches      = [&](const std::string& a, const std::string& b) {
        return query.empty() || palette::matchScore(query, a) >= 0 || palette::matchScore(query, b) >= 0;
    };
    constexpr auto flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg;
    if (ImGui::BeginTable("##keys_table", 4, flags)) {
        ImGui::TableSetupColumn("##what", ImGuiTableColumnFlags_WidthFixed, px(300));
        ImGui::TableSetupColumn("##key", ImGuiTableColumnFlags_WidthFixed, px(130));
        ImGui::TableSetupColumn("##where");
        ImGui::TableSetupColumn("##act");
        keys::Scope shown_scope = keys::Scope::GameList;
        bool first              = true;
        for (const auto& c : keys::commands()) {
            const auto key = keys::name(c.id);
            if (!matches(TR(c.label), key)) continue;
            if (first || c.scope != shown_scope) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", TR(keys::scopeName(c.scope)));
                shown_scope = c.scope;
                first       = false;
            }
            ImGui::PushID(c.id);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(TR(c.label));
            ImGui::TableNextColumn();
            const bool mine = bindings.keys.count(c.id) > 0;
            if (mine)
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", key.empty() ? "—" : key.c_str());
            else
                ImGui::TextUnformatted(key.empty() ? "—" : key.c_str());
            ImGui::TableNextColumn();
            if (mine) ImGui::TextDisabled("%s", trf("at first {}", keyboard::name(c.chord)).c_str());
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(TR("Change"))) keys_capture_ = KeyCapture{c.id, false, {}, {}, {}, {}};
            if (mine) {
                ImGui::SameLine();
                if (ImGui::SmallButton(TR("Origin"))) {
                    bindings.keys.erase(c.id);
                    keys_said_ = trf("“{}”: its key of origin, {}", TR(c.label), keyboard::name(c.chord));
                    changed    = true;
                }
            }
            if (!key.empty()) {
                ImGui::SameLine();
                if (ImGui::SmallButton(TR("No key"))) {
                    bindings.keys[c.id] = 0;
                    changed             = true;
                }
            }
            ImGui::PopID();
        }
        // The keys given to commands of Ctrl+K.
        bool header = false;
        for (std::size_t i = 0; i < bindings.palette.size(); ++i) {
            const auto p = bindings.palette[i];
            if (!matches(p.label, keyboard::name(p.chord))) continue;
            if (!header) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", TR("Commands of Ctrl+K"));
                header = true;
            }
            ImGui::PushID(static_cast<int>(i) + 1000);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(p.label.c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", keyboard::name(p.chord).c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", p.where.c_str());
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(TR("Change"))) keys_capture_ = KeyCapture{{}, true, p.label, p.where, {}, {}};
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("No key"))) {
                bindings.palette.erase(bindings.palette.begin() + static_cast<std::ptrdiff_t>(i));
                changed = true;
                ImGui::PopID();
                break;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    // A key for any command of Ctrl+K, found by a few letters.
    if (ImGui::Button(TR("A key for a command of Ctrl+K…"))) keys_pick_open_ = !keys_pick_open_;
    ImGui::SetItemTooltip("%s", TR("Also from Ctrl+K itself: Alt+Enter on the command chosen."));
    if (keys_pick_open_) {
        ImGui::SetNextItemWidth(px(360));
        if (ImGui::IsItemDeactivated() || ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::InputTextWithHint("##keys_pick", TR("Its name…"), keys_pick_.data(), keys_pick_.size());
        const std::string typed = keys_pick_.data();
        if (!typed.empty()) {
            const auto entries = paletteEntries();
            std::vector<std::string> labels, wheres;
            for (const auto& e : entries) {
                labels.push_back(e.label);
                wheres.push_back(e.where);
            }
            const auto order = palette::rank(typed, labels, &wheres);
            for (std::size_t r = 0; r < order.size() && r < 8; ++r) {
                const auto& e = entries[static_cast<std::size_t>(order[r])];
                if (e.fallback) continue;
                ImGui::PushID(static_cast<int>(r));
                if (ImGui::Selectable(fmt::format("{}  ·  {}", e.label, e.where).c_str())) {
                    keys_capture_   = KeyCapture{{}, true, e.label, e.where, {}, {}};
                    keys_pick_open_ = false;
                    keys_pick_.fill(0);
                }
                ImGui::PopID();
            }
        }
    }
    if (!keys_said_.empty()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::GOOD), "%s", keys_said_.c_str());
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(620));
    ImGui::TextDisabled("%s", TR("Kept in keys.json, in the profile. A key serves once on a page and once everywhere; "
                                 "the system's keys are not taken. On the Board a letter alone begins a move: a "
                                 "command takes Alt, Ctrl or a function key."));
    ImGui::PopTextWrapPos();
    drawDefaultsCard(DefaultsScope::Keys);
    ImGui::EndGroup();
    ImGui::PopID();
    if (changed) {
        keys::set(bindings);
        saveKeys();
    }
}

std::vector<App::SettingChange> App::defaultChanges(DefaultsScope scope) const {
    std::vector<SettingChange> out;
    const auto add = [&](std::string what, std::string from, std::string to) {
        if (from != to) out.push_back({std::move(what), std::move(from), std::move(to)});
    };
    if (scope == DefaultsScope::Appearance || scope == DefaultsScope::All) {
        const auto& s = appearance::current();
        const appearance::Settings d;
        const auto board = [](const appearance::Board& b) -> std::string {
            if (b.preset == appearance::CUSTOM) return TR("Custom");
            const auto* p = appearance::boardPreset(b.preset);
            return p ? TR(p->name) : b.preset;
        };
        add(TR("Board, light theme"), board(s.light_board), board(d.light_board));
        add(TR("Board, dark theme"), board(s.dark_board), board(d.dark_board));
        add(TR("Pieces"), s.pieces, d.pieces);
        add(TR("Sounds"), onOff(s.sounds), onOff(d.sounds));
        add(TR("Volume"), fmt::format("{} %", s.volume), fmt::format("{} %", d.volume));
        if (s.sound_table != d.sound_table) add(TR("Where the sounds are heard"), TR("yours"), TR("as at first"));
        add(TR("A sound when the analysis swings"), onOff(s.eval_swing_sound), onOff(d.eval_swing_sound));
        const auto letters = [](const appearance::Settings& a) -> std::string {
            return a.figurines ? TR("Figurines") : a.letters.empty() ? TR("The interface's letters") : a.letters;
        };
        add(TR("Pieces in the notation"), letters(s), letters(d));
        const auto coords = [](appearance::Coordinates c) -> std::string {
            return c == appearance::Coordinates::None      ? TR("No coordinates")
                   : c == appearance::Coordinates::Outside ? TR("Around the board")
                                                           : TR("In the squares");
        };
        add(TR("Coordinates"), coords(s.coordinates), coords(d.coordinates));
        const auto bar = [](bool shown) -> std::string { return shown ? TR("Beside the board") : TR("Hidden"); };
        add(TR("Evaluation bar"), bar(s.eval_bar), bar(d.eval_bar));
        add(TR("Moves animated"), fmt::format("{} ms", s.animation_ms), fmt::format("{} ms", d.animation_ms));
        add(TR("One click is enough"), onOff(s.one_click), onOff(d.one_click));
        add(TR("Always promote to a queen"), onOff(s.auto_queen), onOff(d.auto_queen));
        const auto font = [](appearance::NotationFont f) -> std::string {
            return f == appearance::NotationFont::Serif  ? TR("With serifs")
                   : f == appearance::NotationFont::Mono ? TR("Fixed width")
                                                         : TR("The interface's font");
        };
        add(TR("Notation font"), font(s.notation_font), font(d.notation_font));
        add(TR("Notation size"), fmt::format("{} %", s.notation_size), fmt::format("{} %", d.notation_size));
        const auto diagrams = [](appearance::NotationDiagrams n) -> std::string {
            return n == appearance::NotationDiagrams::KeyMoments ? TR("Marked, and the review's key moments")
                   : n == appearance::NotationDiagrams::None     ? TR("None")
                                                                 : TR("The marked ones");
        };
        add(TR("Diagrams in the notation"), diagrams(s.notation_diagrams), diagrams(d.notation_diagrams));
        add(TR("The engines' logos"), onOff(s.engine_logos), onOff(d.engine_logos));
        add(TR("3D board"), onOff(s.board3d.on), onOff(d.board3d.on));
        if (s.board3d != d.board3d && s.board3d.on == d.board3d.on)
            add(TR("The 3D board's light"), TR("yours"), TR("as at first"));
    }
    if (scope == DefaultsScope::Keys || scope == DefaultsScope::All) {
        for (const auto& [id, chord] : keys::current().keys) {
            const auto* c = keys::command(id);
            if (!c) continue;
            add(TR(c->label), chord ? keyboard::name(chord) : std::string("—"),
                c->chord ? keyboard::name(c->chord) : std::string("—"));
        }
        for (const auto& p : keys::current().palette) add(p.label, keyboard::name(p.chord), "—");
    }
    if (scope == DefaultsScope::All) {
        const MatchSetup d;
        add(TR("Language"), setup_.language, d.language);
        add(TR("Theme"), setup_.theme, d.theme);
        add(TR("Interface size"), fmt::format("{} %", setup_.ui_zoom), fmt::format("{} %", d.ui_zoom));
        add(TR("Notify when a match ends"), onOff(setup_.notify), onOff(d.notify));
        add(TR("Resume at launch the tournament that was running"), onOff(setup_.resume_at_launch),
            onOff(d.resume_at_launch));
        add(TR("Navigation buttons under the boards"), onOff(setup_.nav_buttons), onOff(d.nav_buttons));
        const BoardSettings b;
        const auto& now = board_.settings;
        add(TR("The analysis's arrows on the Board page"), onOff(now.arrows), onOff(b.arrows));
        add(TR("Ask what to do with a move that leaves the game"), onOff(now.ask_new_move), onOff(b.ask_new_move));
        add(TR("The mouse wheel over the board goes through the moves"), onOff(now.wheel_moves), onOff(b.wheel_moves));
        add(TR("A game replayed by itself"), fmt::format("{} s", now.replay_pace), fmt::format("{} s", b.replay_pace));
    }
    return out;
}

void App::resetToDefaults(DefaultsScope scope) {
    DefaultsUndo undo{appearance::current(), keys::current(), setup_, board_.settings};
    if (scope == DefaultsScope::Appearance || scope == DefaultsScope::All) applyAppearance(appearance::Settings{});
    if (scope == DefaultsScope::Keys || scope == DefaultsScope::All) {
        keys::set({});
        saveKeys();
    }
    if (scope == DefaultsScope::All) {
        const MatchSetup d;
        setup_.language         = d.language;
        setup_.theme            = d.theme;
        setup_.ui_zoom          = d.ui_zoom;
        setup_.notify           = d.notify;
        setup_.resume_at_launch = d.resume_at_launch;
        setup_.nav_buttons      = d.nav_buttons;
        i18n::setLanguage(i18n::resolve(setup_.language));
        saveSetupSoon();
        const BoardSettings b;
        board_.settings.arrows       = b.arrows;
        board_.settings.ask_new_move = b.ask_new_move;
        board_.settings.wheel_moves  = b.wheel_moves;
        board_.settings.replay_pace  = b.replay_pace;
        saveBoardSettings();
    }
    defaults_undo_ = std::move(undo);
    defaults_open_.reset();
}

void App::undoDefaults() {
    if (!defaults_undo_) return;
    const auto u = std::move(*defaults_undo_);
    defaults_undo_.reset();
    applyAppearance(u.appearance);
    keys::set(u.keys);
    saveKeys();
    setup_.language         = u.setup.language;
    setup_.theme            = u.setup.theme;
    setup_.ui_zoom          = u.setup.ui_zoom;
    setup_.notify           = u.setup.notify;
    setup_.resume_at_launch = u.setup.resume_at_launch;
    setup_.nav_buttons      = u.setup.nav_buttons;
    i18n::setLanguage(i18n::resolve(setup_.language));
    saveSetupSoon();
    board_.settings.arrows       = u.board.arrows;
    board_.settings.ask_new_move = u.board.ask_new_move;
    board_.settings.wheel_moves  = u.board.wheel_moves;
    board_.settings.replay_pace  = u.board.replay_pace;
    saveBoardSettings();
}

void App::drawDefaultsCard(DefaultsScope scope) {
    const char* button = scope == DefaultsScope::All    ? TR("Every setting back to its default…")
                         : scope == DefaultsScope::Keys ? TR("Every key back to its origin…")
                                                        : TR("Appearance back to its defaults…");
    ImGui::PushID(static_cast<int>(scope) + 7000);
    // Ctrl+Z gives yours back, once, right after.
    if (defaults_undo_ && keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_Z) && scope == DefaultsScope::All) undoDefaults();
    if (ImGui::SmallButton(button)) defaults_open_ = defaults_open_ == scope ? std::nullopt : std::optional(scope);
    if (defaults_open_ == scope) {
        const auto changes = defaultChanges(scope);
        ui::beginCard("defaults_card");
        if (changes.empty()) {
            ImGui::TextDisabled("%s", TR("Everything here is already as at first."));
        } else {
            ImGui::TextUnformatted(TR("What changes; engines, databases, views and tournaments are never touched:"));
            const std::size_t shown = std::min<std::size_t>(changes.size(), 12);
            for (std::size_t i = 0; i < shown; ++i)
                ImGui::BulletText("%s",
                                  fmt::format("{}: {} → {}", changes[i].what, changes[i].from, changes[i].to).c_str());
            if (changes.size() > shown) ImGui::TextDisabled("%s", trf("and {} more", changes.size() - shown).c_str());
            if (ImGui::Button(trn("Back · {} setting", "Back · {} settings", changes.size(), changes.size()).c_str()))
                resetToDefaults(scope);
            ImGui::SameLine();
        }
        if (ImGui::Button(TR("Cancel##defaults"))) defaults_open_.reset();
        ui::endCard();
    }
    if (defaults_undo_ && !defaults_open_) {
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Give mine back"))) undoDefaults();
        ImGui::SetItemTooltip("%s", TR("Your settings as they were before · Ctrl+Z"));
    }
    ImGui::PopID();
}

}  // namespace fcg
