#include "key_bindings.hpp"

#include <algorithm>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"
#include "keyboard.hpp"

namespace fcg::keys {

namespace {

constexpr ImGuiKeyChord CTRL  = ImGuiMod_Ctrl;
constexpr ImGuiKeyChord SHIFT = ImGuiMod_Shift;
constexpr ImGuiKeyChord ALT   = ImGuiMod_Alt;

constexpr Command COMMANDS[] = {
    {"palette", N_("The command palette"), Scope::Everywhere, CTRL | ImGuiKey_K},
    {"view1", N_("The first view"), Scope::Everywhere, CTRL | ImGuiKey_1},
    {"view2", N_("The second view"), Scope::Everywhere, CTRL | ImGuiKey_2},
    {"view3", N_("The third view"), Scope::Everywhere, CTRL | ImGuiKey_3},
    // The rail folded away, and back (#251).
    {"rail", N_("Fold or unfold the rail"), Scope::Everywhere, CTRL | ImGuiKey_B},
    {"open_pgn", N_("Open a PGN file"), Scope::Everywhere, CTRL | ImGuiKey_O},
    {"new_game", N_("A new game on the Board"), Scope::Everywhere, CTRL | ImGuiKey_N},
    {"save", N_("Save the game"), Scope::Board, CTRL | ImGuiKey_S},
    {"save_copy", N_("Save a copy of the game elsewhere"), Scope::Board, CTRL | SHIFT | ImGuiKey_S},
    {"copy_diagram", N_("Copy the diagram"), Scope::Board, CTRL | SHIFT | ImGuiKey_C},
    {"flip", N_("Flip the board"), Scope::Board, ALT | ImGuiKey_F},
    {"go_to_move", N_("Go to a move by its number"), Scope::Board, CTRL | ImGuiKey_G},
    {"find", N_("Find a move or a word in the game"), Scope::Board, CTRL | ImGuiKey_F},
    {"analyse", N_("Analyse, or stop the analysis"), Scope::Board, ALT | ImGuiKey_A},
    {"review", N_("Analyse the game"), Scope::Board, ALT | ImGuiKey_G},
    // A broadcast's game followed on the Board: guessing its next move, on or off (#210).
    {"guess_next", N_("Guess a live game's next move, on or off"), Scope::Board, ALT | SHIFT | ImGuiKey_G},
    {"threat", N_("The threat"), Scope::Board, ALT | ImGuiKey_X},
    {"comment", N_("The assistant's comment on the move"), Scope::Board, ALT | ImGuiKey_C},
    {"why_not", N_("Why not this move?"), Scope::Board, ALT | ImGuiKey_Q},
    {"critical", N_("Mark the position critical"), Scope::Board, ALT | ImGuiKey_K},
    // The annotator's tools (#183).
    {"fold_variation", N_("Fold or unfold the variation"), Scope::Board, ALT | ImGuiKey_V},
    {"fold_others", N_("Fold all but the line you are on"), Scope::Board, ALT | SHIFT | ImGuiKey_V},
    {"diagram", N_("Mark a diagram after the move"), Scope::Board, CTRL | ImGuiKey_D},
    {"null_move", N_("Play a null move"), Scope::Board, ALT | ImGuiKey_0},
    {"to_repertoire", N_("Add the game to the repertoire"), Scope::Board, ALT | ImGuiKey_R},
    {"overlays", N_("The overlays' bar"), Scope::Board, ALT | ImGuiKey_O},
    {"alike", N_("Games like this one"), Scope::Board, ALT | ImGuiKey_L},
    {"board_file_theme", N_("File the game in a theme of yours"), Scope::Board, CTRL | ImGuiKey_T},
    {"keep_position", N_("Keep the engine on this position"), Scope::Board, ALT | ImGuiKey_P},
    {"all_moves", N_("Every legal move evaluated"), Scope::Board, ALT | ImGuiKey_E},
    {"replay", N_("Replay the game by itself"), Scope::Board, ImGuiKey_Space},
    {"video_back", N_("A video attached to the game: ten seconds back"), Scope::Board, SHIFT | ImGuiKey_LeftArrow},
    {"video_forward", N_("A video attached to the game: ten seconds on"), Scope::Board, SHIFT | ImGuiKey_RightArrow},
    {"next_difference", N_("The next difference of two games compared"), Scope::Board, ImGuiKey_F3},
    {"previous_difference", N_("The previous difference of two games compared"), Scope::Board, SHIFT | ImGuiKey_F3},
    // A lesson recorded on the board (#186): recorded, and its chapters played back; a new chapter while it records.
    {"lesson_record", N_("Record a lesson, or stop recording it"), Scope::Board, CTRL | ImGuiKey_R},
    {"next_chapter", N_("A lesson played back: the next chapter"), Scope::Board, ALT | ImGuiKey_RightArrow},
    {"previous_chapter", N_("A lesson played back: the chapter before"), Scope::Board, ALT | ImGuiKey_LeftArrow},
    // A game against an engine (#218): the engine searching plays at once.
    {"move_now", N_("Make the engine move now"), Scope::Board, ALT | ImGuiKey_M},
    // The moves said aloud (#250): the Board's last move said again.
    {"say_again", N_("Say the last move again"), Scope::Board, ALT | ImGuiKey_S},
    {"lesson_chapter", N_("A new chapter of the lesson"), Scope::Lesson, ALT | ImGuiKey_C},
    {"list_filter", N_("The list's quick filter"), Scope::GameList, CTRL | ImGuiKey_L},
    {"db_search", N_("Search the database"), Scope::GameList, CTRL | ImGuiKey_F},
    {"file_theme", N_("File the chosen games in a theme of yours"), Scope::GameList, CTRL | ImGuiKey_T},
    {"import", N_("Import a file of games"), Scope::GameList, CTRL | ImGuiKey_I},
};

Bindings g_bindings;
bool g_capturing = false;

// A key without its modifiers.
ImGuiKey keyOf(ImGuiKeyChord chord) { return static_cast<ImGuiKey>(chord & ~ImGuiMod_Mask_); }

}  // namespace

std::span<const Command> commands() { return COMMANDS; }

const Command* command(std::string_view id) {
    for (const auto& c : COMMANDS)
        if (id == c.id) return &c;
    return nullptr;
}

const char* scopeName(Scope scope) {
    switch (scope) {
        case Scope::Board:
            return N_("The Board");
        case Scope::GameList:
            return N_("The game list");
        case Scope::Lesson:
            return N_("While a lesson is recorded");
        case Scope::Everywhere:
            break;
    }
    return N_("Everywhere");
}

std::string chordText(ImGuiKeyChord chord) {
    if (chord == 0) return {};
    std::string out;
    if (chord & ImGuiMod_Ctrl) out += "Ctrl+";
    if (chord & ImGuiMod_Shift) out += "Shift+";
    if (chord & ImGuiMod_Alt) out += "Alt+";
    if (chord & ImGuiMod_Super) out += "Super+";
    return out + ImGui::GetKeyName(keyOf(chord));
}

std::optional<ImGuiKeyChord> parseChord(std::string_view text) {
    if (text.empty()) return ImGuiKeyChord{0};
    ImGuiKeyChord mods = 0;
    for (;;) {
        const auto plus = text.find('+');
        // A '+' alone, or the last character, is the key itself ("Ctrl++" has none here: ImGui names it "Equal").
        if (plus == std::string_view::npos || plus + 1 == text.size()) break;
        const auto mod = text.substr(0, plus);
        if (mod == "Ctrl")
            mods |= ImGuiMod_Ctrl;
        else if (mod == "Shift")
            mods |= ImGuiMod_Shift;
        else if (mod == "Alt")
            mods |= ImGuiMod_Alt;
        else if (mod == "Super")
            mods |= ImGuiMod_Super;
        else
            return std::nullopt;
        text.remove_prefix(plus + 1);
    }
    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
        const auto key = static_cast<ImGuiKey>(k);
        if (key >= ImGuiKey_ReservedForModCtrl || (key >= ImGuiKey_MouseLeft && key <= ImGuiKey_MouseWheelY)) continue;
        if (text == ImGui::GetKeyName(key)) return mods | key;
    }
    return std::nullopt;
}

