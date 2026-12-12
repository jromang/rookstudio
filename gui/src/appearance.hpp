#pragma once

// How the boards look and sound: the colours of their squares for each theme, the pieces (a set built into the
// program or the user's folder of SVG files), the move sounds. Kept in settings.json (Storage::appearance()). Every
// board drawBoard() draws takes its colours from boardColours(), and the program's one piece atlas is made from
// piecesFor(): a board added anywhere follows both without more.

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <imgui.h>

#include <json.hpp>

#include "ui.hpp"

namespace fcg::appearance {

// A grain drawn by the program over the squares' colours (#192): no picture, so no licence to track.
enum class Texture { Flat, Wood, Walnut, Marble };

struct BoardColours {
    ImU32 light     = IM_COL32(222, 227, 230, 255);
    ImU32 dark      = IM_COL32(140, 162, 173, 255);
    ImU32 highlight = IM_COL32(155, 199, 0, 105);  // over the two squares of the last move, with its transparency
    Texture texture = Texture::Flat;

    bool operator==(const BoardColours&) const = default;
};

struct BoardPreset {
    const char* id;    // as settings.json keeps it
    const char* name;  // N_(): translated where shown
    BoardColours colours;
};
// The presets, the default (the program's colours before there were others) first.
[[nodiscard]] std::span<const BoardPreset> boardPresets();
[[nodiscard]] const BoardPreset* boardPreset(std::string_view id);

inline constexpr const char* CUSTOM = "custom";

// The board of one theme: a preset, or CUSTOM and its own colours.
struct Board {
    std::string preset = "slate";
    BoardColours custom;  // used when preset is CUSTOM; the colours the user started from otherwise

    bool operator==(const Board&) const = default;
};
// Its colours: the preset's (the default one for an unknown preset), or its own.
[[nodiscard]] BoardColours colours(const Board& board);

struct PieceSetInfo {
    const char* id;  // its folder in gui/assets/pieces
    const char* name;
    const char* author;
    const char* license;
};
// The sets built in, the default first, in the order of assets::pieceSets().
[[nodiscard]] std::span<const PieceSetInfo> pieceSets();
[[nodiscard]] const PieceSetInfo* pieceSet(std::string_view id);

inline constexpr const char* FOLDER = "folder";  // the pieces of the user's folder

// The files a folder of pieces holds, in the atlas' order: white K Q R B N P, then black K Q R B N P, each
// "<name>.svg".
inline constexpr std::array<const char*, 12> PIECE_FILES = {"wK", "wQ", "wR", "wB", "wN", "wP",
                                                            "bK", "bQ", "bR", "bB", "bN", "bP"};

// The board of the Board page drawn in 3D (board_3d.hpp), how it is lit, its finish, how long its image refines.
struct Board3d {
    bool on              = false;
    std::string lighting = "studio";  // a board3d::studios() id
    float exposure       = 0.0f;      // stops over or under the lighting's own, -2 to 2
    float varnish        = 1.0f;      // 0: waxed, matt; 1: a full coat
    float gloss          = 0.58f;     // 0: satin; 1: a mirror
    int samples          = 512;       // the image's samples before it rests, 32 to 4096

    bool operator==(const Board3d&) const = default;
};

// Where a board's letters and figures go (#192): none, in the squares of the edges (as before), or around the board.
enum class Coordinates { None, Inside, Outside };

// The fonts the Chess space's notation can be written in (#192): the interface's, one with serifs, one of fixed width.
enum class NotationFont { Interface, Serif, Mono };
// The small diagrams drawn in the Chess space's notation (#183): after the moves marked $220, those and after the
// review's key moments (its mistakes and blunders), or none.
enum class NotationDiagrams { Marked, KeyMoments, None };

// The sounds of a game (#193), and the places they are heard: a table of booleans, kind by place.
enum class SoundKind { Move, Capture, Check, LowClock, End };
enum class SoundPlace { Live, Study, Engine, Lichess, Training };
inline constexpr int SOUND_KINDS  = 5;
inline constexpr int SOUND_PLACES = 5;
struct SoundTable {
    // Each place's kinds, a bit each (1 << SoundKind). By default every kind everywhere but on the study Board, and
    // the clock nowhere it does not run (Live's games have their own clocks, which the program does not watch).
    std::array<unsigned, SOUND_PLACES> on = {0b10111u, 0u, 0b11111u, 0b11111u, 0b10111u};

    [[nodiscard]] bool has(SoundKind kind, SoundPlace place) const {
        return (on[static_cast<std::size_t>(place)] >> static_cast<unsigned>(kind)) & 1u;
    }
    void set(SoundKind kind, SoundPlace place, bool value) {
        auto& bits = on[static_cast<std::size_t>(place)];
        bits       = value ? bits | (1u << static_cast<unsigned>(kind)) : bits & ~(1u << static_cast<unsigned>(kind));
    }
    bool operator==(const SoundTable&) const = default;
};

// The moves said aloud (#250, voice.hpp, mockup M29): the places the voice speaks at, a row of the sounds' table, and
// the voice's card beside it. An older settings file without them reads as these: the voice off everywhere.
struct Voice {
    unsigned places = 0;      // a bit each (1 << SoundPlace); none at first, as the sounds
    bool woman      = false;  // a woman's voice; a man's by default
    bool both       = false;  // both sides' moves; the opponent's only by default
    bool end        = true;   // the game's end: its result and its reason
    bool clock      = true;   // "One minute left", then "Ten seconds", in place of the low clock's two ticks

