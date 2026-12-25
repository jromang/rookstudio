// Puzzles (#80, mockup M12, board 1), a module of its own out of App (#107; puzzles_page.hpp). A series runs on the
// Board page, whose column becomes the puzzle's, as the repertoires' training does: a puzzle from Lichess's database
// offline, from the batch of the user's Lichess account, or a puzzle missed asked again by the day's review. The states
// of the mockup: the question, right, wrong, the end of the series. The Training page's Puzzles part: the choice of
// puzzles, Lichess's database offline (its preparation, Update and Remove), the batch online, the results by theme.
//
// The keys of a question: a move played on the board, or typed (its letters open the move field); Alt+H a hint (the
// piece to play; the puzzle then counts as missed), Space "I don't know", Escape stops. After the answer, Enter goes on
// (or tries again after a wrong one), → plays the solution a move at a time, Alt+A the engine. On the Training page,
// Enter starts the puzzles once one of their choices was clicked; Ctrl+K has the page, each theme's puzzles and the
// database's commands.

#include "puzzles_page.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <map>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <study/game_tree.hpp>
#include <tour/util.hpp>

#include "board_text.hpp"
#include "board_view.hpp"
#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_account.hpp"
#include "lichess_months.hpp"
#include "lichess_profile.hpp"
#include "machines.hpp"
#include "mistakes.hpp"
#include "practical.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

// A batch's theme or opening, as the API names it (OnlineBatch::angle).
std::string angleName(const std::string& angle) {
    if (angle == "mix") return TR("Random");
    const auto themes = puzzleThemesShown();
    return std::find(themes.begin(), themes.end(), angle) != themes.end() ? puzzleThemeName(angle)
                                                                          : puzzleOpeningName(angle);
}

// A batch's difficulty, of the API's names.
std::string levelName(const std::string& level) {
    return level == "easiest"   ? TR("Easiest")
           : level == "easier"  ? TR("Easier")
           : level == "harder"  ? TR("Harder")
           : level == "hardest" ? TR("Hardest")
                                : TR("Your rating");
}

// "received at 09:14" today, "received yesterday" and the like else.
std::string timeOrDay(int64_t at, int64_t now);
std::string receivedText(int64_t at, int64_t now) {
    const auto when = timeOrDay(at, now);
    return when.find(':') != std::string::npos && when.size() == 5 ? trf("received at {}", when)
                                                                   : trf("received {}", when);
}

// "09:14" for a moment of today, else its day.
std::string timeOrDay(int64_t at, int64_t now) {
    const auto tt = static_cast<std::time_t>(at), tn = static_cast<std::time_t>(now);
    const auto tm = localTime(tt), today = localTime(tn);
    if (tm.tm_year != today.tm_year || tm.tm_yday != today.tm_yday) return ui::dayText(tt);
    char text[16] = "";
    std::strftime(text, sizeof text, "%H:%M", &tm);
    return text;
}

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using Clock       = std::chrono::steady_clock;
using PuzzlePhase = PuzzleRun::Phase;

double since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

// The opponent's reply comes after this: time to see the move that was right.
constexpr double REPLY_SECONDS = 0.5;
constexpr double RACE_REPLY_SECONDS = 0.25;  // a race's opponent answers sooner: its clock runs

// A race's name: "Timed, 3 min", "No mistakes", "Three errors" (with its clock when it has one).
std::string raceName(const RaceRules& rules) {
    switch (rules.kind) {
        case RaceKind::NoMistakes:
            return TR("No mistakes");
        case RaceKind::ThreeErrors:
            return rules.seconds > 0 ? trf("Three errors, {} min", rules.seconds / 60)
                                     : std::string(TR("Three errors"));
        case RaceKind::Timed:
            break;
    }
    return trf("Timed, {} min", rules.seconds / 60);
}

std::string clockText(double seconds) {
    const auto s = static_cast<int>(std::ceil(std::max(0.0, seconds)));
    return fmt::format("{}:{:02}", s / 60, s % 60);
}

// How much of its tone a tinted card takes: the answer's on the Board page, a card of the Training page.
constexpr ui::Tint SERIES_TINT{.fill = 0.10f};
constexpr ui::Tint PAGE_TINT{.fill = 0.08f};

// A tooltip for the item just drawn, also when it is disabled, its lines wrapped.
void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

using ui::beginTinted;
using ui::chip;
using ui::endTinted;
using ui::mix;
using ui::numbered;
using ui::primaryButton;
using ui::wrapped;

// A count in large figures over what it counts.
void bigCount(const std::string& n, const std::string& what) {
    ImGui::BeginGroup();
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.9f);
    ImGui::TextUnformatted(n.c_str());
    ImGui::PopFont();
    ImGui::TextDisabled("%s", what.c_str());
    ImGui::EndGroup();
}

// The space the profile's disk has left; 0 when it cannot be said.
uint64_t freeSpace(const fs::path& folder) {
    std::error_code ec;
    const auto info = fs::space(fs::exists(folder, ec) ? folder : folder.parent_path(), ec);
    return ec ? 0 : info.available;
}

// The game the board shows for a puzzle: from its position, the opponent's move, then `played` moves of the solution.
ReplayGame gameOf(const PuzzlePlay& play, std::size_t played) {
    ReplayGame game;
    game.start_fen = play.before.getFen();
    auto board     = play.before;
    std::vector<chess::Move> moves;
    if (!play.exercise()) moves.push_back(play.opponent);
    for (std::size_t i = 0; i < played && i < play.solution.size(); ++i) moves.push_back(play.solution[i]);
    for (const auto m : moves) {
        ReplayMove r;
        r.san   = chess::uci::moveToSan(board, m);
        r.move  = m;
        r.mover = board.sideToMove();
        game.moves.push_back(std::move(r));
        board.makeMove(m);
    }
    return game;
}

// The board after the opponent's move and `played` moves of the solution.
chess::Board boardOf(const PuzzlePlay& play, std::size_t played) {
    auto board = play.before;
    if (!play.exercise()) board.makeMove(play.opponent);
    for (std::size_t i = 0; i < played && i < play.solution.size(); ++i) board.makeMove(play.solution[i]);
    return board;
}

// The side that solves: the one after the opponent's move, or an exercise's side to move.
chess::Color solverOf(const PuzzlePlay& play) {
    return play.exercise() ? play.before.sideToMove() : ~play.before.sideToMove();
}

// "Fork, middlegame, short": a puzzle's themes in the words of the interface.
std::string themesText(const std::vector<std::string>& themes) {
    std::string out;
    for (const auto& t : themes) out += (out.empty() ? "" : ", ") + puzzleThemeName(t);
    return out;
}

// The theme a puzzle is shown with: its first in the page's order (the motifs before the phases and lengths).
std::string mainTheme(const std::vector<std::string>& themes, const std::string& otherwise) {
    for (const auto key : puzzleThemesShown())
        if (std::find(themes.begin(), themes.end(), key) != themes.end()) return puzzleThemeName(key);
    return themes.empty() ? otherwise : puzzleThemeName(themes.front());
}

// "1742 → 1751 (+9)".
std::string ratingChange(double before, double after) {
    const int b = static_cast<int>(std::lround(before)), a = static_cast<int>(std::lround(after));
    return fmt::format("{} → {} ({:+})", b, a, a - b);
}

// When a card comes back: "tomorrow", "in 6 days".
std::string whenText(int64_t seconds) {
    const auto days = std::max<int64_t>(1, (seconds + study::fsrs::DAY / 2) / study::fsrs::DAY);
    if (days == 1) return TR("tomorrow");
    return trn("in {} day", "in {} days", static_cast<uint64_t>(days), days);
}

// The themes offered first on the page, as chips: the motifs most asked for, then a mate and an ending.
constexpr std::string_view FIRST_THEMES[] = {"fork",        "pin",        "discoveredAttack", "mateIn2",
                                             "rookEndgame", "deflection", "hangingPiece",     "sacrifice"};

constexpr std::string_view OPENING_PREFIX = "opening:";

}  // namespace

PuzzlesPage::PuzzlesPage(PuzzlesContext& app)
    : app_(app),
      retries_([this](const std::string& host) { return app_.pausedFor(host); },
               [this](Retry what) { askAgain(what); }),
      offline_puzzles_(std::make_unique<OfflinePuzzles>(app.jobs(), app.profileDir() / "lichess-puzzles")),
      dashboard_(app, app.profileDir() / "puzzles") {}

PuzzlesPage::~PuzzlesPage() {
    // The puzzles by rating still counted: their tasks end in a moment, kept until then rather than waited for here.
    for (auto& [list, counting] : rating_counting_)
        if (counting.valid()) app_.jobs().park(std::move(counting));
}

bool PuzzlesPage::hidesAids() const {
    return puzzle_ && (puzzle_->phase == PuzzlePhase::Asking || puzzle_->phase == PuzzlePhase::Reply);
}

const char* PuzzlesPage::guideTopic() const {
    if (puzzle_ && puzzle_->race) return guide::topics::Races;
    if (puzzle_ && puzzle_->source == PuzzleRun::Source::Woodpecker) return guide::topics::Woodpecker;
    if (puzzle_ && puzzle_->source == PuzzleRun::Source::Collection) return guide::topics::Collections;
    return guide::topics::Puzzles;
}

// ---------------------------------------------------------------------------
// The user's puzzles, Lichess's database

PuzzleRecord& PuzzlesPage::puzzleRecord() {
    if (!puzzle_record_) puzzle_record_ = readPuzzleRecord(puzzlesFolder());
    return *puzzle_record_;
}

std::optional<int> PuzzlesPage::lichessPuzzleRating() const {
    if (const auto& g = online_batches_.glicko; g && g->rating > 0) return static_cast<int>(std::lround(g->rating));
    const auto* profile = app_.lichessProfile();
    if (app_.lichessAccount() && profile && profile->puzzle_rating > 0) return profile->puzzle_rating;
    return std::nullopt;
}

PuzzleRating PuzzlesPage::puzzleRating() {
    auto& r = puzzleRecord();
    if (r.rating) return *r.rating;
    std::optional<int> deviation;
    const auto* profile = app_.lichessProfile();
    if (profile && profile->puzzle_deviation > 0) deviation = profile->puzzle_deviation;
    return startingRating(app_.lichessAccount() ? lichessPuzzleRating() : std::nullopt, deviation);
}

void PuzzlesPage::startOffline(std::string source) {
    if (!offline_puzzles_ || offline_puzzles_->busy()) return;
    offline_puzzles_error_.clear();
    offline_puzzles_failure_ = {};
    offline_puzzles_note_.clear();
    offline_puzzles_since_ = Clock::now();
    offline_puzzles_from_  = 0;
    offline_puzzles_->start(std::move(source));
}

lichess::OnlineBatches& PuzzlesPage::onlineBatches() {
    if (!online_batches_loaded_) {
        online_batches_loaded_ = true;
        online_batches_        = lichess::loadOnlineBatches(puzzlesFolder());
    }
    return online_batches_;
}

void PuzzlesPage::saveOnlineBatches() {
    if (app_.scripted()) return;
    if (!lichess::saveOnlineBatches(puzzlesFolder(), online_batches_))
        Console::instance().add(
            trf("The puzzles of Lichess's batches could not be kept in {}", puzzlesFolder().string()), true);
}

std::optional<Notice> PuzzlesPage::onlineNotice() const {
    if (online_error_.empty()) return std::nullopt;
    // The batch's requests carry the token, which reads and writes puzzles; refused for want of a permission, the
    // token lacks it as far as Lichess knows, whatever the account says.
    auto access = app_.lichessAccess(lichess::SCOPE_PUZZLE_WRITE);
    if (online_failure_.net == lichess::NetError::Forbidden) std::erase(access.scopes, access.needs);
    return lichessNotice(online_failure_, online_error_, access,
                         retries_.state(Retry::PuzzleBatch, lichess::apiHost()));
}

void PuzzlesPage::repair(const Fix& fix) {
    if (!retries_.carryOut(fix)) app_.repair(fix);
}

void PuzzlesPage::askAgain(Retry what) {
    if (what != Retry::PuzzleBatch) return;
    // As "Try again now" did: the answers that were to go sent again, else a batch asked.
    online_retry_ = {};
    online_refused_token_.clear();
    online_error_.clear();
    online_failure_  = {};
    const auto& list = onlineBatches().list;
    if (std::any_of(list.begin(), list.end(), [](const auto& b) { return b.to_send; }))
        sendNextAnswers();
    else
        askOnlineBatch();
}

bool PuzzlesPage::puzzleScopes() const {
    const auto* account = app_.lichessAccount();
    return account && account->has(lichess::SCOPE_PUZZLE_READ) && account->has(lichess::SCOPE_PUZZLE_WRITE);
}

void PuzzlesPage::askPuzzleScopes() {
    const auto* account = app_.lichessAccount();
    if (app_.lichessLinking() || !account) return;
    auto scopes    = account->scopes;
    const auto add = [&](const char* scope) {
        if (std::find(scopes.begin(), scopes.end(), scope) == scopes.end()) scopes.emplace_back(scope);
    };
    add(lichess::SCOPE_PUZZLE_READ);
    add(lichess::SCOPE_PUZZLE_WRITE);
    app_.startLichessLink(scopes, account->username);
}

std::string PuzzlesPage::onlineAngle() const {
    if (puzzles_theme_.empty()) return "mix";
    return puzzles_theme_.rfind(OPENING_PREFIX, 0) == 0 ? puzzles_theme_.substr(OPENING_PREFIX.size()) : puzzles_theme_;
}

void PuzzlesPage::askOnlineBatch() {
    if (online_ask_.valid() || online_send_.valid() || !puzzleScopes()) return;
    auto& batches       = onlineBatches();
    online_asked_       = onlineAngle();
    online_asked_level_ = difficultyKey(puzzles_difficulty_);
    const auto* own     = batches.find(online_asked_);
    if (own && !own->done()) return;  // never in place of puzzles to solve or of answers to send
    if (batches.open() >= lichess::PUZZLE_BATCHES) return;
    online_error_.clear();
    online_error_of_.clear();
    online_failure_ = {};
    online_ask_ = std::async(std::launch::async, [token = app_.lichessAccount()->token, angle = online_asked_,
                                                  difficulty = online_asked_level_, stop = app_.jobs().cancelFlag()] {
        return lichess::puzzleBatch(token, angle, lichess::PUZZLE_BATCH, difficulty, stop.get());
    });
}

void PuzzlesPage::sendAnswers(const std::string& angle) {
    auto* batch = onlineBatches().find(angle);
    if (!batch || batch->waiting() == 0) return;
    batch->to_send = true;
    saveOnlineBatches();
    online_retry_ = {};  // the user asks: at once, whatever the last one said
    online_refused_token_.clear();
    sendNextAnswers();
}

void PuzzlesPage::sendNextAnswers() {
    if (online_send_.valid() || online_ask_.valid() || !puzzleScopes()) return;
    auto& list    = onlineBatches().list;
    const auto it = std::find_if(list.begin(), list.end(), [](const auto& b) { return b.to_send && b.waiting() > 0; });
    if (it == list.end()) return;
    online_error_.clear();
    online_error_of_.clear();
    online_failure_    = {};
    online_sent_       = it->angle;
    auto solutions     = it->unsent();
    online_sent_count_ = solutions.size();
    // No batch in the same answer: the next one is the user's to ask for (#257).
    online_send_ = std::async(std::launch::async, [token = app_.lichessAccount()->token, angle = it->angle,
                                                   difficulty = it->difficulty, solutions = std::move(solutions)] {
        return lichess::solvePuzzles(token, angle, solutions, 0, difficulty);
    });
}

void PuzzlesPage::leaveBatch(const std::string& angle) {
    online_leaving_.clear();
    onlineBatches().leave(angle);
    saveOnlineBatches();
    if (onlineBatches().find(angle)) sendAnswers(angle);
}

void PuzzlesPage::poll() {
    loadChoice();
    pollChecking();     // an answer the engine judges (#128)
    dashboard_.poll();  // the past puzzles found in the database (#155)
    // A race's clock (#128): it runs while a puzzle is asked, whatever page shows; a live game stops it (fair play).
    if (puzzle_ && puzzle_->race && !puzzle_->practice && !puzzle_->race->over() &&
        (puzzle_->phase == PuzzlePhase::Asking || puzzle_->phase == PuzzlePhase::Reply)) {
        auto& p        = *puzzle_;
        const auto now = Clock::now();
        if (!app_.liveGameOn()) raceTick(*p.race, std::chrono::duration<double>(now - p.ticked).count());
        p.ticked = now;
        if (p.race->over()) raceTimeUp();
    }
    if (offline_puzzles_) {
        if (isReady(offline_puzzles_update_)) {
            const auto size  = offline_puzzles_update_.get();
            const auto state = offline_puzzles_->state();
            if (size.failed())
                offline_puzzles_note_ = trf("The puzzles kept stay: {}.", lichess::describe(size));
            else if (!size.date.empty() && size.date == state.date)
                offline_puzzles_note_ = trf("Already the latest file, of {}.", size.date);
            else
                startOffline(lichess::puzzlesUrl());
        }
        if (const auto end = offline_puzzles_->finished()) {
            const auto state = offline_puzzles_->state();
            if (end->done()) {
                Console::instance().add(trf("Lichess's puzzles kept offline: {} puzzles, {}",
                                            ui::exactCount(state.puzzles), formatBytes(state.bytes)));
            } else if (end->failed()) {
                offline_puzzles_error_   = end->error;
                offline_puzzles_failure_ = end->net;
                Console::instance().add(trf("Lichess's puzzles offline: the preparation stopped: {}", end->error),
                                        true);
            }
        }
    }
    // Online: a Try again queued through the host's pause, asked once it is over; a batch asked for, results sent.
    retries_.poll();
    if (isReady(online_ask_)) {
        auto answer     = online_ask_.get();
        online_failure_ = answer.value ? lichess::Failure{} : static_cast<const lichess::Failure&>(answer);
        auto& batches   = onlineBatches();
        lichess::OnlineBatch b;
        b.angle      = online_asked_;
        b.difficulty = online_asked_level_;
        if (const auto* before = batches.find(b.angle)) b.rated = before->rated;
        b.received = app_.now();
        if (answer.value) {
            b.puzzles = std::move(answer.value->puzzles);
            if (answer.value->glicko) batches.glicko = answer.value->glicko;
        }
        const bool start = std::exchange(online_start_after_, false) && onlineAngle() == b.angle && !puzzle_;
        if (batches.add(std::move(b))) {
            saveOnlineBatches();
            if (start) startPuzzles();
        } else {
            online_error_ = answer.value ? std::string(TR("Lichess has no puzzle of this theme for you now."))
                                         : lichess::describe(answer);
        }
    }
    if (isReady(online_send_)) {
        auto answer     = online_send_.get();
        online_failure_ = answer.value ? lichess::Failure{} : static_cast<const lichess::Failure&>(answer);
        if (answer.value) {
            auto& batches = onlineBatches();
            if (answer.value->next.glicko) batches.glicko = answer.value->next.glicko;
            batches.took(online_sent_, online_sent_count_, app_.now());
            online_retry_ = {};
            saveOnlineBatches();
            Console::instance().add(trf("Lichess's puzzles: {} answers sent and taken", online_sent_count_));
        } else {
            online_error_    = lichess::describe(answer);
            online_error_of_ = online_sent_;
            // Kept: sent again by itself in a minute, unless Lichess refused the token. The last send that went
            // through stays said as it was.
            if (answer.net != lichess::NetError::Unauthorized && answer.net != lichess::NetError::Forbidden)
                online_retry_ = Clock::now() + std::chrono::seconds(61);
            else if (const auto* account = app_.lichessAccount())
                online_refused_token_ = account->token;
        }
    }
    // The token Lichess refused, the account linked again since (Link Lichess again…): the answers kept go with the
    // new one, by themselves, as they would have gone.
    if (const auto* account = app_.lichessAccount();
        account && !online_refused_token_.empty() && account->token != online_refused_token_) {
        online_refused_token_.clear();
        online_error_.clear();
        online_failure_ = {};
    }
    // Answers to send, one batch after the other; those not taken yet (a 429, a cut, the program closed meanwhile) sent
    // again. Not with a token Lichess refused.
    if (app_.lichessAccount() && online_refused_token_.empty() &&
        (online_retry_ == Clock::time_point{} || Clock::now() >= online_retry_)) {
        onlineBatches();
        sendNextAnswers();
        if (online_send_.valid()) online_retry_ = {};
    }
}

// ---------------------------------------------------------------------------
// The day's review, the other parts of the Training page

ReviewCount PuzzlesPage::reviewCount() {
    ReviewCount out;
    out.kind       = ReviewKind::Puzzles;
    const auto day = trainingDay(app_.now());
    const auto& r  = puzzleRecord();
    out.due        = cardsDue(r.cards, day.end);
    out.tomorrow   = cardsDue(r.cards, day.end + study::fsrs::DAY) - out.due;
    out.three_days = cardsDue(r.cards, day.end + 3 * study::fsrs::DAY) - out.due;
    // The collections' missed exercises, of those that send them to review (#128).
    for (const auto& c : collections()) {
        if (!c.review) continue;
        for (const auto& [place, card] : c.cards) {
            if (card.due <= day.end)
                ++out.due;
            else if (card.due <= day.end + study::fsrs::DAY)
                ++out.tomorrow;
            if (card.due > day.end && card.due <= day.end + 3 * study::fsrs::DAY) ++out.three_days;
        }
    }
    // The pace of the last answers.
    int64_t ms = 0, n = 0;
    for (auto it = r.results.rbegin(); it != r.results.rend() && n < 50; ++it, ++n)
        ms += std::min<int64_t>(it->ms, 120000);
    out.answer_ms = n > 0 ? ms / n : 0;
    return out;
}

std::string PuzzlesPage::reviewNextLabel(std::size_t) {
    const auto n = reviewCount().due;
    return trn("Next: {} missed puzzle", "Next: {} missed puzzles", n, ui::exactCount(n));
}

std::string PuzzlesPage::dueWords(std::size_t n) const { return trn("missed puzzle", "missed puzzles", n); }

const char* PuzzlesPage::reviewOnlyLabel() const { return TR("Only the puzzles"); }

