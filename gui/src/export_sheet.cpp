#include "export_sheet.hpp"

#include <algorithm>
#include <fstream>
#include <system_error>

#include <SDL3/SDL_misc.h>
#include <SDL3/SDL_process.h>
#include <SDL3/SDL_stdinc.h>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"
#include "ui.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

// Every setting with its name in the file.
template <typename Settings, typename Field>
void eachSetting(Settings& s, Field&& f) {
    f("format", s.format);
    f("html_comments", s.html_comments);
    f("html_variations", s.html_variations);
    f("html_marks", s.html_marks);
    f("html_assistant", s.html_assistant);
    f("html_evals", s.html_evals);
    f("html_clocks", s.html_clocks);
    f("svg", s.svg);
    f("dense", s.dense);
    f("coordinates", s.coordinates);
    f("diagram_marks", s.diagram_marks);
    f("last_move", s.last_move);
    f("side_dot", s.side_dot);
    f("black_below", s.black_below);
    f("grey", s.grey);
    f("gif_size", s.gif_size);
    f("gif_delay", s.gif_delay);
    f("gif_last", s.gif_last);
    f("gif_banner", s.gif_banner);
    f("gif_last_move", s.gif_last_move);
    f("gif_arrows", s.gif_arrows);
    f("paper", s.paper);
    f("columns", s.columns);
    f("diagrams", s.diagrams);
    f("pdf_assistant", s.pdf_assistant);
    f("pdf_evals", s.pdf_evals);
    f("pdf_headers", s.pdf_headers);
    f("sheet_per_page", s.sheet_per_page);
    f("sheet_solutions", s.sheet_solutions);
    f("sheet_order", s.sheet_order);
    f("sheet_name_line", s.sheet_name_line);
    f("sheet_lines", s.sheet_lines);
    f("sheet_levels", s.sheet_levels);
    f("sheet_prompts", s.sheet_prompts);
    f("sheet_solver_below", s.sheet_solver_below);
    f("sheet_coordinates", s.sheet_coordinates);
    f("sheet_grey", s.sheet_grey);
    f("series_moves", s.series_moves);
    f("series_captions", s.series_captions);
    f("pages", s.pages);
    f("page_styles", s.page_styles);
    f("page_header", s.page_header);
    f("page_numbers", s.page_numbers);
    f("page_header_text", s.page_header_text);
    f("page_header_right", s.page_header_right);
    f("pdf_all_languages", s.pdf_all_languages);
    f("write_names", s.write_names);
    f("pgn_drop", s.pgn_drop);
    f("pgn_intro", s.pgn_intro);
    f("folder", s.folder);
    f("text_letters", s.text_letters);
    f("text_diagrams", s.text_diagrams);
    f("text_comments", s.text_comments);
    f("text_variations", s.text_variations);
    f("text_evals", s.text_evals);
    f("game_qr", s.game_qr);
    f("theory_table", s.theory_table);
    f("theory_one", s.theory_one);
    f("theory_notes", s.theory_notes);
    f("score_kind", s.score_kind);
    f("score_count", s.score_count);
    f("score_moves", s.score_moves);
    f("score_two_up", s.score_two_up);
    f("score_times", s.score_times);
    f("video", s.video);
    f("video_frame", s.video_frame);
    f("video_height", s.video_height);
    f("video_fps", s.video_fps);
    f("video_sound", s.video_sound);
    f("video_move", s.video_move);
    f("video_last", s.video_last);
    f("video_reading", s.video_reading);
    f("video_real_time", s.video_real_time);
    f("video_comments", s.video_comments);
    f("video_marks", s.video_marks);
    f("video_last_move", s.video_last_move);
    f("video_eval_bar", s.video_eval_bar);
    f("video_titles", s.video_titles);
    f("video_3d", s.video_3d);
    f("video_camera", s.video_camera);
}

}  // namespace

void to_json(nlohmann::json& j, const ExportSettings& settings) {
    j = nlohmann::json::object();
    eachSetting(settings, [&](const char* name, const auto& value) { j[name] = value; });
}

