#pragma once

// A game's media folder (#186, mockup M24, board "Lesson", point 17): what is attached to a game is kept beside its
// database, in a folder of its own, "<database>.media/<id>/" (a PGN file's beside the file: "<file>.media/<id>/"; an
// unsaved game's in the profile until it is saved), and the game says so in a [Media "<id>"] tag, which other programs
// ignore. The folder holds media.json, which says what is there: a video made elsewhere (copied into the folder, or
// linked where it is) and its marks, each a move and the video's time at it. The lesson recorded on the board (its
// voice, steps, chapters and pictures, #186's second part) adds its own keys to the same file: what this version does
// not know is kept as it was read and written back.
//
// An id is a few random letters and figures, never changed once given: a game copied to another database takes its
// folder along under the same id, and its two copies then share nothing.
//
// A move is known by its line's moves from the start, in SAN (its path): a mark stays on its move whatever is added,
// removed or commented elsewhere in the game, and is lost only when a move of its own path changes.

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <json.hpp>

#include "game.hpp"

namespace fcg::study {

inline constexpr std::string_view MEDIA_TAG  = "Media";
inline constexpr std::string_view MEDIA_FILE = "media.json";
inline constexpr int MEDIA_VERSION           = 1;

// A move by its line's moves from the start, in SAN ("e4", "e5", "Nf3").
using MovePath = std::vector<std::string>;

// A video made elsewhere: its file's name in the folder (copied), or its absolute path (linked).
struct MediaVideo {
    std::string file;
    bool linked                              = false;
    double duration                          = 0;  // seconds, as read when it was attached
    bool operator==(const MediaVideo&) const = default;
};

// A move and the video's time at it.
struct MediaMark {
    MovePath path;
    double time                             = 0;
    bool operator==(const MediaMark&) const = default;
};

struct GameMedia {
    int version = MEDIA_VERSION;
    std::optional<MediaVideo> video;
    std::vector<MediaMark> marks;  // in the order of their times
    // The keys this version does not know (the lesson's steps, chapters...), kept as read.
    nlohmann::json other                    = nlohmann::json::object();
    bool operator==(const GameMedia&) const = default;
};

[[nodiscard]] nlohmann::json mediaJson(const GameMedia& media);
// What cannot be read is left out; a newer version's keys kept in `other`.
[[nodiscard]] GameMedia mediaFromJson(const nlohmann::json& j);

// The folder of a database's (or a PGN file's) media: "<file>.media" beside it.
[[nodiscard]] std::filesystem::path mediaRoot(const std::filesystem::path& database);
// A game's folder in it.
[[nodiscard]] std::filesystem::path mediaFolder(const std::filesystem::path& root, std::string_view id);

// The game's [Media] id; empty when it has none.
[[nodiscard]] std::string mediaId(const ReplayGame& game);
// Its [Media] tag set to `id` (removed for an empty one), after its other tags.
void setMediaId(ReplayGame& game, std::string_view id);
// A new id: eight random lowercase letters and figures, none taken in `root`.
[[nodiscard]] std::string newMediaId(const std::filesystem::path& root);
// Whether `id` can name a folder: letters, figures, '-' and '_', 1 to 64 of them.
[[nodiscard]] bool validMediaId(std::string_view id);

// media.json of `folder`: nullopt when there is none, or it cannot be read (`error` says why).
[[nodiscard]] std::optional<GameMedia> readMedia(const std::filesystem::path& folder, std::string* error = nullptr);
// Written whole (a temporary file renamed over it), the folder made when missing. False and why when it cannot be.
bool writeMedia(const std::filesystem::path& folder, const GameMedia& media, std::string* error = nullptr);

// The video's file: in the folder, or where it is linked.
[[nodiscard]] std::filesystem::path videoPath(const std::filesystem::path& folder, const MediaVideo& video);

// A media folder moved (`from` removed once copied when a rename cannot cross file systems), or copied, to `to`, which
// must not be there. False and why when it cannot be.
bool moveMediaFolder(const std::filesystem::path& from, const std::filesystem::path& to, std::string* error = nullptr);
bool copyMediaFolder(const std::filesystem::path& from, const std::filesystem::path& to, std::string* error = nullptr);
// A game's media folder `from` taken to `root` as the game is saved there: moved (an unsaved game's, the first time it
// is saved) or copied (a copy, which shares nothing). The id the folder has there: its own, or a new one when its own
// is taken there (a copy beside the same database always gets one); its own when it is there already and moved. nullopt
// when it cannot be done (`error` says why), the folder left where it was.
[[nodiscard]] std::optional<std::string> carryMedia(const std::filesystem::path& from,
                                                    const std::filesystem::path& root, bool move,
                                                    std::string* error = nullptr);

// The path of the move that leads to position `ply` of `line` (-1 the game); empty for the start.
[[nodiscard]] MovePath movePath(const GameTree& tree, int line, int ply);
// Where a path's move is now: the line that holds it and the position it leads to; nullopt when no line of the game
// plays those moves.
[[nodiscard]] std::optional<std::pair<int, int>> pathPlace(const GameTree& tree, const MovePath& path);
// Every mark's place at once (nullopt for those lost), in their order: once for a game, however many marks.
[[nodiscard]] std::vector<std::optional<std::pair<int, int>>> markPlaces(const GameTree& tree,
                                                                         const std::vector<MediaMark>& marks);

// A mark set on a move, replacing the one it had; the marks kept in the order of their times.
void setMark(GameMedia& media, MovePath path, double time);
// The mark of a move taken off; false when it had none.
bool removeMark(GameMedia& media, const MovePath& path);
// The index of the mark of the latest time at or before `time` among those whose place is known (`places`, as
// markPlaces() gives them); nullopt before the first.
[[nodiscard]] std::optional<std::size_t> markBefore(const GameMedia& media,
                                                    const std::vector<std::optional<std::pair<int, int>>>& places,
                                                    double time);

}  // namespace fcg::study
