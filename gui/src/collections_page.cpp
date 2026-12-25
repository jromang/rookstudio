#include "collections_page.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <study/game.hpp>
#include <study/imported_game.hpp>

#include "databases.hpp"
#include "exercise_hunt.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "jobs.hpp"
#include "keyboard.hpp"
#include "puzzles_page.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }
using ui::primaryButton;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string dateText(int64_t seconds) {
    if (seconds <= 0) return {};
    const auto t = static_cast<std::time_t>(seconds);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char text[32];
    std::strftime(text, sizeof text, "%Y-%m-%d", &tm);
    return text;
}

// What says an exercise is solved, for the list: "bm, am", "PGN with the solution", "FEN, without a solution".
std::string solutionText(const Collection& c) {
    std::vector<std::string> parts;
    if (c.count(Exercise::Judge::Best)) parts.emplace_back("bm");
    if (c.count(Exercise::Judge::Avoid)) parts.emplace_back("am");
    if (c.count(Exercise::Judge::Lines)) parts.emplace_back(TR("their moves"));
    if (c.count(Exercise::Judge::Engine)) parts.emplace_back(TR("the engine judges"));
    std::string out;
    for (const auto& p : parts) out += (out.empty() ? "" : ", ") + p;
    return out;
}

void wrappedLine(const std::string& text, bool disabled = false) {
    ImGui::PushTextWrapPos(0.0f);
    if (disabled)
        ImGui::TextDisabled("%s", text.c_str());
    else
        ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
}

// "+0.93", "#3": a score kept with an exercise, as the table says it.
std::string scoreText(const ExerciseScore& s) {
    return s.mate != 0 ? fmt::format("#{}", s.mate) : fmt::format("{:+.2f}", s.cp / 100.0);
}

// A move of the exercise's position, numbered in the interface's letters: "23…Qg2+"; the UCI as it is when it is none.
std::string movedText(const chess::Board& board, const std::string& uci) {
    try {
        const auto move = chess::uci::uciToMove(board, uci);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), move) != legal.end()) return ui::numbered(board, move);
    } catch (const std::exception&) {
    }
    return uci;
}

// A theme's chip, drawn as a label: rounded, muted, not a button.
void themeChip(const std::string& text) {
    const auto size = ImGui::CalcTextSize(text.c_str());
    const ImVec2 pad(px(7), px(1));
    const auto at = ImGui::GetCursorScreenPos();
    const ImVec2 end(at.x + size.x + pad.x * 2, at.y + size.y + pad.y * 2);
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(at, end, ImGui::GetColorU32(ImGuiCol_FrameBg), px(9));
    draw->AddText(ImVec2(at.x + pad.x, at.y + pad.y), ImGui::GetColorU32(ImGuiCol_TextDisabled), text.c_str());
    ImGui::Dummy(ImVec2(end.x - at.x, end.y - at.y));
}

}  // namespace

std::vector<std::size_t> missedInGames(const Collection& c) {
    std::vector<std::size_t> out;
    for (std::size_t i = 0; i < c.exercises.size(); ++i)
        if (c.exercises[i].missedInGame()) out.push_back(i);
    return out;
}

CollectionsPage::CollectionsPage(CollectionsContext& app, PuzzlesPage& puzzles) : app_(app), puzzles_(puzzles) {}

CollectionsPage::~CollectionsPage() {
    // A reading under way ends in a moment: kept until then rather than waited for here.
    if (reading_) {
        reading_->stop->store(true);
        app_.jobs().park(std::move(reading_->job));
    }
}

TrainingKind::Part CollectionsPage::part() const {
    return {TrainingPart::Collections, TR("Collections"), "collections", guide::topics::Collections};
}

const char* CollectionsPage::guideTopic() const { return guide::topics::Collections; }

bool CollectionsPage::exerciseFile(const fs::path& file) {
    const auto ext = lower(file.extension().string());
    return ext == ".epd" || ext == ".pgn" || ext == ".txt" || ext == ".fen";
}