void PuzzlesPage::drawHomeLine() {
    if (!puzzle_) {
        // The Woodpecker set under way (#128): its cycle to take up, or the next one, ready or when.
        auto* set = currentWoodpecker();
        if (!set || set->cycles.empty()) return;
        const auto* cycle = set->current();
        std::string label;
        if (cycle) {
            label =
                trf("Woodpecker · {} · cycle {} · {} left", set->name, set->cycles.size(), set->size() - cycle->done);
        } else {
            const auto ready = nextCycleReady(*set);
            label = ready > app_.now() ? trf("Woodpecker · {} · cycle {} ready {}", set->name, set->cycles.size() + 1,
                                             whenText(ready - app_.now()))
                                       : trf("Woodpecker · {} · cycle {} is ready", set->name, set->cycles.size() + 1);
        }
        ImGui::TextUnformatted(label.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(cycle ? TR("Resume##woodpecker") : TR("Start##woodpecker"))) startWoodpecker(set->id);
        return;
    }
    const auto& p    = *puzzle_;
    const auto label = p.phase != PuzzleRun::Phase::End
                           ? trf("Puzzles “{}”: {} of {}", p.title, std::min(p.done + 1, p.total), p.total)
                           : trf("Puzzles “{}”", p.title);
    ImGui::TextUnformatted(label.c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Back to the series"))) app_.showSession();
}

bool PuzzlesPage::startTheme(const std::string& theme) {
    loadChoice();
    puzzles_theme_ = theme;
    if (store()) {
        puzzles_online_ = false;
        startPuzzles();
        return true;
    }
    if (puzzleScopes()) {
        puzzles_online_ = true;
        startPuzzles();
        return true;
    }
    puzzles_online_ = false;
    return false;
}

void PuzzlesPage::addCommands(const PaletteAdd& add, const std::string& training_view) {
    loadChoice();
    add(TR("Puzzles"), training_view, [this] { app_.showTrainingPage(TrainingPart::Puzzles); });
    // "Your puzzles" (#155): its card, and a series of the theme the furthest under the rating.
    add(TR("Puzzles: your figures"), TR("Training"), [this] {
        app_.showTrainingPage(TrainingPart::Puzzles);
        dashboard_.focus();
    });
    if (const auto store = offline_puzzles_ ? offline_puzzles_->store() : nullptr; store && puzzleLock().empty()) {
        const auto rating = static_cast<int>(std::lround(puzzleRating().glicko.rating));
        if (const auto weakest = dashboard_.weakestTheme(puzzleRecord(), rating); weakest && store->themeList(*weakest))
            add(trf("Puzzles: your weakest theme, {}", puzzleThemeName(*weakest)), TR("Training"),
                [this, key = *weakest] {
                    puzzles_online_  = false;
                    from_collection_ = false;
                    puzzles_theme_   = key;
                    startPuzzles();
                });
    }
    if (offline_puzzles_) {
        const auto store = offline_puzzles_->store();
        // A range typed ("puzzles fork 1400-1600", #121): a series of each theme in it, at once.
        if (const auto range = puzzleRangeIn(app_.paletteQuery()); range && store && puzzleLock().empty()) {
            const auto words = fmt::format("{}-{}", range->first, range->second);
            const auto start = [this, range = *range](std::string theme) {
                puzzles_online_     = false;
                puzzles_theme_      = std::move(theme);
                puzzles_difficulty_ = PuzzleDifficulty::Range;
                puzzles_low_        = range.first;
                puzzles_high_       = range.second;
                startPuzzles();
            };
            add(trf("Puzzles: random · {}", words), TR("Training"), [start] { start({}); });
            for (const auto key : puzzleThemesShown()) {
                if (!store->themeList(key)) continue;
                add(trf("Puzzles: {} · {}", puzzleThemeName(key), words), TR("Training"),
                    [start, key = std::string(key)] { start(key); });
            }
        }
        if (store && puzzleLock().empty()) {
            add(TR("Puzzles: random"), TR("Training"), [this] {
                puzzles_online_ = false;
                puzzles_theme_.clear();
                startPuzzles();
            });
            for (const auto key : puzzleThemesShown()) {
                if (!store->themeList(key)) continue;
                add(trf("Puzzles: {}", puzzleThemeName(key)), TR("Training"), [this, key = std::string(key)] {
                    puzzles_online_ = false;
                    puzzles_theme_  = key;
                    startPuzzles();
                });
            }
        }
        // The races (#128), of the theme chosen.
        if (store && puzzleLock().empty()) {
            const auto race = [this](RaceKind kind, int seconds) {
                return [this, kind, seconds] {
                    puzzles_online_ = false;
                    how_            = raceModeKey(kind);
                    if (kind == RaceKind::Timed) timed_seconds_ = seconds;
                    if (kind == RaceKind::ThreeErrors) three_seconds_ = seconds;
                    beginRace(chosenRules());
                };
            };
            add(trf("Race: timed, {} min", 3), TR("Training"), race(RaceKind::Timed, 180));
            add(trf("Race: timed, {} min", 5), TR("Training"), race(RaceKind::Timed, 300));
            add(TR("Race: no mistakes"), TR("Training"), race(RaceKind::NoMistakes, 0));
            add(TR("Race: three errors"), TR("Training"), race(RaceKind::ThreeErrors, three_seconds_));
        }
        // Woodpecker (#128): the set under way, a new one.
        if (puzzleLock().empty()) {
            if (auto* set = currentWoodpecker())
                add(trf("Woodpecker: {}, cycle {}", set->name,
                        set->current() ? set->cycles.size() : set->cycles.size() + 1),
                    TR("Training"), [this, id = set->id] { startWoodpecker(id); });
            add(TR("Woodpecker: a new set…"), TR("Training"), [this] {
                app_.showTrainingPage(TrainingPart::Puzzles);
                puzzles_online_ = false;
                how_            = "woodpecker";
                woodpecker_new_ = true;
            });
        }
        if (offline_puzzles_->busy()) {
            add(TR("Cancel the download of Lichess's puzzles"), TR("Training"), [this] { offline_puzzles_->cancel(); });
        } else if (store) {
            add(TR("Update Lichess's puzzles"), TR("Training"), [this] {
                app_.showTrainingPage(TrainingPart::Puzzles);
                offline_puzzles_note_.clear();
                offline_puzzles_update_ = std::async(std::launch::async, [stop = app_.jobs().cancelFlag()] {
                    return evalsSize(lichess::puzzlesUrl(), stop.get());
                });
            });
            add(TR("Remove Lichess's puzzles…"), TR("Training"), [this] {
                app_.showTrainingPage(TrainingPart::Puzzles);
                offline_puzzles_remove_ = true;
            });
        } else {
            add(TR("Download Lichess's puzzles"), TR("Training"), [this] {
                app_.showTrainingPage(TrainingPart::Puzzles);
                startOffline(lichess::puzzlesUrl());
            });
        }
    }
    // The batches (#257): one taken up or asked for by its theme, the answers sent.
    if (puzzleScopes() && puzzleLock().empty()) {
        auto& batches    = onlineBatches();
        const auto start = [&](const std::string& angle, const std::string& theme) {
            const auto* b = batches.find(angle);
            auto label    = trf("Lichess puzzles: {}", angleName(angle));
            if (b && b->left() > 0) label += " · " + trn("{} puzzle left", "{} puzzles left", b->left(), b->left());
            add(label, "Lichess", [this, theme] {
                app_.showTrainingPage(TrainingPart::Puzzles);
                puzzles_online_  = true;
                from_collection_ = false;
                puzzles_theme_   = theme;
                startPuzzles();
            });
        };
        start("mix", {});
        for (const auto key : puzzleThemesShown()) start(std::string(key), std::string(key));
        std::size_t waiting = 0;
        for (const auto& b : batches.list) waiting += b.waiting();
        if (waiting > 0)
            add(trn("Send my {} answer to Lichess", "Send my {} answers to Lichess", waiting, waiting), "Lichess",
                [this] {
                    app_.showTrainingPage(TrainingPart::Puzzles);
                    puzzles_online_ = true;
                    for (auto& b : onlineBatches().list) b.to_send = b.waiting() > 0;
                    saveOnlineBatches();
                    online_retry_ = {};
                    online_refused_token_.clear();
                    sendNextAnswers();
                });
    }
    add(TR("Puzzles online, from my Lichess account"), "Lichess", [this] {
        app_.showTrainingPage(TrainingPart::Puzzles);
        puzzles_online_ = true;
    });
}

void PuzzlesPage::addFocusWords(FocusWords& words, const std::string& w) {
    words.on({"puzzles-online"}, [&] {  // the Training page's Puzzles part (#80), the puzzles online chosen
        app_.showTrainingPage(TrainingPart::Puzzles);
        puzzles_online_ = true;
    });
    words.on({"puzzles-file=*"}, [&] {  // puzzles-file=FILE: Lichess's puzzle database read from it
        app_.showTrainingPage(TrainingPart::Puzzles);
        startOffline(w.substr(13));
    });
    words.on({"puzzles-range=*"}, [&] {  // puzzles-range=LOW-HIGH: the Puzzles part, that range chosen (#121)
        loadChoice();
        app_.showTrainingPage(TrainingPart::Puzzles);
        if (const auto range = puzzleRangeIn(w.substr(14))) {
            puzzles_online_     = false;
            puzzles_difficulty_ = PuzzleDifficulty::Range;
            puzzles_low_        = range->first;
            puzzles_high_       = range->second;
        }
    });
    words.on({"puzzles-how=*"}, [&] {
        // puzzles-how=WAY: the Puzzles part, offline, solved that way (series, timed, no-mistakes, three-errors).
        loadChoice();
        app_.showTrainingPage(TrainingPart::Puzzles);
        puzzles_online_ = false;
        const auto way  = w.substr(12);
        if (way == "series" || way == "woodpecker" || raceKindOf(way)) how_ = way;
    });
    words.on({"puzzles-woodpecker"}, [&] {  // the Woodpecker set under way, its cycle at once
        loadChoice();
        if (auto* set = currentWoodpecker()) startWoodpecker(set->id);
    });
    words.on({"puzzles-race=*"}, [&] {
        // puzzles-race=MODE[-SECONDS]: a race of the offline puzzles at once ("timed-300", "no-mistakes").
        loadChoice();
        puzzles_online_ = false;
        auto spec       = w.substr(13);
        int seconds     = 180;
        const auto dash = spec.rfind('-');
        if (dash != std::string::npos && std::isdigit(static_cast<unsigned char>(spec[dash + 1]))) {
            seconds = std::atoi(spec.c_str() + dash + 1);
            spec    = spec.substr(0, dash);
        }
        const auto kind = raceKindOf(spec).value_or(RaceKind::Timed);
        beginRace(fcg::startRace({kind, seconds}).rules);
    });
    words.on({"puzzles-dashboard", "puzzles-dashboard=*"}, [&] {
        // puzzles-dashboard[=WHAT,…]: the Puzzles part's "Your puzzles" (#155); WHAT a period (today, 7, 30, 90, all),
        // openings, table, history, or open (the history, its latest puzzle missed shown).
        loadChoice();
        app_.showTrainingPage(TrainingPart::Puzzles);
        dashboard_.focus();
        std::string_view rest = w.size() > 18 ? std::string_view(w).substr(18) : std::string_view();
        while (!rest.empty()) {
            const auto comma = rest.find(',');
            const auto item  = rest.substr(0, comma);
            rest             = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
            if (const auto period = statsPeriodOf(item)) {
                dashboard_.setPeriod(*period);
            } else if (item == "openings") {
                dashboard_.setByOpening(true);
            } else if (item == "table") {
                dashboard_.showTable(true);
            } else if (item == "history" || item == "open") {
                dashboard_.showHistory(true);
                if (item == "open") {
                    const auto& record = puzzleRecord();
                    for (const auto i : dashboard_.stats(record).history)
                        if (!record.results[i].win) {
                            dashboard_.openPuzzle(i);
                            break;
                        }
                }
            }
        }
    });
    words.on({"puzzles-hint=*"}, [&] {
        // puzzles-hint=N: the ladder of hints of the puzzle asked climbed to its step N (#209), each step on the way.
        const int step = std::atoi(w.c_str() + 13);
        for (int i = 0; i < 4 && puzzle_ && puzzle_->ladder.shown < step; ++i) puzzleHint();
    });
    words.on({"puzzles-series", "puzzles-series=*"}, [&] {
        // puzzles-series[=THEME]: a series of the offline puzzles at once, of THEME (a Lichess key) or any.
        loadChoice();
        puzzles_online_ = false;
        puzzles_theme_  = w.size() > 15 ? w.substr(15) : std::string();
        startPuzzles();
    });
}

// ---------------------------------------------------------------------------
// The choice

void PuzzlesPage::loadChoice() {
    if (choice_loaded_) return;
    choice_loaded_      = true;
    choice_saved_       = readPuzzleChoice(puzzlesFolder());
    puzzles_theme_      = choice_saved_.theme;
    puzzles_difficulty_ = choice_saved_.difficulty;
    puzzles_low_        = choice_saved_.low;
    puzzles_high_       = choice_saved_.high;
    how_                = choice_saved_.how;
    timed_seconds_      = choice_saved_.timed_seconds;
    three_seconds_      = choice_saved_.three_seconds;
    from_collection_    = choice_saved_.from == "collection";
    collection_         = choice_saved_.collection;
    dashboard_.setPeriod(statsPeriodOf(choice_saved_.period).value_or(StatsPeriod::Month));
    dashboard_.setByOpening(choice_saved_.by_opening);
}

PuzzleChoice PuzzlesPage::choice() const {
    return {.theme         = puzzles_theme_,
            .difficulty    = puzzles_difficulty_,
            .low           = puzzles_low_,
            .high          = puzzles_high_,
            .how           = how_,
            .timed_seconds = timed_seconds_,
            .three_seconds = three_seconds_,
            .from          = from_collection_ ? "collection" : "offline",
            .collection    = collection_,
            .period        = statsPeriodKey(dashboard_.period()),
            .by_opening    = dashboard_.byOpening()};
}

void PuzzlesPage::saveChoice() {
    if (!choice_loaded_ || app_.scripted()) return;
    const auto now = choice();
    if (now == choice_saved_) return;
    choice_saved_ = now;  // a write that fails is not tried again each frame
    (void)writePuzzleChoice(puzzlesFolder(), now);
}

std::optional<int> PuzzlesPage::chosenList(const study::PuzzleStore& store) const {
    if (puzzles_theme_.empty()) return -1;
    if (std::string_view(puzzles_theme_).rfind(OPENING_PREFIX, 0) == 0)
        return store.openingList(puzzles_theme_.substr(OPENING_PREFIX.size()));
    return store.themeList(puzzles_theme_);
}

const std::vector<uint32_t>* PuzzlesPage::countsOf(int list) {
    const auto shared = store();
    if (!shared) return nullptr;
    if (shared.get() != counts_store_) {  // another store (Update): counted again
        counts_store_ = shared.get();
        rating_counts_.clear();
        for (auto& [l, counting] : rating_counting_)
            if (counting.valid()) app_.jobs().park(std::move(counting));
        rating_counting_.clear();
    }
    if (const auto it = rating_counts_.find(list); it != rating_counts_.end()) return &it->second;
    auto& counting = rating_counting_[list];
    if (!counting.valid()) {
        counting = std::async(std::launch::async, [shared, list] { return shared->ratingCounts(list); });
    } else if (isReady(counting)) {
        auto& counts = rating_counts_[list] = counting.get();
        rating_counting_.erase(list);
        return &counts;
    }
    return nullptr;
}

std::optional<std::size_t> PuzzlesPage::rangeLeft() {
    const auto shared = store();
    if (!shared || puzzles_online_ || puzzles_difficulty_ != PuzzleDifficulty::Range) return std::nullopt;
    const auto list = chosenList(*shared);
    return list ? rangeLeftOf(*shared, *list) : std::nullopt;
}

std::optional<std::size_t> PuzzlesPage::rangeLeftOf(const study::PuzzleStore& store, int list) {
    const auto* counts = countsOf(list);
    if (!counts) return std::nullopt;
    const auto [low, high] = puzzleRangeRatings(puzzles_low_, puzzles_high_);
    const auto& record     = puzzleRecord();
    const std::tuple<int, int, int, std::size_t> key{list, low, high, record.seen.size()};
    if (key == left_key_) return left_count_;
    left_key_       = key;
    std::size_t all = 0;
    for (int r = low; r <= high && r < static_cast<int>(counts->size()); ++r)
        all += (*counts)[static_cast<std::size_t>(r)];
    if (all <= 1000) {
        // Few: each one looked at, the seen ones left out as a pick leaves them.
        left_count_ = store.countBetween(
            list, low, high, [&](const std::string& id) { return record.seen.count(id) > 0; }, SIZE_MAX);
    } else {
        // Many: the ones seen of the range and the theme, as the results say them, taken off.
        std::set<std::string> seen;
        for (const auto& r : record.results) {
            if (r.rating < low || r.rating > high) continue;
            if (!puzzles_theme_.empty() &&
                std::find(r.themes.begin(), r.themes.end(), puzzles_theme_) == r.themes.end())
                continue;
            seen.insert(r.id);
        }
        left_count_ = all - std::min(all, seen.size());
    }
    return left_count_;
}

// ---------------------------------------------------------------------------
// A series

std::string PuzzlesPage::puzzleLock() const { return app_.sessionLock(); }

void PuzzlesPage::startPuzzles() {
    if (!puzzleLock().empty()) return;
    loadChoice();
    saveChoice();
    auto run = std::make_unique<PuzzleRun>();
    if (puzzles_online_) {
        if (!puzzleScopes()) return;
        auto* batch = onlineBatches().find(onlineAngle());
        if (!batch || batch->done()) {
            askOnlineBatch();
            online_start_after_ = online_ask_.valid();
            return;
        }
        if (batch->left() == 0) return sendAnswers(batch->angle);
        run->source = PuzzleRun::Source::Online;
        run->angle  = batch->angle;
        run->title  = angleName(batch->angle);
        for (const auto& p : batch->puzzles)
            if (!batch->answered(p.id)) run->puzzles.push_back(p);
    } else {
        const auto store = offline_puzzles_ ? offline_puzzles_->store() : nullptr;
        if (!store) return;
        int list = -1;
        if (!puzzles_theme_.empty()) {
            const auto opening = std::string_view(puzzles_theme_).rfind("opening:", 0) == 0;
            const auto found =
                opening ? store->openingList(puzzles_theme_.substr(8)) : store->themeList(puzzles_theme_);
            if (!found) {
                app_.toast(trf("No puzzle of “{}” in this database.", puzzleThemeName(puzzles_theme_)));
                return;
            }
            list = *found;
        }
        const auto& seen = puzzleRecord().seen;
        const auto skip  = [&](const std::string& id) { return seen.count(id) > 0; };
        const auto seed  = static_cast<uint64_t>(Clock::now().time_since_epoch().count());
        const bool range = puzzles_difficulty_ == PuzzleDifficulty::Range;
        std::vector<uint32_t> picked;
        if (range) {
            // A range of the user's (#121): within it only, at random, a shorter series when it holds fewer.
            const auto [low, high] = puzzleRangeRatings(puzzles_low_, puzzles_high_);
            picked                 = store->pickBetween(list, low, high, PUZZLE_SERIES, skip, seed);
        } else {
            const int rating =
                static_cast<int>(std::lround(puzzleRating().glicko.rating)) + difficultyOffset(puzzles_difficulty_);
            picked = store->pick(list, rating, PUZZLE_SERIES, skip, seed);
        }
        for (const auto k : picked) run->puzzles.push_back(store->puzzle(k));
        run->source = PuzzleRun::Source::Offline;
        run->title  = puzzles_theme_.empty() ? std::string(TR("Random"))
                      : std::string_view(puzzles_theme_).rfind("opening:", 0) == 0
                          ? puzzleOpeningName(puzzles_theme_.substr(8))
                          : puzzleThemeName(puzzles_theme_);
        if (range) run->title += " · " + puzzleRangeText(puzzles_low_, puzzles_high_);
    }
    if (run->puzzles.empty()) {
        app_.toast(TR("No puzzle left of this choice: every one was seen."));
        return;
    }
    startPuzzleRun(std::move(run));
}

bool PuzzlesPage::startReview() {
    if (!puzzleLock().empty()) return false;
    const auto day = trainingDay(app_.now());
    auto run       = std::make_unique<PuzzleRun>();
    run->source    = PuzzleRun::Source::Review;
    run->title     = TR("Puzzles to review");
    // The longest overdue first.
    std::vector<const PuzzleCard*> due;
    for (const auto& [id, c] : puzzleRecord().cards)
        if (c.card.due <= day.end) due.push_back(&c);
    std::sort(due.begin(), due.end(), [](const auto* a, const auto* b) { return a->card.due < b->card.due; });
    for (const auto* c : due) run->puzzles.push_back(c->puzzle);
    // Then the collections' exercises due (#128), each at the place of a puzzle that stands for it.
    for (const auto& c : collections()) {
        if (!c.review) continue;
        for (const auto& [place, card] : c.cards) {
            if (card.due > day.end || place >= c.exercises.size()) continue;
            if (run->exercises.size() < run->puzzles.size()) run->exercises.resize(run->puzzles.size());
            if (run->places.size() < run->puzzles.size()) run->places.resize(run->puzzles.size());
            study::Puzzle stand;
            stand.id  = c.id + "#" + std::to_string(place);
            stand.fen = c.exercises[place].fen;
            run->puzzles.push_back(std::move(stand));
            run->exercises.push_back(c.exercises[place]);
            run->places.emplace_back(c.id, place);
        }
    }
    if (run->puzzles.empty()) return false;
    startPuzzleRun(std::move(run));
    return true;
}

void PuzzlesPage::startPuzzleRun(std::unique_ptr<PuzzleRun> run) {
    for (std::size_t i = 0; i < run->puzzles.size(); ++i) run->queue.push_back(i);
    run->total        = run->puzzles.size();
    run->rating_start = puzzleRating().glicko.rating;
    // The Board taken, the session that holds it closed (the day's review going on): the game on the board goes among
    // the recent games (Ctrl+Tab), given back after the series; with the answer, the tree rather than the notation's
    // editing.
    const auto taken = app_.takeBoard(trf("Puzzles · {}", run->title), true);
    run->aside       = taken.aside;
    run->flip        = taken.flip;
    run->tab         = taken.tab;
    run->started     = Clock::now();
    puzzle_          = std::move(run);
    askPuzzle();
}

void PuzzlesPage::showPuzzlePosition(std::size_t index, std::size_t played) {
    auto& p = *puzzle_;
    if (index != p.current || !p.play) return;
    app_.showSessionGame(gameOf(*p.play, played));
}

void PuzzlesPage::askPuzzle() {
    auto& p = *puzzle_;
    while (!p.queue.empty()) {
        p.current = p.queue.front();
        p.play    = playOf(p, p.current);
        if (p.play) break;
        p.queue.pop_front();  // its moves do not play: left out
        p.total = p.total > 0 ? p.total - 1 : 0;
    }
    if (p.queue.empty()) return endOfQueue();
    p.again = std::any_of(p.outcomes.begin(), p.outcomes.end(), [&](const auto& o) { return o.puzzle == p.current; });
    p.step  = 0;
    p.retry = p.shown = p.hovered = p.next_again = false;
    p.hinted                                     = 0;
    p.ladder                                     = {};
    p.ladder_step                                = static_cast<std::size_t>(-1);
    p.solution_shown                             = 0;
    p.played.clear();
    p.phase = PuzzlePhase::Asking;
    showPuzzlePosition(p.current, 0);
    // From the side of the one who solves it.
    app_.setFlip(solverOf(*p.play) == chess::Color::BLACK);
    p.asked = Clock::now();
    p.judged = p.admitted = false;
    p.best_move.clear();
    p.check_error.clear();
    judge_stage_ = 0;
}

void PuzzlesPage::puzzleAnswer(chess::Move move) {
    auto& p = *puzzle_;
    if (p.phase != PuzzlePhase::Asking || !p.play || app_.liveGameOn()) return;
    const int ply = app_.sessionPly();
    if (ply != static_cast<int>(p.play->first() + p.step)) return;  // the question's position only
    const auto board  = boardAt(app_.sessionGame(), false, ply);
    const auto answer = judgeMove(*p.play, p.step, board, move);
    // An exercise's line followed (a PGN's variation): its moves the solution from now on.
    if (p.play->exercise() && (answer == PuzzleAnswer::Right || answer == PuzzleAnswer::Solved))
        if (const auto k = followedLine(*p.play, p.step, move)) p.play->solution = p.play->lines[*k];
    p.played          = chess::uci::moveToSan(board, move);
    p.played_move     = move;
    app_.playSessionMove(move);
    app_.dropPick();
    app_.dropTypedMove();
    if (answer == PuzzleAnswer::Check) return startChecking();  // the engine says (#128)
    if (p.race && !p.practice) {  // a race: no pause on the answer, the next puzzle at once
        if (answer == PuzzleAnswer::Right) {
            ++p.step;
            p.phase    = PuzzlePhase::Reply;
            p.reply_at = Clock::now();
        } else {
            raceAnswered(answer == PuzzleAnswer::Solved);
        }
        return;
    }
    switch (answer) {
        case PuzzleAnswer::Right:
            ++p.step;
            p.phase    = PuzzlePhase::Reply;
            p.reply_at = Clock::now();
            break;
        case PuzzleAnswer::Solved:
            p.step     = p.play->solution.size();
            p.answered = Clock::now();
            // After the moment or the idea, solved (graded hard, no rating gain); after the piece or the move, missed.
            if (!p.retry && !p.practice) puzzleGrade(puzzleHintCost(p.hinted) != PuzzleHintCost::Missed);
            p.phase = PuzzlePhase::Right;
            break;
        case PuzzleAnswer::Wrong:
            p.answered = Clock::now();
            if (!p.retry && !p.practice) puzzleGrade(false);
            p.phase = PuzzlePhase::Wrong;
            break;
        case PuzzleAnswer::Check:  // the engine's, above
            break;
    }
}

void PuzzlesPage::puzzleGrade(bool win) {
    auto& p = *puzzle_;
    if (p.source == PuzzleRun::Source::Woodpecker) {  // its cycle's: no rating, no review (#128)
        p.seconds = since(p.asked);
        return woodpeckerGrade(win);
    }
    if (p.exerciseAt(p.current)) {  // a collection's: no rating, its results kept with it
        p.seconds = since(p.asked);
        recordExercise(win);
        if (!p.again) {
            p.outcomes.push_back({p.current, win, win ? std::string() : p.played});
            ++p.done;
        }
        return;
    }
    const auto& puzzle  = p.puzzles[p.current];
    p.seconds           = since(p.asked);
    const auto now      = app_.now();
    auto& record        = puzzleRecord();
    const bool scripted = app_.scripted();  // a run for screenshots leaves the profile as it was
    PuzzleResult result;
    result.id     = puzzle.id;
    result.at     = now;
    result.win    = win;
    result.rating = puzzle.rating;
    result.themes = puzzle.themes;
    result.ms     = static_cast<int64_t>(std::min(p.seconds, 600.0) * 1000);
    result.hints  = p.hinted;
    // Solved after the moment or the idea (#209): graded hard, the rating left as it is.
    const bool rated = !win || p.hinted == 0;
    // The puzzle itself, for "Your puzzles" (#155), with the move played when it was missed.
    result.openings = puzzle.openings;
    result.fen      = puzzle.fen;
    result.moves    = puzzle.moves;
    result.game     = puzzle.game;
    if (!win && !p.played.empty()) result.played = chess::uci::moveToUci(p.played_move);
    switch (p.source) {
        case PuzzleRun::Source::Offline: {
            const auto before = puzzleRating();
            const auto after  = rated ? ratedAfter(before, puzzle.rating, puzzle.deviation, win, now) : before;
            record.rating     = after;
            p.rating_before   = before.glicko.rating;
            p.rating_after    = after.glicko.rating;
            result.before     = p.rating_before;
            result.after      = p.rating_after;
            if (!scripted && rated) (void)writePuzzleRating(puzzlesFolder(), after);
            break;
        }
        case PuzzleRun::Source::Online:
            result.online = true;
            if (auto* batch = onlineBatches().find(p.angle)) {
                batch->answer(puzzle.id, win, rated);  // the last one sends them all, in one request
                saveOnlineBatches();
                if (batch->complete()) sendNextAnswers();
            }
            break;
        case PuzzleRun::Source::Review: {
            result.review = true;
            auto it       = record.cards.find(puzzle.id);
            if (it == record.cards.end()) break;
            // Right Good, after the moment or the idea Hard (#209: a hint used to make it missed, Again, and this grade
            // could not happen), wrong or after the piece Again: a puzzle of several moves takes its time, unlike a
            // repertoire's move, so the time does not make it hard.
            const auto rating = puzzleReviewGrade(win, p.hinted);
            it->second.card   = trainingScheduler().review(it->second.card, rating, now);
            p.next_review     = it->second.card.due;
            // Back within the hour (missed again): asked again a few puzzles later in the series.
            p.next_again = it->second.card.due - now < study::TrainingSession::AGAIN_WITHIN;
            if (p.next_again) {
                const auto at = std::min<std::size_t>(p.queue.size(), 1 + study::TrainingSession::AGAIN_AFTER);
                p.queue.insert(p.queue.begin() + static_cast<std::ptrdiff_t>(at), p.current);
            }
            if (!scripted) (void)writePuzzleCards(puzzlesFolder(), record.cards);
            break;
        }
        case PuzzleRun::Source::Collection:  // its exercises, above
        case PuzzleRun::Source::Woodpecker:
            break;
    }
    // Missed: a card of the day's review, back tomorrow.
    if (!win && p.source != PuzzleRun::Source::Review) {
        record.cards[puzzle.id] = missedCard(puzzle, now, trainingDayEnd(now), trainingScheduler());
        p.next_review           = record.cards[puzzle.id].card.due;
        if (!scripted) (void)writePuzzleCards(puzzlesFolder(), record.cards);
    }
    record.add(result);
    if (!scripted) appendPuzzleResult(puzzlesFolder(), result);
    if (!p.again) {
        p.outcomes.push_back({p.current, win, win ? std::string() : p.played});
        ++p.done;
    }
}

void PuzzlesPage::puzzleDontKnow() {
    auto& p = *puzzle_;
    if (p.phase != PuzzlePhase::Asking || app_.liveGameOn()) return;
    p.played.clear();
    p.answered = Clock::now();
    if (!p.retry && !p.practice) puzzleGrade(false);
    p.shown          = true;
    p.solution_shown = p.step;
    app_.dropTypedMove();
    p.phase = PuzzlePhase::Wrong;
}

void PuzzlesPage::puzzleRetry() {
    auto& p = *puzzle_;
    if (p.phase != PuzzlePhase::Wrong || !p.play) return;
    showPuzzlePosition(p.current, p.step);
    p.phase = PuzzlePhase::Asking;
    p.retry = true;
    p.shown = false;
    p.ladder.shown = 0;  // its steps again from the first, the puzzle no longer counting
    p.played.clear();
    p.asked = Clock::now();
}

void PuzzlesPage::syncLadder() {
    auto& p = *puzzle_;
    if (!p.play || p.ladder_step == p.step) return;
    p.ladder      = puzzleLadder(*p.play, p.step, p.puzzles[p.current].themes);
    p.ladder_step = p.step;
}

void PuzzlesPage::puzzleHint() {
    if (!puzzle_) return;
    auto& p = *puzzle_;
    if (p.phase != PuzzlePhase::Asking || !p.play || (p.race && !p.practice) || app_.liveGameOn()) return;
    syncLadder();
    if (p.ladder.climb()) p.hinted = std::max(p.hinted, p.ladder.shown);
}

void PuzzlesPage::puzzleSolutionStep() {
    auto& p = *puzzle_;
    if ((p.phase != PuzzlePhase::Wrong && p.phase != PuzzlePhase::End) || !p.play) return;
    if (!p.shown) {
        p.shown          = true;
        p.solution_shown = p.step;
    }
    if (p.solution_shown < p.play->solution.size()) ++p.solution_shown;
    showPuzzlePosition(p.current, p.solution_shown);
}

void PuzzlesPage::puzzleNext() {
    auto& p = *puzzle_;
    if (!p.queue.empty()) p.queue.pop_front();
    if (p.queue.empty()) return endOfQueue();
    askPuzzle();
}

void PuzzlesPage::endOfQueue() {
    auto& p = *puzzle_;
    if (p.replay) return closePuzzles(true);  // a puzzle of "Your puzzles" played again: back to its card (#155)
    if (!p.race || p.practice || p.race->over()) return finishPuzzles(false);
    p.race->end = RaceState::End::NoPuzzle;
    raceFinish();
}

void PuzzlesPage::finishPuzzles(bool stopped) {
    auto& p        = *puzzle_;
    p.phase        = PuzzlePhase::End;
    p.stopped      = stopped;
    p.took         = since(p.started);
    p.missed_shown = -1;
    app_.dropPick();
    app_.dropTypedMove();
}

void PuzzlesPage::reviewMissedPuzzles() {
    auto& p = *puzzle_;
    std::deque<std::size_t> missed;
    for (const auto& o : p.outcomes)
        if (!o.win && !o.cut && !o.skipped) missed.push_back(o.puzzle);
    if (missed.empty()) return;
    p.queue    = std::move(missed);
    p.practice = true;  // their cards stay as they are: back tomorrow
    p.stopped  = false;
    p.started  = Clock::now();
    askPuzzle();
}

void PuzzlesPage::closePuzzles(bool to_training) {
    if (!puzzle_) return;
    if (to_training) {
        app_.stopReview();
        app_.setEnterStartsPuzzles(false);  // back on the page, Enter reviews again
    }
    BoardTaken taken;
    taken.aside = puzzle_->aside;
    taken.flip  = puzzle_->flip;
    taken.tab   = puzzle_->tab;
    puzzle_.reset();
    app_.giveBoardBack(taken, to_training);  // the series' position is no game to remember
}

void PuzzlesPage::dropPuzzles() {
    BoardTaken taken;
    taken.aside = puzzle_->aside;
    taken.flip  = puzzle_->flip;
    taken.tab   = puzzle_->tab;
    puzzle_.reset();
    app_.stopReview();
    app_.leaveBoard(taken);  // the game that comes takes the board; the one put aside stays among the recent ones
}

// ---------------------------------------------------------------------------
// A race (#128)

RaceRules PuzzlesPage::chosenRules() const {
    const auto kind = raceKindOf(how_).value_or(RaceKind::Timed);
    RaceRules rules{kind, kind == RaceKind::Timed         ? timed_seconds_
                          : kind == RaceKind::ThreeErrors ? three_seconds_
                                                          : 0};
    return startRace(rules).rules;  // as a race keeps them
}

std::vector<RaceResult>& PuzzlesPage::raceResults() {
    if (!race_results_) race_results_ = readRaceResults(puzzlesFolder());
    return *race_results_;
}

std::unique_ptr<PuzzleRun> PuzzlesPage::makeRace(RaceRules rules) {
    const auto store = offline_puzzles_ ? offline_puzzles_->store() : nullptr;
    if (!store) return nullptr;
    const auto list = chosenList(*store);
    if (!list) {
        app_.toast(trf("No puzzle of “{}” in this database.", puzzleThemeName(puzzles_theme_)));
        return nullptr;
    }
    auto run         = std::make_unique<PuzzleRun>();
    run->source      = PuzzleRun::Source::Offline;
    run->race        = startRace(rules);
    run->scope       = puzzles_theme_;
    run->user_rating = static_cast<int>(std::lround(puzzleRating().glicko.rating));
    const auto now   = app_.now();
    const auto& kept = raceResults();
    run->record      = raceRecords(kept, raceModeKey(run->race->rules.kind), run->race->rules.seconds, run->scope,
                                   trainingDayEnd(now) - 24 * 3600, now)
                           .ever;
    // Those raced in the past month come last.
    const auto month  = racedSince(kept, now - 30 * 24 * 3600);
    const auto seed   = static_cast<uint64_t>(Clock::now().time_since_epoch().count());
    const auto picked = pickRacePuzzles(
        *store, *list, run->user_rating, RACE_PUZZLES, [&](const std::string& id) { return month.count(id) > 0; },
        seed);
    for (const auto k : picked) run->puzzles.push_back(store->puzzle(k));
    if (run->puzzles.empty()) {
        app_.toast(TR("No puzzle of this choice near your rating."));
        return nullptr;
    }
    run->title = raceName(run->race->rules);
    if (!puzzles_theme_.empty())
        run->title += " · " + (std::string_view(puzzles_theme_).rfind(OPENING_PREFIX, 0) == 0
                                   ? puzzleOpeningName(puzzles_theme_.substr(OPENING_PREFIX.size()))
                                   : puzzleThemeName(puzzles_theme_));
    return run;
}

bool PuzzlesPage::beginRace(RaceRules rules) {
    if (!puzzleLock().empty()) return false;
    loadChoice();
    auto run = makeRace(rules);
    if (!run) return false;
    saveChoice();
    startPuzzleRun(std::move(run));
    if (puzzle_) puzzle_->ticked = Clock::now();
    return true;
}

void PuzzlesPage::raceAgain() {
    auto& p   = *puzzle_;
    auto next = makeRace(p.race->rules);
    if (!next) return;
    // The board kept as the first race took it.
    next->aside = p.aside;
    next->flip  = p.flip;
    next->tab   = p.tab;
    for (std::size_t i = 0; i < next->puzzles.size(); ++i) next->queue.push_back(i);
    next->total        = next->puzzles.size();
    next->rating_start = p.rating_start;
    next->started = next->ticked = Clock::now();
    puzzle_                      = std::move(next);
    askPuzzle();
}

void PuzzlesPage::raceGrade(bool win) {
    auto& p            = *puzzle_;
    const auto& puzzle = p.puzzles[p.current];
    p.seconds          = since(p.asked);
    PuzzleRun::Outcome outcome;
    outcome.puzzle  = p.current;
    outcome.win     = win;
    outcome.played  = win ? std::string() : p.played;
    outcome.seconds = p.seconds;
    const int delta = win ? raceRight(*p.race) : raceWrong(*p.race);
    if (win && p.exerciseAt(p.current)) recordExercise(true);
    const auto name = mainTheme(puzzle.themes, TR("Puzzle"));
    if (win) {
        p.hardest = std::max(p.hardest, puzzle.rating);
        if (delta > 0) p.events.push_front({delta, true, trf("five right in a row ({}, {})", name, puzzle.rating)});
    } else {
        std::string text = trf("{}, {}", name, puzzle.rating);
        if (p.play && p.step < p.play->solution.size()) {
            const auto question = boardOf(*p.play, p.step);
            text += " · " + trf("you: {} · the solution: {}", numbered(question, p.played_move),
                                numbered(question, p.play->solution[p.step]));
        }
        p.events.push_front({delta, false, text});
        // Missed: a card of the day's review, back tomorrow; the user's rating stays as it is.
        if (p.exerciseAt(p.current)) {
            recordExercise(false);
        } else if (!app_.scripted()) {
            const auto now          = app_.now();
            auto& record            = puzzleRecord();
            record.cards[puzzle.id] = missedCard(puzzle, now, trainingDayEnd(now), trainingScheduler());
            (void)writePuzzleCards(puzzlesFolder(), record.cards);
        }
    }
    while (p.events.size() > 4) p.events.pop_back();
    p.outcomes.push_back(outcome);
    ++p.done;
    p.stop_asked = false;
}

void PuzzlesPage::raceAnswered(bool win) {
    auto& p    = *puzzle_;
    p.answered = Clock::now();
    raceGrade(win);
    if (p.race->over()) return raceFinish();
    puzzleNext();
}

void PuzzlesPage::raceSkipPuzzle() {
    auto& p = *puzzle_;
    if (p.phase != PuzzlePhase::Asking || !raceSkip(*p.race)) return;
    PuzzleRun::Outcome outcome;
    outcome.puzzle  = p.current;
    outcome.skipped = true;
    outcome.seconds = since(p.asked);
    p.outcomes.push_back(outcome);
    ++p.done;
    const auto& puzzle = p.puzzles[p.current];
    p.events.push_front({0, true, trf("skipped ({}, {})", mainTheme(puzzle.themes, TR("Puzzle")), puzzle.rating)});
    while (p.events.size() > 4) p.events.pop_back();
    app_.dropTypedMove();
    puzzleNext();
}

void PuzzlesPage::raceTimeUp() {
    auto& p = *puzzle_;
    // The puzzle asked when the time ran out: cut, neither counted nor to review.
    if (p.play && !p.queue.empty()) {
        PuzzleRun::Outcome outcome;
        outcome.puzzle  = p.current;
        outcome.cut     = true;
        outcome.seconds = since(p.asked);
        p.outcomes.push_back(outcome);
    }
    raceFinish();
}

void PuzzlesPage::stopRace() {
    auto& p = *puzzle_;
    if (!p.race || p.race->over()) return;
    p.race->end = RaceState::End::Stopped;
    raceFinish();
}

void PuzzlesPage::raceFinish() {
    auto& p = *puzzle_;
    finishPuzzles(p.race->end == RaceState::End::Stopped);
    if (app_.scripted()) return;  // a run for screenshots leaves the profile as it was
    RaceResult result;
    result.mode    = raceModeKey(p.race->rules.kind);
    result.seconds = p.race->rules.seconds;
    result.scope   = p.scope;
    result.score   = p.race->right;
    result.at      = app_.now();
    for (const auto& o : p.outcomes) result.puzzles.push_back(p.puzzles[o.puzzle].id);
    appendRaceResult(puzzlesFolder(), result);
    raceResults().push_back(std::move(result));
}

void PuzzlesPage::showOutcome(std::size_t puzzle) {
    auto& p         = *puzzle_;
    const auto play = playOf(p, puzzle);
    if (!play) return;
    p.missed_shown = static_cast<int>(puzzle);
    p.current      = puzzle;
    p.play         = play;
    p.step         = 0;
    showPuzzlePosition(p.current, 0);
    app_.setFlip(solverOf(*play) == chess::Color::BLACK);
}

void PuzzlesPage::drawRaceColumn() {
    const ui::TopicRegion topic(guide::topics::Races);
    auto& p          = *puzzle_;
    const auto& race = *p.race;
    const bool white = solverOf(*p.play) == chess::Color::WHITE;
    beginTinted("##race_question", ui::CARD_BD, SERIES_TINT);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
    ImGui::TextUnformatted(white ? TR("Your move, White") : TR("Your move, Black"));
    ImGui::PopFont();
    wrapped(TR("Play on the board, or type the move and press Enter. The opponent's next move is played by "
               "RookStudio; the next puzzle comes at once."),
            true);
    app_.drawMoveField();
    endTinted();
    ImGui::Dummy(ImVec2(0, px(6)));

    // The clock and the score.
    if (race.clock()) {
        bigCount(clockText(race.left), TR("left"));
        ImGui::SameLine(0, px(30));
    }
    bigCount(ui::exactCount(race.right), p.record ? trf("right · record {}", *p.record) : std::string(TR("right")));
    ImGui::Dummy(ImVec2(0, px(4)));
    switch (race.rules.kind) {
        case RaceKind::Timed:
            wrapped(trf("Streak: {} of {} · {} more right: +{} s", race.streak, RACE_BONUS_STREAK,
                        RACE_BONUS_STREAK - race.streak, RACE_BONUS),
                    true);
            break;
        case RaceKind::NoMistakes:
            wrapped(TR("No clock: take your time. The first mistake ends the race; a puzzle can be skipped, once."),
                    true);
            ImGui::BeginDisabled(race.skipped);
            if (ImGui::Button(TR("Skip this one · Space"))) raceSkipPuzzle();
            ImGui::EndDisabled();
            if (!puzzle_) return;
            ImGui::SameLine(0, px(8));
            ImGui::TextDisabled("%s",
                                race.skipped ? TR("skip used") : TR("1 allowed · it counts neither right nor wrong"));
            break;
        case RaceKind::ThreeErrors: {
            const int allowed = raceMistakesAllowed(race.rules.kind);
            std::string marks;
            for (int i = 0; i < allowed; ++i) marks += i < race.mistakes ? "● " : "○ ";
            ImGui::TextUnformatted(trf("Mistakes {}", marks).c_str());
            if (race.mistakes == allowed - 1) {
                ImGui::SameLine();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", TR("the next one ends it"));
            }
            break;
        }
    }
    if (!p.events.empty()) {
        ImGui::Dummy(ImVec2(0, px(4)));
        ImGui::TextDisabled("%s", TR("The last puzzles"));
        for (const auto& e : p.events) {
            const auto colour = e.right ? ui::GOOD : ui::WARN;
            const auto delta  = e.delta != 0 ? fmt::format("{:+} s", e.delta)
                                : e.right    ? std::string("·")
                                             : std::string(TR("missed"));
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(colour), "%s", delta.c_str());
            ImGui::SameLine(px(70));
            wrapped(e.text, true);
        }
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    if (ImGui::Button(TR("Stop · Esc"))) return stopRace();
    if (p.stop_asked) {
        ImGui::SameLine(0, px(8));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           race.clock() ? TR("Esc again to stop; the clock goes on.") : TR("Esc again to stop."));
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(TR("No hint nor “I don't know” in a race: time is the price. The engine, the tree and your notes stay "
               "quiet until the end; each puzzle's themes are shown at the end."),
            true);
}

void PuzzlesPage::drawRaceEnd() {
    auto& p          = *puzzle_;
    const auto& race = *p.race;
    std::vector<const PuzzleRun::Outcome*> missed;
    double right_seconds = 0;
    bool cut             = false;
    for (const auto& o : p.outcomes) {
        if (o.win) right_seconds += o.seconds;
        if (o.cut) cut = true;
        if (!o.win && !o.cut && !o.skipped) missed.push_back(&o);
    }
    ui::inlineIcon(ui::Icon::Check, ui::GOOD);
    ImGui::SameLine();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.35f);
    ImGui::TextUnformatted(
        trn("{}: {} right", "{}: {} right", race.right, raceName(race.rules), ui::exactCount(race.right)).c_str());
    ImGui::PopFont();
    const char* why = nullptr;
    switch (race.end) {
        case RaceState::End::Time:
            why = TR("The time is up.");
            break;
        case RaceState::End::Mistakes:
            why = race.rules.kind == RaceKind::NoMistakes ? TR("The first mistake ended it.")
                                                          : TR("The third mistake ended it.");
            break;
        case RaceState::End::Stopped:
            why = TR("Stopped.");
            break;
        case RaceState::End::NoPuzzle:
            why = TR("No puzzle left of this choice at these ratings.");
            break;
        case RaceState::End::None:
            break;
    }
    if (why) wrapped(why, true);
    ImGui::Dummy(ImVec2(0, px(4)));
    const bool best = race.right > 0 && (!p.record || race.right > *p.record);
    bigCount(ui::exactCount(race.right), best       ? std::string(TR("right · a new record"))
                                         : p.record ? trf("right · record {}", *p.record)
                                                    : std::string(TR("right")));
    ImGui::SameLine(0, px(30));
    bigCount(ui::exactCount(missed.size()), TR("missed, to review tomorrow"));
    if (p.hardest > 0) {
        ImGui::SameLine(0, px(30));
        bigCount(std::to_string(p.hardest), TR("the hardest solved"));
    }
    if (race.right > 0) {
        ImGui::SameLine(0, px(30));
        bigCount(fmt::format("{:.1f} s", right_seconds / race.right), TR("per right puzzle"));
    }

    // The puzzles in order, each one's position at a click.
    if (!p.outcomes.empty()) {
        ImGui::Dummy(ImVec2(0, px(6)));
        ImGui::TextUnformatted(TR("The puzzles, in order"));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("· green right, orange missed; a click shows the position and the solution"));
        for (std::size_t i = 0; i < p.outcomes.size(); ++i) {
            const auto& o      = p.outcomes[i];
            const auto& puzzle = p.puzzles[o.puzzle];
            const auto label   = fmt::format("{}##race_outcome_{}", puzzle.rating, i);
            ui::sameLineOrWrap(std::to_string(puzzle.rating).c_str());
            const auto tone = o.win ? ui::GOOD : o.cut || o.skipped ? ui::MUTED : ui::WARN;
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4((tone & 0x00FFFFFF) | 0x40000000));
            if (ImGui::SmallButton(label.c_str())) showOutcome(o.puzzle);
            ImGui::PopStyleColor();
            const auto theme = mainTheme(puzzle.themes, TR("Puzzle"));
            tip(o.cut       ? trf("{} · cut by the end of time", theme)
                : o.skipped ? trf("{} · skipped", theme)
                : o.win     ? trf("{} · right in {:.1f} s", theme, o.seconds)
                            : trf("{} · missed", theme));
        }
    }
    drawMissedPuzzles(missed);

    ImGui::Dummy(ImVec2(0, px(6)));
    if (primaryButton(TR("Another · Enter"))) return raceAgain();
    if (!missed.empty() && !p.practice) {
        ImGui::SameLine();
        if (ImGui::Button(trn("Review {} now", "Review the {} now", missed.size(), missed.size()).c_str()))
            return reviewMissedPuzzles();
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Back to the Training page · Esc"))) return closePuzzles(true);
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(trf("Your rating: {}, unchanged. The records are kept by mode, clock and theme, today's and this week's "
                "beside the record of all time.",
                p.user_rating),
            true);
    if (cut) wrapped(TR("The last puzzle, cut by the end of time, does not count and does not go to review."), true);
}

