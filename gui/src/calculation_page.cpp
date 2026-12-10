// Calculation (#211, mockup M27, Calc and Main), a module of its own (calculation_page.hpp): the Training page's part
// "Calculation", its card on the Today part, and an exercise on the Board page in three steps, the candidates, the
// lines, the engine's verdict.
//
// The keys: during step 1, a move typed (its first letter opens the field), Enter after each, Backspace takes the last
// one away, Ctrl+Enter when the candidates are in; during step 2, Tab and Shift+Tab from a line to the next, ↑ ↓ its
// verdict, Shift held alone the end of the line on the board, Ctrl+Enter checks; Alt+H a hint (the moment, the idea);
// during the check, Esc back to the lines; after the verdict, Enter the next exercise, ← → through the line shown on
// the board, Home back to the exercise; Escape stops.

#include "calculation_page.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <random>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <study/fsrs_json.hpp>
#include <study/game_tree.hpp>
#include <study/puzzles.hpp>

#include "board_text.hpp"
#include "board_view.hpp"
#include "collections.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "mistakes.hpp"
#include "puzzles.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

using Step  = CalcRun::Step;
using Clock = std::chrono::steady_clock;

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::beginTinted;
using ui::endTinted;
using ui::primaryButton;
using ui::wrapped;

// About two and a half minutes an exercise asked again, for the time the day's review foresees.
constexpr int64_t CALC_ANSWER_MS = 150000;
// Shift held this long alone shows the end of the line; a shorter tap shows it this long.
constexpr double SHIFT_HOLD_S = 0.25;
constexpr double SHIFT_TAP_S  = 2.0;
// Nothing typed for this long: the engine may search what the lines typed will need.
constexpr double QUIET_S = 1.2;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

std::string uciOf(chess::Move move) { return chess::uci::moveToUci(move, false); }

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

// The moves of `uci` that play from `board`, up to the first that does not.
std::vector<chess::Move> movesOf(chess::Board board, const std::vector<std::string>& uci) {
    std::vector<chess::Move> out;
    for (const auto& u : uci) {
        const auto m = moveOn(board, u);
        if (m == chess::Move::NO_MOVE) break;
        out.push_back(m);
        board.makeMove<true>(m);
    }
    return out;
}

std::string sideToPlay(chess::Color side) {
    return side == chess::Color::WHITE ? std::string(TR("White to play")) : std::string(TR("Black to play"));
}

// Whether a key other than Shift was pressed, or a character typed, in this frame: Shift then was a capital's.
bool otherKeyPressed() {
    if (ImGui::GetIO().InputQueueCharacters.Size > 0) return true;
    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
        const auto key = static_cast<ImGuiKey>(k);
        if (key == ImGuiKey_LeftShift || key == ImGuiKey_RightShift || key == ImGuiKey_ReservedForModShift) continue;
        if (ImGui::IsKeyPressed(key, false)) return true;
    }
    return false;
}

// The verdicts in the order ↑ ↓ goes through them.
constexpr CalcVerdict VERDICTS[] = {CalcVerdict::None, CalcVerdict::Mate, CalcVerdict::Wins, CalcVerdict::Equal,
                                    CalcVerdict::Loses};

CalcVerdict stepVerdict(CalcVerdict v, int by) {
    int at = 0;
    for (int i = 0; i < 5; ++i)
        if (VERDICTS[i] == v) at = i;
    at = std::clamp(at + by, 0, 4);
    return VERDICTS[at];
}

// What a line field's callback saw: Tab, ↑ ↓.
struct FieldKeys {
    int tab     = 0;
    int history = 0;
    bool at_end = false;  // given the focus: the cursor after the text, which a letter would otherwise replace
};

int fieldCallback(ImGuiInputTextCallbackData* data) {
    auto* k = static_cast<FieldKeys*>(data->UserData);
    if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion) {
        k->tab = 1;
    } else if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) {
        k->history = data->EventKey == ImGuiKey_UpArrow ? -1 : 1;
    } else if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter) {
        // Alt+H is a hint, not an h (AltGr, Ctrl+Alt, still types its characters).
        const auto& io = ImGui::GetIO();
        if (io.KeyAlt && !io.KeyCtrl) return 1;
    } else if (data->EventFlag == ImGuiInputTextFlags_CallbackAlways && k->at_end) {
        data->CursorPos = data->SelectionStart = data->SelectionEnd = data->BufTextLen;
        k->at_end                                                   = false;
    }
    return 0;
}

}  // namespace

CalculationPage::CalculationPage(CalculationContext& app) : app_(app) {}

CalculationPage::~CalculationPage() = default;

// ---------------------------------------------------------------------------
// The profile

const CalcChoice& CalculationPage::choice() {
    if (!choice_) choice_ = readCalcChoice(folder());
    return *choice_;
}

void CalculationPage::setChoice(const CalcChoice& c) {
    (void)choice();
    *choice_ = c;
    if (!app_.scripted()) (void)writeCalcChoice(folder(), c);
}

const std::vector<CalcResult>& CalculationPage::results() {
    if (!results_) results_ = readCalcResults(folder());
    return *results_;
}

std::map<std::string, CalcCard>& CalculationPage::cards() {
    if (!cards_) cards_ = readCalcCards(folder());
    return *cards_;
}

// ---------------------------------------------------------------------------
// The sources

std::string CalculationPage::sourceProblem(CalcSource source) {
    switch (source) {
        case CalcSource::Puzzles:
            return app_.puzzleStore() ? std::string()
                                      : std::string(TR("Lichess's puzzle database is not on this computer."));
        case CalcSource::Collection:
            return app_.exerciseCollections().empty() ? std::string(TR("No collection yet.")) : std::string();
        case CalcSource::Mistakes:
            return app_.mistakeExercises().empty() ? std::string(TR("No exercise of your mistakes yet."))
                                                   : std::string();
        default:
            return {};
    }
}

std::optional<CalcExercise> CalculationPage::pickExercise(CalcSource source) {
    start_error_.clear();
    std::set<std::string> tried;
    for (const auto& r : results()) tried.insert(r.id);
    const uint64_t seed = static_cast<uint64_t>(app_.now()) * 31 + ++picks_;
    switch (source) {
        case CalcSource::Puzzles: {
            const auto store = app_.puzzleStore();
            if (!store) {
                start_error_ = sourceProblem(source);
                return std::nullopt;
            }
            std::set<std::string> seen;
            for (const auto& id : tried)
                if (id.rfind("lichess:", 0) == 0) seen.insert(id.substr(8));
            if (const auto p = pickCalcPuzzle(*store, app_.puzzleLevel(), seen, seed))
                if (auto e = puzzleExercise(*p)) return e;
            start_error_ = TR("No puzzle of 3 moves or more is left near your rating.");
            return std::nullopt;
        }
        case CalcSource::Collection: {
            const auto& all     = app_.exerciseCollections();
            const Collection* c = nullptr;
            for (const auto& one : all)
                if (one.id == choice().collection) c = &one;
            if (!c && !all.empty()) c = &all.front();
            if (!c || c->exercises.empty()) {
                start_error_ = c ? std::string(TR("This collection has no exercise.")) : sourceProblem(source);
                return std::nullopt;
            }
            // The first exercise not tried yet, else one at random.
            std::optional<std::size_t> place;
            for (std::size_t i = 0; i < c->exercises.size() && !place; ++i)
                if (!tried.contains(fmt::format("collection:{}#{}", c->id, i))) place = i;
            if (!place) place = static_cast<std::size_t>(seed % c->exercises.size());
            const auto& ex  = c->exercises[*place];
            const auto name = ex.name.empty() ? trf("exercise {}", *place + 1) : ex.name;
            auto e          = positionExercise(ex.fen, "", fmt::format("{} · {}", c->name, name));
            if (!e) {
                start_error_ = TR("This exercise's position cannot be played.");
                return std::nullopt;
            }
            e->id         = fmt::format("collection:{}#{}", c->id, *place);
            e->source     = CalcSource::Collection;
            e->collection = c->id;
            e->place      = *place;
            return e;
        }
        case CalcSource::Mistakes: {
            const auto list = app_.mistakeExercises();
            if (list.empty()) {
                start_error_ = sourceProblem(source);
                return std::nullopt;
            }
            std::vector<const MistakeExercise*> fresh;
            for (const auto* m : list)
                if (!tried.contains(fmt::format("mistake:{:016x}", m->key))) fresh.push_back(m);
            const auto& from = fresh.empty() ? list : fresh;
            const auto* m    = from[static_cast<std::size_t>(seed % from.size())];
            // The position before the mistake, the opponent's move that led to it.
            const auto before  = m->moves.empty() ? std::vector<std::string>{}
                                                  : std::vector<std::string>(m->moves.begin(), m->moves.end() - 1);
            chess::Board board = m->start_fen.empty() ? chess::Board() : chess::Board(m->start_fen);
            for (const auto& mv : movesOf(board, before)) board.makeMove<true>(mv);
            const auto last = m->moves.empty() ? std::string() : m->moves.back();
            const auto who =
                fmt::format("{} – {}", m->white.empty() ? "?" : m->white, m->black.empty() ? "?" : m->black);
            auto e = positionExercise(board.getFen(), last, trf("Your game: {}", who));
            if (!e) {
                start_error_ = TR("This exercise's position cannot be played.");
                return std::nullopt;
            }
            e->id      = fmt::format("mistake:{:016x}", m->key);
            e->source  = CalcSource::Mistakes;
            e->mistake = m->key;
            return e;
        }
        default:
            return std::nullopt;
    }
}

