// The Databases page of the Chess space (mockup M1, board 1): the databases of the profile, the chosen one's facts
// and what can be done with it, an import with its progress, a file dropped on the page.

#include <algorithm>
#include <bit>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iterator>
#include <set>
#include <string>
#include <thread>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <fmt/include/fmt/ranges.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <study/background.hpp>
#include <study/db_texts.hpp>
#include <study/db_versions.hpp>
#include <study/game_marks.hpp>
#include <study/import.hpp>
#include <study/nags.hpp>
#include <study/pgn_reader.hpp>
#include <study/scid.hpp>
#include <study/striking.hpp>
#include <tour/files.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "board_view.hpp"
#include "console.hpp"
#include "courses_page.hpp"
#include "dossier.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "machines.hpp"
#include "theme_labels.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

// Where a database is, as M1 writes it: from the home folder when it is in it, "Documents › RookStudio › Mega.fcgdb".
std::string folderText(const std::filesystem::path& folder) {
#ifdef _WIN32
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
#endif
    std::filesystem::path shown = folder;
    if (home && *home) {
        std::error_code ec;
        const auto relative = std::filesystem::relative(folder, home, ec);
        if (!ec && !relative.empty() && *relative.begin() != "..") shown = relative;
    }
    std::string text;
    for (const auto& part : shown) {
        const auto u8 = part.u8string();
        const std::string piece(u8.begin(), u8.end());
        if (piece.empty() || piece == "/" || piece == "\\") continue;
        text += text.empty() ? piece : " › " + piece;
    }
    return text;
}

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The moves of a game's main line that mark a critical position (#161), "23…Rxe3, 31.Qh5"; empty when none.
std::string criticalPositions(const study::Snapshot& snap, study::GameId id) {
    if (study::variantGame(snap.numbers(id).flags)) return {};  // a variant's game, never read as chess (#215)
    const auto pgn = study::importedPgn(snap.game(id));
    if (pgn.find(study::CRITICAL_MARK) == std::string::npos) return {};
    const auto read = study::readPgnGame(pgn);
    if (!read.tree) return {};
    std::string out;
    chess::Board board;
    board.set960(read.chess960);
    if (!read.tree->main.start_fen.empty()) board.setFen(read.tree->main.start_fen);
    for (const auto& m : read.tree->main.moves) {
        const bool marked = std::find(m.notes.commands.begin(), m.notes.commands.end(),
                                      std::string(study::CRITICAL_MARK)) != m.notes.commands.end();
        if (marked) {
            const auto number =
                std::to_string(board.fullMoveNumber()) + (board.sideToMove() == chess::Color::WHITE ? "." : "…");
            out += (out.empty() ? "" : ", ") + number + m.san;
        }
        board.makeMove(m.move);
    }
    return out;
}

// The game list's columns shown on demand (#158): site, round, annotator, opening, time control, notes, average Elo,
// interest and striking (#170), the variant (#215), the themes (#162): each new one last, the columns kept before it
// keeping their places.
constexpr std::size_t OPTIONAL_COLUMNS = 11;

// A game's first three themes (#162): those found (`words`, the Themes tab's, when given; else those the snapshot keeps
// under these rules), then the user's.
std::string gameThemeNames(const study::Snapshot& snap, study::GameId id, const std::vector<uint64_t>* words) {
    uint64_t kept = 0;
    if (words && id < words->size())
        kept = (*words)[id];
    else if (snap.foundThemes()->rules == study::THEME_RULES)
        kept = snap.foundThemes()->of(id);
    const auto found = study::firstThemes(kept, 3);
    std::string text = themeNames(found);
    std::size_t n    = found.size();
    const auto& own  = *snap.ownThemes();
    if (n < 3 && !own.empty())
        for (const auto theme : own.themesOf(id)) {
            if (n++ >= 3) break;
            text += (text.empty() ? "" : " · ") + own.find(theme)->name;
        }
    return text;
}

const std::vector<std::pair<std::string, std::string>>& gameFiles() {
    static const std::vector<std::pair<std::string, std::string>> filters = {
        {"PGN, ChessBase, Scid, EPD", "pgn;zst;gz;zip;7z;cbh;2cbh;cbv;cbz;2cbv;2cbz;si4;si5;epd;fen"},
        {"PGN", "pgn;zst;gz;zip;7z"},
        {"ChessBase", "cbh;2cbh;cbv;cbz;2cbv;2cbz"},
        {"Scid", "si4;si5"},
        {"EPD, FEN", "epd;fen"}};  // each position a game (#156)
    return filters;
}

}  // namespace

DatabaseShelf& App::shelf() {
    if (!shelf_) shelf_ = std::make_unique<DatabaseShelf>(jobs_, storage_.root());
    return *shelf_;
}

void App::importIntoDatabase(int index, const std::filesystem::path& file, bool pasted, std::vector<uint64_t> forget) {
    auto& s = shelf();
    // A database's backup (#157): restored as a new database, nothing imported.
    if (study::isDatabaseBackup(file)) {
        startRestore(file);
        return;
    }
    // A ChessBase or a Scid database: what it brings, asked first (M10, board 1; #127).
    if (study::isScid(file) && !db_chessbase_go_) {
        ChessBaseAsk ask;
        ask.index = index;
        ask.file  = file;
        ask.scid    = true;
        ask.archive = study::isScidArchive(file);  // .zip, .7z: counted as it is read
        if (!ask.archive) {
            try {  // its index only: the moves are read by the copy
                const study::ScidDatabase scid(file);
                ask.format  = scid.format() == study::ScidFormat::Scid5 ? "si5" : "si4";
                ask.records = scid.records();
            } catch (const std::exception& e) {
                ask.error = e.what();
            }
        }
        db_chessbase_ = std::move(ask);
        page_         = Page::Databases;
        db_list_      = false;
        return;
    }
    if (study::isChessBase(file) && !db_chessbase_go_) {
        ChessBaseAsk ask;
        ask.index      = index;
        ask.file       = file;
        ask.archive    = study::isChessBaseArchive(file);   // .cbv, .cbz, .2cbv, .2cbz
        ask.enciphered = study::isEncipheredArchive(file);  // .cbz, .2cbz
        if (!ask.archive) {  // its headers only: the moves are read by the copy
            try {
                const study::ChessBaseDatabase cb(file);
                ask.format  = cb.format() == study::ChessBaseFormat::CBH ? "CBH" : "2CBH";
                ask.records = cb.records();
            } catch (const std::exception& e) {
                ask.error = e.what();
            }
        }
        db_chessbase_ = std::move(ask);
        page_         = Page::Databases;
        db_list_      = false;  // the card shows on the page of the databases, not over a game list
        return;
    }
    if (monthReading()) {  // it writes to a database too: one at a time
        db_message_ = {TR("A month of Lichess is being read into a database: import once it has finished.")};
        return;
    }
    bool created = false;
    if (index < 0 || index >= static_cast<int>(s.entries().size())) {
        try {
            index   = static_cast<int>(s.create(file.stem().stem().string()));  // games.pgn.zst: games
            created = true;
        } catch (const std::exception& e) {
            db_message_ = {e.what(), study::errorCode(e)};
            return;
        }
    }
    db_selected_ = index;
    // What the database had before: the games added, and how much more the rest would take if the disk fills up.
    ImportStart start;
    start.folder  = s.entries()[static_cast<std::size_t>(index)].folder;
    start.pasted  = pasted;
    start.created = created;
    if (const auto db = s.open(static_cast<std::size_t>(index))) start.games = db->snapshot()->games();
    start.bytes = s.facts(static_cast<std::size_t>(index)).bytes;
    // A PGN that begins with a game without moves and a long comment (#163): offered as the database's introduction
    // once imported, read now (a pasted file goes once read).
    start.intro = study::fileIntroduction(file);
    if (careBusy(s.entries()[static_cast<std::size_t>(index)].folder)) {
        db_message_ = {trf("“{}” is being compacted: import once it has finished.",
                           s.entries()[static_cast<std::size_t>(index)].name)};
        return;
    }
    if (!s.startImport(static_cast<std::size_t>(index), file, db_chessbase_password_, std::move(forget))) {
        const auto facts = s.facts(index);
        db_message_      = s.import() ? StoreFailure{TR("An import runs already: one at a time.")}
                           : facts.read_only
                               ? StoreFailure{trf("“{}” is read-only while another program writes to it: import into "
                                                  "it once it has finished.",
                                                  s.entries()[static_cast<std::size_t>(index)].name),
                                              study::StoreErrc::ReadOnly}
                               : facts.error;
    } else {
        db_message_ = {};
        db_outcome_.reset();
        db_import_start_ = std::move(start);
    }
}

void App::pasteGamesInto(int index) {
    char* clip             = SDL_GetClipboardText();
    const std::string text = clip ? clip : "";
    SDL_free(clip);
    if (offerLichessLink(text, true)) return;  // a Lichess link: its card (#47)
    if (study::splitGames(text).empty()) {
        db_message_ = {TR("No game in the clipboard.")};
        return;
    }
    std::error_code ec;
    const auto dir = storage_.root() / "pasted";
    std::filesystem::create_directories(dir, ec);
    const auto file = dir / fmt::format("pasted-{}.pgn", std::chrono::system_clock::now().time_since_epoch().count());
    try {
        tour::replaceFile(file, text);
    } catch (const std::exception& e) {
        db_message_ = {e.what(), study::errorCode(e)};
        return;
    }
    importIntoDatabase(index, file, true);
}

void App::pollDatabases() {
    pollCare();         // the maintenance's tasks (M13, board 1), FIDE's list
    pollListCopy();     // games copied or moved from a list (#156)
    pollListEdit();     // games marked, their headers changed, fixed (#159, #160, #161)
    pollNames();        // a database's names listed (#159, #165)
    pollTournaments();  // the lists of tournaments, the crosstable shown (#92)
    pollThemes();       // the themes of the games found, the user's themes' kept searches (#162)
    if (!shelf_) return;
    shelf_->pollTreeJob();
    shelf_->keepReadOnlyCurrent();
    const auto* job = shelf_->import();
    if (!job) return;
    const auto file  = job->file.filename().string();
    const auto path  = job->file;
    const auto index = job->index;
    const auto read = job->progress.bytes.load(), total = job->progress.total_bytes.load();
    if (const auto report = shelf_->finishedImport()) {
        // The games already there from another source, the same game with other headers (M13, board 1).
        auto found = shelf_->takeImportDuplicates();
        if (twicImportEnded(path, *report, found.groups)) return;  // an issue of TWIC: its own report, once all in
        const auto start = db_import_start_.value_or(ImportStart{});
        // A file refused at once (not text, an archive that cannot be read) into a database made for it: no empty
        // database stays, and the page says why.
        if (start.created && report->added == 0 && !report->read.error.empty() && index < shelf_->entries().size() &&
            shelf_->entries()[index].folder == start.folder) {
            const auto db = shelf_->open(index);
            if (!db || db->snapshot()->games() == 0) {
                shelf_->discard(index);
                if (db_selected_ >= static_cast<int>(shelf_->entries().size())) db_selected_ = -1;
                db_import_start_.reset();
                db_outcome_.reset();
                if (start.pasted) {
                    std::error_code ec;
                    std::filesystem::remove(path, ec);
                }
                db_message_ = {trf("Nothing imported: {}.", report->read.error)};
                Console::instance().add(db_message_.said, true);
                return;  // said on the page, the database gone
            }
        }
        // The outcome, said on the database: the disk full and what the rest would take, the damaged games and why.
        ImportOutcome o;
        o.file         = path;
        o.report       = *report;
        o.pasted       = start.pasted;
        o.duplicates   = std::move(found.groups);
        o.games_before = start.games;
        o.intro        = start.intro;
        if (index < shelf_->entries().size()) {
            o.folder = shelf_->entries()[index].folder;
            if (!report->error.empty()) {
                std::error_code ec;
                const auto space = std::filesystem::space(o.folder, ec);
                o.disk_full =
                    report->error_code == study::StoreErrc::DiskFull || (!ec && space.available < (uint64_t{64} << 20));
                const auto now   = shelf_->facts(index).bytes;
                if (read > 0 && total > read && now > start.bytes)
                    o.needed =
                        static_cast<uint64_t>(static_cast<double>(total - read) *
                                              static_cast<double>(now - start.bytes) / static_cast<double>(read));
            }
            // The game without moves that held the introduction, when the import added it.
            if (o.intro)
                if (const auto db = shelf_->open(index)) {
                    const auto snap = db->snapshot();
                    if (start.games < snap->games() && snap->numbers(start.games).plies == 0)
                        o.intro_game = start.games;
                }
            if (report->damaged > 0)
                if (const auto db = shelf_->open(index)) {
                    const auto snap = db->snapshot();
                    for (auto id = start.games; id < snap->games() && o.damaged.size() < 3; ++id) {
                        if (!(snap->numbers(id).flags & study::GAME_DAMAGED)) continue;
                        const auto game   = snap->game(id);
                        const auto damage = study::damageOf(game);
                        const auto kept   = (game.plies + 1) / 2;
                        std::string why;
                        if (damage.bad_start)
                            why = TR("its start position (FEN) is not a position; kept without its moves");
                        else if (damage.move.empty())
                            why = trf("its text stops there; kept up to move {}", kept);
                        else if (damage.cut)
                            why = trf("its text is cut in “{}{}{}”; kept up to move {}", game.plies / 2 + 1,
                                      game.plies % 2 ? "…" : ".", damage.move, kept);
                        else if (kept == 0)
                            why = trf("“{}.{}” is not a legal move; kept without its moves", 1, damage.move);
                        else
                            why = trf("“{}{}{}” is not a legal move; kept up to move {}", game.plies / 2 + 1,
                                      game.plies % 2 ? "…" : ".", damage.move, kept);
                        uint64_t line  = 0;
                        const auto key = snap->key(id);
                        for (const auto& [k, l] : report->damaged_lines)
                            if (k == key) {
                                line = l;
                                break;
                            }
                        o.damaged.push_back({id, std::move(why), line, damage.move});
                    }
                }
        }
        if (o.pasted) {
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }
        db_outcome_ = std::move(o);
        db_import_start_.reset();
        if (!report->error.empty()) {
            db_message_ = {trf("Import stopped: {}. The games committed before stay; importing the file again adds "
                               "the missing ones only.",
                               storeErrorText(report->error_code, report->error)),
                           report->error_code};
        } else if (!report->read.error.empty()) {
            db_message_ = {trf("Import of {} stopped: {}.", file, report->read.error)};
            if (report->added > 0)
                db_message_.said += " " + trn("The {} game read before it stays in the database.",
                                              "The {} games read before it stay in the database.", report->added,
                                              ui::exactCount(report->added));
        } else if (report->read.cancelled) {
            db_message_ = {
                trf("Import of {} stopped at your request: {} games kept. Importing the file again adds "
                    "the missing ones only.",
                    file, ui::exactCount(report->added))};
        } else {
            db_message_ = {trn("Import of {} done: {} game added", "Import of {} done: {} games added", report->added,
                               file, ui::exactCount(report->added))};
            // The damaged games right after the added ones, which they are among.
            if (report->damaged > 0)
                db_message_.said += trn(", {} of them damaged (kept up to the move that cannot be read)",
                                        ", {} of them damaged (each kept up to the move that cannot be read)",
                                        report->damaged, ui::exactCount(report->damaged));
            if (report->duplicates > 0)
                db_message_.said += trf(", {} already there left out", ui::exactCount(report->duplicates));
            db_message_.said += ".";
        }
        Console::instance().add(db_message_.said, !report->error.empty() || !report->read.error.empty());
        db_message_ = {};  // said by the banner on the database
    }
}

void App::openFileLines(const std::filesystem::path& file, uint64_t line, std::string move) {
    closeFileLines();
    FileLines v;
    v.file    = file;
    v.line    = line;
    v.move    = std::move(move);
    v.cancel  = std::make_shared<std::atomic<bool>>(false);
    v.reading = std::async(std::launch::async,
                           [file, line, cancel = v.cancel] { return study::readLines(file, line, 80, *cancel); });
    db_lines_ = std::move(v);
}

void App::closeFileLines() {
    if (!db_lines_) return;
    if (db_lines_->cancel) *db_lines_->cancel = true;
    db_lines_.reset();  // the reading stops within a megabyte
}

namespace {

// The line, among a game's, that holds `move` as a word of its moves (after its tags); for a start position that is
// not one, its FEN tag. -1 when none.
int markedLine(const std::vector<std::string>& lines, std::string_view move) {
    const auto word = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; };
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string_view line = lines[i];
        if (move.empty()) {
            if (line.starts_with("[FEN ")) return static_cast<int>(i);
            continue;
        }
        if (line.starts_with('[')) continue;
        for (auto at = line.find(move); at != std::string_view::npos; at = line.find(move, at + 1)) {
            const bool before = at == 0 || !word(line[at - 1]);
            const bool after  = at + move.size() == line.size() || !word(line[at + move.size()]);
            if (before && after) return static_cast<int>(i);
        }
    }
    return -1;
}

}  // namespace