void PuzzlesPage::drawRaceClock() {
    const auto kind = raceKindOf(how_).value_or(RaceKind::Timed);
    // The clock: Timed's 3 or 5 minutes, Three errors' none, 3 or 5; No mistakes has none.
    int* seconds = kind == RaceKind::Timed         ? &timed_seconds_
                   : kind == RaceKind::ThreeErrors ? &three_seconds_
                                                   : nullptr;
    if (!seconds) return;
    const auto clock = [&](int s, const std::string& name) {
        if (chip(name.c_str(), *seconds == s, fmt::format("race_clock_{}", s).c_str())) {
            *seconds = s;
            app_.setEnterStartsPuzzles(true);
        }
        ImGui::SameLine(0, px(4));
    };
    if (kind == RaceKind::ThreeErrors) clock(0, TR("No clock"));
    clock(180, trf("{} min", 3));
    clock(300, trf("{} min", 5));
    ImGui::SameLine(0, px(8));
}

void PuzzlesPage::drawCollectionChoice(bool& enter, const std::string& lock) {
    auto& all = collections();
    ImGui::Spacing();
    if (all.empty()) {
        wrapped(
            TR("No collection yet: import a file of exercises (EPD, PGN, a list of FEN) on the Collections part, or "
               "drop it on the Training page."),
            true);
        if (ImGui::Button(TR("Collections…"))) app_.showTrainingPage(TrainingPart::Collections);
        return;
    }
    if (!collection(collection_)) collection_ = all.front().id;
    ImGui::TextDisabled("%s", TR("The collection"));
    for (const auto& c : all) {
        const auto rate =
            c.done() > 0 ? trf(" · {} done, {} % right", c.done(), 100 * c.right() / c.done()) : std::string();
        const auto label = fmt::format("{} · {} · {}{}##collection_{}", c.name, ui::exactCount(c.exercises.size()),
                                       c.format, rate, c.id);
        if (ImGui::Selectable(label.c_str(), c.id == collection_)) {
            collection_ = c.id;
            app_.setEnterStartsPuzzles(true);
        }
    }
    const auto& c = *collection(collection_);
    ImGui::Spacing();
    std::string what = trf("{}: {} positions", c.name, ui::exactCount(c.exercises.size()));
    if (const auto n = c.count(Exercise::Judge::Best)) what += ", " + trf("{} with the best move (bm)", n);
    if (const auto n = c.count(Exercise::Judge::Avoid)) what += ", " + trf("{} with the move to avoid (am)", n);
    if (const auto n = c.count(Exercise::Judge::Lines)) what += ", " + trf("{} with their moves (PGN)", n);
    if (const auto n = c.count(Exercise::Judge::Engine))
        what += ", " + trf("{} without a solution (the engine judges)", n);
    what += ".";
    if (c.done() > 0) what += " " + trf("Done: {}, right: {} %.", c.done(), 100 * c.right() / c.done());
    wrapped(what, true);

    if (how_ == "woodpecker") return;  // the set it makes is said below
    const auto race = raceKindOf(how_);
    if (race) drawRaceClock();
    if (race) {
        const auto rules = chosenRules();
        const auto now   = app_.now();
        const auto rec   = raceRecords(raceResults(), raceModeKey(rules.kind), rules.seconds, "collection:" + c.id,
                                       trainingDayEnd(now) - 24 * 3600, now);
        ImGui::TextDisabled("%s", rec.ever ? trf("Record of {} with it: {}", raceName(rules), *rec.ever).c_str()
                                           : TR("No race with it yet."));
        if (rules.seconds > 0 && (c.count(Exercise::Judge::Engine) + c.count(Exercise::Judge::Avoid)) > 0)
            wrapped(
                TR("The exercises the engine judges are left out of a race with a clock: the engine would take 2 s."),
                true);
    }
    const bool can   = lock.empty();
    const auto first = c.next >= c.exercises.size() ? 0 : c.next;
    const auto last  = std::min(first + PUZZLE_SERIES, c.exercises.size());
    const auto label =
        race ? std::string(TR("Start the race")) : trf("Start · the next, from {} to {}", first + 1, last);
    if (primaryButton(label.c_str(), can) || (enter && can)) {
        enter = false;
        startCollection(c.id);
    }
    tip(!lock.empty() ? lock
        : race        ? std::string(TR("Its exercises mixed, one after the other."))
                      : std::string(TR("In the collection's order, a series of 20, where it stopped last time.")));
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", TR("Enter"));
    wrapped(TR("A collection is solved as the puzzles are: in a series or in a race, How above. Its exercises have no "
               "rating and yours stays as it is; their misses go to review if you asked for it on the Collections "
               "part."),
            true);
}

