#pragma once

// The human-like opponent (#129; Maia-3 in place of Maia 1 since #252, mockup M31), without ImGui: Maia-3 in the
// profile, its download from the catalogue's list, the rating proposed and the one told of its opponent, the network
// loaded once for the session, and what the games ask of it (its move, its answer to a draw offered). The network
// itself is read and computed by study/maia3.hpp.
//
// Maia-3's models are never shipped with the program (they are AGPL-3.0): the user downloads one, the 5M (21 MB) from
// the Play page or the picker's card, the 23M (92 MB) from the card; they are kept in <profile>/networks/maia3/ under
// their published names, checked against the catalogue's SHA-256, and the largest one there plays (point 2). Maia 1's
// networks (nine, one a rating band, in <profile>/networks/maia/) are no longer read: the picker's card says so and
// moves them to the trash, once their files are shown (point 7).

#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <study/maia3.hpp>

#include "board_game.hpp"
#include "engine_catalogue.hpp"
#include "https.hpp"

namespace fcg {

// Maia-3's ratings as the Play page offers them (point 1): Lichess blitz ratings, from 600 to 2600 by 50, the ones its
// networks learnt from.
inline constexpr int MAIA_RATING_LOW     = 600;
inline constexpr int MAIA_RATING_HIGH    = 2600;
inline constexpr int MAIA_RATING_STEP    = 50;
inline constexpr int MAIA_DEFAULT_RATING = 1500;

// A rating as Maia-3 plays at it: held to 600..2600, to the nearest 50 (1525 to 1550).
[[nodiscard]] int maiaRating(int rating);
// The rating proposed: the user's rating against engines (#217, play_rating.hpp; App's ratingAgainstEngines(), none
// before a counted game), else their Lichess rapid rating (an account linked), else 1500; as maiaRating() makes it.
[[nodiscard]] int proposedMaiaRating(std::optional<int> against_engines, std::optional<int> lichess_rapid);
// The rating a game is played at: the one chosen (`chosen`, the slider's; 0: none, the one proposed), else the one
// proposed. A band of Maia 1 chosen before reads as that rating.
[[nodiscard]] int playMaiaRating(int chosen, std::optional<int> against_engines, std::optional<int> lichess_rapid);
// The rating Maia-3 is told its opponent has (point 5): the user's rating against engines, else their Lichess rapid
// rating, else its own (`own`).
[[nodiscard]] int maiaOpponentRating(std::optional<int> against_engines, std::optional<int> lichess_rapid, int own);

// The catalogue's Maia-3 models: the profile's current catalogue's, else the copy built into the program.
[[nodiscard]] const catalogue::NetworkSet* maia3Set(const catalogue::Catalogue& catalogue);
// The model the Play page offers first: the smallest of the set (the 5M).
[[nodiscard]] const catalogue::NetworkFile* maia3Default(const catalogue::NetworkSet& set);

// <profile>/networks/maia3, and a model's file in it under its published name ("maia3-5m.pt").
[[nodiscard]] std::filesystem::path maia3Folder(const std::filesystem::path& profile);
[[nodiscard]] std::filesystem::path maia3File(const std::filesystem::path& profile, const catalogue::NetworkFile& file);
// The models of `set` in the profile, the smallest first.
[[nodiscard]] std::vector<const catalogue::NetworkFile*> maia3Models(const std::filesystem::path& profile,
                                                                     const catalogue::NetworkSet& set);
// The file that plays: the largest network in the folder (a model the program's catalogue may not name too); none
// without one.
[[nodiscard]] std::optional<std::filesystem::path> maia3Used(const std::filesystem::path& profile);

struct NetworksDownload {
    bool ok        = false;
    bool cancelled = false;  // what came is kept, the next try goes on from there
    std::string error;       // in English, the file named
    NetFailure net;          // the failure as a kind (#141)
    std::string model;       // the model asked: "5M"
};
// A model's file downloaded from its repository at the catalogue's revision, checked against the catalogue's SHA-256
// (a file that differs is removed), into maia3Folder(); at once when it is there already. Blocks: from a thread of its
// own. `url_of` gives the file's address (a test's server; Hugging Face's otherwise).
[[nodiscard]] NetworksDownload downloadMaia3(
    const std::filesystem::path& profile, const catalogue::NetworkSet& set, const catalogue::NetworkFile& file,
    DownloadProgress* progress = nullptr, const std::atomic<bool>* cancel = nullptr,
    const std::function<std::string(const catalogue::NetworkFile&)>& url_of = {});

// The network that plays (maia3Used()), read once for the session and shared by whoever asks (a game, the Board, the
// endgames, a tournament); none, with why, when the profile has none or it cannot be read.
[[nodiscard]] std::shared_ptr<const study::Maia3Net> maia3Network(const std::filesystem::path& profile,
                                                                  std::string* error = nullptr);

// Maia 1's networks a profile may still have (#129), in <profile>/networks/maia: their files, by name, with their
// bytes (what a download left half done included).
struct OldNetwork {
    std::filesystem::path file;
    uint64_t bytes = 0;
};
[[nodiscard]] std::filesystem::path maia1Folder(const std::filesystem::path& profile);
[[nodiscard]] std::vector<OldNetwork> maia1Networks(const std::filesystem::path& profile);
// Their folder moved to the trash (`trash`, trash::moveToTrash() when null): false, with why, when it could not be.
using TrashFile = std::function<bool(const std::filesystem::path&, std::string&)>;
bool removeMaia1Networks(const std::filesystem::path& profile, std::string& error, const TrashFile& trash = {});

// Whether the human-like opponent takes a draw the user offers, from its network's win, draw and loss for its side (in
// the spirit of engineAcceptsDraw()): when it expects less than MAIA_DRAW_WORSE of the point (win plus half the draw:
// a clearly worse position for a player of its rating), or, once 20 moves have been played, when it is not better (win
// no more than MAIA_DRAW_EVEN above loss).
inline constexpr double MAIA_DRAW_WORSE = 0.35;
inline constexpr double MAIA_DRAW_EVEN  = 0.05;
[[nodiscard]] bool maiaAcceptsDraw(float win, float draw, float loss, int plies);

// How Maia-3 draws the move it plays (#252, decided 2026-12-13, as its authors' engine does by default): among the
// legal moves with their shares raised to 1 / MAIA_TEMPERATURE and renormalised (study::maiaDrawIndex()), 1 drawing
// with the shares themselves, as players of its rating play; not always the most probable move, so that the same
// position does not always bring the same move. Where it only judges (practical chances' weighting, the "Played at"
// column, the remarks' mood, the endgames' practical move), its shares are read as they are.
inline constexpr double MAIA_TEMPERATURE = 1.0;

// A seed for a game's draws, from std::random_device: once for each game (a game resumed from current.json gets a
// new one).
[[nodiscard]] uint64_t maiaSeed();

// The human-like opponent as the game's loop asks it (BoardMatchSetup::in_process), Maia-3 at `rating` told its
// opponent's (`opponent`), the game's whole history given: its move, drawn with `uniform` (in [0, 1),
// study::maiaUniform() of the game's generator) at MAIA_TEMPERATURE; how sure it is, its most probable move's share
// whichever move is drawn (its thinking time reads it); its win, draw and loss, and its answer to a draw.
[[nodiscard]] std::optional<BoardMatchSetup::InProcessMove> maiaMove(const study::Maia3Net& net,
                                                                     const chess::Board& start,
                                                                     std::span<const chess::Move> moves, int rating,
                                                                     int opponent, double uniform);

// The same as a player of a game (BoardMatchSetup::in_process, or one of `computed`): its draws from a generator of its
// own (std::mt19937_64) seeded with `seed` (maiaSeed() in the program, a fixed one in the tests: the same seed, the
// same moves on every system), asked from the game's thread.
using MaiaPlayer =
    std::function<std::optional<BoardMatchSetup::InProcessMove>(const chess::Board&, std::span<const chess::Move>)>;
[[nodiscard]] MaiaPlayer maiaPlayer(std::shared_ptr<const study::Maia3Net> net, int rating, int opponent,
                                    uint64_t seed);

}  // namespace fcg
