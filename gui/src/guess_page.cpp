// Guessing the moves of a game (#81, mockup M12, board 2), a module of its own out of App (#107; guess_page.hpp): the
// Training page's part (a game drawn at random from a database and a filter, or the Board page's game), and the game
// replayed on the Board page from the chosen side, a move to guess at each of its turns: as the game 3 points, as good
// by the engine 2, playable 1. The analysis engine scores, one thread, a second a search. Further (#210, mockup M27,
// Guess): a guess worth 0 or 1 point offers a second try, worth its points minus one, and says why it is worse (the
// engine's reply, its squares on the board); the moves of theory of the user's databases are shown as such and not
// counted (or pass by themselves, with the option); the ladder of hints takes a point a step; the score is a percent
// and a word, with the tactical moves found, the losing mistakes, the second tries, the hints and the theory counted;
// a pause opens the analysis on the position, the game's next moves still hidden.
//
// The keys: a move played on the board, or typed; Alt+H a hint; P a pause, P again the guessing; a guess worth 0 or 1,
// Enter a second try, Space the game's move; after the score, Enter goes on (or the game goes on by itself after a
// moment, as a right answer of the repertoires' training does); Escape stops.

#include "guess_page.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner
#include <commentary/theory.hpp>

#include <study/background.hpp>
#include <study/game_tree.hpp>
#include <study/import.hpp>

#include "analysis.hpp"
#include "board_text.hpp"
#include "board_variant.hpp"
#include "board_view.hpp"
#include "console.hpp"
#include "databases.hpp"
#include "guide.hpp"
#include "hint_ladder.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "repairs.hpp"
#include "review_bridge.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "visit_cards.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using Clock      = std::chrono::steady_clock;
using GuessPhase = GuessRun::Phase;

double since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

// The engine's time a search.
constexpr int64_t GUESS_SEARCH_MS = 1000;
// A guess worse than the game's move, on the board: orange, as the move a warning holds (#209).
constexpr ImU32 ORANGE_SQUARE = IM_COL32(236, 140, 52, 150);
constexpr ImU32 ORANGE_ARROW  = IM_COL32(236, 140, 52, 210);
// A game shorter than this is drawn again.
constexpr std::size_t GUESS_SHORTEST = 16;

using ui::beginTinted;
using ui::chip;
using ui::endTinted;
using ui::mix;
using ui::numbered;
using ui::primaryButton;
using ui::wrapped;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// Pawns for White, from pawns for the side that played: "+0.28".
std::string whitePawnsText(double pawns, chess::Color mover) {
    const double white = mover == chess::Color::WHITE ? pawns : -pawns;
    if (std::abs(white) >= 50) return white > 0 ? "#+" : "#-";
    return fmt::format("{:+.2f}", white);
}

// The game up to `ply` (its moves after it left out: not shown before they are guessed).
ReplayGame gameUpTo(const ReplayGame& game, int ply) {
    ReplayGame out;
    out.headers   = game.headers;
    out.start_fen = game.start_fen;
    out.moves.assign(game.moves.begin(),
                     game.moves.begin() + std::clamp<int>(ply, 0, static_cast<int>(game.moves.size())));
    return out;
}

// The game up to `ply`, and the guess played after it: a guess worse than the game's move, shown with the reply that
// refutes it.
ReplayGame gameWithGuess(const ReplayGame& game, bool chess960, int ply, chess::Move guess) {
    auto out = gameUpTo(game, ply);
    (void)playOnGame(out, chess960, ply, guess);
    return out;
}

std::string uciOf(chess::Move move, bool chess960) { return chess::uci::moveToUci(move, chess960); }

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

std::string pointsText(int points) {
    return trn("{} point", "{} points", static_cast<uint64_t>(std::max(0, points)), points);
}

AnalysisPosition positionAfter(const ReplayGame& game, bool chess960, int ply, std::optional<chess::Move> then) {
    AnalysisPosition p;
    p.fen      = game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen;
    p.chess960 = chess960;
    for (int i = 0; i < ply && i < static_cast<int>(game.moves.size()); ++i)
        p.moves.push_back(chess::uci::moveToUci(game.moves[static_cast<std::size_t>(i)].move, chess960));
    if (then) p.moves.push_back(chess::uci::moveToUci(*then, chess960));
    return p;
}

}  // namespace

GuessPage::GuessPage(GuessContext& app) : app_(app) {}

GuessPage::~GuessPage() = default;

bool GuessPage::hidesAids() const {
    // A guess, until the game's move is shown; not during a pause, which opens the analysis (#210).
    return guess_ && !guess_->paused && guess_->phase != GuessPhase::Shown && guess_->phase != GuessPhase::End;
}

bool GuessPage::hintOffered() const {
    if (!guess_) return false;
    const auto& g = *guess_;
    return (g.phase == GuessPhase::Asking || g.phase == GuessPhase::Offered) && !g.asking_theory && !g.paused &&
           (!g.before_lines || g.ladder.next() != 0);
}

const char* GuessPage::guideTopic() const { return guide::topics::GuessMoves; }

const std::optional<GuessRecord>& GuessPage::lastRecord() {
    if (!guess_last_read_) {
        guess_last_read_ = true;
        guess_last_      = lastGuessRecord(guessFolder());
    }
    return guess_last_;
}

// ---------------------------------------------------------------------------
// The Home page, the palette, the --focus words