void PuzzlesPage::drawRaceChoice(bool& enter, const OfflinePuzzles::State& state, const std::string& lock) {
    ImGui::Spacing();
    drawRaceClock();
    const auto rules = chosenRules();
    const auto now   = app_.now();
    const auto rec   = raceRecords(raceResults(), raceModeKey(rules.kind), rules.seconds, puzzles_theme_,
                                   trainingDayEnd(now) - 24 * 3600, now);
    const auto score = [](const std::optional<int>& n) { return n ? std::to_string(*n) : std::string("—"); };
    ImGui::TextDisabled("%s", rec.ever ? trf("Record of {}: {} · today {} · this week {}", raceName(rules), *rec.ever,
                                             score(rec.today), score(rec.week))
                                             .c_str()
                                       : TR("No race of these yet: your first one sets the record."));
    tip(TR("A record for each theme and each clock."));
    switch (rules.kind) {
        case RaceKind::Timed:
            wrapped(trf("The puzzles get harder: the first {} below your rating, then {} more each. Five right in a "
                        "row: +{} s. A mistake: −{} s, and the next one. The score: the puzzles right.",
                        RACE_START_BELOW, RACE_STEP, RACE_BONUS, RACE_PENALTY),
                    true);
            break;
        case RaceKind::NoMistakes:
            wrapped(trf("Until the first mistake, without a clock; one puzzle can be skipped. The puzzles get harder: "
                        "the first {} below your rating, then {} more each.",
                        RACE_START_BELOW, RACE_STEP),
                    true);
            break;
        case RaceKind::ThreeErrors:
            wrapped(trf("The third mistake ends it{}. The puzzles get harder: the first {} below your rating, then {} "
                        "more each.",
                        rules.seconds > 0 ? trf(", or the end of the {} minutes", rules.seconds / 60) : std::string(),
                        RACE_START_BELOW, RACE_STEP),
                    true);
            break;
    }
    if (!state.ready) {
        drawPuzzleStoreCard();
        return;
    }
    const bool can = lock.empty();
    if (primaryButton(TR("Start the race"), can) || (enter && can)) {
        enter = false;
        beginRace(rules);
    }
    tip(!lock.empty() ? lock : std::string(TR("On the Board page, the puzzles one after the other.")));
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", rules.kind == RaceKind::Timed
                                  ? trf("Enter · Ctrl+K “race {} min”", rules.seconds / 60).c_str()
                                  : TR("Enter"));
    wrapped(TR("A race leaves your rating as it is: speed is not strength. A missed puzzle still goes to review; the "
               "one cut by the end of time does not."),
            true);
    ImGui::TextDisabled("%s", TR("What leaves the machine: nothing, once the database is downloaded."));
}

void PuzzlesPage::drawMissedPuzzles(const std::vector<const PuzzleRun::Outcome*>& missed) {
    auto& p = *puzzle_;
    if (!missed.empty()) {
        ImGui::Dummy(ImVec2(0, px(6)));
        ImGui::TextUnformatted(TR("The missed"));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("· a click shows the position and the solution"));
        ui::beginCard("##puzzles_missed");
        for (const auto* o : missed) {
            const auto& puzzle = p.puzzles[o->puzzle];
            const auto play    = playOf(p, o->puzzle);
            if (!play || play->solution.empty()) continue;
            const auto question = boardOf(*play, 0);
            const auto label    = fmt::format("{} · {}", mainTheme(puzzle.themes, p.title), puzzle.rating);
            std::string yours   = localSan(o->played);
            try {
                if (const auto m = chess::uci::parseSan(question, o->played); m != chess::Move::NO_MOVE)
                    yours = numbered(question, m);
            } catch (const std::exception&) {
            }
            const auto said =
                o->played.empty()
                    ? trf("I don't know · the solution: {}", numbered(question, play->solution.front()))
                    : trf("you: {} · the solution: {}", yours, numbered(question, play->solution.front()));
            ImGui::PushID(static_cast<int>(o->puzzle));
            if (ImGui::Selectable(label.c_str(), p.missed_shown == static_cast<int>(o->puzzle))) showOutcome(o->puzzle);
            ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(10),
                                     ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(said.c_str()).x));
            ImGui::TextDisabled("%s", said.c_str());
            ImGui::PopID();
        }
        ui::endCard();
    }
}

// ---------------------------------------------------------------------------
// The collections (#128)

std::vector<Collection>& PuzzlesPage::collections() {
    if (!collections_) collections_ = readCollections(collectionsFolder());
    return *collections_;
}

Collection* PuzzlesPage::collection(const std::string& id) {
    for (auto& c : collections())
        if (c.id == id) return &c;
    return nullptr;
}

void PuzzlesPage::saveCollection(const Collection& changed) {
    auto& all = collections();
    auto it   = std::find_if(all.begin(), all.end(), [&](const Collection& c) { return c.id == changed.id; });
    if (it == all.end()) {
        all.push_back(changed);
        std::sort(all.begin(), all.end(), [](const Collection& a, const Collection& b) { return a.name < b.name; });
    } else if (&*it != &changed) {
        *it = changed;
    }
    if (!app_.scripted()) (void)writeCollection(collectionsFolder(), changed);
}

void PuzzlesPage::dropCollection(const std::string& id) {
    auto& all = collections();
    std::erase_if(all, [&](const Collection& c) { return c.id == id; });
    if (collection_ == id) collection_.clear();
    if (!app_.scripted()) (void)removeCollection(collectionsFolder(), id);
}

void PuzzlesPage::restoreCollection(Collection c) { saveCollection(c); }

void PuzzlesPage::chooseCollection(const std::string& id) {
    loadChoice();
    puzzles_online_  = false;
    from_collection_ = true;
    collection_      = id;
    app_.setEnterStartsPuzzles(true);
}

std::optional<PuzzlePlay> PuzzlesPage::playOf(const PuzzleRun& run, std::size_t index) const {
    if (run.exerciseAt(index)) return exercisePlay(run.exercises[index]);
    if (index >= run.puzzles.size()) return std::nullopt;
    return puzzlePlay(run.puzzles[index]);
}

bool PuzzlesPage::startCollection(const std::string& id, const std::vector<std::size_t>* only) {
    if (!puzzleLock().empty()) return false;
    loadChoice();
    auto* c = collection(id);
    if (!c || c->exercises.empty()) return false;
    if (only && only->empty()) return false;
    const auto asked     = [&](std::size_t i) { return !only || std::binary_search(only->begin(), only->end(), i); };
    const auto race_kind = raceKindOf(how_);
    auto run             = std::make_unique<PuzzleRun>();
    run->source          = PuzzleRun::Source::Collection;
    run->collection      = c->id;
    std::vector<std::size_t> chosen;
    if (race_kind) {
        // A race: the exercises mixed; those the engine judges left out when a clock runs (it would take 2 s).
        const auto rules = chosenRules();
        for (std::size_t i = 0; i < c->exercises.size(); ++i) {
            const auto judge  = c->exercises[i].judge();
            const bool engine = judge == Exercise::Judge::Engine || judge == Exercise::Judge::Avoid;
            if (!(engine && rules.seconds > 0) && asked(i)) chosen.push_back(i);
        }
        std::mt19937 rng(static_cast<uint32_t>(Clock::now().time_since_epoch().count()));
        std::shuffle(chosen.begin(), chosen.end(), rng);
        run->race        = startRace(rules);
        run->scope       = "collection:" + c->id;
        run->user_rating = static_cast<int>(std::lround(puzzleRating().glicko.rating));
        const auto now   = app_.now();
        run->record      = raceRecords(raceResults(), raceModeKey(run->race->rules.kind), run->race->rules.seconds,
                                       run->scope, trainingDayEnd(now) - 24 * 3600, now)
                               .ever;
        run->title       = raceName(run->race->rules) + " · " + c->name;
    } else {
        // A series: in the collection's order, from where it stopped, twenty; at its end, from the start again.
        if (c->next >= c->exercises.size()) c->next = 0;
        for (std::size_t i = c->next; i < c->exercises.size() && chosen.size() < PUZZLE_SERIES; ++i)
            if (asked(i)) chosen.push_back(i);
        // Some of them asked: from the start again when none is left after where it stopped.
        const bool again = only && chosen.empty();
        for (std::size_t i = 0; again && i < c->exercises.size() && chosen.size() < PUZZLE_SERIES; ++i)
            if (asked(i)) chosen.push_back(i);
        run->title = c->name;
    }
    if (chosen.empty()) {
        app_.toast(TR("No exercise of this collection can be raced against a clock: the engine judges them all."));
        return false;
    }
    for (const auto i : chosen) {
        study::Puzzle stand;
        stand.id   = c->id + "#" + std::to_string(i);
        stand.fen  = c->exercises[i].fen;
        stand.game = {};
        run->puzzles.push_back(std::move(stand));
        run->exercises.push_back(c->exercises[i]);
        run->places.emplace_back(c->id, i);
    }
    from_collection_ = true;
    collection_      = c->id;
    saveChoice();
    startPuzzleRun(std::move(run));
    if (puzzle_) puzzle_->ticked = Clock::now();
    return true;
}

void PuzzlesPage::recordExercise(bool win) {
    auto& p = *puzzle_;
    if (p.current >= p.places.size() || app_.scripted()) return;
    const auto& [id, place] = p.places[p.current];
    auto* c                 = collection(id);
    if (!c || place >= c->exercises.size()) return;
    const auto now = app_.now();
    auto& r        = c->results[place];
    if (!p.retry && !p.practice) {
        if (r.tries == 0) r.first_right = win && p.hinted == 0;  // solved after a hint: not right at once (#209)
        ++r.tries;
        r.last = now;
        // The day's review: its card graded; otherwise a miss gets one, when the collection asks for it.
        if (p.source == PuzzleRun::Source::Review) {
            if (const auto it = c->cards.find(place); it != c->cards.end()) {
                it->second    = trainingScheduler().review(it->second, puzzleReviewGrade(win, p.hinted), now);
                p.next_review = it->second.due;
            }
        } else if (!win && c->review) {
            c->cards[place] = missedCard(p.puzzles[p.current], now, trainingDayEnd(now), trainingScheduler()).card;
            p.next_review   = c->cards[place].due;
        }
    }
    // A series in the collection's order goes on after it next time.
    if (p.source == PuzzleRun::Source::Collection && !p.race && place + 1 > c->next) c->next = place + 1;
    saveCollection(*c);
}

void PuzzlesPage::startChecking() {
    auto& p    = *puzzle_;
    p.answered = Clock::now();
    p.judged = p.admitted = false;
    p.check_error.clear();
    p.phase                   = PuzzlePhase::Checking;
    const EngineEntry* engine = app_.analysisEngine();
    if (!engine) {
        p.check_error =
            TR("No engine to judge the move: this position has no written solution. Add one on the "
               "Engines page, or choose one in the Analysis tab.");
        p.phase = PuzzlePhase::Wrong;
        p.shown = true;  // not graded: Next
        return;
    }
    if (!judge_.active() || judge_engine_ != engine->name) {
        AnalysisSettings settings;
        settings.engine  = engine->name;
        settings.threads = 1;
        settings.multipv = 1;
        judge_.start(*engine, settings);
        judge_engine_ = engine->name;
    }
    judge_.analyse({p.play->before.getFen(), {}, false}, SearchLimit{EXERCISE_ENGINE_MS}, true);
    judge_stage_ = 1;
}

void PuzzlesPage::pollChecking() {
    if (!puzzle_ || puzzle_->phase != PuzzlePhase::Checking || judge_stage_ == 0) return;
    auto& p = *puzzle_;
    judge_.poll();
    if (judge_.state() == Analyser::State::Failed) {
        p.check_error = trf("The engine could not judge the move: {}", judge_.error());
        p.phase       = PuzzlePhase::Wrong;
        p.shown       = true;
        judge_stage_  = 0;
        return;
    }
    if (!judge_.finished() || judge_.lines().empty() || !judge_.lines().front().score) return;
    const int cp      = scoreCp(*judge_.lines().front().score);
    const auto played = chess::uci::moveToUci(p.played_move);
    if (judge_stage_ == 1) {
        if (judge_.position().moves.size() != 0) return;  // another search's end
        p.best_cp   = cp;
        p.best_move = judge_.bestmove();
        if (played == p.best_move) {
            p.answer_cp = cp;
            return exerciseJudged();
        }
        judge_.analyse({p.play->before.getFen(), {played}, false}, SearchLimit{EXERCISE_ENGINE_MS}, false);
        judge_stage_ = 2;
        return;
    }
    if (judge_.position().moves.size() != 1) return;
    p.answer_cp = -cp;  // the opponent's point of view, turned
    exerciseJudged();
}

void PuzzlesPage::exerciseJudged() {
    auto& p           = *puzzle_;
    judge_stage_      = 0;
    p.judged          = true;
    const int allowed = p.play->judge == Exercise::Judge::Avoid ? EXERCISE_AVOID_CP : EXERCISE_ENGINE_CP;
    p.admitted        = p.best_cp - p.answer_cp <= allowed;
    if (p.race && !p.practice) return raceAnswered(p.admitted);
    if (p.admitted) {
        p.step = p.play->solution.size();
        if (!p.retry && !p.practice) puzzleGrade(puzzleHintCost(p.hinted) != PuzzleHintCost::Missed);
        p.phase = PuzzlePhase::Right;
    } else {
        if (!p.retry && !p.practice) puzzleGrade(false);
        p.phase = PuzzlePhase::Wrong;
    }
}

// ---------------------------------------------------------------------------
// Woodpecker (#128)

namespace {

// "1 h 09 min", "35 min", "48:12" for a clock.
std::string longDuration(double seconds) {
    const auto s = static_cast<int64_t>(std::lround(std::max(0.0, seconds)));
    if (s >= 3600) return fmt::format("{} h {:02} min", s / 3600, (s % 3600) / 60);
    return fmt::format("{} min", std::max<int64_t>(1, (s + 30) / 60));
}

std::string cycleClock(double seconds) {
    const auto s = static_cast<int64_t>(std::max(0.0, seconds));
    if (s >= 3600) return fmt::format("{}:{:02}:{:02}", s / 3600, (s % 3600) / 60, s % 60);
    return fmt::format("{}:{:02}", s / 60, s % 60);
}

}  // namespace

std::vector<WoodpeckerSet>& PuzzlesPage::woodpeckerSets() {
    if (!woodpecker_sets_) woodpecker_sets_ = readWoodpeckerSets(woodpeckerFolder());
    return *woodpecker_sets_;
}

WoodpeckerSet* PuzzlesPage::woodpeckerSet(const std::string& id) {
    for (auto& s : woodpeckerSets())
        if (s.id == id) return &s;
    return nullptr;
}

WoodpeckerSet* PuzzlesPage::currentWoodpecker() {
    for (auto& s : woodpeckerSets())  // the most recent first
        if (!s.done) return &s;
    return nullptr;
}

void PuzzlesPage::saveWoodpecker(const WoodpeckerSet& changed) {
    auto& all = woodpeckerSets();
    auto it   = std::find_if(all.begin(), all.end(), [&](const WoodpeckerSet& s) { return s.id == changed.id; });
    if (it == all.end()) {
        all.insert(all.begin(), changed);
        std::stable_sort(all.begin(), all.end(),
                         [](const WoodpeckerSet& a, const WoodpeckerSet& b) { return a.created > b.created; });
    } else if (&*it != &changed) {
        *it = changed;
    }
    if (!app_.scripted()) (void)writeWoodpeckerSet(woodpeckerFolder(), changed);
}

void PuzzlesPage::dropWoodpecker(const std::string& id) {
    std::erase_if(woodpeckerSets(), [&](const WoodpeckerSet& s) { return s.id == id; });
    if (!app_.scripted()) (void)removeWoodpeckerSet(woodpeckerFolder(), id);
}

void PuzzlesPage::restoreWoodpecker(WoodpeckerSet set) { saveWoodpecker(set); }

void PuzzlesPage::restartWoodpecker(const std::string& id) {
    auto* set = woodpeckerSet(id);
    if (!set) return;
    // A cycle 1 of its own: the cycles before stay in a copy, the set made again as new.
    WoodpeckerSet again = *set;
    std::vector<std::string> taken;
    for (const auto& s : woodpeckerSets()) taken.push_back(s.id);
    again.id      = collectionId(set->name, taken);
    again.created = app_.now();
    again.cycles.clear();
    again.done = false;
    saveWoodpecker(again);
}

std::optional<std::string> PuzzlesPage::createWoodpecker() {
    WoodpeckerSet set;
    set.created = app_.now();
    std::string name(woodpecker_name_.data());
    if (fromCollection()) {
        const auto* c = collection(collection_);
        if (!c || c->exercises.empty()) return std::nullopt;
        const auto n = woodpecker_first_ > 0 ? std::min(woodpecker_first_, c->exercises.size()) : c->exercises.size();
        set.exercises.assign(c->exercises.begin(), c->exercises.begin() + static_cast<std::ptrdiff_t>(n));
        set.source = "collection:" + c->id;
        set.scope  = n < c->exercises.size() ? trf("{}, 1 to {}", c->name, n) : c->name;
        if (name.empty()) name = set.scope;
    } else {
        const auto store = offline_puzzles_ ? offline_puzzles_->store() : nullptr;
        if (!store) return std::nullopt;
        const int you  = static_cast<int>(std::lround(puzzleRating().glicko.rating));
        const int low  = woodpecker_low_ > 0 ? woodpecker_low_ : you - WOODPECKER_BELOW;
        const int high = woodpecker_high_ > 0 ? woodpecker_high_ : you + WOODPECKER_ABOVE;
        std::vector<int> lists;
        for (const auto& t : woodpecker_themes_)
            if (const auto l = store->themeList(t)) lists.push_back(*l);
        if (lists.empty()) lists.push_back(-1);
        // Drawn once for all: never seen ones first, each theme its share.
        const auto& seen = puzzleRecord().seen;
        std::set<std::string> taken;
        const auto seed  = static_cast<uint64_t>(Clock::now().time_since_epoch().count());
        const auto share = (woodpecker_size_ + lists.size() - 1) / lists.size();
        for (int pass = 0; pass < 2 && set.puzzles.size() < woodpecker_size_; ++pass) {
            for (std::size_t k = 0; k < lists.size() && set.puzzles.size() < woodpecker_size_; ++k) {
                const auto skip = [&](const std::string& id) {
                    return taken.count(id) > 0 || (pass == 0 && seen.count(id) > 0);
                };
                const auto want = std::min(share, woodpecker_size_ - set.puzzles.size());
                for (const auto i : store->pickBetween(lists[k], low, high, want, skip, seed + k + 31 * pass)) {
                    auto puzzle = store->puzzle(i);
                    if (!taken.insert(puzzle.id).second) continue;
                    set.puzzles.push_back(std::move(puzzle));
                }
            }
        }
        if (set.puzzles.empty()) {
            app_.toast(TR("No puzzle of these themes in these ratings."));
            return std::nullopt;
        }
        std::string themes;
        for (const auto& t : woodpecker_themes_) themes += (themes.empty() ? "" : ", ") + puzzleThemeName(t);
        if (themes.empty()) themes = TR("Every theme");
        set.source = "puzzles";
        set.scope  = themes + " · " + puzzleRangeText(low, high);
        if (name.empty()) name = themes;
    }
    std::vector<std::string> taken_ids;
    for (const auto& s : woodpeckerSets()) taken_ids.push_back(s.id);
    set.name = name;
    set.id   = collectionId(name, taken_ids);
    saveWoodpecker(set);
    woodpecker_new_ = false;
    woodpecker_name_.fill(0);
    return set.id;
}

