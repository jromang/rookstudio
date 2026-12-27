// The rail folded away (#251, mockup M30): the setting kept in settings.json, Ctrl+B among the keys, and the dot under
// the folded rail's logo with what its tooltip says.

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <doctest/doctest.hpp>

#include <imgui.h>

#include "i18n.hpp"
#include "key_bindings.hpp"
#include "rail.hpp"
#include "storage.hpp"

using namespace fcg;
using views::PageId;

TEST_CASE("rail: folded kept in settings.json, unfolded when the profile does not say") {
    namespace fs    = std::filesystem;
    const auto root = fs::temp_directory_path() / "fcg-rail-folded";
    fs::remove_all(root);
    fs::create_directories(root);
    // A settings.json of before: no word of the rail.
    std::ofstream(root / "settings.json") << R"({"view": 1, "player_names": ["Jones"]})";
    CHECK_FALSE(Storage(root).railFolded());

    Storage(root).setRailFolded(true);
    CHECK(Storage(root).railFolded());
    // The other settings kept.
    CHECK(Storage(root).shownView() == 1);
    CHECK(Storage(root).playerNames() == std::vector<std::string>{"Jones"});
    Storage(root).setRailFolded(false);
    CHECK_FALSE(Storage(root).railFolded());
    // The names of the user's chess.com accounts, apart from those typed (#235).
    CHECK(Storage(root).chesscomNames().empty());
    Storage(root).setChesscomNames({"jones-1"});
    CHECK(Storage(root).chesscomNames() == std::vector<std::string>{"jones-1"});
    CHECK(Storage(root).playerNames() == std::vector<std::string>{"Jones"});

    // A new profile, and a value of another type: unfolded.
    fs::remove(root / "settings.json");
    CHECK_FALSE(Storage(root).railFolded());
    std::ofstream(root / "settings.json") << R"({"rail_folded": "yes"})";
    CHECK_FALSE(Storage(root).railFolded());
    fs::remove_all(root);
}

TEST_CASE("rail: Ctrl+B folds and unfolds it everywhere, listed after the views' keys") {
    // ImGui's key names need a context; the bindings in force are put back as they were.
    ImGuiContext* context = ImGui::CreateContext();
    const auto before     = keys::current();
    keys::set({});

    const auto* rail = keys::command("rail");
    REQUIRE(rail != nullptr);
    CHECK(rail->chord == (ImGuiMod_Ctrl | ImGuiKey_B));
    CHECK(rail->scope == keys::Scope::Everywhere);
    CHECK(keys::chordText(keys::chord("rail")) == "Ctrl+B");
    CHECK(keys::conflict("rail", rail->chord) == nullptr);
    // In the keys' list (Settings › Keys, the page to print): right after the views'.
    const auto list = keys::commands();
    REQUIRE(list.size() > 4);
    CHECK(std::string(list[3].id) == "view3");
    CHECK(&list[4] == rail);
    // Taken away, or given another key: the key in force.
    keys::Bindings b;
    b.keys["rail"] = 0;
    keys::set(b);
    CHECK(keys::chord("rail") == 0);
    CHECK(keys::name("rail").empty());

    keys::set(before);
    ImGui::DestroyContext(context);
}

TEST_CASE("rail: the dot under the folded rail's logo, as the rail's buttons show what runs") {
    i18n::setLanguage(i18n::Language::English);
    const std::vector<PageId> tests{PageId::Tournaments, PageId::Engines, PageId::Board, PageId::Settings};
    const std::vector<PageId> study{PageId::Home, PageId::Board, PageId::Databases, PageId::Settings};
    const std::vector<PageId> neither{PageId::Databases, PageId::Settings};

    // Nothing runs: no dot, nothing to say.
    CHECK(rail::dot({}, tests) == rail::Dot::None);
    CHECK(rail::dotLines({}, tests).empty());

    // The Board's analysis: green while it runs, grey while its engine only waits, as the Board's own dot.
    rail::Activity analysing;
    analysing.analysing = true;
    CHECK(rail::dot(analysing, study) == rail::Dot::Running);
    CHECK(rail::dotLines(analysing, study) == std::vector<std::string>{"The analysis is running."});
    rail::Activity waiting;
    waiting.analyser_waiting = true;
    CHECK(rail::dot(waiting, study) == rail::Dot::Waiting);
    CHECK(rail::dotLines(waiting, study) == std::vector<std::string>{"The analysis engine waits."});

    // The tournaments' games, as the Tournaments' badge counts them; a view without that page shows none of them.
    rail::Activity games;
    games.games_playing = 3;
    CHECK(rail::dot(games, tests) == rail::Dot::Running);
    CHECK(rail::dotLines(games, tests) == std::vector<std::string>{"3 games being played"});
    CHECK(rail::dot(games, study) == rail::Dot::None);
    CHECK(rail::dotLines(games, study).empty());
    games.games_playing = 1;
    CHECK(rail::dotLines(games, tests) == std::vector<std::string>{"1 game being played"});

    // Both: running wins over waiting, a line each.
    rail::Activity both;
    both.analyser_waiting = true;
    both.games_playing    = 2;
    CHECK(rail::dot(both, tests) == rail::Dot::Running);
    CHECK(rail::dotLines(both, tests) ==
          std::vector<std::string>{"The analysis engine waits.", "2 games being played"});
    CHECK(rail::dot(both, study) == rail::Dot::Waiting);

    // A view without the Board nor the Tournaments: nothing its rail would show.
    both.analysing = true;
    CHECK(rail::dot(both, neither) == rail::Dot::None);
    CHECK(rail::dotLines(both, neither).empty());
}