void App::drawFileLines() {
    auto& v = *db_lines_;
    if (!v.ready && isReady(v.reading)) {
        try {
            v.lines = v.reading.get();
        } catch (const std::exception& e) {
            v.error = e.what();
        }
        // The game alone: its lines end where the next game's tags start, the blank lines between them left out.
        bool moves = false;
        for (std::size_t i = 0; i < v.lines.size(); ++i) {
            const std::string_view line = v.lines[i];
            if (moves && line.starts_with('[')) {
                v.lines.resize(i);
                break;
            }
            moves = moves || (!line.empty() && !line.starts_with('['));
        }
        while (!v.lines.empty() && v.lines.back().find_first_not_of(" \t") == std::string::npos) v.lines.pop_back();
        v.ready = true;
    }
    ui::beginCard("db_file_lines");
    ImGui::TextUnformatted(trf("“{}”, from line {}", v.file.filename().string(), ui::exactCount(v.line)).c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Open the file"))) ui::openPath(v.file);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(
            "%s",
            trf("With the program the system gives it; the game starts at line {}.", ui::exactCount(v.line)).c_str());
    ImGui::SameLine();
    bool close = ImGui::SmallButton((std::string(TR("Close")) + "##file_lines").c_str());
    if (!v.ready) {
        ImGui::TextDisabled("%s", TR("Reading the file…"));
    } else if (!v.error.empty()) {  // a notice without a button: the file is mended out of RookStudio (#141)
        drawNotice(Notice{Notice::Level::Error, trf("The file cannot be read: {}.", v.error), {}, {}}, "file_lines");
    } else if (v.lines.empty()) {
        ImGui::TextDisabled("%s", TR("The file no longer has this line: it has changed since the import."));
    } else {
        const int marked   = markedLine(v.lines, v.move);
        const float line_h = ImGui::GetTextLineHeightWithSpacing();
        const auto shown   = std::min<std::size_t>(v.lines.size(), 16);
        const auto last    = ui::exactCount(v.line + v.lines.size() - 1);
        const float gutter = ImGui::CalcTextSize(last.c_str()).x + px(12);
        ImGui::BeginChild("##file_lines_text", ImVec2(0, line_h * static_cast<float>(shown) + px(8)),
                          ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushFont(ui::monoFont());
        for (std::size_t i = 0; i < v.lines.size(); ++i) {
            const ImVec2 at = ImGui::GetCursorScreenPos();
            if (static_cast<int>(i) == marked)
                ImGui::GetWindowDrawList()->AddRectFilled(
                    at, ImVec2(at.x + ImGui::GetContentRegionAvail().x + ImGui::GetScrollMaxX(), at.y + line_h),
                    (ui::WARN & 0x00FFFFFF) | 0x40000000);
            ImGui::TextDisabled("%s", ui::exactCount(v.line + i).c_str());
            ImGui::SameLine(gutter);
            ImGui::TextUnformatted(v.lines[i].c_str());
        }
        ImGui::PopFont();
        ImGui::EndChild();
        if (marked >= 0)
            ImGui::TextDisabled("%s", (v.move.empty() ? std::string(TR("Marked: the start position that is not one."))
                                                      : trf("Marked: the line of “{}”.", v.move))
                                          .c_str());
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));
    if (close) closeFileLines();
}

void App::drawEmptyDatabase(std::size_t index) {
    ui::beginCard("db_empty");
    ImGui::TextUnformatted(trf("“{}” has no game yet", shelf().entries()[index].name).c_str());
    ImGui::TextDisabled("%s", TR("Drop a PGN, .zst, .gz, .zip or .7z file, or a ChessBase database or archive, here, "
                                 "or:"));
    if (ui::iconButton("db_empty_import", ui::Icon::Folder, TR("Import a file…"))) {
        db_selected_ = static_cast<int>(index);
        openGamesImport(gameFiles());
    }
    ImGui::SameLine();
    if (ui::iconButton("db_empty_paste", ui::Icon::Paste, TR("Paste games"))) pasteGamesInto(static_cast<int>(index));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The games of the clipboard (a PGN text) imported into it."));
    ui::endCard();
}

void App::drawImportOutcome(std::size_t index) {
    const auto& o    = *db_outcome_;
    const auto name  = shelf().entries()[index].name;
    const auto file  = o.pasted ? std::string(TR("the games pasted")) : o.file.filename().string();
    const auto added = ui::exactCount(o.report.added);
    ui::beginCard("db_outcome");
    ImGui::PushTextWrapPos();
    bool resume = false;
    if (!o.report.error.empty()) {
        if (o.disk_full) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", TR("Import stopped: the disk is full."));
            ImGui::TextUnformatted(trf("The first {} games are in “{}”, the database is intact.", added, name).c_str());
            const auto rest =
                (o.needed > 0 ? trf("About {} more is needed for the rest. ", formatBytes(o.needed)) : std::string()) +
                TR("Once room is made, resuming the import adds only the missing games.");
            ImGui::TextDisabled("%s", rest.c_str());
        } else {
            ImGui::TextColored(
                ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s",
                trf("Import of {} stopped: {}.", file, storeErrorText(o.report.error_code, o.report.error)).c_str());
            ImGui::TextDisabled("%s", trf("The {} games committed before stay; resuming the import adds only the "
                                          "missing ones.",
                                          added)
                                          .c_str());
        }
        resume = !o.pasted && ImGui::Button(TR("Resume the import"));
        ImGui::SameLine();
        if (ImGui::Button(TR("Open the database's folder"))) ui::openPath(o.folder);
    } else if (!o.report.read.error.empty()) {
        // The file could not be read on: what was read before it stays. A PGN that does not read is mended out of
        // RookStudio: a notice without a button (#141).
        drawNotice(Notice{Notice::Level::Error, trf("Import of {} stopped: {}.", file, o.report.read.error), {}, {}},
                   "import_read");
        if (o.report.added > 0)
            ImGui::TextDisabled("%s", trn("The {} game read before it stays in the database.",
                                          "The {} games read before it stay in the database.", o.report.added, added)
                                          .c_str());
    } else if (o.report.read.cancelled) {
        ImGui::TextUnformatted(trf("Import of {} stopped at your request: {} games kept.", file, added).c_str());
        ImGui::TextDisabled("%s", TR("Resuming it adds only the missing games."));
        resume = !o.pasted && ImGui::Button(TR("Resume the import"));
    } else {
        // Each count with its own plural: the damaged games are among those added.
        const auto damaged = o.report.damaged;
        ImGui::TextUnformatted(
            trn("Import of {} done: {} game added.", "Import of {} done: {} games added.", o.report.added, file, added)
                .c_str());
        if (o.report.duplicates > 0)
            ImGui::TextDisabled("%s", trn("{} game already there left out.", "{} games already there left out.",
                                          o.report.duplicates, ui::exactCount(o.report.duplicates))
                                          .c_str());
        // The same games from another source, their headers written differently (M13, board 1): told, and merged
        // on a click, never without it.
        if (!o.duplicates.empty()) {
            std::set<std::string> sources;
            if (const auto db = shelf().open(index)) {
                const auto snap = db->snapshot();
                for (const auto& g : o.duplicates)
                    for (const auto id : g.games)
                        if (id < o.games_before && id < snap->games()) {
                            const auto label = study::sourceLabel(snap->source(id), snap->game(id));
                            if (!label.empty()) sources.insert(label);
                        }
            }
            std::string from;
            for (const auto& s : sources) from += (from.empty() ? "" : ", ") + s;
            ImGui::TextUnformatted((from.empty()
                                        ? trn("{} game already there, from another source.",
                                              "{} games already there, from another source.", o.duplicates.size(),
                                              ui::exactCount(o.duplicates.size()))
                                        : trn("{} game already there, from {}.", "{} games already there, from {}.",
                                              o.duplicates.size(), ui::exactCount(o.duplicates.size()), from))
                                       .c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Merge them"))) {
                std::vector<study::DuplicateGroup> merge;
                for (const auto& g : o.duplicates)
                    if (g.kind != study::DuplicateKind::Results) merge.push_back(g);
                const auto since = o.games_before;
                openCare(static_cast<int>(index), CarePart::Duplicates);
                if (care_) care_->since = since;
                startCareMerges(index, std::move(merge), {});
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("Each kept once, with the fullest of each field; the other marked deleted. "
                                           "Ctrl+Z undoes, on the maintenance page that opens."));
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("See them first"))) {
                const auto since = o.games_before;
                openCare(static_cast<int>(index), CarePart::Duplicates);
                if (care_) care_->since = since;
            }
        }
        if (damaged > 0) {
            ImGui::TextDisabled("%s", trn("Of the games added, {} is damaged: kept up to the move that cannot be read, "
                                          "its text kept as it was.",
                                          "Of the games added, {} are damaged: each kept up to the move that cannot be "
                                          "read, its text kept as it was.",
                                          damaged, ui::exactCount(damaged))
                                          .c_str());
            // A game's line opens the file there, unless its text was pasted: that file is gone.
            const auto openable = [&](const ImportOutcome::Damaged& d) { return d.line > 0 && !o.pasted; };
            for (const auto& d : o.damaged) {
                ImGui::BulletText("%s", (d.line > 0 ? trf("Game {}, line {}: {}.", ui::exactCount(d.id + 1),
                                                          ui::exactCount(d.line), d.why)
                                                    : trf("Game {}: {}.", ui::exactCount(d.id + 1), d.why))
                                            .c_str());
                if (openable(d) && ImGui::IsItemHovered()) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    ImGui::SetTooltip("%s", TR("A click shows the file at this line."));
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) openFileLines(o.file, d.line, d.move);
                }
            }
            if (damaged > o.damaged.size())
                ImGui::TextDisabled("%s", trf("and {} more", ui::exactCount(damaged - o.damaged.size())).c_str());
            if (ImGui::Button(TR("See them in the list"))) {
                db_search_         = SearchFields{};
                db_search_.damaged = true;  // said by the search panel, open on its headers
                db_filter_.fill(0);
                db_search_open_ = true;
                search_tab_     = 0;
                db_list_        = true;
                db_row_         = 0;
            }
            ImGui::SameLine();
            if (!o.damaged.empty() && openable(o.damaged.front())) {
                if (ImGui::Button(TR("Open the file at this line")))
                    openFileLines(o.file, o.damaged.front().line, o.damaged.front().move);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s",
                                      trf("Line {}, where game {} starts.", ui::exactCount(o.damaged.front().line),
                                          ui::exactCount(o.damaged.front().id + 1))
                                          .c_str());
                ImGui::SameLine();
            }
        }
    }
    // A ChessBase database: what its games left out, by kind (M10, board 2); nothing when it could not be read.
    if (o.report.chessbase && o.report.read.error.empty()) {
        const auto& c   = *o.report.chessbase;
        std::vector<std::string> left;
        // Each count's two forms written in its trn(), where gui/i18n/update.py finds them as one plural message.
        const auto add = [&](uint64_t n, std::string said) {
            if (n) left.push_back(std::move(said));
        };
        const uint64_t media = c.pictures + c.sounds + c.videos, drawn = c.pawn_structures + c.piece_paths,
                       other = c.correspondence + c.undecoded + c.other;
        add(c.texts, trn("{} text", "{} texts", c.texts, ui::exactCount(c.texts)));
        add(c.training, trn("{} training question", "{} training questions", c.training, ui::exactCount(c.training)));
        add(media, trn("{} picture, sound or video", "{} pictures, sounds or videos", media, ui::exactCount(media)));
        add(c.web_links, trn("{} web link", "{} web links", c.web_links, ui::exactCount(c.web_links)));
        add(c.quotations, trn("{} game quoted", "{} games quoted", c.quotations, ui::exactCount(c.quotations)));
        add(drawn,
            trn("{} pawn structure or piece path", "{} pawn structures or piece paths", drawn, ui::exactCount(drawn)));
        add(c.variation_colours, trn("{} variation colour", "{} variation colours", c.variation_colours,
                                     ui::exactCount(c.variation_colours)));
        add(other, trn("{} other annotation", "{} other annotations", other, ui::exactCount(other)));
        std::string said;
        for (const auto& l : left) said += (said.empty() ? "" : ", ") + l;
        ImGui::TextDisabled(
            "%s", said.empty() ? TR("Nothing of its games stayed out.") : trf("Stayed out: {}.", said).c_str());
    }
    // A Scid database: its games marked deleted, left out (#127).
    if (o.report.scid && o.report.read.error.empty()) {
        const auto deleted = o.report.scid->deleted;
        ImGui::TextDisabled("%s", deleted == 0
                                      ? TR("Nothing of its games stayed out.")
                                      : trn("Stayed out: {} game marked deleted.",
                                            "Stayed out: {} games marked deleted.", deleted, ui::exactCount(deleted))
                                            .c_str());
    }
    // The file began with an introduction (#163): offered as the database's, never taken without a click.
    if (o.intro && o.report.read.error.empty()) drawImportIntroduction(index);
    if (ImGui::SmallButton(TR("Close"))) {
        db_outcome_.reset();
        closeFileLines();
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));
    if (resume) {
        const auto path = o.file;
        importIntoDatabase(static_cast<int>(index), path);
    }
}

