// A lesson recorded on the board (#186, mockup M24, board "Lesson"). Ctrl+R records together the voice (the microphone
// chosen in Settings › Appearance › Microphone), the moves played (they enter the game, variations included), the
// arrows and squares drawn, and the board's going back and forth, each a step of the game's media folder's lesson at
// its time of the voice; Ctrl+R again stops. Under the board, the recording bar: a red dot while the microphone
// listens, the time, the chapter and the microphone, its level; Stop, Pause, New chapter (Alt+C, its title typed in
// place). Ctrl+Z is refused while it records (it would rewrite what was said), and after it takes back the recording's
// edits of the game in one step; the voice and its steps stay. A game that has a lesson continues it at its end, in a
// new chapter.
//
// What it writes goes to the folder as it comes (the voice, flushed every two seconds; the steps, a line each in the
// journal): a recording cut short is offered back on its game, to keep (its moves given back to the game) or remove,
// with a preview of what goes. Without a microphone, a card says which one is missing and opens Settings › Appearance ›
// Microphone (R6). Never during the user's own online game (R17). Nothing leaves the machine.

#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <system_error>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/game_media.hpp>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "lesson_recorder.hpp"
#include "ui.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::string pathText(const fs::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

fs::path utf8Path(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }

// The bar's time: "04:12", "1:02:05".
std::string barTime(double seconds) {
    const auto s = static_cast<long long>(std::max(0.0, std::floor(seconds + 1e-6)));
    if (s >= 3600) return fmt::format("{}:{:02}:{:02}", s / 3600, s / 60 % 60, s % 60);
    return fmt::format("{:02}:{:02}", s / 60, s % 60);
}

std::string sizeText(uint64_t bytes) {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 10.0) return fmt::format("{:.0f} MB", mb);
    if (mb >= 1.0) return fmt::format("{:.1f} MB", mb);
    return fmt::format("{} KB", std::max<uint64_t>(1, bytes / 1024));
}

std::size_t movesIn(const GameTree& tree) {
    std::size_t n = tree.main.moves.size();
    for (const auto& v : tree.variations) n += v.moves.size();
    return n;
}

// A file put in place of another (the lesson's voice by its continued one): removed first where a rename does not
// replace.
bool replaceWith(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    if (from == to) return true;
    fs::rename(from, to, ec);
    if (!ec) return true;
    fs::remove(to, ec);
    fs::rename(from, to, ec);
    return !ec;
}

}  // namespace

// ---------------------------------------------------------------------------
// Recording

void App::toggleLessonRecording() {
    if (!lesson_rec_ && variantRefuses(VariantOff::Other)) return;  // a lesson of chess's boards (#215)
    if (lesson_rec_)
        stopLessonRecording();
    else
        startLessonRecording();
}