void GuessPage::drawHomeLine() {
    if (!guess_) return;
    const auto tally = tallyGuesses(guess_->guesses, guess_->theory_passed);
    ImGui::TextUnformatted(
        trf("Guessing “{}”: {} points of {} · {} %", guess_->title, tally.points, tally.max, tally.percent()).c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Back to the game guessed"))) app_.showSession();
}

void GuessPage::addCommands(const PaletteAdd& add, const std::string& training_view) {
    add(TR("Guess the moves"), training_view, [this] {
        // The Board page's game, from the position shown; else the Training page's part.
        const auto shown = app_.shownGame();
        if (shown.page && !shown.session && shown.ply < static_cast<int>(shown.game.moves.size()) &&
            app_.sessionLock().empty() && !study::lichessVariant(shown.variant)) {
            startGuessBoard();
            return;
        }
        app_.showTrainingPage(TrainingPart::GuessMoves);
    });
    if (app_.sessionLock().empty())
        add(TR("Guess the moves: a random game"), TR("Training"), [this] { (void)startGuessRandom(); });
    // During a game guessed (#210): the pause, the second try and the game's move; the hint is the Board's "The next
    // hint" (hintOffered()).
    if (!guess_ || app_.liveGameOn()) return;
    const auto phase = guess_->phase;
    if (guess_->paused)
        add(TR("Guessing the moves: back to the guessing"), "P", [this] { togglePause(); });
    else if (phase == GuessPhase::Asking || phase == GuessPhase::Offered)
        add(TR("Guessing the moves: a pause to analyse"), "P", [this] { togglePause(); });
    if (phase == GuessPhase::Offered && !guess_->paused) {
        add(TR("Guessing the moves: a second try"), TR("Enter"), [this] { secondTry(); });
        add(TR("Guessing the moves: show the game's move"), TR("Space"), [this] { revealMove(); });
    }
}

void GuessPage::addFocusWords(FocusWords& words, const std::string& w) {
    words.on({"guess-board", "guess-random"}, [&] {
        // Guessing the moves of the Board page's game from the position shown, or of a random game (#81).
        if (w == "guess-board")
            startGuessBoard();
        else
            (void)startGuessRandom();
    });
    // During a game guessed (#210): a guess as if played (UCI), a second try, the game's move shown, the ladder of
    // hints climbed to step N, a pause (or the guessing again), the end; guess-script=TOKENS, UCI moves and the words
    // second, reveal and hint separated by commas, each played when the question allows it (the game going on after
    // a score), for a capture of the end.
    words.on({"guess-move=*"}, [&] {
        if (!guess_) return;
        const auto move = moveOn(boardAt(app_.sessionGame(), guess_->chess960, app_.sessionPly()), w.substr(11));
        if (move != chess::Move::NO_MOVE) guessAnswer(move);
    });
    words.on({"guess-second"}, [&] { secondTry(); });
    words.on({"guess-reveal"}, [&] { revealMove(); });
    words.on({"guess-hint=*"}, [&] {
        const int step = std::atoi(w.c_str() + 11);
        for (int i = 0; i < 4 && guess_ && guess_->ladder.shown < step; ++i) guessHint();
    });
    words.on({"guess-pause"}, [&] { togglePause(); });
    words.on({"guess-stop"}, [&] {
        if (guess_ && guess_->phase != GuessPhase::End) finishGuess(true);
    });
    const auto readScript = [this](const std::string& spec) {
        script_.clear();
        for (std::size_t at = 0; at <= spec.size();) {
            const auto end = std::min(spec.find(',', at), spec.size());
            if (end > at) script_.push_back(spec.substr(at, end - at));
            at = end + 1;
        }
    };
    words.on({"guess-script=*"}, [&] { readScript(w.substr(13)); });
    words.on({"guess-game=*"}, [&] {
        // guess-game=FILE@PLY[,TOKENS]: FILE's first game guessed from PLY, for the side to move there, then TOKENS as
        // guess-script= plays them: one word for a capture ("guess-game=berlin.pgn@38,d3e4": a second try offered).
        auto spec        = w.substr(11);
        const auto comma = spec.find(',');
        const auto then  = comma == std::string::npos ? std::string() : spec.substr(comma + 1);
        spec             = spec.substr(0, comma);
        int from         = 0;
        if (const auto at = spec.rfind('@'); at != std::string::npos && at > 1) {
            from = std::atoi(spec.c_str() + at + 1);
            spec = spec.substr(0, at);
        }
        std::ifstream in(spec, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string error;
        auto game = readPgnGame(text, error);
        if (!game || from < 0 || from >= static_cast<int>(game->moves.size())) return;
        const auto side = game->moves[static_cast<std::size_t>(from)].mover;
        auto title      = fmt::format("{} – {}", game->header("White"), game->header("Black"));
        const bool c960 = gameIsChess960(*game);
        startGuess(std::move(*game), c960, std::move(title), side, from, std::nullopt);
        readScript(then);
    });
}

// ---------------------------------------------------------------------------
// The Training page's part

TrainingKind::Part GuessPage::part() const {
    return {TrainingPart::GuessMoves, TR("Guess the moves"), "guess", guide::topics::GuessMoves};
}

void GuessPage::drawTodayCards(TodayCards& cards) {
    const auto& last = lastRecord();
    // The last game's percent and word (#210).
    cards.card("##training_kind_guess", ui::Icon::Eye, TR("Guess the moves"),
               TR("A game of a database, a side, move by move; the engine scores."),
               last ? trf("the last: {}", guessGradeText(last->points, last->max)) : std::string(TR("not tried yet")));
}

void GuessPage::drawPart() {
    const ui::TopicRegion topic(guide::topics::GuessMoves);
    bool enter = keyboard::available() && keyboard::enterPressed();
    if (enter) {
        const auto owner = ImGui::GetID("##training_enter");
        ImGui::SetKeyOwner(ImGuiKey_Enter, owner);
        ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, owner);
    }
    wrapped(
        TR("A game of your databases replayed from one side: at each of its moves, guess the one played. The engine "
           "scores the guess: as the game 3 points, as good 2, playable 1."),
        true);
    if (const auto& last = lastRecord()) {
        ImGui::TextDisabled("%s", trf("The last: {} points of {}, {} · {}", last->points, last->max,
                                      guessGradeText(last->points, last->max), last->title)
                                      .c_str());
        tip(guessGradeScale());
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    const auto lock = app_.sessionLock();
    auto& s         = app_.shelf();
    ui::beginCard("##guess_random");
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("A game at random"));
    ImGui::PopFont();
    if (s.entries().empty()) {
        wrapped(TR("No database yet: make one or add one on the Databases page."), true);
    } else {
        if (guess_source_ < 0 || guess_source_ >= static_cast<int>(s.entries().size())) {
            guess_source_ = 0;
            for (std::size_t i = 0; i < s.entries().size(); ++i)
                if (!s.entries()[i].source) {
                    guess_source_ = static_cast<int>(i);
                    break;
                }
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("From"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(260));
        if (ImGui::BeginCombo("##guess_source", s.entries()[static_cast<std::size_t>(guess_source_)].name.c_str())) {
            for (std::size_t i = 0; i < s.entries().size(); ++i)
                if (ImGui::Selectable(s.entries()[i].name.c_str(), static_cast<int>(i) == guess_source_))
                    guess_source_ = static_cast<int>(i);
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(260));
        ImGui::InputTextWithHint("##guess_words", TR("Players, event, ECO code, year"), guess_words_.data(),
                                 guess_words_.size());
        tip(
            TR("The game list's quick filter: a year (2024), an ECO code or its start (B90, B9), a result (1-0), and "
               "words of the players, the event or the site."));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(120));
        if (ImGui::InputInt(TR("Elo at least##guess_elo"), &guess_elo_, 100, 200))
            guess_elo_ = std::clamp(guess_elo_, 0, 3500);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Your side"));
        ImGui::SameLine();
        if (chip(TR("White"), guess_side_ == 0, "guess_white")) guess_side_ = 0;
        ImGui::SameLine(0, px(4));
        if (chip(TR("Black"), guess_side_ == 1, "guess_black")) guess_side_ = 1;
        ImGui::SameLine(0, px(16));
        bool theory = app_.trainingSettings().guess_theory;
        if (ImGui::Checkbox(TR("The moves of theory pass by themselves"), &theory)) {
            auto settings         = app_.trainingSettings();
            settings.guess_theory = theory;
            app_.setTrainingSettings(settings);
        }
        tip(
            TR("The moves played by many games of your databases (their opening tree): the guessing starts where the "
               "game leaves them. Without it, you guess them too, and they are shown as theory, not counted."));
        if (guess_notice_) {
            if (const auto* fix = drawNotice(*guess_notice_, "guess_error")) {
                const auto clicked = *fix;
                repair(clicked);
            }
        }
        const bool drawing = guess_pick_.valid();
        if (primaryButton(TR("Start · a random game"), lock.empty() && !drawing) ||
            (enter && lock.empty() && !drawing)) {
            enter = false;
            (void)startGuessRandom();
        }
        tip(lock.empty() ? std::string(TR("On the Board page, its column becoming the guessing's; the game is not "
                                          "changed."))
                         : lock);
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", drawing ? TR("Drawing a game…") : TR("Enter"));
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(4)));
    // The Board page's game, from the position shown.
    ui::beginCard("##guess_board");
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("The Board page's game"));
    ImGui::PopFont();
    const auto b = app_.shownGame();
    // A variant's game (#215) is not guessed: the guessing is chess's.
    const bool game_on =
        !b.session && b.ply < static_cast<int>(b.game.moves.size()) && !study::lichessVariant(b.variant);
    if (game_on) {
        const auto title = b.title.empty() ? std::string(TR("the game shown")) : b.title;
        wrapped(trf("{}: from the position shown, for the side to move there.", title), true);
        if (ImGui::Button(TR("Guess its moves"))) startGuessBoard();
        if (!lock.empty()) tip(lock);
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", TR("Ctrl+K “Guess the moves”"));
    } else {
        wrapped(TR("A game on the Board page, at the position where the guessing starts: Ctrl+K “Guess the moves” "
                   "there."),
                true);
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(
        TR("As the game: 3 points · as good by the engine (within 0.2 pawn): 2 · playable (within 0.5): 1 · else 0. "
           "A guess worth 0 or 1 offers a second try, worth a point less; a hint costs a point a step. The analysis "
           "engine, one thread, a second a search. What leaves the machine: nothing."),
        true);
}

// ---------------------------------------------------------------------------
// A game guessed

void GuessPage::poll() {
    // A game drawn at random for guessing.
    if (isReady(guess_pick_)) {
        auto pick = guess_pick_.get();
        if (pick.game)
            startGuess(std::move(*pick.game), pick.chess960, std::move(pick.title), guess_pick_side_, 0,
                       std::make_pair(pick.folder, pick.id));
        else
            guess_notice_ = Notice{Notice::Level::Warning,
                                   pick.error == "none" ? TR("No game of this database passes the filter.")
                                                        : TR("No game long enough passes the filter."),
                                   {},
                                   {}};
    }
    if (guess_) pollGuess();
    if (guess_ && !script_.empty()) playScript();
}

bool GuessPage::startGuessRandom() {
    guess_notice_.reset();
    if (!app_.sessionLock().empty() || guess_pick_.valid()) return false;
    auto& s = app_.shelf();
    if (guess_source_ < 0 || guess_source_ >= static_cast<int>(s.entries().size())) return false;
    const auto index = static_cast<std::size_t>(guess_source_);
    const auto db    = s.open(index);
    if (!db) {
        // A damaged file offers the database's check (#146), in the part's sentence.
        const auto& error   = s.facts(index).error;
        guess_notice_       = storeNotice(error, static_cast<int>(index));
        guess_notice_->text = trf("“{}” cannot be opened: {}", s.entries()[index].name, error.said);
        return false;
    }
    auto filter      = quickFilter(guess_words_.data());
    filter.elo_min   = static_cast<uint16_t>(std::clamp(guess_elo_, 0, 3500));
    guess_pick_side_ = guess_side_ == 0 ? chess::Color::WHITE : chess::Color::BLACK;
    // The filter and the draw in the background: a large database's filter takes a moment.
    guess_pick_ =
        std::async(std::launch::async, [snapshot = db->snapshot(), filter, folder = s.entries()[index].folder,
                                        seed = static_cast<uint64_t>(Clock::now().time_since_epoch().count())] {
            study::enterBackground();
            GuessPick pick;
            const auto view = study::makeView(snapshot, filter, study::SortBy::Number);
            if (view.ids.empty()) {
                pick.error = "none";  // said in the interface's words on its thread
                return pick;
            }
            std::mt19937_64 random(seed);
            for (int attempt = 0; attempt < 40; ++attempt) {
                const auto id = view.ids[random() % view.ids.size()];
                if (snapshot->deleted(id) || snapshot->row(id).plies < GUESS_SHORTEST) continue;
                std::string error;
                auto game = readPgnGame(study::importedPgn(snapshot->game(id)), error);
                if (!game || game->moves.size() < GUESS_SHORTEST) continue;
                pick.chess960 = gameIsChess960(*game);
                pick.title    = fmt::format("{} – {}", game->header("White"), game->header("Black"));
                if (const auto event = game->header("Event"); !event.empty() && event != "?")
                    pick.title += " · " + event;
                pick.game   = std::move(*game);
                pick.folder = folder;
                pick.id     = id;
                return pick;
            }
            pick.error = "short";
            return pick;
        });
    return true;
}