void App::drawDatabases() {
    auto& s = shelf();
    // A Lichess link pasted here (#47): its card, its games offered for the database chosen.
    if (keyboard::shortcut(keyboard::PASTE)) {
        char* clip             = SDL_GetClipboardText();
        const std::string text = clip ? clip : "";
        SDL_free(clip);
        if (!offerLichessLink(text, true) && !study::splitGames(text).empty() && db_selected_ >= 0)
            pasteGamesInto(db_selected_);
    }
    drawLinkCard();
    if (fide_browse_ && fide_browse_->shown) {  // FIDE's list browsed (#225), over the maintenance it came from
        drawFideBrowse();
        return;
    }
    if (care_) {  // a database's maintenance (M13, board 1)
        drawCare();
        return;
    }
    if (db_report_) {  // the report on it or on its filter (#165)
        drawListReport();
        return;
    }
    const bool texts_shown = db_editor_ || db_reader_;
    if (db_editor_ && drawTextEditor()) return;                 // a text of the database written in place (#163)
    if (db_reader_ && drawTextReader()) return;                 // and read in place
    if (texts_shown) db_named_frame_ = ImGui::GetFrameCount();  // left by a key: Enter or Esc is not the card's too
    if (db_list_ && db_selected_ >= 0 && db_selected_ < static_cast<int>(s.entries().size())) {
        drawGameList();
        return;
    }
    db_list_ = false;
    pollFolderJob();
    s.makeDailyVersions();  // once a session, when asked (#157)
    ui::pageTitle(TR("Databases"), guideSection());
    // The tools, on the title's line.
    {
        const char* make    = TR("New database");
        const char* import  = TR("Import a file…");
        const char* sources = TR("From a source…");
        const char* add     = TR("Add a database…");
        const char* find    = TR("Find databases…");
        float width         = px(36);
        for (const char* label : {make, import, sources, add, find}) width += ImGui::CalcTextSize(label).x + px(44);
        width += ImGui::CalcTextSize(keys::name("import").c_str()).x + px(8);
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(20), ImGui::GetContentRegionMax().x - width));
        if (ui::iconButton("db_new", ui::Icon::Plus, make)) {
            db_naming_ = true;
            db_name_.fill(0);
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(s.import() != nullptr);
        if (ui::iconButton("db_import", ui::Icon::Folder, import) || (!s.import() && keys::pressedAnywhere("import")))
            openGamesImport(gameFiles());
        ImGui::EndDisabled();
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", keys::name("import").c_str());
        ImGui::SameLine();
        // The sources of games (#70, mockup M10): each with what it brings, its terms, the database it goes into.
        if (ui::iconButton("db_sources", ui::Icon::Globe, sources) || std::exchange(db_sources_open_, false))
            ImGui::OpenPopup("##sources");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s",
                              TR("Games from a site, downloaded when you ask: TWIC's issues of the week, Lichess's "
                                 "broadcasts and monthly files, a chess.com player's games, Lumbra's Gigabase."));
        drawSourcesMenu();
        ImGui::SameLine();
        if (ui::iconButton("db_add", ui::Icon::Database, add)) ImGui::OpenPopup("##db_add_menu");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("A database folder (Name.fcgdb) made elsewhere: listed here, its files left "
                                       "where they are. Or a backup (.zip), restored as a new database."));
        drawAddDatabaseMenu();
        ImGui::SameLine();
        // Databases found in a folder and its subfolders, in the background (#157).
        if (ui::iconButton("db_find", ui::Icon::Search, find)) startFindDatabases({});
    }
    ImGui::TextDisabled("%s",
                        TR("Drop a PGN (.pgn, .zst, .gz, .zip, .7z) or a ChessBase database (.cbh, .2cbh) or archive "
                           "(.cbv, .cbz, .2cbv, .2cbz) here: it goes into the chosen database, or into a new one named "
                           "after it."));

    // A new database's name, typed in place.
    if (db_naming_) {
        ImGui::SetNextItemWidth(px(320));
        if (ImGui::IsWindowAppearing() || !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
        const bool done = ImGui::InputTextWithHint("##db_name", TR("The new database's name"), db_name_.data(),
                                                   db_name_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (done || ImGui::Button(TR("Make"))) {
            try {
                db_selected_ = static_cast<int>(s.create(db_name_.data()));
            } catch (const std::exception& e) {
                db_message_ = {e.what(), study::errorCode(e)};
            }
            db_naming_      = false;
            db_named_frame_ = ImGui::GetFrameCount();  // its Enter does not open the new database's list
        }
        ImGui::SameLine();
        if (ImGui::Button(TR("Cancel")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) db_naming_ = false;
    }
    if (!db_message_.empty()) {
        ImGui::PushTextWrapPos();
        if (db_message_.code != study::StoreErrc::Other && db_message_.code != study::StoreErrc::Cancelled) {
            // A database's error: its check for a damaged file, its folder for a full disk (#141).
            const auto& entries = shelf().entries();
            const bool known    = db_selected_ >= 0 && db_selected_ < static_cast<int>(entries.size());
            drawRepairNotice(
                storeNotice(db_message_, known ? db_selected_ : -1,
                            known ? entries[static_cast<std::size_t>(db_selected_)].folder : std::filesystem::path()),
                "db_message");
        } else {
            ImGui::TextUnformatted(db_message_.said.c_str());
        }
        ImGui::PopTextWrapPos();
    }
    drawFindDatabases();
    drawFolderJob();
    ImGui::Dummy(ImVec2(0, px(6)));

    // The linked sources: the Engines space's tournaments, the PGN file opened on the Board page.
    {
        refreshTournaments();
        std::vector<std::pair<std::string, study::LinkedSource>> sources;
        for (const auto& t : tournaments_)
            sources.push_back({t.spec.name.empty() ? t.dir.filename().string() : t.spec.name,
                               study::LinkedSource{study::LinkedSource::Kind::Tournament, t.dir}});
        if (board_.pgn && !board_.pgn->file.empty())
            sources.push_back({board_.pgn->file.filename().string(),
                               study::LinkedSource{study::LinkedSource::Kind::PgnFile, board_.pgn->file}});
        std::string key;
        for (const auto& [name, source] : sources) key += name + "\n" + source.path.string() + "\n";
        if (key != db_linked_key_) {
            s.setLinked(sources);
            db_linked_key_ = key;
        }
        // A PGN file given by the file manager (#227): chosen once listed.
        if (!db_select_source_.empty()) {
            for (std::size_t i = 0; i < s.entries().size(); ++i)
                if (s.entries()[i].source && s.entries()[i].source->path == db_select_source_)
                    db_selected_ = static_cast<int>(i);
            db_select_source_.clear();
        }
    }
    drawChessBaseAsk();
    drawTwicReport();
    if (twic_sheet_) {
        drawTwicSheet();
        return;
    }
    if (broadcast_sheet_) {
        drawBroadcastSheet();
        return;
    }
    if (chesscom_sheet_) {
        drawChesscomSheet();
        return;
    }
    if (month_sheet_) {
        drawMonthSheet();
        return;
    }
    if (lumbra_sheet_) {
        drawLumbraSheet();
        return;
    }
    const auto& entries = s.entries();
    if (entries.empty()) {
        ui::beginCard("db_empty");
        ImGui::TextUnformatted(TR("No database yet."));
        ImGui::TextDisabled("%s", TR("Make one, or import a PGN file: a new database takes its name."));
        ui::endCard();
        return;
    }
    if (db_selected_ < 0 || db_selected_ >= static_cast<int>(entries.size())) db_selected_ = 0;

    // The list, and the chosen database beside it.
    const float list_w = std::min(px(380), ImGui::GetContentRegionAvail().x * 0.45f);
    ImGui::BeginChild("##db_list", ImVec2(list_w, 0), ImGuiChildFlags_Borders);
    drawDatabaseShelfList();  // grouped by kind (#157)
    drawFollowedSources();
    ImGui::EndChild();
    ImGui::SameLine(0, px(14));

    ImGui::BeginChild("##db_chosen", ImVec2(0, 0));
    const auto index  = static_cast<std::size_t>(db_selected_);
    const bool linked = entries[index].source.has_value();
    if (linked) s.refresh(index);  // brought up to date once it is shown
    const auto facts = s.facts(index);
    // Its name (F2), its description and kind; its deletion previewed (Del) (#157).
    const auto listed = entries.size();
    drawDatabaseHead(index);
    if (!linked && !db_deleting_ && !db_renaming_ && !db_describing_ && !ImGui::GetIO().WantTextInput &&
        ImGui::IsKeyPressed(ImGuiKey_Delete, false))
        db_deleting_ = true;
    drawDatabaseDelete(index);
    if (s.entries().size() != listed) {  // deleted: the page drawn again
        ImGui::EndChild();
        return;
    }
    if (!linked) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", folderText(entries[index].folder).c_str());
        ImGui::PopTextWrapPos();
    }
    if (!facts.error.empty()) {  // with its repair: the check of a damaged file, the folder of a full disk (#141)
        ImGui::PushTextWrapPos();
        // The store's words are a phrase ("a file of the database is damaged"): said in the sentence the Guess page
        // already uses for a database that does not open.
        auto said = facts.error;
        said.said = trf("“{}” cannot be opened: {}", entries[index].name, facts.error.said);
        drawRepairNotice(storeNotice(said, linked ? -1 : static_cast<int>(index),
                                     linked ? std::filesystem::path() : entries[index].folder),
                         "db_error");
        ImGui::PopTextWrapPos();
    } else {
        if (ImGui::BeginTable("##db_facts", 2, ImGuiTableFlags_SizingFixedFit)) {
            const auto row = [](const std::string& value, const char* label) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(value.c_str());
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", label);
            };
            row(ui::exactCount(facts.games), TR("games"));
            row(ui::exactCount(facts.names), TR("names: players, events, sites, rounds"));
            row(formatBytes(facts.bytes), TR("on the disk"));
            ImGui::EndTable();
        }
        if (linked) {
            ImGui::PushTextWrapPos();
            ImGui::TextDisabled("%s", trf("Read from {} without a copy, brought up to date when shown.",
                                          entries[index].source->path.string())
                                          .c_str());
            ImGui::PopTextWrapPos();
        } else {
            ImGui::TextDisabled("%s", facts.tree ? TR("Opening tree up to date.")
                                                 : TR("Opening tree to build: after the next import."));
        }
    }
    ImGui::Dummy(ImVec2(0, px(6)));

    // Read-only (M1, board 4): another program writes to it.
    if (facts.read_only) {
        ui::beginCard("db_read_only");
        ImGui::PushTextWrapPos();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           trf("“{}” is open read-only.", entries[index].name).c_str());
        ImGui::TextUnformatted(TR("Another program writes to it: another RookStudio importing, for instance."));
        ImGui::TextDisabled("%s",
                            TR("The list, the tree and the searches work; importing and saving games into it wait "
                               "until it has finished. The database takes in what that program commits as it "
                               "goes, and is written here again once it lets it go."));
        ImGui::PopTextWrapPos();
        ui::endCard();
        ImGui::Dummy(ImVec2(0, px(6)));
    }

    // A segment that could not be read when it was opened (#97): told as the Home page tells it, its maintenance says
    // what to do.
    if (!linked && facts.unreadable > 0) {
        ui::beginCard("db_damaged");
        ImGui::PushTextWrapPos();
        drawRepairNotice(damagedGamesNotice(facts.unreadable, static_cast<int>(index)), "db_damaged");
        ImGui::PopTextWrapPos();
        ui::endCard();
        ImGui::Dummy(ImVec2(0, px(6)));
    }

    // The last import's outcome; or, a database of its own with no game, what to put in it (M1, board 4).
    if (db_outcome_ && db_outcome_->folder == entries[index].folder) {
        drawImportOutcome(index);
        if (db_lines_) drawFileLines();
    } else if (!linked && facts.error.empty() && facts.games == 0 && !(s.import() && s.import()->index == index)) {
        drawEmptyDatabase(index);
        ImGui::Dummy(ImVec2(0, px(6)));
    }

    // An import, its progress.
    if (const auto* job = s.import()) {
        ui::beginCard("db_import_card");
        const bool here  = job->index == index;
        const auto where = job->index < entries.size() ? entries[job->index].name : std::string();
        if (job->building) {
            ImGui::TextUnformatted(trf("Building the opening tree of “{}”", where).c_str());
            const auto total = job->tree.total.load();
            ImGui::ProgressBar(total ? static_cast<float>(job->tree.done.load()) / static_cast<float>(total) : 0.0f,
                               ImVec2(-1, 0));
            ImGui::TextDisabled("%s", TR("The database stays open meanwhile."));
        } else {
            ImGui::TextUnformatted(trf("Import: {} into “{}”", job->file.filename().string(), where).c_str());
            const double seconds =
                std::max(0.001, std::chrono::duration<double>(std::chrono::steady_clock::now() - job->started).count());
            const auto bytes = job->progress.bytes.load(), games = job->progress.games.load();
            const auto total = job->progress.total_bytes.load();
            const float share =
                total ? static_cast<float>(static_cast<double>(bytes) / static_cast<double>(total)) : 0.0f;
            ImGui::ProgressBar(share, ImVec2(-1, 0),
                               fmt::format("{} % · {}/s · {}", static_cast<int>(share * 100),
                                           formatBytes(static_cast<uint64_t>(bytes / seconds)),
                                           trf("{} games/s", ui::formatCount(static_cast<uint64_t>(games / seconds))))
                                   .c_str());
            ImGui::TextDisabled("%s",
                                TR("The games committed stay if the import stops: every 262,144 games, and at the end. "
                                   "The opening tree is built again afterwards."));
        }
        if (ImGui::Button(TR("Cancel")) || (here && ImGui::IsKeyPressed(ImGuiKey_Escape))) s.cancelImport();
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("Esc"));
        ui::endCard();
        ImGui::Dummy(ImVec2(0, px(6)));
    }

    // What can be done with it, on as many lines as the width needs (a translation's longer labels).
    const auto sameLineOrWrap = [](float next) {
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + next <= right) ImGui::SameLine();
    };
    ImGui::BeginDisabled(!facts.error.empty());
    if (!db_naming_ && !ImGui::GetIO().WantTextInput) {
        ImGui::SetKeyOwner(ImGuiKey_Enter, ImGui::GetID("##db_shelf_keys"));  // Enter is this page's: the list
        ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, ImGui::GetID("##db_shelf_keys"));
    }
    // Enter is the ChessBase card's while it is shown (its password field's too).
    if (ui::iconButton("db_open_list", ui::Icon::Contents, TR("Open the list")) ||
        (!db_naming_ && !db_chessbase_ && !db_deleting_ && !db_trash_refused_ && !db_renaming_ && !db_describing_ &&
         db_named_frame_ != ImGui::GetFrameCount() && !linkCardTakesKeys() && db_text_row_ < 0 &&
         !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Enter, false))) {
        db_list_ = true;
        db_row_  = 0;
    }
    if (db_text_row_ < 0) {  // a text chosen below: Enter is its (#163)
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", TR("Enter"));
    }
    ImGui::SameLine();
    // Ctrl+F as its hint says, the search of the database chosen: no text field having the keys, nor the guide's
    // panel (its own search).
    if (ui::iconButton("db_search_here", ui::Icon::Search, TR("Search")) ||
        (facts.error.empty() && !guide_.focused() && keys::pressed("db_search"))) {
        db_list_        = true;
        db_row_         = 0;
        db_search_open_ = true;
    }
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("%s", keys::name("db_search").c_str());
    ImGui::EndDisabled();
    if (linked) {
        // A PGN file read without a copy (one given by the file manager, #227): its games copied into a database of
        // their own in one gesture.
        if (entries[index].source->kind == study::LinkedSource::Kind::PgnFile) {
            ImGui::SameLine();
            ImGui::BeginDisabled(s.import() != nullptr);
            if (ui::iconButton("db_import_linked", ui::Icon::Plus, TR("Import into a new database")))
                importIntoDatabase(-1, entries[index].source->path);
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", TR("Its games copied into a database named after the file: the opening tree, "
                                           "the searches and the marks then work on them."));
        }
        // A tournament's games or a file: shown where they are.
        ImGui::SameLine();
        if (ui::iconButton("db_source", ui::Icon::FolderClosed, TR("Open the folder"))) {
            const auto& path = entries[index].source->path;
            ui::openPath(entries[index].source->kind == study::LinkedSource::Kind::PgnFile ? path.parent_path() : path);
        }
        ImGui::EndChild();
        return;
    }
    sameLineOrWrap(ImGui::CalcTextSize(TR("Import into this database…")).x + px(40));
    ImGui::BeginDisabled(s.import() != nullptr || !facts.error.empty());
    if (ui::iconButton("db_import_here", ui::Icon::Folder, TR("Import into this database…")))
        openGamesImport(gameFiles());
    ImGui::EndDisabled();
    sameLineOrWrap(ImGui::CalcTextSize(TR("Report")).x + px(40));
    ImGui::BeginDisabled(!facts.error.empty() || facts.games == 0);
    if (ui::iconButton("db_report_whole", ui::Icon::Chart, TR("Report"))) openListReport(false);
    ImGui::EndDisabled();
    // Exercises drawn from its games (#212): its list, the panel under it.
    sameLineOrWrap(ImGui::CalcTextSize(TR("Draw exercises…")).x + px(40));
    ImGui::BeginDisabled(!facts.error.empty() || facts.games == 0);
    if (ui::iconButton("db_hunt_whole", ui::Icon::Cap, TR("Draw exercises…"))) openHuntPanel();
    ImGui::EndDisabled();
    sameLineOrWrap(ImGui::CalcTextSize(TR("Open the folder")).x + px(40));
    if (ui::iconButton("db_folder", ui::Icon::FolderClosed, TR("Open the folder"))) ui::openPath(entries[index].folder);
    sameLineOrWrap(ImGui::CalcTextSize(TR("Remove from the list")).x + px(40));
    ImGui::BeginDisabled(s.import() != nullptr && s.import()->index == index);
    if (ImGui::Button(TR("Remove from the list"))) {
        s.remove(index);
        db_selected_ = std::min<int>(db_selected_, static_cast<int>(s.entries().size()) - 1);
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", TR("Its files stay where they are: Add a database… lists it again."));
    // Its backup in one .zip, and its deletion previewed (#157).
    sameLineOrWrap(ImGui::CalcTextSize(TR("Back up…")).x + px(40));
    ImGui::BeginDisabled(!db_folder_job_.idle() || !facts.error.empty());
    if (ImGui::Button(TR("Back up…"))) askBackup(index);
    ImGui::EndDisabled();
    sameLineOrWrap(ImGui::CalcTextSize(TR("Delete…")).x + px(40));
    if (ImGui::Button(fmt::format("{}##db_delete_button", TR("Delete…")).c_str())) db_deleting_ = true;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Into the system's trash, previewed first · Del"));
    // ⋯: its maintenance (M13, board 1).
    sameLineOrWrap(px(36));
    if (ui::iconOnlyButton("##db_more", ui::Icon::More, TR("More: the database's maintenance")))
        ImGui::OpenPopup("##db_more_menu");
    if (ImGui::BeginPopup("##db_more_menu")) {
        drawCareItems(static_cast<int>(index));
        ImGui::Separator();
        // The whole database copied into another (#156), in the background.
        if (ImGui::BeginMenu(TR("Copy into another database"), db_copy_job_.idle() && facts.error.empty())) {
            for (std::size_t i = 0; i < entries.size(); ++i) {
                if (i == index || entries[i].source) continue;
                if (ImGui::MenuItem(fmt::format("{}##copy_all{}", entries[i].name, i).c_str())) {
                    if (const auto db = s.open(index)) {
                        std::vector<study::GameId> all(db->snapshot()->games());
                        for (std::size_t g = 0; g < all.size(); ++g) all[g] = g;
                        startListCopy(index, i, std::move(all), false);
                    }
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }
    // A copy of it running: its progress and Cancel.
    if (!db_copy_job_.idle() && db_copy_job_.state().from == entries[index].folder) {
        const auto& job  = db_copy_job_.state();
        const auto total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(job.done.load()) / static_cast<float>(total), ImVec2(px(220), 0));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", trf("Copying to “{}”…", job.to_name).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) db_copy_job_.cancel();
    }
    drawListNotice();
    if (!db_shelf_notice_.empty() && ImGui::GetTime() - db_shelf_notice_at_ < 8) {
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(db_shelf_notice_.c_str());
        ImGui::PopTextWrapPos();
    }
    // Its texts (#163): listed, read, written.
    if (facts.error.empty()) {
        drawDatabaseTexts(index);
        if (db_editor_ || db_reader_) {  // one opened: shown at the next frame
            ImGui::EndChild();
            return;
        }
    }
    drawDatabaseVersions(index);
    ImGui::EndChild();
}

App::ListColumns& App::listColumnsOf(const std::string& folder) {
    if (!db_list_columns_read_) {
        db_list_columns_read_ = true;
        if (const auto j = readJson<nlohmann::json>(storage_.root() / "list-columns.json"); j && j->is_object()) {
            for (const auto& [key, v] : j->items()) {
                if (!v.is_object()) continue;
                ListColumns c;
                c.shown = v.value("shown", uint64_t{0});
                if (const auto w = v.find("widths"); w != v.end() && w->is_array())
                    for (const auto& x : *w) c.widths.push_back(x.is_number() ? x.get<float>() : 0.0f);
                db_list_columns_[key] = std::move(c);
            }
        }
    }
    return db_list_columns_[folder];
}

void App::saveListColumns() {
    nlohmann::json j = nlohmann::json::object();
    for (const auto& [folder, c] : db_list_columns_) j[folder] = {{"shown", c.shown}, {"widths", c.widths}};
    (void)writeJson(storage_.root() / "list-columns.json", j);
}

void App::drawCareItems(int database) {
    ImGui::TextDisabled("%s", TR("Maintenance"));
    if (ImGui::MenuItem(TR("Duplicate games"))) openCare(database, CarePart::Duplicates);
    if (ImGui::MenuItem(TR("Players' names"))) openCare(database, CarePart::Names);
    if (ImGui::MenuItem(TR("Check and compact"))) openCare(database, CarePart::Checks);
}

void App::studyListedGameAsCourse(const std::shared_ptr<const study::Snapshot>& snapshot, uint64_t id) {
    if (!snapshot || db_selected_ < 0 || static_cast<std::size_t>(db_selected_) >= shelf().entries().size()) return;
    const auto& entry = shelf().entries()[static_cast<std::size_t>(db_selected_)];
    const auto pgn    = study::importedPgn(snapshot->game(id));
    (void)courses_->studyGame(pgn, "db:" + entry.folder.string() + "#" + std::to_string(id),
                              trf("{}, game {}", entry.name, ui::exactCount(id + 1)));
}

void App::openListedGame(std::size_t row) {
    if (!db_view_->snapshot || row >= db_view_->ids.size()) return;
    const auto& entry = shelf().entries()[static_cast<std::size_t>(db_selected_)];
    BoardOrigin origin;
    origin.folder = entry.folder;
    origin.name   = entry.name;
    origin.linked = entry.source.has_value();
    origin.view   = db_view_;
    origin.filter = db_filter_.data();
    if (const auto* job = foundJob(); job && !job->hits->empty()) origin.found = job->hits;
    board_origin_ = std::move(origin);
    openListRow(row);
}

void App::openListRow(std::size_t row) {
    if (!board_origin_) return;
    const auto& o = *board_origin_;
    if (o.listed ? row >= o.listed->size() : (!o.view || row >= o.view->ids.size())) return;
    // The position shown, to open the next game at it when it passes through it: a position of chess (#215).
    const bool keep  = board_.ply > 0 && !board_.variantGame();
    const auto shown = keep ? boardAt(board_.game, board_.chess960, board_.ply).hash() : 0;
    auto origin      = *board_origin_;
    // A list over several databases (a player's dossier): the game's own database.
    std::shared_ptr<const study::Snapshot> snapshot = origin.view ? origin.view->snapshot : nullptr;
    if (origin.listed) {
        const auto& l = (*origin.listed)[row];
        origin.folder = l.folder;
        origin.name   = l.name;
        origin.linked = false;
        snapshot      = l.snapshot;
    }
    const auto id = origin.listed ? (*origin.listed)[row].id : origin.view->ids[row];
    origin.row    = row;
    origin.id     = id;
    // A game left with changes not saved comes back with them, where it was left.
    if (const auto copy = changedCopyOf(origin.folder, id)) {
        restoreRecentGame(*copy);
        board_origin_ = std::move(origin);  // in the list it is reached from now
        return;
    }
    readOnBoard(study::importedPgn(snapshot->game(id)), trf("{}, game {}", origin.name, ui::exactCount(id + 1)));
    board_origin_ = std::move(origin);
    page_         = Page::Board;
    // At the position its search found it at.
    if (const auto& found = board_origin_->found) {
        const auto it = std::lower_bound(found->begin(), found->end(), id,
                                         [](const study::SearchHit& h, study::GameId g) { return h.id < g; });
        if (it != found->end() && it->id == id && it->ply <= board_.game.moves.size()) {
            board_.ply = static_cast<int>(it->ply);
            return;
        }
    }
    if (keep && !board_.variantGame()) {
        auto board = boardAt(board_.game, board_.chess960, 0);
        for (int ply = 0; ply <= static_cast<int>(board_.game.moves.size()); ++ply) {
            if (board.hash() == shown) {
                board_.ply = ply;
                break;
            }
            if (ply < static_cast<int>(board_.game.moves.size()))
                board.makeMove(board_.game.moves[static_cast<std::size_t>(ply)].move);
        }
    }
}

bool App::saveBoardToDatabase() {
    if (!board_origin_ || board_origin_->linked) return false;
    auto& s = shelf();
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].folder != board_origin_->folder) continue;
        const auto db = s.open(i);
        if (!db) return false;
        if (db->readOnly()) {
            boardToast(trf("“{}” is read-only for now, another program writes to it: the game stays changed here.",
                           board_origin_->name));
            return true;
        }
        if (careBusy(s.entries()[i].folder)) {
            boardToast(trf("“{}” is being compacted: Ctrl+S once it has finished; the game stays changed here.",
                           board_origin_->name));
            return true;
        }
        fillBoardEco();
        study::ImportedGame game;
        if (!study::readImportedGame(gamePgn(board_.tree, board_.variant), game)) return false;
        const auto id = board_origin_->id;
        try {
            db->replace(id, std::move(game));
        } catch (const std::exception& e) {
            boardToast(e.what());
            return true;
        }
        board_.changes.saved(trf("“{}”", board_origin_->name));
        s.rebuildTree(i);  // the game replaced made its opening tree stale
        boardToast(trf("Saved in “{}”, game {}", board_origin_->name, ui::exactCount(id + 1)));
        return true;
    }
    return false;
}

