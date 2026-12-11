// The courses (#130, mockup M27, Course), a module of its own (courses_page.hpp): the Training page's part "Courses",
// its card on the Today part, and an annotated game played on the Board page, from one of the annotator's moments to
// the next.

#include "courses_page.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <functional>
#include <iterator>
#include <sstream>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>

#include "board_text.hpp"
#include "board_view.hpp"
#include "endgames.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

namespace fs = std::filesystem;
using Phase  = CourseRun::Phase;
using Clock  = std::chrono::steady_clock;

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::beginTinted;
using ui::endTinted;
using ui::numbered;
using ui::primaryButton;
using ui::wrapped;

// The user's move when it is not the game's, on the board: orange, as a guess worse than the game's move (#210).
constexpr ImU32 ORANGE_SQUARE = IM_COL32(236, 140, 52, 150);
// The comments' green, as the notation writes them.
constexpr ImU32 COMMENT_COLOUR = IM_COL32(52, 146, 92, 255);
// The moves read before a question, at most: those before are "…".
constexpr int READ_PLIES = 24;
// The moves read before a question, at least (fewer at the game's start).
constexpr int READ_CONTEXT = 6;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

std::string pointsText(int points) {
    return trn("{} point", "{} points", static_cast<uint64_t>(std::max(0, points)), points);
}

// "1:12".
std::string clockText(int seconds) {
    return fmt::format("{}:{:02}", std::max(0, seconds) / 60, std::max(0, seconds) % 60);
}

// A move of UCI on a board, NO_MOVE when it is not one there.
chess::Move moveOn(const chess::Board& board, const std::string& uci) {
    try {
        const auto move = chess::uci::uciToMove(board, uci);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), move) != legal.end()) return move;
    } catch (const std::exception&) {
    }
    return chess::Move::NO_MOVE;
}

// The game up to `ply`, its moves after it left out: not shown before they are asked.
ReplayGame gameUpTo(const ReplayGame& game, int ply) {
    ReplayGame out;
    out.headers   = game.headers;
    out.start_fen = game.start_fen;
    out.moves.assign(game.moves.begin(),
                     game.moves.begin() + std::clamp<int>(ply, 0, static_cast<int>(game.moves.size())));
    return out;
}

// A move as the column writes it, its symbol after it: "10.Nxb5!".
std::string moveWithSymbol(const chess::Board& before, const ReplayMove& m) {
    std::string out = numbered(before, m.move);
    for (const uint8_t nag : m.notes.nags)
        if (nag >= 1 && nag <= 6) out += nagText(nag);
    return out;
}

// A move's comment as the reader sees it: in the interface's language when it has one, else the untagged text.
std::string commentOf(const MoveNotes& notes) {
    const char* lang = i18n::languageCode();
    std::string out;
    if (study::hasText(notes.before, notes.before_langs))
        out = study::shownText(notes.before, notes.before_langs, lang);
    if (study::hasText(notes.after, notes.after_langs)) {
        if (!out.empty()) out += ' ';
        out += study::shownText(notes.after, notes.after_langs, lang);
    }
    return out;
}

// A variation of the annotator's as text: its moves numbered, its comments in quotes after them.
std::string variationText(const GameTree& tree, int v, bool chess960) {
    const auto& var = tree.variations[static_cast<std::size_t>(v)];
    auto board      = boardAt(lineOf(tree, var.parent), chess960, var.from);
    std::string out;
    bool number = true;
    for (const auto& m : var.moves) {
        if (!out.empty()) out += ' ';
        if (const auto before = study::hasText(m.notes.before, m.notes.before_langs)
                                    ? study::shownText(m.notes.before, m.notes.before_langs, i18n::languageCode())
                                    : std::string();
            !before.empty()) {
            out += "“" + before + "” ";
            number = true;
        }
        if (board.sideToMove() == chess::Color::WHITE || number) {
            out += moveWithSymbol(board, m);
        } else {
            out += localSan(m.san.empty() ? moveSan(board, m.move) : m.san);
            for (const uint8_t nag : m.notes.nags)
                if (nag >= 1 && nag <= 6) out += nagText(nag);
        }
        number = false;
        if (study::hasText(m.notes.after, m.notes.after_langs)) {
            out += " “" + study::shownText(m.notes.after, m.notes.after_langs, i18n::languageCode()) + "”";
            number = true;
        }
        playMove(board, m.move);
    }
    return out;
}

// What the ladder's next step gives, as its button names it.
std::string stepName(int step) {
    switch (step) {
        case HINT_MOMENT:
            return TR("the moment");
        case HINT_IDEA:
            return TR("the idea");
        case HINT_PIECE:
            return TR("the piece");
        default:
            return TR("the move");
    }
}

std::string stopsText(study::CourseStops stops) {
    switch (stops) {
        case study::CourseStops::White:
            return TR("at every move of White");
        case study::CourseStops::Black:
            return TR("at every move of Black");
        case study::CourseStops::Questions:
            return TR("at the author's questions only");
        case study::CourseStops::Moments:
            break;
    }
    return TR("at the annotator's moments");
}

// "today", "yesterday", "3 days ago", else the date.
std::string whenText(int64_t at, int64_t now) {
    if (at <= 0) return {};
    const auto days = (now - at) / 86400;
    if (days <= 0) return TR("today");
    if (days == 1) return TR("yesterday");
    if (days < 7) return trn("{} day ago", "{} days ago", days, days);
    const std::time_t t = static_cast<std::time_t>(at);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char out[16];
    std::strftime(out, sizeof out, "%Y-%m-%d", &tm);
    return out;
}

// A name cut to about `most` bytes, at a character's start, "…" after it.
std::string shortTitle(const std::string& title, std::size_t most) {
    if (title.size() <= most) return title;
    std::size_t cut = most;
    while (cut > 0 && (static_cast<unsigned char>(title[cut]) & 0xC0) == 0x80) --cut;
    auto out = title.substr(0, cut);
    while (!out.empty() && (out.back() == ' ' || out.back() == ',')) out.pop_back();
    return out + "…";
}