void CollectionsPage::importFile(const fs::path& file) {
    if (reading_) {
        reading_->stop->store(true);
        app_.jobs().park(std::move(reading_->job));
        reading_.reset();
    }
    pending_.reset();
    Reading r;
    r.file = file;
    r.stop = std::make_shared<std::atomic<bool>>(false);
    r.read = std::make_shared<std::atomic<uint64_t>>(0);
    std::error_code ec;
    r.size   = fs::file_size(file, ec);
    r.job    = std::async(std::launch::async, [file, stop = r.stop, read = r.read] {
        return readExercisesFile(file, stop.get(), read.get());
    });
    reading_ = std::move(r);
    app_.showTrainingPage(TrainingPart::Collections);
}

void CollectionsPage::poll() {
    if (!reading_ || !isReady(reading_->job)) return;
    auto read          = reading_->job.get();
    const bool stopped = reading_->stop->load();
    const auto file    = reading_->file;
    reading_.reset();
    if (stopped) return;
    Pending p;
    p.file           = file;
    p.read           = std::move(read);
    const auto stem  = file.stem().string();
    const auto count = std::min(stem.size(), p.name.size() - 1);
    std::copy_n(stem.begin(), count, p.name.begin());
    // The same file imported before: its new positions go into that collection.
    for (const auto& c : puzzles_.collections()) {
        if (c.origin != file.filename().string()) continue;
        p.into = c.id;
        std::set<std::string> known;
        for (const auto& e : c.exercises) known.insert(e.fen);
        for (const auto& e : p.read.exercises) p.fresh += known.count(e.fen) == 0 ? 1 : 0;
        break;
    }
    pending_ = std::move(p);
}

bool CollectionsPage::keepPending() {
    if (!pending_ || pending_->read.exercises.empty()) return false;
    auto& pd = *pending_;
    if (!pd.into.empty()) {
        if (auto* c = puzzles_.collection(pd.into)) {
            std::set<std::string> known;
            for (const auto& e : c->exercises) known.insert(e.fen);
            std::size_t added = 0;
            for (const auto& e : pd.read.exercises) {
                if (!known.insert(e.fen).second) continue;
                c->exercises.push_back(e);
                c->results.emplace_back();
                ++added;
            }
            puzzles_.saveCollection(*c);
            app_.toast(trn("{} new exercise added to “{}”.", "{} new exercises added to “{}”.", added, added, c->name));
            chosen_ = c->id;
        }
    } else {
        Collection c;
        std::vector<std::string> taken;
        for (const auto& other : puzzles_.collections()) taken.push_back(other.id);
        c.name = std::string(pd.name.data());
        if (c.name.empty()) c.name = pd.file.stem().string();
        c.id        = collectionId(c.name, taken);
        c.origin    = pd.file.filename().string();
        c.format    = pd.read.format;
        c.imported  = app_.now();
        c.review    = pd.review;
        c.exercises = pd.read.exercises;
        c.results.resize(c.exercises.size());
        puzzles_.saveCollection(c);
        app_.toast(trn("“{}”: {} exercise imported.", "“{}”: {} exercises imported.", c.exercises.size(), c.name,
                       c.exercises.size()));
        chosen_ = c.id;
    }
    pending_.reset();
    return true;
}

void CollectionsPage::deleteCollection(const std::string& id) {
    if (auto* c = puzzles_.collection(id)) {
        deleted_ = *c;
        puzzles_.dropCollection(id);
    }
    asked_delete_.clear();
    if (chosen_ == id) chosen_.clear();
}

bool CollectionsPage::undoDelete() {
    if (deleted_set_) {
        puzzles_.restoreWoodpecker(std::move(*deleted_set_));
        deleted_set_.reset();
        return true;
    }
    if (!deleted_) return false;
    chosen_ = deleted_->id;
    puzzles_.restoreCollection(std::move(*deleted_));
    deleted_.reset();
    return true;
}

void CollectionsPage::openCollection(const std::string& id) {
    open_         = id;
    chosen_       = id;
    only_missed_  = false;
    opened_frame_ = app_.frame();
    app_.showTrainingPage(TrainingPart::Collections);
}

bool CollectionsPage::solveShown() {
    const auto* c = puzzles_.collection(open_);
    if (!c) return false;
    const auto id = c->id;
    puzzles_.chooseCollection(id);
    if (!only_missed_) return puzzles_.startCollection(id);
    const auto missed = missedInGames(*c);
    return puzzles_.startCollection(id, &missed);
}