void App::drawGameList() {
    auto& s          = shelf();
    const auto index = static_cast<std::size_t>(db_selected_);
    const auto db    = s.open(index);
    if (!db) {
        db_list_ = false;
        return;
    }
    const auto snapshot = db->snapshot();
    // A tournament's crosstable, or the database's tournaments, in place of its games (#92, M13, board 5).
    if (crosstable_ && crosstable_->folder == s.entries()[index].folder) {
        drawStudyCrosstable();
        return;
    }
    leaveCrosstable();  // another database's
    if (db_tournaments_ && snapshot->games() > 0) {
        drawTournamentList(index);
        return;
    }
    if (drawFileTheme()) return;  // games filed in a theme of the user's (#162), whatever the tab; its Enter its own
    // The themes of its games (#162).
    if (db_names_tab_ == THEMES_TAB && snapshot->games() > 0) {
        drawThemesTab(index);
        return;
    }
    // Its names (#159, #165), and the headers of games being edited (#159), in place of its games.
    if (db_names_tab_ >= 2 && snapshot->games() > 0) {
        drawNameTab(index);
        return;
    }
    if (drawEventSheet(index)) return;  // an event's games prepared (#166)
    if (drawHeadersSheet(index)) return;
    if (drawCleanSheet(index)) return;        // #184
    if (drawEarlierListSheet(index)) return;  // #188

    // Where it is: Databases › Name · N games.
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup) &&
                        !pattern_text_active_;  // Esc leaves the pattern's text first
    if (escape && huntTakesEnter()) {
        hunt_panel_ = false;  // the panel of the exercises first (#212)
    } else if (escape && db_search_open_) {
        db_search_open_ = false;  // the panel first, then the list
    } else if (const bool from_dossier =
                   dossier_ && db_only_ && !dossier_list_said_.empty() && db_only_said_ == dossier_list_said_;
               ui::iconButton("db_back", ui::Icon::Back, from_dossier ? TR("Dossier") : TR("Databases")) || escape) {
        db_list_ = false;
        db_only_.reset();
        if (from_dossier) {  // games a player's dossier opened: back to it (#174)
            dossier_->shown = true;
            page_           = dossier_->over;
        }
        dossier_list_said_.clear();
        return;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("›");
    ImGui::SameLine();
    ImGui::TextUnformatted(s.entries()[index].name.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("%s",
                        trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(snapshot->games(), 1000000000)),
                            ui::exactCount(snapshot->games() - snapshot->deletedCount()))
                            .c_str());
    // Its tournaments beside its games (#92).
    if (snapshot->games() > 0) {
        ImGui::SameLine(0, px(14));
        if (drawListSwitch()) return;
    }
    // None yet: what to put in it, in place of an empty list (M1, board 4).
    if (snapshot->games() == 0 && !s.entries()[index].source && !(s.import() && s.import()->index == index)) {
        ImGui::Dummy(ImVec2(0, px(8)));
        drawEmptyDatabase(index);
        return;
    }

    // The database's introduction, folded (#163).
    if (!s.entries()[index].source) drawListIntroduction(index);

    // The quick filter.
    ImGui::SetNextItemWidth(std::min(px(460), ImGui::GetContentRegionAvail().x));
    if (keys::pressedAnywhere("list_filter")) ImGui::SetKeyboardFocusHere();
    ImGui::InputTextWithHint("##db_filter", TR("Quick filter: players, event, year, ECO, result"), db_filter_.data(),
                             db_filter_.size());
    // The list's keys work while the quick filter is typed, not while another field is (the search panel's).
    const bool list_keys = (!ImGui::GetIO().WantTextInput || ImGui::IsItemActive()) && !file_theme_;
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("%s", keys::name("list_filter").c_str());
    ImGui::SameLine();
    if (ui::iconButton("db_search", ui::Icon::Search, db_search_open_ ? TR("Close the search") : TR("Search")) ||
        (!guide_.focused() && keys::pressedAnywhere("db_search")))
        db_search_open_ = !db_search_open_;
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("%s", keys::name("db_search").c_str());
    // The report on what the list shows (#165): its filter's games, else the whole database.
    ImGui::SameLine();
    if (ui::iconButton("db_report", ui::Icon::Chart, db_filter_[0] ? TR("Report on this filter") : TR("Report")))
        openListReport(true);
    // Exercises drawn from these games (#212): its panel under the list.
    if (!s.entries()[index].source) {
        ImGui::SameLine();
        if (ui::iconButton("db_hunt", ui::Icon::Cap, TR("Draw exercises…"))) {
            hunt_panel_        = !hunt_panel_;
            hunt_panel_closed_ = false;
            hunt_panel_frame_  = ImGui::GetFrameCount();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Positions of these games where one move wins or saves the game, found by the "
                                       "engine in the background: a collection to solve · Ctrl+K"));
    }

    // The view, made again in the background when what it shows changed: narrowed by the searches set (the position
    // added to the filter, a material, a pattern) once they are done.
    pollSearches(snapshot, s.entries()[index].folder.string());
    const auto& p = db_search_;
    std::vector<const SearchJob*> narrowing_jobs;
    if (p.position) narrowing_jobs.push_back(&db_position_job_);
    if (!db_material_job_.of.empty()) narrowing_jobs.push_back(&db_material_job_);
    if (!db_pattern_job_.of.empty()) narrowing_jobs.push_back(&db_pattern_job_);
    if (!db_route_job_.of.empty()) narrowing_jobs.push_back(&db_route_job_);
    if (p.structure.set && !db_structure_job_.of.empty()) narrowing_jobs.push_back(&db_structure_job_);
    if (!db_text_job_.of.empty()) narrowing_jobs.push_back(&db_text_job_);  // #167
    if (!db_end_job_.of.empty()) narrowing_jobs.push_back(&db_end_job_);
    if (p.character.set && !db_character_job_.of.empty()) narrowing_jobs.push_back(&db_character_job_);  // #168
    // A search still going narrows the list to the games it found so far (R18): the list follows as they come.
    std::string narrowing;
    for (const auto* job : narrowing_jobs)
        narrowing += job->of + (job->ready ? "+" : "-" + std::to_string(job->ids.size()));
    const auto of = fmt::format(
        "{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}", s.entries()[index].folder.string(), snapshot->generation(),
        db_filter_.data(), static_cast<int>(db_sort_), db_descending_, p.player.data(), p.opponent.data(),
        p.event.data(), p.side, p.year_from.data(), p.year_to.data(), p.eco_from.data(), p.eco_to.data(),
        p.elo_min.data(), static_cast<int>(p.result),
        narrowing + (p.damaged ? "|damaged" : "") + (db_show_deleted_ ? "|deleted" : "") +
            (p.variant >= 0 ? "|variant" + std::to_string(p.variant) : "") +
            (db_only_ ? "|only" + std::to_string(db_only_->size()) : "") +
            (p.more.theme.empty() ? "" : "|theme" + p.more.theme + std::to_string(p.more.theme_outcome)) +
            fmt::format("|{}|{}|{}|{}|{}|{}{}", p.more.annotator.data(), p.more.round.data(), p.more.moves_min.data(),
                        p.more.moves_max.data(), p.more.elo_average.data(), p.more.upset, p.more.upset_gap.data()));
    if (db_view_of_ != of && (!db_view_job_ || db_view_job_->of != of)) {
        if (db_view_job_) *db_view_job_->cancel = true;
        ViewJob job;
        job.of            = of;
        job.cancel        = std::make_shared<std::atomic<bool>>(false);
        job.started       = std::chrono::steady_clock::now();
        const auto filter = listFilter();
        // The games the searches found, those of all of them (so far, for a search still going): the others left
        // out of the view; and those the maintenance shows, when it shows some.
        std::optional<std::vector<study::GameId>> through = db_only_;
        for (const auto* job : narrowing_jobs) {
            if (!through) {
                through = job->ids;
                continue;
            }
            // (db_only_ and the searches' ids are sorted alike.)
            std::vector<study::GameId> both;
            std::set_intersection(through->begin(), through->end(), job->ids.begin(), job->ids.end(),
                                  std::back_inserter(both));
            through = std::move(both);
        }
        job.done     = std::async(std::launch::async, [snapshot, filter, sort = db_sort_, down = db_descending_,
                                                       cancel = job.cancel, through = std::move(through)] {
            auto view = study::makeView(snapshot, filter, sort, down, 0, cancel.get());
            if (through) {
                // A bit a game: millions of games found are told apart at once.
                std::vector<uint64_t> found((snapshot->games() + 64) / 64, 0);
                for (const auto id : *through)
                    if (id / 64 < found.size()) found[id / 64] |= uint64_t{1} << (id % 64);
                std::erase_if(view.ids, [&](study::GameId id) {
                    return id / 64 >= found.size() || !(found[id / 64] >> (id % 64) & 1);
                });
            }
            return view;
        });
        db_view_job_ = std::move(job);
    }
    if (db_view_job_ && isReady(db_view_job_->done)) {
        study::View view;
        try {
            view = db_view_job_->done.get();
        } catch (const std::exception& e) {
            // Not made (a file of the database that cannot be read): said on the page of the databases, where its
            // maintenance checks it; made again when the list is opened again.
            const bool cancelled = *db_view_job_->cancel;
            db_view_job_.reset();
            if (cancelled) return;  // another one is wanted: made at the next frame
            db_message_ = loggedStoreFailure(
                trf("The games of “{}” could not be listed: {}.", s.entries()[index].name, storeErrorText(e)), e);
            db_list_ = false;
            return;
        }
        if (!*db_view_job_->cancel) {
            db_view_ms_ =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - db_view_job_->started)
                    .count();
            if (db_view_of_.substr(0, db_view_of_.find('|')) != of.substr(0, of.find('|')) ||
                view.ids.size() != db_view_->ids.size())
                db_row_ = 0;
            db_view_    = std::make_shared<study::View>(std::move(view));
            db_view_of_ = db_view_job_->of;
        }
        db_view_job_.reset();
    }
    // "Tree of these games" (#162): the Board's Tree tab on them, once the list shows them.
    if (themes_tree_pending_ && !db_view_job_ && db_only_) {
        themes_tree_pending_ = false;
        toStudyBoard();
        board_side_tab_      = 2;
        tree_filter_request_ = true;
        return;
    }
    if (db_only_) {
        ImGui::SameLine(0, px(16));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", trf("Only {}", db_only_said_).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Show all"))) db_only_.reset();
    }
    ImGui::SameLine(0, px(16));
    if (db_view_job_)
        ImGui::TextDisabled("%s", TR("Looking…"));
    else
        ImGui::TextDisabled("%s", trf("{} · {} ms",
                                      trn("{} game", "{} games",
                                          static_cast<int>(std::min<std::size_t>(db_view_->ids.size(), 1000000000)),
                                          ui::exactCount(db_view_->ids.size())),
                                      static_cast<int>(db_view_ms_))
                                      .c_str());
    // The chosen game, or the filter's games, as a page to replay, a GIF, a PDF or PGN (#93).
    if (export_when_listed_ >= 0 && !db_view_job_ && !db_view_->ids.empty()) {  // --focus export-db=…
        openDatabaseExport(export_listed_all_, std::exchange(export_when_listed_, -1));
        return;
    }
    if (!db_view_job_ && !db_view_->ids.empty()) {
        ImGui::SameLine(0, px(12));
        if (ui::iconButton("db_export", ui::Icon::Share, TR("Export…"))) openDatabaseExport(false);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s",
                              TR("The chosen game, or the filter's games, as a page to replay, an animated GIF, a "
                                 "PDF or PGN."));
    }
    // The columns of this database (#158): those shown on demand, the widths fitted.
    ImGui::SameLine(0, px(8));
    if (ui::iconButton("db_columns", ui::Icon::Layout, TR("Columns…"))) ImGui::OpenPopup("##db_columns_menu");
    if (ImGui::BeginPopup("##db_columns_menu")) {
        ImGui::TextDisabled("%s", TR("The columns of this database"));
        const char* names[OPTIONAL_COLUMNS] = {TR("Site"),         TR("Round"),   TR("Annotator"),   TR("Opening"),
                                               TR("Time control"), TR("Notes"),   TR("Average Elo"), TR("Interest"),
                                               TR("Striking"),     TR("Variant"), TR("Themes")};
        for (int c = 0; c < static_cast<int>(OPTIONAL_COLUMNS); ++c) {
            bool on = db_columns_on_ & (uint64_t{1} << c);
            if (ImGui::Checkbox(names[c], &on)) db_column_toggle_ = c;
        }
        if (ImGui::Button(TR("Fit the columns"))) {
            db_fit_columns_ = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::TextDisabled("%s", TR("Kept for this database · drag a heading to move it, click it to sort"));
        ImGui::EndPopup();
    }

    const auto& ids  = db_view_->ids;
    const auto* snap = db_view_->snapshot.get();
    if (!ids.empty()) db_row_ = std::min(db_row_, ids.size() - 1);
    // The deleted games (#156): shown greyed among the others on demand, brought back from there.
    if (const auto gone = snapshot->deletedCount() - snapshot->unreadableGames(); gone > 0 || db_show_deleted_) {
        ImGui::SameLine(0, px(12));
        if (ui::chip(trf("Deleted ({})", ui::exactCount(gone)).c_str(), db_show_deleted_, "db_deleted"))
            db_show_deleted_ = !db_show_deleted_;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The games deleted stay in the database, greyed, until Compact (in the "
                                       "maintenance) removes them for good; Enter on one brings it back."));
    }
    // The games chosen and what is done of them (#156), what the last change did.
    if (drawListChosen(index, ids)) return;
    drawListNotice();

    drawStrikingPanel();  // the sacrifices and combinations found (#170)
    // The list and, beside it, the game chosen.
    // The search panel as wide for each of its tabs, so that the tabs stay where they are when one is chosen: the
    // advanced searches' builder, board and results want the room.
    const float preview_w = db_search_open_ ? std::min(px(600), ImGui::GetContentRegionAvail().x * 0.5f)
                                            : std::min(px(300), ImGui::GetContentRegionAvail().x * 0.3f);
    // Each game at the position its search found it at (the most precise search set): a column says the move.
    const auto* found_job = foundJob();
    // The Themes column (#162): the tab's themes while they are of this snapshot (a run's as it goes), else those kept.
    const std::vector<uint64_t>* themes_words = nullptr;
    if (const auto* t = themesShown(s.entries()[index].folder); t && snap && t->generation == snap->generation())
        themes_words = t->words.get();
    const auto found      = found_job && !found_job->hits->empty() ? found_job->hits : nullptr;
    constexpr auto flags  = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable |
                            ImGuiTableFlags_Reorderable | ImGuiTableFlags_SizingFixedFit;
    bool open             = false;
    // Its columns kept per database (#158, M18, board 1): the table's settings (shown, order, width) are ImGui's,
    // kept in the profile's layout under an id of the database's own.
    const auto table_id = fmt::format(
        "##db_games_{:016x}{}", std::hash<std::string>{}(s.entries()[index].folder.string()), found ? "_found" : "");
    // No., marks, White, Elo, Black, Elo, result, (found at), ECO, moves, date, event; then those shown on demand.
    const int first_optional = found ? 12 : 11;
    // The columns shown on demand widen the table: the event then as wide as the others need, the table scrolling
    // sideways; without them, the event takes the room left as before.
    const bool wide     = listColumnsOf(s.entries()[index].folder.string()).shown != 0;
    const float outer_w = ImGui::GetContentRegionAvail().x - preview_w - px(14);
    // The panel of the exercises under the list (#212): the list and the game above it, a little shorter.
    const float below = huntPanelHeight();
    if (ImGui::BeginTable(table_id.c_str(), first_optional + static_cast<int>(OPTIONAL_COLUMNS),
                          flags | (wide ? ImGuiTableFlags_ScrollX : 0), ImVec2(outer_w, below > 0 ? -below : 0))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        const auto column = [](const char* name, study::SortBy sort, float width, bool stretch = false) {
            ImGui::TableSetupColumn(name,
                                    stretch ? ImGuiTableColumnFlags_WidthStretch : ImGuiTableColumnFlags_WidthFixed,
                                    width, static_cast<ImGuiID>(sort));
        };
        column(TR("No."), study::SortBy::Number, px(64));
        ImGui::TableSetupColumn(TR("Marks"), ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, px(40));
        column(TR("White"), study::SortBy::White, px(130));
        column(TR("Elo"), study::SortBy::WhiteElo, px(44));
        column(TR("Black"), study::SortBy::Black, px(130));
        column(TR("Elo##black"), study::SortBy::BlackElo, px(44));
        column(TR("Result"), study::SortBy::Result, px(48));
        if (found)
            ImGui::TableSetupColumn(TR("Found at"), ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort,
                                    px(76));
        column(TR("ECO"), study::SortBy::Eco, px(40));
        column(TR("Moves"), study::SortBy::Plies, px(48));
        column(TR("Date"), study::SortBy::Date, px(82));
        if (wide)
            ImGui::TableSetupColumn(TR("Event"), ImGuiTableColumnFlags_WidthFixed, px(220),
                                    static_cast<ImGuiID>(study::SortBy::Event));
        else
            column(TR("Event"), study::SortBy::Event, px(120), true);
        // Shown on demand (#158): the site and round sort, the others not.
        const auto hidden = ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultHide;
        ImGui::TableSetupColumn(TR("Site"), hidden, px(110), static_cast<ImGuiID>(study::SortBy::Site));
        ImGui::TableSetupColumn(TR("Round"), hidden, px(52), static_cast<ImGuiID>(study::SortBy::Round));
        ImGui::TableSetupColumn(TR("Annotator"), hidden | ImGuiTableColumnFlags_NoSort, px(110));
        ImGui::TableSetupColumn(TR("Opening"), hidden | ImGuiTableColumnFlags_NoSort, px(180));
        ImGui::TableSetupColumn(TR("Time control"), hidden | ImGuiTableColumnFlags_NoSort, px(80));
        ImGui::TableSetupColumn(TR("Notes"), hidden | ImGuiTableColumnFlags_NoSort, px(48));
        ImGui::TableSetupColumn(TR("Average Elo"), hidden | ImGuiTableColumnFlags_NoSort, px(70));
        // #170: the game's interest from its headers (sorted by it), its most striking sacrifice once searched.
        ImGui::TableSetupColumn(TR("Interest"), hidden, px(56), static_cast<ImGuiID>(study::SortBy::Interest));
        ImGui::TableSetupColumn(TR("Striking"), hidden | ImGuiTableColumnFlags_NoSort, px(90));
        // #215: the game's rules, Lichess's variants by name (Chess960 too); empty for standard chess.
        ImGui::TableSetupColumn(TR("Variant"), hidden | ImGuiTableColumnFlags_NoSort, px(116));
        // #162: the game's first three themes, found by the program, then the user's.
        ImGui::TableSetupColumn(TR("Themes"), hidden | ImGuiTableColumnFlags_NoSort, px(200));
        ImGui::TableHeadersRow();
        // The Columns… menu's choices, applied here; what is shown, kept for it.
        if (db_column_toggle_ >= 0) {
            const int c = first_optional + db_column_toggle_;
            ImGui::TableSetColumnEnabled(c, !(ImGui::TableGetColumnFlags(c) & ImGuiTableColumnFlags_IsEnabled));
            db_column_toggle_ = -1;
        }
        // Its kept columns applied when first drawn: those shown, their widths (the event stretches).
        auto& kept          = listColumnsOf(s.entries()[index].folder.string());
        auto* table         = ImGui::GetCurrentTable();
        const int columns   = first_optional + static_cast<int>(OPTIONAL_COLUMNS);
        const int event_col = first_optional - 1;
        if (db_columns_applied_ != table_id) {
            db_columns_applied_       = table_id;
            db_columns_applied_frame_ = ImGui::GetFrameCount();
            for (int c = 0; c < static_cast<int>(OPTIONAL_COLUMNS); ++c) {
                const bool want = kept.shown & (uint64_t{1} << c);
                const bool on   = ImGui::TableGetColumnFlags(first_optional + c) & ImGuiTableColumnFlags_IsEnabled;
                if (want != on) ImGui::TableSetColumnEnabled(first_optional + c, want);
            }
            // Widths kept before the Variant (#215) and Themes (#162) columns came are those of the columns before.
            if (const int k = static_cast<int>(kept.widths.size()); k <= columns && k + 2 >= columns)
                for (int c = 0; c < static_cast<int>(kept.widths.size()); ++c)
                    if (c != event_col && kept.widths[static_cast<std::size_t>(c)] >= px(20))
                        ImGui::TableSetColumnWidth(c, kept.widths[static_cast<std::size_t>(c)]);
        }
        db_columns_on_ = 0;
        for (int c = 0; c < static_cast<int>(OPTIONAL_COLUMNS); ++c)
            if (ImGui::TableGetColumnFlags(first_optional + c) & ImGuiTableColumnFlags_IsEnabled)
                db_columns_on_ |= uint64_t{1} << c;
        if (std::exchange(db_fit_columns_, false)) ImGui::TableSetColumnWidthAutoAll(table);
        // Back to a fixed width when the event stops stretching (the width it had stretched kept otherwise).
        if (wide != db_list_wide_) {
            db_list_wide_ = wide;
            if (wide) ImGui::TableSetColumnWidth(event_col, px(220));
        }
        // What changed since: kept, saved now and then. Not in the frames after the kept columns were applied: ImGui
        // shows a column the frame after it is asked, at a width of nothing first. Nor a width of nothing, kept 0.
        std::vector<float> widths(static_cast<std::size_t>(columns), 0.0f);
        for (int c = 0; c < columns && c < table->ColumnsCount; ++c)
            if (c != event_col && (table->Columns[c].Flags & ImGuiTableColumnFlags_IsEnabled) &&
                table->Columns[c].WidthRequest >= px(20))
                widths[static_cast<std::size_t>(c)] = table->Columns[c].WidthRequest;
        // A column shown or hidden saved at once; a width once the dragging stopped for a second.
        if (ImGui::GetFrameCount() - db_columns_applied_frame_ <= 2) {
            // settling
        } else if (kept.shown != db_columns_on_) {
            kept.shown  = db_columns_on_;
            kept.widths = std::move(widths);
            saveListColumns();
            db_columns_saved_at_ = 0;
        } else if (kept.widths != widths) {
            kept.widths          = std::move(widths);
            db_columns_saved_at_ = ImGui::GetTime();  // changed: saved once it stays so
        } else if (db_columns_saved_at_ > 0 && ImGui::GetTime() - db_columns_saved_at_ > 1) {
            saveListColumns();
            db_columns_saved_at_ = 0;
        }
        if (auto* specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsDirty) {
            if (specs->SpecsCount > 0) {
                db_sort_       = static_cast<study::SortBy>(specs->Specs[0].ColumnUserID);
                db_descending_ = specs->Specs[0].SortDirection == ImGuiSortDirection_Descending;
            }
            specs->SpecsDirty = false;
        }
        // The keys: up and down through the list, Enter opens; also while the filter is typed. They are the
        // list's: claimed before they are pressed, ImGui's keyboard navigation leaves them alone, its cursor not
        // shown on a button that Enter would press too.
        if (list_keys) {
            const auto owner = ImGui::GetID("##db_list_keys");
            for (const auto key : {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_PageUp, ImGuiKey_PageDown,
                                   ImGuiKey_Enter, ImGuiKey_KeypadEnter})
                ImGui::SetKeyOwner(key, owner);
        }
        if (!ids.empty() && list_keys) {
            // (Ctrl+Page Down and Ctrl+Page Up are the search panel's: from tab to tab.)
            const bool ctrl = ImGui::GetIO().KeyCtrl;
            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) db_row_ = std::min(db_row_ + 1, ids.size() - 1);
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && db_row_ > 0) --db_row_;
            if (!ctrl && ImGui::IsKeyPressed(ImGuiKey_PageDown)) db_row_ = std::min(db_row_ + 20, ids.size() - 1);
            if (!ctrl && ImGui::IsKeyPressed(ImGuiKey_PageUp)) db_row_ = db_row_ > 20 ? db_row_ - 20 : 0;
            if (!linkCardTakesKeys() && !huntTakesEnter() && ImGui::IsKeyPressed(ImGuiKey_Enter, false)) open = true;
        }
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(ids.size()));
        clipper.IncludeItemByIndex(static_cast<int>(db_row_));
        while (clipper.Step()) {
            for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
                const auto id  = ids[static_cast<std::size_t>(r)];
                const auto row = snap->row(id);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(r);
                const bool chosen = static_cast<std::size_t>(r) == db_row_;
                // A game chosen (#156) in the accent's tint; a deleted one greyed.
                const bool marked = std::binary_search(db_chosen_.begin(), db_chosen_.end(), id);
                const bool gone   = snap->deleted(id);
                if (marked) {
                    auto tint = ImGui::ColorConvertU32ToFloat4(ui::ACCENT);
                    tint.w    = 0.35f;
                    ImGui::PushStyleColor(ImGuiCol_Header, tint);
                }
                if (ImGui::Selectable(ui::exactCount(id + 1).c_str(), chosen || marked,
                                      ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                    const auto& io = ImGui::GetIO();
                    chooseInList(ids, static_cast<std::size_t>(r), io.KeyCtrl, io.KeyShift);
                    db_row_ = static_cast<std::size_t>(r);
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) open = true;
                }
                // The right click on a game: studied as a course on the Board (#130).
                if (ImGui::BeginPopupContextItem("##game_course")) {
                    ImGui::TextDisabled("%s", trf("Game {}", ui::exactCount(id + 1)).c_str());
                    if (ImGui::MenuItem(TR("Study as a course"))) studyListedGameAsCourse(db_view_->snapshot, id);
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("%s", TR("The game on the Board, stopping at the annotator's moments to ask "
                                                   "“What would you play?”"));
                    ImGui::EndPopup();
                }
                if (marked) ImGui::PopStyleColor();
                if (gone) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                // Its marks (#161): a dot each, their names under the mouse.
                if (ImGui::TableNextColumn()) {
                    if (const auto marks = study::gameMarks(*snap, id)) {
                        const auto at = ImGui::GetCursorScreenPos();
                        const float r = px(3.5f), line = ImGui::GetTextLineHeight();
                        float x = at.x + r;
                        std::string names;
                        for (std::size_t m = 0; m < study::MARK_COUNT; ++m) {
                            if (!(marks & (1u << m))) continue;
                            if (x < at.x + ImGui::GetContentRegionAvail().x - r)
                                ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(x, at.y + line / 2), r,
                                                                            markColour(m));
                            x += r * 2.6f;
                            names += (names.empty() ? "" : ", ") + std::string(markName(m));
                        }
                        ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, line));
                        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem))
                            ImGui::SetTooltip("%s", names.c_str());
                    }
                }
                if (chosen && (ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_UpArrow) ||
                               ImGui::IsKeyPressed(ImGuiKey_PageDown) || ImGui::IsKeyPressed(ImGuiKey_PageUp)))
                    ImGui::SetScrollHereY();
                ImGui::PopID();
                const auto text = [](std::string_view v) {
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(v.data(), v.data() + v.size());
                };
                // A player's name as the table of names gives it (M13, board 1): their FIDE card under the mouse once
                // known, asked by a right click (#57); the spelling of the game said when it differs.
                const auto ids    = snap->rowIds(id);
                const auto player = [&](std::string_view name, bool white) {
                    const auto shown_id = white ? ids.white : ids.black;
                    const auto* known   = snap->players()->of(shown_id);
                    if (known && !known->name.empty()) name = known->name;
                    text(name);
                    if (name.empty()) return;
                    // Over the row's selectable, which spans the columns: its hover allowed. The right button: their
                    // dossier (#90) or their FIDE card (#57).
                    constexpr auto over = ImGuiHoveredFlags_AllowWhenOverlappedByItem;
                    if (ImGui::IsItemHovered(over) && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                        int64_t fide = 0;
                        for (const auto& [tag, value] : snap->game(id).tags)
                            if (tag == (white ? "WhiteFideId" : "BlackFideId")) fide = std::atoll(value.c_str());
                        db_name_menu_      = NameMenu{std::string(name), fide, shown_id, db_view_->snapshot};
                        db_name_menu_open_ = true;
                    }
                    if (!ImGui::IsItemHovered(over | ImGuiHoveredFlags_DelayNormal)) return;
                    if (known && (known->fide || snap->name(shown_id) != known->name)) {
                        ImGui::BeginTooltip();
                        ImGui::TextUnformatted(known->name.c_str());
                        if (known->fide) {
                            std::string line = known->federation;
                            if (!known->title.empty()) line += " · " + known->title;
                            if (known->born) line += " · " + trf("born {}", known->born);
                            if (known->standard) line += " · " + trf("standard {}", known->standard);
                            if (known->rapid) line += " · " + trf("rapid {}", known->rapid);
                            if (known->blitz) line += " · " + trf("blitz {}", known->blitz);
                            ImGui::TextDisabled("%s", line.c_str());
                            ImGui::TextDisabled("%s", trf("FIDE id {}", known->fide).c_str());
                        }
                        const auto written = snap->name(shown_id);
                        if (written != known->name)
                            ImGui::TextDisabled("%s", trf("Written “{}” in this game.", written).c_str());
                        ImGui::EndTooltip();
                        return;  // the table's card: no need of Lichess's
                    }
                    if (const auto* card = fideCards().byName(name)) {
                        ImGui::BeginTooltip();
                        drawFideCard(*card);
                        ImGui::EndTooltip();
                    } else {
                        ImGui::SetTooltip("%s", TR("A right click: their dossier, or their FIDE card asked of Lichess "
                                                   "(the name only, without an account)."));
                    }
                };
                player(row.white, true);
                ImGui::TableNextColumn();
                if (row.white_elo) ImGui::Text("%u", row.white_elo);
                player(row.black, false);
                ImGui::TableNextColumn();
                if (row.black_elo) ImGui::Text("%u", row.black_elo);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(row.result == '1'   ? "1-0"
                                       : row.result == '0' ? "0-1"
                                       : row.result == '=' ? "½-½"
                                                           : "*");
                if (found) {
                    ImGui::TableNextColumn();
                    const auto it =
                        std::lower_bound(found->begin(), found->end(), id,
                                         [](const study::SearchHit& h, study::GameId g) { return h.id < g; });
                    if (it != found->end() && it->id == id) {
                        // A move wider than its cell ends in "…", whole under the mouse.
                        const auto move   = foundMove(db_view_->snapshot, id, it->ply);
                        const float room  = ImGui::GetContentRegionAvail().x;
                        std::string shown = move;
                        while (!shown.empty() && ImGui::CalcTextSize((shown + "…").c_str()).x > room &&
                               ImGui::CalcTextSize(move.c_str()).x > room) {
                            while (!shown.empty() && (static_cast<unsigned char>(shown.back()) & 0xC0) == 0x80)
                                shown.pop_back();
                            if (!shown.empty()) shown.pop_back();
                        }
                        if (shown != move) shown += "…";
                        ImGui::TextUnformatted(shown.c_str());
                        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem))
                            ImGui::SetTooltip("%s\n%s", move.c_str(),
                                              TR("The position found: the game opens at this move."));
                    }
                }
                ImGui::TableNextColumn();
                if (row.eco) ImGui::TextUnformatted(study::ecoText(row.eco).c_str());
                ImGui::TableNextColumn();
                ImGui::Text("%u", (row.plies + 1) / 2);
                ImGui::TableNextColumn();
                if (row.date) ImGui::TextUnformatted(study::dateText(row.date).c_str());
                if (gone)
                    text(trf("deleted · {}", row.event));
                else
                    text(row.event);
                // The columns shown on demand (#158).
                if (ImGui::TableNextColumn())
                    ImGui::TextUnformatted(row.site.data(), row.site.data() + row.site.size());
                if (ImGui::TableNextColumn())
                    ImGui::TextUnformatted(row.round.data(), row.round.data() + row.round.size());
                if (ImGui::TableNextColumn())
                    ImGui::TextUnformatted(row.annotator.data(), row.annotator.data() + row.annotator.size());
                if (ImGui::TableNextColumn() && row.eco) {
                    const auto& names = dossierOpenings();
                    if (const auto i = names.shortest(study::ecoText(row.eco)))
                        ImGui::TextUnformatted(names[*i].name.c_str());
                }
                if (ImGui::TableNextColumn())
                    ImGui::TextUnformatted(row.time_control.data(), row.time_control.data() + row.time_control.size());
                if (ImGui::TableNextColumn() && (row.flags & study::GAME_ANNOTATED)) {
                    const auto at = ImGui::GetCursorScreenPos();
                    ImGui::GetWindowDrawList()->AddCircleFilled(
                        ImVec2(at.x + px(5), at.y + ImGui::GetTextLineHeight() / 2), px(3.5f), ui::ACCENT);
                    ImGui::Dummy(ImVec2(px(12), ImGui::GetTextLineHeight()));
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem))
                        ImGui::SetTooltip("%s", TR("Comments, symbols or variations"));
                }
                if (ImGui::TableNextColumn() && row.white_elo && row.black_elo)
                    ImGui::Text("%u", (row.white_elo + row.black_elo) / 2u);
                if (ImGui::TableNextColumn()) ImGui::Text("%d", study::interestOf(snapshot->numbers(id)));
                if (ImGui::TableNextColumn()) {
                    const auto& found = strikingOf(s.entries()[index].folder.string());
                    if (const auto it = found.find(id); it != found.end())
                        ImGui::TextUnformatted(fmt::format("{} · {}", it->second.score, it->second.move).c_str());
                }
                if (ImGui::TableNextColumn()) {
                    if (const auto v = study::gameVariant(row.flags); v != study::Variant::Standard) {
                        ImGui::TextUnformatted(variantLabel(v).c_str());
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("%s", trf("Lichess: {}", std::string(study::variantName(v))).c_str());
                    } else if (study::variantGame(row.flags)) {
                        ImGui::TextDisabled("?");  // a variant of a later version's
                    }
                }
                if (ImGui::TableNextColumn()) {
                    const auto names = gameThemeNames(*snap, id, themes_words);
                    ImGui::TextUnformatted(names.c_str());
                    if (!names.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", names.c_str());
                }
                if (gone) ImGui::PopStyleColor();
            }
        }
        ImGui::EndTable();
    }
    ImGui::SameLine(0, px(14));

    // The game chosen: its players, its moves, Open; or the search panel.
    ImGui::BeginChild("##db_preview", ImVec2(0, below > 0 ? -below : 0), ImGuiChildFlags_Borders);
    if (db_search_open_) {
        ui::TopicRegion topic(guide::topics::Searching);
        drawSearchPanel(snapshot);
    } else if (!ids.empty()) {
        const auto id    = ids[db_row_];
        const auto row   = snap->row(id);
        const auto names = snap->rowIds(id);
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(
            fmt::format("{} – {}", snap->shownName(names.white), snap->shownName(names.black)).c_str());
        // Their FIDE cards: the table of names' (M13, board 1), else known or asked for by a click (#57).
        for (const bool white : {true, false}) {
            const std::string name(snap->shownName(white ? names.white : names.black));
            if (name.empty() || name == "?") continue;
            ImGui::PushID(white ? "fide_white" : "fide_black");
            if (const auto* known = snap->players()->of(white ? names.white : names.black); known && known->fide) {
                std::string line =
                    (known->title.empty() ? "" : known->title + " ") + known->name + " · " + known->federation;
                if (known->standard) line += " · " + std::to_string(known->standard);
                ImGui::TextDisabled("%s", line.c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s",
                                      trf("From FIDE's list of {} (FIDE id {}), kept in the database's table of names.",
                                          fide::monthText(known->list), known->fide)
                                          .c_str());
            } else if (const auto* card = fideCards().byName(name)) {
                const auto line =
                    fmt::format("{}{} · {} · {}", card->title.empty() ? "" : card->title + " ", card->name,
                                card->federation, card->standard > 0 ? std::to_string(card->standard) : "–");
                ImGui::TextDisabled("%s", line.c_str());
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    drawFideCard(*card);
                    ImGui::EndTooltip();
                }
            } else if (ImGui::SmallButton(trf("FIDE card of {}", name).c_str())) {
                int64_t fide = 0;
                for (const auto& [tag, value] : snap->game(id).tags)
                    if (tag == (white ? "WhiteFideId" : "BlackFideId")) fide = std::atoll(value.c_str());
                askFideCard(name, fide);
            }
            ImGui::PopID();
        }
        // Their dossiers (#90).
        for (const bool white : {true, false}) {
            const auto name_id = white ? names.white : names.black;
            const std::string name(snap->shownName(name_id));
            if (name.empty() || study::anonymousName(name)) continue;
            const auto label = trf("Dossier of {}", name);
            if (!white) ui::sameLineOrWrap(label.c_str());
            if (ImGui::SmallButton(fmt::format("{}##dossier_{}", label, white ? 'w' : 'b').c_str()))
                openDossierOf(*snap, name_id);
        }
        std::string where(row.event);
        const auto add = [&](const std::string& part) {
            if (part.empty()) return;
            where += where.empty() ? part : " · " + part;
        };
        if (row.date) add(study::dateText(row.date));
        add(row.result == '1' ? "1-0" : row.result == '0' ? "0-1" : row.result == '=' ? "½-½" : "*");
        if (row.eco) add(study::ecoText(row.eco));
        if (study::lichessVariant(study::gameVariant(row.flags)))
            add(variantLabel(study::gameVariant(row.flags)));  // its rules (#215)
        ImGui::TextDisabled("%s", where.c_str());
        // Its themes (#162).
        if (const auto themes = gameThemeNames(*snap, id, themes_words); !themes.empty())
            ImGui::TextDisabled("%s", trf("Themes: {}", themes).c_str());
        // Its marks and its critical positions (#161).
        if (const auto marks = study::gameMarks(*snap, id)) {
            std::string names;
            for (std::size_t m = 0; m < study::MARK_COUNT; ++m)
                if (marks & (1u << m)) names += (names.empty() ? "" : " · ") + std::string(markName(m));
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(markColour(std::countr_zero(marks))), "%s",
                               names.c_str());
        }
        if (row.flags & study::GAME_ANNOTATED) {
            if (const auto crit = criticalPositions(*snap, id); !crit.empty())
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                   trf("Critical position: {}", crit).c_str());
        }
        // Its moves, as the PGN gives them (the first ones).
        auto pgn         = study::importedPgn(snap->game(id));
        const auto moves = pgn.find("\n\n");
        auto text        = moves == std::string::npos ? pgn : pgn.substr(moves + 2);
        if (text.size() > 600) text = text.substr(0, text.rfind(' ', 600)) + " …";
        ImGui::Dummy(ImVec2(0, px(4)));
        ImGui::TextUnformatted(text.c_str());
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, px(8)));
        if (ui::iconButton("db_open_game", ui::Icon::Board, TR("Open"))) open = true;
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", TR("Enter"));
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("↑ ↓ go through the list · Enter opens · a click on a heading sorts"));
        ImGui::PopTextWrapPos();
    } else if (!db_view_job_) {
        ImGui::TextDisabled("%s", TR("No game matches."));
    }
    ImGui::EndChild();
    drawHuntPanel();  // the exercises drawn from these games (#212)
    drawFidePopup();  // a FIDE card asked for (#57)
    // The right button on a name: their dossier (#90), their FIDE card (#57).
    if (std::exchange(db_name_menu_open_, false)) ImGui::OpenPopup("##db_name_menu");
    if (ImGui::BeginPopup("##db_name_menu")) {
        if (db_name_menu_) {
            const auto m = *db_name_menu_;
            if (ImGui::Selectable(trf("Dossier of {}", m.name).c_str()) && m.snapshot) {
                ImGui::CloseCurrentPopup();
                openDossierOf(*m.snapshot, m.name_id);
            }
            if (ImGui::Selectable(trf("FIDE card of {}", m.name).c_str())) {
                ImGui::CloseCurrentPopup();
                askFideCard(m.name, m.fide);
            }
        }
        ImGui::EndPopup();
    }
    if (open && db_row_ < ids.size() && snap->deleted(ids[db_row_])) {
        deleteListGames(index, {ids[db_row_]}, false);  // a deleted game brought back (#156)
        open = false;
    }
    if (open) openListedGame(db_row_);
}