void GuessPage::startGuessBoard() {
    if (!app_.sessionLock().empty()) return;
    const auto b = app_.shownGame();
    if (study::lichessVariant(b.variant)) {  // #215
        app_.toast(variantOffText(b.variant, VariantOff::Training));
        return;
    }
    if (b.ply >= static_cast<int>(b.game.moves.size())) {
        app_.toast(TR("No move left to guess after the position shown."));
        return;
    }
    const auto side = b.game.moves[static_cast<std::size_t>(b.ply)].mover;
    auto title = b.title.empty() ? fmt::format("{} – {}", b.game.header("White"), b.game.header("Black")) : b.title;
    startGuess(b.game, b.chess960, std::move(title), side, b.ply, b.origin);
}

void GuessPage::startGuess(ReplayGame game, bool chess960, std::string title, chess::Color side, int from,
                           std::optional<std::pair<std::filesystem::path, uint64_t>> origin) {
    if (!app_.sessionLock().empty()) return;
    const auto* engine = app_.analysisEngine();
    if (!engine) {
        // Said where it was asked (a toast, the Board page's palette too) and on the part, with its repair (#146).
        guess_notice_ = Notice{Notice::Level::Warning,
                               TR("No engine to score with: add one on the Engines page."),
                               {},
                               {chooseEngineFix()}};
        app_.toast(guess_notice_->text);
        return;
    }
    guess_notice_.reset();  // it starts: what stopped the last one is over
    auto run      = std::make_unique<GuessRun>();
    run->game     = std::move(game);
    run->chess960 = chess960;
    run->title    = std::move(title);
    run->side     = side;
    run->from     = std::clamp(from, 0, static_cast<int>(run->game.moves.size()));
    // The Board taken, the session that holds it closed: the game on the board goes among the recent games (Ctrl+Tab),
    // given back after the game guessed; the column at the tree rather than the notation's editing.
    const auto taken = app_.takeBoard(trf("Guessing · {}", run->title), true);
    run->aside       = taken.aside;
    run->flip        = taken.flip;
    run->tab         = taken.tab;
    // The engine: the analysis's, one thread, a second a move.
    AnalysisSettings settings;
    settings.engine  = engine->name;
    settings.threads = 1;
    settings.hash    = app_.analysisSettings().hash;
    settings.multipv = 2;  // the question's position first: its two best moves (#210)
    run->engine.start(*engine, settings);
    run->engine_name = engine->name;
    // The moves of theory of the user's databases, in a game that starts at the usual position: passed by themselves
    // with the option, else guessed and shown as theory, not counted (#210).
    run->theory_moves = app_.trainingSettings().guess_theory;
    const bool usual  = run->game.start_fen.empty() || run->game.start_fen == std::string(chess::constants::STARTPOS);
    if (usual && !chess960) {
        auto& s        = app_.shelf();
        const int tree = app_.treeDatabase();
        std::optional<std::size_t> base;
        if (tree >= 0 && static_cast<std::size_t>(tree) < s.entries().size() && !s.entries()[tree].source)
            base = static_cast<std::size_t>(tree);
        for (std::size_t i = 0; i < s.entries().size() && !base; ++i)
            if (!s.entries()[i].source && s.facts(i).tree) base = i;
        if (base) {
            if (auto source = s.treeSource(*base); source && source->tree) {
                commentary::TheoryOptions options;
                options.confirm = false;
                if (origin && origin->first == s.entries()[*base].folder) options.itself = origin->second;
                run->theory = std::async(std::launch::async, [source = *source, main = run->game, options] {
                    study::enterBackground();
                    const auto line = mainLineOf(main, false);
                    return line ? commentary::theoryOf(*source.tree, source.snapshot, *line, options).book_plies
                                : std::size_t{0};
                });
            }
        }
    }
    // On the Board, the game up to the position it starts from.
    app_.replaySessionGame(gameUpTo(run->game, run->from), run->from, chess960);
    app_.setFlip(side == chess::Color::BLACK);
    run->started = Clock::now();
    guess_       = std::move(run);
    if (!guess_->theory.valid()) askGuess();
}

void GuessPage::askGuess() {
    auto& g = *guess_;
    int ply = std::max(g.from, g.theory_moves ? static_cast<int>(g.book) : 0);
    if (g.phase == GuessPhase::Preparing && g.theory_moves) {
        // The side's moves of theory passed by themselves, counted as theory.
        for (int p = g.from; p < ply && p < static_cast<int>(g.game.moves.size()); ++p)
            if (g.game.moves[static_cast<std::size_t>(p)].mover == g.side) ++g.theory_passed;
    }
    if (g.phase != GuessPhase::Preparing) ply = g.ply + 1;
    while (ply < static_cast<int>(g.game.moves.size()) && g.game.moves[static_cast<std::size_t>(ply)].mover != g.side)
        ++ply;
    if (ply >= static_cast<int>(g.game.moves.size())) return finishGuess(false);
    g.ply = ply;
    // The board at the question, the game's moves before it.
    app_.replaySessionGame(gameUpTo(g.game, ply), ply, g.chess960);
    g.before_lines.reset();
    g.game_score.reset();
    g.guess_score.reset();
    g.guess_line.clear();
    g.game_asked  = false;
    g.guess_asked = false;
    g.guess       = chess::Move::NO_MOVE;
    g.hovered     = false;
    g.second      = false;
    g.ladder      = {};
    g.hinted      = 0;
    g.error.clear();
    g.ladder_wanted = false;
    g.asking_theory = ply < static_cast<int>(g.book);
    g.phase         = GuessPhase::Asking;
    if (g.asking_theory) return;  // a move of theory is not scored: no engine
    // The question's position searched while the guess is thought over (its two best moves: the ladder of hints, a
    // tactical move), then the game's move; a move that ends the game needs no engine.
    const auto& move  = g.game.moves[static_cast<std::size_t>(ply)].move;
    g.before_position = positionAfter(g.game, g.chess960, ply, std::nullopt);
    g.game_position   = positionAfter(g.game, g.chess960, ply, move);
    if (const auto end = endScore(boardAt(g.game, g.chess960, ply + 1))) {
        g.game_score = end;
        g.game_asked = true;
    }
    search(g.before_position, 2, g.guesses.empty());
}

void GuessPage::search(const AnalysisPosition& position, int lines, bool new_game) {
    auto& g = *guess_;
    if (g.engine.settings().multipv != lines) {
        auto settings    = g.engine.settings();
        settings.multipv = lines;
        g.engine.update(settings);
    }
    SearchLimit limit;
    limit.movetime_ms = GUESS_SEARCH_MS;
    g.engine.analyse(position, limit, new_game);
}

void GuessPage::guessAnswer(chess::Move move) {
    auto& g = *guess_;
    if (g.paused) {
        // A pause (#210): a move of the analysis, played on the board; not the game's, nor a guess.
        app_.playSessionMove(move);
        app_.dropPick();
        app_.dropTypedMove();
        return;
    }
    if (g.phase != GuessPhase::Asking || app_.liveGameOn() || app_.sessionPly() != g.ply) return;
    const auto& played = g.game.moves[static_cast<std::size_t>(g.ply)].move;
    app_.dropPick();
    app_.dropTypedMove();
    if (g.second && !g.guesses.empty() && g.guesses.back().ply == g.ply &&
        uciOf(move, g.chess960) == g.guesses.back().guess) {
        app_.toast(TR("That was your first guess: the second try is another move."));
        return;
    }
    g.guess = move;
    if (g.asking_theory) {
        // A move of theory (#210): shown as such, not counted.
        GuessRun::Guess r;
        r.ply    = g.ply;
        r.guess  = uciOf(move, g.chess960);
        r.game   = uciOf(played, g.chess960);
        r.same   = move == played;
        r.theory = true;
        g.guesses.push_back(r);
        g.phase    = GuessPhase::Shown;
        g.shown_at = Clock::now();
        return;
    }
    if (move != played) {
        g.guess_position = positionAfter(g.game, g.chess960, g.ply, move);
        g.guess_score.reset();
        g.guess_line.clear();
        g.guess_asked = false;
        auto after    = boardAt(g.game, g.chess960, g.ply);
        after.makeMove(move);
        if (const auto end = endScore(after)) {
            g.guess_score = end;
            g.guess_asked = true;
        }
    }
    g.phase = GuessPhase::Checking;
    pollGuess();
}

