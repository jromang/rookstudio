#pragma once

// FIDE's rating list (mockup M13, board 1), to match the players of the databases with FIDE's: downloaded by the user
// from ratings.fide.com (its combined list, a zip of a text file of fixed columns, about two million players), never
// shipped with RookStudio nor sent anywhere. Read once into a file of RookStudio's in the profile, mapped when it is
// read: its players by FIDE id, and by surname (spelled as written, or as its transliterations alike: nameSkeleton()).
//
// The file read: a header line naming its columns ("ID Number", "Name", "Fed", "Sex", "Tit", "WTit", "OTit", "FOA",
// "SRtng", "SGm", "SK", "RRtng", "RGm", "Rk", "BRtng", "BGm", "BK", "B-day", "Flag"), then a line a player, each value
// under its column's name. A list whose columns differ is refused (FideFormatError), the list kept before staying.

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "mapped_file.hpp"

namespace fcg::study {

struct FidePlayer {
    uint32_t id = 0;
    std::string_view name;                   // "Surname, Given", as FIDE writes it
    std::string federation;                  // "FRA"
    std::string title;                       // "GM", "IM", "WGM"…: the title, else the woman's title; empty when none
    int born     = 0;                        // year, 0 when not told
    int standard = 0, rapid = 0, blitz = 0;  // 0 when not rated
    // The development coefficients K of each rating (#92: a crosstable's rating change); 0 when the list does not
    // give them (a list read before they were kept).
    int k_standard = 0, k_rapid = 0, k_blitz = 0;
    bool woman    = false;
    bool inactive = false;
};

// The list's columns are not those of the lists known: its format changed.
class FideFormatError : public std::runtime_error {
   public:
    using std::runtime_error::runtime_error;
};

struct FideListInfo {
    std::string month;  // "2026-11"
    uint64_t players = 0, rated = 0, standard = 0, rapid = 0, blitz = 0;
};

struct FidePrepareProgress {
    std::atomic<uint64_t> bytes{0};  // of the file read
    std::atomic<uint64_t> total{0};
};

// FIDE's file (the zip as downloaded, or the text file in it) read into `out`, a file of RookStudio's, the list's
// `month` kept in it. Written beside it first, then renamed: a list kept before stays until the new one is whole.
// Throws FideFormatError when the columns are not those known, std::runtime_error when the file cannot be read or
// written, or `cancel` stopped it.
FideListInfo prepareFideList(const std::filesystem::path& source, const std::filesystem::path& out,
                             const std::string& month, FidePrepareProgress& progress, const std::atomic<bool>& cancel);

// A player's numbers, read without a string made: what browsing the list reads of each of its players (#225).
struct FideRow {
    uint32_t id   = 0;
    uint16_t born = 0;                  // 0 when not told
    std::array<uint16_t, 3> ratings{};  // standard, rapid, blitz; 0 when not rated
    uint8_t federation = 255;           // in FideList::federations(), 255 when none
    uint8_t title      = 0;             // 0 none, then GM, IM, FM, CM, WGM, WIM, WFM, WCM
    bool woman = false, inactive = false;
};

class FideList {
   public:
    // Throws std::runtime_error when the file is not one prepareFideList() wrote.
    explicit FideList(const std::filesystem::path& file);
    [[nodiscard]] const FideListInfo& info() const noexcept { return info_; }
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    [[nodiscard]] FidePlayer player(std::size_t i) const;
    [[nodiscard]] FideRow row(std::size_t i) const;
    [[nodiscard]] std::string_view name(std::size_t i) const { return nameOf(i); }
    // The federations' codes, as FideRow::federation numbers them.
    [[nodiscard]] const std::vector<std::string>& federations() const noexcept { return federations_; }
    [[nodiscard]] static std::string_view titleName(uint8_t title);
    [[nodiscard]] std::optional<std::size_t> byId(uint32_t id) const;
    // The players whose surname (nameParts()) is `surname`; whose surname's skeleton (nameSkeleton()) is `skeleton`.
    [[nodiscard]] std::vector<std::size_t> bySurname(std::string_view surname) const;
    [[nodiscard]] std::vector<std::size_t> bySkeleton(std::string_view skeleton) const;