std::string readFile(const std::string& path) {
    std::ifstream in(fs::path(std::u8string(path.begin(), path.end())), std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

}  // namespace

CoursesPage::CoursesPage(CoursesContext& app) : app_(app) {}

CoursesPage::~CoursesPage() = default;

CourseShelf& CoursesPage::shelf() {
    if (!shelf_) shelf_ = std::make_unique<CourseShelf>(coursesFolder());
    return *shelf_;
}

const CourseChoices& CoursesPage::choices() {
    if (!choices_) choices_ = readCourseChoices(coursesFolder());
    return *choices_;
}

void CoursesPage::setChoices(const CourseChoices& c) {
    (void)choices();
    if (*choices_ == c) return;
    *choices_ = c;
    if (!app_.scripted()) writeCourseChoices(coursesFolder(), c);
}

bool CoursesPage::hidesAids() const { return run_ && run_->phase == Phase::Asking && run_->game; }

const char* CoursesPage::guideTopic() const { return guide::topics::Courses; }

bool CoursesPage::hintOffered() const {
    if (!run_ || run_->phase != Phase::Asking || !run_->game || !run_->game->current()) return false;
    const auto* s = run_->game->current();
    return (!s->question.hint.empty() && !run_->author_hint) || run_->ladder.next() != 0;
}

// ---------------------------------------------------------------------------
// Starting a course

bool CoursesPage::studyBoardGame() {
    GameTree tree;
    std::string title;
    bool chess960 = false;
    if (!app_.boardTree(tree, title, chess960) || tree.main.moves.empty()) {
        app_.toast(TR("The Board shows no game to study."));
        return false;
    }
    study::PgnWriteOptions options;
    options.chess960 = chess960;
    auto pgn         = study::writePgnGame(tree, options);
    if (title.empty()) title = courseGameTitle(tree.main);
    // The author's questions, when the game has some: the course proposed to stop at them only.
    std::optional<study::CourseStops> stops;
    if (study::hasQuestions(tree)) stops = study::CourseStops::Questions;
    return startCourse("board:" + study::courseGameKey(tree), title, {std::move(pgn)}, {title}, 0, stops);
}

bool CoursesPage::studyGame(const std::string& pgn, const std::string& course, const std::string& title) {
    const auto read = study::readPgnGame(pgn);
    std::optional<study::CourseStops> stops;
    if (read.tree && study::hasQuestions(*read.tree)) stops = study::CourseStops::Questions;
    return startCourse(course, title, {pgn}, {title}, 0, stops);
}

bool CoursesPage::studyFile(const std::string& path, std::optional<study::CourseStops> stops) {
    const auto text = readFile(path);
    auto games      = study::splitPgnGames(text);
    if (games.empty()) {
        part_error_ = trf("{}: no game to study in this file.", path);
        app_.toast(part_error_);
        return false;
    }
    const auto u8   = fs::path(std::u8string(path.begin(), path.end())).filename().u8string();
    const auto name = std::string(u8.begin(), u8.end());
    return startCourse("file:" + path, name, std::move(games), {}, std::nullopt, stops);
}

bool CoursesPage::startShipped(const std::string& id) {
    const auto* c = shippedCourse(id);
    if (!c || c->games.empty()) return false;
    return startCourse("shipped:" + c->id, c->title, c->games, {}, std::nullopt);
}

bool CoursesPage::hasLesson(const std::string& endgame) const { return !lessonGames(endgame).empty(); }

bool CoursesPage::startLesson(const std::string& endgame) {
    const auto* e = endgameEntry(endgame);
    auto games    = lessonGames(endgame);
    if (!e || games.empty()) return false;
    std::vector<std::string> titles;
    for (std::size_t i = 0; i < games.size(); ++i)
        titles.push_back(trf("{} · lesson, {} of {}", TR(e->name), i + 1, games.size()));
    return startCourse("lesson:" + endgame, trf("{}: the endgame lesson", TR(e->name)), std::move(games),
                       std::move(titles), std::nullopt, study::CourseStops::Moments);
}

bool CoursesPage::resume(const std::string& key) {
    const auto* p = shelf().find(key);
    if (!p) return false;
    const auto kept = *p;
    // Its course's games when they are still there, else the game alone.
    std::vector<std::string> games;
    std::vector<std::string> titles;
    if (kept.course.rfind("shipped:", 0) == 0) {
        if (const auto* c = shippedCourse(kept.course.substr(8))) games = c->games;
    } else if (kept.course.rfind("lesson:", 0) == 0) {
        const auto endgame = kept.course.substr(7);
        games              = lessonGames(endgame);
        if (const auto* e = endgameEntry(endgame))
            for (std::size_t i = 0; i < games.size(); ++i)
                titles.push_back(trf("{} · lesson, {} of {}", TR(e->name), i + 1, games.size()));
    } else if (kept.course.rfind("file:", 0) == 0) {
        games = study::splitPgnGames(readFile(kept.course.substr(5)));
    }
    std::size_t at = 0;
    if (kept.game >= 0 && static_cast<std::size_t>(kept.game) < games.size()) {
        const auto read = study::readPgnGame(games[static_cast<std::size_t>(kept.game)]);
        if (read.tree && study::courseGameKey(*read.tree) == kept.key)
            at = static_cast<std::size_t>(kept.game);
        else
            games.clear();
    } else {
        games.clear();
    }
    if (games.empty()) {
        games  = {kept.pgn};
        titles = {kept.title};
        at     = 0;
    }
    return startCourse(kept.course, kept.course_title, std::move(games), std::move(titles), at);
}

bool CoursesPage::startCourse(std::string course, std::string title, std::vector<std::string> games,
                              std::vector<std::string> titles, std::optional<std::size_t> at,
                              std::optional<study::CourseStops> stops) {
    if (!app_.sessionLock().empty()) {
        app_.toast(app_.sessionLock());
        return false;
    }
    if (games.empty()) return false;
    part_error_.clear();
    // The first game not done when none was chosen; all done, the first.
    if (!at) {
        at = 0;
        for (std::size_t i = 0; i < games.size(); ++i) {
            const auto read = study::readPgnGame(games[i]);
            if (!read.tree) continue;
            const auto* p = shelf().find(study::courseGameKey(*read.tree));
            if (!p || !p->done()) {
                at = i;
                break;
            }
        }
    }
    auto run          = std::make_unique<CourseRun>();
    run->course       = std::move(course);
    run->course_title = std::move(title);
    run->games        = std::move(games);
    run->titles       = std::move(titles);
    const auto taken  = app_.takeBoard(trf("Course · {}", run->course_title), true);
    run->taken        = taken;
    run_              = std::move(run);
    // The part's choices, where it stops given apart (the author's questions, proposed for a game that has some).
    run_->choices = choices();
    if (stops) run_->choices.stops = *stops;
    if (!openGame(*at, false)) {
        closeCourse(false);
        app_.toast(TR("This game has no move to ask."));
        return false;
    }
    return true;
}

bool CoursesPage::openGame(std::size_t at, bool review_missed) {
    auto& r = *run_;
    if (at >= r.games.size()) return false;
    const auto& pgn = r.games[at];
    const auto read = study::readPgnGame(pgn);
    if (!read.tree) return false;
    const auto key   = study::courseGameKey(*read.tree);
    const auto* kept = shelf().find(key);
    const auto start = r.choices;
    auto game        = openCourseGame(pgn, kept ? std::optional<CourseProgress>(*kept) : std::nullopt, start);
    if (!game) return false;
    auto& p        = game->progress();
    p.course       = r.course;
    p.course_title = r.course_title;
    p.game         = static_cast<int>(at);
    p.games        = static_cast<int>(r.games.size());
    if (at < r.titles.size() && !r.titles[at].empty()) p.title = r.titles[at];
    r.game_at = at;
    r.game    = std::move(*game);
    if (review_missed) r.game->reviewOnly(r.game->progress().missed());
    ask();
    return true;
}

// ---------------------------------------------------------------------------
// The question and its answer

void CoursesPage::ask() {
    auto& r = *run_;
    if (!r.game) return;
    const auto* s = r.game->current();
    if (!s) return finish();
    const auto& main = r.game->tree().main;
    app_.replaySessionGame(gameUpTo(main, s->ply), s->ply, r.game->chess960());
    app_.setFlip(main.moves[static_cast<std::size_t>(s->ply)].mover == chess::Color::BLACK);
    r.phase       = Phase::Asking;
    r.author_hint = false;
    r.ladder = moveLadder(boardAt(main, r.game->chess960(), s->ply), main.moves[static_cast<std::size_t>(s->ply)].move);
    r.move.reset();
    r.verdict    = {};
    r.points     = 0;
    r.max        = s->question.points;
    r.hints      = 0;
    r.variation  = -1;
    r.game_shown = false;
    r.asked_at   = Clock::now();
}

void CoursesPage::answer(chess::Move move) {
    if (!run_ || run_->phase != Phase::Asking || !run_->game || app_.liveGameOn()) return;
    const auto* s = run_->game->current();
    if (!s || app_.sessionPly() != s->ply) return;
    app_.dropPick();
    app_.dropTypedMove();
    judge(move);
}

void CoursesPage::timeOut() {
    if (!run_ || run_->phase != Phase::Asking) return;
    app_.dropPick();
    app_.dropTypedMove();
    judge(std::nullopt);
}

void CoursesPage::judge(std::optional<chess::Move> move) {
    auto& r = *run_;
    r.move  = move;
    if (r.again) {
        // Asked again: judged as the first time, the first answer's points kept.
        const auto* s = r.game->current();
        r.verdict =
            move ? study::judgeCourseMove(r.game->tree(), s->ply, *move, s->question.points) : study::CourseVerdict{};
        r.points = hintedPoints(r.verdict.points, r.hints);
    } else {
        r.verdict = r.game->answer(move, r.hints, app_.now(), trainingScheduler());
        r.points  = r.game->lastPoints();
        if (r.review) {
            ++r.reviewed;
            if (r.points >= r.max) ++r.reviewed_right;
        }
        save();
    }
    r.phase = Phase::Answered;
    showAnswerBoard();
}

void CoursesPage::hint() {
    if (!hintOffered()) return;
    auto& r       = *run_;
    const auto* s = r.game->current();
    if (!s->question.hint.empty() && !r.author_hint) {
        r.author_hint = true;
        ++r.hints;
        return;
    }
    if (r.ladder.climb()) ++r.hints;
}

void CoursesPage::showAnswerBoard() {
    auto& r       = *run_;
    const auto* s = r.game->current();
    if (!s) return;
    const auto& main = r.game->tree().main;
    if (r.variation >= 0) {
        const auto& var = r.game->tree().variations[static_cast<std::size_t>(r.variation)];
        app_.replaySessionGame(lineOf(r.game->tree(), r.variation), var.from + 1, r.game->chess960());
        return;
    }
    auto shown = gameUpTo(main, s->ply);
    if (r.move && !r.verdict.game_move && !r.game_shown)
        (void)playOnGame(shown, r.game->chess960(), s->ply, *r.move);
    else
        shown = gameUpTo(main, s->ply + 1);
    const int ply = static_cast<int>(shown.moves.size());
    app_.replaySessionGame(std::move(shown), ply, r.game->chess960());
}

void CoursesPage::playVariation(int variation) {
    if (!run_ || run_->phase != Phase::Answered) return;
    run_->variation = variation;
    showAnswerBoard();
}

void CoursesPage::askAgain() {
    if (!run_ || run_->phase != Phase::Answered) return;
    run_->again = true;  // until the next question: the first answer's points are kept
    ask();
}

void CoursesPage::next() {
    if (!run_ || !run_->game) return;
    auto& r = *run_;
    r.again = false;
    if (r.review) return nextCard();
    if (r.game->next())
        ask();
    else
        finish();
}

void CoursesPage::finish() {
    auto& r = *run_;
    if (r.review) return nextCard();
    r.phase = Phase::GameEnd;
    save();
    // The whole game on the board, from its start.
    if (r.game) app_.replaySessionGame(r.game->tree().main, 0, r.game->chess960());
}

void CoursesPage::reviewMissed() {
    if (!run_ || !run_->game) return;
    const auto missed = run_->game->progress().missed();
    if (missed.empty()) return;
    (void)openGame(run_->game_at, true);
}

void CoursesPage::nextGame() {
    if (!run_ || run_->game_at + 1 >= run_->games.size()) return;
    if (!openGame(run_->game_at + 1, false)) closeCourse(true);
}

void CoursesPage::save() {
    if (!run_ || !run_->game) return;
    shelf().put(run_->game->progress(), !app_.scripted());
}

// ---------------------------------------------------------------------------
// The day's review

ReviewCount CoursesPage::reviewCount() {
    ReviewCount out;
    out.kind       = ReviewKind::Courses;
    const auto day = trainingDay(app_.now());
    out.due        = shelf().dueCount(day.end);
    out.tomorrow   = shelf().dueCount(day.end + study::fsrs::DAY) - out.due;
    out.three_days = shelf().dueCount(day.end + 3 * study::fsrs::DAY) - out.due;
    return out;
}

std::string CoursesPage::reviewNextLabel(std::size_t) {
    const auto n = reviewCount().due;
    return trn("Next: {} missed course question", "Next: {} missed course questions", n, ui::exactCount(n));
}

std::string CoursesPage::dueWords(std::size_t n) const {
    return trn("missed course question", "missed course questions", n);
}

bool CoursesPage::startReview() {
    if (!app_.sessionLock().empty()) return false;
    const auto due = shelf().dueCards(trainingDay(app_.now()).end);
    if (due.empty()) return false;
    auto run          = std::make_unique<CourseRun>();
    run->review       = true;
    run->course_title = TR("Courses to review");
    run->cards.assign(due.begin(), due.end());
    run->taken = app_.takeBoard(TR("Course questions to review"), true);
    run_       = std::move(run);
    nextCard();
    return true;
}

void CoursesPage::nextCard() {
    auto& r = *run_;
    while (!r.cards.empty()) {
        const auto [key, ply] = r.cards.front();
        r.cards.pop_front();
        const auto* p = shelf().find(key);
        if (!p) continue;
        auto game = openCourseGame(p->pgn, *p, choices());
        if (!game) continue;
        game->reviewOnly({ply});
        if (!game->current()) continue;
        r.game    = std::move(*game);
        r.games   = {p->pgn};
        r.titles  = {p->title};
        r.game_at = 0;
        ask();
        return;
    }
    r.phase = Phase::End;
}

// ---------------------------------------------------------------------------
// Closing

void CoursesPage::closeCourse(bool to_training) {
    if (!run_) return;
    if (to_training) app_.stopReview();
    const auto taken = run_->taken;
    run_.reset();
    app_.giveBoardBack(taken, to_training);
}

void CoursesPage::dropCourse() {
    if (!run_) return;
    const auto taken = run_->taken;
    run_.reset();
    app_.leaveBoard(taken);
}

void CoursesPage::poll() {
    if (!run_ || run_->phase != Phase::Asking || !run_->game || app_.liveGameOn()) return;
    const int seconds = run_->game->seconds();
    if (seconds <= 0) return;
    if (std::chrono::duration<double>(Clock::now() - run_->asked_at).count() >= seconds) timeOut();
}

// ---------------------------------------------------------------------------
// The Board page during a course

void CoursesPage::courseKeys() {
    auto& r = *run_;
    if (!keyboard::available()) return;
    const auto& io   = ImGui::GetIO();
    const auto owner = ImGui::GetID("##course_keys");
    for (const auto key : {ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Escape, ImGuiKey_LeftArrow,
                           ImGuiKey_RightArrow, ImGuiKey_Home, ImGuiKey_End})
        ImGui::SetKeyOwner(key, owner);
    const bool plain  = !io.KeyCtrl && !io.KeyAlt && !io.KeySuper;
    const bool enter  = plain && keyboard::enterPressed();
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    const int ply     = app_.sessionPly();
    const int n       = static_cast<int>(app_.sessionGame().moves.size());
    switch (r.phase) {
        case Phase::Asking: {
            if (escape) {
                closeCourse(true);
                return;
            }
            if (app_.liveGameOn()) return;
            if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_H)) {
                hint();
                return;
            }
            // The moves read before the question, and back to it.
            if (plain && ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
                app_.showSessionPly(std::max(r.game->readFrom(), ply - 1));
                return;
            }
            if (plain && (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true) || ImGui::IsKeyPressed(ImGuiKey_End, false))) {
                app_.showSessionPly(ImGui::IsKeyPressed(ImGuiKey_End, false) ? n : std::min(n, ply + 1));
                return;
            }
            app_.moveKeys();
            break;
        }
        case Phase::Answered:
            if (escape) {
                closeCourse(true);
            } else if (enter) {
                next();
            } else if (plain && ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
                const int least = r.variation >= 0
                                      ? r.game->tree().variations[static_cast<std::size_t>(r.variation)].from
                                      : std::max(0, ply - 1);
                app_.showSessionPly(std::max(least, ply - 1));
            } else if (plain && ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
                app_.showSessionPly(std::min(n, ply + 1));
            }
            break;
        case Phase::GameEnd:
            if (escape) {
                closeCourse(true);
            } else if (enter) {
                if (r.game_at + 1 < r.games.size())
                    nextGame();
                else
                    closeCourse(true);
            } else if (plain && ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
                app_.showSessionPly(std::max(0, ply - 1));
            } else if (plain && ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
                app_.showSessionPly(std::min(n, ply + 1));
            } else if (plain && ImGui::IsKeyPressed(ImGuiKey_Home, false)) {
                app_.showSessionPly(0);
            } else if (plain && ImGui::IsKeyPressed(ImGuiKey_End, false)) {
                app_.showSessionPly(n);
            }
            break;
        case Phase::End:
            if (escape) closeCourse(true);
            break;
    }
}