void App::startLessonRecording() {
    auto& b = board_;
    if (!chessBoard() || b.editor) {
        boardToast(TR("Lessons are recorded on the Chess space's Board."));
        return;
    }
    if (!videoAllowed()) {  // R17
        boardToast(TR("Not while one of your games is played on Lichess."));
        return;
    }
    if (!lesson::available()) {
        boardToast(TR("This build of RookStudio cannot record a lesson (built without FCG_VIDEO)."));
        return;
    }
    page_ = Page::Board;
    // The game's media folder: its own, else a new one, which the game then names.
    auto id     = study::mediaId(b.tree.main);
    auto folder = boardMediaFolder();
    if (id.empty()) {
        id     = study::newMediaId(boardMediaRoot());
        folder = study::mediaFolder(boardMediaRoot(), id);
    }
    std::error_code ec;
    // A recording cut short there: offered first.
    if (fs::exists(folder / study::LESSON_JOURNAL, ec)) {
        offerInterruptedLesson(folder);
        return;
    }
    const auto media      = study::readMedia(folder).value_or(study::GameMedia{});
    const bool continuing = media.lesson && fs::is_regular_file(folder / utf8Path(media.lesson->voice), ec);
    fs::create_directories(folder, ec);
    const auto file = folder / (continuing ? study::LESSON_GROWING : study::LESSON_VOICE);
    auto recorder   = std::make_unique<lesson::Recorder>(lesson::deviceSource(appearance::current().microphone));
    std::string error;
    if (!recorder->start(file, continuing ? folder / utf8Path(media.lesson->voice) : fs::path(), error)) {
        if (recorder->microphoneFailed()) {
            // R6: which microphone, and Settings › Appearance › Microphone a click away.
            LessonCard card;
            card.kind    = LessonCard::Kind::NoMicrophone;
            card.text    = error;
            lesson_card_ = std::move(card);
        } else {
            boardToast(error);
        }
        if (fs::is_empty(folder, ec)) fs::remove(folder, ec);
        return;
    }
    if (id != study::mediaId(b.tree.main)) {
        auto before = boardSnapshot();
        study::setMediaId(b.tree.main, id);
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, b.line);
    }
    // The panel's player closed: the microphone would hear it, and a lesson continued replaces the voice it reads (a
    // file open cannot be replaced on Windows). The panel shows the lesson meanwhile, its chapters so far, and opens
    // again once the recording stops, on the video when it showed it.
    closeVideoPanel();
    const bool video_before = video_.media.video && !video_.lesson_mode;
    video_.lesson_mode      = true;
    LessonRecording r;
    r.video_before  = video_before;
    r.folder        = folder;
    r.continuing    = continuing;
    r.journal.voice = pathText(file.filename());
    r.journal.into = continuing ? pathText(utf8Path(media.lesson->voice).filename()) : std::string(study::LESSON_VOICE);
    r.journal.base = recorder->base();
    r.recorder     = std::move(recorder);
    r.out.open(folder / study::LESSON_JOURNAL, std::ios::binary | std::ios::trunc);
    r.out << study::journalHead(r.journal);
    r.chapter    = continuing ? static_cast<int>(media.lesson->chapters.size()) + 1 : 1;
    r.title.clear();  // unnamed: its default name, "Chapter 1", is shown
    r.chapter_at = r.journal.base;
    r.chapters   = {study::LessonChapter{r.title, r.chapter_at}};
    r.out << study::journalLine(study::LessonChapter{r.title, r.chapter_at});
    r.out.flush();
    r.before    = boardSnapshot();
    r.changes   = b.changes.count;
    r.moves     = movesIn(b.tree);
    r.game      = attachKey();
    lesson_rec_ = std::move(r);
    lesson_card_.reset();
    // A crash meanwhile finds the game, its media folder named, and the folder.
    rememberMediaFolder(id, folder);
    saveRecentGames();
    pollLesson();  // the board as it is: the first step
    boardToast(continuing ? trf("Recording: the lesson goes on at {}, chapter {}",
                                video::clockText(lesson_rec_->journal.base), lesson_rec_->chapter)
                          : std::string(TR("Recording: the microphone listens. Ctrl+R stops")));
}

void App::pollLesson() {
    // The meter of Settings › Appearance › Microphone: stopped once its page is left.
    if (mic_meter_.on() && ImGui::GetFrameCount() - mic_meter_drawn_ > 2) mic_meter_.stop();
    if (!lesson_rec_) return;
    auto& r = *lesson_rec_;
    auto& b = board_;
    // Ended by itself: another game on the Board, the user's own online game (R17), the Chess space left.
    if (!chessBoard() || !videoAllowed() || r.game != attachKey()) {
        stopLessonRecording();
        return;
    }
    if (const auto problem = r.recorder->problem(); !problem.empty()) {
        stopLessonRecording();
        boardToast(problem);
        return;
    }
    if (b.preview) return;  // a line laid on the board, not the game
    study::BoardShown now;
    now.path          = study::movePath(b.tree, b.line, b.ply);
    const auto& notes = b.ply > 0 && b.ply <= static_cast<int>(b.game.moves.size())
                            ? b.game.moves[static_cast<std::size_t>(b.ply - 1)].notes
                            : b.start_notes;
    now.arrows        = notes.arrows;
    now.squares       = notes.squares;
    const auto moves  = movesIn(b.tree);
    const bool grew   = moves > r.moves;
    r.moves           = moves;
    if (auto step = study::stepFor(r.shown, now, grew, r.recorder->time())) {
        r.out << study::journalLine(*step);
        r.out.flush();
        r.shown = std::move(now);
        ++r.steps;
    }
}