bool PuzzlesPage::startWoodpecker(const std::string& id) {
    if (!puzzleLock().empty()) return false;
    auto* set = woodpeckerSet(id);
    if (!set || set->size() == 0 || set->done) return false;
    auto* cycle = set->current();
    if (!cycle) cycle = &beginCycle(*set, app_.now(), static_cast<uint64_t>(Clock::now().time_since_epoch().count()));
    ++cycle->sessions;
    saveWoodpecker(*set);
    auto run        = std::make_unique<PuzzleRun>();
    run->source     = PuzzleRun::Source::Woodpecker;
    run->woodpecker = set->id;
    run->title      = trf("{} · cycle {}", set->name, set->cycles.size());
    for (std::size_t k = cycle->done; k < cycle->order.size(); ++k) {
        const auto place = cycle->order[k];
        if (!set->puzzles.empty()) {
            run->puzzles.push_back(set->puzzles[place]);
        } else {
            study::Puzzle stand;
            stand.id  = set->id + "#" + std::to_string(place);
            stand.fen = set->exercises[place].fen;
            run->puzzles.push_back(std::move(stand));
            run->exercises.push_back(set->exercises[place]);
        }
        run->places.emplace_back(set->id, place);
    }
    if (run->puzzles.empty()) return false;
    how_ = "woodpecker";
    saveChoice();
    startPuzzleRun(std::move(run));
    return true;
}

void PuzzlesPage::woodpeckerGrade(bool win) {
    auto& p   = *puzzle_;
    auto* set = woodpeckerSet(p.woodpecker);
    if (set && !app_.scripted()) {
        (void)answerCycle(*set, win, p.seconds, app_.now());
        saveWoodpecker(*set);
    }
    if (!win) {  // its solution shown, and Enter goes on: it comes back at the next cycle
        p.shown          = true;
        p.solution_shown = p.step;
    }
    if (!p.again) {
        p.outcomes.push_back({p.current, win, win ? std::string() : p.played});
        ++p.done;
    }
}

void PuzzlesPage::drawWoodpeckerColumn() {
    const ui::TopicRegion topic(guide::topics::Woodpecker);
    auto& p          = *puzzle_;
    const auto* set  = woodpeckerSet(p.woodpecker);
    const bool white = solverOf(*p.play) == chess::Color::WHITE;
    beginTinted("##woodpecker_question", ui::CARD_BD, SERIES_TINT);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
    ImGui::TextUnformatted(white ? TR("Your move, White") : TR("Your move, Black"));
    ImGui::PopFont();
    // What the cycles before said of it.
    if (set && p.current < p.places.size()) {
        const auto place = p.places[p.current].second;
        std::vector<std::size_t> before, right;
        for (std::size_t c = 0; c + 1 < set->cycles.size() || (c < set->cycles.size() && set->cycles[c].finished);
             ++c) {
            if (set->cycles[c].finished == 0) break;
            before.push_back(c + 1);
            if (place < set->cycles[c].right.size() && set->cycles[c].right[place]) right.push_back(c + 1);
        }
        if (!before.empty()) {
            std::string list;
            for (std::size_t i = 0; i < before.size(); ++i)
                list += (i == 0                   ? ""
                         : i + 1 == before.size() ? std::string(TR(" and "))
                                                  : ", ") +
                        std::to_string(before[i]);
            // The plural is the cycles': one cycle, right or missed; several, right each time or how many times.
            wrapped(before.size() == 1 ? (right.empty() ? trf("Seen at cycle {}, missed.", list)
                                                        : trf("Seen at cycle {}, right.", list))
                    : right.size() == before.size()
                        ? trf("Seen at cycles {}, right each time.", list)
                        : trf("Seen at cycles {}: right {} of {} times.", list, right.size(), before.size()),
                    true);
        }
    }
    wrapped(TR("Play on the board, or type the move and press Enter."), true);
    app_.drawMoveField();
    endTinted();
    ImGui::Dummy(ImVec2(0, px(6)));
    if (set) {
        if (const auto* cycle = set->current()) {
            const double now = cycle->seconds + (p.phase == PuzzlePhase::Asking ? since(p.asked) : 0.0);
            bigCount(cycleClock(now), TR("this cycle"));
            if (cycle->target > 0) {
                ImGui::SameLine(0, px(30));
                bigCount(cycleClock(cycle->target), TR("target"));
            }
            if (cycle->done > 0) {
                ImGui::SameLine(0, px(30));
                std::size_t right = 0;
                for (std::size_t k = 0; k < cycle->done; ++k) right += cycle->right[cycle->order[k]] ? 1 : 0;
                bigCount(fmt::format("{} %", 100 * right / cycle->done), TR("right"));
            }
            if (const auto pace = cyclePace(*set))
                wrapped(pace->second <= pace->first ? trf("Ahead: {} % of the set in {} % of the target.",
                                                          static_cast<int>(std::lround(100 * pace->first)),
                                                          static_cast<int>(std::lround(100 * pace->second)))
                                                    : trf("Behind: {} % of the set in {} % of the target.",
                                                          static_cast<int>(std::lround(100 * pace->first)),
                                                          static_cast<int>(std::lround(100 * pace->second))),
                        true);
        }
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    if (p.phase == PuzzlePhase::Asking) syncLadder();
    const bool asking = p.phase == PuzzlePhase::Asking && p.ladder_step == p.step;
    if (ui::hintButton(asking ? p.ladder : HintLadder{}, asking, TR("The hint comes at your move."))) puzzleHint();
    ImGui::SameLine();
    if (ImGui::Button(TR("I don't know · Space"))) puzzleDontKnow();
    ImGui::SameLine();
    if (ImGui::Button(TR("Pause · Esc"))) return finishPuzzles(true);
    if (asking) {
        const ui::TopicRegion hints(guide::topics::Hints);
        ui::hintSteps(p.ladder, hintCostText(HintKind::Woodpecker, p.hinted));
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(
        TR("The clock counts the time spent on the puzzles, not the pauses: Esc pauses the cycle, Home and the page "
           "take it up where it stopped. A missed puzzle shows its solution and comes back at the next cycle, as "
           "the others; it does not go to review, the cycles review it already."),
        true);
}

void PuzzlesPage::drawWoodpeckerEnd() {
    auto& p         = *puzzle_;
    const auto* set = woodpeckerSet(p.woodpecker);
    if (!set) return;
    const auto size = set->size();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.35f);
    if (const auto* cycle = set->current()) {
        ImGui::TextUnformatted(trf("Paused: cycle {}, {} of {} done", set->cycles.size(), cycle->done, size).c_str());
        ImGui::PopFont();
        wrapped(TR("Home and the Puzzles part take it up where it stopped."), true);
    } else if (!set->cycles.empty()) {
        const auto& last = set->cycles.back();
        const auto rate  = size ? 100 * last.rightCount() / size : 0;
        ImGui::TextUnformatted(
            (last.target > 0 ? (last.held() ? trf("Cycle {}: {}, target held · {} % right", set->cycles.size(),
                                                  longDuration(last.seconds), rate)
                                            : trf("Cycle {}: {}, target missed · {} % right", set->cycles.size(),
                                                  longDuration(last.seconds), rate))
                             : trf("Cycle {}: {} · {} % right", set->cycles.size(), longDuration(last.seconds), rate))
                .c_str());
        ImGui::PopFont();
    } else {
        ImGui::PopFont();
    }
    // The cycles: the bar their time, the number their right ones.
    ImGui::Dummy(ImVec2(0, px(6)));
    ImGui::TextUnformatted(TR("The cycles"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("· the bar: the time; the number: the right ones"));
    double longest = 1;
    for (const auto& c : set->cycles) longest = std::max(longest, c.seconds);
    for (std::size_t i = 0; i < set->cycles.size(); ++i) {
        const auto& c = set->cycles[i];
        ImGui::TextUnformatted(trf("Cycle {}", i + 1).c_str());
        ImGui::SameLine(px(80));
        ImGui::ProgressBar(static_cast<float>(c.seconds / longest), ImVec2(px(220), px(10)), "");
        ImGui::SameLine();
        // A cycle under way: its right ones among those done; none yet, its time alone.
        std::size_t right = 0;
        for (std::size_t k = 0; k < c.done && k < c.order.size(); ++k) right += c.right[c.order[k]] ? 1 : 0;
        const auto base  = c.finished > 0 ? size : c.done;
        const auto rate  = base ? 100 * right / base : 0;
        std::string text = base == 0 ? longDuration(c.seconds)
                           : c.target > 0
                               ? trf("{} (target {}) · {} %", longDuration(c.seconds), longDuration(c.target), rate)
                               : trf("{} · {} %", longDuration(c.seconds), rate);
        if (c.sessions > 1) text += " · " + trf("in {} times", c.sessions);
        if (c.finished == 0) text += " · " + trf("{} of {} done", c.done, size);
        ImGui::TextDisabled("%s", text.c_str());
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    if (set->done) {
        wrapped(trf("The set is done: a cycle held its target with {} % right or more. It stays with its cycles on the "
                    "Collections part.",
                    static_cast<int>(WOODPECKER_RIGHT * 100)),
                true);
        if (primaryButton(TR("Back to the Training page · Enter"))) closePuzzles(true);
        return;
    }
    if (!set->current()) {
        const auto ready = nextCycleReady(*set);
        wrapped(
            trf("Cycle {}: target {}, after {} days of rest. The rest is proposed, not imposed: the method leaves a "
                "few days between two cycles, for the memory to work; Home reminds you of it the day it is ready.",
                set->cycles.size() + 1, longDuration(nextTarget(*set)), WOODPECKER_REST_DAYS),
            true);
        if (primaryButton(trf("{}, from Home · Enter", whenText(ready - app_.now())).c_str()))
            return closePuzzles(true);
        ImGui::SameLine();
        if (ImGui::Button(TR("Start now"))) {
            const auto id = set->id;
            closePuzzles(false);
            startWoodpecker(id);
            return;
        }
    } else {
        if (primaryButton(TR("Back to the Training page · Enter"))) return closePuzzles(true);
        ImGui::SameLine();
        if (ImGui::Button(TR("Resume"))) {
            const auto id = set->id;
            closePuzzles(false);
            startWoodpecker(id);
            return;
        }
    }
    wrapped(trf("The target stops at {} s a puzzle; a cycle that holds it with {} % right ends the set, kept with its "
                "cycles. The missed puzzles come back at the next cycle. Your rating stays as it is.",
                static_cast<int>(WOODPECKER_FLOOR), static_cast<int>(WOODPECKER_RIGHT * 100)),
            true);
}

void PuzzlesPage::drawNewWoodpecker(bool& enter, const std::string& lock) {
    const int you = static_cast<int>(std::lround(puzzleRating().glicko.rating));
    if (woodpecker_low_ <= 0) woodpecker_low_ = you - WOODPECKER_BELOW;
    if (woodpecker_high_ <= 0) woodpecker_high_ = you + WOODPECKER_ABOVE;
    ImGui::TextUnformatted(TR("A new Woodpecker set"));
    if (fromCollection()) {
        const auto* c = collection(collection_);
        if (!c) {
            wrapped(TR("Choose a collection above, or import one on the Collections part."), true);
            return;
        }
        wrapped(trf("Of “{}”: the whole collection ({}), or its first exercises.", c->name, c->exercises.size()), true);
        int first = static_cast<int>(woodpecker_first_);
        ImGui::SetNextItemWidth(px(120));
        if (ImGui::InputInt(TR("first exercises (0: all)"), &first, 10, 50))
            woodpecker_first_ = static_cast<std::size_t>(std::clamp(first, 0, static_cast<int>(c->exercises.size())));
    } else {
        ImGui::TextDisabled("%s", TR("Themes"));
        ImGui::SameLine();
        if (chip(TR("All"), woodpecker_themes_.empty(), "wp_all")) woodpecker_themes_.clear();
        for (const auto key : FIRST_THEMES) {
            const auto name = puzzleThemeName(key);
            ui::sameLineOrWrap(name.c_str());
            const bool on =
                std::find(woodpecker_themes_.begin(), woodpecker_themes_.end(), key) != woodpecker_themes_.end();
            if (chip(name.c_str(), on, fmt::format("wp_{}", key).c_str())) {
                if (on)
                    std::erase(woodpecker_themes_, std::string(key));
                else
                    woodpecker_themes_.emplace_back(key);
            }
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Level"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(110));
        ImGui::InputInt(TR("to##wp_low"), &woodpecker_low_, PUZZLE_RANGE_STEP, 200);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(110));
        ImGui::InputInt("##wp_high", &woodpecker_high_, PUZZLE_RANGE_STEP, 200);
        woodpecker_low_  = std::clamp(woodpecker_low_, PUZZLE_RANGE_MIN, PUZZLE_RANGE_MAX - PUZZLE_RANGE_STEP);
        woodpecker_high_ = std::clamp(woodpecker_high_, woodpecker_low_ + PUZZLE_RANGE_STEP, PUZZLE_RANGE_MAX);
        ImGui::SameLine();
        ImGui::TextDisabled("%s",
                            trf("proposed: your rating less {}, plus {}", WOODPECKER_BELOW, WOODPECKER_ABOVE).c_str());
        ImGui::TextDisabled("%s", TR("Size"));
        for (const auto n : WOODPECKER_SIZES) {
            ImGui::SameLine();
            if (chip(std::to_string(n).c_str(), woodpecker_size_ == n, fmt::format("wp_size_{}", n).c_str()))
                woodpecker_size_ = n;
        }
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Name"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(320));
    ImGui::InputTextWithHint("##wp_name", TR("proposed from its themes"), woodpecker_name_.data(),
                             woodpecker_name_.size());
    const bool can = lock.empty() && (fromCollection() || store());
    if (primaryButton(TR("Create and start cycle 1"), can) || (enter && can && !ImGui::IsAnyItemActive())) {
        enter = false;
        if (const auto id = createWoodpecker()) startWoodpecker(*id);
    }
    tip(!lock.empty() ? lock : std::string(TR("One set under way at a time; the others wait, with their cycles.")));
    ImGui::SameLine();
    if (ImGui::Button(TR("Cancel##wp_new"))) woodpecker_new_ = false;
    wrapped(TR("The first cycle has no target: it measures. The next ones aim at half the time of the one before. The "
               "order of the puzzles is mixed at each cycle, to recognise the positions and not their order."),
            true);
}

void PuzzlesPage::drawWoodpeckerChoice(bool& enter, const OfflinePuzzles::State& state, const std::string& lock) {
    ImGui::Spacing();
    auto* set = currentWoodpecker();
    if (!set || woodpecker_new_) {
        if (!fromCollection() && !state.ready) {
            drawPuzzleStoreCard();
            return;
        }
        drawNewWoodpecker(enter, lock);
        return;
    }
    const auto size = set->size();
    ImGui::TextUnformatted(set->name.c_str());
    ImGui::SameLine();
    std::string what = trn("· {} puzzle", "· {} puzzles", size, size);
    if (!set->scope.empty()) what += " · " + set->scope;
    ImGui::TextDisabled("%s", what.c_str());
    const auto* cycle = set->current();
    const auto n      = cycle ? set->cycles.size() : set->cycles.size() + 1;
    if (cycle) {
        ImGui::TextUnformatted(trf("Cycle {} · {} of {} done", n, cycle->done, size).c_str());
        std::string time = trf("{} so far", longDuration(cycle->seconds));
        if (cycle->target > 0) time += " · " + trf("target {}", longDuration(cycle->target));
        ImGui::TextDisabled("%s", time.c_str());
        if (cycle->done > 0) {
            std::size_t right = 0;
            for (std::size_t k = 0; k < cycle->done; ++k) right += cycle->right[cycle->order[k]] ? 1 : 0;
            ImGui::TextDisabled("%s", trf("{} % right this cycle", 100 * right / cycle->done).c_str());
        }
    } else if (!set->cycles.empty()) {
        const auto ready = nextCycleReady(*set);
        ImGui::TextUnformatted(
            (ready > app_.now()
                 ? trf("Cycle {}: target {}, ready {}", n, longDuration(nextTarget(*set)), whenText(ready - app_.now()))
                 : trf("Cycle {}: target {}, ready", n, longDuration(nextTarget(*set))))
                .c_str());
    }
    const bool can   = lock.empty();
    const auto label = cycle ? trf("Resume cycle {}", n) : trf("Start cycle {}", n);
    if (primaryButton(label.c_str(), can) || (enter && can)) {
        enter = false;
        startWoodpecker(set->id);
    }
    if (!lock.empty()) tip(lock);
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled(
        "%s", cycle ? trn("Enter · {} left", "Enter · {} left", size - cycle->done, size - cycle->done).c_str()
                    : TR("Enter"));
    ImGui::SameLine(0, px(16));
    if (ImGui::Button(TR("A new set…"))) woodpecker_new_ = true;
    wrapped(TR("The same puzzles, cycle after cycle, each aimed at half the time of the one before. Your rating does "
               "not move: solving the same puzzles again would swell it."),
            true);
}

// ---------------------------------------------------------------------------
// The Board page during a series

void PuzzlesPage::puzzleKeys() {
    auto& p        = *puzzle_;
    const auto& io = ImGui::GetIO();
    if (!keyboard::available()) return;
    const auto owner = ImGui::GetID("##puzzle_keys");
    for (const auto key : {ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Space, ImGuiKey_Escape, ImGuiKey_LeftArrow,
                           ImGuiKey_RightArrow, ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_Home, ImGuiKey_End})
        ImGui::SetKeyOwner(key, owner);
    const bool plain = !io.KeyCtrl && !io.KeyAlt && !io.KeySuper;
    const bool enter  = plain && keyboard::enterPressed();
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (p.race && !p.practice && p.phase != PuzzlePhase::End) {
        // A race: Escape twice stops it (the clock going on meanwhile), Space passes No mistakes' puzzle once; no
        // hint, no "I don't know".
        if (escape) {
            if (p.stop_asked)
                stopRace();
            else
                p.stop_asked = true;
        } else if (p.phase == PuzzlePhase::Asking && !app_.liveGameOn()) {
            if (plain && ImGui::IsKeyPressed(ImGuiKey_Space, false))
                raceSkipPuzzle();
            else
                app_.moveKeys();
        }
        return;
    }
    if (p.source == PuzzleRun::Source::Woodpecker && p.phase == PuzzlePhase::End) {
        if (escape || enter) closePuzzles(true);
        return;
    }
    if (p.race && p.phase == PuzzlePhase::End && !app_.reviewRunning()) {
        if (escape)
            closePuzzles(true);
        else if (enter)
            raceAgain();
        return;
    }
    switch (p.phase) {
        case PuzzlePhase::Asking:
            if (escape) {
                finishPuzzles(true);
            } else if (!app_.liveGameOn()) {
                if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_H)) puzzleHint();
                if (plain && ImGui::IsKeyPressed(ImGuiKey_Space, false))
                    puzzleDontKnow();
                else
                    app_.moveKeys();
            }
            break;
        case PuzzlePhase::Reply:
        case PuzzlePhase::Checking:
            if (escape) finishPuzzles(true);
            break;
        case PuzzlePhase::Right:
        case PuzzlePhase::Wrong:
            if (escape) {
                finishPuzzles(true);
            } else if (enter) {
                if (p.phase == PuzzlePhase::Right || p.shown)
                    puzzleNext();
                else
                    puzzleRetry();
            } else if (p.phase == PuzzlePhase::Wrong && plain && ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
                puzzleSolutionStep();
            } else {
                (void)app_.analysisKey();  // Alt+A: the engine, now that the answer is given
            }
            break;
        case PuzzlePhase::End: {
            const bool missed =
                !p.practice && std::any_of(p.outcomes.begin(), p.outcomes.end(), [](const auto& o) { return !o.win; });
            if (app_.reviewRunning()) {
                if (escape)
                    closePuzzles(true);
                else if (enter && !app_.nextReview())
                    closePuzzles(true);
            } else if (escape) {
                closePuzzles(true);
            } else if (enter) {
                missed ? reviewMissedPuzzles() : closePuzzles(true);
            }
            break;
        }
    }
}

void PuzzlesPage::drawPuzzlePage() {
    app_.beginSessionPage();
    puzzleKeys();
    if (!puzzle_) return;  // left by a key
    auto& p = *puzzle_;
    // The opponent's reply, half a second after a right move.
    if (p.phase == PuzzlePhase::Reply && since(p.reply_at) >= (p.race ? RACE_REPLY_SECONDS : REPLY_SECONDS) && p.play &&
        p.step < p.play->solution.size()) {
        app_.playSessionMove(p.play->solution[p.step]);
        ++p.step;
        p.phase = PuzzlePhase::Asking;
    }
    // A right answer goes on by itself after a moment, unless the mouse is on it.
    if (p.phase == PuzzlePhase::Right && app_.trainingSettings().advance_ms > 0 && !p.hovered &&
        since(p.answered) * 1000 >= app_.trainingSettings().advance_ms) {
        puzzleNext();
        if (!puzzle_) return;
    }
    app_.drawBoardMessage();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float side   = std::clamp(avail.x * 0.42f, px(340), px(620));
    const float under  = ImGui::GetTextLineHeightWithSpacing() * 4;
    const float size   = std::floor(
        std::max(px(200), std::min(avail.x - side - ImGui::GetStyle().ItemSpacing.x - px(20), avail.y - under)));

    ImGui::BeginGroup();
    // Over the board: the theme and the puzzle's rating, where the series is.
    {
        const auto start = ImGui::GetCursorPosX();
        std::string what = p.title;
        if (p.phase != PuzzlePhase::End && p.exerciseAt(p.current)) {
            const auto& e = p.exercises[p.current];
            what += " · " + (e.name.empty() ? trf("exercise {}", p.places[p.current].second + 1) : e.name);
        } else if (p.phase != PuzzlePhase::End && p.current < p.puzzles.size()) {
            what += " · " + trf("puzzle rated {}", p.puzzles[p.current].rating);
        }
        ImGui::TextDisabled("%s", what.c_str());
        std::string where;
        if (p.race && !p.practice) {
            if (p.phase != PuzzlePhase::End) where = trf("puzzle {}", p.done + 1);
        } else if (p.phase != PuzzlePhase::End) {
            // The puzzle shown: once answered, it is among those done.
            const bool answered = p.phase == PuzzlePhase::Right || p.phase == PuzzlePhase::Wrong;
            const auto at       = std::clamp<std::size_t>(p.again || answered ? p.done : p.done + 1, 1, p.total);
            where               = trf("{} of {}", at, p.total);
            if (p.again) where += " · " + std::string(TR("asked again"));
        }
        if (!where.empty()) {
            ImGui::SameLine(
                std::max(ImGui::GetCursorPosX() + px(10), start + size - ImGui::CalcTextSize(where.c_str()).x));
            ImGui::TextDisabled("%s", where.c_str());
        }
    }
    drawPuzzleBoard(size);
    // Under it: what was just played, where the puzzle comes from.
    if (p.play && p.phase != PuzzlePhase::End && p.exerciseAt(p.current)) {
        // An exercise: its collection, its place there, its comment.
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
        const auto& [id, place] = p.places[p.current];
        const auto* c           = collection(id);
        std::string line        = trf("Exercise {} of “{}”.", place + 1, c ? c->name : id);
        if (!p.exercises[p.current].comment.empty()) line += " " + p.exercises[p.current].comment;
        ImGui::TextDisabled("%s", line.c_str());
        ImGui::PopTextWrapPos();
    } else if (p.play && p.phase != PuzzlePhase::End) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
        // The opponent's last move: the one before the puzzle, or its last reply.
        const bool black = p.play->before.sideToMove() == chess::Color::BLACK;
        // The last move of the opponent's among those the board shows.
        const auto& game  = app_.sessionGame();
        const auto& moves = game.moves;
        auto just         = numbered(p.play->before, p.play->opponent);
        for (std::size_t i = moves.size(); i-- > 1;) {
            if (moves[i].mover != p.play->before.sideToMove()) continue;
            just = numbered(boardAt(game, false, static_cast<int>(i)), moves[i].move);
            break;
        }
        ImGui::TextDisabled("%s", (black ? trf("Black has just played {} (in pale green). The puzzle's position comes "
                                               "from a game on Lichess.",
                                               just)
                                         : trf("White has just played {} (in pale green). The puzzle's position comes "
                                               "from a game on Lichess.",
                                               just))
                                      .c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::EndGroup();
    ImGui::SameLine(0, px(18));
    ImGui::BeginChild("##puzzle_side", ImVec2(0, 0));
    drawPuzzleColumn();
    ImGui::EndChild();
}

void PuzzlesPage::drawPuzzleBoard(float size) {
    auto& p          = *puzzle_;
    const auto& game = app_.sessionGame();
    const int ply    = app_.sessionPly();
    std::optional<chess::Move> last_move;
    if (ply > 0) last_move = game.moves[static_cast<std::size_t>(ply - 1)].move;
    BoardDecor marks;  // the squares tinted and the arrows of the puzzle's: the Board adds the rest
    const auto green    = markColour('G', true);
    const auto orange   = IM_COL32(236, 140, 52, 150);
    const bool question = p.play && ply == static_cast<int>(p.play->first() + p.step);
    switch (p.phase) {
        case PuzzlePhase::Asking:
            // The ladder of hints (#209): the piece's square ringed, then the move's two squares, in blue.
            if (question && p.ladder_step == p.step) {
                if (p.ladder.ringShown()) marks.rings.push_back({*p.ladder.piece, markColour('B', false)});
                if (p.ladder.moveShown()) {
                    marks.tints.push_back({p.ladder.move->from(), markColour('B', true)});
                    marks.tints.push_back({displayedTarget(*p.ladder.move), markColour('B', true)});
                }
            }
            break;
        case PuzzlePhase::Right:
            if (last_move) {
                marks.tints.push_back({last_move->from(), green});
                marks.tints.push_back({displayedTarget(*last_move), green});
            }
            break;
        case PuzzlePhase::Wrong:
            if (!p.play) break;
            if (p.shown) {  // the solution on the board
                if (last_move && p.solution_shown > p.step) {
                    marks.tints.push_back({last_move->from(), green});
                    marks.tints.push_back({displayedTarget(*last_move), green});
                }
                if (ply == static_cast<int>(p.play->first() + p.step) && p.step < p.play->solution.size())
                    marks.arrows.push_back({p.play->solution[p.step], markColour('G', false)});
                break;
            }
            if (!question && last_move) {  // the move played in orange, the solution's arrow in green
                marks.tints.push_back({last_move->from(), orange});
                marks.tints.push_back({displayedTarget(*last_move), orange});
                if (p.step < p.play->solution.size())
                    marks.arrows.push_back({p.play->solution[p.step], markColour('G', false)});
            }
            break;
        case PuzzlePhase::End:
            if (p.play && p.missed_shown >= 0 && p.step < p.play->solution.size() &&
                ply == static_cast<int>(p.play->first() + p.step))
                marks.arrows.push_back({p.play->solution[p.step], markColour('G', false)});
            break;
        case PuzzlePhase::Reply:
            break;
        case PuzzlePhase::Checking:
            if (last_move) {
                marks.tints.push_back({last_move->from(), markColour('B', true)});
                marks.tints.push_back({displayedTarget(*last_move), markColour('B', true)});
            }
            break;
    }
    const bool moves = p.phase == PuzzlePhase::Asking && question && !app_.liveGameOn();
    app_.drawSessionBoard(size, marks, moves);
}

void PuzzlesPage::drawPuzzleColumn() {
    auto& p = *puzzle_;
    const ui::TopicRegion topic(guide::topics::Puzzles);
    if (app_.liveGameOn()) {  // fair play (#48): a live game on Lichess stops the series where it is
        app_.drawFairPlayBanner();
        if (ImGui::Button(TR("Stop · Esc"))) {
            if (p.race && !p.practice && !p.race->over())
                stopRace();
            else
                finishPuzzles(true);
        }
        return;
    }
    if (p.phase == PuzzlePhase::End)
        return p.race                                      ? drawRaceEnd()
               : p.source == PuzzleRun::Source::Woodpecker ? drawWoodpeckerEnd()
                                                           : drawPuzzleEnd();
    if (!p.play) return;
    if (p.race && !p.practice) return drawRaceColumn();
    if (p.source == PuzzleRun::Source::Woodpecker && (p.phase == PuzzlePhase::Asking || p.phase == PuzzlePhase::Reply))
        return drawWoodpeckerColumn();
    const auto& puzzle = p.puzzles[p.current];
    const auto& play   = *p.play;

    const float done = p.total ? static_cast<float>(p.done) / static_cast<float>(p.total) : 0.0f;
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    ImGui::ProgressBar(done, ImVec2(-1, px(6)), "");
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, px(4)));
    const bool white = solverOf(play) == chess::Color::WHITE;
    const auto at    = [&](std::size_t played) { return boardOf(play, played); };
    // The first move to find; an exercise the engine judges has none written: its best move once searched.
    std::string first;
    if (!play.solution.empty()) {
        first = numbered(at(0), play.solution.front());
    } else if (!p.best_move.empty()) {
        try {
            first = numbered(at(0), chess::uci::uciToMove(at(0), p.best_move));
        } catch (const std::exception&) {
        }
    }
    const auto taken = static_cast<int>(std::lround(p.seconds));
    switch (p.phase) {
        case PuzzlePhase::Asking:
        case PuzzlePhase::Reply: {
            beginTinted("##puzzle_question", ui::CARD_BD, SERIES_TINT);
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
            ImGui::TextUnformatted(p.retry ? (white ? TR("Again, White") : TR("Again, Black"))
                                           : (white ? TR("Your move, White") : TR("Your move, Black")));
            ImGui::PopFont();
            wrapped(TR("Play on the board, or type the move and press Enter."), true);
            app_.drawMoveField();
            if (p.phase == PuzzlePhase::Asking) syncLadder();
            const bool asking = p.phase == PuzzlePhase::Asking && p.ladder_step == p.step;
            if (ui::hintButton(asking ? p.ladder : HintLadder{}, asking, TR("The hint comes at your move.")))
                puzzleHint();
            ImGui::SameLine();
            if (ImGui::Button(TR("I don't know · Space"))) puzzleDontKnow();
            ImGui::SameLine();
            if (ImGui::Button(TR("Stop · Esc"))) finishPuzzles(true);
            if (p.phase != PuzzlePhase::Asking && p.phase != PuzzlePhase::Reply) {  // answered by a button
                endTinted();
                return;
            }
            {
                const ui::TopicRegion hints(guide::topics::Hints);
                ui::hintSteps(asking ? p.ladder : HintLadder{}, hintCostText(HintKind::Puzzle, p.hinted));
            }
            endTinted();
            ImGui::Dummy(ImVec2(0, px(4)));
            wrapped(TR("The engine, the tree and your notes are hidden during the question; the puzzle's themes stay "
                       "hidden until the answer. The opponent's moves are played by RookStudio, the rest of the "
                       "solution."),
                    true);
            break;
        }
        case PuzzlePhase::Checking: {
            beginTinted("##puzzle_checking", ui::CARD_BD, SERIES_TINT);
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
            ImGui::TextUnformatted(trf("{}: the engine judges…", numbered(at(p.step), p.played_move)).c_str());
            ImGui::PopFont();
            wrapped(p.play->judge == Exercise::Judge::Avoid
                        ? trf("This exercise names the move to avoid: any other counts as right if it loses {} pawn at "
                              "most against the best, as the engine says ({} s).",
                              EXERCISE_AVOID_CP / 100.0, EXERCISE_ENGINE_MS / 1000)
                        : trf("This position has no written solution: the engine judges ({} s). Within {} pawn of the "
                              "best, a move counts as right, as in “My mistakes”.",
                              EXERCISE_ENGINE_MS / 1000, EXERCISE_ENGINE_CP / 100.0),
                    true);
            if (ImGui::Button(TR("Stop · Esc"))) finishPuzzles(true);
            endTinted();
            break;
        }
        case PuzzlePhase::Right: {
            beginTinted("##puzzle_right", ui::GOOD, SERIES_TINT);
            ui::inlineIcon(ui::Icon::Check, ui::GOOD);
            ImGui::SameLine();
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
            const auto moves = (play.solution.size() + 1) / 2;
            if (p.judged)
                ImGui::TextUnformatted(trf("{}: admitted", numbered(at(0), p.played_move)).c_str());
            else
                ImGui::TextUnformatted((p.retry ? trf("{}! Solved, this time", first)
                                                : trn("{}! Solved in {} move, {} s", "{}! Solved in {} moves, {} s",
                                                      moves, first, moves, taken))
                                           .c_str());
            ImGui::PopFont();
            // What it was: the solution in moves, or what the engine said.
            if (p.judged) {
                wrapped(trf("The engine: your move {:+.2f}, the best {} {:+.2f}.", p.answer_cp / 100.0, first,
                            p.best_cp / 100.0));
            } else if (!play.solution.empty()) {
                std::string line;
                auto board = at(0);
                for (std::size_t i = 0; i < play.solution.size(); ++i) {
                    line +=
                        (line.empty() ? "" : " ") + (i == 0 || board.sideToMove() == chess::Color::WHITE
                                                         ? numbered(board, play.solution[i])
                                                         : localSan(chess::uci::moveToSan(board, play.solution[i])));
                    board.makeMove(play.solution[i]);
                }
                wrapped(trf("The solution: {}.", line));
            }
            std::string after;
            if (p.retry || p.practice)
                after = TR("Played again: it no longer counts.");
            else if (p.source == PuzzleRun::Source::Offline)
                after = puzzleHintCost(p.hinted) == PuzzleHintCost::Missed
                            ? trf("After a hint: missed. Your rating {}", ratingChange(p.rating_before, p.rating_after))
                        : p.hinted > 0 ? std::string(TR("Solved after a hint: it counts as hard, and your rating stays "
                                                        "as it is."))
                                       : trf("Your rating {}", ratingChange(p.rating_before, p.rating_after));
            else if (p.source == PuzzleRun::Source::Online)
                after = TR("Its result goes to Lichess at the batch's end, or when you send your answers.");
            else if (p.source == PuzzleRun::Source::Collection)
                after = TR("Its result is kept with the collection; your rating stays as it is.");
            else if (p.source == PuzzleRun::Source::Woodpecker)
                after = TR("Kept with the cycle; your rating stays as it is.");
            else
                after = p.next_again ? std::string(TR("Asked again in this series, then tomorrow."))
                                     : trf("Next review {}.", whenText(p.next_review - app_.now()));
            if (!puzzle.themes.empty()) after += " · " + trf("themes: {}", themesText(puzzle.themes));
            wrapped(after, true);
            if (primaryButton(TR("Next"))) puzzleNext();
            if (puzzle_ && puzzle_->phase == PuzzlePhase::Right) {
                ImGui::SameLine(0, px(8));
                const int advance = app_.trainingSettings().advance_ms;
                ImGui::TextDisabled(
                    "%s", advance > 0 ? trf("Enter, or on its own after {} s", advance / 1000.0).c_str() : TR("Enter"));
                ImGui::SameLine(0, px(10));
                if (ImGui::Button(TR("Analyse here · Alt+A"))) app_.analyse(true);
                if (!puzzle.game.empty()) {
                    ui::sameLineOrWrap(TR("The game on lichess.org"));
                    if (ImGui::SmallButton(TR("The game on lichess.org"))) SDL_OpenURL(puzzle.gameUrl().c_str());
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("%s", TR("Opens the game the puzzle comes from in the browser."));
                }
                if (advance > 0 && !p.hovered)
                    ImGui::ProgressBar(static_cast<float>(std::min(1.0, since(p.answered) * 1000 / advance)),
                                       ImVec2(-1, px(3)), "");
            }
            endTinted();
            if (puzzle_)
                puzzle_->hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem |
                                                        ImGuiHoveredFlags_AllowWhenBlockedByPopup);
            break;
        }
        case PuzzlePhase::Wrong: {
            beginTinted("##puzzle_wrong", ui::WARN, SERIES_TINT);
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
            const auto question = at(p.step);
            const auto expected = p.step < play.solution.size() ? numbered(question, play.solution[p.step]) : first;
            if (!p.check_error.empty())
                ImGui::TextUnformatted(trf("{}: not judged", numbered(question, p.played_move)).c_str());
            else if (p.judged)
                ImGui::TextUnformatted(trf("{}: not admitted", numbered(question, p.played_move)).c_str());
            else if (!p.played.empty())
                ImGui::TextUnformatted(trf("{} is not the solution", numbered(question, p.played_move)).c_str());
            else if (!expected.empty())
                ImGui::TextUnformatted(trf("The solution: {}", expected).c_str());
            ImGui::PopFont();
            if (!p.check_error.empty())
                wrapped(p.check_error, true);
            else if (p.judged)
                wrapped(trf("The engine: your move {:+.2f}, the best {} {:+.2f}.", p.answer_cp / 100.0, first,
                            p.best_cp / 100.0));
            else if (!p.played.empty() && !expected.empty())
                wrapped(trf("The solution: {}, the green arrow.", expected));
            if (!p.retry && !p.practice) {
                std::string what;
                if (p.source == PuzzleRun::Source::Offline)
                    what = trf("Missed: your rating {}. It comes back tomorrow in “To review today”.",
                               ratingChange(p.rating_before, p.rating_after));
                else if (p.source == PuzzleRun::Source::Online)
                    what =
                        TR("Missed: its result goes to Lichess with the batch's others; it comes back tomorrow in “To "
                           "review today”.");
                else if (p.source == PuzzleRun::Source::Woodpecker)
                    what = TR("Missed: it comes back at the next cycle.");
                else if (p.source == PuzzleRun::Source::Collection)
                    what =
                        p.next_review > app_.now()
                            ? std::string(TR("Missed: it comes back tomorrow in “To review today”, as its collection "
                                             "asks."))
                            : std::string(TR("Missed: kept with the collection's results."));
                else
                    what = p.next_again ? std::string(TR("Asked again in this series, then tomorrow."))
                                        : trf("Next review {}.", whenText(p.next_review - app_.now()));
                wrapped(what, true);
            }
            if (!p.shown) {
                if (primaryButton(TR("Retry · Enter"))) puzzleRetry();
            } else if (primaryButton(TR("Next · Enter"))) {
                puzzleNext();
            }
            if (puzzle_ && puzzle_->phase == PuzzlePhase::Wrong) {
                ImGui::SameLine();
                ImGui::BeginDisabled(p.shown && p.solution_shown >= play.solution.size());
                if (ImGui::Button(TR("The solution move by move · →"))) puzzleSolutionStep();
                ImGui::EndDisabled();
                if (!p.shown) {
                    ImGui::SameLine();
                    if (ImGui::Button(TR("Next"))) puzzleNext();
                }
            }
            if (puzzle_ && !puzzle_->retry)
                wrapped(TR("Played again right, it no longer counts: the grade is given at the first move."), true);
            endTinted();
            break;
        }
        default:
            break;
    }
    if (!puzzle_ || puzzle_->phase == PuzzlePhase::End) return;
    // With the answer, the tree and the engine come back.
    if (puzzle_->phase == PuzzlePhase::Right || puzzle_->phase == PuzzlePhase::Wrong) {
        ImGui::Separator();
        app_.drawBoardTabs();
    }
}