study::Filter App::listFilter() const {
    auto f         = quickFilter(db_filter_.data());
    f.with_deleted = db_show_deleted_;  // #156
    addHeaderCriteria(f, db_search_, ownThemeIds());
    return f;
}

namespace {

std::string searchTime(double ms) {
    return ms < 1000 ? fmt::format("{} ms", static_cast<int>(std::lround(ms))) : fmt::format("{:.1f} s", ms / 1000);
}

}  // namespace

std::optional<study::MaterialQuery> App::materialQuery() const { return materialQueryOf(db_search_); }

std::optional<study::PatternQuery> App::patternQuery() const { return patternQueryOf(db_search_); }

std::unique_ptr<study::Search> App::startSearch(std::shared_ptr<const study::Snapshot> snapshot,
                                                study::SearchQuery query, const study::Search* resume) {
    // Started from a thread in the background: its threads run at the lowest priority, beside the tournaments (R6).
    std::unique_ptr<study::Search> search;
    std::thread([&] {
        study::enterBackground();
        search = std::make_unique<study::Search>(std::move(snapshot), std::move(query), 0, resume);
    }).join();
    return search;
}

void App::pollSearches(const std::shared_ptr<const study::Snapshot>& snapshot, const std::string& folder) {
    const double now = ImGui::GetTime();
    const auto poll  = [&](SearchJob& job, std::string of, std::optional<study::SearchQuery> query) {
        if (of != job.of) {
            job.search.reset();  // cancelled, its threads joined
            job.cancelled.reset();
            job.ready = false;
            job.ids.clear();
            job.hits       = std::make_shared<std::vector<study::SearchHit>>();  // a board's list keeps the old ones
            job.next_part  = 0;
            job.stats      = {};
            job.searched   = 0;
            job.broad_kept = false;
            job.of         = std::move(of);
            if (query && !job.of.empty()) job.search = startSearch(snapshot, std::move(*query));
        }
        if (!job.search || job.ready) return;
        // Its games as they come, a few times a second: the first ones in the list already (R18).
        const bool done = job.search->done();
        if (!done && now - job.read_at < 0.3) return;
        job.read_at       = now;
        const auto before = job.hits->size();
        job.search->hitsFrom(job.next_part, *job.hits);
        for (std::size_t i = before; i < job.hits->size(); ++i) job.ids.push_back((*job.hits)[i].id);
        job.stats = job.search->stats();
        if (done && job.search->error()) {
            // A search that failed stops as a cancelled one does, what it found kept for "Resume"; why, in the log.
            Console::instance().add(trf("The search stopped: {}", storeErrorText(job.search->error())), true);
            job.searched  = job.search->searched();
            job.cancelled = std::move(job.search);
            return;
        }
        if (done && !job.search->cancelled()) {
            job.ms    = job.search->elapsedMs();
            job.ready = true;
        }
    };
    // While the database is imported into, a search keeps the games of when it started, made again at the end.
    auto& shelf_ = shelf();
    const bool importing =
        shelf_.import() && db_selected_ >= 0 && shelf_.import()->index == static_cast<std::size_t>(db_selected_);
    const auto base =
        fmt::format("{}|{}", folder, importing ? std::string("importing") : std::to_string(snapshot->generation()));
    // The Board page's position: shown by its tab, or in the filter.
    std::optional<study::SearchQuery> position;
    std::string position_of;
    if (db_search_.position || (db_search_open_ && search_tab_ == TabPosition)) {
        study::ScanBoard board;
        // Not a variant's position (#215): the searches are chess's.
        const auto fen = !db_search_.position_fen.empty() ? db_search_.position_fen
                         : board_.variantGame()           ? std::string()
                                                          : boardFen();
        if (!fen.empty() && board.setFen(fen, board_.chess960)) {
            const auto range = searchRange(false);
            position         = study::PositionQuery{board, range};
            position_of      = base + "|" + fen + fmt::format("|{}-{}{}", range.from, range.to, range.variations);
        }
    }
    poll(db_position_job_, position_of, std::move(position));
    std::string material_of;
    const auto material = materialQuery();
    if (material) {
        material_of = base + fmt::format("|{}|", material->plies);
        for (std::size_t i = 0; i < 10; ++i) material_of += fmt::format("{}-{},", material->low[i], material->high[i]);
    }
    poll(db_material_job_, material_of, material ? std::optional<study::SearchQuery>(*material) : std::nullopt);
    // The pattern: the language's when it says more than the men on squares, else the men alone (preview 1's search);
    // nothing when two of its conditions cannot both hold.
    std::string pattern_of;
    std::optional<study::SearchQuery> pattern;
    const auto full     = fullPattern(db_search_);
    const auto& l       = db_search_.language;
    const bool language = !(l.variables.empty() && l.conditions.empty() && l.line.empty());
    if (!study::contradiction(full)) {
        if (language) {
            pattern_of = base + "|L|" + study::writePattern(full);
            if (pattern_of != db_pattern_job_.of) pattern = languageQuery();  // its matcher made once
        } else if (auto men = patternQuery()) {
            men->range = searchRange(true);  // between two moves, in the variations (#167)
            pattern    = *men;
            pattern_of = base + fmt::format("|M|{}{}|{}-{}{}|", db_search_.only_pawns[0], db_search_.only_pawns[1],
                                            men->range.from, men->range.to, men->range.variations);
            for (const auto v : db_search_.pattern) pattern_of += fmt::format("{},", v);
        }
    }
    poll(db_pattern_job_, pattern_of, std::move(pattern));
    // A man's route, once it has a move.
    std::string route_of;
    const auto route = routeQuery();
    if (route) {
        const auto& r = db_search_.route;
        route_of      = base + fmt::format("|R|{}{}|{}{}{}|", r.side, r.kind, r.others_between, r.same_man, r.within);
        for (const auto sq : r.squares) route_of += fmt::format("{},", sq);
        if (r.from_board) route_of += "|" + (r.board_fen.empty() ? boardFen() : r.board_fen);
    }
    poll(db_route_job_, route_of, route ? std::optional<study::SearchQuery>(*route) : std::nullopt);
    // The structure, when its tab shows or the filter has it.
    std::string structure_of;
    std::optional<study::StructureQuery> structure;
    if (db_search_.structure.set || (db_search_open_ && search_tab_ == TabStructure)) structure = structureQuery();
    if (structure)
        structure_of = base + fmt::format("|S|{:x},{:x}|{}{}{}{}|{}", structure->pawns[0], structure->pawns[1],
                                          structure->distance, structure->both_sides, structure->side,
                                          structure->reversed, structure->plies);
    poll(db_structure_job_, structure_of, structure ? std::optional<study::SearchQuery>(*structure) : std::nullopt);
    // The comments' words and what a game holds (#167).
    std::string text_of;
    const auto text = textQuery();
    if (text) {
        text_of = base + fmt::format("|T|{}|{}{}{}{}|{}", fmt::join(text->words, " "), text->any, text->whole,
                                     text->comments, text->variations, text->nag);
    }
    poll(db_text_job_, text_of, text ? std::optional<study::SearchQuery>(*text) : std::nullopt);
    // The final material (#167).
    const auto end = endQuery();
    poll(db_end_job_, end ? base + fmt::format("|E|{}", db_search_.more.end) : std::string(), end);
    // The character (#168), when its tab shows or the filter has it.
    std::string character_of;
    std::optional<study::SearchQuery> character;
    const auto& c = db_search_.character;
    if (c.set || (db_search_open_ && search_tab_ == TabCharacter)) {
        const auto q = characterQuery();
        character    = q;
        character_of =
            base + fmt::format("|C|{}{}{}|{}{}{}{}{}{}|{}|{}|{}", c.wings, c.centre, c.side, c.doubled, c.isolated,
                               c.iqp, c.passed, c.queen_majority, c.king_majority, c.bishops, c.when, q.ply);
        // A character that asks nothing finds every game: no search.
        const bool nothing = q.wings == study::CharacterQuery::Wings::Any &&
                             q.centre == study::CharacterQuery::Centre::Any && !c.doubled && !c.isolated && !c.iqp &&
                             !c.passed && !c.queen_majority && !c.king_majority &&
                             q.bishops == study::CharacterQuery::Bishops::Any;
        if (nothing) {
            character.reset();
            character_of.clear();
        }
    }
    poll(db_character_job_, character_of, std::move(character));
}