std::string CalculationPage::sourcesText() {
    // Two at most: the card's line is short.
    std::vector<std::string> parts;
    if (app_.puzzleStore()) parts.emplace_back(TR("Lichess puzzles of 3 moves or more"));
    if (!app_.exerciseCollections().empty()) parts.emplace_back(TR("your collections"));
    if (!app_.mistakeExercises().empty() && parts.size() < 2) parts.emplace_back(TR("your mistakes"));
    if (parts.empty()) return TR("the puzzles once downloaded");
    return parts.size() == 1 ? parts.front() : fmt::format("{}, {}", parts[0], parts[1]);
}

// ---------------------------------------------------------------------------
// Starting and closing

bool CalculationPage::start(std::optional<CalcMode> mode) {
    const auto& c = choice();
    if (const auto lock = app_.sessionLock(); !lock.empty()) {
        start_error_ = lock;
        app_.toast(lock);
        return false;
    }
    if (!app_.analysisEngine()) {
        start_error_ = TR("No engine to check your lines: add one on the Engines page.");
        return false;
    }
    auto e = pickExercise(c.from);
    if (!e) return false;
    return startExercise(std::move(*e), mode.value_or(c.mode));
}

bool CalculationPage::startExercise(CalcExercise exercise, CalcMode mode) {
    if (const auto lock = app_.sessionLock(); !lock.empty()) {
        start_error_ = lock;
        app_.toast(lock);
        return false;
    }
    start_error_.clear();
    auto run  = std::make_unique<CalcRun>();
    run->mode = mode;
    // The Board taken, the session that holds it closed (the day's review going on): its game goes among the recent
    // games (Ctrl+Tab), given back at the end; the column at the tree rather than the notation's editing.
    run->taken = app_.takeBoard(trf("Calculation · {}", exercise.title), true);
    if (const auto* engine = app_.analysisEngine()) {
        AnalysisSettings settings;
        settings.engine  = engine->name;
        settings.threads = 1;  // point 19: one thread, about a second a position
        settings.hash    = app_.analysisSettings().hash;
        settings.multipv = CALC_ROOT_LINES;
        run->engine.start(*engine, settings);
        run->engine_name = engine->name;
    }
    run_       = std::move(run);
    auto& r    = *run_;
    r.exercise = std::move(exercise);
    r.step     = r.mode == CalcMode::Blind ? Step::Lines : Step::Candidates;
    r.lines.clear();
    if (r.mode == CalcMode::Blind) r.lines.emplace_back();
    r.focus_asked = r.mode == CalcMode::Blind ? 0 : -1;
    r.started     = Clock::now();
    makeLadder();
    showBoard();
    return true;
}

void CalculationPage::nextExercise() {
    if (!run_) return;
    auto& r = *run_;
    std::optional<CalcExercise> next;
    if (r.review) {
        if (r.queue.empty()) {
            r.step = Step::End;
            return;
        }
        next = std::move(r.queue.front());
        r.queue.pop_front();
    } else {
        const auto source = r.exercise.source == CalcSource::Position ? choice().from : r.exercise.source;
        next              = pickExercise(source);
        if (!next) {
            // None left: the part says why (start_error_).
            closeRun(true);
            app_.showTrainingPage(TrainingPart::Calculation);
            return;
        }
    }
    // The same run, the same engine: the exercise's state anew.
    r.engine.halt();
    r.exercise = std::move(*next);
    r.step     = r.mode == CalcMode::Blind ? Step::Lines : Step::Candidates;
    r.candidates.clear();
    r.lines.clear();
    if (r.mode == CalcMode::Blind) r.lines.emplace_back();
    r.focused     = 0;
    r.focus_asked = r.mode == CalcMode::Blind ? 0 : -1;
    r.ladder      = {};
    r.ladder_made = false;
    r.shown.reset();
    r.shown_until  = 0;
    r.verdict_line = -1;
    r.searches.clear();
    r.asked.reset();
    r.error.clear();
    r.report  = {};
    r.started = Clock::now();
    makeLadder();
    showBoard();
}

bool CalculationPage::startReview() {
    if (!app_.sessionLock().empty()) return false;
    const auto due = calcCardsDue(cards(), trainingDay(app_.now()).end);
    if (due.empty()) return false;
    std::deque<CalcExercise> queue;
    for (const auto* c : due) queue.push_back(c->exercise);
    auto first = std::move(queue.front());
    queue.pop_front();
    if (!startExercise(std::move(first), choice().mode == CalcMode::Blind ? CalcMode::Lines : choice().mode))
        return false;
    run_->review = true;
    run_->queue  = std::move(queue);
    return true;
}

void CalculationPage::closeRun(bool to_training) {
    if (!run_) return;
    if (to_training) app_.stopReview();
    const auto taken = run_->taken;
    run_.reset();
    app_.giveBoardBack(taken, to_training);
}

void CalculationPage::dropRun() {
    if (!run_) return;
    const auto taken = run_->taken;
    run_.reset();
    app_.leaveBoard(taken);
}

// ---------------------------------------------------------------------------
// The steps

bool CalculationPage::addCandidate(chess::Move move) {
    app_.dropPick();
    app_.dropTypedMove();
    if (!run_ || run_->step != Step::Candidates || app_.liveGameOn()) return false;
    auto& r          = *run_;
    const auto board = r.exercise.board();
    if (moveOn(board, uciOf(move)) == chess::Move::NO_MOVE) return false;
    if (std::find(r.candidates.begin(), r.candidates.end(), move) != r.candidates.end()) {
        app_.toast(TR("Already among your candidates."));
        return false;
    }
    if (r.candidates.size() >= CALC_CANDIDATES) {
        app_.toast(TR("Five candidates at most."));
        return false;
    }
    r.candidates.push_back(move);
    r.lines.emplace_back();
    r.edited = app_.seconds();
    return true;
}

void CalculationPage::removeCandidate(std::size_t index) {
    if (!run_ || run_->step != Step::Candidates || index >= run_->candidates.size()) return;
    run_->candidates.erase(run_->candidates.begin() + static_cast<std::ptrdiff_t>(index));
    if (index < run_->lines.size()) run_->lines.erase(run_->lines.begin() + static_cast<std::ptrdiff_t>(index));
    run_->edited = app_.seconds();
}

bool CalculationPage::candidatesIn() {
    if (!run_ || run_->step != Step::Candidates || run_->candidates.empty()) return false;
    auto& r = *run_;
    if (r.mode == CalcMode::Candidates) {
        r.step = Step::Lines;  // check() goes from the step that holds the answer
        return check();
    }
    r.lines.resize(r.candidates.size());
    r.step        = Step::Lines;
    r.focus_asked = 0;
    return true;
}

void CalculationPage::readLine(std::size_t index) {
    auto& r = *run_;
    if (index >= r.lines.size()) return;
    auto& line       = r.lines[index];
    const auto start = r.exercise.board();
    const std::string text(line.text.data());
    if (r.mode == CalcMode::Blind) {
        line.read = readTypedLine(start, text, notationLanguage());
    } else if (index < r.candidates.size()) {
        auto after = start;
        after.makeMove<true>(r.candidates[index]);
        line.read = readTypedLine(after, text, notationLanguage(), &start, r.candidates[index]);
    }
    // A line typed to a mate ("Rxe1#") says its verdict, until one is chosen.
    auto end = start;
    if (r.mode != CalcMode::Blind && index < r.candidates.size()) end.makeMove<true>(r.candidates[index]);
    for (const auto& m : line.read.moves) end.makeMove<true>(m);
    std::string trimmed = text;
    while (!trimmed.empty() && std::isspace(static_cast<unsigned char>(trimmed.back()))) trimmed.pop_back();
    if (line.verdict == CalcVerdict::None && line.read.ok() && !trimmed.empty() && trimmed.back() == '#' &&
        end.isGameOver().first == chess::GameResultReason::CHECKMATE && end.sideToMove() != start.sideToMove())
        line.verdict = CalcVerdict::Mate;
}