void PuzzlesPage::drawPuzzleEnd() {
    auto& p              = *puzzle_;
    const auto& outcomes = p.outcomes;
    std::size_t won      = 0;
    std::vector<const PuzzleRun::Outcome*> missed;
    for (const auto& o : outcomes) {
        if (o.win)
            ++won;
        else
            missed.push_back(&o);
    }
    ui::inlineIcon(ui::Icon::Check, ui::GOOD);
    ImGui::SameLine();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.35f);
    if (outcomes.empty())
        ImGui::TextUnformatted(p.stopped ? TR("Stopped before the first answer") : TR("No puzzle to solve now"));
    else
        ImGui::TextUnformatted(trn("{} puzzle in {}", "{} puzzles in {}", outcomes.size(),
                                   ui::exactCount(outcomes.size()), ui::formatDuration(p.took))
                                   .c_str());
    ImGui::PopFont();
    if (p.stopped && p.total > outcomes.size() && p.source == PuzzleRun::Source::Online)
        wrapped(trn("Stopped: {} puzzle of the batch waits for the next time.",
                    "Stopped: {} puzzles of the batch wait for the next time.", p.total - outcomes.size(),
                    p.total - outcomes.size()),
                true);
    if (!outcomes.empty()) {
        ImGui::Dummy(ImVec2(0, px(4)));
        bigCount(ui::exactCount(won), TR("right at the first try"));
        ImGui::SameLine(0, px(30));
        bigCount(ui::exactCount(missed.size()),
                 p.source == PuzzleRun::Source::Review ? TR("missed again") : TR("missed, to review tomorrow"));
        if (p.source == PuzzleRun::Source::Offline) {
            const auto now = puzzleRating().glicko.rating;
            ImGui::SameLine(0, px(30));
            bigCount(
                fmt::format("{:+}", static_cast<int>(std::lround(now)) - static_cast<int>(std::lround(p.rating_start))),
                trf("your rating: {}", static_cast<int>(std::lround(now))));
        }
    }
    drawMissedPuzzles(missed);
    // Online: where the batch's results are.
    if (p.source == PuzzleRun::Source::Online) {
        ImGui::Dummy(ImVec2(0, px(4)));
        const auto* batch = onlineBatches().find(p.angle);
        if (online_send_.valid() && online_sent_ == p.angle) {
            wrapped(TR("Sending the batch's answers to Lichess…"), true);
        } else if (!online_error_.empty() && online_error_of_ == p.angle) {
            wrapped(trf("Lichess has not taken the batch's answers yet ({}): they are kept, and sent again by "
                        "themselves.",
                        online_error_),
                    true);
            // Its repair under the words (#146), as the Puzzles part offers it.
            if (const auto notice = onlineNotice())
                if (const auto* fix = drawFixes(*notice, "puzzle_send_fixes")) repair(*fix);
        } else if (batch && batch->done()) {
            wrapped(TR("The batch is done, and Lichess took its answers. The Training page offers another one."), true);
        } else if (batch && !batch->complete()) {
            wrapped(trn("{} puzzle of the batch left: its answers go to Lichess once it is done, or when you send "
                        "them.",
                        "{} puzzles of the batch left: its answers go to Lichess once it is done, or when you send "
                        "them.",
                        batch->left(), batch->left()),
                    true);
        }
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    if (app_.reviewRunning()) {  // the day's review: the next kind, or back to the Training page
        app_.drawReviewNext(false);
        return;
    }
    if (!missed.empty() && !p.practice) {
        if (primaryButton(trn("Review {} now", "Review the {} now", missed.size(), missed.size()).c_str()))
            return reviewMissedPuzzles();
        ImGui::SameLine();
        if (ImGui::Button(TR("Back to the Training page"))) return closePuzzles(true);
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", TR("Enter: review them · Esc: back"));
    } else {
        if (primaryButton(TR("Back to the Training page"))) return closePuzzles(true);
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", TR("Enter"));
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(p.source == PuzzleRun::Source::Online
                ? TR("A series stopped midway keeps its answers, and its batch waits for you beside the others.")
                : TR("A series stopped midway keeps its answers. The missed ones come back in “To review today” "
                     "(FSRS): tomorrow, then further apart when they are right."),
            true);
}

// ---------------------------------------------------------------------------
// The Training page

TrainingKind::Part PuzzlesPage::part() const {
    return {TrainingPart::Puzzles, TR("Puzzles"), "puzzles", guide::topics::Puzzles};
}

void PuzzlesPage::drawTodayCards(TodayCards& cards) {
    const auto state = storeState();
    cards.card("##training_kind_puzzles", ui::Icon::Puzzle, TR("Puzzles"),
               TR("Lichess's, by theme and at your rating, offline or online."),
               state.ready ? trf("{} on the disk · your rating {}", ui::exactCount(state.puzzles),
                                 static_cast<int>(std::lround(puzzleRating().glicko.rating)))
                           : std::string(TR("not on this disk yet")));
}

void PuzzlesPage::drawPart() {
    bool enter = keyboard::available() && keyboard::enterPressed();
    if (enter) {
        const auto owner = ImGui::GetID("##training_enter");
        ImGui::SetKeyOwner(ImGuiKey_Enter, owner);
        ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, owner);
    }
    wrapped(
        TR("Lichess's puzzles: its whole database on your disk, solved without a network, with a RookStudio rating; "
           "or batches of your Lichess account, whose results go back to it."),
        true);
    ImGui::Dummy(ImVec2(0, px(2)));
    drawChooser(enter);
    // The database's own card once it is there (Update, Remove them): before, the choice of puzzles holds it.
    if (offline_puzzles_ && offline_puzzles_->state().ready) {
        ImGui::Dummy(ImVec2(0, px(4)));
        drawPuzzleStoreCard();
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    const auto& record = puzzleRecord();
    dashboardAsked(dashboard_.draw({.record    = &record,
                                    .rating    = static_cast<int>(std::lround(puzzleRating().glicko.rating)),
                                    .to_review = reviewCount().due,
                                    .store     = offline_puzzles_ ? offline_puzzles_->store() : nullptr,
                                    .chosen    = puzzles_online_ || from_collection_ ? std::string() : puzzles_theme_,
                                    .lock      = puzzleLock()}));
    if (!ImGui::IsAnyItemActive()) saveChoice();  // its period and its ranking by opening kept
}

void PuzzlesPage::dashboardAsked(const PuzzleDashboard::Asked& asked) {
    if (!asked.choose.empty()) {
        // The theme for the next series, in the block above: its difficulty and its way kept (#155, point 6).
        if (offline_puzzles_ && offline_puzzles_->store()) puzzles_online_ = false;
        from_collection_ = false;
        puzzles_theme_   = asked.choose;
        app_.setEnterStartsPuzzles(true);
    }
    if (asked.replay) replayPuzzle(*asked.replay);
    if (asked.analyse) analysePuzzle(*asked.analyse);
    if (asked.review) app_.showTrainingPage(TrainingPart::Today);
}

void PuzzlesPage::replayPuzzle(const study::Puzzle& puzzle) {
    if (!puzzleLock().empty() || !app_.sessionLock().empty() || puzzle_) return;
    // Played again as the missed ones of a series' end are: nothing graded, and its end back to the Training page.
    auto run      = std::make_unique<PuzzleRun>();
    run->source   = PuzzleRun::Source::Offline;
    run->title    = trf("{}, played again", mainTheme(puzzle.themes, TR("A puzzle")));
    run->puzzles  = {puzzle};
    run->practice = true;
    run->replay   = true;
    startPuzzleRun(std::move(run));
}

void PuzzlesPage::analysePuzzle(const study::Puzzle& puzzle) {
    const auto play = puzzlePlay(puzzle);
    if (!play) return;
    // Its position after the opponent's move, the solution after it, on the Board with the engine.
    app_.openGameOnBoard(gameOf(*play, play->solution.size()), play->exercise() ? 0 : 1,
                         trf("Puzzle {} · {}", puzzle.rating, mainTheme(puzzle.themes, TR("A puzzle"))));
    app_.analyse(true);
}

void PuzzlesPage::drawChooser(bool& enter) {
    const ui::TopicRegion topic(puzzles_online_        ? guide::topics::PuzzlesOnline
                                : how_ == "woodpecker" ? guide::topics::Woodpecker
                                : raceKindOf(how_)     ? guide::topics::Races
                                : from_collection_     ? guide::topics::Collections
                                                       : guide::topics::Puzzles);
    // The linked account's puzzle rating, as the Home page reads it: kept a day, read again when ten minutes old.
    app_.askLichessProfile();
    const auto state  = offline_puzzles_ ? offline_puzzles_->state() : OfflinePuzzles::State{};
    const auto store  = offline_puzzles_ ? offline_puzzles_->store() : nullptr;
    const auto rating = puzzleRating();
    const auto lock   = puzzleLock();
    ui::beginCard("##puzzle_chooser");
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Puzzles"));
    ImGui::PopFont();
    ImGui::SameLine();
    {
        std::string line = trf("· your rating {} (RookStudio)", static_cast<int>(std::lround(rating.glicko.rating)));
        if (rating.games == 0) line += " " + std::string(TR("to begin with"));
        if (const auto lichess = lichessPuzzleRating()) line += " · " + trf("Lichess {}", *lichess);
        ImGui::TextDisabled("%s", line.c_str());
        tip(
            trf("Glicko-2, as Lichess rates puzzles: a puzzle solved at the first try, without a hint, is won against "
                "its own rating. It starts from your Lichess puzzle rating when your account is linked, else at 1500; "
                "results of offline puzzles cannot go back to Lichess. {} puzzles rated so far.",
                rating.games));
    }

    // Where they come from.
    ImGui::Spacing();
    ImGui::TextDisabled("%s", TR("Where from"));
    // 0 the database offline, 1 online, 2 a collection (#128).
    const int from    = puzzles_online_ ? 1 : from_collection_ ? 2 : 0;
    const auto source = [&](int which, const char* name, const std::string& text) {
        ImGui::BeginGroup();
        if (ImGui::RadioButton(fmt::format("{}##puzzles_source_{}", name, which).c_str(), from == which)) {
            puzzles_online_  = which == 1;
            from_collection_ = which == 2;
            app_.setEnterStartsPuzzles(true);
        }
        ImGui::SameLine();
        ImGui::TextDisabled("%s", text.c_str());
        ImGui::EndGroup();
    };
    source(0, TR("Offline"),
           state.ready ? (state.date.empty()
                              ? trf("Lichess's database, on the disk: {} puzzles (CC0).", ui::exactCount(state.puzzles))
                              : trf("Lichess's database, on the disk: {} puzzles (CC0), of {}.",
                                    ui::exactCount(state.puzzles), state.date))
                       : std::string(TR("Lichess's database (CC0), on your disk once downloaded.")));
    source(1, TR("Online"),
           TR("Your Lichess puzzles, never seen, at your Lichess rating; your answers go back to it."));
    {
        const auto& all       = collections();
        std::size_t exercises = 0;
        for (const auto& c : all) exercises += c.exercises.size();
        source(2, TR("A collection"),
               all.empty() ? std::string(TR("Your own exercises, imported: EPD, PGN, lists of FEN."))
                           : trn("Your own exercises: {} collection, {} exercises.",
                                 "Your own exercises: {} collections, {} exercises.", all.size(), all.size(),
                                 ui::exactCount(exercises)));
    }
    ImGui::Spacing();

    // How they are solved (#128): a series, or a race; online, a series only (Lichess chooses the puzzles).
    ImGui::TextDisabled("%s", TR("How"));
    {
        const auto way = [&](const char* key, const char* name, const char* what) {
            const bool allowed = !puzzles_online_ || std::string_view(key) == "series";
            ui::sameLineOrWrap(name);
            ImGui::BeginDisabled(!allowed);
            if (chip(name, allowed && (how_ == key || (puzzles_online_ && std::string_view(key) == "series")),
                     fmt::format("how_{}", key).c_str())) {
                how_ = key;
                app_.setEnterStartsPuzzles(true);
            }
            ImGui::EndDisabled();
            tip(what);
        };
        way("series", TR("A series"), TR("Twenty puzzles at your level; your rating moves."));
        way(raceModeKey(RaceKind::Timed), TR("Timed"),
            TR("Three or five minutes, the puzzles getting harder; five right in a row add time, a mistake takes "
               "some. Elsewhere: Puzzle Storm (Lichess), Puzzle Rush timed (chess.com)."));
        way(raceModeKey(RaceKind::NoMistakes), TR("No mistakes"),
            TR("Until the first mistake, one puzzle skipped allowed, without a clock. Elsewhere: Puzzle Streak "
               "(Lichess)."));
        way(raceModeKey(RaceKind::ThreeErrors), TR("Three errors"),
            TR("The third mistake ends it, with a clock or without. Elsewhere: Puzzle Rush, Survival (chess.com)."));
        way("woodpecker", TR("Woodpecker"),
            TR("A fixed set solved in cycles, each aimed at half the time of the one before (the method of Smith and "
               "Tikkanen, The Woodpecker Method)."));
        if (puzzles_online_ && how_ != "series")
            wrapped(TR("Online, Lichess chooses the puzzles: a series only. The races are offline."), true);
    }
    ImGui::Spacing();

    // A collection: which, and what starts, or the Woodpecker set it makes (#128); the themes are the database's.
    if (fromCollection() || (!puzzles_online_ && how_ == "woodpecker")) {
        if (fromCollection()) drawCollectionChoice(enter, lock);
        if (how_ == "woodpecker") drawWoodpeckerChoice(enter, state, lock);
        ImGui::PopTextWrapPos();
        if (!ImGui::IsAnyItemActive()) saveChoice();
        ui::endCard();
        return;
    }

    // The theme: chips, then every theme and opening.
    const auto rate = [&](std::string_view key) -> std::string {
        const auto it = puzzleRecord().themes.find(std::string(key));
        if (it == puzzleRecord().themes.end() || it->second.tried < 5) return {};
        return fmt::format(" {} %", 100 * it->second.won / it->second.tried);
    };
    const auto choose = [&](std::string key) {
        puzzles_theme_ = std::move(key);
        app_.setEnterStartsPuzzles(true);
    };
    // Online, what is left of the batch of a theme (#257), on its chip.
    const auto left_of = [&](std::string_view key) -> std::string {
        if (!puzzles_online_) return {};
        if (key.empty()) key = "mix";
        if (key.rfind(OPENING_PREFIX, 0) == 0) key.remove_prefix(OPENING_PREFIX.size());
        const auto* batch = onlineBatches().find(key);
        return batch && batch->left() > 0 && !batch->leaving ? fmt::format(" · {}", batch->left()) : std::string();
    };
    // What the user's games say (#81): the kinds of their mistakes of the last month ("To work on" of their reviews),
    // as puzzle themes, come first.
    std::vector<std::pair<std::string, std::size_t>> said;
    {
        const auto month = packedDaysBefore(app_.now(), 30);
        std::map<std::string, std::size_t> kinds;
        for (const auto& [kind, n] : app_.mistakeKinds(month))
            if (!mistakeKindTheme(kind).empty()) kinds[kind] = n;
        said.assign(kinds.begin(), kinds.end());
        std::stable_sort(said.begin(), said.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        if (said.size() > 3) said.resize(3);
    }
    if (chip((TR("Random") + left_of({})).c_str(), puzzles_theme_.empty(), "theme_mix")) choose({});
    std::vector<std::string_view> chips(std::begin(FIRST_THEMES), std::end(FIRST_THEMES));
    for (auto it = said.rbegin(); it != said.rend(); ++it) {
        const auto theme = mistakeKindTheme(it->first);
        std::erase(chips, theme);
        chips.insert(chips.begin(), theme);
    }
    if (!puzzles_theme_.empty() && std::find(chips.begin(), chips.end(), puzzles_theme_) == chips.end())
        chips.insert(chips.begin(), puzzles_theme_);
    for (const auto key : chips) {
        std::string name = key.rfind(OPENING_PREFIX, 0) == 0 ? puzzleOpeningName(key.substr(OPENING_PREFIX.size()))
                                                             : puzzleThemeName(key);
        const auto left  = left_of(key);
        name += left.empty() ? rate(key) : left;
        ui::sameLineOrWrap(name.c_str());
        if (chip(name.c_str(), puzzles_theme_ == key, std::string(key).c_str())) choose(std::string(key));
    }
    ui::sameLineOrWrap(TR("All themes…"));
    if (ImGui::Button(TR("All themes…"))) {
        puzzles_themes_open_ = true;
        puzzles_filter_.fill(0);
        ImGui::OpenPopup("##puzzle_themes");
    }
    if (ImGui::BeginPopup("##puzzle_themes")) {
        ImGui::SetNextItemWidth(px(320));
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::InputTextWithHint("##puzzle_filter", TR("A theme or an opening"), puzzles_filter_.data(),
                                 puzzles_filter_.size());
        const std::string filter = puzzles_filter_.data();
        const auto matches       = [&](const std::string& name) {
            if (filter.empty()) return true;
            return lower(name).find(lower(filter)) != std::string::npos;
        };
        ImGui::BeginChild("##puzzle_theme_list", ImVec2(px(420), px(360)));
        ImGui::TextDisabled("%s", TR("Themes"));
        for (const auto key : puzzleThemesShown()) {
            const auto name = puzzleThemeName(key);
            if (!matches(name)) continue;
            std::string count;
            if (store)
                if (const auto list = store->themeList(key)) count = ui::exactCount(store->themes()[*list].puzzles);
            if (ImGui::Selectable(fmt::format("{}{}##{}", name, rate(key), key).c_str(), puzzles_theme_ == key)) {
                choose(std::string(key));
                ImGui::CloseCurrentPopup();
            }
            if (!count.empty()) {
                ImGui::SameLine(px(300));
                ImGui::TextDisabled("%s", count.c_str());
            }
        }
        if (store && !store->openings().empty()) {
            ImGui::Spacing();
            ImGui::TextDisabled("%s", TR("Openings (puzzles before move 20)"));
            for (const auto& o : store->openings()) {
                const auto name = puzzleOpeningName(o.name);
                if (!matches(name)) continue;
                const auto key = std::string(OPENING_PREFIX) + o.name;
                if (ImGui::Selectable(fmt::format("{}##{}", name, key).c_str(), puzzles_theme_ == key)) {
                    choose(key);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine(px(300));
                ImGui::TextDisabled("%s", ui::exactCount(o.puzzles).c_str());
            }
        }
        ImGui::EndChild();
        ImGui::EndPopup();
    }
    if (!said.empty()) {
        std::string list;
        for (const auto& [kind, n] : said)
            list += (list.empty() ? "" : ", ") + fmt::format("{} {}", std::string(TR(mistakeKindName(kind))), n);
        ImGui::TextDisabled("%s",
                            trf("Your games say: {} this month (“To work on” of their reviews). These themes come "
                                "first.",
                                list)
                                .c_str());
    }
    // A race: its clock, its records and its rules, then what starts (#128).
    if (!puzzles_online_ && raceKindOf(how_)) {
        drawRaceChoice(enter, state, lock);
        ImGui::PopTextWrapPos();
        if (!ImGui::IsAnyItemActive()) saveChoice();
        ui::endCard();
        return;
    }

    // The difficulty: Lichess's five levels, and offline a range of the user's (#121); then what starts.
    ImGui::Spacing();
    const bool range_chosen = puzzles_difficulty_ == PuzzleDifficulty::Range;
    // Online, a range chosen offline asks at the user's level: Lichess knows no range.
    const auto level = range_chosen && puzzles_online_ ? PuzzleDifficulty::Normal : puzzles_difficulty_;
    const int base   = puzzles_online_ && lichessPuzzleRating() ? *lichessPuzzleRating()
                                                                : static_cast<int>(std::lround(rating.glicko.rating));
    for (const auto d : {PuzzleDifficulty::Easiest, PuzzleDifficulty::Easier, PuzzleDifficulty::Normal,
                         PuzzleDifficulty::Harder, PuzzleDifficulty::Hardest}) {
        const char* label = d == PuzzleDifficulty::Easiest  ? TR("Easiest")
                            : d == PuzzleDifficulty::Easier ? TR("Easier")
                            : d == PuzzleDifficulty::Normal ? TR("Your rating")
                            : d == PuzzleDifficulty::Harder ? TR("Harder")
                                                            : TR("Hardest");
        if (chip(label, level == d, difficultyKey(d))) {
            puzzles_difficulty_ = d;
            app_.setEnterStartsPuzzles(true);
        }
        const int offset = difficultyOffset(d);
        tip(offset == 0  ? trf("About {}, your rating", base)
            : offset < 0 ? trf("About {}, {} below your rating", base + offset, -offset)
                         : trf("About {}, {} above your rating", base + offset, offset));
        ImGui::SameLine(0, px(4));
    }
    if (!puzzles_online_) {
        ImGui::SameLine(0, px(8));
        const auto at = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddLine(ImVec2(at.x, at.y + px(3)),
                                            ImVec2(at.x, at.y + ImGui::GetFrameHeight() - px(3)),
                                            ImGui::GetColorU32(ImGuiCol_Separator));
        ImGui::Dummy(ImVec2(px(1), ImGui::GetFrameHeight()));
        ImGui::SameLine(0, px(8));
        if (chip(TR("Range…"), range_chosen, "range")) {
            puzzles_difficulty_ = PuzzleDifficulty::Range;
            app_.setEnterStartsPuzzles(true);
        }
        tip(trf("Puzzles of the ratings you choose, whatever yours: {} now.",
                puzzleRangeText(puzzles_low_, puzzles_high_)));
    }
    std::optional<std::size_t> left;  // a range's puzzles never seen, once counted
    bool row_open = true;             // the chips' row goes on with what starts
    if (!puzzles_online_ && range_chosen && store) {
        ImGui::Spacing();  // the Range chip ended its row
        row_open = false;
        if (const auto list = chosenList(*store)) left = drawRange(enter, *store, *list);
    } else if (puzzles_online_ && range_chosen) {
        ImGui::NewLine();
        row_open = false;
        wrapped(trf("Lichess chooses its puzzles around your Lichess rating, at one of these five levels. Your range "
                    "{} stays for offline puzzles.",
                    puzzleRangeText(puzzles_low_, puzzles_high_)),
                true);
    } else {
        ImGui::SameLine(0, px(12));
    }
    if (!puzzles_online_) {
        if (state.ready) {
            const bool none  = left && *left == 0;
            const auto n     = left && *left > 0 ? std::min<std::size_t>(*left, PUZZLE_SERIES) : PUZZLE_SERIES;
            const bool can   = lock.empty() && !none;
            const auto label = trn("Start · {} puzzle", "Start · {} puzzles", n, n);
            if (primaryButton(label.c_str(), can) || (enter && can)) {
                enter = false;
                startPuzzles();
            }
            tip(!lock.empty() ? lock
                : none
                    ? std::string(TR("Every puzzle of this choice was seen: widen the range, or choose another theme."))
                    : std::string(TR("On the Board page, its column becoming the puzzle's; never a puzzle you saw "
                                     "before.")));
            ImGui::SameLine(0, px(8));
            // A range's own words in Ctrl+K: its theme's name, then its bounds (an opening has none: Enter alone).
            std::string keys = TR("Enter · Ctrl+K “puzzles fork”");
            if (range_chosen && std::string_view(puzzles_theme_).rfind(OPENING_PREFIX, 0) == 0) {
                keys = TR("Enter");
            } else if (range_chosen) {
                const auto theme =
                    puzzles_theme_.empty() ? std::string() : lower(puzzleThemeName(puzzles_theme_)) + " ";
                keys = trf("Enter · Ctrl+K “puzzles {}{}-{}”", theme, puzzles_low_, puzzles_high_);
            }
            ImGui::TextDisabled("%s", keys.c_str());
        } else {
            if (row_open) ImGui::NewLine();
            drawPuzzleStoreCard();
        }
        ImGui::TextDisabled("%s", TR("What leaves the machine: nothing, once the database is downloaded."));
    } else {
        if (row_open) ImGui::NewLine();
        drawOnlinePuzzles(enter);
    }
    ImGui::PopTextWrapPos();
    if (!ImGui::IsAnyItemActive()) saveChoice();  // not while a range's bound is dragged
    ui::endCard();
}

std::optional<std::size_t> PuzzlesPage::drawRange(bool& enter, const study::PuzzleStore& store, int list) {
    constexpr int MIN = PUZZLE_RANGE_MIN, MAX = PUZZLE_RANGE_MAX, STEP = PUZZLE_RANGE_STEP;
    const int you      = static_cast<int>(std::lround(puzzleRating().glicko.rating));
    const auto* counts = countsOf(list);
    ImGui::Indent(px(4));

    // The range, where its middle is from the user's rating, the keys.
    {
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(puzzleRangeText(puzzles_low_, puzzles_high_).c_str());
        ImGui::PopFont();
        ImGui::SameLine();
        const int gap = (puzzles_low_ + puzzles_high_) / 2 - you;
        ImGui::TextDisabled("%s", (gap == 0  ? std::string(TR("· around your rating"))
                                   : gap < 0 ? trf("· its middle {} below your rating", -gap)
                                             : trf("· its middle {} above your rating", gap))
                                      .c_str());
    }

    // The track: the theme's puzzles by 50 points behind it (the ends with what is beyond them), the range's in the
    // accent, the user's rating dashed; a handle at each bound.
    const float width  = std::min(ImGui::GetContentRegionAvail().x - px(8), px(620));
    const float bars_h = px(48), handle_w = px(12), handle_h = px(20), axis_h = ImGui::GetTextLineHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const auto xOf      = [&](int v) {
        return origin.x + width * static_cast<float>(std::clamp(v, MIN, MAX) - MIN) / static_cast<float>(MAX - MIN);
    };
    auto* dl          = ImGui::GetWindowDrawList();
    const float top   = origin.y + ImGui::GetTextLineHeight();  // the user's rating written above the bars
    const float base  = top + bars_h;
    const ImU32 out   = ImGui::GetColorU32(ImGuiCol_FrameBgHovered);
    const ImU32 in    = (ui::ACCENT & 0x00FFFFFF) | 0xA0000000;
    const ImU32 muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    if (counts) {
        constexpr int BARS = (MAX - MIN) / STEP;
        std::array<uint64_t, BARS> bars{};
        for (std::size_t r = 0; r < counts->size(); ++r) {
            const int bar = std::clamp((static_cast<int>(r) - MIN) / STEP, 0, BARS - 1);
            bars[static_cast<std::size_t>(bar)] += (*counts)[r];
        }
        const uint64_t peak = std::max<uint64_t>(1, *std::max_element(bars.begin(), bars.end()));
        for (int i = 0; i < BARS; ++i) {
            const int from = MIN + i * STEP;
            const float h  = bars_h * static_cast<float>(bars[static_cast<std::size_t>(i)]) / static_cast<float>(peak);
            const bool on  = from >= puzzles_low_ && from < puzzles_high_;
            dl->AddRectFilled(ImVec2(xOf(from) + 0.5f, base - std::max(h, 1.0f)), ImVec2(xOf(from + STEP) - 0.5f, base),
                              on ? in : out);
        }
    } else {
        dl->AddRectFilled(ImVec2(origin.x, base - 1), ImVec2(origin.x + width, base), out);
    }
    dl->AddLine(ImVec2(xOf(puzzles_low_), base), ImVec2(xOf(puzzles_high_), base), ui::ACCENT, px(2));
    if (you >= MIN && you <= MAX) {
        const float x = xOf(you);
        for (float y = top; y < base; y += px(6))
            dl->AddLine(ImVec2(x, y), ImVec2(x, std::min(y + px(3), base)), ui::GOOD);
        const auto label = trf("you {}", you);
        const float w    = ImGui::CalcTextSize(label.c_str()).x;
        dl->AddText(ImVec2(x + w + px(4) > origin.x + width ? x - w - px(4) : x + px(4), origin.y), ui::GOOD,
                    label.c_str());
    }
    for (int v = 500; v <= MAX; v += 500) {
        const auto text = std::to_string(v);
        const float w   = ImGui::CalcTextSize(text.c_str()).x;
        dl->AddText(ImVec2(std::min(xOf(v) - w / 2, origin.x + width - w), base + handle_h / 2 + px(2)), muted,
                    text.c_str());
    }

    // The handles: dragged by 50, moved by the keys once focused (Tab, or a click), Enter or a double click to type.
    const auto handle = [&](int which, int& value, int low, int high) {
        ImGui::SetCursorScreenPos(ImVec2(xOf(value) - handle_w / 2, base - handle_h / 2));
        ImGui::InvisibleButton(which == 1 ? "##range_low" : "##range_high", ImVec2(handle_w, handle_h));
        const auto id     = ImGui::GetItemID();
        const bool active = ImGui::IsItemActive(), focused = ImGui::IsItemFocused();
        if (active && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f)) {
            const float at = (ImGui::GetIO().MousePos.x - origin.x) / width;
            const int v    = MIN + static_cast<int>(std::lround(at * (MAX - MIN) / STEP)) * STEP;
            value          = std::clamp(v, low, high);
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            range_typing_     = which;
            range_typing_new_ = true;
        }
        if (focused) {
            for (const auto key : {ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_PageUp, ImGuiKey_PageDown})
                ImGui::SetKeyOwner(key, id);
            int move = 0;
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, ImGuiInputFlags_Repeat, id)) move -= STEP;
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, ImGuiInputFlags_Repeat, id)) move += STEP;
            if (ImGui::IsKeyPressed(ImGuiKey_PageDown, ImGuiInputFlags_Repeat, id)) move -= 4 * STEP;
            if (ImGui::IsKeyPressed(ImGuiKey_PageUp, ImGuiInputFlags_Repeat, id)) move += 4 * STEP;
            if (move != 0) value = std::clamp(value + move, low, high);
            if (enter) {
                enter             = false;
                range_typing_     = which;
                range_typing_new_ = true;
            }
        }
        const bool lit = active || focused || ImGui::IsItemHovered();
        const ImVec2 min(xOf(value) - handle_w / 2, base - handle_h / 2);
        dl->AddRectFilled(min, ImVec2(min.x + handle_w, min.y + handle_h),
                          lit ? ImGui::GetColorU32(ImGuiCol_Text) : ui::ACCENT, px(3));
        if (ImGui::IsItemHovered() && !active)
            ImGui::SetTooltip("%s", which == 1
                                        ? TR("The lowest rating: drag it, or ←/→ once focused; Enter types it")
                                        : TR("The highest rating: drag it, or ←/→ once focused; Enter types it"));
    };
    handle(1, puzzles_low_, MIN, puzzles_high_ - STEP);
    handle(2, puzzles_high_, puzzles_low_ + STEP, MAX);

    // A bound typed in place of its handle: kept on Enter, as it is typed (1725), within the other bound.
    if (range_typing_ != 0) {
        int& value = range_typing_ == 1 ? puzzles_low_ : puzzles_high_;
        if (range_typing_new_) {
            const auto text = std::to_string(value);
            range_text_.fill(0);
            std::copy_n(text.begin(), std::min(text.size(), range_text_.size() - 1), range_text_.begin());
        }
        ImGui::SetCursorScreenPos(ImVec2(std::min(xOf(value) - px(28), origin.x + width - px(56)), base - px(12)));
        ImGui::SetNextItemWidth(px(56));
        if (range_typing_new_) ImGui::SetKeyboardFocusHere();
        const bool done = ImGui::InputText("##range_typed", range_text_.data(), range_text_.size(),
                                           ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue |
                                               ImGuiInputTextFlags_AutoSelectAll);
        if (done) {
            int v = 0;
            const std::string_view typed(range_text_.data());
            if (std::from_chars(typed.data(), typed.data() + typed.size(), v).ec == std::errc{})
                value = range_typing_ == 1 ? std::clamp(v, MIN, puzzles_high_ - STEP)
                                           : std::clamp(v, puzzles_low_ + STEP, MAX);
            range_typing_ = 0;
        } else if (!range_typing_new_ && !ImGui::IsItemActive()) {
            range_typing_ = 0;  // Esc, or a click elsewhere: the bound as it was
        }
        range_typing_new_ = false;
    }
    ImGui::SetCursorScreenPos(ImVec2(origin.x, base + handle_h / 2 + axis_h + px(6)));
    ImGui::Dummy(ImVec2(width, 0));

    // What the range holds.
    const auto left = rangeLeftOf(store, list);
    const auto name = puzzles_theme_.empty() ? std::string()
                      : std::string_view(puzzles_theme_).rfind(OPENING_PREFIX, 0) == 0
                          ? puzzleOpeningName(puzzles_theme_.substr(OPENING_PREFIX.size()))
                          : puzzleThemeName(puzzles_theme_);
    const auto warn = ImGui::ColorConvertU32ToFloat4(ui::WARN);
    if (!left) {
        ImGui::TextDisabled("%s", TR("Counting the puzzles of this range…"));
    } else if (*left == 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, warn);
        wrapped(name.empty() ? std::string(TR("You have seen every puzzle of this range: widen it."))
                             : trf("You have seen every puzzle of “{}” in this range: widen it, or choose another "
                                   "theme.",
                                   name));
        ImGui::PopStyleColor();
    } else if (*left < PUZZLE_SERIES) {
        ImGui::PushStyleColor(ImGuiCol_Text, warn);
        wrapped(name.empty()
                    ? trn("Only {} puzzle of this range that you have not seen: a shorter series.",
                          "Only {} puzzles of this range that you have not seen: a shorter series.", *left, *left)
                    : trn("Only {} puzzle of “{}” in this range that you have not seen: a shorter series.",
                          "Only {} puzzles of “{}” in this range that you have not seen: a shorter series.", *left,
                          *left, name));
        ImGui::PopStyleColor();
    } else {
        ImGui::TextDisabled(
            "%s", (name.empty() ? trn("{} puzzle of this range that you have not seen.",
                                      "{} puzzles of this range that you have not seen.", *left, ui::exactCount(*left))
                                : trn("{} puzzle of “{}” in this range that you have not seen.",
                                      "{} puzzles of “{}” in this range that you have not seen.", *left,
                                      ui::exactCount(*left), name))
                      .c_str());
    }
    ImGui::Unindent(px(4));
    return left;
}