void CoursesPage::drawCoursePage() {
    app_.beginSessionPage();
    courseKeys();
    if (!run_) return;
    auto& r            = *run_;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float side   = std::clamp(avail.x * 0.42f, px(360), px(640));
    const float under  = ImGui::GetTextLineHeightWithSpacing() * 4;
    const float size   = std::floor(
        std::max(px(200), std::min(avail.x - side - ImGui::GetStyle().ItemSpacing.x - px(20), avail.y - under)));
    ImGui::BeginGroup();
    if (r.game) {
        const auto& main = r.game->tree().main;
        const bool flip  = !main.moves.empty() && r.game->current() &&
                           main.moves[static_cast<std::size_t>(r.game->current()->ply)].mover == chess::Color::BLACK;
        const auto top   = main.header(flip ? "White" : "Black");
        const auto low   = main.header(flip ? "Black" : "White");
        const auto named = [](const std::string& n) { return !n.empty() && n != "?" && n != "White" && n != "Black"; };
        if (named(top)) ImGui::TextDisabled("● %s", top.c_str());
        drawCourseBoard(size);
        const auto board = boardAt(app_.sessionGame(), r.game->chess960(), app_.sessionPly());
        const auto mover = board.sideToMove() == chess::Color::WHITE ? std::string(TR("White to play"))
                                                                     : std::string(TR("Black to play"));
        ImGui::TextDisabled("%s", named(low) ? fmt::format("○ {} · {}", low, mover).c_str() : mover.c_str());
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
        if (r.phase == Phase::Asking)
            ImGui::TextDisabled("%s", TR("Play your move on the board, or type it. ← → the moves read before."));
        else if (r.phase == Phase::Answered && r.variation >= 0)
            ImGui::TextDisabled("%s", TR("The annotator's variation on the board: ← → through it."));
        else if (r.phase == Phase::Answered && r.move && !r.verdict.game_move && !r.game_shown)
            ImGui::TextDisabled("%s", TR("Your move in orange; the game goes on with its own."));
        ImGui::PopTextWrapPos();
    } else {
        ImGui::Dummy(ImVec2(size, size));
    }
    ImGui::EndGroup();
    ImGui::SameLine(0, px(18));
    ImGui::BeginChild("##course_side", ImVec2(0, 0));
    drawCourseColumn();
    ImGui::EndChild();
}