void GuessPage::pollGuess() {
    auto& g = *guess_;
    g.engine.poll();
    if (g.paused && app_.liveGameOn()) togglePause();  // fair play (#48): a live game of the user's ends the pause
    if (g.phase == GuessPhase::Preparing) {
        if (isReady(g.theory)) {
            try {
                g.book = g.theory.get();
            } catch (const std::exception& e) {
                // The database's tree that cannot be read: the game guessed from its start, no move passed as theory;
                // why in the log.
                g.book = 0;
                (void)loggedStoreError(trf("The theory of the game could not be read: {}.", storeErrorText(e)), e);
            }
            askGuess();
        }
        return;
    }
    const bool asking =
        g.phase == GuessPhase::Asking || g.phase == GuessPhase::Checking || g.phase == GuessPhase::Offered;
    if (g.engine.state() == Analyser::State::Failed && asking && !g.asking_theory) {
        g.error = g.engine.error();
        return;
    }
    // What each search found, once it ended: the question's position (its lines, even none), the game's move's and
    // the guess's (a score, and the line that refutes the guess).
    // The line that refutes the guess, from the search's last exact line: a line cut short by its window (a bound) is
    // often a move long.
    if (g.guess_asked && !g.guess_score && g.engine.position() == g.guess_position && !g.engine.lines().empty()) {
        const auto& front = g.engine.lines().front();
        if (!front.lowerbound && !front.upperbound && !front.pv.empty()) g.guess_line = front.pv;
    }
    if (g.engine.finished()) {
        const auto& at    = g.engine.position();
        const auto& lines = g.engine.lines();
        if (!g.before_lines && at == g.before_position) {
            g.before_lines = lines;
            makeLadder();
        }
        if (!lines.empty() && lines.front().score) {
            if (!g.game_score && g.game_asked && at == g.game_position) g.game_score = lines.front().score;
            if (!g.guess_score && g.guess_asked && at == g.guess_position) {
                g.guess_score = lines.front().score;
                if (g.guess_line.size() < 2 || lines.front().pv.size() >= g.guess_line.size())
                    g.guess_line = lines.front().pv;
            }
        }
    }
    if (!asking || g.asking_theory) {
        // The game goes on by itself after a moment, unless the mouse is on the score.
        const int advance = app_.trainingSettings().advance_ms;
        if (g.phase == GuessPhase::Shown && advance > 0 && !g.hovered && !g.paused &&
            since(g.shown_at) * 1000 >= advance + 1500)
            guessAdvance();
        return;
    }
    // The game's move searched once the question's position is.
    if (g.before_lines && !g.game_asked) {
        g.game_asked = true;
        search(g.game_position, 1, false);
    }
    if (g.phase != GuessPhase::Checking) return;
    const bool same = g.guess == g.game.moves[static_cast<std::size_t>(g.ply)].move;
    // The guess searched once the game's move is.
    if (!same && g.game_score && !g.guess_asked) {
        g.guess_asked = true;
        search(g.guess_position, 1, false);
    }
    if (g.before_lines && (same || (g.game_score && g.guess_score))) guessScored();
}

void GuessPage::makeLadder() {
    auto& g          = *guess_;
    const auto board = boardAt(g.game, g.chess960, g.ply);
    std::optional<chess::Move> last;
    bool took = false;
    if (g.ply > 0) {
        last = g.game.moves[static_cast<std::size_t>(g.ply - 1)].move;
        took = boardAt(g.game, g.chess960, g.ply - 1).isCapture(*last);
    }
    // The side's score at its last question, when it was the move before: the opponent's mistake shows.
    const auto before = g.before_cp_ply == g.ply - 2 ? g.before_cp : std::nullopt;
    const auto& lines = *g.before_lines;
    const auto& game  = g.game.moves[static_cast<std::size_t>(g.ply)].move;
    if (!lines.empty() && !lines.front().pv.empty() && lines.front().pv.front() == uciOf(game, g.chess960)) {
        // The engine's best is the game's move: the ladder of its lines.
        g.ladder = analysedLadder(board, last, took, lines, before);
    } else {
        // Another move than the engine's best: the ladder leads to the game's move all the same, from its own facts;
        // no moment, which would speak of the engine's move.
        g.ladder = moveLadder(board, game);
    }
    if (!lines.empty() && lines.front().score) {
        g.before_cp     = warningCp(*lines.front().score);
        g.before_cp_ply = g.ply;
    }
    if (g.ladder_wanted) {
        g.ladder_wanted = false;
        guessHint();
    }
}

void GuessPage::guessHint() {
    if (!guess_) return;
    auto& g = *guess_;
    if ((g.phase != GuessPhase::Asking && g.phase != GuessPhase::Offered) || g.asking_theory || g.paused ||
        app_.liveGameOn())
        return;
    if (!g.before_lines) {  // the question's search not in yet: the first step once it is
        g.ladder_wanted = true;
        return;
    }
    if (!g.ladder.climb()) return;
    g.hinted = g.ladder.climbed;  // a point a step shown, whatever its number (point 11)
    // The piece ringed and the move: on the question's position, the guess shown after it no longer.
    if (g.phase == GuessPhase::Offered && g.ladder.shown >= HINT_PIECE) showGuessBoard();
}

void GuessPage::guessScored() {
    auto& g            = *guess_;
    const auto& played = g.game.moves[static_cast<std::size_t>(g.ply)].move;
    const bool same    = g.guess == played;
    int raw            = 3;
    double game_pawns = 0, guess_pawns = 0;
    int game_cp = 0, guess_cp = 0;
    if (g.game_score) {  // the scores are the opponent's, to move after each
        game_pawns = -scorePawns(*g.game_score);
        game_cp    = -warningCp(*g.game_score);
    }
    if (same) {
        guess_pawns = game_pawns;
        guess_cp    = game_cp;
    } else {
        guess_pawns = -scorePawns(*g.guess_score);
        guess_cp    = -warningCp(*g.guess_score);
        raw         = guessPoints(false, game_pawns, guess_pawns);
    }
    const bool losing = !same && losingGuess(game_cp, guess_cp);
    if (g.second && !g.guesses.empty() && g.guesses.back().ply == g.ply) {
        // The second try: in place of the first guess, a point less (#210).
        auto& r = g.guesses.back();
        g.points -= r.points;
        r.second      = true;
        r.offered     = false;
        r.first       = r.guess;
        r.first_raw   = r.raw;
        r.first_pawns = r.guess_pawns;
        r.guess       = uciOf(g.guess, g.chess960);
        r.raw         = raw;
        r.same        = same;
        r.guess_pawns = guess_pawns;
        r.guess_cp    = guess_cp;
        r.hints       = g.hinted;
        r.points      = guessMovePoints(raw, true, g.hinted);
        r.losing      = r.losing || losing;
        r.line        = same ? std::vector<std::string>{} : g.guess_line;
        g.points += r.points;
        g.phase    = GuessPhase::Shown;
        g.shown_at = Clock::now();
        missedCard(r);  // worth nothing still: back in the day's review
        return;
    }
    GuessRun::Guess r;
    r.ply         = g.ply;
    r.guess       = uciOf(g.guess, g.chess960);
    r.game        = uciOf(played, g.chess960);
    r.raw         = raw;
    r.same        = same;
    r.game_pawns  = game_pawns;
    r.guess_pawns = guess_pawns;
    r.game_cp     = game_cp;
    r.guess_cp    = guess_cp;
    r.hints       = g.hinted;
    r.points      = guessMovePoints(raw, false, g.hinted);
    {
        std::optional<chess::Move> last;
        if (g.ply > 0) last = g.game.moves[static_cast<std::size_t>(g.ply - 1)].move;
        r.tactical = g.before_lines && tacticalMove(boardAt(g.game, g.chess960, g.ply), last, *g.before_lines, r.game);
    }
    r.losing      = losing;
    r.line        = same ? std::vector<std::string>{} : g.guess_line;
    r.offered     = secondTryOffered(same, raw, g.hinted);
    g.guesses.push_back(r);
    g.points += r.points;
    if (r.offered) {
        // Worth 0 or 1: a second try offered, the guess shown played with the reply that refutes it (#210).
        g.phase = GuessPhase::Offered;
        showGuessBoard();
        return;
    }
    g.phase    = GuessPhase::Shown;
    g.shown_at = Clock::now();
}

void GuessPage::secondTry() {
    if (!guess_) return;
    auto& g = *guess_;
    if (g.phase != GuessPhase::Offered || g.paused || app_.liveGameOn()) return;
    g.second = true;
    g.guess  = chess::Move::NO_MOVE;
    g.guess_score.reset();
    g.guess_line.clear();
    g.guess_asked = false;
    g.phase       = GuessPhase::Asking;
    showGuessBoard();
}