void PuzzlesPage::drawOnlineProblem() {
    // What went wrong, with its repair (#146), and what is kept.
    const auto notice = onlineNotice();
    if (!notice) return;
    ImGui::PushTextWrapPos();
    if (const auto* fix = drawNotice(*notice, "puzzle_online_error")) repair(*fix);
    const auto net     = online_failure_.net;
    const bool refused = net == lichess::NetError::Unauthorized || net == lichess::NetError::Forbidden;
    if (!online_error_of_.empty() && refused) {
        wrapped(TR("Your answers are kept. Link the account again (Lichess page), then they are sent."), true);
    } else if (!online_error_of_.empty()) {
        wrapped(net == lichess::NetError::RateLimited
                    ? TR("Too many requests: sent again by itself in a minute; your answers are kept, even if "
                         "RookStudio is closed meanwhile.")
                    : TR("Your answers are kept, and sent again by themselves in a minute."),
                true);
    }
    ImGui::PopTextWrapPos();
}

// A batch's line (#257): its theme, what is done, what one does with it. The theme chosen's is tinted.
void PuzzlesPage::drawOnlineBatch(lichess::OnlineBatch& batch, const std::string& lock) {
    const auto angle   = batch.angle;  // the batch may go before the line's end
    const bool chosen  = angle == onlineAngle();
    const bool sending = online_send_.valid() && online_sent_ == angle;
    const auto choose  = [&] {
        const auto themes = puzzleThemesShown();
        const bool theme  = std::find(themes.begin(), themes.end(), angle) != themes.end();
        puzzles_theme_    = angle == "mix" ? std::string() : theme ? angle : std::string(OPENING_PREFIX) + angle;
        app_.setEnterStartsPuzzles(true);
    };
    const ui::Id id(angle.c_str());
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(12), px(7)));
    ImGui::PushStyleColor(ImGuiCol_Border, chosen ? ui::ACCENT : ImGui::GetColorU32(ImGuiCol_Border));
    if (chosen)
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ui::mix(ImGui::GetColorU32(ImGuiCol_ChildBg), ui::ACCENT, 0.08f));
    ImGui::BeginChild("##batch", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
    if (chosen) ImGui::PopStyleColor();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    // Three columns, the last one at the right; under the second in a narrow window.
    const float wide  = ImGui::GetContentRegionAvail().x;
    const bool narrow = wide < px(780);
    const float start = ImGui::GetCursorPosX(), second = start + px(270);
    const float actions = px(355);
    // The theme, a click chooses it.
    ImGui::BeginGroup();
    if (ImGui::Selectable(angleName(angle).c_str(), false, 0, ImVec2(px(250), 0))) choose();
    ImGui::TextDisabled("%s", (levelName(batch.difficulty) + " · " + receivedText(batch.received, app_.now())).c_str());
    ImGui::EndGroup();
    // How far.
    const auto right = std::count_if(batch.results.begin(), batch.results.end(), [](const auto& x) { return x.win; });
    ImGui::SameLine(second);
    ImGui::BeginGroup();
    ImGui::Dummy(ImVec2(0, px(4)));
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    ImGui::ProgressBar(static_cast<float>(batch.results.size()) / static_cast<float>(batch.puzzles.size()),
                       ImVec2(narrow ? -1.0f : wide - px(270) - actions - px(20), px(6)), "");
    ImGui::PopStyleColor();
    std::string progress = trf("{} done of {} · {} right", batch.results.size(), batch.puzzles.size(), right);
    if (batch.taken > 0) progress += " · " + trf("{} sent", batch.taken);
    ImGui::TextDisabled("%s", progress.c_str());
    ImGui::EndGroup();
    // What one does.
    const float tall = ImGui::GetItemRectSize().y;
    if (narrow)
        ImGui::SetCursorPosX(second);
    else
        ImGui::SameLine(start + wide - actions);
    ImGui::BeginGroup();
    if (!narrow) ImGui::Dummy(ImVec2(0, std::max(0.0f, (tall - ImGui::GetFrameHeight()) * 0.5f - px(4))));
    ImGui::AlignTextToFramePadding();
    bool gone          = false;
    const auto answers = [](std::size_t n) { return trn("{} answer", "{} answers", n, n); };
    if (sending) {
        ImGui::TextDisabled("%s", trf("Sending your {} answers to Lichess…", online_sent_count_).c_str());
    } else if (batch.leaving) {
        ImGui::TextDisabled("%s", TR("Dropped once its answers are sent."));
    } else if (batch.done()) {
        const bool can = lock.empty() && !online_ask_.valid();
        if (chosen ? primaryButton(TR("Get another batch"), can) : can && ImGui::Button(TR("Get another batch"))) {
            choose();
            startPuzzles();
            gone = true;
        }
        ImGui::SameLine();
        if (!gone && ImGui::Button(TR("Remove##batch"))) {
            leaveBatch(angle);
            gone = true;
        }
    } else {
        if (batch.waiting() > 0) {
            if (ImGui::Button(trf("Send {}", answers(batch.waiting())).c_str())) sendAnswers(angle);
            tip(
                std::string(TR("Without waiting for the batch's end: your Lichess rating moves now, and the batch goes "
                               "on.")));
            ImGui::SameLine();
        }
        if (batch.left() > 0) {
            const auto label = batch.results.empty()
                                   ? trn("Start · {} puzzle", "Start · {} puzzles", batch.left(), batch.left())
                                   : trn("Resume · {} left", "Resume · {} left", batch.left(), batch.left());
            const bool go =
                chosen ? primaryButton(label.c_str(), lock.empty()) : lock.empty() && ImGui::Button(label.c_str());
            if (!lock.empty()) tip(lock);
            if (go) {
                choose();
                startPuzzles();
            }
            ImGui::SameLine();
        }
        if (ui::iconOnlyButton("##leave_batch", ui::Icon::Close, TR("Drop this batch…"))) online_leaving_ = angle;
        if (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Delete)) online_leaving_ = angle;
    }
    ImGui::EndGroup();
    if (!gone && !sending && online_leaving_ == angle) {  // asked first: its puzzles left are lost
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(batch.waiting() > 0
                                   ? trf("Send {}, then drop the batch?", answers(batch.waiting())).c_str()
                                   : TR("Drop this batch?"));
        ImGui::SameLine();
        if (primaryButton(TR("Drop the batch")) || keyboard::enterPressed()) {
            leaveBatch(angle);
            gone = true;
        }
        ImGui::SameLine();
        if (ImGui::Button(TR("Keep the batch")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) online_leaving_.clear();
    }
    if (!gone && online_error_of_ == angle && !online_error_.empty()) drawOnlineProblem();
    ImGui::EndChild();
}