std::optional<study::TextQuery> App::textQuery() const { return textQueryOf(db_search_); }

std::optional<study::SearchQuery> App::endQuery() const { return endQueryOf(db_search_); }

study::CharacterQuery App::characterQuery() const { return characterQueryOf(db_search_); }

study::PlyRange App::searchRange(bool pattern) const {
    const auto& o = db_search_.more;
    study::PlyRange r;
    const int from = std::atoi((pattern ? o.pattern_from : o.position_from).data());
    const int to   = std::atoi((pattern ? o.pattern_to : o.position_to).data());
    // Move N: from the position before White's Nth move to the one after Black's.
    if (from > 0) r.from = static_cast<uint32_t>(2 * (from - 1));
    if (to > 0) r.to = static_cast<uint32_t>(2 * to);
    r.variations = pattern ? o.pattern_variations : o.position_variations;
    return r;
}

void App::drawSearchPanel(const std::shared_ptr<const study::Snapshot>& snapshot) {
    (void)snapshot;
    auto& p = db_search_;
    const auto& entries = shelf().entries();
    const auto name =
        db_selected_ >= 0 && static_cast<std::size_t>(db_selected_) < entries.size() ? entries[db_selected_].name : "";
    ImGui::TextUnformatted(trf("Search in “{}”", name).c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Esc"));
    ImGui::TextDisabled("%s", TR("the list follows it as it goes"));
    // The searches kept (M1, board 6): a click sets their criteria; the right button renames or deletes one.
    if (!kept_searches_.empty()) {
        ImGui::Spacing();
        ImGui::TextUnformatted(TR("Kept searches"));
        std::optional<std::size_t> apply, remove;
        for (std::size_t i = 0; i < kept_searches_.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            auto& k = kept_searches_[i];
            if (static_cast<int>(i) == kept_renaming_) {
                ImGui::SetNextItemWidth(px(220));
                if (ImGui::IsWindowAppearing() || !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
                const bool done = ImGui::InputText("##kept_rename", kept_rename_.data(), kept_rename_.size(),
                                                   ImGuiInputTextFlags_EnterReturnsTrue);
                if (done && kept_rename_[0]) {
                    k.name = kept_rename_.data();
                    saveKeptSearches();
                }
                if (done || ImGui::IsKeyPressed(ImGuiKey_Escape)) kept_renaming_ = -1;
            } else {
                const float w = ImGui::CalcTextSize(k.name.c_str()).x + ImGui::GetStyle().FramePadding.x * 2;
                if (i > 0) ui::sameLineOrWrap(w, px(4));
                if (ImGui::SmallButton(k.name.c_str())) apply = i;
                if (ImGui::BeginPopupContextItem("##kept_menu")) {
                    if (ImGui::MenuItem(TR("Rename"))) {
                        kept_renaming_ = static_cast<int>(i);
                        kept_rename_.fill(0);
                        std::snprintf(kept_rename_.data(), kept_rename_.size(), "%s", k.name.c_str());
                    }
                    if (ImGui::MenuItem(TR("Delete"))) remove = i;
                    ImGui::EndPopup();
                }
            }
            ImGui::PopID();
        }
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("A click sets its criteria · the right button: rename, delete · in Ctrl+K too"));
        ImGui::PopTextWrapPos();
        if (apply) applyKeptSearch(*apply);
        if (remove) {
            kept_searches_.erase(kept_searches_.begin() + static_cast<std::ptrdiff_t>(*remove));
            saveKeptSearches();
        }
    }
    // The tabs of the mockups: the headers, the Board page's position, a material, a pattern (M1), a man's route and
    // a pawn structure (M13, board 2). Ctrl+Page Down and Ctrl+Page Up go from one to the next; Alt+T shows the
    // pattern's text.
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_PageDown)) search_select_ = (search_tab_ + 1) % SearchTabs;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_PageUp))
        search_select_ = (search_tab_ + SearchTabs - 1) % SearchTabs;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_T)) {
        pattern_text_open_ = search_tab_ != TabPattern || !pattern_text_open_;
        search_select_     = TabPattern;
    }
    const char* tabs[] = {TR("Headers"),   TR("Position"),  TR("Material"), TR("Pattern"),
                          TR("Manoeuvre"), TR("Structure"), TR("Character")};
    if (ImGui::BeginTabBar("##search_tabs")) {
        for (int i = 0; i < SearchTabs; ++i) {
            const auto flags = search_select_ == i ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            if (ImGui::BeginTabItem(tabs[i], nullptr, flags)) {
                search_tab_ = i;
                ImGui::EndTabItem();
            }
        }
        search_select_ = -1;
        ImGui::EndTabBar();
    }
    const float label_w = px(96);
    const auto label    = [&](const char* text) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(text);
        ImGui::SameLine(label_w);
    };
    // A small button on the line of the one before when it fits there.
    const auto flow = [](const char* label) {
        const auto& style = ImGui::GetStyle();
        const float w     = ImGui::CalcTextSize(label).x + style.FramePadding.x * 2;
        const float x     = ImGui::GetItemRectMax().x + style.ItemSpacing.x;
        if (x + w <= ImGui::GetWindowPos().x + ImGui::GetContentRegionMax().x) ImGui::SameLine();
    };
    // How far a search went, or what it found.
    const auto status = [&](const SearchJob& job, const char* empty, const char* how) {
        ImGui::PushTextWrapPos();
        if (job.of.empty()) {
            ImGui::TextDisabled("%s", empty);
        } else if (!job.ready && job.search) {
            const auto total = std::max<uint64_t>(1, job.search->total());
            ImGui::ProgressBar(static_cast<float>(job.search->searched()) / static_cast<float>(total), ImVec2(-1, 0));
        } else {
            ImGui::TextUnformatted(trn("{} game", "{} games",
                                       static_cast<int>(std::min<std::size_t>(job.ids.size(), 1000000000)),
                                       ui::exactCount(job.ids.size()))
                                       .c_str());
            ImGui::SameLine(0, px(4));
            ImGui::TextDisabled("· %s%s", searchTime(job.ms).c_str(), how);
        }
        ImGui::PopTextWrapPos();
    };

    if (search_tab_ == 0) {
        const auto field = [&](const char* text, const char* id, std::array<char, 64>& buffer) {
            label(text);
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText(id, buffer.data(), buffer.size());
        };
        field(TR("Player"), "##s_player", p.player);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
        ImGui::SetNextItemWidth(-1);
        const char* sides[] = {TR("Either colour"), TR("White"), TR("Black")};
        for (int i = 0; i < 3; ++i) {
            if (i > 0) ImGui::SameLine(0, px(2));
            if (ImGui::RadioButton(sides[i], p.side == i)) p.side = i;
        }
        field(TR("Opponent"), "##s_opponent", p.opponent);
        field(TR("Event"), "##s_event", p.event);
        label(TR("Years"));
        ImGui::SetNextItemWidth(px(60));
        ImGui::InputText("##s_from", p.year_from.data(), p.year_from.size(), ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine();
        ImGui::TextUnformatted("–");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(60));
        ImGui::InputText("##s_to", p.year_to.data(), p.year_to.size(), ImGuiInputTextFlags_CharsDecimal);
        label(TR("ECO code"));
        ImGui::SetNextItemWidth(px(52));
        ImGui::InputText("##s_eco_from", p.eco_from.data(), p.eco_from.size(), ImGuiInputTextFlags_CharsUppercase);
        ImGui::SameLine();
        ImGui::TextUnformatted("–");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(52));
        ImGui::InputText("##s_eco_to", p.eco_to.data(), p.eco_to.size(), ImGuiInputTextFlags_CharsUppercase);
        label(TR("Elo"));
        ImGui::SetNextItemWidth(px(60));
        ImGui::InputText("##s_elo", p.elo_min.data(), p.elo_min.size(), ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("at least, both players"));
        label(TR("Result"));
        const char* results[] = {TR("All"), "1-0", "½-½", "0-1"};
        const char values[]   = {0, '1', '=', '0'};
        const int result      = static_cast<int>(std::find(std::begin(values), std::end(values), p.result) - values);
        for (int i = 0; i < 4; ++i) {
            if (i > 0) ImGui::SameLine(0, px(2));
            if (ImGui::RadioButton(results[i], result == i)) p.result = values[i];
        }
        // A theme (#162): found by the program, or one of the user's in this database; how the side that had it did.
        label(TR("Game theme"));
        {
            const auto found = study::themeOfKey(p.more.theme);
            const study::OwnThemes* own =
                db_view_ && db_view_->snapshot ? db_view_->snapshot->ownThemes().get() : nullptr;
            std::string shown = TR("Any");
            if (found)
                shown = themeName(*found);
            else if (p.more.theme.rfind("own:", 0) == 0)
                if (const auto* t =
                        own ? own->find(static_cast<uint32_t>(std::atoi(p.more.theme.c_str() + 4))) : nullptr)
                    shown = own->path(t->id);
            ImGui::SetNextItemWidth(px(220));
            if (ImGui::BeginCombo("##s_theme", shown.c_str(), ImGuiComboFlags_HeightLarge)) {
                if (ImGui::Selectable(TR("Any"), p.more.theme.empty())) p.more.theme.clear();
                for (std::size_t g = 0; g < study::THEME_GROUP_COUNT; ++g) {
                    ImGui::SeparatorText(themeGroupName(static_cast<study::ThemeGroup>(g)));
                    for (std::size_t t = 0; t < study::THEME_COUNT; ++t) {
                        const auto theme = static_cast<study::Theme>(t);
                        if (study::themeGroup(theme) != static_cast<study::ThemeGroup>(g)) continue;
                        if (ImGui::Selectable(themeName(theme), found == theme))
                            p.more.theme = std::string(study::themeKey(theme));
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", themeRule(theme));
                    }
                }
                if (own && !own->empty()) {
                    ImGui::SeparatorText(TR("Your themes"));
                    for (const auto& t : own->themes) {
                        const auto key = fmt::format("own:{}", t.id);
                        if (ImGui::Selectable(fmt::format("{}##own{}", own->path(t.id), t.id).c_str(),
                                              p.more.theme == key))
                            p.more.theme = key;
                    }
                }
                ImGui::EndCombo();
            }
            ui::topic(guide::topics::GameThemes);
            const bool sided = found && study::themeSided(*found);
            // How the side that had it did, on the line under it (a theme of a side only).
            if (sided) {
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
                ImGui::BeginGroup();
                const char* outcomes[] = {TR("either way"), TR("the side that had it won"),
                                          TR("the side that had it lost")};
                for (int i = 0; i < 3; ++i) {
                    if (i > 0) ui::sameLineOrWrap(ImGui::CalcTextSize(outcomes[i]).x + ImGui::GetFrameHeight() + px(8));
                    if (ImGui::RadioButton(outcomes[i], p.more.theme_outcome == i)) p.more.theme_outcome = i;
                }
                ImGui::EndGroup();
            }
            if (!sided) p.more.theme_outcome = 0;
        }
        drawHeadersMore(label_w);  // #167
        // The games of one rules (#215): standard chess, Chess960 or one of Lichess's variants.
        label(TR("Variant"));
        {
            const auto name = [](int v) {
                return v < 0 ? std::string(TR("Any")) : variantLabel(static_cast<study::Variant>(v));
            };
            ImGui::SetNextItemWidth(px(180));
            if (ImGui::BeginCombo("##db_variant", name(p.variant).c_str())) {
                for (int v = -1; v < study::VARIANT_COUNT; ++v)
                    if (ImGui::Selectable(name(v).c_str(), p.variant == v)) p.variant = v;
                ImGui::EndCombo();
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("The games of these rules only: standard chess, Chess960, or one of "
                                           "Lichess's variants (its Variant tag)."));
            ui::topic(guide::topics::Variants);
        }
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
        ImGui::Checkbox(TR("Damaged games only"), &p.damaged);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s",
                              TR("Games a move of which could not be read: kept up to it, their text as it was."));
    } else if (search_tab_ == 1) {
        // The Board page's position: the games that reach it, found in the background.
        const float size = std::min(px(200), ImGui::GetContentRegionAvail().x * 0.5f);
        BoardDecor decor;
        decor.eval_white = -1.0f;
        decor.flipped    = board_.flip;
        chess::Board kept;
        kept.set960(board_.chess960);
        const bool from_kept = !p.position_fen.empty() && kept.setFen(p.position_fen);
        if (!from_kept && board_.variantGame()) {  // a variant's game on the Board (#215)
            ImGui::PushTextWrapPos();
            ImGui::TextDisabled("%s", variantOffText(board_.variant, VariantOff::Tree).c_str());
            ImGui::PopTextWrapPos();
            return;
        }
        drawBoard(atlas_, from_kept ? kept : boardAt(board_.game, board_.chess960, board_.ply), size, decor);
        ImGui::SameLine(0, px(10));
        ImGui::BeginGroup();
        if (from_kept) {
            ImGui::TextUnformatted(TR("The kept search's position"));
            if (ImGui::Button(TR("The Board page's position instead"))) p.position_fen.clear();
            ImGui::EndGroup();
            status(db_position_job_, TR("The position cannot be searched."), "");
        }
        if (!from_kept) {
            ImGui::TextUnformatted(TR("The Board page's position"));
            ImGui::PushTextWrapPos();
            const auto mover = boardAt(board_.game, board_.chess960, board_.ply).sideToMove() == chess::Color::WHITE
                                   ? TR("White to move")
                                   : TR("Black to move");
            const auto shown = board_.ply > 0 ? trf("After {}, {}.", boardMoveLabel(board_.ply), mover)
                                              : trf("The start position, {}.", mover);
            ImGui::TextDisabled("%s", shown.c_str());
            ImGui::PopTextWrapPos();
            if (ImGui::Button(TR("Set up the pieces…"))) {
                page_ = Page::Board;
                openPositionEditor();
            }
            ImGui::EndGroup();
            status(db_position_job_, TR("The position cannot be searched."), "");
        }
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("The games that cannot reach it (their pawns, their material) are left out "
                                     "without being replayed."));
        ImGui::PopTextWrapPos();
        // Between two moves, and in the variations (#167).
        drawRangeRow("position", p.more.position_from, p.more.position_to, p.more.position_variations);
        if (ImGui::Button(p.position ? TR("Take out of the filter") : TR("Add to the filter")))
            p.position = !p.position;
    } else if (search_tab_ == 2) {
        // A material, for some plies in a row: presets, or the counts typed.
        struct Preset {
            const char* name;
            std::array<const char*, 10> cells;
        };
        const Preset presets[] = {
            {TR("Rook endings"), {"0-8", "0", "0", "1", "0", "0-8", "0", "0", "1", "0"}},
            {TR("No queens"), {"0-8", "0-2", "0-2", "0-2", "0", "0-8", "0-2", "0-2", "0-2", "0"}},
            {TR("Bishop pair against bishop and knight"), {"0-8", "0", "2", "0-2", "0", "0-8", "1", "1", "0-2", "0"}},
            {TR("Queen against two rooks"), {"0-8", "0-2", "0-2", "0", "1", "0-8", "0-2", "0-2", "2", "0"}},
        };
        for (std::size_t i = 0; i < std::size(presets); ++i) {
            if (i > 0) flow(presets[i].name);
            if (ImGui::SmallButton(presets[i].name))
                for (std::size_t c = 0; c < 10; ++c)
                    std::snprintf(p.material[c].data(), p.material[c].size(), "%s", presets[i].cells[c]);
        }
        const char* kinds[] = {TR("Pawns"), TR("Knights"), TR("Bishops"), TR("Rooks"), TR("Queens")};
        if (ImGui::BeginTable("##material", 3, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableSetupColumn(TR("Piece"));
            ImGui::TableSetupColumn(TR("White"));
            ImGui::TableSetupColumn(TR("Black"));
            ImGui::TableHeadersRow();
            for (std::size_t k = 0; k < 5; ++k) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(kinds[k]);
                for (std::size_t side = 0; side < 2; ++side) {
                    ImGui::TableNextColumn();
                    auto& cell     = p.material[side * 5 + k];
                    const bool bad = !readRange(cell.data());
                    if (bad) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(ui::BAD));
                    ImGui::SetNextItemWidth(-1);
                    ImGui::InputTextWithHint(fmt::format("##m{}", side * 5 + k).c_str(), TR("any"), cell.data(),
                                             cell.size());
                    if (bad) ImGui::PopStyleColor();
                }
            }
            ImGui::EndTable();
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("For"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(80));
        ImGui::InputInt("##m_plies", &p.material_plies);
        p.material_plies = std::clamp(p.material_plies, 1, 200);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("plies at least"));
        ImGui::TextDisabled("%s", TR("An exchange under way is not a material balance. A count: 2, or 0-2."));
        status(db_material_job_, TR("Any material: a preset, or the counts typed."), "");
    } else if (search_tab_ == TabPattern) {
        ui::TopicRegion topic(guide::topics::Patterns);
        drawPatternTab();
    } else if (search_tab_ == TabRoute) {
        ui::TopicRegion topic(guide::topics::Manoeuvres);
        drawRouteTab();
    } else if (search_tab_ == TabStructure) {
        ui::TopicRegion topic(guide::topics::PawnStructures);
        drawStructureTab();
    } else {
        ui::TopicRegion topic(guide::topics::Character);
        drawCharacterTab();
    }

    ImGui::Separator();
    if (ImGui::Button(TR("See in the list")) ||
        (ImGui::IsKeyPressed(ImGuiKey_Enter, false) && !ImGui::GetIO().WantTextInput)) {
        // The structure shown goes into the filter, as the route and the pattern are.
        if (search_tab_ == TabStructure) p.structure.set = true;
        if (search_tab_ == TabCharacter) p.character.set = true;
        db_search_open_ = false;
    }
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("%s", TR("Enter"));
    ImGui::SameLine();
    if (ImGui::Button(TR("Clear everything"))) {
        p = SearchFields{};
        db_filter_.fill(0);
        pattern_text_.clear();
        pattern_error_.reset();
        step_by_board_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Keep this search…"))) {
        keep_naming_ = true;
        keep_name_.fill(0);
        std::snprintf(keep_name_.data(), keep_name_.size(), "%s", keptSearchName(p).c_str());
    }
    if (keep_naming_) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Its name"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(std::max(px(160), ImGui::GetContentRegionAvail().x - px(90)));
        if (ImGui::IsWindowAppearing() || !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
        const bool enter =
            ImGui::InputText("##keep_name", keep_name_.data(), keep_name_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if ((ImGui::Button(TR("Keep")) || enter) && keep_name_[0]) {
            auto fields = p;
            // A position kept is that of the board now, not the board's later.
            if (fields.position && fields.position_fen.empty() && !board_.variantGame())  // chess's (#215)
                fields.position_fen = boardFen();
            kept_searches_.push_back({keep_name_.data(), fields});
            saveKeptSearches();
            keep_naming_ = false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) keep_naming_ = false;
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("Its criteria, not its games: on any database, its new games found next time."));
        ImGui::PopTextWrapPos();
    }
}