void GuessPage::revealMove() {
    if (!guess_) return;
    auto& g = *guess_;
    if (g.phase != GuessPhase::Offered || g.paused || g.guesses.empty()) return;
    auto& r = g.guesses.back();
    // The hints climbed meanwhile cost their points all the same.
    g.points -= r.points;
    r.offered  = false;
    r.revealed = true;
    r.hints    = g.hinted;
    r.points   = guessMovePoints(r.raw, false, g.hinted);
    g.points += r.points;
    g.phase    = GuessPhase::Shown;
    g.shown_at = Clock::now();
    missedCard(r);  // worth nothing: back in the day's review
    showGuessBoard();
}

void GuessPage::missedCard(GuessRun::Guess& r) {
    if (!missedMoveCard(r) || r.card || r.card_known) return;
    const auto& g = *guess_;
    auto exercise = guessExercise(g.game, g.chess960, static_cast<std::size_t>(r.ply), r.guess, r.line, r.game_cp,
                                  r.guess_cp, g.engine_name, GUESS_SEARCH_MS);
    if (!exercise) return;
    r.card       = app_.addMissedCard(std::move(*exercise));
    r.card_known = !r.card;
}

void GuessPage::showGuessBoard() {
    auto& g = *guess_;
    if (g.phase == GuessPhase::Offered && !g.paused && g.guess != chess::Move::NO_MOVE && g.ladder.shown < HINT_PIECE)
        app_.replaySessionGame(gameWithGuess(g.game, g.chess960, g.ply, g.guess), g.ply + 1, g.chess960);
    else
        app_.replaySessionGame(gameUpTo(g.game, g.ply), g.ply, g.chess960);
}

void GuessPage::togglePause() {
    if (!guess_) return;
    auto& g = *guess_;
    if (g.paused) {
        g.paused = false;
        g.paused_seconds += since(g.paused_at);
        app_.pauseForAnalysis(false);
        showGuessBoard();
        return;
    }
    if ((g.phase != GuessPhase::Asking && g.phase != GuessPhase::Offered) || app_.liveGameOn()) return;
    // The analysis on the question's position, the game's next moves still hidden; the moves played meanwhile are
    // the board's, given back as they were at the end of the pause.
    g.paused    = true;
    g.paused_at = Clock::now();
    app_.dropPick();
    app_.dropTypedMove();
    app_.replaySessionGame(gameUpTo(g.game, g.ply), g.ply, g.chess960);
    app_.pauseForAnalysis(true);
}

void GuessPage::playScript() {
    auto& g = *guess_;
    if (g.paused || script_.empty()) return;
    const auto& token = script_.front();
    switch (g.phase) {
        case GuessPhase::Asking:
            if (token == "hint") {
                if (!g.before_lines) return;  // its first step once the question's search is in
                guessHint();
            } else if (token == "second" || token == "reveal") {
                break;  // not now: dropped
            } else {
                const auto move = moveOn(boardAt(app_.sessionGame(), g.chess960, app_.sessionPly()), token);
                if (move != chess::Move::NO_MOVE) guessAnswer(move);
            }
            script_.erase(script_.begin());
            return;
        case GuessPhase::Offered:
            if (token == "second")
                secondTry();
            else if (token == "reveal")
                revealMove();
            else if (token == "hint")
                guessHint();
            else
                revealMove();  // a move: the game's move shown first, then the move asked at the next question
            if (token == "second" || token == "reveal" || token == "hint") script_.erase(script_.begin());
            return;
        case GuessPhase::Shown:
            guessAdvance();
            return;
        case GuessPhase::End:
            script_.clear();
            return;
        default:
            return;
    }
    script_.erase(script_.begin());
}

std::optional<Notice> GuessPage::engineNotice() const {
    if (!guess_ || guess_->error.empty()) return std::nullopt;
    return Notice{Notice::Level::Warning, guess_->error, {}, {}};
}

void GuessPage::guessAdvance() {
    auto& g = *guess_;
    if (g.phase != GuessPhase::Shown) return;
    askGuess();
}

void GuessPage::finishGuess(bool stopped) {
    auto& g = *guess_;
    if (g.paused) {  // the pause ends with the game
        g.paused = false;
        g.paused_seconds += since(g.paused_at);
        app_.pauseForAnalysis(false);
    }
    // A second try offered and not taken: the guess stays as it was scored.
    if (!g.guesses.empty()) g.guesses.back().offered = false;
    g.phase   = GuessPhase::End;
    g.stopped = stopped;
    g.took    = std::max(0.0, since(g.started) - g.paused_seconds);  // the pauses not counted (#210)
    g.engine.stop();
    script_.clear();
    // The whole game on the board, to read it again.
    app_.replaySessionGame(g.game, std::min<int>(g.ply, static_cast<int>(g.game.moves.size())), g.chess960);
    if (g.guesses.empty() && g.theory_passed == 0) return;
    auto r = tallyGuesses(g.guesses, g.theory_passed);
    if (r.max == 0) return;  // theory alone: nothing counted
    r.at    = app_.now();
    r.title = g.title;
    r.white = g.side == chess::Color::WHITE;
    guess_last_      = r;
    guess_last_read_ = true;
    if (!app_.scripted()) appendGuessRecord(guessFolder(), r);
}

void GuessPage::closeGuess(bool to_training) {
    if (!guess_) return;
    if (to_training) app_.stopReview();
    BoardTaken taken;
    taken.aside = guess_->aside;
    taken.flip  = guess_->flip;
    taken.tab   = guess_->tab;
    guess_.reset();
    app_.giveBoardBack(taken, to_training);  // the game's position is no game to remember
}

void GuessPage::dropGuess() {
    BoardTaken taken;
    taken.aside = guess_->aside;
    taken.flip  = guess_->flip;
    taken.tab   = guess_->tab;
    guess_.reset();
    app_.leaveBoard(taken);  // the game that comes takes the board; the one put aside stays among the recent ones
}

// ---------------------------------------------------------------------------
// The Board page during a game guessed

void GuessPage::guessKeys() {
    auto& g        = *guess_;
    const auto& io = ImGui::GetIO();
    if (!keyboard::available()) return;
    const auto owner = ImGui::GetID("##guess_keys");
    for (const auto key : {ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Escape, ImGuiKey_LeftArrow,
                           ImGuiKey_RightArrow, ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_Home, ImGuiKey_End})
        ImGui::SetKeyOwner(key, owner);
    const bool plain  = !io.KeyCtrl && !io.KeyAlt && !io.KeySuper;
    const bool enter  = plain && keyboard::enterPressed();
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    // P, a pause and back (#210): a letter that begins no move typed; not while one is typed in its field.
    const bool pause = plain && !io.KeyShift && !io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_P, false);
    const bool hint  = ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_H);
    if (g.paused) {
        // The pause: P (or Escape) back to the guessing; the moves of the analysis, and the arrows through them.
        const int n   = static_cast<int>(app_.sessionGame().moves.size());
        const int ply = app_.sessionPly();
        if (pause || escape) {
            togglePause();
        } else if (app_.liveGameOn()) {
        } else if (plain && ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
            app_.showSessionPly(std::max(0, ply - 1));
        } else if (plain && ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
            app_.showSessionPly(std::min(n, ply + 1));
        } else {
            app_.moveKeys();
        }
        return;
    }
    switch (g.phase) {
        case GuessPhase::Preparing:
        case GuessPhase::Checking:
            if (escape) finishGuess(true);
            break;
        case GuessPhase::Asking:
            if (escape)
                finishGuess(true);
            else if (app_.liveGameOn()) {
            } else if (pause)
                togglePause();
            else if (hint)
                guessHint();
            else
                app_.moveKeys();
            break;
        case GuessPhase::Offered:
            // A guess worth 0 or 1 (#210): Enter a second try, Space the game's move.
            if (escape)
                finishGuess(true);
            else if (app_.liveGameOn()) {
            } else if (enter)
                secondTry();
            else if (plain && ImGui::IsKeyPressed(ImGuiKey_Space, false))
                revealMove();
            else if (pause)
                togglePause();
            else if (hint)
                guessHint();
            break;
        case GuessPhase::Shown:
            if (escape)
                finishGuess(true);
            else if (enter)
                guessAdvance();
            break;
        case GuessPhase::End: {
            // The whole game, a move at a time.
            const int n   = static_cast<int>(app_.sessionGame().moves.size());
            const int ply = app_.sessionPly();
            if (escape || enter) {
                closeGuess(true);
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
        }
    }
}