void App::nameLessonChapter() {
    auto& r = *lesson_rec_;
    if (!r.naming) return;
    r.naming                = false;
    const std::string typed = r.name.data();
    // Its default name kept as typed, or nothing typed: still unnamed.
    if (lesson::chapterNamed(static_cast<std::size_t>(r.chapter - 1), typed) && typed != r.title) {
        r.title = typed;
        if (!r.chapters.empty()) r.chapters.back().title = r.title;
        // The same time again: its title replaced when the journal is read.
        r.out << study::journalLine(study::LessonChapter{r.title, r.chapter_at});
        r.out.flush();
    }
}

void App::newLessonChapter() {
    if (!lesson_rec_) return;
    auto& r = *lesson_rec_;
    nameLessonChapter();
    ++r.chapter;
    r.title.clear();
    r.chapter_at = r.recorder->time();
    r.chapters.push_back(study::LessonChapter{r.title, r.chapter_at});
    r.out << study::journalLine(study::LessonChapter{r.title, r.chapter_at});
    r.out.flush();
    r.naming     = true;
    r.name_focus = true;
    r.name.fill(0);
    const auto shown = lesson::chapterDefault(static_cast<std::size_t>(r.chapter - 1));  // to type over
    std::copy_n(shown.begin(), std::min(shown.size(), r.name.size() - 1), r.name.begin());
}

void App::pauseLessonRecording() {
    if (!lesson_rec_) return;
    auto& rec = *lesson_rec_->recorder;
    rec.pause(!rec.paused());
}

bool App::finishLessonJournal(const fs::path& folder, double recorded, std::string& error) {
    const auto journal = study::readJournal(folder);
    if (!journal) return false;
    std::error_code ec;
    const auto voice = folder / utf8Path(journal->voice);
    double duration  = recorded;
    if (std::string probe_error; fs::is_regular_file(voice, ec))
        if (const auto info = video::probe(voice, probe_error); info && info->duration > 0) duration = info->duration;
    if (journal->voice != journal->into && !replaceWith(voice, folder / utf8Path(journal->into))) {
        error = trf("The lesson's voice could not be put in place in {}.", pathText(folder));
        return false;
    }
    auto media = study::readMedia(folder).value_or(study::GameMedia{});
    study::mergeJournal(media, *journal, duration);
    if (!study::writeMedia(folder, media, &error)) return false;
    fs::remove(folder / study::LESSON_JOURNAL, ec);
    return true;
}

void App::stopLessonRecording() {
    if (!lesson_rec_) return;
    nameLessonChapter();
    auto r = std::move(*lesson_rec_);
    lesson_rec_.reset();
    std::string error;
    const bool written    = r.recorder->stop(error);
    const double recorded = r.recorder->time();
    r.out.close();
    std::string merge_error;
    const bool merged = finishLessonJournal(r.folder, recorded, merge_error);
    // The recording's edits of the game, one step for Ctrl+Z.
    auto& b        = board_;
    const int made = b.changes.count - r.changes;
    if (made > 0) {
        const auto drop = std::min<std::size_t>(static_cast<std::size_t>(made), b.undo.size());
        b.undo.erase(b.undo.end() - static_cast<std::ptrdiff_t>(drop), b.undo.end());
        b.undo.push_back(std::move(r.before));
        b.changes.count = r.changes + 1;
    }
    video_.key.clear();  // read again: the panel opens on the lesson, or on the video it showed before
    video_.lesson_mode = !r.video_before;
    video_.closed      = false;
    if (!written || !merged) {
        boardToast(!error.empty() ? error : merge_error);
        return;
    }
    boardToast(
        made > 0 ? trf("Lesson recorded: {} · Ctrl+Z takes back its moves, the voice stays", video::clockText(recorded))
                 : trf("Lesson recorded: {}", video::clockText(recorded)));
}

// ---------------------------------------------------------------------------
// The recording bar, under the board

float App::lessonBarHeight() const {
    if (!lesson_rec_) return 0.0f;
    const auto& r   = *lesson_rec_;
    const bool warn = r.recorder->silent() > 4.0 && !r.recorder->paused();
    return 2 * ImGui::GetFrameHeightWithSpacing() + (r.naming ? ImGui::GetFrameHeightWithSpacing() : 0.0f) +
           (warn ? 2 * ImGui::GetTextLineHeightWithSpacing() : 0.0f) + ImGui::GetStyle().ItemSpacing.y;
}