void CalculationPage::setLine(std::size_t index, const std::string& text, std::optional<CalcVerdict> verdict) {
    if (!run_ || index >= run_->lines.size()) return;
    auto& line = run_->lines[index];
    std::snprintf(line.text.data(), line.text.size(), "%s", text.c_str());
    line.kept  = line.text.data();
    line.given = true;
    if (verdict) line.verdict = *verdict;
    readLine(index);
    run_->edited = app_.seconds();
}

CalcAnswer CalculationPage::answer() const {
    CalcAnswer a;
    if (!run_) return a;
    const auto& r = *run_;
    a.mode        = r.mode;
    a.candidates  = r.candidates;
    a.hints       = r.ladder.climbed;
    if (r.mode != CalcMode::Candidates) {
        for (std::size_t i = 0; i < r.lines.size(); ++i) {
            a.lines.push_back(r.lines[i].read.moves);
            a.verdicts.push_back(r.lines[i].verdict);
        }
        if (r.mode == CalcMode::Lines) {
            a.lines.resize(r.candidates.size());
            a.verdicts.resize(r.candidates.size(), CalcVerdict::None);
        }
    }
    return a;
}

bool CalculationPage::check() {
    if (!run_ || run_->step != Step::Lines) return false;
    auto& r = *run_;
    for (const auto& l : r.lines)
        if (!l.read.ok()) return false;  // said in its place: corrected first
    if (r.mode == CalcMode::Blind && (r.lines.empty() || r.lines.front().read.moves.empty())) return false;
    r.step    = Step::Checking;
    r.checked = Clock::now();
    r.shown.reset();
    r.shown_until = 0;
    showBoard();
    CalcJudge judge(r.exercise.board(), answer());
    for (const auto& [key, lines] : r.searches) judge.give(key, lines);
    r.to_check = judge.ahead().size();
    if (!r.engine.active() && r.error.empty())
        r.error = TR("No engine to check your lines: add one on the Engines page.");
    poll();
    return true;
}

void CalculationPage::backToLines() {
    if (!run_ || run_->step != Step::Checking) return;
    run_->step = run_->mode == CalcMode::Candidates ? Step::Candidates : Step::Lines;
}

void CalculationPage::makeLadder() {
    auto& r = *run_;
    if (r.ladder_made) return;
    const auto board = r.exercise.board();
    HintLadder ladder;
    if (r.exercise.source == CalcSource::Puzzles && !r.exercise.solution.empty()) {
        study::Puzzle p;
        p.fen   = r.exercise.fen;
        p.moves = {r.exercise.last};
        p.moves.insert(p.moves.end(), r.exercise.solution.begin(), r.exercise.solution.end());
        p.themes = r.exercise.themes;
        if (const auto play = puzzlePlay(p)) ladder = puzzleLadder(*play, 0, r.exercise.themes);
    } else if (r.exercise.source == CalcSource::Mistakes) {
        for (const auto* m : app_.mistakeExercises())
            if (m->key == r.exercise.mistake) ladder = mistakeLadder(*m);
    } else {
        // The engine's search of the position, once it is in: the moment from its best moves, the idea from the facts
        // of its line.
        const auto it = r.searches.find(board.hash());
        if (it == r.searches.end()) return;
        std::vector<AnalysisLine> lines;
        for (const auto& s : it->second) {
            AnalysisLine l;
            l.score = s.score;
            l.pv    = s.pv;
            lines.push_back(std::move(l));
        }
        const auto last = r.exercise.lastMove();
        bool took       = false;
        if (last) took = r.exercise.before().isCapture(*last);
        ladder = analysedLadder(board, last, took, lines, std::nullopt);
    }
    // The moment and the idea only: the piece and the move are what the exercise asks.
    ladder.piece.reset();
    ladder.piece_text.clear();
    ladder.move.reset();
    ladder.move_text.clear();
    r.ladder      = std::move(ladder);
    r.ladder_made = true;
}

bool CalculationPage::hintOffered() const {
    if (!run_ || app_.liveGameOn()) return false;
    const auto& r    = *run_;
    const bool asked = r.step == Step::Candidates || (r.step == Step::Lines && r.mode == CalcMode::Blind);
    return asked && r.ladder.next() != 0;
}

void CalculationPage::hint() {
    if (!hintOffered()) return;
    run_->ladder.climb();
}

bool CalculationPage::hidesAids() const { return run_ && run_->step != Step::Verdict && run_->step != Step::End; }

const char* CalculationPage::guideTopic() const { return guide::topics::Calculation; }

// ---------------------------------------------------------------------------
// The board

void CalculationPage::showBoard() {
    auto& r = *run_;
    ReplayGame game;
    game.start_fen = r.exercise.fen;
    auto board     = r.exercise.before();
    std::vector<chess::Move> moves;
    if (const auto last = r.exercise.lastMove()) moves.push_back(*last);
    if (r.shown) moves.insert(moves.end(), r.shown->begin(), r.shown->end());
    for (const auto m : moves) {
        ReplayMove rm;
        rm.move  = m;
        rm.san   = chess::uci::moveToSan(board, m);
        rm.mover = board.sideToMove();
        board.makeMove<true>(m);
        game.moves.push_back(std::move(rm));
    }
    const int ply = static_cast<int>(game.moves.size());
    app_.replaySessionGame(std::move(game), ply, false);
    app_.setFlip(r.exercise.side() == chess::Color::BLACK);
}

void CalculationPage::showLineEnd(std::size_t index) {
    if (!run_ || index >= run_->lines.size()) return;
    auto& r = *run_;
    std::vector<chess::Move> moves;
    if (r.mode != CalcMode::Blind && index < r.candidates.size()) moves.push_back(r.candidates[index]);
    const auto& read = r.lines[index].read.moves;
    moves.insert(moves.end(), read.begin(), read.end());
    r.shown = std::move(moves);
    showBoard();
}

void CalculationPage::showExercise() {
    if (!run_) return;
    run_->shown.reset();
    run_->shown_until     = 0;
    run_->shown_by_button = false;
    run_->verdict_line    = -1;
    showBoard();
}

// ---------------------------------------------------------------------------
// The engine

void CalculationPage::giveSearch(uint64_t key, std::vector<CalcSearch> lines) {
    if (!run_) return;
    if (lines.empty()) lines.push_back(CalcSearch{});
    run_->searches[key] = std::move(lines);
    if (!run_->ladder_made) makeLadder();
    if (run_->step == Step::Checking) {
        CalcJudge judge(run_->exercise.board(), answer());
        for (const auto& [k, l] : run_->searches) judge.give(k, l);
        if (judge.done()) finishVerdict();
    }
}

void CalculationPage::poll() {
    if (!run_) return;
    auto& r = *run_;
    r.engine.poll();
    if (r.engine.state() == Analyser::State::Failed) {
        if (r.error.empty()) r.error = trf("{} stopped: {}", r.engine_name, r.engine.error());
        r.asked.reset();
        return;
    }
    if (r.asked && r.engine.finished() && r.engine.position() == r.asked_position) {
        std::vector<CalcSearch> lines;
        for (const auto& l : r.engine.lines())
            if (l.score && !l.pv.empty()) lines.push_back(CalcSearch{*l.score, l.pv});
        if (lines.empty() && !r.engine.bestmove().empty() && r.engine.bestmove() != "(none)")
            lines.push_back(CalcSearch{fastchess::Score{fastchess::ScoreType::CP, 0}, {r.engine.bestmove()}});
        const auto key = r.asked->key;
        r.asked.reset();
        giveSearch(key, std::move(lines));
        if (!run_) return;
    }
    if (r.asked || !r.engine.active() || app_.liveGameOn()) return;  // fair play (#48): no search during a live game
    searchNext();
}