std::string CollectionsPage::pgnOf(const Collection& c) {
    // Each database opened once, by its folder; null when it is no longer on the Databases page.
    std::map<std::string, std::shared_ptr<const study::Snapshot>> snapshots;
    auto& shelf      = app_.shelf();
    const auto games = [&](const Exercise& e) -> std::optional<ExerciseGameText> {
        if (!e.game) return std::nullopt;
        auto [it, fresh] = snapshots.try_emplace(e.game->folder);
        if (fresh)
            for (std::size_t i = 0; i < shelf.entries().size(); ++i)
                if (!shelf.entries()[i].source && shelf.entries()[i].folder.string() == e.game->folder)
                    if (const auto db = shelf.open(i)) it->second = db->snapshot();
        if (!it->second) return std::nullopt;
        return exerciseGameText(*it->second, e);
    };
    return collectionPgn(c, games);
}

void CollectionsPage::openExerciseGame(const Exercise& e) {
    if (e.game) {
        auto& shelf = app_.shelf();
        for (std::size_t i = 0; i < shelf.entries().size(); ++i) {
            const auto& entry = shelf.entries()[i];
            if (entry.source || entry.folder.string() != e.game->folder) continue;
            const auto db = shelf.open(i);
            if (!db) break;
            const auto snapshot = db->snapshot();
            if (e.game->id >= snapshot->games() || snapshot->deleted(e.game->id)) break;
            app_.openDatabaseGame(study::importedPgn(snapshot->game(e.game->id)),
                                  trf("{}, game {}", entry.name, ui::exactCount(e.game->id + 1)), entry.folder,
                                  entry.name, e.game->id, e.game->ply);
            return;
        }
    }
    // Its database gone: its position.
    ReplayGame game;
    game.start_fen = e.fen;
    if (e.game) game.headers = {{"White", e.game->white}, {"Black", e.game->black}, {"Date", e.game->date}};
    app_.openGameOnBoard(std::move(game), 0, e.name);
}