   private:
    [[nodiscard]] std::string_view nameOf(std::size_t i) const;
    MappedFile file_;
    FideListInfo info_;
    std::size_t count_          = 0;
    std::size_t record_         = 0;  // the bytes of a player: 20 in the first version, 24 with the K
    const uint8_t* records_     = nullptr;
    const char* names_          = nullptr;
    uint64_t names_end_         = 0;
    const uint8_t* by_surname_  = nullptr;
    const uint8_t* by_skeleton_ = nullptr;
    std::vector<std::string> federations_;
};

// ---------------------------------------------------------------------------------------------------------------------
// The month before, in short (#225, mockup M32, board "Players"): when a new list replaces the one kept, each rated
// player's three ratings of the list it replaces, for the change of a month and the biggest rises. A file of its own
// in the profile's fide folder:
//
//   "RSFPREV1", its month ("2026-11", 8 bytes), the count of players (4 bytes), then the players in the order of
//   their ids: the id's gap from the one before (a varint), a byte of the speeds they are rated at (1 standard, 2
//   rapid, 4 blitz), and those ratings (2 bytes each): about 5 bytes a player.

// `list`'s rated players written into `out` (replaced whole once written). Throws std::runtime_error when it cannot be.
void writeFidePrevious(const FideList& list, const std::filesystem::path& out);

class FidePrevious {
   public:
    // Throws std::runtime_error when the file is not one writeFidePrevious() wrote.
    explicit FidePrevious(const std::filesystem::path& file);
    [[nodiscard]] const std::string& month() const noexcept { return month_; }
    [[nodiscard]] std::size_t size() const noexcept { return ids_.size(); }
    // A player's three ratings that month; none when they were not rated then.
    [[nodiscard]] std::optional<std::array<uint16_t, 3>> ratings(uint32_t id) const;
    // The same, `at` the place to look from (a walk through ids in order: moved forward, never back).
    [[nodiscard]] std::optional<std::array<uint16_t, 3>> ratingsFrom(std::size_t& at, uint32_t id) const;

   private:
    std::string month_;
    std::vector<uint32_t> ids_;
    std::vector<std::array<uint16_t, 3>> ratings_;
};

// ---------------------------------------------------------------------------------------------------------------------
// The list browsed (#225): its active players rated at a speed, ranked, filtered by federation, sex and age; the ages
// by FIDE's rule on the birth year (the list's year less the birth year): juniors 20 and under, seniors 50 and over or
// 65 and over.

enum class FideAge : uint8_t { Any, Juniors, Seniors50, Seniors65 };

struct FideBrowseQuery {
    int speed = 0;           // 0 standard, 1 rapid, 2 blitz
    std::string federation;  // "FRA"; empty: all
    bool women  = false;
    FideAge age = FideAge::Any;
    bool rises  = false;  // the biggest rises first (the month before needed): those without a rating then left out
    std::string name;     // letters of their name (folded: lower case, no accents); empty: any
};

struct FideBrowseRow {
    uint32_t index  = 0;      // in the list
    uint16_t rating = 0;      // at the speed
    int16_t change  = 0;      // since the month before, at the speed
    bool known      = false;  // the month before rated them at the speed: `change` is theirs
};

[[nodiscard]] bool fideJunior(int born, int year) noexcept;
[[nodiscard]] bool fideSenior(int born, int year, int age) noexcept;

// The players of the query, the highest rated first (the biggest rise first with `rises`, then the highest rated).
[[nodiscard]] std::vector<FideBrowseRow> browseFideList(const FideList& list, const FidePrevious* previous,
                                                        const FideBrowseQuery& query,
                                                        const std::atomic<bool>* cancel = nullptr);

}  // namespace fcg::study
