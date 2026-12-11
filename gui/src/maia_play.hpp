#pragma once

// The human-like opponent (#129, mockup M28, points 1 to 4 and 6), without ImGui: the Maia networks in the profile,
// their download from the catalogue's list, the band proposed, a network loaded once for the session, and what the
// games ask of it (its move, its answer to a draw offered). The networks themselves are read and computed by
// study/maia.hpp.
//
// The networks are never shipped with the program (they are GPL-3.0): the user downloads them, all nine or one band,
// from the picker's card or from the Play page's strength card; they are kept in <profile>/networks/maia/ under the
// release's names and checked against the catalogue's SHA-256.

#include <array>
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <study/maia.hpp>

#include "board_game.hpp"
#include "engine_catalogue.hpp"
#include "https.hpp"

namespace fcg {

// The rating bands of Maia 1's networks, in Lichess's ratings.
inline constexpr std::array<int, 9> MAIA_BANDS = {1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800, 1900};
inline constexpr int MAIA_DEFAULT_BAND         = 1500;

// The band nearest a rating (the lower of two as near).
[[nodiscard]] int nearestBand(int rating);
// The user's rating against engines (#217, point 16): none until that rating exists.
[[nodiscard]] std::optional<int> ratingAgainstEngines();
// The band proposed: the one nearest the user's rating against engines, else their Lichess rapid rating (an account
// linked), else 1500.
[[nodiscard]] int proposedBand(std::optional<int> against_engines, std::optional<int> lichess_rapid);
// The band a game is played at: the one chosen (`band`, a chip of the strength card), else the one proposed.
[[nodiscard]] int playBand(int band, std::optional<int> against_engines, std::optional<int> lichess_rapid);

// <profile>/networks/maia, and a band's file in it ("maia-1500.pb.gz").
[[nodiscard]] std::filesystem::path maiaFolder(const std::filesystem::path& profile);
[[nodiscard]] std::filesystem::path maiaFile(const std::filesystem::path& profile, int band);
// Whether a band's network is in the profile.
[[nodiscard]] bool maiaPresent(const std::filesystem::path& profile, int band);
// The bands whose network is in the profile, the lowest first.
[[nodiscard]] std::vector<int> maiaBands(const std::filesystem::path& profile);
// The bytes they take.
[[nodiscard]] uint64_t maiaBytes(const std::filesystem::path& profile);
// The networks deleted from the profile (the folder and what a download left in it); false, with why, when one could
// not be.
bool removeMaiaNetworks(const std::filesystem::path& profile, std::string& error);

// The catalogue's Maia networks: the profile's current catalogue's, else the copy built into the program.
[[nodiscard]] const catalogue::NetworkSet* maiaSet(const catalogue::Catalogue& catalogue);

// A download of several networks under way: the file being downloaded, the bytes of those before it, the whole.
struct NetworksProgress {
    DownloadProgress file;
    std::atomic<uint64_t> done{0};
    std::atomic<uint64_t> total{0};
    std::atomic<int> band{0};  // the one being downloaded
    [[nodiscard]] double fraction() const {
        const auto t = total.load();
        return t ? static_cast<double>(done.load() + file.bytes.load()) / static_cast<double>(t) : 0.0;
    }
};

struct NetworksDownload {
    bool ok        = false;
    bool cancelled = false;  // what came is kept, the next try goes on from there
    std::string error;       // in English, the file named
    NetFailure net;          // the failure as a kind (#141)
    std::vector<int> bands;  // the bands now in the profile, of those asked
};
// The networks of `bands` that the profile lacks, downloaded one after the other from their release, each checked
// against the catalogue's SHA-256 (a file that differs is removed), into maiaFolder(). Blocks: from a thread of its
// own. `url_of` gives a file's address (a test's server; the release's otherwise).
[[nodiscard]] NetworksDownload downloadMaia(
    const std::filesystem::path& profile, const catalogue::NetworkSet& set, std::span<const int> bands,
    NetworksProgress* progress = nullptr, const std::atomic<bool>* cancel = nullptr,
    const std::function<std::string(const catalogue::NetworkFile&)>& url_of = {});

// A band's network, read once for the session and shared by whoever asks (a game, the Board, the endgames); none,
// with why, when the profile lacks it or it cannot be read.
[[nodiscard]] std::shared_ptr<const study::MaiaNet> maiaNetwork(const std::filesystem::path& profile, int band,
                                                                std::string* error = nullptr);

// Whether the human-like opponent takes a draw the user offers, from its network's win, draw and loss for its side (in
// the spirit of engineAcceptsDraw()): when it expects less than MAIA_DRAW_WORSE of the point (win plus half the draw:
// a clearly worse position for a player of its band), or, once 20 moves have been played, when it is not better (win
// no more than MAIA_DRAW_EVEN above loss).
inline constexpr double MAIA_DRAW_WORSE = 0.35;
inline constexpr double MAIA_DRAW_EVEN  = 0.05;
[[nodiscard]] bool maiaAcceptsDraw(float win, float draw, float loss, int plies);

// The human-like opponent as the game's loop asks it (BoardMatchSetup::in_process): its move, its win, draw and loss,
// and its answer to a draw.
[[nodiscard]] std::optional<BoardMatchSetup::InProcessMove> maiaMove(const study::MaiaNet& net,
                                                                     const chess::Board& start,
                                                                     std::span<const chess::Move> moves);

}  // namespace fcg