void CollectionsPage::drawCollection(Collection& c) {
    const bool keys = keyboard::available() && !ImGui::IsAnyItemActive() && !ImGui::GetIO().WantTextInput;
    // Where it is: Training › Collections · its name; Esc back to the list.
    if (ImGui::SmallButton(fmt::format("‹ {}", TR("Collections")).c_str()) ||
        (keys && ImGui::IsKeyPressed(ImGuiKey_Escape, false))) {
        open_.clear();
        return;
    }
    ImGui::SameLine();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
    ImGui::TextUnformatted(c.name.c_str());
    ImGui::PopFont();
    // How many, and the search that fills it while it runs.
    const auto search = app_.exerciseSearch(c.id);
    const auto count  = c.exercises.size();
    std::string said  = trn("{} exercise", "{} exercises", count, ui::exactCount(count));
    if (search)
        said = search->paused ? trn("{} exercise, the search paused", "{} exercises, the search paused", count,
                                    ui::exactCount(count))
                              : trn("{} exercise, the search continues", "{} exercises, the search continues", count,
                                    ui::exactCount(count));
    ImGui::TextDisabled("%s", said.c_str());
    if (search && search->games > 0) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", ("· " + trn("{} game of {}", "{} games of {}", search->done,
                                              ui::exactCount(search->done), ui::exactCount(search->games)))
                                      .c_str());
    }
    // Solve · Enter, only the missed, the export.
    const auto missed = missedInGames(c);
    const bool enter  = keys && opened_frame_ != app_.frame() && keyboard::enterPressed();
    if (ui::primaryButton((std::string(TR("Solve")) + " · " + TR("Enter")).c_str(), count > 0) ||
        (enter && count > 0)) {
        if (!solveShown()) app_.toast(TR("Nothing to solve: no exercise is left for this choice."));
        return;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(missed.empty());
    if (ui::chip(trf("Only the missed ({})", ui::exactCount(missed.size())).c_str(), only_missed_,
                 "##collection_only_missed"))
        only_missed_ = !only_missed_;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", TR("Only the exercises the player missed in the game: the table and Solve take them."));
    if (missed.empty()) only_missed_ = false;
    ImGui::SameLine();
    if (ImGui::Button(TR("Export…"))) ImGui::OpenPopup("##collection_export");
    if (ImGui::BeginPopup("##collection_export")) {
        if (ImGui::MenuItem(TR("Worksheet…"))) app_.openWorksheet(c.id);
        if (ImGui::MenuItem("EPD")) app_.saveExerciseFile(c.id + ".epd", "EPD", collectionEpd(c));
        if (ImGui::MenuItem("PGN")) app_.saveExerciseFile(c.id + ".pgn", "PGN", pgnOf(c));
        ImGui::TextDisabled("%s", TR("EPD: bm, and c0 the themes · PGN: each game up to the position, the solution as "
                                     "a variation"));
        ImGui::EndPopup();
    }
    ImGui::Spacing();

    // The table: a row each, those missed alone when asked.
    std::vector<std::size_t> rows;
    if (only_missed_) {
        rows = missed;
    } else {
        rows.resize(count);
        for (std::size_t i = 0; i < count; ++i) rows[i] = i;
    }
    if (rows.empty()) {
        ui::wrapped(search ? TR("None yet: the search fills it as it goes.") : TR("No exercise."), true);
        return;
    }
    constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                           ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_PadOuterX;
    if (!ImGui::BeginTable("##collection_exercises", 6, flags, ImVec2(0, 0))) return;
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn(TR("Game"), ImGuiTableColumnFlags_WidthFixed, px(90));
    ImGui::TableSetupColumn(TR("The move"), ImGuiTableColumnFlags_WidthFixed, px(110));
    ImGui::TableSetupColumn(TR("It…"), ImGuiTableColumnFlags_WidthFixed, px(70));
    ImGui::TableSetupColumn(TR("The best · the next"), ImGuiTableColumnFlags_WidthFixed, px(210));
    ImGui::TableSetupColumn(TR("In the game"), ImGuiTableColumnFlags_WidthFixed, px(190));
    ImGui::TableSetupColumn(TR("Themes"), ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    const Exercise* opened = nullptr;
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(rows.size()));
    while (clipper.Step()) {
        for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
            const auto& e = c.exercises[rows[static_cast<std::size_t>(r)]];
            chess::Board board;
            try {
                board = chess::Board(e.fen);
            } catch (const std::exception&) {
                continue;
            }
            ImGui::PushID(r);
            ImGui::TableNextRow();
            // The game: a click opens it on the Board at the move.
            ImGui::TableNextColumn();
            const auto game = e.game ? trf("No. {}", ui::exactCount(e.game->id + 1)) : e.name;
            if (ImGui::Selectable(game.empty() ? "—" : game.c_str(), false, ImGuiSelectableFlags_AllowOverlap))
                opened = &e;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", e.game ? trf("{} · {}\nA click opens the game on the Board at the move.",
                                                     e.name, e.game->database)
                                                     .c_str()
                                               : e.name.c_str());
            // The move to find.
            ImGui::TableNextColumn();
            if (!e.best.empty()) {
                ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
                ImGui::TextUnformatted(movedText(board, e.best[0]).c_str());
                ImGui::PopFont();
            }
            // What it does.
            ImGui::TableNextColumn();
            if (e.kind == "wins") ImGui::TextUnformatted(TR("wins clearly"));
            if (e.kind == "saves") ImGui::TextUnformatted(TR("saves the game"));
            // The best's score and the next's, with the next move.
            ImGui::TableNextColumn();
            if (e.best_score && e.next_score) {
                auto text = fmt::format("{} · {}", scoreText(*e.best_score), scoreText(*e.next_score));
                if (!e.next.empty()) text += fmt::format(" ({})", movedText(board, e.next));
                ImGui::TextDisabled("%s", text.c_str());
            }
            // In the game: found, or the move played.
            ImGui::TableNextColumn();
            if (e.game && !e.played.empty()) {
                if (e.missedInGame())
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                       trf("missed: {}", movedText(board, e.played)).c_str());
                else
                    ImGui::TextDisabled("%s", TR("found"));
            }
            // The themes, as chips.
            ImGui::TableNextColumn();
            for (std::size_t t = 0; t < e.themes.size(); ++t) {
                if (t > 0) ImGui::SameLine(0, px(4));
                themeChip(exerciseThemeName(e.themes[t]));
            }
            ImGui::PopID();
        }
    }
    ImGui::EndTable();
    if (opened) openExerciseGame(*opened);
}