void App::drawChessBaseAsk() {
    if (!db_chessbase_) return;
    auto& a    = *db_chessbase_;
    auto& s    = shelf();
    bool go    = false;
    bool later = false;
    ui::beginCard("db_chessbase");
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(a.file.stem().string().c_str());
    ImGui::SameLine(0, px(10));
    // The archive's kind by its name: CBV, CBZ, 2CBV, 2CBZ; a Scid database's, ZIP or 7Z.
    auto kind = a.file.extension().string();
    if (!kind.empty()) kind.erase(0, 1);
    for (auto& c : kind) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    ImGui::TextDisabled("%s", (a.scid && a.archive ? trf("Scid database in an archive · {} · only read", kind)
                               : a.scid            ? trf("Scid database · {} · only read", a.format)
                               : a.archive         ? trf("ChessBase archive · {} · only read", kind)
                                                   : trf("ChessBase database · {} · only read", a.format))
                                  .c_str());
    ui::topic(a.scid ? guide::topics::ScidImport : guide::topics::ChessBaseImport);
    if (!a.error.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", a.error.c_str());
    } else {
        if (a.scid && !a.archive)
            ImGui::TextUnformatted(
                trn("According to its index (.{}), without opening its moves: {} game",
                    "According to its index (.{}), without opening its moves: {} games (deleted ones among them, if it "
                    "has some)",
                    static_cast<int>(std::min<uint32_t>(a.records, 1000000000)), a.format, ui::exactCount(a.records))
                    .c_str());
        else if (!a.archive)
            ImGui::TextUnformatted(
                trn("According to its header file (.cbh), without opening its moves: {} record (a game, or a text)",
                    "According to its header file (.cbh), without opening its moves: {} records (games, and texts "
                    "if it has some)",
                    static_cast<int>(std::min<uint32_t>(a.records, 1000000000)), ui::exactCount(a.records))
                    .c_str());
        else
            ImGui::TextUnformatted(TR("An archive: unpacked while it is read, its games counted as they come."));
        ImGui::Spacing();
        ImGui::TextUnformatted(TR("Comes in"));
        if (a.scid)
            ImGui::TextDisabled("%s", TR("The moves and their variations, the comments before and after the moves, the "
                                         "symbols, the coloured squares and arrows, the clocks and the engines' "
                                         "evaluations kept in comments, every tag, the flags (a ScidFlags tag)."));
        else
            ImGui::TextDisabled("%s",
                                TR("The moves and their variations, the comments before and after the moves, the "
                                   "symbols, the coloured squares and arrows, the clocks and the time spent, the "
                                   "engines' evaluations, the medals, the critical positions, the time controls."));
        ImGui::TextUnformatted(TR("Stays out, counted at the end"));
        if (a.scid)
            ImGui::TextDisabled("%s", TR("The games marked deleted."));
        else
            ImGui::TextDisabled("%s", TR("Training (questions and solutions), pictures, sounds and videos, web links, "
                                         "games quoted, pawn structures and piece paths, variation colours, the texts "
                                         "(articles)."));
        ImGui::Spacing();
        const bool new_one = a.index < 0 || a.index >= static_cast<int>(s.entries().size());
        const auto into    = new_one ? trf("Into a new database, “{}”", a.file.stem().string())
                                     : trf("Into “{}”", s.entries()[static_cast<std::size_t>(a.index)].name);
        std::string estimate;
        if (a.records > 0) {
            // About 350 bytes and 25 µs a game, as measured on large ChessBase databases; 50 µs a Scid game (#127).
            const uint32_t a_minute = a.scid ? 1'200'000 : 2'400'000;
            estimate                = trf(
                " · about {} · about {} on this machine", formatBytes(static_cast<uint64_t>(a.records) * 350),
                a.records < a_minute ? std::string(TR("a minute or less")) : trf("{} min", a.records / a_minute + 1));
        }
        ImGui::TextUnformatted((into + estimate).c_str());
        bool typed = false;  // Enter in the password field
        if (a.enciphered) {
            ImGui::SetNextItemWidth(px(260));
            if (a.focus) {
                ImGui::SetKeyboardFocusHere();
                a.focus = false;
            }
            typed = ImGui::InputTextWithHint("##cbz_password", TR("The archive's password"), a.password.data(),
                                             a.password.size(),
                                             ImGuiInputTextFlags_Password | ImGuiInputTextFlags_EnterReturnsTrue |
                                                 ImGuiInputTextFlags_AutoSelectAll);
            if (a.wrong_password) {
                ImGui::SameLine();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s",
                                   TR("Wrong password: type it again, then Enter."));
            }
        }
        go = ImGui::Button(TR("Import")) || typed ||
             (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Enter, false));
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", TR("Enter"));
        ImGui::SameLine();
    }
    later = ImGui::Button(TR("Not now")) || ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("%s", TR("Esc"));
    if (a.scid)
        ImGui::TextDisabled("%s",
                            TR("The Scid files are only read: nothing is written beside them. Imported again, only "
                               "its new games come in."));
    else
        ImGui::TextDisabled("%s", TR("The ChessBase files are only read: nothing is written beside them. Imported "
                                     "again, only its new games come in. An enciphered archive's password (.cbz, "
                                     ".2cbz) is asked here and not kept."));
    ImGui::PopTextWrapPos();
    ui::endCard();
    // A wrong password is told here, before anything is copied: it shows in the archive's first block.
    if (go && a.enciphered && a.error.empty() && !study::archivePasswordFits(a.file, a.password.data())) {
        a.wrong_password = true;
        a.focus          = true;
        go               = false;
    }
    if (go && a.error.empty() && !s.import()) {
        const auto ask = std::move(*db_chessbase_);
        db_chessbase_.reset();
        db_named_frame_        = ImGui::GetFrameCount();  // its Enter does not open the database's list too
        db_chessbase_go_       = true;
        db_chessbase_password_ = ask.password.data();
        importIntoDatabase(ask.index, ask.file, false);
        db_chessbase_go_ = false;
        db_chessbase_password_.clear();
    } else if (later) {
        db_chessbase_.reset();
    }
}

