#pragma once

// What the Export sheet keeps (#93, mockup M13, board 6): the format chosen last time and each format's settings, in
// export.json in the profile; and what the sheet needs around its files: a file's name, whether a folder takes files,
// the system's reader of PDF files.

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include <json.hpp>

namespace fcg {

// The sheet's formats, by the numbers export.json keeps (their chips have an order of their own).
enum class ExportFormat : int { Html = 0, Diagram = 1, Gif = 2, Pdf = 3, Pgn = 4, Sheet = 5, Text = 6 };

// How the pages of a PDF are laid out (#221, mockup M34, board 3): one of the three ready ones by its name, one kept by
// the user under a name, or one of these with something changed. Each kind of document remembers its own.
struct PageStyle {
    std::string name                        = "normal";  // "normal", "compact", "large", else the user's
    int columns                             = 2;         // a game's
    int margins                             = 1;         // 0 narrow, 1 normal, 2 wide
    bool serif                              = false;
    bool binding                            = false;
    float size                              = 9.5f;  // the text, in points
    bool operator==(const PageStyle&) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PageStyle, name, columns, margins, serif, binding, size)
inline constexpr float PAGE_TEXT_SIZE = 9.5f;  // the documents' own: a style's size against it is their scale
[[nodiscard]] const std::vector<PageStyle>& readyPageStyles();

struct ExportSettings {
    int format = 0;  // ExportFormat
    // The HTML page.
    bool html_comments = true, html_variations = true, html_marks = true, html_assistant = false, html_evals = false,
         html_clocks = false;
    // The diagram.
    bool svg = false, dense = false;  // dense: twice the size, for a dense screen
    bool coordinates = true, diagram_marks = true, last_move = false, side_dot = true, black_below = false;
    bool grey = false;  // black and white, for printing
    // The GIF.
    int gif_size = 360, gif_delay = 1000, gif_last = 3000;
    bool gif_banner = true, gif_last_move = true, gif_arrows = false;
    // The PDF.
    int paper          = -1;  // -1: by the system's language, 0 A4, 1 Letter, 2 A5
    int columns        = 2;
    int diagrams       = 0;  // publish::DiagramsAt
    bool pdf_assistant = false, pdf_evals = false, pdf_headers = true;
    std::map<std::string, PageStyle> pages;  // by kind of document ("game", "sheet", "repertoire"…)
    std::vector<PageStyle> page_styles;      // the user's, by name
    // What every page says, whatever the document: a text of the user's at its top, with the date or the document's
    // title at the right (0 nothing, 1 the date, 2 the title); its number at its foot.
    bool page_header = false, page_numbers = true;
    std::string page_header_text;
    int page_header_right  = 1;
    bool pdf_all_languages = false;  // a comment in several languages: all of them, else the interface's (#190)
    // PGN, from the Databases page.
    bool write_names = false;
    unsigned pgn_drop = 0;  // what a PGN leaves out (a bit each, by CleanPart: #184)
    bool pgn_intro    = true;  // the database's introduction first, as a game without moves (#163)
    // A worksheet of exercises (#214), and the diagrams of a series.
    int sheet_per_page = 6, sheet_solutions = 0, sheet_order = 0;  // publish::SolutionsAt, publish::SheetOrder
    bool sheet_name_line = true, sheet_lines = true, sheet_levels = false, sheet_prompts = false,
         sheet_solver_below = true, sheet_coordinates = false, sheet_grey = true;
    int series_moves     = 3;  // a game's positions every so many moves
    bool series_captions = true;
    // A game in words (#221): its pieces' letters (publish::GamePrintOptions::Letters), its diagrams (DiagramsAt).
    int text_letters = 2, text_diagrams = 0;
    bool text_comments = true, text_variations = true, text_evals = false;
    bool game_qr = false;  // under a game's title, in a PDF or a Word file: the code that opens it on lichess.org
    // A repertoire as tables (publish::TheoryOptions).
    bool theory_table = false, theory_one = false, theory_notes = true;
    // Score sheets: 0 blank, 1 with a round's names, 2 filled.
    int score_kind = 1, score_count = 20, score_moves = 60;
    bool score_two_up = true, score_times = false;
    // A game as a video (#222), the GIF's format otherwise: its frame (0 wide, 1 square, 2 tall), its height in pixels,
    // its pace in seconds, what it shows, what is heard (0 nothing, 1 the moves' sounds, 2 the moves said).
    bool video      = false;
    int video_frame = 0, video_height = 1080, video_fps = 30, video_sound = 0;
    float video_move = 1.5f, video_last = 4;
    bool video_reading = true, video_real_time = false, video_comments = true, video_marks = true,
         video_last_move = true, video_eval_bar = false, video_titles = false;
    bool video_3d = false, video_camera = false;
    std::string folder;  // where the last file went
};
// Written by hand in export_sheet.cpp: nlohmann's macros take 63 members at most.
void to_json(nlohmann::json& j, const ExportSettings& settings);
void from_json(const nlohmann::json& j, ExportSettings& settings);

// The style of a kind of document: the one it had, else the normal one with the columns chosen before there were
// styles.
[[nodiscard]] PageStyle pageStyle(const ExportSettings& settings, const std::string& kind);
// The style of that name as it is kept: ready, or the user's; none otherwise.
[[nodiscard]] const PageStyle* keptPageStyle(const ExportSettings& settings, const std::string& name);
// A style kept under a name, one of the user's of that name replaced; false for an empty name or a ready style's.
bool keepPageStyle(ExportSettings& settings, PageStyle style, const std::string& name);

// export.json of a profile: the defaults when it has none, or one that cannot be read.
[[nodiscard]] ExportSettings loadExportSettings(const std::filesystem::path& profile);
void saveExportSettings(const std::filesystem::path& profile, const ExportSettings& settings);

// Whether files can be written in a folder: one made there and removed.
[[nodiscard]] bool folderWritable(const std::filesystem::path& folder);

// Whether the system has a reader for PDF files: on Linux, the one xdg-mime names; elsewhere, true (Windows and macOS
// have one, and opening the file says when not).
[[nodiscard]] bool systemHasPdfReader();
// The step that opens a file in the system's program for it: true when the system took it. The tests replace it.
using FileOpener = std::function<bool(const std::filesystem::path&)>;
[[nodiscard]] bool openInSystem(const std::filesystem::path& file);

// "120 KB", "2.6 MB": a file's weight as the sheet says it.
[[nodiscard]] std::string fileWeight(uint64_t bytes);

}  // namespace fcg