void App::drawLessonBar(float width) {
    if (!lesson_rec_) return;
    const ui::TopicRegion topic(guide::topics::LessonRecorded);
    auto& r          = *lesson_rec_;
    auto& rec        = *r.recorder;
    const bool still = rec.paused();
    ImGui::PushID("##lesson_bar");
    // The red dot while the microphone listens, a hollow one while paused.
    const float h   = ImGui::GetFrameHeight();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    auto* dl        = ImGui::GetWindowDrawList();
    const ImVec2 c(at.x + px(6), at.y + h / 2);
    if (still)
        dl->AddCircle(c, px(5), IM_COL32(198, 40, 40, 255), 0, px(1.5f));
    else
        dl->AddCircleFilled(c, px(5), IM_COL32(198, 40, 40, 255));
    ImGui::Dummy(ImVec2(px(14), h));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(
        (still ? trf("Paused {}", barTime(rec.time())) : trf("Recording {}", barTime(rec.time()))).c_str());
    ImGui::PopFont();
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28);
        ImGui::TextUnformatted(
            TR("A lesson recorded on the board: the voice, the moves played, the arrows and squares "
               "drawn and the going back and forth, each at its time. Other programs call this a "
               "screen recording, a voice-over or an audio commentary. Nothing leaves the "
               "computer."));
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    ImGui::SameLine();
    // A named chapter, "chapter 2 · Black's plan"; one keeping its default name, "chapter 2".
    ImGui::TextDisabled("%s", (lesson::chapterNamed(static_cast<std::size_t>(r.chapter - 1), r.title)
                                   ? trf("chapter {} · {}", r.chapter, r.title)
                                   : trf("chapter {}", r.chapter))
                                  .c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("%s", trf("microphone: {}", rec.sourceName()).c_str());
    ImGui::SetItemTooltip("%s", TR("Chosen in Settings › Appearance › Microphone"));
    // The level: four bars.
    ImGui::SameLine();
    {
        const float level = rec.level();
        const ImVec2 m    = ImGui::GetCursorScreenPos();
        const float bw = px(4), bh = px(12), gap = px(2), top = m.y + (h - bh) / 2;
        for (int i = 0; i < 4; ++i) {
            const bool lit = level > (static_cast<float>(i) + 0.5f) / 4.5f;
            dl->AddRectFilled(ImVec2(m.x + i * (bw + gap), top), ImVec2(m.x + i * (bw + gap) + bw, top + bh),
                              lit ? IM_COL32(46, 125, 79, 255) : ImGui::GetColorU32(ImGuiCol_FrameBg));
        }
        ImGui::Dummy(ImVec2(4 * (bw + gap), h));
        ImGui::SetItemTooltip("%s", TR("The microphone's level"));
    }
    // A new chapter's title, typed in place.
    if (r.naming) {
        ImGui::SetNextItemWidth(std::min(width, px(320)));
        if (r.name_focus) {
            ImGui::SetKeyboardFocusHere();
            r.name_focus = false;
        }
        const bool enter = ImGui::InputTextWithHint("##chapter", TR("The chapter's title"), r.name.data(),
                                                    r.name.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        const bool left  = ImGui::IsItemDeactivated();
        ImGui::SameLine();
        ImGui::TextDisabled("%s", trf("Enter keeps it · Esc keeps “{}”",
                                      lesson::chapterDefault(static_cast<std::size_t>(r.chapter - 1)))
                                      .c_str());
        if (enter) {
            nameLessonChapter();
        } else if (left && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            r.name.fill(0);  // its default title kept
            nameLessonChapter();
        }
    }
    if (ImGui::Button(fmt::format("{} · {}", TR("Stop"), keys::name("lesson_record")).c_str())) {
        stopLessonRecording();
        ImGui::PopID();
        return;
    }
    ImGui::SetItemTooltip("%s", TR("The recording stopped and kept with the game; the panel then plays it back"));
    ImGui::SameLine();
    if (ImGui::Button(still ? TR("Resume") : TR("Pause"))) pauseLessonRecording();
    ImGui::SetItemTooltip("%s", TR("The voice and its clock stop, then go on"));
    ImGui::SameLine();
    if (ImGui::Button(fmt::format("{} · {}", TR("New chapter"), keys::name("lesson_chapter")).c_str()))
        newLessonChapter();
    ImGui::SetItemTooltip("%s", TR("A chapter starts here, its title typed in place; the chapters are a click away "
                                   "when the lesson is played back"));
    // Nothing heard for a while: a microphone muted, or kept from the program by the system.
    if (rec.silent() > 4.0 && !still) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           trf("Nothing is heard from “{}”: is it muted, or kept from RookStudio by the system's "
                               "privacy settings? Settings › Appearance › Microphone tests it.",
                               rec.sourceName())
                               .c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::PopID();
}

// ---------------------------------------------------------------------------
// The cards: no microphone, a recording cut short, a lesson removed

void App::offerInterruptedLesson(const fs::path& folder) {
    const auto journal = study::readJournal(folder);
    std::error_code ec;
    if (!journal) {  // unreadable: nothing to keep
        fs::remove(folder / study::LESSON_JOURNAL, ec);
        return;
    }
    LessonCard card;
    card.kind        = LessonCard::Kind::Interrupted;
    card.folder      = folder;
    card.journal     = *journal;
    card.cut         = journal->last();
    const auto voice = folder / utf8Path(journal->voice);
    if (std::string error; fs::is_regular_file(voice, ec))
        if (const auto info = video::probe(voice, error); info && info->duration > 0) card.cut = info->duration;
    // What goes when it is removed: the voice being written (a first recording's whole voice), and the journal.
    const auto media = study::readMedia(folder).value_or(study::GameMedia{});
    if (fs::is_regular_file(voice, ec) && (journal->voice != journal->into || !media.lesson))
        card.files.push_back(voice);
    card.files.push_back(folder / study::LESSON_JOURNAL);
    for (const auto& f : card.files) card.bytes += fs::file_size(f, ec);
    lesson_card_ = std::move(card);
}

void App::keepInterruptedLesson() {
    if (!lesson_card_) return;
    const auto card = std::move(*lesson_card_);
    lesson_card_.reset();
    closeVideoPanel();  // its voice replaced from under it
    // The moves it played given back to the game, where it lacks them.
    auto& b      = board_;
    auto before  = boardSnapshot();
    bool changed = false;
    for (const auto& step : card.journal.steps)
        if (step.kind == study::StepKind::Move && !study::pathPlace(b.tree, step.path))
            changed |= study::ensurePath(b.tree, b.chess960, step.path);
    if (changed) {
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, b.line);
    }
    std::string error;
    if (!finishLessonJournal(card.folder, card.cut, error)) {
        boardToast(trf("The recording could not be kept: {}", error));
        return;
    }
    video_.key.clear();
    video_.lesson_mode = true;
    boardToast(trf("The recording was kept up to {}", video::clockText(card.cut)));
}