// What the file lacks keeps its default.
void from_json(const nlohmann::json& j, ExportSettings& settings) {
    settings = {};
    eachSetting(settings, [&](const char* name, auto& value) {
        if (const auto it = j.find(name); it != j.end()) it->get_to(value);
    });
}

const std::vector<PageStyle>& readyPageStyles() {
    static const std::vector<PageStyle> ready{
        {"normal", 2, 1, false, false, PAGE_TEXT_SIZE},
        {"compact", 2, 0, false, false, 8.0f},
        {"large", 1, 1, false, false, 14.0f},
    };
    return ready;
}

const PageStyle* keptPageStyle(const ExportSettings& settings, const std::string& name) {
    for (const auto* list : {&readyPageStyles(), &settings.page_styles})
        for (const auto& s : *list)
            if (s.name == name) return &s;
    return nullptr;
}

PageStyle pageStyle(const ExportSettings& settings, const std::string& kind) {
    PageStyle style;
    if (const auto it = settings.pages.find(kind); it != settings.pages.end())
        style = it->second;
    else
        style.columns = settings.columns;
    // A file written by hand, or by another version.
    style.columns = std::clamp(style.columns, 1, 2);
    style.margins = std::clamp(style.margins, 0, 2);
    style.size    = std::clamp(style.size, 7.0f, 18.0f);
    return style;
}

bool keepPageStyle(ExportSettings& settings, PageStyle style, const std::string& name) {
    if (name.empty()) return false;
    for (const auto& s : readyPageStyles())
        if (s.name == name) return false;
    style.name = name;
    for (auto& s : settings.page_styles)
        if (s.name == name) {
            s = style;
            return true;
        }
    settings.page_styles.push_back(std::move(style));
    return true;
}

ExportSettings loadExportSettings(const fs::path& profile) {
    std::ifstream in(profile / "export.json");
    if (!in) return {};
    try {
        return nlohmann::json::parse(in).get<ExportSettings>();
    } catch (const std::exception&) {
        return {};
    }
}

void saveExportSettings(const fs::path& profile, const ExportSettings& settings) {
    std::error_code ec;
    fs::create_directories(profile, ec);
    const auto file = profile / "export.json";
    const auto tmp  = profile / "export.json.tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return;
        out << nlohmann::json(settings).dump(2) << "\n";
        if (!out) return;
    }
    fs::rename(tmp, file, ec);
}

bool folderWritable(const fs::path& folder) {
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return false;
    const auto probe = folder / ".rookstudio-write-test";
    {
        std::ofstream out(probe, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << "x";
        if (!out) return false;
    }
    fs::remove(probe, ec);
    return true;
}

bool systemHasPdfReader() {
#if defined(_WIN32) || defined(__APPLE__)
    return true;
#else
    const char* args[]   = {"xdg-mime", "query", "default", "application/pdf", nullptr};
    SDL_Process* process = SDL_CreateProcess(args, true);
    if (!process) return true;  // no xdg-mime: opening the file tells
    std::size_t size = 0;
    int code         = 0;
    void* out        = SDL_ReadProcess(process, &size, &code);
    std::string text = out ? std::string(static_cast<const char*>(out), size) : std::string();
    SDL_free(out);
    SDL_DestroyProcess(process);
    if (code != 0) return true;
    return text.find_first_not_of(" \t\r\n") != std::string::npos;
#endif
}

bool openInSystem(const fs::path& file) {
    const auto u8 = file.u8string();
    const std::string text(u8.begin(), u8.end());
#ifdef _WIN32
    return SDL_OpenURL(text.c_str());
#else
    return SDL_OpenURL(ui::fileUrl(file).c_str());
#endif
}

std::string fileWeight(uint64_t bytes) {
    if (bytes < 1000 * 1000) return trf("{} KB", std::max<uint64_t>(1, (bytes + 500) / 1000));
    return trf("{:.1f} MB", static_cast<double>(bytes) / 1e6);
}

}  // namespace fcg
