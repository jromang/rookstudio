#pragma once

// A FIDE player's rating month by month (#225, mockup M32, board "Players"), as the FIDE card draws it: asked of
// Lichess once (its /api/fide/player/{id}/ratings answers each speed's points as numbers YYYYMMRRRR, a run of months
// at one rating given by its first and last months only), kept in the profile, then completed by each FIDE list
// downloaded afterwards, a list's month never replacing one Lichess gave.
//
// FIDE published its list twice a year (January, July) until 1999, four times (January, April, July, October) from
// 2000, six times (the odd months) from July 2009, and every month from July 2012: the months between two lists are
// no gap. A list month without a rating, between two that have one, is a gap: the curve stops there, it draws no
// slope over it.

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fcg::study {

inline constexpr int FIDE_SPEEDS = 3;  // standard, rapid, blitz

// A month as year * 100 + month (202612), and its rating.
using FideMonths = std::map<int, int>;

// Whether FIDE published a list that month; the next month it did, after `month`.
[[nodiscard]] bool fideListMonth(int month);
[[nodiscard]] int nextFideListMonth(int month);

// Lichess's points read ("2015081568": August 2015, 1568): a point each, and the list months between two points of the
// same rating filled with it (a run). A point that does not read is passed over.
[[nodiscard]] FideMonths fideMonthsOfPoints(std::span<const int64_t> points);

// The lines of a curve: its months in order, cut where a month of FIDE's calendar lacks between two that have one.
[[nodiscard]] std::vector<std::vector<std::pair<int, int>>> fideCurveLines(const FideMonths& months);

struct FideHistory {
    int64_t id = 0;
    std::array<std::vector<int64_t>, FIDE_SPEEDS> points;  // as Lichess gave them
    std::array<FideMonths, FIDE_SPEEDS> lists;             // the months of the FIDE lists downloaded since
    int64_t asked = 0;                                     // when Lichess gave it, seconds since the epoch

    // Lichess's months (its runs filled), then the lists' where Lichess gave none.
    [[nodiscard]] FideMonths merged(int speed) const;
    // A list's month and the player's ratings in it (0: not rated at that speed): kept for each speed where Lichess
    // gave none that month. True when something was added.
    bool addListMonth(int month, const std::array<int, FIDE_SPEEDS>& ratings);
    // The first and last months of all speeds; none when it has no month.
    [[nodiscard]] std::optional<std::pair<int, int>> span() const;
};

// The profile's histories, by FIDE id, kept in a file (lichess-cache/fide-history.json): read once, written when one
// changes. A file that does not read is left as it is and read as none.
class FideHistories {
   public:
    explicit FideHistories(std::filesystem::path file);
    [[nodiscard]] const FideHistory* byId(int64_t id) const;
    void keep(FideHistory history);
    // A list's month added to every history it knows (`ratings` gives a player's three ratings, none when the list
    // has not got them). True when one changed.
    template <typename Ratings>
    bool addListMonth(int month, Ratings&& ratings) {
        bool changed = false;
        for (auto& [id, h] : histories_)
            if (const std::optional<std::array<int, FIDE_SPEEDS>> r = ratings(id)) changed |= h.addListMonth(month, *r);
        return changed;
    }
    [[nodiscard]] std::size_t size() const noexcept { return histories_.size(); }
    void save() const;

   private:
    std::filesystem::path file_;
    std::map<int64_t, FideHistory> histories_;
};

// "2026-12" as 202612; 0 when it is not a month.
[[nodiscard]] int fideMonthOf(std::string_view key);

}  // namespace fcg::study