void App::dropInterruptedLesson() {
    if (!lesson_card_) return;
    const auto card = std::move(*lesson_card_);
    lesson_card_.reset();
    std::error_code ec;
    for (const auto& f : card.files) fs::remove(f, ec);
    video_.key.clear();
    boardToast(TR("The interrupted recording was removed; the lesson is as it was before it"));
}

void App::askRemoveLesson() {
    const auto folder = boardMediaFolder();
    const auto media  = folder.empty() ? std::optional<study::GameMedia>{} : study::readMedia(folder);
    if (!media || !media->lesson) {
        boardToast(TR("The game has no lesson."));
        return;
    }
    if (lesson_rec_) return;
    LessonCard card;
    card.kind   = LessonCard::Kind::Remove;
    card.folder = folder;
    card.media  = *media;
    card.files  = study::lessonFiles(folder, *media);
    std::error_code ec;
    for (const auto& f : card.files) card.bytes += fs::file_size(f, ec);
    page_        = Page::Board;
    lesson_card_ = std::move(card);
}

void App::removeLesson() {
    if (!lesson_card_) return;
    auto card = std::move(*lesson_card_);
    lesson_card_.reset();
    if (video_.lesson_mode) closeVideoPanel();  // its voice goes from under it
    std::error_code ec;
    for (const auto& f : card.files) fs::remove(f, ec);
    card.media.lesson.reset();
    std::string error;
    if (!study::writeMedia(card.folder, card.media, &error)) {
        boardToast(trf("The lesson could not be removed: {}", error));
        return;
    }
    video_.key.clear();
    video_.lesson_mode = false;
    boardToast(TR("The lesson was removed; the moves it added stay in the game"));
}