void CalculationPage::searchNext() {
    auto& r = *run_;
    if (r.step == Step::Verdict || r.step == Step::End) return;
    CalcJudge judge(r.exercise.board(), answer());
    for (const auto& [key, lines] : r.searches) judge.give(key, lines);
    std::optional<CalcJudge::Query> q;
    if (r.step == Step::Checking) {
        q          = judge.next();
        r.to_check = judge.ahead().size();
        if (!q) {
            finishVerdict();
            return;
        }
    } else if (!judge.has(r.exercise.board().hash())) {
        q = CalcJudge::Query{{}, CALC_ROOT_LINES, r.exercise.board().hash()};  // the position first, meanwhile
    } else if (app_.seconds() - r.edited >= QUIET_S) {
        // What the answer typed so far will need, searched while the user thinks: the engine says nothing until the
        // check, which then waits less.
        if (const auto ahead = judge.ahead(); !ahead.empty()) q = ahead.front();
    }
    if (!q) return;
    AnalysisPosition position;
    position.fen = r.exercise.board().getFen();
    for (const auto m : q->path) position.moves.push_back(uciOf(m));
    if (r.engine.settings().multipv != q->lines) {
        auto settings    = r.engine.settings();
        settings.multipv = q->lines;
        r.engine.update(settings);
    }
    SearchLimit limit;
    limit.movetime_ms = q->lines > 1 ? CALC_ROOT_MS : CALC_SEARCH_MS;
    r.engine.analyse(position, limit, r.searches.empty());
    r.asked          = q;
    r.asked_position = std::move(position);
}

void CalculationPage::finishVerdict() {
    auto& r = *run_;
    CalcJudge judge(r.exercise.board(), answer());
    for (const auto& [key, lines] : r.searches) judge.give(key, lines);
    if (!judge.done()) return;
    r.report        = judge.report();
    r.check_seconds = std::chrono::duration<double>(Clock::now() - r.checked).count();
    r.step          = Step::Verdict;
    r.verdict_line  = -1;
    r.shown.reset();
    showBoard();
    // Kept: a line of the results, the card of a missed exercise, a reviewed card graded.
    const auto now    = app_.now();
    const auto ms     = static_cast<int64_t>(std::chrono::duration<double>(Clock::now() - r.started).count() * 1000);
    const auto result = calcResultOf(r.exercise, r.report, now, ms, r.review);
    (void)results();
    results_->push_back(result);
    if (!app_.scripted()) appendCalcResult(folder(), result);
    auto& all    = cards();
    bool changed = false;
    if (const auto it = all.find(r.exercise.id); it != all.end() && r.review) {
        it->second.card = trainingScheduler().review(it->second.card, calcRating(r.report), now,
                                                     std::hash<std::string>{}(r.exercise.id));
        changed         = true;
    } else if (r.report.missed() && it == all.end()) {
        all[r.exercise.id] = missedCalcCard(r.exercise, now, trainingDay(now).end, trainingScheduler());
        changed            = true;
    }
    if (changed && !app_.scripted()) (void)writeCalcCards(folder(), all);
    if (r.review) {
        ++r.reviewed;
        if (!r.report.missed()) ++r.reviewed_solved;
    }
}

// ---------------------------------------------------------------------------
// The day's review

ReviewCount CalculationPage::reviewCount() {
    ReviewCount out;
    out.kind       = ReviewKind::Calculation;
    const auto day = trainingDay(app_.now());
    const auto& c  = cards();
    out.due        = calcCardsDue(c, day.end).size();
    out.tomorrow   = calcCardsDue(c, day.end + study::fsrs::DAY).size() - out.due;
    out.three_days = calcCardsDue(c, day.end + 3 * study::fsrs::DAY).size() - out.due;
    out.answer_ms  = CALC_ANSWER_MS;
    return out;
}

std::string CalculationPage::reviewNextLabel(std::size_t) {
    const auto n = std::max<std::size_t>(reviewCount().due, 1);
    return trn("Next: {} missed calculation exercise", "Next: {} missed calculation exercises", n, ui::exactCount(n));
}

std::string CalculationPage::dueWords(std::size_t n) const {
    return trn("missed calculation exercise", "missed calculation exercises", n);
}

const char* CalculationPage::reviewOnlyLabel() const { return TR("Only the calculation exercises"); }

// ---------------------------------------------------------------------------
// The Board page during an exercise

void CalculationPage::shiftPreview() {
    auto& r = *run_;
    if (r.step != Step::Lines || r.lines.empty()) return;
    const double now = app_.seconds();
    const bool shift = ImGui::IsKeyDown(ImGuiMod_Shift);
    const auto index = static_cast<std::size_t>(std::clamp(r.focused, 0, static_cast<int>(r.lines.size()) - 1));
    if (shift) {
        if (r.shift_at < 0) {
            r.shift_at      = now;
            r.shift_spoiled = false;
        }
        if (otherKeyPressed()) r.shift_spoiled = true;  // a capital, a chord: not a look at the board
        if (!r.shift_spoiled && now - r.shift_at >= SHIFT_HOLD_S && !r.shown) {
            showLineEnd(index);
            r.shown_until = 0;
        }
    } else if (r.shift_at >= 0) {
        const bool tap = !r.shift_spoiled && now - r.shift_at < SHIFT_HOLD_S;
        r.shift_at     = -1;
        if (tap) {
            showLineEnd(index);
            r.shown_until = now + SHIFT_TAP_S;
        } else if (r.shown && !r.shown_by_button && r.shown_until == 0) {
            showExercise();
        }
    }
    if (r.shown && r.shown_until > 0 && now >= r.shown_until && !shift) showExercise();
}

void CalculationPage::calcKeys() {
    auto& r         = *run_;
    const auto& io  = ImGui::GetIO();
    const bool free = keyboard::available();
    if (free) {
        const auto owner = ImGui::GetID("##calc_keys");
        for (const auto key : {ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Escape, ImGuiKey_LeftArrow,
                               ImGuiKey_RightArrow, ImGuiKey_Home, ImGuiKey_End, ImGuiKey_Backspace})
            ImGui::SetKeyOwner(key, owner);
    }
    const bool plain  = !io.KeyCtrl && !io.KeyAlt && !io.KeySuper;
    const bool escape = free && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_H) && (free || r.typing)) {
        hint();
        return;
    }
    shiftPreview();
    switch (r.step) {
        case Step::Candidates:
            if (escape) {
                closeRun(true);
                return;
            }
            if (free && plain && ImGui::IsKeyPressed(ImGuiKey_Backspace, false) && !r.candidates.empty()) {
                removeCandidate(r.candidates.size() - 1);
                return;
            }
            if (r.candidates.size() < CALC_CANDIDATES && !app_.liveGameOn()) app_.moveKeys();
            break;
        case Step::Lines:
            if (escape) {
                closeRun(true);
                return;
            }
            if (free && plain && (keyboard::enterPressed() || ImGui::IsKeyPressed(ImGuiKey_Tab, false)))
                r.focus_asked = r.focused;
            break;
        case Step::Checking:
            if (escape) backToLines();
            break;
        case Step::Verdict: {
            if (escape) {
                closeRun(true);
                return;
            }
            if (!free || !plain) break;
            if (keyboard::enterPressed()) {
                if (!r.review || !r.queue.empty()) nextExercise();
                // The day's review's last card: its "Next" (drawReviewNext) has Enter.
                return;
            }
            const int ply   = app_.sessionPly();
            const int n     = static_cast<int>(app_.sessionGame().moves.size());
            const int least = r.exercise.lastMove() ? 1 : 0;
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) app_.showSessionPly(std::max(least, ply - 1));
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) app_.showSessionPly(std::min(n, ply + 1));
            if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) showExercise();
            if (ImGui::IsKeyPressed(ImGuiKey_End, false)) app_.showSessionPly(n);
            break;
        }
        case Step::End:
            if (escape) closeRun(true);
            break;
    }
}

