// Your own keys (#226): the commands and their keys of origin, keys.json read back, the keys refused, the conflicts.

#include <set>
#include <string>

#include <doctest/doctest.hpp>

#include <imgui.h>

#include "key_bindings.hpp"

using namespace fcg;

namespace {

// ImGui's key names need a context; the bindings in force are put back as they were.
struct Context {
    Context() : context(ImGui::CreateContext()), before(keys::current()) {}
    ~Context() {
        keys::set(before);
        ImGui::DestroyContext(context);
    }
    ImGuiContext* context;
    keys::Bindings before;
};

}  // namespace

TEST_CASE("keys: each command once, with a key of origin that no other command of its place has") {
    const Context c;
    keys::set({});
    std::set<std::string> ids;
    for (const auto& cmd : keys::commands()) {
        CHECK(ids.insert(cmd.id).second);
        CHECK(keys::command(cmd.id) == &cmd);
        CHECK(keys::chord(cmd.id) == cmd.chord);
        // No conflict at first, and none refused: the program's own keys follow its rules.
        CHECK_MESSAGE(keys::conflict(cmd.id, cmd.chord) == nullptr, cmd.id);
        CHECK_MESSAGE(keys::refused(cmd.chord, cmd.scope).empty(), cmd.id);
    }
    CHECK(keys::command("nothing") == nullptr);
    CHECK(keys::chord("nothing") == 0);
}

TEST_CASE("keys: chords written in English and read back") {
    const Context c;
    for (const ImGuiKeyChord chord :
         {ImGuiKeyChord(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_L), ImGuiKeyChord(ImGuiMod_Alt | ImGuiKey_F),
          ImGuiKeyChord(ImGuiKey_Space), ImGuiKeyChord(ImGuiKey_F5), ImGuiKeyChord(ImGuiMod_Ctrl | ImGuiKey_1)}) {
        const auto text = keys::chordText(chord);
        CHECK_MESSAGE(keys::parseChord(text) == chord, text);
    }
    CHECK(keys::chordText(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_L) == "Ctrl+Shift+L");
    CHECK(keys::chordText(0).empty());
    CHECK(keys::parseChord("") == ImGuiKeyChord{0});
    CHECK_FALSE(keys::parseChord("Hyper+L"));
    CHECK_FALSE(keys::parseChord("Ctrl+Nothing"));
}

TEST_CASE("keys: keys.json read back, what it cannot read left out") {
    const Context c;
    keys::Bindings b;
    b.keys["go_to_move"] = ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_L;
    b.keys["flip"]       = 0;  // no key
    b.palette.push_back({"Analyse the game", "Board", ImGuiKeyChord(ImGuiKey_F7)});
    auto j = keys::toJson(b);
    CHECK(j["keys"]["go_to_move"] == "Ctrl+Shift+L");
    CHECK(j["keys"]["flip"] == "");
    CHECK(keys::fromJson(j) == b);

    j["keys"]["no_such_command"] = "F2";
    j["keys"]["save"]            = "Ctrl+Nothing";
    j["commands"].push_back({{"label", ""}, {"key", "F8"}});
    j["commands"].push_back({{"label", "Something"}, {"key", "Hyper+F"}});
    j["commands"].push_back(12);
    CHECK(keys::fromJson(j) == b);
    CHECK(keys::fromJson(nlohmann::json::array()) == keys::Bindings{});

    // In force: a command's key given, taken away, back to its origin.
    keys::set(b);
    CHECK(keys::chord("go_to_move") == (ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_L));
    CHECK(keys::chord("flip") == 0);
    CHECK(keys::name("flip").empty());
    CHECK(keys::chord("save") == (ImGuiMod_Ctrl | ImGuiKey_S));
}

TEST_CASE("keys: the system's keys refused, letters alone on the Board, conflicts by place") {
    const Context c;
    keys::set({});
    using keys::Scope;
    CHECK_FALSE(keys::refused(ImGuiMod_Ctrl | ImGuiKey_C, Scope::Board).empty());
    CHECK_FALSE(keys::refused(ImGuiMod_Ctrl | ImGuiKey_Z, Scope::Everywhere).empty());
    CHECK_FALSE(keys::refused(ImGuiKey_Escape, Scope::GameList).empty());
    CHECK_FALSE(keys::refused(ImGuiKey_LeftArrow, Scope::Board).empty());
    // A letter alone begins a move typed on the Board; the game list takes it.
    CHECK_FALSE(keys::refused(ImGuiKey_K, Scope::Board).empty());
    CHECK_FALSE(keys::refused(ImGuiMod_Shift | ImGuiKey_K, Scope::Everywhere).empty());
    CHECK(keys::refused(ImGuiKey_K, Scope::GameList).empty());
    CHECK(keys::refused(ImGuiMod_Alt | ImGuiKey_K, Scope::Board).empty());
    CHECK(keys::refused(ImGuiKey_F5, Scope::Board).empty());
    CHECK(keys::refused(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_C, Scope::Board).empty());

    // Ctrl+F finds in the game on the Board and searches a database in the list: two places, no conflict; given to
    // Flip (the Board), it is Find's.
    const auto* find = keys::conflict("flip", ImGuiMod_Ctrl | ImGuiKey_F);
    REQUIRE(find != nullptr);
    CHECK(std::string(find->id) == "find");
    // A key everywhere meets every place's.
    const auto* everywhere = keys::conflict("palette", ImGuiMod_Ctrl | ImGuiKey_F);
    REQUIRE(everywhere != nullptr);
    CHECK(keys::conflict("import", ImGuiMod_Alt | ImGuiKey_F) == nullptr);  // the list's, not the Board's Flip

    keys::Bindings b;
    b.palette.push_back({"Analyse the game", "Board", ImGuiKeyChord(ImGuiKey_F7)});
    keys::set(b);
    CHECK(keys::paletteConflict(ImGuiKey_F7) != nullptr);
    CHECK(keys::paletteConflict(ImGuiKey_F7, "Analyse the game", "Board") == nullptr);
    CHECK(keys::listText().find("F7\tAnalyse the game\tBoard") != std::string::npos);
    CHECK(keys::listHtml().find("<kbd>F7</kbd>") != std::string::npos);
}
