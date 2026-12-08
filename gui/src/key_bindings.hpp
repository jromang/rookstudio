#pragma once

// Your own keys (#226, mockup M20, board 7): the program's shortcuts by command, each with its key of origin and the
// one you gave it, read by every key check of the commands listed; and keys given to any command of Ctrl+K, found by
// its name and where it belongs. Kept in the profile's keys.json. A key serves once in a place (the Board, the game
// list) and once everywhere; the system's keys (copy, paste, cut, select all, undo, redo, Escape, Enter, Tab, the
// arrows) are never taken, and in the Chess space a command of the Board takes Alt, Ctrl or a function key, its
// letters beginning typed moves.

#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include <json.hpp>

namespace fcg::keys {

// Where a command acts: its key may serve again elsewhere. A lesson being recorded on the Board (#186) has keys of its
// own, which take the place of the Board's while it records.
enum class Scope { Everywhere, Board, GameList, Lesson };

struct Command {
    const char* id;     // as keys.json keeps it
    const char* label;  // N_(): translated where shown
    Scope scope;
    ImGuiKeyChord chord;  // its key of origin; 0: none
};

// The commands whose key can be changed, in the order the Keys page lists them.
[[nodiscard]] std::span<const Command> commands();
[[nodiscard]] const Command* command(std::string_view id);
// The name of a scope, N_().
[[nodiscard]] const char* scopeName(Scope scope);

// A key given to a command of Ctrl+K, by the name it has there and where it belongs.
struct PaletteKey {
    std::string label, where;
    ImGuiKeyChord chord                      = 0;
    bool operator==(const PaletteKey&) const = default;
};

struct Bindings {
    std::map<std::string, ImGuiKeyChord> keys;  // a command's key, when not its key of origin (0: none)
    std::vector<PaletteKey> palette;
    bool operator==(const Bindings&) const = default;
};

// keys.json, and back: what cannot be read is left out.
[[nodiscard]] nlohmann::json toJson(const Bindings& b);
[[nodiscard]] Bindings fromJson(const nlohmann::json& j);

// A chord as keys.json writes it, in English whatever the system ("Ctrl+Shift+L", "Alt+F", "Space", "F5"); 0 as "".
[[nodiscard]] std::string chordText(ImGuiKeyChord chord);
// And back; nullopt when it is not one.
[[nodiscard]] std::optional<ImGuiKeyChord> parseChord(std::string_view text);

// The bindings in force, which every check below reads.
[[nodiscard]] const Bindings& current();
void set(Bindings bindings);

// A command's key now: the one given, else its key of origin; 0 when it has none.
[[nodiscard]] ImGuiKeyChord chord(std::string_view id);
// Its key as a hint writes it ("Ctrl+G"), empty when it has none.
[[nodiscard]] std::string name(std::string_view id);
// Whether its key was pressed this frame, no text field having the keys and no key being captured.
[[nodiscard]] bool pressed(std::string_view id);
// The same in a text field too, as the palette, the views and a file opened answer there.
[[nodiscard]] bool pressedAnywhere(std::string_view id);

// While a new key is captured on the Keys page, no command answers to the keys.
void setCapturing(bool on);
[[nodiscard]] bool capturing();

// Why `chord` cannot be given to a command of `scope`: a system's key, or a letter alone on the Board (where letters
// begin moves); empty when it can.
[[nodiscard]] std::string refused(ImGuiKeyChord chord, Scope scope);
// The command (other than `id`) whose key `chord` is in the same place or everywhere; null when none.
[[nodiscard]] const Command* conflict(std::string_view id, ImGuiKeyChord chord);
// The key of Ctrl+K given to `chord`, other than (`label`, `where`); null when none.
[[nodiscard]] const PaletteKey* paletteConflict(ImGuiKeyChord chord, std::string_view label = {},
                                                std::string_view where = {});

// The list of every key, as text (one "key · command · where" a line) and as a page to print.
[[nodiscard]] std::string listText();
[[nodiscard]] std::string listHtml();

}  // namespace fcg::keys