void CoursesPage::drawCourseBoard(float size) {
    auto& r       = *run_;
    const int ply = app_.sessionPly();
    BoardDecor marks;
    const auto* s = r.game->current();
    if (r.phase == Phase::Asking && s && ply == s->ply) {
        // The ladder of hints (#209): the piece ringed, then the move's two squares, in blue.
        if (r.ladder.ringShown()) marks.rings.push_back({*r.ladder.piece, markColour('B', false)});
        if (r.ladder.moveShown()) {
            marks.tints.push_back({r.ladder.move->from(), markColour('B', true)});
            marks.tints.push_back({displayedTarget(*r.ladder.move), markColour('B', true)});
        }
    }
    if (r.phase == Phase::Answered && s && r.variation < 0 && ply == s->ply + 1) {
        // The user's move: in green when it is the game's, in orange otherwise.
        const auto& game_move = r.game->tree().main.moves[static_cast<std::size_t>(s->ply)].move;
        const bool same       = r.verdict.game_move || r.game_shown || !r.move;
        const auto shown      = same ? game_move : *r.move;
        const ImU32 colour    = same ? markColour('G', true) : ORANGE_SQUARE;
        marks.tints.push_back({shown.from(), colour});
        marks.tints.push_back({displayedTarget(shown), colour});
    }
    const bool moves = r.phase == Phase::Asking && s && ply == s->ply && !app_.liveGameOn();
    app_.drawSessionBoard(size, marks, moves);
}

void CoursesPage::drawCourseColumn() {
    auto& r = *run_;
    const ui::TopicRegion topic(guide::topics::Courses);
    if (app_.liveGameOn()) {  // fair play (#48): a course waits during a live game
        app_.drawFairPlayBanner();
        if (ImGui::Button(TR("Stop · Esc"))) closeCourse(true);
        return;
    }
    if (r.phase == Phase::End) return drawReviewEnd();
    if (!r.game) return;
    // The title, where the user is, the way out.
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.15f);
    ImGui::TextWrapped("%s", r.game->progress().title.c_str());
    ImGui::PopFont();
    if (r.phase == Phase::GameEnd) return drawGameEnd();
    {
        const auto& p = r.game->progress();
        std::string line =
            r.review ? trf("the day's review: {} left", r.cards.size() + 1)
            : r.game->reviewing()
                ? trf("the missed questions: {} of {}", r.game->questionNumber(), r.game->questionCount())
                : trf("question {} of {}", r.game->questionNumber(), r.game->questionCount());
        if (!r.review && p.maxPoints() > 0) line += " · " + trf("{} points of {} so far", p.points(), p.maxPoints());
        if (r.games.size() > 1) line += " · " + trf("game {} of {}", r.game_at + 1, r.games.size());
        ImGui::TextDisabled("%s", line.c_str());
        const char* out = TR("Esc: stop, what is answered is kept");
        ui::sameLineOrWrap(out);
        ImGui::TextDisabled("%s", out);
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    drawReading(ImGui::GetContentRegionAvail().x);
    ImGui::Dummy(ImVec2(0, px(4)));
    if (r.phase == Phase::Asking)
        drawQuestion();
    else if (r.phase == Phase::Answered)
        drawAnswer();
    if (!run_ || !run_->game) return;
    ImGui::Dummy(ImVec2(0, px(6)));
    if (!r.review) drawChoices(true);
    wrapped(TR("At the end: the points, each question and your answer, and “Review” the missed ones; they come back "
               "in the day's review too. The analysis, the tree and your notes stay hidden during a question."),
            true);
}