void CollectionsPage::drawTodayCards(TodayCards& cards) {
    const auto& all       = puzzles_.collections();
    std::size_t exercises = 0;
    for (const auto& c : all) exercises += c.exercises.size();
    cards.card("##training_kind_collections", ui::Icon::Book, TR("Collections"),
               TR("Your exercises: EPD (bm, am), PGN with their solution, lists of FEN."),
               all.empty() ? std::string(TR("none yet: import a file of exercises"))
                           : trn("{} collection · {} exercises", "{} collections · {} exercises", all.size(),
                                 all.size(), ui::exactCount(exercises)));
}

void CollectionsPage::addCommands(const PaletteAdd& add, const std::string& training_view) {
    for (const auto& c : puzzles_.collections())
        if (!c.exercises.empty())
            add(trf("Worksheet of “{}”…", c.name), training_view, [this, id = c.id] { app_.openWorksheet(id); });
    add(TR("Collections"), training_view, [this] { app_.showTrainingPage(TrainingPart::Collections); });
    add(TR("Import exercises…"), TR("Training"), [this] {
        app_.showTrainingPage(TrainingPart::Collections);
        app_.chooseExerciseFile([this](const std::string& path) { importFile(path); });
    });
    for (const auto& c : puzzles_.collections())
        add(trf("Collection: {}", c.name), TR("Training"), [this, id = c.id] { puzzles_.startCollection(id); });
}

void CollectionsPage::addFocusWords(FocusWords& words, const std::string& w) {
    words.on({"collections-import=*"}, [&] { importFile(w.substr(19)); });
    // collections-open=ID, or =N (its place in the list, from 1): a collection's page (#212); with ",missed", only
    // those missed in their games.
    words.on({"collections-open=*"}, [&] {
        auto what         = w.substr(17);
        const bool missed = what.size() > 7 && what.ends_with(",missed");
        if (missed) what.resize(what.size() - 7);
        const auto& all = puzzles_.collections();
        std::string id  = what;
        if (!what.empty() && std::all_of(what.begin(), what.end(), [](char ch) { return std::isdigit(ch); })) {
            const auto n = std::stoul(what);
            if (n >= 1 && n <= all.size()) id = all[n - 1].id;
        }
        openCollection(id);
        only_missed_ = missed;
    });
}

void CollectionsPage::drawImport() {
    if (reading_) {
        ui::beginCard("##collection_reading");
        ImGui::TextUnformatted(trf("Reading {}…", reading_->file.filename().string()).c_str());
        const float done =
            reading_->size > 0 ? static_cast<float>(reading_->read->load()) / static_cast<float>(reading_->size) : 0.0f;
        ImGui::ProgressBar(std::min(done, 1.0f), ImVec2(px(320), 0));
        ImGui::SameLine();
        if (ImGui::Button(TR("Cancel##collection_reading"))) {
            reading_->stop->store(true);
            app_.jobs().park(std::move(reading_->job));
            reading_.reset();
        }
        ui::endCard();
        return;
    }
    if (!pending_) return;
    auto& pd = *pending_;
    ui::beginCard("##collection_pending");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(trf("Import: {}", pd.file.filename().string()).c_str());
    ImGui::PopFont();
    const auto& read = pd.read;
    ImGui::TextUnformatted(trn("{} position read", "{} positions read", read.exercises.size() + read.refused.size(),
                               ui::exactCount(read.exercises.size() + read.refused.size()))
                               .c_str());
    if (const auto n = read.count(Exercise::Judge::Best))
        ImGui::TextUnformatted(trf("{} with the best move (bm)", n).c_str());
    if (const auto n = read.count(Exercise::Judge::Avoid))
        ImGui::TextUnformatted(trf("{} with the move to avoid (am)", n).c_str());
    if (const auto n = read.count(Exercise::Judge::Lines))
        ImGui::TextUnformatted(trf("{} with their moves (PGN)", n).c_str());
    if (const auto n = read.count(Exercise::Judge::Engine))
        ImGui::TextUnformatted(trf("{} without a solution: the engine judges", n).c_str());
    if (!read.refused.empty()) {
        ImGui::TextColored(
            ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
            trn("{} line left out", "{} lines left out", read.refused.size(), read.refused.size()).c_str());
        constexpr std::size_t SHOWN = 8;
        for (std::size_t i = 0; i < read.refused.size() && i < SHOWN; ++i)
            wrappedLine(trf("Line {}: {}.", read.refused[i].line, read.refused[i].why), true);
        if (read.refused.size() > SHOWN)
            ImGui::TextDisabled("%s", trf("… and {} more.", read.refused.size() - SHOWN).c_str());
        wrappedLine(TR("Correct the lines in the file, then import it again: only the new positions enter."), true);
    }
    ImGui::Spacing();
    const auto* into = pd.into.empty() ? nullptr : puzzles_.collection(pd.into);
    if (into) {
        wrappedLine(trn("Imported before as “{}”: {} new position goes into it.",
                        "Imported before as “{}”: {} new positions go into it.", pd.fresh, into->name, pd.fresh));
    } else {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Name"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(320));
        ImGui::InputText("##collection_name", pd.name.data(), pd.name.size());
        ImGui::Checkbox(TR("Its misses go to review"), &pd.review);
        ui::help(
            TR("In the day's queue, with your mistakes and your missed puzzles; unchecked first, for a suite of "
               "tests."));
    }
    const auto n     = into ? pd.fresh : read.exercises.size();
    const bool can   = n > 0;
    const auto go    = into ? trn("Add {} exercise", "Add {} exercises", n, n)
                            : trn("Import {} exercise", "Import {} exercises", n, n);
    const bool enter = keyboard::available() && keyboard::enterPressed() && !ImGui::IsAnyItemActive();
    if (primaryButton(go.c_str(), can) || (enter && can)) {
        keepPending();
        ui::endCard();
        return;
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Leave it")) || (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))) {
        pending_.reset();
        ui::endCard();
        return;
    }
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", TR("Enter · Esc leaves everything"));
    ImGui::Spacing();
    wrappedLine(TR("EPD: the position, and bm (the move to find, or several) or am (the move to avoid); id and c0 give "
                   "the name and the comment. PGN: each game an exercise, its FEN its position, its moves the "
                   "solution, the opponent's played by RookStudio, a variation another move admitted. A list of FEN "
                   "(.txt, one a line): no solution, the engine judges."),
                true);
    ui::endCard();
}

