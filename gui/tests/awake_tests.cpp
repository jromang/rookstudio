// What must not sleep while RookStudio works (awake.hpp), the display's calls and the system replaced.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include "awake.hpp"
#include "keep_awake.hpp"

using namespace fcg;

TEST_CASE("awake: the display is kept awake while it is wanted, asked once, let go of once") {
    std::vector<bool> calls;
    {
        Awake awake([&](bool on) { calls.push_back(on); }, [] { return std::string("unused"); });
        awake.follow({});
        CHECK(calls.empty());
        awake.follow({.display = true});
        awake.follow({.display = true});  // the next frames ask nothing more
        CHECK(awake.display());
        CHECK(calls == std::vector<bool>{true});
        awake.follow({});
        CHECK_FALSE(awake.display());
        CHECK(calls == std::vector<bool>{true, false});
        awake.follow({.display = true});
    }
    // Gone while the display was kept awake: let go of.
    CHECK(calls == std::vector<bool>{true, false, true, false});
}

TEST_CASE("awake: the machine is kept awake while the night's work goes on, with its reason") {
    std::vector<std::string> holds;
    int releases = 0;
    setKeepAwakeSystem({[&](const std::string& why) {
                            holds.push_back(why);
                            return true;
                        },
                        [&] { ++releases; }});
    struct Restore {
        ~Restore() { setKeepAwakeSystem({}); }
    } restore;

    {
        Awake awake([](bool) {}, [] { return std::string("An analysis is running"); });
        awake.follow({.machine = true});
        awake.follow({.machine = true});
        CHECK(awake.machine());
        CHECK(keptAwake());
        CHECK(holds == std::vector<std::string>{"An analysis is running"});
        awake.follow({});
        CHECK_FALSE(awake.machine());
        CHECK_FALSE(keptAwake());
        CHECK(releases == 1);

        // A tournament playing meanwhile holds the machine on its own: the night's work ending does not let it go.
        const KeepAwake tournament("A tournament is running");
        awake.follow({.machine = true});
        awake.follow({});
        CHECK(keptAwake());
    }
    CHECK_FALSE(keptAwake());
    CHECK(holds.size() == 2);
    CHECK(releases == 2);
}