void App::openSoundsSettings() {
    page_             = Page::Settings;
    scroll_to_sounds_ = true;
}

void App::drawLessonCard() {
    if (!lesson_card_) return;
    auto& c = *lesson_card_;
    const ui::TopicRegion topic(guide::topics::LessonRecorded);
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(
                                               c.kind == LessonCard::Kind::NoMicrophone ? ui::WARN : ui::ACCENT));
    ImGui::BeginChild("##lesson_card", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleColor();
    ImGui::PushTextWrapPos();
    bool enter = false, escape = false, other = false;
    const bool keys = keyboard::available() && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    switch (c.kind) {
        case LessonCard::Kind::NoMicrophone: {
            ImGui::PushFont(ui::titleFont(), 0.0f);
            ImGui::TextUnformatted(TR("The lesson cannot be recorded"));
            ImGui::PopFont();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", c.text.c_str());
            // The place in full in the text above; the button short enough for a narrow column.
            enter = ImGui::Button(fmt::format("{} · {}", TR("Open the Microphone setting"), TR("Enter")).c_str());
            const auto close = fmt::format("{} · {}", TR("Close"), TR("Esc"));
            ui::sameLineOrWrap(close.c_str());  // beside it when the column has the room
            escape = ImGui::Button(close.c_str());
            break;
        }
        case LessonCard::Kind::Interrupted: {
            const auto& j = c.journal;
            ImGui::PushFont(ui::titleFont(), 0.0f);
            ImGui::TextUnformatted(trf("A recording was interrupted at {}", video::clockText(c.cut)).c_str());
            ImGui::PopFont();
            const auto steps    = trn("{} board change", "{} board changes", j.steps.size(), j.steps.size());
            const auto chapters = trn("{} chapter", "{} chapters", j.chapters.size(), j.chapters.size());
            ImGui::TextUnformatted(
                trf("Keep it: its voice up to {}, its {} and {} join the lesson; the moves it played "
                    "come back into the game.",
                    video::clockText(c.cut), steps, chapters)
                    .c_str());
            std::string names;
            for (const auto& f : c.files) names += (names.empty() ? "" : ", ") + pathText(f.filename());
            ImGui::TextDisabled(
                "%s",
                trf("Remove it: {} ({}) go; the lesson stays as it was before it.", names, sizeText(c.bytes)).c_str());
            enter = ImGui::Button(fmt::format("{} · {}", TR("Keep it"), TR("Enter")).c_str());
            ImGui::SameLine();
            other = ImGui::Button(TR("Remove it"));
            ImGui::SameLine();
            escape = ImGui::Button(fmt::format("{} · {}", TR("Later"), TR("Esc")).c_str());
            ImGui::SetItemTooltip("%s", TR("Asked again the next time this game comes on the Board"));
            break;
        }
        case LessonCard::Kind::Remove: {
            const auto& l = *c.media.lesson;
            ImGui::PushFont(ui::titleFont(), 0.0f);
            ImGui::TextUnformatted(TR("Remove the lesson"));
            ImGui::PopFont();
            ImGui::TextUnformatted(trf("{} · {} · {}", video::clockText(l.duration),
                                       trn("{} chapter", "{} chapters", l.chapters.size(), l.chapters.size()),
                                       trn("{} board change", "{} board changes", l.steps.size(), l.steps.size()))
                                       .c_str());
            std::string names;
            for (const auto& f : c.files) names += (names.empty() ? "" : ", ") + pathText(f.filename());
            ImGui::TextUnformatted(trf("The files that go: {} ({}).", names, sizeText(c.bytes)).c_str());
            ImGui::TextDisabled("%s", TR("The moves it added stay in the game; a video attached stays too."));
            enter = ImGui::Button(fmt::format("{} · {}", TR("Remove"), TR("Enter")).c_str());
            ImGui::SameLine();
            escape = ImGui::Button(fmt::format("{} · {}", TR("Cancel"), TR("Esc")).c_str());
            break;
        }
    }
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
    if (keys) {
        if (keyboard::enterPressed()) enter = true;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) escape = true;
    }
    if (escape) {
        lesson_card_.reset();
        return;
    }
    switch (c.kind) {
        case LessonCard::Kind::NoMicrophone:
            if (enter) {
                lesson_card_.reset();
                openSoundsSettings();
            }
            break;
        case LessonCard::Kind::Interrupted:
            if (enter)
                keepInterruptedLesson();
            else if (other)
                dropInterruptedLesson();
            break;
        case LessonCard::Kind::Remove:
            if (enter) removeLesson();
            break;
    }
}