void App::drawRangeRow(const char* id, std::array<char, 4>& from, std::array<char, 4>& to, bool& variations) {
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Between moves"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(44));
    ImGui::InputText("##from", from.data(), from.size(), ImGuiInputTextFlags_CharsDecimal);
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("and"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(44));
    ImGui::InputText("##to", to.data(), to.size(), ImGuiInputTextFlags_CharsDecimal);
    ImGui::SameLine();
    ImGui::Checkbox(TR("In the variations too"), &variations);
    ImGui::SetItemTooltip("%s", TR("The variations written in annotated games: a game found there opens where its "
                                   "variation leaves it."));
    ImGui::PopID();
}

void App::drawHeadersMore(float label_w) {
    auto& o          = db_search_.more;
    const auto label = [&](const char* text) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(text);
        ImGui::SameLine(label_w);
    };
    const auto number = [&](const char* id, auto& buffer) {
        ImGui::SetNextItemWidth(px(56));
        ImGui::InputText(id, buffer.data(), buffer.size(), ImGuiInputTextFlags_CharsDecimal);
    };
    // The comments: their words, all or any, whole words.
    label(TR("Comments"));
    ImGui::SetNextItemWidth(std::max(px(120), ImGui::GetContentRegionAvail().x - px(170)));
    ImGui::InputTextWithHint("##s_words", TR("words in the comments"), o.words.data(), o.words.size());
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("every word"), !o.any)) o.any = false;
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("one of them"), o.any)) o.any = true;
    ImGui::SetItemTooltip("%s", TR("Each word somewhere in the game's comments, or one of them is enough."));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
    ImGui::Checkbox(TR("Whole words"), &o.whole);
    ImGui::SetItemTooltip("%s", TR("Whole words: \"sac\" does not find \"sacrifice\". Accents and capitals never "
                                   "count."));
    // What the game holds.
    label(TR("With"));
    ImGui::Checkbox(TR("comments"), &o.comments);
    ImGui::SameLine();
    ImGui::Checkbox(TR("variations"), &o.variations);
    ImGui::SameLine();
    ImGui::Checkbox(TR("the symbol"), &o.symbol);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(64));
    // The symbols most written: the move's, the position's, the play's.
    static constexpr uint8_t SYMBOLS[] = {1, 2, 3, 4, 5, 6, 7, 10, 13, 14, 15, 16, 17, 18, 19, 36, 40, 132, 146};
    const auto sign                    = [](int n) {
        const auto s = study::nagSign(static_cast<uint8_t>(n));
        return s.empty() ? fmt::format("${}", n) : std::string(s);
    };
    if (ImGui::BeginCombo("##s_nag", sign(o.nag).c_str())) {
        for (const auto n : SYMBOLS) {
            if (ImGui::Selectable(fmt::format("{}##nag{}", sign(n), n).c_str(), o.nag == n)) {
                o.nag    = n;
                o.symbol = true;
            }
        }
        ImGui::EndCombo();
    }
    // The annotator and the round.
    label(TR("Annotator"));
    ImGui::SetNextItemWidth(std::max(px(120), ImGui::GetContentRegionAvail().x * 0.55f));
    ImGui::InputText("##s_annotator", o.annotator.data(), o.annotator.size());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##s_round", TR("round"), o.round.data(), o.round.size());
    // The length, the average rating, an upset.
    label(TR("Moves"));
    ImGui::TextUnformatted(TR("no fewer than"));
    ImGui::SameLine();
    number("##s_moves_min", o.moves_min);
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("no more than"));
    ImGui::SameLine();
    number("##s_moves_max", o.moves_max);
    label(TR("Average Elo"));
    number("##s_elo_average", o.elo_average);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("at least, the two players' average"));
    label(TR("Upsets"));
    ImGui::Checkbox(TR("the lower-rated player won, by##upset"), &o.upset);
    ImGui::SameLine();
    number("##s_upset", o.upset_gap);
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("points at least"));
    // The final material: presets.
    label(TR("At the end"));
    ImGui::BeginGroup();
    const char* ends[] = {TR("Any"),          TR("Rook endgame"), TR("Queen endgame"),
                          TR("Minor pieces"), TR("Pawn endgame"), TR("Opposite-coloured bishops")};
    for (int i = 0; i < 6; ++i) {
        if (i > 0) ui::sameLineOrWrap(ImGui::CalcTextSize(ends[i]).x + ImGui::GetFrameHeight() + px(8));
        if (ImGui::RadioButton(ends[i], o.end == i)) o.end = i;
    }
    ImGui::TextDisabled("%s", TR("the material of the last position; the Material tab for any moment"));
    ImGui::EndGroup();
    // What these searches found so far, as the other tabs say it.
    if (!db_text_job_.of.empty()) drawSearchState(db_text_job_, "", TR("The comments, the symbol, the variations"));
    if (!db_end_job_.of.empty()) drawSearchState(db_end_job_, "", TR("The material at the end"));
}

void App::drawCharacterTab() {
    auto& c          = db_search_.character;
    const auto radio = [](const char* id, int& value, std::initializer_list<const char*> names) {
        ImGui::PushID(id);
        int i = 0;
        for (const char* name : names) {
            if (i > 0) ui::sameLineOrWrap(ImGui::CalcTextSize(name).x + ImGui::GetFrameHeight() + 8.0f);
            if (ImGui::RadioButton(name, value == i)) value = i;
            ++i;
        }
        ImGui::PopID();
    };
    ImGui::SeparatorText(TR("The pawns"));
    ImGui::TextDisabled("%s", TR("Where the pawns stand"));
    radio("wings", c.wings, {TR("Anywhere"), TR("On one wing"), TR("On both wings"), TR("Symmetric")});
    ImGui::TextDisabled("%s", TR("The centre"));
    radio("centre", c.centre, {TR("Any##centre"), TR("Blocked"), TR("Open, no d or e pawn"), TR("In tension")});
    ImGui::TextDisabled("%s", TR("A side's pawns"));
    radio("side", c.side, {TR("White"), TR("Black")});
    ImGui::Checkbox(TR("doubled"), &c.doubled);
    ImGui::SameLine();
    ImGui::Checkbox(TR("isolated"), &c.isolated);
    ImGui::SameLine();
    ImGui::Checkbox(TR("isolated d-pawn"), &c.iqp);
    ImGui::SameLine();
    ImGui::Checkbox(TR("passed"), &c.passed);
    ImGui::Checkbox(TR("a majority on the queen's wing"), &c.queen_majority);
    ImGui::SameLine();
    ImGui::Checkbox(TR("on the king's wing"), &c.king_majority);
    ImGui::SeparatorText(TR("The bishops"));
    radio("bishops", c.bishops,
          {TR("Any##bishops"), TR("Of opposite colours"), TR("The pair against knights"), TR("A good bishop"),
           TR("A bad bishop")});
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s",
                        TR("The pair, a good or a bad bishop: the side chosen above. A bishop is bad when more than "
                           "half its own pawns stand on its colour, one of them blocked; good with a third at "
                           "most."));
    ImGui::PopTextWrapPos();
    ImGui::SeparatorText(TR("When"));
    radio("when", c.when, {TR("At some moment"), TR("At move…"), TR("At the end"), TR("Moves in a row…")});
    if (c.when == 1 || c.when == 3) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(48));
        ImGui::InputText("##moment", c.moment.data(), c.moment.size(), ImGuiInputTextFlags_CharsDecimal);
    }
    drawSearchState(db_character_job_, TR("A character: tick what the position must have."), "");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("Combined with the other tabs: a game must pass each of those filled in."));
    ImGui::PopTextWrapPos();
    if (ImGui::Button(c.set ? TR("Take out of the filter##character") : TR("Add to the filter##character")))
        c.set = !c.set;
}

}  // namespace fcg