void PuzzlesPage::drawOnlinePuzzles(bool& enter) {
    const auto* account = app_.lichessAccount();
    if (!account) {
        wrapped(TR("Puzzles online come from your Lichess account: link it first. Offline puzzles need no account."),
                true);
        if (ImGui::Button(TR("Link the Lichess account…"))) app_.startLichessLink({}, {});
        return;
    }
    if (!puzzleScopes()) {
        beginTinted("##puzzle_scopes", ui::ACCENT, PAGE_TINT);
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(TR("The first time: Lichess asks for two more permissions"));
        wrapped(TR("Reading your puzzles (puzzle:read), for puzzles at your rating that you never saw; writing your "
                   "results (puzzle:write). Lichess's page opens; your account stays linked meanwhile, and the token "
                   "it replaces is revoked."),
                true);
        if (app_.lichessLinking()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                               TR("Waiting for Lichess: allow RookStudio in the browser's page, then come back here."));
        } else {
            if (app_.lichessLinkError().failed())
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                   lichess::gaveNothing(app_.lichessLinkError()).c_str());
            if (primaryButton(TR("Allow on Lichess…")) || enter) {
                enter = false;
                askPuzzleScopes();
            }
            ImGui::SameLine();
            if (ImGui::Button(TR("Not now##puzzle_scopes"))) puzzles_online_ = false;
        }
        ImGui::PopTextWrapPos();
        endTinted();
        return;
    }
    auto& batches    = onlineBatches();
    const auto lock  = puzzleLock();
    const auto angle = onlineAngle();
    {
        const auto rating = lichessPuzzleRating();
        ImGui::TextDisabled("%s", (rating ? trf("{} · Lichess puzzle rating {}", account->username, *rating)
                                          : std::string(account->username))
                                      .c_str());
    }
    // What starts: the theme's batch, under it, or a batch to ask for. Enter does it.
    const auto* chosen = batches.find(angle);
    if (online_ask_.valid()) {
        ImGui::TextDisabled("%s", TR("Asking Lichess for a batch…"));
    } else if (chosen && !chosen->done()) {
        std::string text = trf("The batch of “{}” is below.", angleName(angle));
        if (const std::string level = difficultyKey(puzzles_difficulty_); level != chosen->difficulty)
            text += " " + trf("“{}” is for the next one.", levelName(level));
        ImGui::TextDisabled("%s", text.c_str());
    } else if (batches.open() >= lichess::PUZZLE_BATCHES) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(ui::WARN));
        wrapped(trf("{} batches are under way: finish one, or leave one, before you ask for another.",
                    lichess::PUZZLE_BATCHES));
        ImGui::PopStyleColor();
    } else if (!chosen) {
        const auto label =
            trn("Get a batch · {} puzzle", "Get a batch · {} puzzles", lichess::PUZZLE_BATCH, lichess::PUZZLE_BATCH);
        if (primaryButton(label.c_str(), lock.empty())) enter = true;
        tip(lock.empty() ? std::string(TR("Fifty puzzles you never saw, at your Lichess rating, of the theme chosen; "
                                          "kept on the disk until their results are sent."))
                         : lock);
    }
    if (enter && online_leaving_.empty() && lock.empty() && !online_ask_.valid()) {
        enter = false;
        startPuzzles();
    }
    // The batches, a line each (#257).
    if (!batches.list.empty()) {
        std::size_t waiting = 0, several = 0;
        for (const auto& b : batches.list) {
            waiting += b.waiting();
            several += b.waiting() > 0;
        }
        ImGui::Spacing();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Your batches"));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("· on the disk, solved offline too"));
        if (several > 1) {
            ImGui::SameLine(0, px(16));
            if (ImGui::SmallButton(trn("Send all {} answer", "Send all {} answers", waiting, waiting).c_str())) {
                for (auto& b : batches.list) b.to_send = b.waiting() > 0;
                saveOnlineBatches();
                online_retry_ = {};
                online_refused_token_.clear();
                sendNextAnswers();
            }
        }
        // By their themes: a line may take its batch away.
        std::vector<std::string> angles;
        for (const auto& b : batches.list) angles.push_back(b.angle);
        for (const auto& a : angles)
            if (auto* b = batches.find(a)) drawOnlineBatch(*b, lock);
        if (auto* b = batches.find(angle); b && b->left() > 0) {
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", trf("The answers of “{}”:", angleName(angle)).c_str());
            ImGui::SameLine();
            if (ImGui::RadioButton(TR("Rated"), b->rated)) {
                b->rated = true;
                saveOnlineBatches();
            }
            ImGui::SameLine();
            if (ImGui::RadioButton(TR("Unrated, to try"), !b->rated)) {
                b->rated = false;
                saveOnlineBatches();
            }
        }
    }
    if (!online_error_.empty() && !batches.find(online_error_of_)) drawOnlineProblem();
    // The last 30 days on Lichess, by theme: asked once a session.
    if (!online_dashboard_asked_) {
        online_dashboard_asked_ = true;
        online_dashboard_job_ =
            std::async(std::launch::async, [token = account->token, stop = app_.jobs().cancelFlag()] {
                return lichess::puzzleDashboard(token, 30, stop.get());
            });
    }
    if (isReady(online_dashboard_job_)) {
        if (auto answer = online_dashboard_job_.get(); answer.value) online_dashboard_ = std::move(*answer.value);
    }
    if (online_dashboard_ && online_dashboard_->nb > 0) {
        ImGui::Spacing();
        ImGui::TextUnformatted(TR("Your last 30 days on Lichess"));
        ImGui::SameLine();
        ImGui::TextDisabled("%s",
                            trf("· {} puzzles, {} % right at the first try · by theme, read with puzzle:read",
                                online_dashboard_->nb, 100 * online_dashboard_->first_wins / online_dashboard_->nb)
                                .c_str());
        int shown = 0;
        for (const auto& t : online_dashboard_->themes) {
            // The motifs and mates, not the phases or the lengths that every puzzle has.
            if (t.nb == 0 || t.key == "middlegame" || t.key == "endgame" || t.key == "opening" || t.key == "short" ||
                t.key == "long" || t.key == "veryLong" || t.key == "oneMove" || t.key == "advantage" ||
                t.key == "crushing" || t.key == "equality" || t.key == "mate")
                continue;
            if (shown > 0) ImGui::SameLine(0, px(18));
            ImGui::BeginGroup();
            ImGui::TextUnformatted(puzzleThemeName(t.key).c_str());
            ImGui::TextDisabled("%s", trf("{} % · {} done", 100 * t.first_wins / t.nb, t.nb).c_str());
            ImGui::EndGroup();
            if (++shown == 4) break;
        }
    }
    if (batches.sent_at > 0) {
        const auto when  = timeOrDay(batches.sent_at, app_.now());
        const bool taken = batches.sent_status == "accepted";
        ImGui::TextDisabled("%s",
                            (taken ? trf("The last results sent: {}, {} answers, taken.", when, batches.sent_count)
                                   : trf("The last results sent: {}, {} answers.", when, batches.sent_count))
                                .c_str());
    }
    ImGui::TextDisabled("%s", TR("What leaves the machine: the batch asked for (its theme, its difficulty), then each "
                                 "puzzle's id with right or wrong, rated or not; your last 30 days are asked once a "
                                 "session."));
}

void PuzzlesPage::drawPuzzleStoreCard() {
    if (!offline_puzzles_) return;
    const ui::TopicRegion topic(guide::topics::Puzzles);
    auto& puzzles    = *offline_puzzles_;
    const auto state = puzzles.state();
    const ui::Card card("##puzzle_store");
    const ui::TextWrap wrap;
    ui::inlineIcon(ui::Icon::Download, ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::SameLine();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Lichess's puzzles, offline"));
    ImGui::PopFont();
    ImGui::SameLine();
    ui::guideLink("puzzles_help", guide::topics::Puzzles);
    // During: the progress, Cancel.
    if (puzzles.busy()) {
        const auto& p    = puzzles.progress();
        const auto size  = p.size.load();
        const auto bytes = p.bytes.load();
        if (p.writing) {
            const auto total = p.total.load(), written = p.written.load();
            ImGui::TextUnformatted(
                trf("Sorting them by rating: {} puzzles of {}", ui::exactCount(written), ui::exactCount(total))
                    .c_str());
            ImGui::ProgressBar(
                total ? static_cast<float>(static_cast<double>(written) / static_cast<double>(total)) : 0.0f,
                ImVec2(-1, px(8)), "");
        } else {
            if (offline_puzzles_from_ == 0 && bytes > 0) offline_puzzles_from_ = bytes;
            const double seconds = std::chrono::duration<double>(Clock::now() - offline_puzzles_since_).count();
            const double rate    = seconds > 3 && bytes > offline_puzzles_from_
                                       ? static_cast<double>(bytes - offline_puzzles_from_) / seconds
                                       : 0.0;
            ImGui::TextUnformatted((size ? trf("{} read of {} · {} puzzles kept", formatBytes(bytes), formatBytes(size),
                                               ui::exactCount(p.kept))
                                    : bytes
                                        ? trf("{} read · {} puzzles kept", formatBytes(bytes), ui::exactCount(p.kept))
                                        : std::string(TR("Connecting…")))
                                       .c_str());
            if (size) {
                const int percent = static_cast<int>(100.0 * static_cast<double>(bytes) / static_cast<double>(size));
                ImGui::SameLine();
                ImGui::TextDisabled(
                    "%s", rate > 0 ? trf("{} % · about {} left", percent,
                                         ui::formatDuration(static_cast<double>(size - std::min(size, bytes)) / rate))
                                         .c_str()
                                   : fmt::format("{} %", percent).c_str());
            }
            ImGui::ProgressBar(size ? static_cast<float>(static_cast<double>(bytes) / static_cast<double>(size)) : 0.0f,
                               ImVec2(-1, px(8)), "");
        }
        ImGui::TextDisabled("%s",
                            TR("Read while it downloads. Cut short (Cancel, the network, the program closed), the "
                               "download goes on from where it stopped."));
        if (ImGui::Button(TR("Cancel##offline_puzzles"))) puzzles.cancel();
        return;
    }
    // Ready: what is kept, Update, Remove them.
    if (state.ready) {
        ui::inlineIcon(ui::Icon::Check, ui::GOOD);
        ImGui::SameLine();
        std::string what = trf("{} puzzles · {}", ui::exactCount(state.puzzles), formatBytes(state.bytes));
        if (!state.date.empty()) what += " · " + trf("the file of {}", state.date);
        ImGui::TextUnformatted(what.c_str());
        ImGui::TextDisabled("%s", TR("Lichess publishes the file again each month: Update reads the new one, the "
                                     "puzzles kept answering meanwhile. Your rating, results and puzzles to review "
                                     "are kept apart: removing the database leaves them."));
        if (state.stopped) {
            ImGui::TextUnformatted(
                trf("An update stopped at {} of {}.", formatBytes(state.stopped_at), formatBytes(state.size)).c_str());
            if (!offline_puzzles_error_.empty()) {
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", offline_puzzles_error_.c_str());
                ui::pathTooltip(offline_puzzles_failure_.path);  // the file, out of the sentence (#141)
            }
            if (ImGui::Button(TR("Go on##offline_puzzles_update"))) startOffline(state.source);
            ImGui::SameLine();
            if (ImGui::Button(TR("Forget it##offline_puzzles"))) {
                puzzles.forgetStopped();
                offline_puzzles_error_.clear();
                offline_puzzles_failure_ = {};
            }
        } else if (offline_puzzles_remove_) {
            ImGui::TextUnformatted(trf("Remove Lichess's puzzles kept offline? It frees {}; having them again means "
                                       "downloading the file again.",
                                       formatBytes(state.bytes))
                                       .c_str());
            if (ImGui::Button(TR("Remove the puzzles##offline_puzzles_yes"))) {
                if (puzzle_ && puzzle_->source == PuzzleRun::Source::Offline) closePuzzles(true);
                puzzles.remove();
                offline_puzzles_remove_ = false;
                offline_puzzles_note_.clear();
            }
            ImGui::SameLine();
            if (ImGui::Button(TR("Keep the puzzles##offline_puzzles")) || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                offline_puzzles_remove_ = false;
        } else {
            ImGui::BeginDisabled(offline_puzzles_update_.valid());
            if (ImGui::Button(TR("Update##offline_puzzles"))) {
                offline_puzzles_note_.clear();
                offline_puzzles_update_ = std::async(std::launch::async, [stop = app_.jobs().cancelFlag()] {
                    return evalsSize(lichess::puzzlesUrl(), stop.get());
                });
            }
            ImGui::EndDisabled();
            tip(
                TR("Asks database.lichess.org for its file's date; a newer file is read while it downloads, the "
                   "puzzles kept answering until it is ready."));
            ImGui::SameLine();
            if (ImGui::Button(trf("Remove the puzzles · frees {}##offline_puzzles", formatBytes(state.bytes)).c_str()))
                offline_puzzles_remove_ = true;
            if (offline_puzzles_update_.valid()) ImGui::TextDisabled("%s", TR("Asking database.lichess.org…"));
            if (!offline_puzzles_note_.empty()) ImGui::TextDisabled("%s", offline_puzzles_note_.c_str());
        }
        return;
    }
    // A preparation cut short.
    if (state.stopped) {
        ImGui::TextUnformatted(
            (state.size ? trf("The download stopped at {} of {}: {} puzzles read so far.",
                              formatBytes(state.stopped_at), formatBytes(state.size), ui::exactCount(state.kept))
                        : trf("The download stopped at {}: {} puzzles read so far.", formatBytes(state.stopped_at),
                              ui::exactCount(state.kept)))
                .c_str());
        if (!offline_puzzles_error_.empty()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", offline_puzzles_error_.c_str());
            ui::pathTooltip(offline_puzzles_failure_.path);  // the file, out of the sentence (#141)
        }
        if (ImGui::Button(TR("Go on##offline_puzzles"))) startOffline(state.source);
        tip(TR("Reads the rest of the file, from where it stopped."));
        ImGui::SameLine();
        if (ImGui::Button(TR("Start again##offline_puzzles"))) {
            puzzles.forgetStopped();
            offline_puzzles_error_.clear();
            offline_puzzles_failure_ = {};
        }
        return;
    }
    // Before: the file, its size, the disk.
    const auto free = freeSpace(puzzles.folder());
    wrapped(
        trf("Lichess's puzzle database (database.lichess.org, CC0): {} puzzles in November 2026, with their themes, "
            "ratings and openings. Downloaded once, on your click, and kept on your disk, it gives puzzles without "
            "a network.",
            ui::exactCount(PUZZLES_COUNT)),
        true);
    std::string disk = trf("The file: about {}, read while it downloads, never kept · on the disk: about {}",
                           formatBytes(PUZZLES_FILE_BYTES), formatBytes(PUZZLES_STORE_BYTES));
    if (free > 0) disk += " · " + trf("{} free", formatBytes(free));
    ImGui::TextDisabled("%s", disk.c_str());
    if (free > 0 && free < PUZZLES_STORE_BYTES * 2)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           trf("This disk lacks room: free at least {} in {}.",
                               formatBytes(PUZZLES_STORE_BYTES * 2 - free), puzzles.folder().parent_path().string())
                               .c_str());
    if (!offline_puzzles_error_.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", offline_puzzles_error_.c_str());
        ui::pathTooltip(offline_puzzles_failure_.path);  // the file, out of the sentence (#141)
    }
    if (primaryButton(trf("Download · {}", formatBytes(PUZZLES_FILE_BYTES)).c_str()))
        startOffline(lichess::puzzlesUrl());
    tip(
        TR("Downloads Lichess's puzzle database and keeps it while it arrives; a download cut short goes on from where "
           "it stopped."));
    ImGui::SameLine();
    if (ImGui::Button(TR("A file already downloaded…##offline_puzzles"))) app_.choosePuzzleFile();
    tip(TR("lichess_db_puzzle.csv.zst, from database.lichess.org: read from the disk, nothing is downloaded."));
    ImGui::TextDisabled("%s", TR("What leaves the machine: the request for the file to database.lichess.org, its size "
                                 "said before. Then nothing."));
}

}  // namespace fcg
