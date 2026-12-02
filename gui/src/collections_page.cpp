#include "collections_page.hpp"

#include <algorithm>
#include <cctype>
#include <set>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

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

}  // namespace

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
    if (ImGui::MenuItem(TR("Export as EPD…"))) app_.saveExerciseFile(c.id + ".epd", "EPD", collectionEpd(c));
    if (ImGui::MenuItem(TR("Export as PGN…"))) app_.saveExerciseFile(c.id + ".pgn", "PGN", collectionPgn(c));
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
            if (ImGui::Selectable(c.name.c_str(), chosen_ == c.id, ImGuiSelectableFlags_AllowOverlap)) chosen_ = c.id;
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
    // Keys: Ctrl+O imports, Ctrl+Z gives back the last one deleted; on a row chosen, Del asks to delete it, F2 renames.
    if (keyboard::available() && !ImGui::IsAnyItemActive()) {
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_O))
            app_.chooseExerciseFile([this](const std::string& path) { importFile(path); });
        else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z))
            undoDelete();
        else if (!chosen_.empty() && ImGui::IsKeyPressed(ImGuiKey_Delete, false))
            asked_delete_ = chosen_;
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