nlohmann::json toJson(const Bindings& b) {
    nlohmann::json j = {{"keys", nlohmann::json::object()}, {"commands", nlohmann::json::array()}};
    for (const auto& [id, chord] : b.keys) j["keys"][id] = chordText(chord);
    for (const auto& p : b.palette)
        j["commands"].push_back({{"label", p.label}, {"where", p.where}, {"key", chordText(p.chord)}});
    return j;
}

Bindings fromJson(const nlohmann::json& j) {
    Bindings b;
    if (!j.is_object()) return b;
    if (const auto it = j.find("keys"); it != j.end() && it->is_object()) {
        for (const auto& [id, v] : it->items()) {
            if (!command(id) || !v.is_string()) continue;
            if (const auto chord = parseChord(v.get<std::string>())) b.keys[id] = *chord;
        }
    }
    if (const auto it = j.find("commands"); it != j.end() && it->is_array()) {
        for (const auto& v : *it) {
            if (!v.is_object()) continue;
            PaletteKey p;
            p.label          = v.value("label", std::string());
            p.where          = v.value("where", std::string());
            const auto chord = parseChord(v.value("key", std::string()));
            if (p.label.empty() || !chord || *chord == 0) continue;
            p.chord = *chord;
            b.palette.push_back(std::move(p));
        }
    }
    return b;
}

const Bindings& current() { return g_bindings; }
void set(Bindings bindings) { g_bindings = std::move(bindings); }