void CoursesPage::drawReading(float width) {
    auto& r          = *run_;
    const auto* s    = r.game->current();
    const auto& main = r.game->tree().main;
    const int to     = s ? s->ply : static_cast<int>(main.moves.size());
    int from         = std::min(r.game->readFrom(), to);
    if (r.phase == Phase::Answered && s) from = std::min(from, s->ply);
    std::vector<NotationItem> items;
    const auto text = [&](const std::string& t, ImU32 colour, int id) {
        std::istringstream in(t);
        for (std::string w; in >> w;) {
            NotationItem item;
            item.kind   = NotationItem::Kind::Text;
            item.text   = std::move(w);
            item.colour = colour;
            item.id     = id;
            items.push_back(std::move(item));
        }
    };
    if (from == 0 && study::hasText(main.pre_comment, main.pre_langs))
        text(study::shownText(main.pre_comment, main.pre_langs, i18n::languageCode()), COMMENT_COLOUR, -1);
    // A few moves at least, for the position's story, and not too many.
    from            = std::max(0, std::min(from, to - READ_CONTEXT));
    const int first = std::max(from, to - READ_PLIES);
    if (first > from || (first > 0 && items.empty())) text("…", 0, -1);
    auto board  = boardAt(main, r.game->chess960(), first);
    bool number = true;
    for (int ply = first; ply < to; ++ply) {
        const auto& m = main.moves[static_cast<std::size_t>(ply)];
        if (board.sideToMove() == chess::Color::WHITE || number) {
            NotationItem n;
            n.kind = NotationItem::Kind::Number;
            n.text = std::to_string(board.fullMoveNumber()) + (board.sideToMove() == chess::Color::WHITE ? "." : "…");
            items.push_back(std::move(n));
        }
        number = false;
        NotationItem item;
        item.text    = localSan(m.san.empty() ? moveSan(board, m.move) : m.san);
        item.id      = ply + 1;
        item.current = ply + 1 == app_.sessionPly() && r.phase == Phase::Asking;
        item.bold    = ply + 1 == to;
        for (const uint8_t nag : m.notes.nags)
            if (nag >= 1 && nag <= 6) {
                item.mark        = nagText(nag);
                item.mark_colour = nagColour(nag);
            }
        items.push_back(std::move(item));
        if (const auto c = commentOf(m.notes); !c.empty()) {
            text(c, COMMENT_COLOUR, ply + 1);
            number = true;
        }
        playMove(board, m.move);
    }
    if (items.empty()) text(TR("The game's first move is the question."), ui::MUTED, -1);
    ui::beginCard("##course_reading", ImVec2(width, 0));
    const auto ev = drawNotation("##course_read", items, ImGui::GetContentRegionAvail().x, nullptr, 9);
    ui::endCard();
    // A move read clicked: its position on the board, while the question waits.
    if (ev.clicked > 0 && r.phase == Phase::Asking) app_.showSessionPly(ev.clicked);
}

void CoursesPage::drawQuestion() {
    auto& r             = *run_;
    const auto* s       = r.game->current();
    const auto& main    = r.game->tree().main;
    const auto before   = boardAt(main, r.game->chess960(), s->ply);
    const auto ui_scale = ImGui::GetStyle().FontSizeBase;
    beginTinted("##course_question", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ui_scale * 1.2f);
    ImGui::TextUnformatted(TR("What would you play?"));
    ImGui::PopFont();
    ImGui::SameLine(0, px(10));
    ImGui::AlignTextToFramePadding();
    std::string who = before.sideToMove() == chess::Color::WHITE ? std::string(TR("White")) : std::string(TR("Black"));
    who += " · " + pointsText(s->question.points);
    if (s->authored) who += " · " + std::string(TR("the author's question"));
    ImGui::TextDisabled("%s", who.c_str());
    if (const int seconds = r.game->seconds(); seconds > 0) {
        const int left  = seconds - static_cast<int>(std::chrono::duration<double>(Clock::now() - r.asked_at).count());
        const auto text = trf("the question's clock: {}", clockText(left));
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(10),
                                 ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(text.c_str()).x));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(left <= 10 ? ui::WARN : ui::MUTED), "%s", text.c_str());
    }
    wrapped(TR("Any legal move: no engine judges. The game's move is worth all the points, a first move of the "
               "annotator's variations here half, another none."),
            true);
    app_.drawMoveField();
    // The hint: the author's, then the ladder's steps, a point a step.
    const bool author_left = !s->question.hint.empty() && !r.author_hint;
    std::string label;
    const bool can = author_left || r.ladder.next() != 0;
    if (r.hints == 0 && can)
        label = TR("A hint · Alt+H");
    else if (author_left)
        label = trf("Again · Alt+H ({})", TR("the author's hint"));
    else if (can)
        label = trf("Again · Alt+H ({})", stepName(r.ladder.next()));
    else
        label = r.ladder.moveShown() ? std::string(TR("The move is shown")) : std::string(TR("No more hints"));
    if (can) label += " " + trf("(−{})", 1);
    ImGui::BeginDisabled(!can);
    ImGui::PushStyleColor(ImGuiCol_Border, ui::ACCENT);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    if (ImGui::Button(fmt::format("{}###course_hint", label).c_str())) hint();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    ImGui::EndDisabled();
    tip(TR("The author's hint when there is one, then the idea, the piece and the move: a point off a step."));
    ui::sameLineOrWrap(TR("Stop · Esc"));
    if (ImGui::Button(TR("Stop · Esc"))) {
        ImGui::PopTextWrapPos();
        endTinted();
        closeCourse(true);
        return;
    }
    if (r.author_hint) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(trf("The author's hint: “{}”", s->question.hint));
        ImGui::PopStyleColor();
    }
    if (r.ladder.open()) {
        const ui::TopicRegion hints(guide::topics::Hints);
        ui::hintSteps(r.ladder, {});
    }
    if (r.hints > 0)
        wrapped(trf("A point a step off this question: {} at most now.",
                    pointsText(hintedPoints(s->question.points, r.hints))),
                true);
    if (app_.sessionPly() != s->ply)
        wrapped(TR("The board shows a move read before: End brings it back to the question."), true);
    ImGui::PopTextWrapPos();
    endTinted();
}