// ---------------------------------------------------------------------------
// Played back

void App::applyLessonStep(std::size_t index) {
    auto& v = video_;
    if (!v.media.lesson || index >= v.media.lesson->steps.size()) return;
    const auto& step = v.media.lesson->steps[index];
    int line = -1, ply = 0;
    if (!step.path.empty()) {
        const auto place = study::pathPlace(board_.tree, step.path);
        if (!place) {
            // A move the game no longer has (Ctrl+Z after the recording): skipped, said once.
            if (!v.skipped_said)
                boardToast(TR("The lesson shows a move no longer in the game: that moment is skipped"));
            v.skipped_said = true;
            return;
        }
        std::tie(line, ply) = *place;
    }
    if (line != board_.line || ply != board_.ply) {
        showBoardLine(line, ply);
        board_.preview.reset();
    }
    v.applied      = static_cast<int>(index);
    v.applied_line = board_.line;
    v.applied_ply  = board_.ply;
    v.applied_tree = movesIn(board_.tree);
}

void App::followLesson() {
    auto& v = video_;
    if (!v.lesson_mode || !v.media.lesson || !v.player) return;
    const auto& l = *v.media.lesson;
    // The board's own gestures while it plays: the lesson paused, the board left to them; ▶ goes on from there.
    if (v.player->playing() && v.applied >= 0 &&
        (board_.line != v.applied_line || board_.ply != v.applied_ply || movesIn(board_.tree) != v.applied_tree)) {
        v.player->pause();
        v.applied = -1;
        v.resume  = true;
        return;
    }
    if (v.resume && v.player->playing()) {
        v.resume   = false;
        v.followed = -2;
    }
    if (!(v.player->playing() || v.followed < -1)) return;
    const auto at = study::stepAt(l, v.player->time());
    const int i   = at ? static_cast<int>(*at) : -1;
    if (i == v.followed) return;
    v.followed = i;
    if (at) applyLessonStep(*at);
}

const study::LessonStep* App::lessonStepShown() const {
    const auto& v = video_;
    if (!v.lesson_mode || !v.media.lesson || v.applied < 0 || !videoShown()) return nullptr;
    if (static_cast<std::size_t>(v.applied) >= v.media.lesson->steps.size()) return nullptr;
    if (board_.line != v.applied_line || board_.ply != v.applied_ply) return nullptr;
    return &v.media.lesson->steps[static_cast<std::size_t>(v.applied)];
}

void App::lessonChapterStep(int delta) {
    auto& v = video_;
    if (!v.lesson_mode || !v.media.lesson || !v.player || v.media.lesson->chapters.empty()) return;
    const auto& chapters = v.media.lesson->chapters;
    const double t       = v.player->time();
    const auto at        = study::chapterAt(*v.media.lesson, t);
    int next             = at ? static_cast<int>(*at) + delta : (delta > 0 ? 0 : -1);
    // Back: to the chapter's start first, unless it has just started.
    if (delta < 0 && at && t - chapters[*at].time > 2.0) next = static_cast<int>(*at);
    if (next < 0 || next >= static_cast<int>(chapters.size())) return;
    videoSeek(chapters[static_cast<std::size_t>(next)].time);
    boardToast(lesson::chapterName(static_cast<std::size_t>(next), chapters[static_cast<std::size_t>(next)].title));
}

}  // namespace fcg
