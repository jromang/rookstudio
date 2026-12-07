#pragma once

// The catalogue of the named openings (#176, mockup M23, board 1): Lichess's table (OpeningNames) as families, a
// family's variations as a tree, searched by a name or by moves, each line's games counted in the databases' trees.
//
// A family is the name up to its first colon or comma ("French Defense"; "King's Indian Attack" for "King's Indian
// Attack, with Bf5"). In a family, a line is under the line of the family whose moves start it, the longest one: the
// Milner-Barry Gambit (6.Bd3) under the Paulsen Attack (5.Nf3). A line that keeps the name of one of the variations it
// is under is no variation of its own: the table names the positions on the way after the variation they are in
// ("Advance Variation" at 3.e5, 3…c5, 4.c3 and 4…Nc6; "French Defense" at 1…e6 and 2…d5). It belongs to that variation,
// and the lines after it are under it: the Exchange and the Advance Variation, after 2…d5, under the French Defense.
// Siblings follow their ECO codes, then their lengths, then their names.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

#include "opening_names.hpp"
#include "repertoire.hpp"

namespace fcg::study {

// A named variation of a family: its first line in the table, and the later lines that keep its name.
struct CatalogueVariation {
    std::size_t entry = 0;          // its first line, in the table (OpeningNames): its shortest
    std::vector<std::size_t> kept;  // the lines that keep its name, in the table, the shortest first
    int parent = -1;                // the variation it is under, in its family's list; -1: one of the family's tops
    int depth  = 0;                 // under how many variations
    std::string shown;              // its name under its parent: "Milner-Barry Gambit"; the whole name at a top
    std::size_t from = 0;           // the plies of its first line its parent's first line has: its moves come after
};

struct CatalogueFamily {
    std::string name;                 // "French Defense"
    std::string first_eco, last_eco;  // the lowest and highest codes of its lines: "C00", "C19"
    uint8_t letters = 0;              // the ECO letters of its lines: 1 for A, 2 for B, ..., 16 for E
    // Each after its parent, the parent's variations one after the other, each followed by what is under it.
    std::vector<CatalogueVariation> variations;
};

class OpeningCatalogue {
   public:
    // The families of `names`, which must outlive the catalogue.
    explicit OpeningCatalogue(const OpeningNames& names);

    [[nodiscard]] const OpeningNames& names() const noexcept { return *names_; }
    // The most variations first, then by name.
    [[nodiscard]] const std::vector<CatalogueFamily>& families() const noexcept { return families_; }
    [[nodiscard]] std::size_t variations() const noexcept { return variations_; }
    // The variations whose first line has an ECO code of `letter` ('A' to 'E').
    [[nodiscard]] std::size_t variations(char letter) const noexcept;
    // A line's position, by its Polyglot key.
    [[nodiscard]] uint64_t key(std::size_t entry) const { return keys_[entry]; }
    // A line's name as the search reads it (foldName()).
    [[nodiscard]] const std::string& folded(std::size_t entry) const { return folded_[entry]; }

    // A variation, by its family and its place in the family's list.
    struct Place {
        std::size_t family                  = 0;
        std::size_t variation               = 0;
        bool operator==(const Place&) const = default;
    };
    [[nodiscard]] const CatalogueVariation& at(Place p) const { return families_[p.family].variations[p.variation]; }
    // The variation a line of the table is, or belongs to.
    [[nodiscard]] Place place(std::size_t entry) const { return places_[entry]; }
    // The first variation of that whole name, in the families' order.
    [[nodiscard]] std::optional<Place> find(std::string_view name) const;

   private:
    const OpeningNames* names_;
    std::vector<CatalogueFamily> families_;
    std::vector<uint64_t> keys_;
    std::vector<std::string> folded_;
    std::vector<Place> places_;  // by line of the table
    std::size_t variations_ = 0;
    std::array<std::size_t, 5> by_letter_{};
};

// The family of a name of the table: up to its first colon or comma.
[[nodiscard]] std::string_view catalogueFamily(std::string_view name);

// A name as the search compares it: foldText()'s letters, the accents of Central Europe's names taken off too ("č"),
// without apostrophes ("queens gambit" finds "Queen's Gambit").
[[nodiscard]] std::string foldName(std::string_view text);

// What is typed in the catalogue's search: words of a name, ECO codes, moves, or several ("Sicilian Bb5").
struct CatalogueQuery {
    std::vector<std::string> words;  // folded (foldName()): each is in the name
    std::vector<std::string> ecos;   // "C02", "B9": the code of the variation's first line starts with one of them
    std::vector<std::string> moves;  // SAN, without check marks: one of the variation's lines plays them in a row
    // Where those moves start in the line, in plies from the start: given by the first move's number ("3.e5", "3…c5"),
    // else 0 when they are a line from the start, else -1: anywhere.
    int ply = -1;
    [[nodiscard]] bool empty() const noexcept { return words.empty() && ecos.empty() && moves.empty(); }
};
// `text` read: a move numbered or not, in English letters ("Nf3", "O-O", "exd5", "3…c5"); an ECO code (a letter from A
// to E and one or two figures); a word of a name otherwise.
[[nodiscard]] CatalogueQuery catalogueQuery(std::string_view text);
[[nodiscard]] bool matches(const OpeningCatalogue& catalogue, const CatalogueVariation& variation,
                           const CatalogueQuery& query);

// The games of each line of the table in each base's tree, by base then by line: 0 for a position fewer than two games
// reach, none for a tree older than its database's edits. Empty once `cancel` is set. A tree that cannot be read
// throws its StoreError.
[[nodiscard]] std::vector<std::vector<uint64_t>> catalogueGames(const OpeningCatalogue& catalogue,
                                                                const std::vector<TreeBase>& bases,
                                                                const std::atomic<bool>& cancel);

// The last named position of a line from the usual start, each found by its key (a transposition has its name): its
// line in the table, the name of the opening the line is in; none before the first.
[[nodiscard]] std::optional<std::size_t> lastNamed(const OpeningNames& names, std::span<const chess::Move> path);

}  // namespace fcg::study