void CoursesPage::drawAnswer() {
    auto& r              = *run_;
    const auto* s        = r.game->current();
    const auto& tree     = r.game->tree();
    const auto& main     = tree.main;
    const auto& game     = main.moves[static_cast<std::size_t>(s->ply)];
    const auto before    = boardAt(main, r.game->chess960(), s->ply);
    const auto game_text = moveWithSymbol(before, game);
    beginTinted("##course_answer", r.points >= r.max && r.max > 0 ? ui::GOOD : r.points > 0 ? ui::ACCENT : ui::WARN);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
    if (!r.move)
        ImGui::TextUnformatted(trf("Time is up · played: {}", game_text).c_str());
    else if (r.verdict.game_move)
        ImGui::TextUnformatted(trf("You: {} · the game's move", numbered(before, *r.move)).c_str());
    else
        ImGui::TextUnformatted(trf("You: {} · played: {}", numbered(before, *r.move), game_text).c_str());
    ImGui::PopFont();
    {
        auto line = trf("{} of {}", pointsText(r.points), r.max);
        if (r.hints > 0) line += " " + trn("(a hint taken: −{})", "(hints taken: −{})", r.hints, r.hints);
        if (r.again) line += " · " + std::string(TR("asked again: your first answer's points are kept"));
        ImGui::TextDisabled("%s", line.c_str());
    }
    // The game's move and what the annotator says of it (the author's solution in its place).
    const auto said = !s->question.solution.empty() ? s->question.solution : commentOf(game.notes);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(game_text.c_str());
    ImGui::PopFont();
    if (!said.empty()) wrapped("“" + said + "”");
    if (r.move && !r.verdict.game_move) {
        if (ImGui::SmallButton(r.game_shown ? TR("Your move on the board") : TR("The game's move on the board"))) {
            r.game_shown = !r.game_shown;
            r.variation  = -1;
            showAnswerBoard();
        }
    }
    // The user's move among the annotator's variations, or not.
    if (r.move && !r.verdict.game_move) {
        if (r.verdict.variation >= 0) {
            const auto text = variationText(tree, r.verdict.variation, r.game->chess960());
            wrapped(r.verdict.marked_bad
                        ? trf("Your move is in the annotator's variations, marked as a mistake: {}", text)
                        : trf("Your move is in the annotator's variations: {}", text),
                    true);
        } else {
            wrapped(trf("The annotator says nothing of your move: it is played on the board in orange, and the game "
                        "goes on with {}.",
                        numbered(before, game.move)),
                    true);
        }
    }
    if (!r.again && !r.game->reviewing() && r.points == 0)
        wrapped(TR("The question comes back in the day's review."), true);
    // The annotator's variations here, played on the board.
    const auto vars = study::courseVariations(tree, s->ply);
    if (!vars.empty()) {
        ImGui::Dummy(ImVec2(0, px(2)));
        ImGui::TextDisabled("%s", TR("The annotator's variations here:"));
        for (const int v : vars) {
            ImGui::PushID(v);
            const bool on = r.variation == v;
            if (ui::chip(on ? TR("On the board") : TR("Play it"), on)) {
                if (on) {
                    r.variation = -1;
                    showAnswerBoard();
                } else {
                    playVariation(v);
                }
            }
            ImGui::SameLine();
            wrapped(variationText(tree, v, r.game->chess960()));
            ImGui::PopID();
        }
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    if (primaryButton((std::string(TR("Next")) + " · " + TR("Enter")).c_str())) {
        ImGui::PopTextWrapPos();
        endTinted();
        next();
        return;
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Ask again"))) {
        ImGui::PopTextWrapPos();
        endTinted();
        askAgain();
        return;
    }
    tip(TR("The same question again, for practice: your first answer's points are kept."));
    ImGui::PopTextWrapPos();
    endTinted();
}

void CoursesPage::drawChoices(bool in_session) {
    auto c                         = run_ && run_->game && in_session
                                         ? CourseChoices{run_->game->progress().stops, run_->game->progress().clock_s}
                                         : choices();
    bool changed                   = false;
    const study::CourseStops all[] = {study::CourseStops::Moments, study::CourseStops::White, study::CourseStops::Black,
                                      study::CourseStops::Questions};
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Stops:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(250));
    if (ImGui::BeginCombo("##course_stops", stopsText(c.stops).c_str())) {
        for (const auto s : all)
            if (ImGui::Selectable(stopsText(s).c_str(), s == c.stops)) {
                c.stops = s;
                changed = true;
            }
        ImGui::EndCombo();
    }
    tip(
        TR("The annotator's moments: a move with a comment, a symbol (!, ?, !!, ??, !?, ?!) or a variation. Other "
           "programs call these the key positions of an annotated game."));
    ui::sameLineOrWrap(px(240));
    ImGui::TextDisabled("%s", TR("Clock:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(200));
    const auto clock_text = [](int s) {
        return s > 0 ? trf("{} minutes per question", s / 60) : std::string(TR("none"));
    };
    if (ImGui::BeginCombo("##course_clock", clock_text(c.clock_s).c_str())) {
        for (const int s : {0, COURSE_CLOCK_S})
            if (ImGui::Selectable(clock_text(s).c_str(), s == c.clock_s)) {
                c.clock_s = s;
                changed   = true;
            }
        ImGui::EndCombo();
    }
    tip(TR("An author's question with a clock of its own keeps it."));
    if (!changed) return;
    // The part's: the next courses'; a course's: its game's and its next games'.
    if (!in_session) setChoices(c);
    if (in_session && run_ && run_->game && !run_->game->reviewing()) {
        run_->choices = c;
        run_->game->setChoices(c.stops, c.clock_s);
        save();
        if (run_->phase == Phase::Asking || run_->phase == Phase::GameEnd) {
            if (run_->game->current())
                ask();
            else
                finish();
        }
    }
}

void CoursesPage::drawGameEnd() {
    auto& r          = *run_;
    const auto& p    = r.game->progress();
    const auto& tree = r.game->tree();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.25f);
    ImGui::TextUnformatted(trf("{} of {}", pointsText(p.points()), p.maxPoints()).c_str());
    ImGui::PopFont();
    ImGui::TextDisabled("%s", trn("{} question", "{} questions", p.answers.size(), p.answers.size()).c_str());
    if (p.questions == 0) {
        // Nothing to ask with these choices: an unannotated game at the annotator's moments, a game without questions
        // of its author's.
        wrapped(TR("No question in this game with these choices: no comment, symbol or variation of the annotator's, "
                   "or no question of the author's. Choose where it stops:"),
                true);
        drawChoices(true);
        if (!run_ || run_->phase != Phase::GameEnd) return;
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    if (ImGui::BeginTable("##course_answers", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn(TR("The game"));
        ImGui::TableSetupColumn(TR("You"));
        ImGui::TableSetupColumn(TR("Points"));
        ImGui::TableSetupColumn(TR("Hints"));
        ImGui::TableHeadersRow();
        for (const auto& [ply, a] : p.answers) {
            if (ply < 0 || ply >= static_cast<int>(tree.main.moves.size())) continue;
            const auto before = boardAt(tree.main, r.game->chess960(), ply);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushID(ply);
            if (ImGui::Selectable(moveWithSymbol(before, tree.main.moves[static_cast<std::size_t>(ply)]).c_str(),
                                  app_.sessionPly() == ply + 1, ImGuiSelectableFlags_SpanAllColumns))
                app_.showSessionPly(ply + 1);
            ImGui::PopID();
            ImGui::TableNextColumn();
            const auto move = a.move.empty() ? chess::Move::NO_MOVE : moveOn(before, a.move);
            ImGui::TextUnformatted(move == chess::Move::NO_MOVE ? TR("time up") : numbered(before, move).c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(a.points == 0       ? ui::WARN
                                                              : a.points >= a.max ? ui::GOOD
                                                                                  : ui::ACCENT),
                               "%d / %d", a.points, a.max);
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%d", a.hints);
        }
        ImGui::EndTable();
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    const auto missed = p.missed();
    const bool more   = r.game_at + 1 < r.games.size();
    if (more) {
        if (primaryButton(
                trf("The next game · {} · {}", trf("{} of {}", r.game_at + 2, r.games.size()), TR("Enter")).c_str())) {
            nextGame();
            return;
        }
    } else if (primaryButton((std::string(TR("Back to the Training page")) + " · " + TR("Enter")).c_str())) {
        closeCourse(true);
        return;
    }
    if (!missed.empty()) {
        ImGui::SameLine();
        if (ImGui::Button(
                trn("Review the {} missed question", "Review the {} missed questions", missed.size(), missed.size())
                    .c_str())) {
            reviewMissed();
            return;
        }
        tip(TR("The questions without a point, asked again; they also come back in the day's review."));
    }
    ImGui::TextDisabled("%s", TR("The whole game on the board: ← → Home End; a row shows its move."));
}

void CoursesPage::drawReviewEnd() {
    auto& r = *run_;
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.25f);
    ImGui::TextUnformatted(
        trn("{} course question reviewed", "{} course questions reviewed", r.reviewed, r.reviewed).c_str());
    ImGui::PopFont();
    ImGui::TextUnformatted(trf("{} with all their points", r.reviewed_right).c_str());
    ImGui::Dummy(ImVec2(0, px(4)));
    if (app_.reviewRunning()) {
        app_.drawReviewNext(keyboard::available() && keyboard::enterPressed());
        return;
    }
    if (primaryButton((std::string(TR("Back to the Training page")) + " · " + TR("Enter")).c_str()) ||
        (keyboard::available() && keyboard::enterPressed()))
        closeCourse(true);
}

// ---------------------------------------------------------------------------
// The Training page's part

TrainingKind::Part CoursesPage::part() const {
    return {TrainingPart::Courses, TR("Courses"), "courses", guide::topics::Courses};
}

const CourseProgress* CoursesPage::inProgress() {
    for (const auto* p : shelf().recent())
        if (!p->done()) return p;
    return nullptr;
}

std::string CoursesPage::progressLine(const CourseProgress& p) const {
    if (p.done()) {
        const auto missed = p.missed().size();
        return missed > 0 ? trn("done · {} question to review", "done · {} questions to review", missed, missed)
                          : trf("done · {} of {}", pointsText(p.points()), p.maxPoints());
    }
    return trf("{} questions of {} · {} of {}", p.answers.size(), p.questions, pointsText(p.points()), p.maxPoints());
}

void CoursesPage::drawTodayCards(TodayCards& cards) {
    const auto* p = inProgress();
    std::string stat;
    std::function<void()> then;
    if (p) {
        stat = trf("in progress: {} · {} questions of {} · Resume", shortTitle(p->title, 28), p->answers.size(),
                   p->questions);
        then = [this, key = p->key] { (void)resume(key); };
    } else {
        stat = trn("{} endgame lesson", "{} endgame lessons", lessonEndgames().size(), lessonEndgames().size());
    }
    cards.card("##training_kind_courses", ui::Icon::Comment, TR("Courses"),
               TR("Annotated games that ask “What would you play?” at the annotator's moments; the endgame lessons."),
               stat, then);
}

void CoursesPage::drawTodayChoice(bool&) {}

void CoursesPage::drawHomeLine() {
    if (!run_) return;
    std::string label;
    if (run_->review)
        label = trf("Courses to review: {} left", run_->cards.size() + (run_->phase == Phase::End ? 0 : 1));
    else if (run_->game)
        label = trf("Course “{}”: question {} of {}", run_->game->progress().title, run_->game->questionNumber(),
                    run_->game->questionCount());
    ImGui::TextUnformatted(label.c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Back to the course"))) app_.showSession();
}

void CoursesPage::drawPart() {
    const ui::TopicRegion topic(guide::topics::Courses);
    bool enter = keyboard::available() && keyboard::enterPressed();
    if (enter) {
        const auto owner = ImGui::GetID("##training_enter");
        ImGui::SetKeyOwner(ImGuiKey_Enter, owner);
        ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, owner);
    }
    wrapped(TR("An annotated game becomes a lesson: it goes on with the annotator's comments and variations, and "
               "stops at their moments to ask “What would you play?”. No engine judges: any legal move is taken, "
               "then the move played and what the annotator says of it are shown."),
            true);
    ImGui::Dummy(ImVec2(0, px(2)));
    drawInProgress(enter);
    ImGui::Dummy(ImVec2(0, px(4)));
    const float gap   = px(12);
    const float width = (ImGui::GetContentRegionAvail().x - 2 * gap) / 3.0f;
    drawShippedCard(width);
    ImGui::SameLine(0, gap);
    drawLessonsCard(width);
    ImGui::SameLine(0, gap);
    drawOwnCard(width);
    if (!part_error_.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", part_error_.c_str());
        ImGui::PopStyleColor();
    }
    if (const auto lock = app_.sessionLock(); !lock.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", lock.c_str());
        ImGui::PopStyleColor();
    }
    wrapped(TR("The progress is kept for each game in the profile's “courses” folder; “Ask the missed again” comes "
               "once every question has its answer, and the missed questions come back in the day's review."),
            true);
}

void CoursesPage::drawInProgress(bool& enter) {
    const auto recent = shelf().recent();
    if (recent.empty()) return;
    beginTinted("##courses_in_progress", ui::ACCENT);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("In progress"));
    ImGui::PopFont();
    const auto now = app_.now();
    bool first     = true;
    if (ImGui::BeginTable("##courses_recent", 4, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("title", ImGuiTableColumnFlags_WidthStretch, 2.2f);
        ImGui::TableSetupColumn("state", ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthStretch, 0.8f);
        ImGui::TableSetupColumn("go", ImGuiTableColumnFlags_WidthFixed, px(150));
        std::size_t shown = 0;
        for (const auto* p : recent) {
            if (shown++ >= 6) break;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            // The game, and the course it is in unless its name says it (a lesson's).
            const bool alone = p->course_title.empty() || p->course_title == p->title || p->games <= 1 ||
                               p->course.rfind("lesson:", 0) == 0;
            const auto name  = alone ? p->title : fmt::format("{} · {}", p->title, p->course_title);
            ImGui::TextUnformatted(name.c_str());
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", progressLine(*p).c_str());
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", whenText(p->updated, now).c_str());
            ImGui::TableNextColumn();
            ImGui::PushID(p->key.c_str());
            const bool done = p->done();
            const auto key  = p->key;
            if (!done && first) {
                // The most recent: Enter resumes it.
                if (primaryButton((std::string(TR("Resume")) + " · " + TR("Enter")).c_str()) || enter) {
                    enter = false;
                    first = false;
                    ImGui::PopID();
                    ImGui::EndTable();
                    endTinted();
                    (void)resume(key);
                    return;
                }
                first = false;
            } else if (done) {
                if (ImGui::Button(TR("Ask the missed again"))) {
                    ImGui::PopID();
                    ImGui::EndTable();
                    endTinted();
                    if (resume(key)) reviewMissed();
                    return;
                }
                tip(p->missed().empty() ? TR("Every question had its points: the answers, and the whole game.")
                                        : TR("The missed questions asked again."));
            } else if (ImGui::Button(TR("Resume"))) {
                ImGui::PopID();
                ImGui::EndTable();
                endTinted();
                (void)resume(key);
                return;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    endTinted();
}

void CoursesPage::drawShippedCard(float width) {
    ui::beginCard("##courses_shipped", ImVec2(width, 0));
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Shipped with RookStudio"));
    ImGui::PopFont();
    wrapped(TR("Games annotated by their authors in public-domain books: the moves checked, the variations turned "
               "into algebraic notation, the texts in English."),
            true);
    bool any = false;
    for (const auto& c : shippedCourses()) {
        if (c.lessons) continue;
        any = true;
        ImGui::PushID(c.id.c_str());
        std::size_t done = 0;
        for (const auto* p : shelf().ofCourse("shipped:" + c.id))
            if (p->done()) ++done;
        if (ImGui::Selectable(c.title.c_str())) (void)startShipped(c.id);
        tip(trf("{} · {} done · a click goes on with the first game not done.",
                trn("{} game", "{} games", c.games.size(), c.games.size()), done));
        ImGui::PopID();
    }
    if (!any) ImGui::TextDisabled("%s", TR("None in this build."));
    ui::endCard();
}

void CoursesPage::drawLessonsCard(float width) {
    const auto endgames = lessonEndgames();
    ui::beginCard("##courses_lessons", ImVec2(width, 0));
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(
        trn("The endgame lessons · {} lesson", "The endgame lessons · {} lessons", endgames.size(), endgames.size())
            .c_str());
    ImGui::PopFont();
    wrapped(TR("The positions of the theory explained one by one, in the order of the Endgames part, then played "
               "against the tables there."),
            true);
    // Two columns, in the catalogue's order down each.
    if (ImGui::BeginTable("##courses_lesson_list", 2, ImGuiTableFlags_SizingStretchSame)) {
        const std::size_t half = (endgames.size() + 1) / 2;
        for (std::size_t row = 0; row < half; ++row) {
            ImGui::TableNextRow();
            for (std::size_t col = 0; col < 2; ++col) {
                ImGui::TableNextColumn();
                const std::size_t i = col * half + row;
                if (i >= endgames.size()) continue;
                const auto& id = endgames[i];
                const auto* e  = endgameEntry(id);
                if (!e) continue;
                ImGui::PushID(id.c_str());
                const auto state = lessonState(id);
                const char* name = TR(e->name);
                if (ImGui::Selectable(name, false, 0, ImVec2(ImGui::CalcTextSize(name).x, 0))) (void)startLesson(id);
                tip(TR(e->idea));
                if (!state.empty()) {
                    ImGui::SameLine(0, px(6));
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(state == TR("done") ? ui::GOOD : ui::ACCENT),
                                       "%s", state.c_str());
                }
                ImGui::PopID();
            }
        }
        ImGui::EndTable();
    }
    ui::endCard();
}

void CoursesPage::drawOwnCard(float width) {
    ui::beginCard("##courses_own", ImVec2(width, 0));
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Your annotated games"));
    ImGui::PopFont();
    wrapped(TR("Any annotated game or file: a PGN, a game of a database, the Board's game. Ctrl+K “Study as a "
               "course” on the Board, or the right click on a game of a database's list."),
            true);
    if (primaryButton(TR("A file or a database…"))) ImGui::OpenPopup("##course_sources");
    if (ImGui::BeginPopup("##course_sources")) {
        if (ImGui::MenuItem(TR("A PGN file…")))
            app_.chooseCourseFile([this](const std::string& path) { (void)studyFile(path); });
        if (ImGui::MenuItem(TR("A game of a database…"))) app_.showDatabasesPage();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The Databases page: the right click on a game, “Study as a course”."));
        if (ImGui::MenuItem(TR("The Board's game"))) (void)studyBoardGame();
        ImGui::EndPopup();
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::TextDisabled("%s", TR("Where it stops, the clock:"));
    drawChoices(false);
    ui::endCard();
}

std::string CoursesPage::lessonState(const std::string& endgame) {
    const auto begun = shelf().ofCourse("lesson:" + endgame);
    if (begun.empty()) return {};
    // Its questions, counted once from its games.
    auto it = lesson_questions_.find(endgame);
    if (it == lesson_questions_.end()) {
        int n = 0;
        for (const auto& g : lessonGames(endgame))
            if (const auto read = study::readPgnGame(g); read.tree)
                n += static_cast<int>(study::courseStops(*read.tree, study::CourseStops::Moments).size());
        it = lesson_questions_.emplace(endgame, n).first;
    }
    std::size_t answered = 0, done = 0;
    for (const auto* p : begun) {
        answered += p->answers.size();
        if (p->done()) ++done;
    }
    if (done >= lessonGames(endgame).size()) return TR("done");
    if (answered == 0) return {};
    return trf("{} of {}", answered, std::max<std::size_t>(answered, static_cast<std::size_t>(it->second)));
}

// ---------------------------------------------------------------------------
// The palette, the --focus words

void CoursesPage::addCommands(const PaletteAdd& add, const std::string& training_view) {
    add(TR("Courses"), training_view, [this] { app_.showTrainingPage(TrainingPart::Courses); });
    if (!app_.sessionLock().empty()) return;
    {
        GameTree tree;
        std::string title;
        bool chess960 = false;
        if (!run_ && app_.boardTree(tree, title, chess960) && !tree.main.moves.empty())
            add(study::hasQuestions(tree) ? TR("Study as a course · the author's questions") : TR("Study as a course"),
                TR("Board"), [this] { (void)studyBoardGame(); });
    }
    if (const auto* p = inProgress())
        add(trf("Resume the course: {}", p->title), TR("Training"), [this, key = p->key] { (void)resume(key); });
    for (const auto& id : lessonEndgames())
        if (const auto* e = endgameEntry(id))
            add(trf("Endgame lesson: {}", TR(e->name)), TR("Training"), [this, id] { (void)startLesson(id); });
    for (const auto& c : shippedCourses())
        if (!c.lessons) add(trf("Course: {}", c.title), TR("Training"), [this, id = c.id] { (void)startShipped(id); });
    add(TR("Course: a PGN file…"), TR("Training"),
        [this] { app_.chooseCourseFile([this](const std::string& path) { (void)studyFile(path); }); });
    if (!run_ || app_.liveGameOn()) return;
    if (run_->phase == Phase::Answered) {
        add(TR("Course: next"), TR("Enter"), [this] { next(); });
        add(TR("Course: ask again"), TR("Course"), [this] { askAgain(); });
    }
    add(TR("Course: stop"), "Esc", [this] { closeCourse(true); });
}

void CoursesPage::playScript(const std::string& tokens) {
    // Comma-separated: UCI moves answered, next, again, hint, var0 to var9 (an annotator's variation played), game
    // (the game's move shown), timeout, end (the game's end).
    for (std::size_t at = 0; at <= tokens.size() && run_;) {
        const auto end = std::min(tokens.find(',', at), tokens.size());
        const auto t   = tokens.substr(at, end - at);
        at             = end + 1;
        if (t.empty()) continue;
        if (t == "next") {
            next();
        } else if (t == "again") {
            askAgain();
        } else if (t == "hint") {
            hint();
        } else if (t == "timeout") {
            timeOut();
        } else if (t == "game") {
            if (run_->phase == Phase::Answered) {
                run_->game_shown = true;
                showAnswerBoard();
            }
        } else if (t.size() == 4 && t.rfind("var", 0) == 0) {
            if (run_->game && run_->game->current()) {
                const auto vars = study::courseVariations(run_->game->tree(), run_->game->current()->ply);
                const auto i    = static_cast<std::size_t>(t[3] - '0');
                if (i < vars.size()) playVariation(vars[i]);
            }
        } else if (t == "end") {
            while (run_ && run_->game && run_->game->current() && run_->phase != Phase::GameEnd &&
                   run_->phase != Phase::End) {
                if (run_->phase == Phase::Asking) timeOut();
                next();
            }
        } else if (run_->game) {
            const auto board = boardAt(app_.sessionGame(), run_->game->chess960(), app_.sessionPly());
            if (const auto move = moveOn(board, t); move != chess::Move::NO_MOVE) answer(move);
        }
    }
}

void CoursesPage::addFocusWords(FocusWords& words, const std::string& w) {
    const auto after = [&](std::size_t n) { return w.substr(std::min(n, w.size())); };
    words.on({"course-file=*"}, [&] {
        // course-file=FILE[@STOPS][,TOKENS]: FILE's games as a course, stopping at STOPS (moments, white, black,
        // questions), then TOKENS played as course-script= plays them: one word for a capture.
        auto spec        = after(12);
        const auto comma = spec.find(',');
        const auto then  = comma == std::string::npos ? std::string() : spec.substr(comma + 1);
        spec             = spec.substr(0, comma);
        std::optional<study::CourseStops> stops;
        if (const auto at = spec.rfind('@'); at != std::string::npos && at > 1) {
            stops = stopsOfWord(spec.substr(at + 1));
            spec  = spec.substr(0, at);
        }
        if (studyFile(spec, stops)) playScript(then);
    });
    words.on({"course-script=*"}, [&] { playScript(after(14)); });
    words.on({"course-shipped=*"}, [&] { (void)startShipped(after(15)); });
    words.on({"course-lesson=*"}, [&] {  // course-lesson=ENDGAME[,TOKENS]
        const auto spec  = after(14);
        const auto comma = spec.find(',');
        if (startLesson(spec.substr(0, comma)) && comma != std::string::npos) playScript(spec.substr(comma + 1));
    });
    words.on({"course-board"}, [&] { (void)studyBoardGame(); });
    words.on({"course-move=*"}, [&] {
        if (!run_ || !run_->game) return;
        const auto board = boardAt(app_.sessionGame(), run_->game->chess960(), app_.sessionPly());
        if (const auto move = moveOn(board, after(12)); move != chess::Move::NO_MOVE) answer(move);
    });
    words.on({"course-hint=*"}, [&] {
        const int n = std::atoi(after(12).c_str());
        for (int i = 0; i < n; ++i) hint();
    });
    words.on({"course-next"}, [&] { next(); });
    words.on({"course-again"}, [&] { askAgain(); });
    words.on({"course-variation=*"}, [&] {
        if (!run_ || !run_->game || !run_->game->current()) return;
        const auto vars = study::courseVariations(run_->game->tree(), run_->game->current()->ply);
        const auto i    = static_cast<std::size_t>(std::atoi(after(17).c_str()));
        if (i < vars.size()) playVariation(vars[i]);
    });
    words.on({"course-timeout"}, [&] { timeOut(); });
    words.on({"course-end"}, [&] {
        if (!run_ || !run_->game) return;
        while (run_ && run_->game && run_->game->current() && run_->phase != Phase::GameEnd &&
               run_->phase != Phase::End) {
            if (run_->phase == Phase::Asking) timeOut();
            next();
        }
    });
}

}  // namespace fcg
