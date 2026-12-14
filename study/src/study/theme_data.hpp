#pragma once

// What a database keeps of its games' themes (#162, mockup M32, Main): the themes the program found in each game, and
// the user's own tree of themes. Both are part of the database, named in its manifest and committed as its table of
// names is (store.hpp): they travel with its copies, versions and backups, and nothing is written into the games.
// themes.hpp finds them and reads them.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace fcg::study {

using GameId = uint64_t;

// A game's themes as kept: the themes White had in bits 0 to 31, Black's in bits 32 to 62 (a theme of the game, not of
// a side: both), and THEMES_FOUND once the game was looked at, its themes none or some.
inline constexpr uint64_t THEMES_FOUND = uint64_t{1} << 63;
[[nodiscard]] constexpr uint32_t whiteThemes(uint64_t kept) noexcept { return static_cast<uint32_t>(kept); }
[[nodiscard]] constexpr uint32_t blackThemes(uint64_t kept) noexcept {
    return static_cast<uint32_t>(kept >> 32) & 0x7FFFFFFFu;
}
[[nodiscard]] constexpr uint64_t keptThemes(uint32_t white, uint32_t black) noexcept {
    return THEMES_FOUND | uint64_t{black & 0x7FFFFFFFu} << 32 | white;
}

// A game replaced (Snapshot::Version) when its themes were found: one whose version differs since is looked at again.
struct ThemeVersion {
    GameId id                                  = 0;
    uint32_t segment                           = 0;
    uint32_t local                             = 0;
    bool operator==(const ThemeVersion&) const = default;
};

// The themes found, game by game (themes-NNNNNN.bin).
struct FoundThemes {
    uint32_t rules = 0;           // the rules' version that found them (THEME_RULES): another one finds them again
    std::vector<uint64_t> games;  // by game number; a game past them, or without THEMES_FOUND, not looked at yet
    std::vector<ThemeVersion> versions;  // the games replaced when they were looked at, by number

    [[nodiscard]] bool empty() const noexcept { return games.empty(); }
    [[nodiscard]] uint64_t of(GameId id) const noexcept { return id < games.size() ? games[id] : 0; }
    // "RSTHEME1", the rules' version, the versions, then the games: 8 bytes each.
    [[nodiscard]] std::string bytes() const;
    // Throws StoreError (Damaged) when the bytes are not such a file.
    [[nodiscard]] static FoundThemes fromBytes(std::string_view bytes);
};

// A theme of the user's own: a folder of games in a tree, filed by hand, or found by a kept search (its rule).
struct OwnTheme {
    uint32_t id     = 0;  // its own, never given again in the database: what its children, the undo and a search name
    uint32_t parent = 0;  // the theme it is in, 0 at the top
    std::string name;
    std::vector<GameId> games;  // filed by hand, sorted
    // A kept search followed (its criteria as the search panel keeps them, JSON): its games are those it finds, found
    // again once the database changed. Empty: none.
    std::string rule;
    std::string rule_name;                       // the kept search's name
    std::vector<GameId> found;                   // what it found, sorted
    uint64_t found_of                      = 0;  // what it was found for, the window's to say (0: never)
    bool operator==(const OwnTheme&) const = default;

    // Its games: those filed and those its rule found, sorted, once each.
    [[nodiscard]] std::vector<GameId> all() const;
    [[nodiscard]] bool has(GameId id) const;
};

// The user's tree of themes (own-themes-NNNNNN.json).
struct OwnThemes {
    std::vector<OwnTheme> themes;  // a parent before its children, each level in the order the user left it
    uint32_t next = 1;             // the next theme's id

    [[nodiscard]] bool empty() const noexcept { return themes.empty(); }
    [[nodiscard]] const OwnTheme* find(uint32_t id) const;
    [[nodiscard]] OwnTheme* find(uint32_t id);
    // Its name with those of the themes it is in: "Typical plans › Minority attack".
    [[nodiscard]] std::string path(uint32_t id) const;
    // How deep it is: 0 at the top.
    [[nodiscard]] int depth(uint32_t id) const;
    // The themes a game is in, in the tree's order.
    [[nodiscard]] std::vector<uint32_t> themesOf(GameId id) const;

    // A new theme under `parent` (0: the top), last there: its id.
    uint32_t add(std::string name, uint32_t parent = 0);
    // Out of the tree with the themes in it; their games stay in the database. False when it is not there.
    bool remove(uint32_t id);
    // Moved under `parent` (0: the top), last there; false when it would go into itself or one of its own.
    bool move(uint32_t id, uint32_t parent);
    // Games filed in a theme (those already there kept once): how many were not there yet.
    std::size_t file(uint32_t id, const std::vector<GameId>& games);

    // As kept: JSON, the themes in the tree's order. Throws StoreError (Damaged) for a file that does not read.
    [[nodiscard]] std::string bytes() const;
    [[nodiscard]] static OwnThemes fromBytes(std::string_view bytes);
};

}  // namespace fcg::study