    [[nodiscard]] bool at(SoundPlace place) const { return (places >> static_cast<unsigned>(place)) & 1u; }
    void set(SoundPlace place, bool on) {
        const unsigned bit = 1u << static_cast<unsigned>(place);
        places             = on ? places | bit : places & ~bit;
    }
    [[nodiscard]] const char* voice() const { return woman ? "f" : "m"; }  // as the packs are named
    bool operator==(const Voice&) const = default;
};

struct Settings {
    Board light_board;                // with the light theme
    Board dark_board;                 // with the dark theme
    std::string pieces = "cburnett";  // a built-in set's id, or FOLDER
    std::string piece_folder;         // with FOLDER: 12 SVG files named wK.svg ... bP.svg
    bool sounds = false;              // the sounds of the games, where `sound_table` has them
    int volume  = 70;                 // percent
    SoundTable sound_table;           // which sound where (#193)
    Voice voice;                      // the moves said aloud (#250)
    bool eval_swing_sound = false;    // the study Board's analysis swinging by a pawn or more, or finding a mate
    std::string microphone;           // a lesson's voice (#186): a recording device by name, empty for the default
    bool figurines = true;               // the pieces of the set in the notation, instead of letters
    // The letters of the notation without figurines (#192): those of the interface's language (empty), or of another
    // language, by its id ("en", "de"...): a book read in another language.
    std::string letters;
    // The Chess space's boards and notation (#192); the Engines space's boards keep their coordinates in the squares,
    // without animation, and their input.
    Coordinates coordinates    = Coordinates::Inside;
    bool eval_bar              = true;   // the evaluation bar beside the Chess space's Board (#246)
    int animation_ms           = 160;    // a move slides this long: 0, 80, 160 or 300
    bool one_click             = false;  // a piece with one move, or a square one piece reaches, played on one click
    bool auto_queen            = false;  // a pawn reaching the end becomes a queen; Alt held offers the others
    NotationFont notation_font = NotationFont::Interface;
    int notation_size          = 100;                // percent of the interface's size: 90, 100, 115 or 130
    NotationDiagrams notation_diagrams = NotationDiagrams::Marked;
    bool engine_logos = false;              // each engine's logo beside its name in Live and on the big screen
    Board3d board3d;

    [[nodiscard]] const Board& board(ui::Theme theme) const {
        return theme == ui::Theme::Dark ? dark_board : light_board;
    }
    [[nodiscard]] Board& board(ui::Theme theme) { return theme == ui::Theme::Dark ? dark_board : light_board; }

    bool operator==(const Settings&) const = default;
};

// settings.json's "appearance". A value missing or of another type keeps its default; piece_folder is as written
// (Storage makes it absolute again in the portable mode).
void to_json(nlohmann::json& j, const Settings& s);
void from_json(const nlohmann::json& j, Settings& s);

// "#rrggbbaa", and back; "#rrggbb" reads as opaque. nullopt when it is not one.
[[nodiscard]] std::string hexColour(ImU32 colour);
[[nodiscard]] std::optional<ImU32> parseHexColour(std::string_view text);

// The settings in force, which the boards and the Settings page read.
[[nodiscard]] const Settings& current();
void set(const Settings& settings);

// The colours the boards are drawn in: those of the current theme (ui::currentTheme()), or of `theme`.
[[nodiscard]] BoardColours boardColours();
[[nodiscard]] BoardColours boardColours(ui::Theme theme);

// The twelve pieces' SVG text, in the order of PIECE_FILES.
using PieceSvgs = std::array<std::string, 12>;

// The pieces of a built-in set; the default set for an id that is none.
[[nodiscard]] PieceSvgs builtInPieces(std::string_view id);

// Whether SVG text is a picture nanosvg can draw: it parses, has a size and something to draw.
[[nodiscard]] bool drawableSvg(std::string svg);

// The largest piece file read from a folder: a piece is a few kilobytes.
inline constexpr std::uintmax_t MAX_PIECE_FILE = 1024 * 1024;

// The pieces of a folder: its 12 files read and checked. When one is missing, too large or not a picture, `error`
// says which and why, and the default set is returned.
[[nodiscard]] PieceSvgs folderPieces(const std::filesystem::path& folder, std::string& error);

// The pieces `settings` asks for, as folderPieces() for a folder; `error` empty when they are those asked for.
[[nodiscard]] PieceSvgs piecesFor(const Settings& settings, std::string& error);

}  // namespace fcg::appearance
