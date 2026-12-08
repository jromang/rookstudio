#pragma once

// Links in comments (#185, mockup M19, board 3), kept in PGN in forms other programs leave alone: a web page as its
// address in angle brackets after the words that name it ("the guide <https://rookstudio.eu/guide/>"); another game
// as readable words ("see Lindqvist – Rossi, Gand 2019") and a command of its own, which RookStudio reads and other
// programs keep or drop: [%rs game "label" "database" number "White" "Black" "date" "round" ply]. A picture shown
// under a comment (#186): a file of the game's media folder and its caption, in a command of its own beside them,
// [%rs picture "pictures/round3.jpg" "caption"].

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fcg::study {

struct GameLink {
    std::string label;                      // the words of the comment that name it
    std::string database;                   // the database's name in the list when it was quoted
    uint64_t number = 0;                    // the game's number there
    std::string white, black, date, round;  // to find it again elsewhere
    int ply = 0;                            // the position it opens at
};

[[nodiscard]] std::string gameLinkCommand(const GameLink& link);
// A [%rs game ...] command read back; none for another command, or one cut short.
[[nodiscard]] std::optional<GameLink> readGameLink(std::string_view command);
// The [%rs game ...] commands written in a text taken out of it (into `links`), the text returned without them.
[[nodiscard]] std::string takeGameLinks(std::string_view text, std::vector<std::string>& links);

// A picture of a comment: its file, relative to the game's media folder ("pictures/round3.jpg"), and its caption.
struct CommentPicture {
    std::string file;
    std::string caption;
    bool operator==(const CommentPicture&) const = default;
};
[[nodiscard]] std::string pictureCommand(const CommentPicture& picture);
// A [%rs picture ...] command read back; none for another command, one cut short, or a file outside the folder.
[[nodiscard]] std::optional<CommentPicture> readPicture(std::string_view command);
// The [%rs picture ...] commands written in a text taken out of it (into `commands`), the text returned without them.
[[nodiscard]] std::string takePictures(std::string_view text, std::vector<std::string>& commands);
// The pictures of a move's commands, in their order.
[[nodiscard]] std::vector<CommentPicture> picturesOf(const std::vector<std::string>& commands);

// A web address in angle brackets in a text: where it is (the brackets included) and the address.
struct WebLink {
    std::size_t begin = 0, end = 0;
    std::string url;
};
[[nodiscard]] std::vector<WebLink> webLinks(std::string_view text);
// The address's host, as a link shows it: "rookstudio.eu".
[[nodiscard]] std::string linkHost(std::string_view url);

}  // namespace fcg::study