void GuessPage::drawGuessPage() {
    app_.beginSessionPage();
    guessKeys();
    if (!guess_) return;
    auto& g            = *guess_;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float side   = std::clamp(avail.x * 0.42f, px(340), px(620));
    const float under  = ImGui::GetTextLineHeightWithSpacing() * 3;
    const float size   = std::floor(
        std::max(px(200), std::min(avail.x - side - ImGui::GetStyle().ItemSpacing.x - px(20), avail.y - under)));
    ImGui::BeginGroup();
    {
        const auto start = ImGui::GetCursorPosX();
        ImGui::TextDisabled("%s", g.title.c_str());
        const auto where =
            g.side == chess::Color::WHITE ? std::string(TR("you are White")) : std::string(TR("you are Black"));
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(10), start + size - ImGui::CalcTextSize(where.c_str()).x));
        ImGui::TextDisabled("%s", where.c_str());
    }
    drawGuessBoard(size);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
    if (g.paused)
        ImGui::TextDisabled("%s", TR("Paused: your moves here are the analysis's, not the game's."));
    else if (g.phase == GuessPhase::Offered && app_.sessionPly() > g.ply)
        ImGui::TextDisabled("%s", TR("Your guess in orange, the engine's answer in red."));
    else if (const GuessRun::Guess* r = g.phase == GuessPhase::Shown && !g.guesses.empty() ? &g.guesses.back()
                                        : g.phase == GuessPhase::End && g.shown_guess >= 0 &&
                                                g.shown_guess < static_cast<int>(g.guesses.size())
                                            ? &g.guesses[static_cast<std::size_t>(g.shown_guess)]
                                            : nullptr)
        ImGui::TextDisabled("%s", !r->second ? TR("Your move in blue, the game's in green.")
                                  : r->same  ? TR("Your first guess in orange, the game's move in green.")
                                             : TR("Your first guess in orange, the second in blue, the game's in "
                                                  "green."));
    else if (g.theory_moves && g.book > 0 && g.guesses.empty() && g.phase == GuessPhase::Asking)
        ImGui::TextDisabled("%s", trn("{} opening move, theory in your databases, went by itself.",
                                      "{} opening moves, theory in your databases, went by themselves.",
                                      (g.book + 1) / 2, (g.book + 1) / 2)
                                      .c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
    ImGui::SameLine(0, px(18));
    ImGui::BeginChild("##guess_side", ImVec2(0, 0));
    drawGuessColumn();
    ImGui::EndChild();
}

void GuessPage::drawGuessBoard(float size) {
    auto& g          = *guess_;
    const int ply    = app_.sessionPly();
    const auto board = boardAt(app_.sessionGame(), g.chess960, ply);
    BoardDecor marks;  // the arrows of the guess's: the Board adds the rest
    if (g.paused) {    // the analysis's board: the moves its own, no mark of the guessing
        app_.drawSessionBoard(size, marks, !app_.liveGameOn());
        return;
    }
    const GuessRun::Guess* shown = nullptr;
    if (g.phase == GuessPhase::Shown && !g.guesses.empty()) shown = &g.guesses.back();
    if (g.phase == GuessPhase::End && g.shown_guess >= 0 && g.shown_guess < static_cast<int>(g.guesses.size()))
        shown = &g.guesses[static_cast<std::size_t>(g.shown_guess)];
    if (g.phase == GuessPhase::Checking && g.guess != chess::Move::NO_MOVE)
        marks.arrows.push_back({g.guess, markColour('B', false)});
    // The ladder of hints (#209): the piece's square ringed, then the move's two squares, in blue.
    if ((g.phase == GuessPhase::Asking || g.phase == GuessPhase::Offered) && ply == g.ply) {
        if (g.ladder.ringShown()) marks.rings.push_back({*g.ladder.piece, markColour('B', false)});
        if (g.ladder.moveShown()) {
            marks.tints.push_back({g.ladder.move->from(), markColour('B', true)});
            marks.tints.push_back({displayedTarget(*g.ladder.move), markColour('B', true)});
        }
    }
    // A guess worth 0 or 1 (#210): played on the board, its squares in orange, and the engine's answer that refutes
    // it, in red.
    if (g.phase == GuessPhase::Offered && ply == g.ply + 1 && !g.guesses.empty()) {
        const auto before = boardAt(g.game, g.chess960, g.ply);
        if (const auto guess = moveOn(before, g.guesses.back().guess); guess != chess::Move::NO_MOVE) {
            marks.tints.push_back({guess.from(), ORANGE_SQUARE});
            marks.tints.push_back({displayedTarget(guess), ORANGE_SQUARE});
        }
        if (!g.guesses.back().line.empty())
            if (const auto reply = moveOn(board, g.guesses.back().line.front()); reply != chess::Move::NO_MOVE) {
                marks.tints.push_back({reply.from(), markColour('R', true)});
                marks.tints.push_back({displayedTarget(reply), markColour('R', true)});
                marks.arrows.push_back({reply, markColour('R', false)});
            }
    }
    if (shown && ply == shown->ply) {
        // The first guess of a second try in orange, the last in blue, the game's move in green.
        if (shown->second)
            if (const auto first = moveOn(board, shown->first); first != chess::Move::NO_MOVE)
                marks.arrows.push_back({first, ORANGE_ARROW});
        if (!shown->same)
            if (const auto guess = moveOn(board, shown->guess); guess != chess::Move::NO_MOVE)
                marks.arrows.push_back({guess, markColour('B', false)});
        if (const auto game = moveOn(board, shown->game); game != chess::Move::NO_MOVE)
            marks.arrows.push_back({game, markColour('G', false)});
    }
    const bool moves = g.phase == GuessPhase::Asking && ply == g.ply && !app_.liveGameOn();
    app_.drawSessionBoard(size, marks, moves);
}