void CollectionsPage::drawMenu(Collection& c) {
    if (ImGui::MenuItem(TR("Open"), "Enter")) openCollection(c.id);
    if (ImGui::MenuItem(TR("Solve in a series"))) puzzles_.startCollection(c.id);
    if (ImGui::MenuItem(TR("Rename"), "F2")) {
        renaming_ = c.id;
        rename_.fill(0);
        std::copy_n(c.name.begin(), std::min(c.name.size(), rename_.size() - 1), rename_.begin());
    }
    if (ImGui::MenuItem(TR("Its misses go to review"), nullptr, c.review)) {
        c.review = !c.review;
        puzzles_.saveCollection(c);
    }
    if (ImGui::MenuItem(TR("Worksheet…"), nullptr, false, !c.exercises.empty())) app_.openWorksheet(c.id);
    if (ImGui::MenuItem(TR("Export as EPD…"))) app_.saveExerciseFile(c.id + ".epd", "EPD", collectionEpd(c));
    if (ImGui::MenuItem(TR("Export as PGN…"))) app_.saveExerciseFile(c.id + ".pgn", "PGN", pgnOf(c));
    if (ImGui::MenuItem(TR("Reset its results"), nullptr, false, c.done() > 0)) {
        c.results.assign(c.exercises.size(), {});
        c.cards.clear();
        c.next = 0;
        puzzles_.saveCollection(c);
        app_.toast(trf("The results of “{}” reset.", c.name));
    }
    ImGui::Separator();
    if (ImGui::MenuItem(TR("Delete…"), "Del")) asked_delete_ = c.id;
}