void CalculationPage::drawCalcPage() {
    app_.beginSessionPage();
    if (!run_) return;
    calcKeys();
    if (!run_) return;
    auto& r            = *run_;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float side   = std::clamp(avail.x * 0.46f, px(380), px(700));
    const float under  = ImGui::GetTextLineHeightWithSpacing() * 4.5f;
    const float size   = std::floor(
        std::max(px(200), std::min(avail.x - side - ImGui::GetStyle().ItemSpacing.x - px(20), avail.y - under)));
    ImGui::BeginGroup();
    {
        const auto before = r.exercise.before();
        const auto last   = r.exercise.lastMove();
        const auto said =
            last ? trf("{} just played {}.", before.sideToMove() == chess::Color::WHITE ? TR("White") : TR("Black"),
                       ui::numbered(before, *last))
                 : sideToPlay(r.exercise.side());
        ImGui::TextDisabled("%s", said.c_str());
    }
    drawCalcBoard(size);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
    if (r.step == Step::Candidates || r.step == Step::Lines || r.step == Step::Checking) {
        if (r.shown && !r.shown.value().empty()) {
            const auto end = calcLineText(r.exercise.board(), *r.shown);
            ImGui::TextDisabled("%s",
                                trf("The end of your line: {}. (Shift released, the board comes back.)", end).c_str());
        } else {
            ImGui::TextDisabled("%s", TR("The board stays on the exercise's position."));
        }
        if (r.step == Step::Lines) {
            const bool on = r.shown.has_value();
            const auto text =
                on ? std::string(TR("Back to the exercise")) : std::string(TR("Show the end of the line · Shift"));
            ImGui::PushStyleColor(ImGuiCol_Border, ui::ACCENT);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
            if (ImGui::Button(fmt::format("{}###calc_show", text).c_str())) {
                if (on) {
                    showExercise();
                } else {
                    showLineEnd(static_cast<std::size_t>(std::max(0, r.focused)));
                    r.shown_by_button = true;
                }
            }
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
            tip(
                TR("Shift held alone shows the position at the end of the line in focus while it is held; a tap shows "
                   "it two seconds. The board never moves otherwise."));
        }
    } else if (r.step == Step::Verdict) {
        ImGui::TextDisabled("%s", r.verdict_line >= 0
                                      ? TR("A line on the board: ← → through it, Home back to the exercise.")
                                      : TR("The exercise's position: a line's “On the board” shows it here."));
    }
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
    ImGui::SameLine(0, px(18));
    ImGui::BeginChild("##calc_side", ImVec2(0, 0));
    drawColumn();
    ImGui::EndChild();
    // Ctrl+Enter once the column drew: a candidate typed in the move field is in first.
    if (run_ && (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Enter) ||
                 ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_KeypadEnter))) {
        if (run_->step == Step::Candidates)
            (void)candidatesIn();
        else if (run_->step == Step::Lines)
            (void)check();
    }
}

void CalculationPage::drawCalcBoard(float size) {
    auto& r = *run_;
    BoardDecor marks;
    // A line shown rather than the exercise: framed, as the Board frames a line that is not the game.
    if (r.shown || r.verdict_line >= 0) marks.frame = ui::ACCENT;
    app_.drawSessionBoard(size, marks, false);  // the pieces never move: the moves are typed
}

void CalculationPage::drawSteps() {
    auto& r = *run_;
    // The steps of the mode chosen: the candidates, the lines, the verdict (the candidates only and a blind line have
    // two).
    std::vector<std::string> names;
    if (r.mode != CalcMode::Blind) names.emplace_back(TR("1 · The candidates"));
    if (r.mode == CalcMode::Lines) names.emplace_back(TR("2 · Your lines"));
    if (r.mode == CalcMode::Blind) names.emplace_back(TR("1 · Your line"));
    names.emplace_back(r.mode == CalcMode::Lines ? TR("3 · The verdict") : TR("2 · The verdict"));
    std::size_t at = names.size() - 1;
    if (r.step == Step::Candidates) at = 0;
    if (r.step == Step::Lines) at = r.mode == CalcMode::Lines ? 1 : 0;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i > 0) ImGui::SameLine(0, px(6));
        // Back to the candidates from the lines, what is typed kept.
        if (ui::chip(names[i].c_str(), i == at, fmt::format("##calc_step{}", i).c_str()) && i == 0 &&
            r.mode == CalcMode::Lines && r.step == Step::Lines) {
            r.step = Step::Candidates;
            showExercise();
        }
    }
    const auto where = fmt::format("{} · {}", r.exercise.title, sideToPlay(r.exercise.side()));
    const float w    = ImGui::CalcTextSize(where.c_str()).x;
    if (ImGui::GetContentRegionAvail().x > w + px(40)) {
        ImGui::SameLine(ImGui::GetContentRegionMax().x - w);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", where.c_str());
    } else {
        ImGui::TextDisabled("%s", where.c_str());
    }
}

void CalculationPage::drawColumn() {
    auto& r = *run_;
    const ui::TopicRegion topic(guide::topics::Calculation);
    if (app_.liveGameOn()) {  // fair play (#48): an exercise waits during a live game
        app_.drawFairPlayBanner();
        if (ImGui::Button(TR("Stop · Esc"))) closeRun(true);
        return;
    }
    if (r.step == Step::End) return drawReviewEnd();
    drawSteps();
    ImGui::Dummy(ImVec2(0, px(2)));
    app_.drawBoardMessage();
    switch (r.step) {
        case Step::Candidates:
            drawCandidates();
            break;
        case Step::Lines:
            drawLines();
            break;
        case Step::Checking:
            drawChecking();
            break;
        case Step::Verdict:
            drawVerdict();
            break;
        default:
            break;
    }
}

void CalculationPage::drawHint() {
    auto& r = *run_;
    const ui::TopicRegion hints(guide::topics::Hints);
    const bool can = hintOffered();
    std::string why;
    if (!can && !r.ladder_made) why = TR("The hint comes with the engine's first search of the position.");
    if (ui::hintButton(r.ladder, can, why, "##calc_hint")) hint();
    tip(
        TR("The moment and the idea, never the piece nor the move: finding them is the exercise. Each step takes a "
           "point off the total."));
    if (r.ladder.open())
        ui::hintSteps(r.ladder, trn("A point off the total: {} so far.", "A point a step off the total: {} so far.",
                                    static_cast<uint64_t>(r.ladder.climbed), r.ladder.climbed));
}