void GuessPage::drawGuessColumn() {
    auto& g = *guess_;
    const ui::TopicRegion topic(guide::topics::GuessMoves);
    if (app_.liveGameOn()) {  // fair play (#48): the engine is silent during a live game; the guessing waits
        app_.drawFairPlayBanner();
        if (ImGui::Button(TR("Stop · Esc"))) finishGuess(true);
        return;
    }
    if (g.phase == GuessPhase::End) return drawGuessEnd();
    if (g.phase == GuessPhase::Preparing) {
        ImGui::TextDisabled("%s", TR("Looking for the game's theory in your databases…"));
        if (ImGui::Button(TR("Stop · Esc"))) finishGuess(true);
        return;
    }
    if (g.paused) return drawGuessPause();
    // So far: the points and their percent (#210), the grade's scale under the mouse.
    {
        const auto tally = tallyGuesses(g.guesses, g.theory_passed);
        if (tally.max > 0) {
            const auto so_far = trf("so far {} points of {} ·", tally.points, tally.max);
            const auto pct    = fmt::format("{} %", tally.percent());
            const float w     = ImGui::CalcTextSize(so_far.c_str()).x + ImGui::CalcTextSize(pct.c_str()).x + px(6);
            ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - w));
            ImGui::TextDisabled("%s", so_far.c_str());
            ImGui::SameLine(0, px(6));
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", pct.c_str());
            tip(trf("{} · {}", guessGradeText(tally.points, tally.max), guessGradeScale()));
        }
    }
    const auto white = [&](double pawns, chess::Color mover) { return whitePawnsText(pawns, mover); };
    // The last guess scored, then the question.
    const auto verdict = [&](const GuessRun::Guess& r, bool next) {
        const auto before = boardAt(g.game, g.chess960, r.ply);
        const auto guess  = moveOn(before, r.guess);
        const auto game   = moveOn(before, r.game);
        if (guess == chess::Move::NO_MOVE || game == chess::Move::NO_MOVE) return;
        const auto mover = before.sideToMove();
        const auto tone  = r.theory ? ui::CARD_BD : r.points >= 2 ? ui::ACCENT : ui::WARN;
        beginTinted("##guess_verdict", tone);
        ImGui::PushTextWrapPos();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
        if (r.second) {
            ImGui::TextUnformatted(
                (r.same ? trf("Second try: {}!, the game's move", numbered(before, guess))
                        : trf("Second try: {} · the game: {}", numbered(before, guess), numbered(before, game)))
                    .c_str());
        } else if (r.revealed) {
            ImGui::TextUnformatted(
                trf("The game: {}! · you: {}", numbered(before, game), numbered(before, guess)).c_str());
        } else {
            ImGui::TextUnformatted(
                r.same ? trf("Move {} · {}, as the game", before.fullMoveNumber(), numbered(before, game)).c_str()
                       : trf("Move {} · you: {} · the game: {}", before.fullMoveNumber(), numbered(before, guess),
                             numbered(before, game))
                             .c_str());
        }
        ImGui::PopFont();
        if (r.theory) {
            wrapped(TR("Theory in your databases: not counted."));
        } else if (r.revealed) {
            wrapped(trf("{} for this move.", pointsText(r.points)));
        } else if (r.same) {
            wrapped(r.second ? trf("As the game, at the second try: {}.", pointsText(r.points))
                             : trf("As the game: {}.", pointsText(r.points)));
        } else {
            const auto evals = trf("{} against {}", white(r.guess_pawns, mover), white(r.game_pawns, mover));
            const auto pts   = pointsText(r.points);
            if (r.raw == 2)
                wrapped(trf("As good by the engine ({}): {}.", evals, pts));
            else if (r.raw == 1)
                wrapped(trf("Playable by the engine ({}): {}.", evals, pts));
            else
                wrapped(trf("Worse by the engine ({}): {}.", evals, pts));
        }
        if (!r.theory && r.hints > 0)
            wrapped(trn("After {} step of the ladder of hints: a point less.",
                        "After {} steps of the ladder of hints: a point less each.", static_cast<uint64_t>(r.hints),
                        r.hints),
                    true);
        // Worth nothing in the end: back in the day's review, as a move missed in the guided visit (#210).
        if (r.card && !next)
            wrapped(TR("It comes back in the day's review, as a move missed in the guided visit does."), true);
        else if (r.card_known && !next)
            wrapped(TR("Its position is among the cards of your day's review already."), true);
        // A tactical move found: the only good one, the engine's next best far behind (#210).
        if (r.tactical && r.points >= 2 && !next) {
            std::string said = TR("A tactical move found: the only good move here.");
            if (r.ply == g.ply && g.before_lines && g.before_lines->size() > 1 && (*g.before_lines)[1].score &&
                !(*g.before_lines)[1].pv.empty())
                if (const auto m = moveOn(before, (*g.before_lines)[1].pv.front()); m != chess::Move::NO_MOVE)
                    said = trf("A tactical move found: the only good move here; the engine's next best, {}, is at {}.",
                               numbered(before, m), white(scorePawns(*(*g.before_lines)[1].score), mover));
            ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
            wrapped(said);
            ImGui::PopStyleColor();
        } else if (r.tactical && !next && !r.theory) {
            wrapped(TR("A tactical move: the only good move here, the engine's next best 1.5 pawns worse or more, and "
                       "neither a recapture nor an escape from check."),
                    true);
        }
        // Why the guess is worse: the engine's answer (#210).
        if (!r.theory && !r.same && r.raw <= 1 && !r.line.empty() && !next) {
            const auto why = refutationText(before, guess, r.line, r.game_cp, r.guess_cp, white(r.guess_pawns, mover));
            if (!why.empty()) {
                ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
                wrapped(trf("Why: {}", why));
                ImGui::PopStyleColor();
            }
        }
        if (next) {
            const auto ply = static_cast<std::size_t>(r.ply);
            std::string goes;
            if (ply + 1 < g.game.moves.size()) {
                auto after = before;
                after.makeMove(game);
                const auto reply = numbered(after, g.game.moves[ply + 1].move);
                goes = (mover == chess::Color::WHITE
                            ? trf("The game goes on with {}; Black answers {}.", numbered(before, game), reply)
                            : trf("The game goes on with {}; White answers {}.", numbered(before, game), reply));
            }
            if (!goes.empty()) wrapped(goes, true);
        }
        ImGui::PopTextWrapPos();
        endTinted();
    };
    switch (g.phase) {
        case GuessPhase::Asking:
        case GuessPhase::Checking: {
            if (!g.guesses.empty() && !g.second) {
                verdict(g.guesses.back(), true);
                ImGui::Dummy(ImVec2(0, px(4)));
            }
            const auto before = boardAt(g.game, g.chess960, g.ply);
            beginTinted("##guess_question", ui::CARD_BD);
            ImGui::PushTextWrapPos();
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.2f);
            ImGui::TextUnformatted((g.second ? trf("A second try: move {}", before.fullMoveNumber())
                                    : g.side == chess::Color::WHITE
                                        ? trf("Your move, White: move {}", before.fullMoveNumber())
                                        : trf("Your move, Black: move {}", before.fullMoveNumber()))
                                       .c_str());
            ImGui::PopFont();
            if (const auto notice = engineNotice()) {
                drawNotice(*notice, "guess_engine_error");  // no button: nothing here starts it again
            } else if (g.phase == GuessPhase::Checking) {
                wrapped(trf("{}: {} weighs it against the game's move…", numbered(before, g.guess), g.engine_name));
            } else {
                if (g.asking_theory)
                    wrapped(TR("A move of theory in your databases: guess it for nothing, it is not counted."), true);
                else if (g.second && moveOn(before, g.guesses.back().guess) != chess::Move::NO_MOVE)
                    wrapped(trf("Another move than {}: its points less one, {} at most.",
                                numbered(before, moveOn(before, g.guesses.back().guess)),
                                pointsText(secondTryMost(g.hinted))),
                            true);
                wrapped(TR("Guess the move played in the game. Play on the board, or type it and press Enter."), true);
                app_.drawMoveField();
            }
            if (g.phase == GuessPhase::Asking && !g.asking_theory) {
                if (ui::hintButton(g.ladder, g.before_lines.has_value(),
                                   TR("The first step comes with the engine's search of the position, a second at "
                                      "most: Alt+H gives it then."),
                                   "##guess_hint"))
                    guessHint();
                ui::sameLineOrWrap(TR("Pause · analyse · P"));
            }
            if (g.phase == GuessPhase::Asking) {
                if (ImGui::Button(TR("Pause · analyse · P"))) togglePause();
                tip(
                    TR("The analysis and the engine open on the position, the game's next moves still hidden; your "
                       "moves of analysis do not change the game. The time of the pause is not counted."));
                ui::sameLineOrWrap(TR("Stop · Esc"));
            }
            if (ImGui::Button(TR("Stop · Esc"))) finishGuess(true);
            if (guess_ && guess_->phase == GuessPhase::Asking && !g.asking_theory && g.ladder.open()) {
                const ui::TopicRegion hints(guide::topics::Hints);
                ui::hintSteps(g.ladder, trf("A point a step off this move's points: {} at most now.",
                                            g.second ? secondTryMost(g.hinted) : std::max(0, 3 - g.hinted)));
            }
            ImGui::PopTextWrapPos();
            endTinted();
            break;
        }
        case GuessPhase::Offered: {
            // A guess worth 0 or 1 (#210): why, a second try or the game's move.
            const auto& r     = g.guesses.back();
            const auto before = boardAt(g.game, g.chess960, r.ply);
            const auto guess  = moveOn(before, r.guess);
            const auto mover  = before.sideToMove();
            beginTinted("##guess_offered", ui::WARN);
            ImGui::PushTextWrapPos();
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
            ImGui::TextUnformatted(trf("Move {} · you: {}?", before.fullMoveNumber(), numbered(before, guess)).c_str());
            ImGui::PopFont();
            ImGui::SameLine(0, px(8));
            ImGui::TextDisabled("%s",
                                fmt::format("{} · {}", pointsText(r.points), white(r.guess_pawns, mover)).c_str());
            if (!r.line.empty()) {
                const auto why =
                    refutationText(before, guess, r.line, r.game_cp, r.guess_cp, white(r.guess_pawns, mover));
                if (!why.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
                    wrapped(trf("Why: {}", why));
                    ImGui::PopStyleColor();
                }
            } else {
                wrapped(r.raw == 1 ? TR("Playable, but the game's move is better by the engine.")
                                   : TR("Worse than the game's move by the engine."),
                        true);
            }
            if (primaryButton(trf("A second try · Enter ({} at most)", pointsText(secondTryMost(g.hinted))).c_str()))
                secondTry();
            tip(TR("Another move: it replaces this guess, its points less one."));
            ui::sameLineOrWrap(TR("Show the move · Space"));
            if (guess_ && guess_->phase == GuessPhase::Offered && ImGui::Button(TR("Show the move · Space")))
                revealMove();
            if (guess_ && guess_->phase == GuessPhase::Offered) {
                ui::sameLineOrWrap(g.ladder.buttonLabel().c_str());
                if (ui::hintButton(g.ladder, true, {}, "##guess_hint")) guessHint();
                ui::sameLineOrWrap(TR("Pause · analyse · P"));
                if (ImGui::Button(TR("Pause · analyse · P"))) togglePause();
                if (g.ladder.open()) {
                    const ui::TopicRegion hints(guide::topics::Hints);
                    ui::hintSteps(g.ladder, trf("A point a step off the second try's points: {} at most now.",
                                                secondTryMost(g.hinted)));
                }
            }
            ImGui::PopTextWrapPos();
            endTinted();
            break;
        }
        case GuessPhase::Shown: {
            verdict(g.guesses.back(), false);
            // The mouse on the score holds it.
            g.hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem |
                                             ImGuiHoveredFlags_AllowWhenBlockedByPopup);
            if (primaryButton(TR("Next"))) {
                guessAdvance();
                break;
            }
            ImGui::SameLine(0, px(8));
            const int advance = app_.trainingSettings().advance_ms;
            ImGui::TextDisabled("%s", advance > 0
                                          ? trf("Enter, or on its own after {} s", (advance + 1500) / 1000.0).c_str()
                                          : TR("Enter"));
            break;
        }
        default:
            break;
    }
    if (!guess_ || guess_->phase == GuessPhase::End) return;
    drawGuessRows();
}