void CollectionsPage::drawRows() {
    auto& all = puzzles_.collections();
    if (all.empty()) {
        if (!pending_ && !reading_)
            wrappedLine(TR("No collection yet. Import a file of exercises: an EPD suite, a PGN of positions with their "
                           "solution, a list of FEN."),
                        true);
        return;
    }
    constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                           ImGuiTableFlags_PadOuterX;
    if (!ImGui::BeginTable("##collections", 6, flags)) return;
    ImGui::TableSetupColumn(TR("Collection"), ImGuiTableColumnFlags_WidthStretch, 3.0f);
    ImGui::TableSetupColumn(TR("Exercises"), ImGuiTableColumnFlags_WidthStretch, 0.8f);
    ImGui::TableSetupColumn(TR("The solution"), ImGuiTableColumnFlags_WidthStretch, 1.4f);
    ImGui::TableSetupColumn(TR("Done · right"), ImGuiTableColumnFlags_WidthStretch, 1.2f);
    ImGui::TableSetupColumn(TR("To review"), ImGuiTableColumnFlags_WidthStretch, 0.9f);
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, px(130));
    ImGui::TableHeadersRow();
    std::string solve;  // started after the table: it may change the list
    std::string open;   // opened after it too
    for (auto& c : all) {
        ImGui::PushID(c.id.c_str());
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (renaming_ == c.id) {
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (ImGui::IsWindowAppearing() || !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
            if (ImGui::InputText("##rename", rename_.data(), rename_.size(), ImGuiInputTextFlags_EnterReturnsTrue)) {
                if (rename_[0] != 0) {
                    c.name = rename_.data();
                    puzzles_.saveCollection(c);
                }
                renaming_.clear();
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) renaming_.clear();
        } else {
            if (ImGui::Selectable(c.name.c_str(), chosen_ == c.id,
                                  ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick)) {
                chosen_ = c.id;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) open = c.id;  // its own page (#212)
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("A double click, or Enter, opens its exercises."));
        }
        ImGui::TextDisabled("%s", (c.origin + (c.imported ? " · " + dateText(c.imported) : std::string())).c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(ui::exactCount(c.exercises.size()).c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(solutionText(c).c_str());
        ImGui::TableNextColumn();
        if (c.done() > 0)
            ImGui::TextUnformatted(trf("{} · {} %", c.done(), 100 * c.right() / c.done()).c_str());
        else
            ImGui::TextDisabled("—");
        ImGui::TableNextColumn();
        bool review = c.review;
        if (ImGui::Checkbox("##review", &review)) {
            c.review = review;
            puzzles_.saveCollection(c);
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s",
                              TR("Its misses go to the day's review, with your mistakes and your missed puzzles."));
        if (!c.cards.empty()) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", trf("{} cards", c.cards.size()).c_str());
        }
        ImGui::TableNextColumn();
        if (ImGui::SmallButton(TR("Solve"))) solve = c.id;
        ImGui::SameLine();
        if (ImGui::SmallButton("⋯")) ImGui::OpenPopup("##collection_menu");
        if (ImGui::BeginPopup("##collection_menu")) {
            drawMenu(c);
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
    ImGui::EndTable();
    if (!open.empty()) openCollection(open);
    if (!solve.empty()) {
        puzzles_.chooseCollection(solve);
        puzzles_.startCollection(solve);
    }
}

void CollectionsPage::drawSets() {
    auto& sets = puzzles_.woodpeckerSets();
    if (sets.empty()) return;
    ImGui::Spacing();
    ImGui::TextUnformatted(TR("The Woodpecker sets"));
    if (const auto* asked = [&]() -> const WoodpeckerSet* {
            for (const auto& s : sets)
                if (s.id == asked_delete_set_) return &s;
            return nullptr;
        }()) {
        ui::beginCard("##woodpecker_delete");
        wrappedLine(trn("Delete the set “{}” and its {} cycle.", "Delete the set “{}” and its {} cycles.",
                        asked->cycles.size(), asked->name, asked->cycles.size()));
        if (primaryButton(TR("Delete##woodpecker_delete"), true, ui::BAD)) {
            deleted_set_ = *asked;
            deleted_.reset();
            puzzles_.dropWoodpecker(asked->id);
            asked_delete_set_.clear();
        } else {
            ImGui::SameLine();
            if (ImGui::Button(TR("Cancel##woodpecker_delete"))) asked_delete_set_.clear();
        }
        ui::endCard();
    } else if (deleted_set_) {
        ImGui::TextDisabled("%s", trf("“{}” deleted · Ctrl+Z gives it back", deleted_set_->name).c_str());
    }
    std::string start, restart;
    for (const auto& set : sets) {
        ImGui::PushID(set.id.c_str());
        const auto size = set.size();
        std::string line =
            trf("{} · {} · {}", set.name, size,
                set.source == "puzzles" ? std::string(TR("of the database")) : std::string(TR("of a collection")));
        std::string state;
        if (set.done)
            state = trn("done · {} cycle", "done · {} cycles", set.cycles.size(), set.cycles.size());
        else if (const auto* c = set.current())
            state = trf("cycle {} under way · {} of {}", set.cycles.size(), c->done, size);
        else if (!set.cycles.empty())
            state = trf("cycle {} next", set.cycles.size() + 1);
        else
            state = TR("not begun");
        if (!set.cycles.empty() && set.cycles.back().finished > 0 && size > 0)
            state += " · " + trf("the last: {} %", 100 * set.cycles.back().rightCount() / size);
        ImGui::TextUnformatted(line.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%s", state.c_str());
        ImGui::SameLine();
        if (!set.done && ImGui::SmallButton(set.current() ? TR("Resume") : TR("Start"))) start = set.id;
        if (!set.done) ImGui::SameLine();
        if (ImGui::SmallButton(TR("Restart"))) restart = set.id;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("A new cycle 1 of the same puzzles, its cycles kept with the set as it was."));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Delete…"))) asked_delete_set_ = set.id;
        ImGui::PopID();
    }
    if (!restart.empty()) puzzles_.restartWoodpecker(restart);
    if (!start.empty()) puzzles_.startWoodpecker(start);
}

void CollectionsPage::drawPart() {
    const ui::TopicRegion topic(guide::topics::Collections);
    poll();
    // A collection's own page (#212), in place of the list.
    if (!open_.empty()) {
        if (auto* c = puzzles_.collection(open_)) {
            drawCollection(*c);
            return;
        }
        open_.clear();
    }
    // Keys: Ctrl+O imports, Ctrl+Z gives back the last one deleted; on a row chosen, Del asks to delete it, F2 renames.
    if (keyboard::available() && !ImGui::IsAnyItemActive()) {
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_O))
            app_.chooseExerciseFile([this](const std::string& path) { importFile(path); });
        else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z))
            undoDelete();
        else if (!chosen_.empty() && ImGui::IsKeyPressed(ImGuiKey_Delete, false))
            asked_delete_ = chosen_;
        else if (!chosen_.empty() && pending_ == std::nullopt && asked_delete_.empty() && renaming_.empty() &&
                 keyboard::enterPressed())
            openCollection(chosen_);
        else if (!chosen_.empty() && ImGui::IsKeyPressed(ImGuiKey_F2, false))
            if (const auto* c = puzzles_.collection(chosen_)) {
                renaming_ = c->id;
                rename_.fill(0);
                std::copy_n(c->name.begin(), std::min(c->name.size(), rename_.size() - 1), rename_.begin());
            }
    }
    if (ImGui::Button(TR("Import exercises…")))
        app_.chooseExerciseFile([this](const std::string& path) { importFile(path); });
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", TR("Ctrl+O · or an .epd, .pgn or .txt file dropped on the page · Ctrl+K “import "
                                 "exercises”"));
    ImGui::Spacing();
    drawImport();

    // The deletion asked, said before it happens; then how to give it back.
    if (const auto* c = asked_delete_.empty() ? nullptr : puzzles_.collection(asked_delete_)) {
        ui::beginCard("##collection_delete");
        std::string what = trn("Delete “{}”: {} exercise, its results", "Delete “{}”: {} exercises, their results",
                               c->exercises.size(), c->name, c->exercises.size());
        if (!c->cards.empty())
            what += trn(" and {} card to review", " and {} cards to review", c->cards.size(), c->cards.size());
        what += ". " + std::string(TR("The original file stays on the disk."));
        wrappedLine(what);
        const bool enter = keyboard::available() && keyboard::enterPressed();
        if (primaryButton(TR("Delete · Enter"), true, ui::BAD) || enter) {
            deleteCollection(c->id);
        } else {
            ImGui::SameLine();
            if (ImGui::Button(TR("Cancel · Esc")) ||
                (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
                asked_delete_.clear();
        }
        ui::endCard();
    } else if (deleted_) {
        ImGui::TextDisabled("%s", trf("“{}” deleted · Ctrl+Z gives it back", deleted_->name).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Give it back"))) undoDelete();
    }

    drawRows();
    drawSets();
    ImGui::Spacing();
    wrappedLine(TR("The collections live in the profile, beside the puzzles' database, not in a game database: their "
                   "results with them. A collection is solved from the Puzzles part (Where from: a collection), in a "
                   "series or in a race."),
                true);
}

}  // namespace fcg