void CalculationPage::drawCandidates() {
    auto& r          = *run_;
    const auto board = r.exercise.board();
    r.typing         = false;  // the lines' fields are not drawn
    beginTinted("##calc_candidates", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.15f);
    ImGui::TextUnformatted(TR("Which moves would you consider?"));
    ImGui::PopFont();
    wrapped(TR("Type them, Enter after each (five at most), without moving the pieces. The engine says nothing "
               "before the end."),
            true);
    // The candidates, a click takes one away.
    for (std::size_t i = 0; i < r.candidates.size(); ++i) {
        const auto label = ui::numbered(board, r.candidates[i]) + "  ×";
        if (i > 0) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(8));
        if (ui::chip(label.c_str(), false, fmt::format("##calc_cand{}", i).c_str())) {
            removeCandidate(i);
            break;
        }
        tip(TR("A click takes it away; Backspace takes the last one."));
    }
    if (r.candidates.size() < CALC_CANDIDATES) {
        if (!r.candidates.empty()) ui::sameLineOrWrap(px(170), px(8));
        if (app_.moveFieldOpen()) {
            app_.drawMoveField();
        } else {
            // The move field's place: its first letter typed opens it, as a click here does.
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::PushStyleColor(ImGuiCol_Border, ui::ACCENT);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.0f, 0.5f));
            if (ImGui::Button(fmt::format("{}###calc_field", TR("another move…")).c_str(), ImVec2(px(160), 0)))
                app_.openMoveField();
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(4);
            tip(TR("Type a move: its first letter opens the field, in your notation's letters or in English ones."));
        }
    } else {
        ImGui::TextDisabled("%s", TR("Five candidates: the most."));
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    const auto label = r.mode == CalcMode::Candidates ? std::string(TR("My candidates are in: check · Ctrl+Enter"))
                                                      : std::string(TR("My candidates are in · Ctrl+Enter"));
    if (primaryButton(label.c_str(), !r.candidates.empty())) (void)candidatesIn();
    tip(r.candidates.empty() ? std::string(TR("One candidate at least."))
        : r.mode == CalcMode::Candidates
            ? std::string(TR("The engine weighs them: how many of the good moves you found, and whether the best is "
                             "one of them."))
            : std::string(TR("Then each candidate's whole line, typed.")));
    ImGui::SameLine(0, px(10));
    if (ImGui::Button(TR("Stop · Esc"))) {
        ImGui::PopTextWrapPos();
        endTinted();
        closeRun(true);
        return;
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    drawHint();
    ImGui::PopTextWrapPos();
    endTinted();
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::beginCard("##calc_about");
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(TR("The Calculation part"));
    wrapped(trf("How: {}, chosen at the start; the others are {}.", calcModeName(r.mode),
                r.mode == CalcMode::Lines        ? TR("the candidates only, a blind line")
                : r.mode == CalcMode::Candidates ? TR("the candidates then the lines, a blind line")
                                                 : TR("the candidates only, the candidates then the lines")),
            true);
    wrapped(TR("A good move: within 0.3 pawn of the best, for the analysis engine (a second a position on one "
               "thread). An opponent's reply is weighed against the best defence."),
            true);
    ImGui::PopTextWrapPos();
    ui::endCard();
}

void CalculationPage::drawLines() {
    auto& r          = *run_;
    const auto start = r.exercise.board();
    beginTinted("##calc_lines_card", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.15f);
    ImGui::TextUnformatted(r.mode == CalcMode::Blind ? TR("Your line, from the start")
                                                     : TR("Calculate each candidate to its end"));
    ImGui::PopFont();
    wrapped(r.mode == CalcMode::Blind
                ? TR("Your move and what follows, both sides' moves typed one after the other, without the board "
                     "moving; then what you make of it (↑ ↓). Shift held shows the position at the end of the line.")
                : TR("The whole line, both sides' moves, one after the other (Tab goes to the next candidate); then "
                     "what you make of it (↑ ↓). The board does not move; Shift held shows the position at the end of "
                     "the line."),
            true);
    ImGui::PopTextWrapPos();
    bool typing = false;
    if (ImGui::BeginTable("##calc_lines", 3, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("candidate", ImGuiTableColumnFlags_WidthFixed, px(r.mode == CalcMode::Blind ? 60 : 96));
        ImGui::TableSetupColumn("line", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("verdict", ImGuiTableColumnFlags_WidthFixed, px(150));
        for (std::size_t i = 0; i < r.lines.size(); ++i) {
            auto& line = r.lines[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            if (r.mode == CalcMode::Blind) {
                ImGui::TextDisabled("%s", TR("Line"));
            } else if (i < r.candidates.size()) {
                ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
                ImGui::TextUnformatted(ui::numbered(start, r.candidates[i]).c_str());
                ImGui::PopFont();
            }
            ImGui::TableNextColumn();
            FieldKeys keys;
            if (r.focus_asked == static_cast<int>(i)) {
                ImGui::SetKeyboardFocusHere();
                r.focus_asked = -1;
                r.to_end      = static_cast<int>(i);
            }
            keys.at_end   = r.to_end == static_cast<int>(i);
            const auto id = ImGui::GetID("##line");
            // A text given from outside while the field has the keys: ImGui would keep its own copy.
            if (line.given) {
                if (ImGui::GetActiveID() == id) ImGui::ClearActiveID();
                line.given = false;
            }
            const bool escaped = ImGui::GetActiveID() == id && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            ImGui::SetNextItemWidth(-FLT_MIN);
            std::string hint_text;
            if (r.mode == CalcMode::Blind)
                hint_text = trf("{} …", ui::numbered(start, std::string_view("?")));
            else if (i < r.candidates.size()) {
                auto after = start;
                after.makeMove<true>(r.candidates[i]);
                hint_text = trf("{} …", ui::numbered(after, std::string_view("?")));
            }
            const bool edited = ImGui::InputTextWithHint(
                "##line", hint_text.c_str(), line.text.data(), line.text.size(),
                ImGuiInputTextFlags_CallbackCompletion | ImGuiInputTextFlags_CallbackHistory |
                    ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_CallbackAlways,
                fieldCallback, &keys);
            const bool active = ImGui::IsItemActive();
            if (r.to_end == static_cast<int>(i) && !keys.at_end) r.to_end = -1;  // the cursor put at the end
            if (active) {
                r.focused = static_cast<int>(i);
                typing    = true;
            }
            if (escaped && line.kept != line.text.data()) {
                // Escape leaves the field, the line kept (ImGui would put back the text it had when it began).
                std::snprintf(line.text.data(), line.text.size(), "%s", line.kept.c_str());
            } else if (edited) {
                line.kept = line.text.data();
                readLine(i);
                r.edited = app_.seconds();
            }
            if (keys.tab != 0 || (active && ImGui::IsKeyChordPressed(ImGuiMod_Shift | ImGuiKey_Tab))) {
                const int n   = static_cast<int>(r.lines.size());
                const int by  = keys.tab != 0 ? 1 : -1;
                r.focus_asked = (static_cast<int>(i) + by + n) % n;
            }
            if (keys.history != 0) line.verdict = stepVerdict(line.verdict, keys.history);
            // Enter in a line: the next one (Ctrl+Enter checks).
            if (ImGui::IsItemDeactivated() && keyboard::enterPressed() && !ImGui::GetIO().KeyCtrl &&
                i + 1 < r.lines.size())
                r.focus_asked = static_cast<int>(i) + 1;
            if (!line.read.ok()) {
                ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
                ImGui::TextWrapped("%s", line.read.error.c_str());
                ImGui::PopStyleColor();
            }
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-FLT_MIN);
            const auto side = start.sideToMove();
            if (ImGui::BeginCombo("##verdict", calcVerdictName(line.verdict, side).c_str())) {
                for (const auto v : VERDICTS)
                    if (ImGui::Selectable(calcVerdictName(v, side).c_str(), v == line.verdict)) line.verdict = v;
                ImGui::EndCombo();
            }
            tip(
                trf("At the end of the line, for {}: mate, wins, equal, loses (↑ ↓ in the line's field). The line's "
                    "points count only when its verdict is right.",
                    side == chess::Color::WHITE ? TR("White") : TR("Black")));
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    r.typing = typing;
    ImGui::PushTextWrapPos();
    wrapped(TR("A move that cannot be played is said in its place (“34.Ne2 cannot be played here”), nothing else."),
            true);
    ImGui::PopTextWrapPos();
    std::string blocked;
    for (const auto& l : r.lines)
        if (!l.read.ok() && blocked.empty()) blocked = l.read.error;
    if (r.mode == CalcMode::Blind && !r.lines.empty() && r.lines.front().read.moves.empty() && blocked.empty())
        blocked = TR("Your line's first move first.");
    if (primaryButton(TR("Check · Ctrl+Enter"), blocked.empty())) (void)check();
    tip(blocked.empty() ? std::string(TR("The engine follows each line move by move: about a second a position."))
                        : blocked);
    ImGui::SameLine(0, px(10));
    if (r.mode == CalcMode::Lines && ImGui::Button(TR("Back to the candidates"))) {
        r.step = Step::Candidates;
        showExercise();
    }
    if (r.mode == CalcMode::Blind) {
        if (ImGui::Button(TR("Stop · Esc"))) {
            endTinted();
            closeRun(true);
            return;
        }
        ImGui::Dummy(ImVec2(0, px(2)));
        drawHint();
    }
    endTinted();
}

void CalculationPage::drawChecking() {
    auto& r = *run_;
    beginTinted("##calc_checking", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.15f);
    ImGui::TextUnformatted(r.mode == CalcMode::Candidates ? TR("The engine weighs your candidates")
                                                          : TR("The engine checks your lines"));
    ImGui::PopFont();
    if (!r.error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
        ImGui::TextWrapped("%s", r.error.c_str());
        ImGui::PopStyleColor();
        if (ImGui::Button(TR("Back to the lines · Esc"))) backToLines();
        ImGui::PopTextWrapPos();
        endTinted();
        return;
    }
    const std::size_t done  = r.searches.size();
    const std::size_t total = done + r.to_check;
    const float frac        = total > 0 ? static_cast<float>(done) / static_cast<float>(total) : 0.0f;
    ImGui::ProgressBar(frac, ImVec2(-FLT_MIN, 0),
                       trf("{} positions of {} · about {} s left", done, total, r.to_check).c_str());
    wrapped(trf("{}, one thread, about a second a position; a line stops at its first move that is not right, the "
                "positions after it left out.",
                r.engine_name),
            true);
    if (ImGui::Button(TR("Back to the lines · Esc"))) backToLines();
    ImGui::PopTextWrapPos();
    endTinted();
}

void CalculationPage::drawVerdict() {
    auto& r          = *run_;
    const auto start = r.exercise.board();
    const auto& rep  = r.report;
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.3f);
    ImGui::TextUnformatted(calcPointsText(rep.points, rep.max).c_str());
    ImGui::PopFont();
    ImGui::SameLine(0, px(12));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", calcPartsText(rep).c_str());
    if (rep.missed()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", TR("Less than half the points: this exercise comes back in the day's review."));
        ImGui::PopStyleColor();
    }
    ui::beginCard("##calc_verdict_candidates");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("The candidates:"));
    ImGui::PopFont();
    wrapped(calcCandidatesText(start, rep));
    ui::endCard();
    const auto shownLine = [&](std::size_t i, bool engine) {
        const auto& line = rep.lines[i];
        auto moves       = calcLineEnd(line, rep.mode);
        if (engine) {
            auto board = start;
            for (const auto m : moves) board.makeMove<true>(m);
            const auto more = movesOf(board, line.engine_line);
            moves.insert(moves.end(), more.begin(), more.end());
        }
        r.shown          = std::move(moves);
        r.verdict_line   = static_cast<int>(i);
        r.verdict_engine = engine;
        showBoard();
    };
    for (std::size_t i = 0; i < rep.lines.size(); ++i) {
        const auto& line = rep.lines[i];
        ImGui::PushID(static_cast<int>(i));
        const bool right = line.verdict_right && line.complete;
        ui::beginCard("##calc_verdict_line");
        ImGui::PushStyleColor(ImGuiCol_Text, right ? ui::GOOD : line.no_line ? ui::MUTED : ui::WARN);
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextWrapped("%s", calcLineTitle(start, line, rep.mode).c_str());
        ImGui::PopFont();
        ImGui::PopStyleColor();
        if (const auto text = calcLineExplanation(start, line, rep.mode); !text.empty()) wrapped(text, true);
        if (!line.no_line) {
            if (ImGui::SmallButton(TR("On the board"))) shownLine(i, false);
            tip(TR("The position where the line was weighed: its end, or where it stopped."));
            if (!line.engine_line.empty()) {
                ImGui::SameLine();
                if (ImGui::SmallButton(TR("The engine's line"))) shownLine(i, true);
            }
        }
        ui::endCard();
        ImGui::PopID();
    }
    wrapped(TR("The scale: 1 point a good move found, 1 more for the best; for each line, 1 point a right move (3 at "
               "most), when your verdict is right; a hint takes one off. A missed exercise comes back in the day's "
               "review."),
            true);
    const char* side = start.sideToMove() == chess::Color::WHITE ? TR("White") : TR("Black");
    if (r.check_seconds < 1.0)
        wrapped(trf("Evaluations for {}, the side you play · checked in under a second by {}.", side, r.engine_name),
                true);
    else
        wrapped(trf("Evaluations for {}, the side you play · checked in {:.0f} s by {}.", side, r.check_seconds,
                    r.engine_name),
                true);
    ImGui::PopTextWrapPos();
    ImGui::Dummy(ImVec2(0, px(4)));
    const bool enter = keyboard::plain() && keyboard::enterPressed();
    if (r.review && r.queue.empty()) {
        wrapped(trf("The calculation exercises to review: {} solved of {}.", r.reviewed_solved, r.reviewed), true);
        app_.drawReviewNext(enter);
    } else {
        const auto label =
            (r.review ? std::string(TR("Next exercise")) : std::string(TR("Another exercise"))) + " · " + TR("Enter");
        if (primaryButton(label.c_str())) nextExercise();
        if (!run_) return;
        ImGui::SameLine();
        if (ImGui::Button(TR("Back to the Training page · Esc"))) {
            closeRun(true);
            return;
        }
    }
    if (!run_) return;
    ImGui::Dummy(ImVec2(0, px(6)));
    app_.drawBoardTabs();  // the engine, the tree and the notes, now that the verdict is given
}

void CalculationPage::drawReviewEnd() {
    auto& r = *run_;
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
    ImGui::TextUnformatted(TR("The calculation exercises to review are done"));
    ImGui::PopFont();
    wrapped(trf("{} solved of {}.", r.reviewed_solved, r.reviewed), true);
    app_.drawReviewNext(keyboard::plain() && keyboard::enterPressed());
}

void CalculationPage::drawHomeLine() {
    if (!run_) return;
    const auto& r    = *run_;
    const char* step = r.step == Step::Candidates ? TR("the candidates")
                       : r.step == Step::Lines    ? TR("the lines")
                                                  : TR("the verdict");
    ImGui::TextUnformatted(trf("Calculation: {}", step).c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Back to the exercise"))) app_.showSession();
}

// ---------------------------------------------------------------------------
// The Training page's part

TrainingKind::Part CalculationPage::part() const {
    return {TrainingPart::Calculation, TR("Calculation"), "calculation", guide::topics::Calculation};
}

void CalculationPage::drawTodayCards(TodayCards& cards) {
    const auto& all = results();
    const auto stat = all.empty() ? std::string(TR("not tried yet")) + " · " + sourcesText()
                                  : trf("the last: {}", calcPointsText(all.back().points, all.back().max)) + " · " +
                                        trn("{} tried", "{} tried", all.size(), all.size());
    cards.card("##training_kind_calculation", ui::Icon::Tree, TR("Calculation"),
               TR("Your candidate moves, then your whole lines, typed without moving the pieces; the engine checks "
                  "them."),
               stat);
}

void CalculationPage::drawChoice(bool& enter) {
    auto c    = choice();
    bool kept = false;
    ui::beginCard("##calc_choice");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Calculation"));
    ImGui::PopFont();
    if (const auto& all = results(); !all.empty()) {
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", trf("· the last: {}", calcPointsText(all.back().points, all.back().max)).c_str());
    }
    // Where from, how, on one line.
    const auto from_name = [](CalcSource s) {
        switch (s) {
            case CalcSource::Collection:
                return std::string(TR("a collection"));
            case CalcSource::Mistakes:
                return std::string(TR("your mistakes"));
            default:
                return std::string(TR("Lichess puzzles of 3 moves or more"));
        }
    };
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("From:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(270));
    if (ImGui::BeginCombo("##calc_from", from_name(c.from).c_str())) {
        for (const auto s : {CalcSource::Puzzles, CalcSource::Collection, CalcSource::Mistakes}) {
            const auto problem = sourceProblem(s);
            if (ImGui::Selectable(from_name(s).c_str(), s == c.from)) {
                c.from = s;
                kept   = true;
            }
            if (!problem.empty()) tip(problem);
        }
        ImGui::EndCombo();
    }
    tip(
        TR("The puzzles of Lichess's database on your disk whose solution has 3 moves or more, near your puzzle "
           "rating, their themes kept; your collections' exercises; your mistakes."));
    if (c.from == CalcSource::Collection && !app_.exerciseCollections().empty()) {
        const auto& all          = app_.exerciseCollections();
        const Collection* chosen = nullptr;
        for (const auto& one : all)
            if (one.id == c.collection) chosen = &one;
        if (!chosen) chosen = &all.front();
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(200));
        if (ImGui::BeginCombo("##calc_collection", chosen->name.c_str())) {
            for (const auto& one : all)
                if (ImGui::Selectable(one.name.c_str(), &one == chosen)) {
                    c.collection = one.id;
                    kept         = true;
                }
            ImGui::EndCombo();
        }
    }
    ui::sameLineOrWrap(px(330));
    ImGui::TextDisabled("%s", TR("How:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(250));
    if (ImGui::BeginCombo("##calc_how", calcModeName(c.mode).c_str())) {
        for (const auto m : {CalcMode::Candidates, CalcMode::Lines, CalcMode::Blind}) {
            const auto name = m == CalcMode::Lines ? trf("{} (proposed)", calcModeName(m)) : calcModeName(m);
            if (ImGui::Selectable(name.c_str(), m == c.mode)) {
                c.mode = m;
                kept   = true;
            }
        }
        ImGui::EndCombo();
    }
    tip(
        TR("The candidates only: the moves you would consider, weighed by the engine. Then the lines: each one "
           "calculated to its end, typed without moving the pieces. A blind line: one line from the start, without "
           "the candidates. Other programs call these candidate moves and blindfold lines."));
    if (kept) setChoice(c);
    // What the source gives, or why it gives nothing and where that is mended.
    const auto problem = sourceProblem(c.from);
    if (!problem.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", problem.c_str());
        ImGui::PopStyleColor();
        const auto link = c.from == CalcSource::Puzzles      ? std::string(TR("Its download is in the Puzzles part"))
                          : c.from == CalcSource::Collection ? std::string(TR("Import one in the Collections part"))
                                                             : std::string(TR("They come from your games' reviews: "
                                                                              "My mistakes"));
        if (ImGui::SmallButton(fmt::format("{}###calc_mend", link).c_str()))
            app_.showTrainingPage(c.from == CalcSource::Puzzles      ? TrainingPart::Puzzles
                                  : c.from == CalcSource::Collection ? TrainingPart::Collections
                                                                     : TrainingPart::Mistakes);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("· or another source above"));
    } else if (c.from == CalcSource::Puzzles) {
        ImGui::TextDisabled("%s", trf("Lichess's database on your disk, near your puzzle rating ({}), their themes "
                                      "kept.",
                                      app_.puzzleLevel())
                                      .c_str());
    } else if (c.from == CalcSource::Mistakes) {
        const auto n = app_.mistakeExercises().size();
        ImGui::TextDisabled("%s", trn("{} exercise of your games", "{} exercises of your games", n, n).c_str());
    }
    const auto lock   = app_.sessionLock();
    const bool engine = app_.analysisEngine() != nullptr;
    const bool can    = problem.empty() && lock.empty() && engine;
    if (primaryButton(fmt::format("{} · {}", TR("Start"), TR("Enter")).c_str(), can) || (enter && can)) {
        enter = false;
        (void)start();
    }
    tip(!lock.empty() ? lock
        : !engine     ? std::string(TR("No engine to check your lines: add one on the Engines page."))
                      : std::string(TR("An exercise on the Board page: Escape stops it.")));
    if (!start_error_.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", start_error_.c_str());
        ImGui::PopStyleColor();
    }
    if (!engine) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", TR("No engine to check your lines: add one on the Engines page."));
        ImGui::PopStyleColor();
    }
    ImGui::PushTextWrapPos();
    wrapped(TR("A good move: within 0.3 pawn of the best, for the analysis engine (a second a position on one "
               "thread, as guessing the moves). An opponent's reply is weighed against the best defence. What leaves "
               "the machine: nothing."),
            true);
    ImGui::PopTextWrapPos();
    ui::endCard();
}

void CalculationPage::drawResults() {
    const auto& all = results();
    ui::beginCard("##calc_results");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Your exercises"));
    ImGui::PopFont();
    if (all.empty()) {
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", TR("none yet: the first one fills this card."));
        ui::endCard();
        return;
    }
    const auto t = calcTotals(all);
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", trf("{} tried · {} solved · {} points", t.tried, t.solved, t.points).c_str());
    if (ImGui::BeginTable("##calc_results_table", 4, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthStretch, 0.9f);
        ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableSetupColumn("how", ImGuiTableColumnFlags_WidthStretch, 1.3f);
        ImGui::TableSetupColumn("points", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        std::size_t shown = 0;
        for (auto it = all.rbegin(); it != all.rend() && shown < 6; ++it, ++shown) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", ui::dayText(static_cast<std::time_t>(it->at)).c_str());
            ImGui::TableNextColumn();
            const auto what = it->source == CalcSource::Puzzles      ? trf("Lichess {}", it->id.substr(8))
                              : it->source == CalcSource::Mistakes   ? std::string(TR("one of your mistakes"))
                              : it->source == CalcSource::Collection ? std::string(TR("a collection's exercise"))
                                                                     : std::string(TR("a position"));
            ImGui::TextUnformatted(what.c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", calcModeName(it->mode).c_str());
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Text, it->solved ? ui::GOOD : ui::WARN);
            ImGui::TextUnformatted(calcPointsText(it->points, it->max).c_str());
            ImGui::PopStyleColor();
        }
        ImGui::EndTable();
    }
    ui::endCard();
}

void CalculationPage::drawPart() {
    const ui::TopicRegion topic(guide::topics::Calculation);
    bool enter = keyboard::available() && keyboard::enterPressed();
    if (enter) {
        const auto owner = ImGui::GetID("##training_enter");
        ImGui::SetKeyOwner(ImGuiKey_Enter, owner);
        ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, owner);
    }
    wrapped(TR("Puzzles ask for the first move; calculation asks for whole lines. The moves you would consider first, "
               "then each one calculated to its end, both sides' moves typed without moving the pieces, and what you "
               "make of the position there; the engine checks it all at the end."),
            true);
    ImGui::Dummy(ImVec2(0, px(2)));
    drawChoice(enter);
    ImGui::Dummy(ImVec2(0, px(4)));
    drawResults();
    if (const auto day = reviewCount(); day.due > 0)
        wrapped(trn("{} missed exercise comes back today, in the day's review.",
                    "{} missed exercises come back today, in the day's review.", day.due, day.due),
                true);
}

// ---------------------------------------------------------------------------
// The palette, the focus words

void CalculationPage::addCommands(const PaletteAdd& add, const std::string& training_view) {
    add(TR("Calculation"), training_view, [this] { app_.showTrainingPage(TrainingPart::Calculation); });
    if (!app_.sessionLock().empty()) return;
    add(TR("A calculation exercise"), TR("Training"), [this] {
        if (!start()) app_.showTrainingPage(TrainingPart::Calculation);
    });
    add(TR("A blind line"), TR("Training"), [this] {
        if (!start(CalcMode::Blind)) app_.showTrainingPage(TrainingPart::Calculation);
    });
}

void CalculationPage::playScript(const std::string& tokens) {
    for (std::size_t at = 0; at <= tokens.size() && run_;) {
        const auto end = std::min(tokens.find(';', at), tokens.size());
        const auto t   = tokens.substr(at, end - at);
        at             = end + 1;
        if (t.empty()) continue;
        auto& r = *run_;
        if (t.rfind("cand=", 0) == 0) {
            const auto read = readTypedMove(r.exercise.board(), t.substr(5), notationLanguage());
            if (read.status == TypedStatus::Move) (void)addCandidate(read.move);
        } else if (t == "in") {
            (void)candidatesIn();
        } else if (t.rfind("line", 0) == 0 && t.find('=') != std::string::npos) {
            // lineN=TEXT|VERDICT
            const auto eq    = t.find('=');
            const auto index = static_cast<std::size_t>(std::atoi(t.substr(4, eq - 4).c_str()));
            auto spec        = t.substr(eq + 1);
            std::optional<CalcVerdict> verdict;
            if (const auto bar = spec.rfind('|'); bar != std::string::npos) {
                verdict = calcVerdictOf(spec.substr(bar + 1));
                spec    = spec.substr(0, bar);
            }
            setLine(index, spec, verdict);
            r.focused = static_cast<int>(index);
        } else if (t == "check") {
            (void)check();
        } else if (t.rfind("show=", 0) == 0) {
            showLineEnd(static_cast<std::size_t>(std::atoi(t.substr(5).c_str())));
            r.shown_by_button = true;
        } else if (t == "hint") {
            hint();
        } else if (t == "back") {
            showExercise();
        } else if ((t.rfind("end=", 0) == 0 || t.rfind("engine=", 0) == 0) && r.step == Step::Verdict) {
            const bool engine  = t[1] == 'n' && t[2] == 'g';
            const auto i       = static_cast<std::size_t>(std::atoi(t.substr(t.find('=') + 1).c_str()));
            const auto& report = r.report;
            if (i >= report.lines.size()) continue;
            auto moves = calcLineEnd(report.lines[i], report.mode);
            if (engine) {
                auto board = r.exercise.board();
                for (const auto m : moves) board.makeMove<true>(m);
                const auto more = movesOf(board, report.lines[i].engine_line);
                moves.insert(moves.end(), more.begin(), more.end());
            }
            r.shown        = std::move(moves);
            r.verdict_line = static_cast<int>(i);
            showBoard();
        }
    }
}

void CalculationPage::addFocusWords(FocusWords& words, const std::string& w) {
    const auto after = [&](std::size_t n) { return w.substr(std::min(n, w.size())); };
    words.on({"calc-start"}, [&] {
        if (!start()) app_.showTrainingPage(TrainingPart::Calculation);
    });
    words.on({"calc-blind"}, [&] {
        if (!start(CalcMode::Blind)) app_.showTrainingPage(TrainingPart::Calculation);
    });
    words.on({"calc-review"}, [&] { app_.reviewOnly(ReviewKind::Calculation); });
    words.on({"calc-fen=*"}, [&] {
        // calc-fen=FEN[;UCI][;MODE]: the FEN's position, the move that led to it played there, how.
        auto spec = after(9);
        std::vector<std::string> parts;
        for (std::size_t at = 0; at <= spec.size();) {
            const auto end = std::min(spec.find(';', at), spec.size());
            parts.push_back(spec.substr(at, end - at));
            at = end + 1;
        }
        std::string last;
        CalcMode mode = choice().mode;
        for (std::size_t i = 1; i < parts.size(); ++i) {
            if (const auto m = calcModeOf(parts[i]))
                mode = *m;
            else if (!parts[i].empty())
                last = parts[i];
        }
        if (auto e = positionExercise(parts.front(), last, TR("A position"))) (void)startExercise(std::move(*e), mode);
    });
    words.on({"calc-script=*"}, [&] { playScript(after(12)); });
}

}  // namespace fcg