void GuessPage::drawGuessRows() {
    auto& g = *guess_;
    const auto scale =
        TR("As the game: 3 points · as good by the engine (within 0.2 pawn): 2 · playable (within 0.5): 1 · else 0. A "
           "guess worth 0 or 1 offers a second try, a point less; a hint costs a point a step; the moves of theory are "
           "not counted. The analysis engine, one thread, a second a search. The game is not changed.");
    if (g.guesses.empty()) {
        ImGui::Dummy(ImVec2(0, px(4)));
        wrapped(scale, true);
        return;
    }
    // Each guess and its points, the last eight: the move, yours, the points and what they were.
    ImGui::Dummy(ImVec2(0, px(6)));
    ui::beginCard("##guess_list");
    if (ImGui::BeginTable("##guess_rows", 3, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("move", ImGuiTableColumnFlags_WidthFixed, px(80));
        ImGui::TableSetupColumn("you", ImGuiTableColumnFlags_WidthFixed, px(150));
        ImGui::TableSetupColumn("points", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", TR("Move"));
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", TR("You"));
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", TR("Points"));
        const std::size_t first = g.guesses.size() > 8 ? g.guesses.size() - 8 : 0;
        for (std::size_t i = first; i < g.guesses.size(); ++i) {
            const auto& r     = g.guesses[i];
            const auto before = boardAt(g.game, g.chess960, r.ply);
            const auto game   = moveOn(before, r.game);
            const auto guess  = moveOn(before, r.guess);
            if (game == chess::Move::NO_MOVE || guess == chess::Move::NO_MOVE) continue;
            // A second try offered: the game's move not shown yet.
            const bool hidden = r.offered || (g.second && i + 1 == g.guesses.size() && g.phase != GuessPhase::Shown);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(hidden ? trf("Move {}", before.fullMoveNumber()).c_str()
                                          : numbered(before, game).c_str());
            ImGui::TableNextColumn();
            std::string you;
            if (r.second) {
                const auto first_move = moveOn(before, r.first);
                you                   = first_move == chess::Move::NO_MOVE
                                            ? numbered(before, guess)
                                            : trf("{}, then {}", localSan(chess::uci::moveToSan(before, first_move)),
                                                  localSan(chess::uci::moveToSan(before, guess)));
            } else if (r.same) {
                you = numbered(before, guess);
            } else {
                you = numbered(before, guess) + (r.offered ? "?" : "");
            }
            if (r.theory && r.same) you = TR("as the game");
            ImGui::TextUnformatted(you.c_str());
            ImGui::TableNextColumn();
            std::string what;
            bool accent = false;
            if (r.theory) {
                what   = TR("theory (in your databases): not counted");
                accent = true;
            } else {
                what = std::to_string(r.points);
                if (r.offered)
                    what += " · " + std::string(TR("a second try possible"));
                else if (r.second)
                    what += " · " + std::string(TR("at the second try"));
                else if (r.revealed)
                    what += " · " + std::string(TR("shown"));
                else if (r.same)
                    what += " · " + std::string(TR("as the game"));
                else if (r.raw == 2)
                    what += " · " + std::string(TR("as good"));
                else if (r.raw == 1)
                    what += " · " + std::string(TR("playable"));
                if (r.hints > 0) what += " · " + trn("{} hint", "{} hints", static_cast<uint64_t>(r.hints), r.hints);
            }
            if (accent) ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
            ImGui::TextUnformatted(what.c_str());
            if (accent) ImGui::PopStyleColor();
            if (!r.theory && r.tactical && r.points >= 2 && !hidden) {
                ImGui::SameLine(0, px(4));
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                                   (std::string("· ") + TR("tactical move found")).c_str());
            }
        }
        ImGui::EndTable();
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(scale, true);
}

void GuessPage::drawGuessPause() {
    // The pause (#210): the analysis open on the position, the guessing waiting; the Board's tabs under it.
    beginTinted("##guess_pause", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
    ImGui::TextUnformatted(TR("Paused"));
    ImGui::PopFont();
    wrapped(
        TR("The analysis and the engine are open on the position; the game's next moves stay hidden, and your moves "
           "of analysis do not change the game. The time of the pause is not counted."));
    if (primaryButton(TR("Back to the guessing · P"))) togglePause();
    tip(TR("Escape too: the board back at the question."));
    ImGui::PopTextWrapPos();
    endTinted();
    ImGui::Dummy(ImVec2(0, px(4)));
    app_.drawBoardTabs();
}

void GuessPage::drawGuessEnd() {
    auto& g = *guess_;
    const auto tally = tallyGuesses(g.guesses, g.theory_passed);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.35f);
    if (tally.max == 0) {
        ui::inlineIcon(ui::Icon::Check, ui::GOOD);
        ImGui::SameLine();
        ImGui::TextUnformatted(g.stopped ? TR("Stopped before the first guess") : TR("No move to guess"));
    } else {
        // The percent and its word (#210), the scale under the mouse.
        ImGui::TextUnformatted(guessGradeText(tally.points, tally.max).c_str());
    }
    ImGui::PopFont();
    if (tally.max > 0) {
        tip(guessGradeScale());
        ImGui::PushTextWrapPos();
        wrapped(trf("{} points of {} in {} moves guessed · {} as the game · {:.2f} pawn lost a move on average · {}",
                    tally.points, tally.max, tally.moves, tally.same, tally.loss, ui::formatDuration(g.took)));
        // What the game counted: the tactical moves found, the losing mistakes, the second tries, the hints, theory.
        std::vector<std::string> counts;
        counts.push_back(trf("tactical moves found: {} of {}", tally.tactics_found, tally.tactics));
        counts.push_back(trf("losing mistakes: {}", tally.losing));
        counts.push_back(trn("second tries: {}, {} succeeded", "second tries: {}, {} succeeded",
                             static_cast<uint64_t>(tally.seconds), tally.seconds, tally.seconds_good));
        counts.push_back(trf("hints: {}", tally.hints));
        if (tally.theory > 0)
            counts.push_back(trn("theory: {} move, not counted", "theory: {} moves, not counted",
                                 static_cast<uint64_t>(tally.theory), tally.theory));
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        for (std::size_t i = 0; i < counts.size(); ++i) {
            if (i > 0) ui::sameLineOrWrap(counts[i].c_str());
            ImGui::TextUnformatted(counts[i].c_str());
            if (i == 0)
                tip(
                    TR("A tactical move: the game's move is the only good one, the engine's next best 1.5 pawns "
                       "worse or more, and neither a recapture nor an escape from check with three moves or fewer; "
                       "found when your guess scored 2 or 3."));
            if (i == 1)
                tip(
                    TR("A guess that loses 2 pawns or more against the game's move, or turns a win into a draw or a "
                       "draw into a loss."));
        }
        ImGui::PopStyleColor();
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::beginCard("##guess_grade");
        ImGui::PushTextWrapPos();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("The grade"));
        ImGui::PopFont();
        wrapped(guessGradeScale(), true);
        ImGui::PopTextWrapPos();
        ui::endCard();
        // The moves that cost the most, a second try's first guess among them: a click shows their position.
        const auto costly = costlyGuesses(g.guesses, 5);
        if (!costly.empty()) {
            ImGui::Dummy(ImVec2(0, px(6)));
            ImGui::TextUnformatted(TR("The moves that cost you most"));
            ImGui::SameLine();
            ImGui::TextDisabled("%s", TR("· a click shows the position"));
            ui::beginCard("##guess_costly");
            for (const auto& c : costly) {
                const auto i      = c.guess;
                const auto& r     = g.guesses[i];
                const auto before = boardAt(g.game, g.chess960, r.ply);
                const auto guess  = moveOn(before, c.first ? r.first : r.guess);
                const auto game   = moveOn(before, r.game);
                if (guess == chess::Move::NO_MOVE || game == chess::Move::NO_MOVE) continue;
                const auto label =
                    c.first ? trf("you: {} (first try) · the game: {}", numbered(before, guess), numbered(before, game))
                            : trf("you: {} · the game: {}", numbered(before, guess), numbered(before, game));
                const auto said = fmt::format("{:+.2f}", -c.loss);
                ImGui::PushID(static_cast<int>(2 * i + (c.first ? 1 : 0)));
                if (ImGui::Selectable(label.c_str(), g.shown_guess == static_cast<int>(i))) {
                    g.shown_guess = static_cast<int>(i);
                    app_.showSessionPly(r.ply);
                }
                ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(10),
                                         ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(said.c_str()).x));
                ImGui::TextDisabled("%s", said.c_str());
                ImGui::PopID();
            }
            ui::endCard();
        }
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    if (primaryButton(TR("Back to the Training page"))) return closeGuess(true);
    ImGui::SameLine();
    if (ImGui::Button(TR("Another game"))) {
        closeGuess(true);
        (void)startGuessRandom();
        return;
    }
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", TR("Enter: back"));
    ImGui::Dummy(ImVec2(0, px(4)));
    wrapped(TR("The whole game is on the board: ← and → go through it. The games guessed are kept in the profile, with "
               "these counts; the Training page shows the last one's percent and word."),
            true);
}

}  // namespace fcg
