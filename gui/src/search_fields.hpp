#pragma once

// The fields of the Databases page's search panel, as a search kept in the profile holds them (M1, board 6;
// searches.json), and what reads and writes them without the window (#117): the pattern's men and language put
// together and taken apart, a kept search as JSON and back.

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <atomic>
#include <memory>
#include <optional>
#include <utility>

#include <json.hpp>
#include <study/patterns.hpp>
#include <study/query.hpp>
#include <study/search.hpp>

namespace fcg {

// What a pattern's square holds when it must be empty (the other values: a man, side * 6 + kind; -1 anything).
inline constexpr int8_t kEmptySquare = 12;

struct SearchFields {
    std::array<char, 64> player{}, opponent{}, event{};
    int side = 0;  // the player: 0 either colour, 1 White, 2 Black
    std::array<char, 5> year_from{}, year_to{};
    std::array<char, 4> eco_from{}, eco_to{};
    std::array<char, 5> elo_min{};
    char result   = 0;
    bool position = false;  // the games through the Board page's position, in the list's filter
    // Material: for White then Black, pawns, knights, bishops, rooks, queens: "" any, "2", or "0-2".
    std::array<std::array<char, 8>, 10> material{};
    int material_plies = 4;  // that long at least: an exchange under way is not a material
    // A pattern: on each square (a1 = 0), -1 anything, a man (side * 6 + kind: pawn, knight, bishop, rook,
    // queen, king) or kEmptySquare; and a side's pawns only those it shows.
    std::array<int8_t, 64> pattern = [] {
        std::array<int8_t, 64> squares{};
        squares.fill(-1);
        return squares;
    }();
    std::array<bool, 2> only_pawns{};
    bool damaged = false;      // only the games a move of which could not be read
    int variant  = -1;         // only the games of these rules (#215): a study::Variant; -1 any
    std::string position_fen;  // the position a kept search brought; empty: the Board page's
    // The Pattern tab beyond the men on squares (#89, mockup M13, board 2): the language's conditions, names and
    // line (study/patterns.hpp), the men of `pattern` and `only_pawns` left out of it.
    study::Pattern language;
    // The Manoeuvre tab: a man's route, from anywhere or from the Board page's position.
    struct Route {
        int side = 0, kind = 1;        // a white knight
        std::vector<uint8_t> squares;  // where it starts, then each square it goes to
        bool others_between = true;
        bool same_man       = true;
        int within          = 15;     // moves of its side at most
        bool from_board     = false;  // from the Board page's position, else from anywhere
        std::string board_fen;        // that position
    } route;
    // The Structure tab: pawns, exactly or one or two pawns away.
    struct Structure {
        bool set   = false;  // in the filter
        bool taken = false;  // its pawns were taken (else the Board page's, once the tab shows)
        std::array<uint64_t, 2> pawns{};
        int distance    = 0;
        bool both_sides = true;
        int side        = 0;  // the side compared when not both
        bool reversed   = false;
        int plies       = 6;  // held that long at least
        std::string said;     // where it was taken: "after 10…Nf8"
    } structure;
    // The Headers tab beyond its first fields, and where the Position and Pattern tabs look (#167, mockup M21, board
    // 1): the comments' words and what the game holds, the annotator, the round, its length, the average rating, an
    // upset, the final material; the moves between which, and the variations.
    struct More {
        std::array<char, 96> words{};
        bool any        = false;  // one of the words is enough
        bool whole      = true;
        bool comments   = false;
        bool variations = false;
        bool symbol     = false;
        int nag         = 3;  // the symbol asked: $3 !! at first
        std::array<char, 48> annotator{}, round{};
        std::array<char, 5> moves_min{}, moves_max{}, elo_average{};
        bool upset = false;
        std::array<char, 5> upset_gap{'2', '0', '0'};
        // The final material: 0 any, 1 a rook endgame, 2 a queen endgame, 3 minor pieces, 4 pawns, 5 bishops of
        // opposite colours.
        int end                  = 0;
        bool position_variations = false, pattern_variations = false;
        std::array<char, 4> position_from{}, position_to{}, pattern_from{}, pattern_to{};  // move numbers
        // A theme (#162): one found by the program (its key, study::themeKey()) or one of the user's in the database
        // ("own:" and its id); empty for any. How the side that had it did: 0 either way, 1 won, 2 lost.
        std::string theme;
        int theme_outcome = 0;
    } more;
    // The Character tab (#168, board 2): the pawns, a side's weaknesses, the bishops, when.
    struct Character {
        bool set     = false;  // in the filter
        int wings    = 0;      // study::CharacterQuery::Wings
        int centre   = 0;
        int side     = 0;
        bool doubled = false, isolated = false, iqp = false, passed = false, queen_majority = false,
             king_majority = false;
        int bishops        = 0;
        int when           = 0;
        std::array<char, 4> moment{'2', '0'};  // the move number (at a ply), the moves in a row (a run)
    } character;
};
// The searches kept (M1, board 6): their criteria, for every database, in the profile's searches.json.
struct KeptSearch {
    std::string name;
    SearchFields fields;
};

// The Headers tab's criteria added to a list's filter (its quick filter and the deleted games are the list's own); a
// theme of the user's named by its id when the database has it (`own_ids`, sorted), else none matches.
void addHeaderCriteria(study::Filter& filter, const SearchFields& fields, const std::vector<uint32_t>& own_ids = {});
// The other tabs' searches, none when a tab asks nothing (the Character tab: when it is set).
[[nodiscard]] std::optional<study::MaterialQuery> materialQueryOf(const SearchFields& fields);
[[nodiscard]] std::optional<study::PatternQuery> patternQueryOf(const SearchFields& fields);
[[nodiscard]] std::optional<study::TextQuery> textQueryOf(const SearchFields& fields);
[[nodiscard]] std::optional<study::SearchQuery> endQueryOf(const SearchFields& fields);
[[nodiscard]] study::CharacterQuery characterQueryOf(const SearchFields& fields);
[[nodiscard]] std::optional<study::StructureQuery> structureQueryOf(const SearchFields& fields);
// "" any, "2" exactly, "0-2" (or "0 – 2") from low to high; nullopt when it cannot be read.
[[nodiscard]] std::optional<std::pair<int, int>> readRange(std::string text);
// The games a kept search finds in a snapshot, sorted (#162: a theme of the user's that follows it): its headers, then
// each search its tabs ask (a position only when it kept one, a route from anywhere or from the position it kept), all
// of them at once. Empty when cancelled; what a search throws is thrown.
[[nodiscard]] std::vector<study::GameId> keptSearchGames(const std::shared_ptr<const study::Snapshot>& snapshot,
                                                         const SearchFields& fields, const std::atomic<bool>& cancel);

// The pattern of the fields: their men on squares and their language together.
[[nodiscard]] study::Pattern fullPattern(const SearchFields& fields);
// A pattern put into the fields: its men on squares, the rest into their language.
void setPattern(SearchFields& fields, const study::Pattern& pattern);

// A kept search as searches.json holds it, and back: a field missing or out of range reads as the panel's default; a
// search kept by preview 1 has its pattern's men alone.
[[nodiscard]] nlohmann::json keptSearchJson(const KeptSearch& kept);
[[nodiscard]] KeptSearch keptSearchFrom(const nlohmann::json& json);
// The searches a searches.json keeps, each read with its types checked (#136): one with a value of another type than
// written (another version, a hand edit) is set aside and the others kept, said in the console with the file as it was
// kept beside it; a file cut short is kept aside and said. None when there is no file.
[[nodiscard]] std::vector<KeptSearch> readKeptSearches(const std::filesystem::path& file);

}  // namespace fcg
