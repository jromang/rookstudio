#pragma once

// Links in comments (#185, mockup M19, board 3), kept in PGN in forms other programs leave alone: a web page as its
// address in angle brackets after the words that name it ("the guide <https://rookstudio.eu/guide/>"); another game
// as readable words ("see Lindqvist – Rossi, Gand 2019") and a command of its own, which RookStudio reads and other
// programs keep or drop: [%rs game "label" "database" number "White" "Black" "date" "round" ply].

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

// A web address in angle brackets in a text: where it is (the brackets included) and the address.
struct WebLink {
    std::size_t begin = 0, end = 0;
    std::string url;
};
[[nodiscard]] std::vector<WebLink> webLinks(std::string_view text);
// The address's host, as a link shows it: "rookstudio.eu".
[[nodiscard]] std::string linkHost(std::string_view url);

}  // namespace fcg::study
