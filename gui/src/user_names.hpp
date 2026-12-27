#pragma once

// The user's names (#81, #235): those they typed (Settings › Your names), and those of their accounts, on Lichess and
// on chess.com. A game where one of them plays is the user's.

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>

namespace fcg {

struct UserName {
    std::string name;
    // An account's: a player's name is it, or is not ("erik" is not "Erikson, Erik"). A name typed is matched by its
    // words, as the databases write a player's in several ways.
    bool account = false;

    UserName(std::string text, bool of_account = false) : name(std::move(text)), account(of_account) {}
    UserName(const char* text) : name(text) {}
    bool operator==(const UserName&) const = default;
};
using UserNames = std::vector<UserName>;

// A name's words as they are compared: letters in lower case without their accents, split at anything but a letter or a
// figure ("Tester, Sam-Éric": tester, sam, eric).
[[nodiscard]] std::vector<std::string> nameWords(std::string_view name);
// Whether a game's player is the user: every word of one of the names typed is a word of the player's ("Tester" is
// "Tester, S."; "Sam Tester" is "Tester, Sam-Eric"; "Test" is no one), or the player's whole name is an account's,
// letter case left out.
[[nodiscard]] bool isUserName(std::string_view player, const UserNames& names);
// The side the user played, from the game's players: none when neither, or both, are theirs.
[[nodiscard]] std::optional<chess::Color> userSide(std::string_view white, std::string_view black,
                                                   const UserNames& names);

// The names one after the other, to show; and a text that tells one set of names from another.
[[nodiscard]] std::string namesSaid(const UserNames& names, std::string_view between = ", ");
[[nodiscard]] std::string namesKey(const UserNames& names);

}  // namespace fcg
