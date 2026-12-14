#pragma once

// FIDE cards for the players of the databases (#57, mockup M8, board "Prep"): title, federation, birth year and the
// three ratings, asked of Lichess, which keeps FIDE's list (no account), on demand only, since a private database may
// name private persons: by the FIDE id a game gives (WhiteFideId), else by the name, the user confirming the match when
// several players have it. The cards are kept in the profile.
//
// Their photo and their rating month by month (#225, mockup M32, board "Players"), each asked of Lichess on the
// user's gesture (or, for the photo, the setting "always" they chose), one request a player, without an account: the
// photo is the picture Lichess's card names (FIDE's, on image.lichess.org, as WebP, about 5 KB), kept beside the cards
// with its credit; the history is /api/fide/player/{id}/ratings (study/fide_history.hpp), kept too. A photo never
// leaves the profile.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <study/fide_history.hpp>

#include "lichess_api.hpp"

namespace fcg::lichess {

struct FideCard {
    int64_t id = 0;
    std::string name, title, federation;
    int year     = 0;  // of birth, 0 when not told
    int standard = 0, rapid = 0, blitz = 0;
    bool inactive = false;
    int64_t asked = 0;  // when Lichess gave it, seconds since the epoch
    // Its photo as Lichess's card names it: 100 and 500 pixels a side, and the credit to show beside it; empty when
    // Lichess has none, or the card was not Lichess's (FIDE's list browsed).
    std::string photo_small, photo_medium, photo_credit;
    bool photo_unknown = false;  // a card kept before the photos were: Lichess's card asked again for its photo
};
[[nodiscard]] Answer<FideCard> fidePlayer(int64_t id, const std::atomic<bool>* cancel = nullptr);
// Its rating month by month, as Lichess keeps it (`id` and `asked` set).
[[nodiscard]] Answer<study::FideHistory> fideRatings(int64_t id, const std::atomic<bool>* cancel = nullptr);
// A photo's bytes, from the address a card names: refused (without a request) when it is not one of Lichess's
// image hosts (or the test's server, servers().api), or larger than a megabyte.
[[nodiscard]] Answer<std::string> fidePhoto(const std::string& url, const std::atomic<bool>* cancel = nullptr);
[[nodiscard]] bool fidePhotoUrlAllowed(std::string_view url);
// Where a player's photo is kept: <folder>/<id>.webp (or .jpg, .png as it came).
[[nodiscard]] std::filesystem::path fidePhotoFile(const std::filesystem::path& folder, int64_t id,
                                                  std::string_view bytes);
[[nodiscard]] std::optional<std::filesystem::path> keptFidePhoto(const std::filesystem::path& folder, int64_t id);
[[nodiscard]] Answer<std::vector<FideCard>> fideSearch(const std::string& name,
                                                       const std::atomic<bool>* cancel = nullptr);

// A name as a key: its letters and digits, lower case, in order ("Carlsen, Magnus" and "carlsen magnus" match).
[[nodiscard]] std::string fideNameKey(std::string_view name);
// Of a search's players, the one whose name is `name`'s; none when none or several are (the user chooses then).
[[nodiscard]] std::optional<FideCard> fideMatch(const std::vector<FideCard>& found, std::string_view name);
// Its page on lichess.org.
[[nodiscard]] std::string fideUrl(const FideCard& card);

// The profile's cards, by id and by the names confirmed for them, kept in a file.
class FideCards {
   public:
    explicit FideCards(std::filesystem::path file);
    [[nodiscard]] const FideCard* byName(std::string_view name) const;
    [[nodiscard]] const FideCard* byId(int64_t id) const;
    // The names confirmed for a card, as kept (folded keys: fideNameKey()).
    [[nodiscard]] std::vector<std::string> namesOf(int64_t id) const;
    // A card Lichess gave, and the database's name it is the card of (none: by its id only).
    void keep(const FideCard& card, std::string_view name = {});
    void save() const;

   private:
    std::filesystem::path file_;
    std::map<int64_t, FideCard> cards_;
    std::map<std::string, int64_t> names_;  // fideNameKey → id
};

}  // namespace fcg::lichess