ImGuiKeyChord chord(std::string_view id) {
    if (const auto it = g_bindings.keys.find(std::string(id)); it != g_bindings.keys.end()) return it->second;
    const auto* c = command(id);
    return c ? c->chord : 0;
}

std::string name(std::string_view id) {
    const auto c = chord(id);
    return c ? keyboard::name(c) : std::string();
}

bool pressed(std::string_view id) {
    const auto c = chord(id);
    return c != 0 && !g_capturing && keyboard::shortcut(c);
}

bool pressedAnywhere(std::string_view id) {
    const auto c = chord(id);
    return c != 0 && !g_capturing && ImGui::IsKeyChordPressed(c);
}

void setCapturing(bool on) { g_capturing = on; }
bool capturing() { return g_capturing; }

std::string refused(ImGuiKeyChord chord, Scope scope) {
    const auto key  = keyOf(chord);
    const auto mods = chord & ImGuiMod_Mask_;
    const bool ctrl = (mods & ImGuiMod_Ctrl) && !(mods & (ImGuiMod_Alt | ImGuiMod_Shift));
    if (ctrl && (key == ImGuiKey_C || key == ImGuiKey_V || key == ImGuiKey_X || key == ImGuiKey_A ||
                 key == ImGuiKey_Z || key == ImGuiKey_Y))
        return TR("A key of the system: copy, paste, cut, select all, undo and redo keep it.");
    if (mods == 0 && (key == ImGuiKey_Escape || key == ImGuiKey_Enter || key == ImGuiKey_KeypadEnter ||
                      key == ImGuiKey_Tab || key == ImGuiKey_LeftArrow || key == ImGuiKey_RightArrow ||
                      key == ImGuiKey_UpArrow || key == ImGuiKey_DownArrow || key == ImGuiKey_Backspace ||
                      key == ImGuiKey_Delete || key == ImGuiKey_Home || key == ImGuiKey_End))
        return TR("A key the program keeps: Escape, Enter, Tab, the arrows, Home, End, Delete.");
    if (scope != Scope::GameList && (mods == 0 || mods == ImGuiMod_Shift) &&
        ((key >= ImGuiKey_A && key <= ImGuiKey_Z) || (key >= ImGuiKey_0 && key <= ImGuiKey_9)))
        return TR(
            "A letter or a figure alone begins a move typed on the Board: hold Alt or Ctrl with it, or take a "
            "function key.");
    return {};
}

const Command* conflict(std::string_view id, ImGuiKeyChord c) {
    const auto* self = command(id);
    for (const auto& other : COMMANDS) {
        if (id == other.id || chord(other.id) != c) continue;
        if (!self || self->scope == Scope::Everywhere || other.scope == Scope::Everywhere || other.scope == self->scope)
            return &other;
    }
    return nullptr;
}

const PaletteKey* paletteConflict(ImGuiKeyChord c, std::string_view label, std::string_view where) {
    for (const auto& p : g_bindings.palette)
        if (p.chord == c && !(p.label == label && p.where == where)) return &p;
    return nullptr;
}

std::string listText() {
    std::string out;
    for (const auto& c : COMMANDS) {
        const auto k = name(c.id);
        out += fmt::format("{}\t{}\t{}\n", k.empty() ? "—" : k, TR(c.label), TR(scopeName(c.scope)));
    }
    for (const auto& p : g_bindings.palette)
        out += fmt::format("{}\t{}\t{}\n", keyboard::name(p.chord), p.label, p.where);
    return out;
}

std::string listHtml() {
    const auto esc = [](std::string s) {
        std::string out;
        for (const char c : s) {
            if (c == '&')
                out += "&amp;";
            else if (c == '<')
                out += "&lt;";
            else if (c == '>')
                out += "&gt;";
            else
                out += c;
        }
        return out;
    };
    std::string rows;
    const auto row = [&](const std::string& key, const std::string& what, const std::string& where) {
        rows += fmt::format("<tr><td><kbd>{}</kbd></td><td>{}</td><td>{}</td></tr>\n", esc(key), esc(what), esc(where));
    };
    for (const auto& c : COMMANDS) {
        const auto k = name(c.id);
        row(k.empty() ? "—" : k, TR(c.label), TR(scopeName(c.scope)));
    }
    for (const auto& p : g_bindings.palette) row(keyboard::name(p.chord), p.label, p.where);
    return fmt::format(
        "<!doctype html>\n<html><head><meta charset=\"utf-8\"><title>{0}</title>\n<style>body{{font-family:system-ui,"
        "sans-serif;margin:2em}}table{{border-collapse:collapse}}td{{padding:4px 12px;border-bottom:1px solid #ddd}}"
        "kbd{{font-family:inherit;background:#eef0f3;border-radius:4px;padding:1px 6px}}</style></head>\n<body><h1>{0}"
        "</h1>\n<table>\n{1}</table>\n</body></html>\n",
        esc(TR("RookStudio's keys")), rows);
}

}  // namespace fcg::keys
