// The Board page: a game or a position, from a tournament, a PGN file or the clipboard, analysed by an engine of the
// library. Key A on every board opens its position here.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <random>
#include <sstream>

#include <SDL3/SDL.h>

#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner
#include <implot.h>

#include <fmt/include/fmt/format.h>

#include <matchmaking/syzygy.hpp>
#include <study/comment_links.hpp>
#include <study/course.hpp>
#include <study/nags.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/scid.hpp>
#include <tour/chess_text.hpp>

#include <study/game_marks.hpp>

#include "analysis_projects_page.hpp"
#include "app.hpp"
#include "assistant_notes.hpp"
#include "board_overlays.hpp"
#include "board_text.hpp"
#include "board_tournament.hpp"
#include "board_variant.hpp"
#include "collections_page.hpp"
#include "console.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "lichess_arenas_page.hpp"
#include "notation_view.hpp"
#include "piece_letters.hpp"
#include "review_bridge.hpp"
#include "review_stats.hpp"
#include "run.hpp"
#include "sound.hpp"
#include "storage.hpp"
#include "ui.hpp"
#include "voice_pack.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

// The nodes of the Chess space's review in each position (#61): "320,000 nodes per position".
std::string reviewNodesText(uint64_t nodes) {
    return trn("{} node per position", "{} nodes per position", nodes, ui::exactCount(nodes));
}

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The ids of the notation's comments, above those of its moves ((line + 1) * 100000 + ply).
constexpr int kCommentIds = 1 << 30;
constexpr int kLinkIds    = kCommentIds + (1 << 29);  // the links of the comments (#185)
// Past the moves waiting of a score sheet (PENDING_IDS): a comment's language pills, then the comment editor's tabs
// and its "+ a language" (#190).
constexpr int kLangPillIds = PENDING_IDS + (1 << 27);
constexpr int kTabIds      = kLangPillIds + (1 << 26);
constexpr int kAddLangId   = kTabIds + 4096;

// A code as a pill writes it: "FR", "PT-BR".
std::string pillCode(const std::string& code) {
    std::string out = code;
    for (auto& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

// Whether the side to move has one to play: neither mate nor stalemate.
bool hasMoves(const chess::Board& board) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    return !moves.empty();
}

// The best line's first move strong, the others lighter.
ImU32 arrowColour(int rank) {
    static constexpr int alpha[] = {215, 130, 95, 75};
    return IM_COL32(30, 110, 200, alpha[std::min(rank, 3)]);
}

// "+0.42", "#5", "#-3", from White's point of view, with ≥ or ≤ for a bound.
std::string whiteScoreText(const AnalysisLine& line, chess::Color stm) {
    if (!line.score) return "";
    auto text = ui::formatScore(whiteScore(*line.score, stm));
    // A lower bound of the side to move is a lower bound for White when White moves.
    const bool white = stm == chess::Color::WHITE;
    if (line.lowerbound) text = (white ? "≥" : "≤") + text;
    if (line.upperbound) text = (white ? "≤" : "≥") + text;
    return text;
}

// The eval bar's share for White, from a score of the side to move.
float barFraction(const fastchess::Score& score, chess::Color stm) {
    const auto white = whiteScore(score, stm);
    if (white.type == fastchess::ScoreType::MATE) return evalBarFraction(0, true, white.value >= 0 ? 1 : -1);
    return evalBarFraction(static_cast<int>(white.value), false, 0);
}

ImU32 judgementBadgeColour(Judgement judgement) {
    switch (judgement) {
        case Judgement::Inaccuracy:
            return IM_COL32(212, 169, 21, 255);
        case Judgement::Mistake:
            return IM_COL32(226, 116, 31, 255);
        default:
            return IM_COL32(200, 45, 40, 255);
    }
}

ImU32 judgementColour(Judgement judgement) {
    switch (judgement) {
        case Judgement::Inaccuracy:
            return IM_COL32(200, 160, 0, 255);
        case Judgement::Mistake:
            return ui::WARN;
        default:
            return ui::BAD;
    }
}

// The colour of each analysis on the graph and the board: the judging one in the text's, the others apart.
ImU32 analysisColour(std::size_t index) {
    if (index == 0) return ImGui::GetColorU32(ImGuiCol_Text);
    const bool light          = ui::currentTheme() == ui::Theme::Light;
    static const ImU32 lit[]  = {IM_COL32(138, 79, 214, 255), IM_COL32(0, 140, 128, 255), IM_COL32(205, 45, 125, 255),
                                 IM_COL32(120, 120, 0, 255), IM_COL32(150, 90, 40, 255)};
    static const ImU32 dark[] = {IM_COL32(180, 140, 255, 255), IM_COL32(80, 205, 190, 255),
                                 IM_COL32(245, 120, 185, 255), IM_COL32(205, 205, 90, 255),
                                 IM_COL32(215, 160, 110, 255)};
    return (light ? lit : dark)[(index - 1) % 5];
}

// A player's colour: a white or a black disc, whatever the theme.
void playerDot(ImDrawList* dl, ImVec2 c, float r, chess::Color side) {
    // In the dark theme, Black's disc a little lighter than the page, or it would read as an empty ring.
    const bool white = side == chess::Color::WHITE, dark = ui::currentTheme() == ui::Theme::Dark;
    const ImU32 fill = white  ? IM_COL32(246, 247, 249, 255)
                       : dark ? IM_COL32(62, 67, 77, 255)
                              : IM_COL32(24, 26, 31, 255);
    const ImU32 edge = white ? (dark ? IM_COL32(246, 247, 249, 255) : IM_COL32(70, 76, 88, 255))
                             : (dark ? IM_COL32(120, 127, 140, 255) : IM_COL32(24, 26, 31, 255));
    dl->AddCircleFilled(c, r, fill);
    dl->AddCircle(c, r, edge, 0, px(1.5f));
}

// chess::Board has virtual functions but no virtual destructor, which clang warns about when an optional destroys
// one; a final class of it is destroyed knowing its type.
struct LineBoard final : chess::Board {
    explicit LineBoard(const chess::Board& board) : chess::Board(board) {}
};

// `text` cut to `room` pixels, an ellipsis at its end when it was longer, never inside a character.
std::string fittedText(std::string text, float room) {
    if (ImGui::CalcTextSize(text.c_str()).x <= room) return text;
    while (!text.empty() && ImGui::CalcTextSize((text + "…").c_str()).x > room) {
        while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) text.pop_back();
        if (!text.empty()) text.pop_back();
    }
    return text + "…";
}

}  // namespace

i18n::Language notationLanguage() {
    const auto& letters = appearance::current().letters;
    if (!letters.empty())
        for (const auto& l : i18n::languages())
            if (letters == l.code) return l.language;
    return i18n::language();
}

std::string localSan(std::string san) { return sanIn(san, notationLanguage()); }

std::string localLine(const std::string& line) {
    // Each move of "12.Nf3 Nc6 13.Be2", its number kept.
    std::string out, word;
    const auto flush = [&] {
        if (word.empty()) return;
        const auto dot = word.find_last_of('.');
        out += dot == std::string::npos ? localSan(word) : word.substr(0, dot + 1) + localSan(word.substr(dot + 1));
        word.clear();
    };
    for (const char c : line) {
        if (c == ' ') {
            flush();
            out += ' ';
        } else {
            word += c;
        }
    }
    flush();
    return out;
}

void App::loadBoardSettings() {
    if (board_.settings_loaded) return;
    board_.settings_loaded = true;
    if (const auto j = readJson<nlohmann::json>(storage_.root() / "board.json")) {
        try {
            board_.settings = j->get<BoardSettings>();
        } catch (...) {
        }
    }
}

void App::saveBoardSettings() { (void)writeJson(storage_.root() / "board.json", board_.settings); }

bool App::boardKey() {
    if (board_key_taken_) return false;
    // In the Chess space, the key given to the analysis (#226): Alt+A at first.
    if (chessBoard()) {
        if (ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) || !keys::pressed("analyse")) return false;
        board_key_taken_ = true;
        return true;
    }
    const auto& io = ImGui::GetIO();
    // A, or Alt+A in the Chess space, where A begins a move.
    if (io.WantTextInput || io.KeyCtrl || io.KeySuper || io.KeyAlt != chessBoard()) return false;
    if (ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) return false;
    if (!ImGui::IsKeyPressed(ImGuiKey_A, false)) return false;
    board_key_taken_ = true;
    return true;
}

std::string App::boardFen() {
    // A variant's position as Lichess writes it (#215): its reserve, its checks given.
    if (board_.variantGame()) return boardPosition(board_.game, board_.variant, board_.ply).fen();
    return boardAt(board_.game, board_.chess960, board_.ply).getFen();
}

int App::tournamentThreads() const {
    int threads = 0;
    for (const auto& r : runs_) {
        const auto* t = r.run->tournament();
        if (!r.run->running() || !t) continue;
        // A tournament in a process of its own tells what its games in flight take.
        if (r.run->remote()) {
            threads += r.run->inFlight().threads;
            continue;
        }
        // The two engines of a game take turns: the larger of their thread counts, for each game played.
        int per_game = 1;
        for (const auto& p : t->spec().participants) per_game = std::max(per_game, configThreads(p.engine));
        threads += r.run->runningGames() * per_game;
    }
    return threads;
}

void App::openOnBoard(ReplayGame game, int ply, bool chess960, std::string title, bool analyse,
                      study::Variant variant) {
    leaveBoardSession();  // another game on the board: a training session ends there, its answers kept (#76, #80–#82)
    rememberBoardGame();  // its changes and undo history go with it
    // The questions were about the game left: those still being answered stop at their next request, out of sight;
    // so do the comments being written, which go nowhere.
    leaveQuestions();
    if (comment_job_) *comment_job_->cancel = true;
    ++board_game_serial_;
    board_broadcast_.reset();  // another game: the broadcast's, if it is one, is followed again by its caller
    leaveTvBoard();            // and Lichess TV's (#86)
    board_origin_.reset();
    board_.undo.clear();
    board_.redo.clear();
    board_.start_notes = {};
    board_.comment_edit.reset();
    question_edit_.reset();  // a question being written was about the game left (#130)
    board_.changes = {};
    board_.sent.reset();  // another game's chapter, if it was sent (#79)
    board_.since_sent = {};
    board_.toast.clear();  // what it said was about the game left
    board_.toast_time = -100;
    if (page_ != Page::Board) {
        board_back_ = BoardBack{page_, page_ == Page::Tournament ? std::optional<Tab>(shown_tab_) : std::nullopt};
    }
    board_.variant = boardVariant(chess960, variant);
    if (game.start_fen.empty())
        game.start_fen = board_.variantGame() ? std::string(study::variantStartFen(board_.variant))
                                              : std::string(chess::constants::STARTPOS);
    board_.game     = std::move(game);
    board_.tree     = GameTree{board_.game, {}};
    board_.line     = -1;
    board_.chess960 = chess960;
    board_.title    = std::move(title);
    board_.ply      = std::clamp(ply, 0, static_cast<int>(board_.game.moves.size()));
    board_.followed = -1;
    board_.selected.reset();
    board_.selected_drop.reset();
    board_.promotion.reset();
    board_.message.clear();
    board_.new_game = true;
    board_.watching = false;
    if (online_game_) online_game_->shown = false;  // a game on Lichess goes on meanwhile (#84)
    leaveBotBoard();                                // and the Lichess bot's (#85)
    page_ = Page::Board;
    // A variant's game (#215): the engines of chess's analysis stop, its free board, its editor and the games
    // between engines from here close, as do the panels of chess's in place of the tabs.
    if (board_.variantGame()) {
        if (board_.analysing) setBoardAnalysis(false);
        board_.threat_on = false;
        board_.free_board.reset();
        board_.editor.reset();
        if (!(board_.match && board_.match_state.running)) board_.play_open = false;
        board_.all_moves.reset();
        board_.holds.clear();
        alike_open_ = fast_open_ = problem_open_ = false;
        return;
    }
    if (analyse) setBoardAnalysis(true);
}

void App::openBoardPgnDialog() {
    page_ = Page::Board;
    dialogs_.openFile(Dialogs::Purpose::BoardPgn, {{"PGN", "pgn"}}, storage_.runsDir().string());
}

void App::newBoardGame() { openPositionOnBoard(std::string(chess::constants::STARTPOS), false, {}, false); }

void App::openPositionOnBoard(const std::string& fen, bool chess960, std::string title, bool analyse,
                              study::Variant variant) {
    ReplayGame game;
    game.start_fen = fen;
    // A variant's position (#215): a game of it from there, its Variant and FEN tags written when it is saved.
    if (study::lichessVariant(variant)) {
        game.headers.emplace_back("Variant", std::string(study::variantName(variant)));
        if (fen != study::variantStartFen(variant)) {
            game.headers.emplace_back("SetUp", "1");
            game.headers.emplace_back("FEN", fen);
        }
    }
    openOnBoard(std::move(game), 0, chess960, std::move(title), analyse, variant);
}

void App::analyseLiveGame(int slot) {
    if (slot < 0 || slot >= static_cast<int>(slot_views_.size())) return;
    const auto& st = slot_views_[static_cast<std::size_t>(slot)].state;
    if (!st.has_game) return;
    const auto* t = run_->tournament();
    auto game     = replayOfSlot(st);
    if (t) game.headers.emplace_back("Event", t->spec().name);
    const bool chess960 = t && t->spec().conditions.variant == fastchess::VariantType::FRC;
    // At the position the board shows: an earlier one when it was stepped back.
    const int ply = slot_views_[static_cast<std::size_t>(slot)].nav.shown(static_cast<int>(game.moves.size()));
    auto title    = fmt::format("{} – {}", st.white, st.black);
    if (t) title += " · " + t->spec().name;
    title += " · " + trf("game {}", st.game_id);
    openOnBoard(std::move(game), ply, chess960, std::move(title), true);
}

void App::analyseReplay() {
    if (!replay_ || selected_game_ < 0 || selected_game_ >= static_cast<int>(games_.size())) return;
    const auto* t       = run_->tournament();
    const bool chess960 = t && t->spec().conditions.variant == fastchess::VariantType::FRC;
    auto title          = fmt::format("{} – {}", replay_->header("White"), replay_->header("Black"));
    if (t) title += " · " + t->spec().name;
    title += " · " + trf("game {}", games_[static_cast<std::size_t>(selected_game_)].game_id);
    openOnBoard(*replay_, replay_ply_, chess960, std::move(title), true);
}

void App::setBoardAnalysis(bool on) {
    loadBoardSettings();
    if (!on) {
        board_.analysing = false;
        board_.analyser->halt();
        return;
    }
    if (board_.variantGame()) return setVariantAnalysis(true);  // by an engine that knows the variant (#215)
    if (aidsLocked()) {  // fair play (#48)
        board_.message       = TR("Locked while one of your games is played on Lichess.");
        board_.message_error = false;
        return;
    }
    if (engineGameHidesAids()) {  // a game against an engine (#83)
        boardToast(engineGameHiddenText());
        return;
    }
    auto& s = board_.settings.analysis;
    // The engine chosen, or the first that works.
    const EngineEntry* engine = nullptr;
    for (const auto& e : engines_) {
        if (e.name == s.engine) engine = &e;
    }
    if (!engine) {
        for (const auto& e : engines_) {
            if (!e.inactive && engineWorks(e)) {
                engine = &e;
                break;
            }
        }
    }
    if (!engine && !engines_.empty()) engine = &engines_.front();
    if (!engine) {
        board_.message         = TR("No engine to analyse yet.");
        board_.message_error   = false;
        board_message_fix_for_ = board_.message;  // with Choose an engine… (#141)
        return;
    }
    if (s.engine != engine->name) {
        s.engine = engine->name;
        saveBoardSettings();
    }
    if (!board_.analyser->active() || board_.analyser->engine() != engine->name) {
        board_.analyser->start(*engine, firstEngineSettings());
        board_.new_game = true;
    }
    // The engines beside it that failed try again (#78).
    for (auto& a : board_.side)
        if (a && a->state() == Analyser::State::Failed) a->stop();
    board_.analysing = true;
}

std::optional<AnalysisPosition> App::threatPosition() const {
    const auto& b = board_;
    if (b.variantGame()) return std::nullopt;  // a variant's game (#215): no chess::Board of it
    auto board    = boardAt(b.game, b.chess960, b.ply);
    if (board.inCheck() || board.isGameOver().second != chess::GameResult::NONE) return std::nullopt;
    board.makeNullMove();
    return AnalysisPosition{board.getFen(), {}, b.chess960};
}

void App::setBoardThreat(bool on) {
    auto& b = board_;
    if (!on) {
        b.threat_on = false;
        b.threat.halt();
        return;
    }
    if (variantRefuses(VariantOff::Analysis)) return;  // a variant's game (#215)
    const auto* engine = analysisEngine();
    if (!engine) {
        b.message              = TR("No engine to analyse yet.");
        b.message_error        = false;
        board_message_fix_for_ = b.message;  // with Choose an engine… (#141)
        return;
    }
    if (aidsLocked()) {  // fair play (#48)
        b.message       = TR("Locked while one of your games is played on Lichess.");
        b.message_error = false;
        return;
    }
    if (engineGameHidesAids()) {  // a game against an engine (#83)
        boardToast(engineGameHiddenText());
        return;
    }
    if (!b.threat.active() || b.threat.engine() != engine->name) b.threat.start(*engine, threatSettings());
    b.threat_on = true;
}

AnalysisSettings App::firstEngineSettings() const {
    auto s = board_.settings.analysis;
    if (!chessBoard()) {
        s.threads = std::max(1, s.threads);
        return s;
    }
    // In the study Board, its share of the analysis's threads, beside the others (#78).
    if (const auto threads = sideThreads(); !threads.empty()) s.threads = threads.front();
    return s;
}

AnalysisSettings App::threatSettings() const {
    auto one    = firstEngineSettings();
    one.multipv = 1;
    return one;
}

void App::unloadBoardEngines() {
    auto& b     = board_;
    b.analysing = false;
    b.threat_on = false;
    b.analyser->stop();
    for (auto& a : b.side)
        if (a) a->stop();
    b.threat.stop();
}

void App::pollBoard() {
    board_key_taken_ = false;
    board_.analyser->poll();
    for (auto& a : board_.side)
        if (a) a->poll();
    board_.threat.poll();
    if (board_.new_game) board_.side_new_game = true;
    // Fair play (#48): no engine on a locked position; while a live game lasts, none on any, the assistant's work
    // stopped too (a review's passes done are kept, for later).
    if (aidsLocked()) {
        if (board_.analysing || board_.threat_on) {
            board_.message       = TR("Locked while one of your games is played on Lichess.");
            board_.message_error = false;
        }
        if (board_.analysing) setBoardAnalysis(false);
        board_.threat_on = false;
    }
    if (engineGameHidesAids()) {  // a game against an engine, its aids hidden until its end (#83)
        if (board_.analysing) setBoardAnalysis(false);
        board_.threat_on = false;
    }
    // A variant's game (#215): analysed only by an engine that knows the variant, told it; its positions are never a
    // chess::Board's, and chess's other engines wait.
    if (board_.variantGame()) {
        pollVariantAnalysis();
        pollBoardPgn();
        pollBoardGames();
        pollGameReview();
        pollGameQueues();
        pollMoveQuality();
        return;
    }
    if (board_.reviewing() &&
        (liveGameOn() || correspondencePly(board_.review_game, board_.review_chess960, INT32_MAX) >= 0))
        cancelGameReview();
    if (liveGameOn() && comment_job_ && comment_job_->cancel) *comment_job_->cancel = true;
    if (liveGameOn() && story_job_) *story_job_->cancel = true;  // fair play (#48): the story waits too
    if (board_.threat_on && board_.threat.state() == Analyser::State::Failed) board_.threat_on = false;
    if (board_.threat_on && page_ == Page::Board && !board_.editor && !trainingHidesAids()) {
        board_.threat.update(threatSettings());
        if (const auto position = threatPosition())
            board_.threat.analyse(*position);
        else
            board_.threat.halt();
    } else if (board_.threat.state() == Analyser::State::Searching) {
        board_.threat.halt();
    }
    pollBoardPgn();
    pollBoardGames();
    // The first engine failing ends the analysis, unless others search beside it (#78): its card says why.
    if (board_.analysing && board_.analyser->state() == Analyser::State::Failed &&
        !(chessBoard() && analysisEngines(board_.settings).size() > 1))
        board_.analysing = false;
    // A game analysed in passes runs on its own thread; the board's analysis (A) pauses it.
    auto& b = board_;
    pollGameReview();
    pollGameDifficulty();
    pollGameQueues();   // the queues of games (#199)
    pollMoveQuality();  // the analysis behind "Their moves" (#175)
    // The analysis follows the board while the page is shown, and waits meanwhile.
    // A question of the repertoire's training hides the engines: they wait for the answer (#76).
    const bool shown    = b.analysing && page_ == Page::Board && !b.editor && !trainingHidesAids();
    const auto position = analysisPosition(b.game, b.chess960, b.ply);
    takeAllMoves(position);  // before the engines are told again what to search: its search ended (#198)
    // Mate or stalemate on the board, where a tournament's game opens: nothing to search there. An engine kept on
    // another position goes on (#198).
    const bool over = shown && !hasMoves(boardAt(b.game, b.chess960, b.ply)) &&
                      engineTarget(b.settings.analysis.engine, position) == position;
    if (shown && !over) {
        if (!(b.analyser->position() == position)) b.review_offered = 0;
        // Where it searches: the position shown, or the one it is kept on, its moves left out (#198).
        const auto& first = b.settings.analysis.engine;
        const auto target = engineTarget(first, position);
        // Its threads as the Board has them: the analysis's, or its share beside the others (#78).
        if (b.analyser->active() && b.analyser->engine() == b.settings.analysis.engine)
            b.analyser->update(withAllMoves(first, target, firstEngineSettings()));
        b.analyser->analyse(target, engineLimit(first, target), b.new_game);
        b.new_game = false;
    } else if (b.analyser->state() == Analyser::State::Searching) {
        b.analyser->halt();
    }
    // The study Board's other engines search beside it (#78); elsewhere they wait, or end once out of the list.
    {
        const auto list    = analysisEngines(b.settings);
        const auto threads = sideThreads();
        std::vector<SideRun> runs;
        for (std::size_t i = 1; i < list.size(); ++i) {
            const auto& name  = list[i].engine;
            const auto target = engineTarget(name, position);
            runs.push_back({engineNamed(name),
                            withAllMoves(name, target, {name, threads[i], list[i].hash, list[i].multipv}), target,
                            engineLimit(name, target)});
        }
        const bool search = shown && chessBoard() && !aidsLocked();
        runSideBySide(b.side, runs, search, position, search && b.side_new_game);
        if (search) b.side_new_game = false;
    }
    if (!shown) return;
    // The analyses deep enough kept for the analysis projects and the Tree (#200), outside fair play's locks.
    if (chessBoard() && !aidsLocked() && !b.chess960) {
        const auto here = boardAt(b.game, b.chess960, b.ply);
        if (b.analyser->position() == position && b.analyser->whole() && !b.analyser->lines().empty())
            analysis_projects_->keep(here, b.analyser->engine(), b.analyser->lines().front());
        for (const auto& a : b.side)
            if (a && a->position() == position && a->whole() && !a->lines().empty())
                analysis_projects_->keep(here, a->engine(), a->lines().front());
    }
    if (chessBoard()) keepSideTrails(position);
    // A position of the game analysed in passes, searched for longer than its pass did: its value offered.
    const auto& a               = *b.analyser;
    BoardPage::ReviewTask* same = nullptr;
    for (auto& t : b.review_tasks)
        if (t.engine == a.engine()) same = &t;
    if (same && b.line < 0 && b.review_game_key == b.review_key && a.position() == position && a.whole() &&
        !a.lines().empty() && a.lines().front().score && !a.lines().front().pv.empty()) {
        const auto& line = a.lines().front();
        const auto ply   = static_cast<std::size_t>(b.ply);
        // Once a second at most, and when it went further than what the analysis has.
        if (ply < same->state.live.positions.size() &&
            static_cast<int64_t>(line.time_ms) > same->state.live.positions[ply].time_ms &&
            static_cast<int64_t>(line.time_ms) >= b.review_offered + 1000) {
            b.review_offered = static_cast<int64_t>(line.time_ms);
            PositionEval value;
            value.score   = line.score;
            value.best    = line.pv.front();
            value.depth   = static_cast<int>(line.depth);
            value.time_ms = static_cast<int64_t>(line.time_ms);
            value.wdl     = line.wdl;
            for (const auto& m : line.pv) value.pv += (value.pv.empty() ? "" : " ") + m;
            same->runner->offer(b.ply, std::move(value));
        }
    }
}

// ---------------------------------------------------------------------------
// A game analysed move by move

const EngineEntry* App::analysisEngine() {
    loadBoardSettings();
    auto& s = board_.settings.analysis;
    for (const auto& e : engines_) {
        if (e.name == s.engine) return &e;
    }
    for (const auto& e : engines_) {
        if (!e.inactive && engineWorks(e)) {
            s.engine = e.name;
            saveBoardSettings();
            return &e;
        }
    }
    if (!engines_.empty()) {
        s.engine = engines_.front().name;
        saveBoardSettings();
        return &engines_.front();
    }
    return nullptr;
}

ImU32 App::reviewColour(std::size_t index, const std::string& engine) const {
    // The study Board: an engine of the analysis side by side keeps its colour there (#78); the judge is the area.
    if (chessBoard() && index > 0) {
        const auto list = analysisEngines(board_.settings);
        for (std::size_t k = 0; k < list.size(); ++k)
            if (list[k].engine == engine) return sideColour(k);
    }
    return analysisColour(index);
}

void App::startReviewTask(const EngineEntry& engine, const std::vector<GameReview>& kept) {
    auto& b = board_;
    ReviewRunner::Setup setup;
    setup.engine     = engine;
    setup.settings   = b.settings.analysis;
    setup.game       = b.review_game;
    setup.chess960   = b.review_chess960;
    setup.ceiling_ms = b.settings.review_ceiling_ms;
    // The Chess space: Lichess's evaluations kept offline, deep enough, taken as they are (#58); each position searched
    // for a number of nodes from an empty hash, so that the same game gets the same review, by several engine
    // processes side by side (#61): as many as the analysis has threads, at least half the cores up to four, fewer
    // beside tournaments; the engine's second line where a move can be the only one (#63). The Engines space's review
    // does not change.
    if (chessBoard()) {
        setup.known        = reviewKnown();
        setup.reproducible = true;
        setup.processes    = reviewProcesses(std::max(1, b.settings.analysis.threads), topology_.physical,
                                             topology_.logical, tournamentCores());
        setup.second_line  = secondLines(b.review_game, b.review_chess960);
    }
    // Resumed after the passes this engine completed the same way, unless it went as far as asked: then again from the
    // start.
    for (const auto& r : kept) {
        const bool same_way = setup.reproducible ? r.passes > 0 && r.nodes == passNodes(r.passes - 1) : r.nodes == 0;
        if (r.engine == engine.name && r.passes > 0 && r.complete(b.review_game.moves.size()) &&
            r.passes < reviewPasses(setup.ceiling_ms) && same_way)
            setup.resume = r;
    }
    BoardPage::ReviewTask task;
    task.engine = engine.name;
    task.saved  = setup.resume.passes;
    task.runner = std::make_unique<ReviewRunner>();
    task.runner->start(std::move(setup));
    (void)task.runner->state(task.state, task.version);
    b.review_tasks.push_back(std::move(task));
}

void App::startGameReview() {
    auto& b = board_;
    if (b.reviewing() || b.tree.main.moves.empty() || (b.watching && b.match && b.match_state.running)) return;
    if (variantRefuses(VariantOff::Analysis)) return;  // a variant's game (#215)
    if (gameLocked()) {  // fair play (#48)
        b.message       = TR("Locked while one of your games is played on Lichess.");
        b.message_error = false;
        return;
    }
    if (engineGameHidesAids()) {  // a game against an engine, kept waiting for Resume (#83)
        boardToast(engineGameHiddenText());
        return;
    }
    // Every analysis the game has goes on; without one, the analysis engine's.
    const auto kept = loadReviews(storage_.root() / "analyses", b.tree.main);
    std::vector<const EngineEntry*> engines;
    for (const auto& r : kept) {
        const auto it =
            std::find_if(engines_.begin(), engines_.end(), [&](const auto& e) { return e.name == r.engine; });
        if (it != engines_.end()) engines.push_back(&*it);
    }
    if (engines.empty()) {
        const auto* engine = analysisEngine();
        if (!engine) {
            b.message              = TR("No engine to analyse yet.");
            b.message_error        = false;
            board_message_fix_for_ = b.message;  // with Choose an engine… (#141)
            return;
        }
        engines.push_back(engine);
    }
    b.review_game     = b.tree.main;
    b.review_chess960 = b.chess960;
    b.review_game_key = reviewKey(b.tree.main);
    for (const auto* e : engines) startReviewTask(*e, kept);
    b.message.clear();
}

void App::addReviewEngine(const std::string& name) {
    auto& b       = board_;
    const auto it = std::find_if(engines_.begin(), engines_.end(), [&](const auto& e) { return e.name == name; });
    if (it == engines_.end() || b.tree.main.moves.empty()) return;
    if (variantRefuses(VariantOff::Analysis)) return;  // a variant's game (#215)
    if (gameLocked()) {  // fair play (#48)
        b.message       = TR("Locked while one of your games is played on Lichess.");
        b.message_error = false;
        return;
    }
    // The analyses of another game end first, their passes kept.
    if (b.reviewing() && b.review_game_key != reviewKey(b.tree.main)) cancelGameReview();
    if (std::any_of(b.review_tasks.begin(), b.review_tasks.end(), [&](const auto& t) { return t.engine == name; }))
        return;
    const auto kept = loadReviews(storage_.root() / "analyses", b.tree.main);
    if (!b.reviewing()) {
        b.review_game     = b.tree.main;
        b.review_chess960 = b.chess960;
        b.review_game_key = reviewKey(b.tree.main);
        // The game's other analyses go on with it, so that they stay comparable.
        for (const auto& r : kept) {
            const auto e =
                std::find_if(engines_.begin(), engines_.end(), [&](const auto& x) { return x.name == r.engine; });
            if (e != engines_.end() && r.engine != name) startReviewTask(*e, kept);
        }
    }
    startReviewTask(*it, kept);
}

void App::judgeWith(const std::string& engine) {
    auto& b       = board_;
    auto kept     = loadReviews(storage_.root() / "analyses", b.tree.main);
    const auto it = std::find_if(kept.begin(), kept.end(), [&](const auto& r) { return r.engine == engine; });
    if (it == kept.end() || it == kept.begin()) return;
    std::rotate(kept.begin(), it, it + 1);
    (void)saveReviews(storage_.root() / "analyses", b.tree.main, kept);
    b.review_key.clear();
}

void App::removeReview(const std::string& engine) {
    auto& b = board_;
    if (b.review_game_key == reviewKey(b.tree.main)) {
        for (auto it = b.review_tasks.begin(); it != b.review_tasks.end(); ++it) {
            if (it->engine != engine) continue;
            it->runner->stop();
            b.review_tasks.erase(it);
            break;
        }
    }
    auto kept = loadReviews(storage_.root() / "analyses", b.tree.main);
    std::erase_if(kept, [&](const auto& r) { return r.engine == engine; });
    (void)saveReviews(storage_.root() / "analyses", b.tree.main, kept);
    b.review_key.clear();
}

void App::cancelGameReview() {
    auto& b = board_;
    for (auto& t : b.review_tasks) t.runner->stop();
    pollGameReview();  // their passes done kept
    b.review_tasks.clear();
}

void App::pollGameReview() {
    auto& b = board_;
    if (b.review_tasks.empty()) return;
    // Together pass by pass, so that their curves compare: none starts a pass before the others finished theirs; all
    // at once when the cores allow, else one after the other, the judging one first.
    int lowest = 1 << 20;
    for (const auto& t : b.review_tasks)
        if (t.state.running) lowest = std::min(lowest, t.state.pass);
    int needed = tournamentThreads();
    for (const auto& t : b.review_tasks) needed += t.state.running ? std::max(1, b.settings.analysis.threads) : 0;
    const bool one_at_a_time = b.review_tasks.size() > 1 && needed > std::max(1, topology_.logical);
    bool given               = false;
    for (auto& t : b.review_tasks) {
        auto& r = *t.runner;
        r.setFirst(b.review_game_key == b.review_key ? boardMainPly() : -1);
        r.setCeiling(b.settings.review_ceiling_ms);
        r.setPassLimit(lowest);
        bool paused = b.analysing;
        if (one_at_a_time && t.state.running) {
            if (t.state.pass == lowest && !given)
                given = true;
            else
                paused = true;
        }
        r.setPaused(paused);
        if (!r.state(t.state, t.version)) continue;
        // A pass completed: kept with the game, and read again if it is the game shown.
        if (t.state.settled.passes > t.saved) {
            (void)saveReview(storage_.root() / "analyses", b.review_game, t.state.settled);
            t.saved = t.state.settled.passes;
            if (b.review_key == b.review_game_key) b.review_key.clear();
        }
        if (!t.state.running && !t.state.error.empty()) {
            b.message       = t.state.error;
            b.message_error = true;
        }
    }
    std::erase_if(b.review_tasks, [](const auto& t) { return !t.state.running; });
}

void App::boardPlay(chess::Move move) {
    // A move where the game went another way starts a variation; the game stays as it came.
    auto& b                = board_;
    const auto moves_count = [&] {
        std::size_t n = b.tree.main.moves.size();
        for (const auto& v : b.tree.variations) n += v.moves.size() + 1;
        return n;
    };
    const std::size_t was = moves_count(), variations = b.tree.variations.size();
    std::optional<BoardPage::Snapshot> before;
    if (chessBoard()) before = boardSnapshot();
    const auto [line, p] = playInTree(b.tree, b.variant, b.line, b.ply, move);
    b.game               = lineOf(b.tree, line);
    showBoardLine(line, p);
    if (before && moves_count() != was) {
        boardChanged(std::move(*before));
        if (b.tree.variations.size() > variations)
            boardToast(TR("Variation added · Ctrl+Z takes it away · Alt+↑ makes it the main line"));
    }
}

namespace {

// The colour of the mark the right button draws: green; Shift (or Ctrl) red, Alt blue, both yellow, as on Lichess.
char markColourKey() {
    const auto& io = ImGui::GetIO();
    if (io.KeyShift && io.KeyAlt) return 'Y';
    if (io.KeyShift || io.KeyCtrl) return 'R';
    if (io.KeyAlt) return 'B';
    return 'G';
}

}  // namespace

bool App::boardShowsBar() const {
    // A variant's game (#215): no engine analyses it yet, no bar.
    return !board_.variantGame() && (!chessBoard() || appearance::current().eval_bar);
}

float App::boardBarSpace(float size) const { return boardShowsBar() ? evalBarSpace(size) : 0.0f; }

void App::setEvalBar(bool shown) {
    auto s     = appearance::current();
    s.eval_bar = shown;
    applyAppearance(s);
    eval_bar_note_pending_ = !shown;
    eval_bar_note_.reset();
}

void App::drawEvalBarMenu() {
    if (!ImGui::BeginPopup("##eval_bar_menu")) return;
    if (ImGui::MenuItem(TR("Hide the evaluation bar"))) setEvalBar(false);
    if (ImGui::MenuItem(TR("Settings › Appearance…"))) {
        page_               = Page::Settings;
        scroll_to_eval_bar_ = true;
    }
    ImGui::EndPopup();
}

void App::boardMark(chess::Square from, chess::Square to) {
    auto& b           = board_;
    const auto before = boardSnapshot();
    MoveNotes* notes  = boardNotes();
    if (!notes) return;
    toggleMark(*notes, markColourKey(), from.index(), to.index());
    boardChanged(before);
    b.game = lineOf(b.tree, b.line);
}

void App::boardMove(chess::Move move) {
    auto& b = board_;
    if (b.humanTurn()) {
        // A variant's game (#215): the move in its UCI ("N@d4"), from the game's position by its rules.
        if (b.variantGame()) {
            const auto& game = b.match_state.current;
            b.match->play(study::variantUci(boardPosition(game, b.variant, static_cast<int>(game.moves.size())), move));
            b.selected.reset();
            b.selected_drop.reset();
            return;
        }
        // A game against an engine with the warning (#209): the move weighed before the engine sees it.
        if (engineGameWeighs(move)) return;
        b.match->play(chess::uci::moveToUci(move, b.chess960));
        b.selected.reset();
        return;
    }
    boardPlayAsked(move);
}

void App::boardClick(const chess::Board& board, chess::Square square) {
    // In a game the user plays: their pieces at their turn only, on the position of the game; a click elsewhere in
    // the game brings the board back to it.
    if (auto& b = board_; b.humanGame()) {
        const int last = static_cast<int>(b.game.moves.size());
        if (b.line >= 0 || b.ply != last) {
            showBoardLine(-1, last);
            return;
        }
        if (!b.humanTurn()) {
            b.selected.reset();
            return;
        }
    }
    // A game on Lichess (#84): its position only, the user's men only (during the opponent's turn too, in a live game:
    // a move made in advance).
    if (onlineShown()) {
        auto& b        = board_;
        const int last = static_cast<int>(b.game.moves.size());
        if (b.line >= 0 || b.ply != last) {
            showBoardLine(-1, last);
            return;
        }
    }
    // The Lichess bot's game (#85): its engine plays it; a click brings the board back to its move.
    if (botShown()) {
        auto& b        = board_;
        const int last = static_cast<int>(b.game.moves.size());
        if (b.line >= 0 || b.ply != last) showBoardLine(-1, last);
        b.selected.reset();
        return;
    }
    // A pawn's promotions: a queen at once when asked (#192), unless Alt is held; else the piece is chosen.
    const auto promote = [&](const std::vector<chess::Move>& moves) {
        if (chessBoard() && appearance::current().auto_queen && !ImGui::GetIO().KeyAlt) {
            for (const auto& m : moves) {
                if (m.typeOf() == chess::Move::PROMOTION && m.promotionType() == chess::PieceType::QUEEN) {
                    boardMove(m);
                    return;
                }
            }
        }
        board_.promotion = moves.front();
        ImGui::OpenPopup("##promotion");
    };
    if (board_.selected) {
        std::vector<chess::Move> moves;
        for (const auto& m : movesFrom(board, *board_.selected)) {
            if (shownTarget(m) == square) moves.push_back(m);
        }
        if (moves.size() == 1) {
            boardMove(moves.front());
            return;
        }
        if (moves.size() > 1) {  // a promotion
            promote(moves);
            return;
        }
    }
    const auto piece = board.at(square);
    const bool theirs =
        onlineShown() && piece != chess::Piece::NONE && (piece.color() == chess::Color::WHITE) != online_game_->white;
    // One click (#192): a piece with a single move plays it, a square that one piece alone reaches receives it (its
    // promotions counted as one move).
    if (chessBoard() && appearance::current().one_click && !theirs) {
        std::vector<chess::Move> moves;
        if (piece != chess::Piece::NONE && piece.color() == board.sideToMove()) {
            if (board_.selected != square) moves = movesFrom(board, square);
        } else if (!board_.selected) {
            chess::Movelist all;
            chess::movegen::legalmoves(all, board);
            for (const auto& m : all)
                if (shownTarget(m) == square) moves.push_back(m);
        }
        const bool one_piece = !moves.empty() && std::all_of(moves.begin(), moves.end(), [&](const chess::Move& m) {
            return m.from() == moves.front().from() && shownTarget(m) == shownTarget(moves.front());
        });
        if (one_piece) {
            board_.selected.reset();
            if (moves.size() == 1)
                boardMove(moves.front());
            else
                promote(moves);
            return;
        }
    }
    if (piece != chess::Piece::NONE && piece.color() == board.sideToMove() && board_.selected != square &&
        !movesFrom(board, square).empty() && !theirs) {
        board_.selected = square;
    } else {
        board_.selected.reset();
    }
}

void App::chessBoardDisplay(BoardDecor& decor) const {
    const auto& s             = appearance::current();
    decor.coordinates         = s.coordinates != appearance::Coordinates::None;
    decor.coordinates_outside = s.coordinates == appearance::Coordinates::Outside;
}

void App::boardSlide(const chess::Board& board, BoardDecor& decor) {
    auto& b       = board_;
    const int ms  = appearance::current().animation_ms;
    const auto at = ImGui::GetTime();
    if (!b.slide_from || b.slide_from->hash() != board.hash()) {
        b.slide.reset();
        const bool dropped = std::exchange(b.slide_skip, false);
        // One move forward or back from the position shown before: its piece slides, and a move forward sounds.
        if (b.slide_from) {
            const auto find = [](chess::Board from, const chess::Board& to) -> std::optional<chess::Move> {
                chess::Movelist moves;
                chess::movegen::legalmoves(moves, from);
                for (const auto& m : moves) {
                    from.makeMove(m);
                    const bool same = from.hash() == to.hash();
                    from.unmakeMove(m);
                    if (same) return m;
                }
                return std::nullopt;
            };
            if (const auto m = find(*b.slide_from, board)) {
                if (ms > 0 && !dropped) b.slide = std::pair{m->from(), displayedTarget(*m)};
                hearMove(boardSoundPlace(), *b.slide_from, *m, board, b.ply - 1);  // said aloud, or its sound (#250)
            } else if (const auto back = find(board, *b.slide_from); back && ms > 0) {
                b.slide = std::pair{displayedTarget(*back), back->from()};
            } else if (b.ply >= 2 && b.ply <= static_cast<int>(b.game.moves.size()) && !b.variantGame()) {
                // Two moves on at once: the user's and a reply played in the same instant (an engine's book move, a
                // fast engine, a move from the electronic board). Both heard, the reply last, so that it is said
                // (#250).
                const auto first = boardAt(b.game, b.chess960, b.ply - 2);
                const auto mid   = boardAt(b.game, b.chess960, b.ply - 1);
                const auto reply = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
                auto check       = mid;
                check.makeMove(reply);
                if (first.hash() == b.slide_from->hash() && check.hash() == board.hash()) {
                    hearMove(boardSoundPlace(), first, b.game.moves[static_cast<std::size_t>(b.ply - 2)].move, mid,
                             b.ply - 2);
                    hearMove(boardSoundPlace(), mid, reply, board, b.ply - 1);
                }
            }
            b.slide_start = at;
        }
        b.slide_from = board;
    }
    if (!b.slide) return;
    const float t = ms > 0 ? static_cast<float>((at - b.slide_start) * 1000.0 / ms) : 1.0f;
    if (t >= 1.0f) {
        b.slide.reset();
        return;
    }
    decor.slide = BoardDecor::Slide{b.slide->first, b.slide->second, t};
}

bool App::overlaysLocked() const { return liveGameOn() != nullptr || aidsLocked() || onlineShown(); }

std::vector<std::string> App::overlayLabels() {
    const char* names[] = {TR("Attacked"),     TR("Undefended"), TR("Control"), TR("Mobility"),
                           TR("Weak squares"), TR("Pawns"),      TR("Path"),    TR("Picked piece")};
    static_assert(std::size(names) == overlays::LAYERS);
    std::vector<std::string> out;
    for (int i = 0; i < overlays::LAYERS; ++i) out.push_back(fmt::format("{} {}##overlay{}", i + 1, names[i], i));
    return out;
}

std::vector<int> App::overlayRows(float width) {
    std::vector<float> widths;
    for (const auto& label : overlayLabels())
        widths.push_back(ImGui::CalcTextSize(label.c_str(), nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2);
    return wrappedRows(widths, px(4), width);
}

void App::drawOverlayBar(float width) {
    auto& b = board_;
    if (keys::pressed("overlays")) b.overlay_bar = !b.overlay_bar;
    if (!b.overlay_bar) return;
    const auto labels   = overlayLabels();
    const auto rows     = overlayRows(width);  // never wider than the board, which would push the panels (#243)
    const char* tips[]  = {
        TR("The pieces an opponent attacks: orange when defended, red when en prise (undefended, or attacked by a "
           "piece worth less)."),
        TR("The pieces nothing of theirs defends, attacked or not: a grey disc in their corner."),
        TR("Each square in the colour of the side that holds it, stronger the more it holds it: blue for White, "
           "orange for Black."),
        TR("How many moves each piece has, in its corner."),
        TR("The holes: the squares in front of each camp that none of its pawns can defend any more."),
        TR("Isolated, doubled and passed pawns."),
        TR("The squares the piece under the mouse stood on in the game, from where it started."),
        TR("A piece picked up: each square it may go to tinted by the analysis running, green good, yellow "
           "playable, red bad."),
    };
    const bool locked  = overlaysLocked();
    const bool verdict = !locked && !engine_game_ && !sessionGuideTopic();
    unsigned on        = view().overlays;
    const bool keys    = keyboard::plain() && !locked && !repairTakesKeys();  // 1 to 4: the repair panel's (#166)
    for (int i = 0; i < overlays::LAYERS; ++i) {
        const unsigned bit = 1u << i;
        const auto n       = static_cast<std::size_t>(i);
        if (i > 0 && rows[n] == rows[n - 1]) ImGui::SameLine(0, px(4));
        const bool enabled = !locked && (bit != overlays::Verdict || verdict);
        const bool lit     = (on & bit) && enabled;
        ImGui::BeginDisabled(!enabled);
        if (lit) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        const bool key   = keys && enabled && ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_1 + i), false);
        if (ImGui::SmallButton(labels[n].c_str()) || key) on ^= bit;
        if (lit) ImGui::PopStyleColor();
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", locked     ? TR("Off while one of your games is played online (fair play).")
                                    : !enabled ? TR("Off during a game against an engine or an exercise.")
                                               : tips[i]);
    }
    if (on != view().overlays) {
        auto v     = view();
        v.overlays = on;
        replaceView(v);
    }
}

void App::boardOverlays(const chess::Board& board, BoardDecor& decor, const std::vector<AnalysisLine>& lines,
                        bool fresh) {
    auto& b           = board_;
    const unsigned on = view().overlays;
    if (on == 0 || overlaysLocked()) return;
    using namespace overlays;
    if (on & Control) {
        const auto held = overlays::control(board);
        for (int i = 0; i < 64; ++i) {
            const int n = held[static_cast<std::size_t>(i)];
            if (n == 0) continue;
            const int alpha = 30 + 22 * std::min(std::abs(n), 4);
            decor.under.push_back(
                {chess::Square(i), n > 0 ? IM_COL32(47, 111, 222, alpha) : IM_COL32(217, 119, 6, alpha)});
        }
    }
    if (on & Weak) {
        for (const auto c : {chess::Color::WHITE, chess::Color::BLACK})
            for (const auto sq : overlays::weak(board, c)) decor.under.push_back({sq, IM_COL32(124, 58, 237, 70)});
    }
    if (on & Pawns) {
        for (const auto& p : overlays::pawns(board)) {
            const ImU32 colour = p.kind == PawnKind::Passed    ? IM_COL32(22, 163, 74, 95)
                                 : p.kind == PawnKind::Doubled ? IM_COL32(217, 119, 6, 95)
                                                               : IM_COL32(15, 118, 110, 95);
            decor.under.push_back({p.square, colour});
        }
    }
    if (on & Attacked) {
        for (const auto& a : overlays::attacked(board))
            decor.under.push_back({a.square, a.hanging ? IM_COL32(220, 38, 38, 120) : IM_COL32(245, 158, 11, 110)});
    }
    if (on & Loose) {
        for (const auto sq : overlays::loose(board)) decor.dots.push_back({sq, IM_COL32(107, 114, 128, 255)});
    }
    if (on & Mobility) {
        const auto moves = overlays::mobility(board);
        for (int i = 0; i < 64; ++i)
            if (moves[static_cast<std::size_t>(i)] >= 0)
                decor.counts.emplace_back(chess::Square(i), moves[static_cast<std::size_t>(i)]);
    }
    // The path of the piece under the mouse through the game, to the move shown.
    if ((on & Path) && board_hover_ && board.at(*board_hover_) != chess::Piece::NONE) {
        std::vector<chess::Move> moves;
        for (int i = 0; i < b.ply && i < static_cast<int>(b.game.moves.size()); ++i)
            moves.push_back(b.game.moves[static_cast<std::size_t>(i)].move);
        const auto squares = overlays::path(boardAt(b.game, b.chess960, 0), moves, *board_hover_);
        for (std::size_t i = 1; i < squares.size(); ++i)
            decor.arrows.push_back(
                {chess::Move::make<chess::Move::NORMAL>(squares[i - 1], squares[i]), IM_COL32(245, 158, 11, 150)});
    }
    // The piece picked up: where it may go, judged by the analysis running (its lines' first moves).
    if ((on & Verdict) && b.selected && fresh && !engine_game_ && !sessionGuideTopic() && !lines.empty() &&
        lines.front().score) {
        const auto cp = [](const fastchess::Score& s) -> int64_t {
            if (s.type == fastchess::ScoreType::MATE) return s.value > 0 ? 100000 - s.value : -100000 - s.value;
            return s.value;
        };
        const int64_t best = cp(*lines.front().score);
        for (const auto& l : lines) {
            if (!l.score || l.pv.empty()) continue;
            const auto moves = legalPrefix(board, {l.pv.front()}, 1);
            if (moves.empty() || moves.front().from() != *b.selected) continue;
            const auto v     = verdictOf(static_cast<int>(std::clamp<int64_t>(best - cp(*l.score), 0, 100000)));
            const ImU32 tint = v == MoveVerdict::Good       ? IM_COL32(22, 163, 74, 120)
                               : v == MoveVerdict::Playable ? IM_COL32(202, 138, 4, 120)
                                                            : IM_COL32(220, 38, 38, 120);
            decor.under.push_back({displayedTarget(moves.front()), tint});
        }
    }
}

appearance::SoundPlace App::boardSoundPlace() const {
    if (engine_game_) return appearance::SoundPlace::Engine;
    if (online_game_ || botShown() || tvOnBoard()) return appearance::SoundPlace::Lichess;
    if (sessionGuideTopic()) return appearance::SoundPlace::Training;
    // A broadcast's game, or a followed player's, followed on the Board: Live's, every move as it comes (#250).
    if (board_broadcast_) return appearance::SoundPlace::Live;
    return appearance::SoundPlace::Study;
}

void App::pollBoardSounds() {
    auto& b = board_;
    using appearance::SoundKind;
    using appearance::SoundPlace;
    const auto& table = appearance::current().sound_table;
    // The user's clock running low, once a game (#193): under a tenth of its time, or ten seconds when that is more.
    const auto low = [&](int64_t ms, int64_t base_ms) {
        return ms >= 0 && ms < std::max<int64_t>(10000, base_ms / 10);
    };
    std::string game;
    bool low_now = false, over_now = false;
    SoundPlace place = SoundPlace::Engine;
    // The user's clock, for the voice (#250): what it reads, and what it began at; -1 when it is not watched.
    int64_t clock_ms = -1, base_ms = 0;
    std::string result;  // the game's result once over, and its reason, for the voice
    auto reason = voice::Reason::Other;
    if (engine_game_) {
        game          = fmt::format("engine:{}", engine_game_->kept.engine);
        const int you = engine_game_->kept.white ? 0 : 1;
        if (b.match && b.match_state.running) {
            const auto& st = b.match_state;
            const auto ms  = st.clockNow(you, std::chrono::steady_clock::now());
            // Not at a fixed time a move, nor without a clock (#218): its time is short at every move.
            const auto& c = engine_game_->kept.clocks[static_cast<std::size_t>(you)];
            low_now       = !c.none && c.move_s <= 0 && low(ms, clockStartMs(c));
            if (!c.none && c.move_s <= 0) {
                clock_ms = ms;
                base_ms  = clockStartMs(c);
            }
        }
        over_now = engine_game_->over;
        if (over_now) {
            result = engine_game_->result;
            reason = engineEndReason();
        }
    } else if (online_game_ && online_game_->state.full) {
        const auto& s = online_game_->state;
        game          = "lichess:" + online_game_->id;
        place         = SoundPlace::Lichess;
        if (s.live() && s.clock_ms > 0 && !s.over()) {
            clock_ms = s.clockNow(online_game_->white, std::chrono::steady_clock::now());
            base_ms  = s.clock_ms;
            low_now  = low(clock_ms, base_ms);
        }
        over_now = s.over();
        if (over_now) {
            // Lichess's status: only what the board shows and the result, as always (R17).
            const auto& st = s.status;
            result         = s.winner == "white"                                                           ? "1-0"
                             : s.winner == "black"                                                         ? "0-1"
                             : (st == "draw" || st == "stalemate" || st == "outoftime" || st == "timeout") ? "1/2-1/2"
                                                                                                           : "";
            reason = st == "mate"        ? voice::Reason::Checkmate
                     : st == "resign"    ? voice::Reason::Resignation
                     : st == "outoftime" ? voice::Reason::Time
                     : st == "stalemate" ? voice::Reason::Stalemate
                     : st == "draw"
                         ? voice::positionReason(boardAt(b.game, b.chess960, static_cast<int>(b.game.moves.size())))
                         : voice::Reason::Other;
        }
    }
    // The voice, ticked here: the clock said in place of its ticks, the end in place of its notes. Asked only while a
    // game is followed: its voice is decoded at its first use, never at the program's start.
    const auto& said_aloud = appearance::current().voice;
    const bool says        = !game.empty() && voiceOn(place);
    if (game != sounds_game_) {  // another game: nothing heard of it yet
        sounds_game_ = game;
        low_heard_   = low_now;  // a game already short of time when it is shown says nothing
        over_heard_  = over_now;
        voice_clock_.start(clock_ms);
        return;
    }
    // Followed whether said or not: turned on later, it does not say a mark already passed.
    const char* call = clock_ms >= 0 ? voice::clockCall(voice_clock_, clock_ms, base_ms) : nullptr;
    if (says && said_aloud.clock) {
        if (call) sayClips({call});
    } else if (low_now && !low_heard_ && sound::ready() && table.has(SoundKind::LowClock, place)) {
        sound::play(sound::Kind::LowClock);
    }
    low_heard_ = low_heard_ || low_now;
    // A game over without a move: resigned, out of time, agreed, adjudicated.
    if (over_now && !over_heard_ && sound::ready()) {
        const bool said = says && said_aloud.end && sayClips(voice::endClips(result, reason));
        if (!said && table.has(SoundKind::End, place)) sound::play(sound::Kind::End);
    }
    over_heard_ = over_now;
}

void App::evalSwingSound(const std::vector<AnalysisLine>& lines, uint64_t position) {
    // The study Board's analysis only, never while a game is played (#193).
    if (!appearance::current().eval_swing_sound || !sound::ready() || engine_game_ || online_game_ || liveGameOn() ||
        lines.empty() || !lines.front().score || lines.front().depth < 12)
        return;
    const auto& score = *lines.front().score;
    if (swing_position_ != position) {
        swing_position_ = position;
        swing_score_    = score;
        return;
    }
    const bool mate_found = score.type == fastchess::ScoreType::MATE && swing_score_.type != fastchess::ScoreType::MATE;
    const bool swung      = score.type == fastchess::ScoreType::CP && swing_score_.type == fastchess::ScoreType::CP &&
                            std::abs(score.value - swing_score_.value) >= 100;
    if (mate_found || swung) {
        sound::play(sound::Kind::Notify);
        swing_score_ = score;
    }
}

void App::boardPointer(const chess::Board& board, std::optional<chess::Square> press,
                       std::optional<chess::Square> hover, bool right) {
    auto& b = board_;
    if (right) {
        b.selected.reset();
        b.drag.reset();
        return;
    }
    if (press) {
        b.replaying = false;  // a click on the board stops a replay (#196)
        if (b.selected == *press) {
            b.drag = BoardPage::Drag{*press, false, true};
        } else {
            boardClick(board, *press);
            if (b.selected == *press)
                b.drag = BoardPage::Drag{*press, false, false};
            else
                b.drag.reset();
        }
    }
    if (!b.drag) return;
    b.drag_over = hover;
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) b.drag->moved = true;
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) return;
    // Released.
    const auto drag = *b.drag;
    b.drag.reset();
    b.drag_over.reset();
    if (drag.moved) {
        if (!hover || *hover == drag.from || b.selected != drag.from) return;
        const auto moves = movesFrom(board, drag.from);
        if (std::any_of(moves.begin(), moves.end(), [&](const chess::Move& m) { return shownTarget(m) == *hover; })) {
            b.slide_skip = true;  // the piece is where it was dropped: it does not slide there again
            boardClick(board, *hover);
        }
    } else if (drag.picked_before) {
        b.selected.reset();
    }
}

void App::stepBoard(NavStep step, int total) {
    auto& b = board_;
    if (step == NavStep::None) return;
    if (!b.preview || b.preview->hover || b.variantGame()) {
        b.ply = stepPly(step, b.ply, total);
        return;
    }
    // Through the line shown, from the position it starts from to its last; the game stays where it is.
    auto& p        = *b.preview;
    const auto at  = boardAt(b.game, b.chess960, std::clamp(p.ply, 0, static_cast<int>(b.game.moves.size())));
    const int last = static_cast<int>(legalPrefix(at, p.moves, p.moves.size()).size());
    p.moves_played = stepPly(step, p.moves_played < 0 ? last : std::min(p.moves_played, last), last);
}

void App::drawBoardPage() {
    // The display of a list (#196): the board large, nothing else; a game replayed by itself moves on.
    if (chessBoard()) pollReplay();
    if (display_ && chessBoard()) {
        drawDisplay();
        return;
    }
    loadBoardSettings();
    if (drawBoardSession()) return;      // a training session holds the Board: the page is its (#76, #80–#82)
    if (visit_) return drawVisitPage();  // the guided visit of the key moments (#94)
    auto& b = board_;

    ui::pageTitle(TR("Board"), guideSection());
    // The tools, on the title's line: open, paste, set up a position, play. Each analysis has its button in its card
    // (#207): the position's in the analysis card, the game's in the graph's header.
    {
        const char* open    = TR("Open a PGN…");
        const char* paste   = TR("Paste");
        const char* edit    = TR("Edit the position");
        const char* play    = TR("Play a game…");
        const char* analyse = b.analysing ? TR("Stop the analysis") : TR("Analyse");
        const char* review  = b.reviewing() ? TR("Stop the game's analysis") : TR("Analyse the game");
        // Their keys, in the Chess space: G and A under Alt, letters beginning typed moves there (g3, a4), or your own
        // (#226).
        const std::string review_keys  = keys::name("review");
        const std::string analyse_keys = keys::name("analyse");
        const char* review_key         = review_keys.c_str();
        const char* analyse_key        = analyse_keys.c_str();
        float width             = 0;
        for (const char* label : {open, paste, edit, play}) width += ImGui::CalcTextSize(label).x + px(44);
        width += ImGui::CalcTextSize(keyboard::name(keyboard::PASTE).c_str()).x + px(12);
        if (chessBoard()) {
            for (const char* label : {review, analyse}) width += ImGui::CalcTextSize(label).x + px(44);
            width += ImGui::CalcTextSize(review_key).x + ImGui::CalcTextSize(analyse_key).x + ImGui::GetFrameHeight() +
                     px(16) + eboardPillWidth();
        }
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(20), ImGui::GetContentRegionMax().x - width));
        ImGui::BeginDisabled(b.editor.has_value());
        if (ui::iconButton("board_open", ui::Icon::Folder, open)) {
            dialogs_.openFile(Dialogs::Purpose::BoardPgn, {{"PGN", "pgn"}}, storage_.runsDir().string());
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", TR("Any PGN file: its games listed and filtered by their tags, each replayed "
                                       "here. A file can also be dropped on the window."));
        }
        ImGui::SameLine();
        if (ui::iconButton("board_paste", ui::Icon::Paste, paste)) pasteOnBoard();
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", TR("A FEN, a PGN or a list of moves (e4 e5 Nf3, or e2e4 e7e5) from the "
                                       "clipboard."));
        }
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", keyboard::name(keyboard::PASTE).c_str());
        ImGui::SameLine();
        // A variant's game (#215): the editor sets up chess positions, the engines play chess, its analysis waits for
        // an engine that knows the variant: each button says so.
        const bool variant = b.variantGame();
        ImGui::BeginDisabled(variant);
        if (ui::iconButton("board_edit", ui::Icon::Edit, edit)) openPositionEditor();
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", variant ? variantOffText(b.variant, VariantOff::Other).c_str()
                                            : TR("Set up a position: pieces, side to move, castling, en passant, "
                                                 "Chess960."));
        }
        ImGui::SameLine();
        // Engines playing on from a position the fair play locks would be an aid (#48, #84).
        const bool engines_locked = chessBoard() && aidsLocked();
        ImGui::BeginDisabled(engines_locked || variant);
        if (ui::iconButton("board_play", ui::Icon::Play, play)) b.play_open = !b.play_open;
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", variant ? variantOffText(b.variant, VariantOff::Play).c_str()
                                    : engines_locked
                                        ? TR("Locked while one of your games is played on Lichess.")
                                        : TR("A game, or two with the colours reversed, between two engines of the "
                                             "library from this position, with a clock for each."));
        }
        ImGui::EndDisabled();
        // In the Chess space, where the analysis is a tab often hidden, both analyses start from here; in the Engines
        // space, each from its card (fastchess-gui#207).
        if (chessBoard()) {
            ImGui::SameLine();
            // The game analysed in passes, up to the nodes per position chosen beside.
            const bool live_game = (b.watching && b.match && b.match_state.running) || engineGameHidesAids() ||
                                   onlineShown() || botShown();
            ImGui::BeginDisabled(b.editor.has_value() ||
                                 (!b.reviewing() && (b.game.moves.empty() || live_game || variant)));
            if (ui::iconButton("board_review", b.reviewing() ? ui::Icon::Stop : ui::Icon::Chart, review))
                b.reviewing() ? cancelGameReview() : startGameReview();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                ImGui::SetTooltip(
                    "%s", variant     ? variantOffText(b.variant, VariantOff::Analysis).c_str()
                          : live_game ? TR("Once the game is over.")
                                      : TR("Alt+G: the analysis engine goes through every position of the game, in "
                                           "the background, then again further at each pass: the graph comes at "
                                           "once and sharpens. Its inaccuracies, mistakes and blunders are marked, "
                                           "the same ones each time."));
            }
            ImGui::EndDisabled();
            ImGui::SameLine(0, px(2));
            if (ImGui::ArrowButton("##review_ceiling", ImGuiDir_Down)) ImGui::OpenPopup("##review_ceiling_menu");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("How far the analysis of the game goes."));
            if (ImGui::BeginPopup("##review_ceiling_menu")) {
                ImGui::TextDisabled("%s", TR("Refine the analysis of the game up to"));
                for (const int64_t ceiling : REVIEW_CEILINGS) {
                    if (ImGui::MenuItem(reviewCeilingText(ceiling).c_str(), nullptr,
                                        b.settings.review_ceiling_ms == ceiling))
                        setReviewCeiling(ceiling);
                }
                ImGui::EndPopup();
            }
            ImGui::SameLine(0, px(4));
            ImGui::TextDisabled("%s", review_key);
            ImGui::SameLine();
            ImGui::BeginDisabled(variant && !b.analysing);
            if (ui::iconButton("board_analyse", b.analysing ? ui::Icon::Stop : ui::Icon::Analyse, analyse))
                setBoardAnalysis(!b.analysing);
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s",
                                  variant ? variantOffText(b.variant, VariantOff::Analysis).c_str()
                                          : TR("Alt+A: the engines analyse the position shown, and follow the board."));
            ImGui::SameLine(0, px(4));
            ImGui::TextDisabled("%s", analyse_key);
            // An electronic board's state (#132, M25 board 1): a pill, its detail a click away. Only once a board is
            // opened: a board offered and not yet opened has no pill, and a SameLine() without it would put the board
            // itself on this line.
            if (eboardPillWidth() > 0.0f) {
                ImGui::SameLine(0, px(12));
                drawEboardPill();
            }
        }
    }

    // Keys, unless a text field has them.
    const bool keys = keyboard::available();
    const int total = static_cast<int>(b.game.moves.size());
    if (b.preview && b.preview->hover) {
        if (!b.preview_hovered) b.preview.reset();
        b.preview_hovered = false;
    }
    if (b.preview && !b.preview->hover && b.preview->at != b.ply) b.preview.reset();
    // In the Chess space: ! and ? read as typed whatever the keyboard's layout, SDL's text input on while the page has
    // the keys (a text field's own ends it, and it comes back after).
    if (chessBoard() && keys && !b.editor && !SDL_TextInputActive(window_)) SDL_StartTextInput(window_);
    if (keys && !b.editor) {
        // The arrows, Home and End are the board's. Claimed before they are pressed, ImGui's keyboard navigation
        // leaves them alone: its cursor no longer shows on the button last clicked (a page of the rail), which
        // Enter or Space would press then, in place of a comment.
        const auto owner = ImGui::GetID("##board_keys");
        for (const auto key : {ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_UpArrow, ImGuiKey_DownArrow,
                               ImGuiKey_Home, ImGuiKey_End})
            ImGui::SetKeyOwner(key, owner);
        if (chessBoard()) {  // Enter writes a comment there
            ImGui::SetKeyOwner(ImGuiKey_Enter, owner);
            ImGui::SetKeyOwner(ImGuiKey_KeypadEnter, owner);
        }
        const int before = b.ply;
        // B's column of a comparison (#189): ← → are its own. Shift+← Shift+→ are a video's ten seconds (#186).
        if (!(b.compare_open && compare_ && compare_->column == 1) && !(videoShown() && ImGui::GetIO().KeyShift)) {
            const auto step = navKeys(b.flip, !chessBoard());
            stepBoard(step, total);
            // → while a video is synced: the move reached marked at its time.
            if (step == NavStep::Next && b.ply == before + 1 && video_.sync) videoMarkMove(b.line, b.ply);
        }
        videoKeys();
        // A lesson recorded (#186): Ctrl+R starts and stops it, Alt+C a new chapter while it records.
        if (chessBoard() && keys::pressedAnywhere("lesson_record")) toggleLessonRecording();
        if (lesson_rec_ && keys::pressed("lesson_chapter")) newLessonChapter();
        if (chessBoard() && keys::pressedAnywhere("flip")) b.flip = !b.flip;
        if (b.ply != before) b.preview.reset();
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            if (b.preview) {
                b.preview.reset();
                // That Escape is the line's alone: not also the panel's in place of the tabs, read later.
                if (chessBoard()) ImGui::SetKeyOwner(ImGuiKey_Escape, owner, ImGuiInputFlags_LockThisFrame);
            } else if (b.selected || b.selected_drop) {  // a piece picked, on the board or from a reserve (#215)
                b.selected.reset();
                b.selected_drop.reset();
            } else if (boardBackToMosaic() && !linkCardTakesKeys() && !headers_open_ && !b.comment_edit &&
                       !b.clean_open && !b.earlier_open && !b.merge_open && !b.compare_open && !repairShown())
                backToMosaic();  // a game followed from a mosaic: back to it (#86)
        }
        if (ImGui::IsKeyPressed(ImGuiKey_N, false) && !ImGui::GetIO().KeyCtrl &&
            ImGui::GetIO().KeyAlt == chessBoard()) {
            if (const int to = judgedPly(ImGui::GetIO().KeyShift ? -1 : 1); to >= 0) showBoardLine(-1, to);
        }
        if (ImGui::IsKeyChordPressed(keyboard::PASTE)) pasteOnBoard();
        if (keys::pressedAnywhere("save")) boardSave();
        if (chessBoard() && keys::pressedAnywhere("save_copy")) boardSaveMenu(true);
        // The position's diagram into the clipboard, from anywhere on the page (#93).
        if (chessBoard() && keys::pressedAnywhere("copy_diagram")) copyDiagram();
        if (chessBoard()) boardEditKeys();
    }
    if (keys && boardKey()) setBoardAnalysis(!b.analysing);
    // The letters are the Engines space's keys; the Chess space's under Alt, its letters beginning moves.
    const bool letter_keys = !ImGui::GetIO().KeyCtrl && ImGui::GetIO().KeyAlt == chessBoard();
    // In the Chess space, the keys given to the threat and the game's analysis (#226).
    const auto letter = [&](ImGuiKey key, const char* id) {
        return chessBoard() ? keys::pressed(id) : ImGui::IsKeyPressed(key, false) && letter_keys;
    };
    if (keys && !b.editor && letter(ImGuiKey_X, "threat")) setBoardThreat(!b.threat_on);
    // Space: the game replayed by itself, or stopped (#196); the keyboard's navigation keeps it on a focused button.
    // While a video is there (#186), Space plays and pauses it.
    if (keys && chessBoard() && keyboard::available() && !ImGui::GetIO().NavVisible && keys::pressed("replay") &&
        !lesson_rec_) {  // the microphone listening: nothing played over it
        if (videoShown()) {
            auto& player = *video_.player;
            player.playing() ? player.pause() : player.play();
        } else {
            setReplay(!b.replaying);
        }
    }
    // The first engine kept on this position, every legal move weighed (#198); Alt+P stays the arena's pause while the
    // user sits in one.
    if (chessBoard() && !(arenas_ && arenas_->seated()) && keys::pressed("keep_position")) keepEngine(0);
    if (chessBoard() && keys::pressed("all_moves")) allMoves(0);
    if (chessBoard() && keys::pressed("say_again")) sayLastMove();  // the moves said aloud (#250)
    // Games like this one (#169): Alt+L, again to close.
    if (chessBoard() && keys::pressed("alike")) {
        if (alike_open_)
            alike_open_ = false;
        else
            openAlike(alike_kind_);
    }
    // The game shown filed in a theme of the user's (#162): Ctrl+T, the theme typed; a game of a database of theirs.
    if (!file_theme_ && board_origin_ && !board_origin_->linked && keys::pressed("board_file_theme")) {
        auto& dbs = shelf();
        for (std::size_t i = 0; i < dbs.entries().size(); ++i)
            if (dbs.entries()[i].folder == board_origin_->folder) openFileTheme(i, {board_origin_->id});
    }
    if (page_ == Page::Board) drawFileTheme();
    if (keys && !b.editor && letter(ImGuiKey_G, "review")) {
        if (b.reviewing())
            cancelGameReview();
        else
            startGameReview();
    }

    if (b.reading) {
        const auto done = static_cast<double>(b.reading->done->load());
        ImGui::TextDisabled("%s", trf("Reading {}…", b.reading->file.filename().string()).c_str());
        ImGui::SameLine();
        ImGui::ProgressBar(b.reading->size ? static_cast<float>(done / static_cast<double>(b.reading->size)) : 0.0f,
                           ImVec2(px(200), 0));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) *b.reading->cancel = true;
    }

    // What the game is: its title, result, time control, opening and how it ended.
    {
        const auto& main = b.tree.main;
        std::string line = b.title;
        const auto add   = [&](const std::string& part) {
            if (!part.empty() && part != "?" && part != "-") line += (line.empty() ? "" : " · ") + part;
        };
        if (!main.result.empty() && main.result != "*") add(main.result);
        add(main.header("TimeControl"));
        add((main.header("ECO").empty() ? "" : main.header("ECO") + " ") + main.header("Opening"));
        if (!main.final_comment.empty() && main.final_comment.size() < 60) add(main.final_comment);
        if (compareShowsB()) {
            // B's position on the board during a comparison (#189): its game named, A unchanged.
            const auto& other = compare_->b;
            line              = trf("B · {}", other.title);
            if (compare_->b_ply > 0)
                line += " · " + numberedPly(other.tree.main, b.chess960, static_cast<std::size_t>(compare_->b_ply));
            line += "  ·  " + std::string(TR("A stays the Board's game"));
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", line.c_str());
        } else if (!line.empty()) {
            ImGui::TextDisabled("%s", line.c_str());
        }
        if (board_broadcast_) {  // a broadcast's game, followed live (M4, board 4)
            if (!line.empty()) ImGui::SameLine();
            drawBoardBroadcastLine();
        }
    }
    if (!b.message.empty() && b.message == board_message_fix_for_) {
        // No engine to analyse: the Board's engine picker, a click away (#141).
        drawRepairNotice(Notice{Notice::Level::Warning, b.message, {}, {chooseEngineFix()}}, "board_message");
    } else if (!b.message.empty() && b.message == board_message_file_for_) {
        // A game that could not be written: the file out of the words, its folder a click away (#146).
        drawRepairNotice(Notice{Notice::Level::Error,
                                b.message,
                                board_message_file_.string(),
                                {openFolderFix(board_message_file_.parent_path().string())}},
                         "board_unwritten");
    } else if (!b.message.empty() && b.message == TR("Locked while one of your games is played on Lichess.")) {
        // A fair-play lock: a notice without a button, nothing gets round it (#141, R17).
        drawNotice(Notice{Notice::Level::Warning, b.message, {}, {}}, "board_lock");
    } else if (!b.message.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, b.message_error ? ui::BAD : ui::MUTED);
        ImGui::TextWrapped("%s", b.message.c_str());
        ImGui::PopStyleColor();
    }

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    // The study Board's layout (#191): the panels' width as dragged, else as the page sizes them; two panels beside
    // the board need room, a window too narrow goes back to one tab at a time and says so.
    using views::BoardLayout;
    auto layout        = chessBoard() ? view().layout() : BoardLayout::Tabs;
    const float handle = px(8);
    float side         = chessBoard() && view().board_side > 0.0f
                             ? std::clamp(avail.x * view().board_side, px(300), std::max(px(300), avail.x - px(320)))
                             : std::clamp(avail.x * 0.42f, px(340), px(620));
    board_layout_narrowed_ = false;
    if (layout == BoardLayout::Side || layout == BoardLayout::Middle) {
        const float two = px(560);
        if (side < two && view().board_side <= 0.0f) side = std::min(two, avail.x - px(320));
        if (side < two) {
            layout                 = BoardLayout::Tabs;
            board_layout_narrowed_ = true;
        }
    } else if (layout == BoardLayout::Stack && avail.y < px(420)) {
        layout                 = BoardLayout::Tabs;
        board_layout_narrowed_ = true;
    }
    board_layout_shown_ = layout;
    const float under   = ImGui::GetTextLineHeightWithSpacing() * 2 + ImGui::GetFrameHeightWithSpacing() * 2 +
                          (boardStrips() ? ImGui::GetFrameHeightWithSpacing() * 2 : 0.0f) +
                          (chessBoard() && b.overlay_bar ? ImGui::GetFrameHeightWithSpacing() : 0.0f) +
                          videoControlsHeight() +  // a video's controls under the board (#186)
                          lessonBarHeight() +      // a lesson's recording bar (#186)
                          engineWarningHeight() +  // the warning before a losing move, over the board (#209)
                          enginePauseHeight() +    // the pause's band over it, the periods' line under it (#218)
                          enginePeriodHeight() + engineRemarkHeight() +  // the opponent's remark under its name (#220)
                          variantReserveHeight() * 2 + variantLineHeight();  // a variant's reserves and rule (#215)
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    BoardRoom room{
        .width   = avail.x - spacing - (chessBoard() ? handle + spacing : px(20)),
        .height  = avail.y - under,
        .least   = px(200),
        .bar     = boardShowsBar(),
        .outside = chessBoard() && appearance::current().coordinates == appearance::Coordinates::Outside,
    };
    // The overlays' bar as wide as the board at most: the rows it then takes, past the one counted above (#243).
    if (chessBoard() && b.overlay_bar) {
        for (int rows = 1;;) {
            const int needed = overlayRows(boardColumnWidth(room, side)).back() + 1;
            if (needed <= rows) break;
            room.height -= static_cast<float>(needed - rows) * ImGui::GetTextLineHeightWithSpacing();
            rows = needed;
        }
    }
    const float size = boardSize(room, side);

    if (b.editor) {
        drawPositionEditor(size);
        return;
    }
    // The board in the middle: the notation on its left, a share of the panels' room.
    if (layout == BoardLayout::Middle) {
        const float left = std::floor((side - handle - spacing) * view().board_split);
        ImGui::BeginChild("##board_left", ImVec2(left, avail.y));
        drawBoardMoves(ImGui::GetContentRegionAvail().y);
        ImGui::EndChild();
        ImGui::SameLine();
        if (const float d = layoutHandle("##split_left", ImVec2(handle, avail.y), true); d != 0.0f)
            setBoardSplit(view().board_split + d / std::max(1.0f, side - handle - spacing));
        ImGui::SameLine();
    }
    ImGui::BeginGroup();
    if (b.free_board)
        drawFreeBoardColumn(size);  // a free board (#195) in place of the game's
    else
        drawBoardColumn(size);
    ImGui::EndGroup();
    ImGui::SameLine();
    // The handle between the board and the panels: the board's size, kept for the view.
    if (chessBoard()) {
        // Counted from the board's width when the drag began, so that the handle stays under the mouse (#262).
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) board_drag_.reset();
        if (const float d = layoutHandle("##split_board", ImVec2(handle, avail.y), true); d != 0.0f) {
            const bool middle = layout == BoardLayout::Middle;
            const bool two    = middle || layout == BoardLayout::Side;
            if (!board_drag_)
                board_drag_ = BoardDrag{boardColumnWidth(room, side), (side - handle - spacing) * view().board_split};
            board_drag_->column += d;
            // Two panels keep the room they need: the drag does not turn them into tabs.
            const float least = std::max(two ? px(560) : px(300), avail.x * 0.2f);
            const float most  = std::max(least, std::min(avail.x - px(320), avail.x * 0.8f));
            const float wide  = panelsForColumn(room, board_drag_->column, least, most);
            auto v            = view();
            v.board_side      = wide / avail.x;
            // The panel on the board's left stays as it is.
            if (middle) v.board_split = board_drag_->left / std::max(1.0f, wide - handle - spacing);
            views::tidy(v);
            if (v != view()) replaceView(v);
        }
        ImGui::SameLine();
    }
    ImGui::BeginChild("##board_side", ImVec2(0, 0));
    drawLinkCard();             // a Lichess link pasted (#47)
    drawStudySendCard();        // the game sent to a Lichess study (#79)
    drawFinishedBanner(false);  // a game of the user's that ended on Lichess (#49)
    if (online_game_) drawOnlineGameCard();  // a game on Lichess played here (#84)
    if (botOnBoard()) drawBotGameCard();     // the Lichess bot's game followed here (#85)
    if (tvOnBoard()) drawTvBoardCard();      // a game of Lichess TV's followed here (#86)
    drawLiveGuessCard();                     // a live game followed here: guessing its next move (#210)
    // A game against an engine of the Play page (#83); once it is over, the card of the games from here closes it.
    if (engine_game_ && engine_game_->over && b.play_open) closeEngineGame();
    if (engine_game_)
        drawEngineGameCard();
    else if (b.play_open || (b.match && b.match_state.running))
        drawBoardPlay();
    if (chessBoard()) {
        drawChessColumn();
    } else {
        drawBoardAnalysis();
        const float graph = boardGraphHeight();
        drawBoardMoves(std::max(px(160), ImGui::GetContentRegionAvail().y - graph - ImGui::GetStyle().ItemSpacing.y));
        drawBoardGraph(graph);
    }
    ImGui::EndChild();
}

float App::layoutHandle(const char* id, ImVec2 size, bool vertical) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, size);
    const bool hot = ImGui::IsItemHovered() || ImGui::IsItemActive();
    if (hot) ImGui::SetMouseCursor(vertical ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Drag: the share of each side, kept for the view."));
    // A bar in the middle of the handle, stronger while it is held or under the mouse.
    auto* dl          = ImGui::GetWindowDrawList();
    const float thick = std::max(2.0f, std::floor(px(3)));
    const ImU32 ink   = ImGui::GetColorU32(hot ? ImGuiCol_SeparatorHovered : ImGuiCol_Separator);
    if (vertical) {
        const float x = std::floor(at.x + size.x / 2 - thick / 2);
        dl->AddRectFilled(ImVec2(x, at.y + size.y * 0.3f), ImVec2(x + thick, at.y + size.y * 0.7f), ink, thick);
    } else {
        const float y = std::floor(at.y + size.y / 2 - thick / 2);
        dl->AddRectFilled(ImVec2(at.x + size.x * 0.3f, y), ImVec2(at.x + size.x * 0.7f, y + thick), ink, thick);
    }
    if (!ImGui::IsItemActive()) return 0.0f;
    const auto delta = ImGui::GetIO().MouseDelta;
    return vertical ? delta.x : delta.y;
}

void App::setBoardSplit(float value) {
    auto v        = view();
    v.board_split = value;
    views::tidy(v);
    if (v == view()) return;
    replaceView(v);
}

void App::setBoardLayout(views::BoardLayout layout) {
    auto v         = view();
    v.board_layout = layout;
    if (v == view()) return;
    replaceView(v);
}

// ---------------------------------------------------------------------------
// Games from a file or the clipboard

void App::openBoardPgn(const std::filesystem::path& file) {
    auto& b = board_;
    if (b.reading) *b.reading->cancel = true;  // its result is dropped
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    if (ec) {
        b.message       = trf("Cannot read {}", file.string());
        b.message_error = true;
        page_           = Page::Board;
        return;
    }
    if (page_ != Page::Board) {
        board_back_ = BoardBack{page_, page_ == Page::Tournament ? std::optional<Tab>(shown_tab_) : std::nullopt};
    }
    page_ = Page::Board;
    PgnReading r;
    r.file   = file;
    r.size   = size;
    r.cancel = std::make_shared<std::atomic<bool>>(false);
    r.done   = std::make_shared<std::atomic<uint64_t>>(0);
    // Read in the background: a file of a rating list holds millions of games.
    r.result  = std::async(std::launch::async, [file, cancel = r.cancel, done = r.done] {
        std::ifstream in(file, std::ios::binary);
        return tour::indexPgn(in, cancel.get(), done.get());
    });
    b.reading = std::move(r);
}

void App::pollBoardPgn() {
    auto& b = board_;
    if (!b.reading || !isReady(b.reading->result)) return;
    auto index        = b.reading->result.get();
    const auto file   = b.reading->file;
    const bool cancel = *b.reading->cancel;
    b.reading.reset();
    if (cancel) return;
    if (index.games.empty()) {
        b.message       = trf("No game in {}.", file.filename().string());
        b.message_error = true;
        return;
    }
    PgnSource source;
    source.name  = file.filename().string();
    source.file  = file;
    source.index = std::make_shared<const tour::PgnIndex>(std::move(index));
    const auto games = source.index->size();
    showPgnSource(std::move(source));
    // A file given by the file manager with several games (#227): listed on the Databases page, read without a copy,
    // imported from there in one gesture.
    if (!given_pgn_.empty() && given_pgn_ == file) {
        if (games > 1) {
            page_             = Page::Databases;
            db_list_          = false;
            db_select_source_ = file;
        }
        given_pgn_.clear();
    }
    if (ply_when_read_ >= 0)
        board_.ply = std::clamp(std::exchange(ply_when_read_, -1), 0, static_cast<int>(board_.game.moves.size()));
    if (report_when_read_ >= 0) {  // --focus opening-report=FILE@PLY@TAB (#91)
        const int tab = std::exchange(report_when_read_, -1);
        openOpeningReport(Page::Board);
        if (opening_report_) opening_report_->tab = tab;
    }
    if (export_when_read_ >= 0) openBoardExport(std::exchange(export_when_read_, -1));  // --focus export=… (#93)
    if (review_when_read_) {
        review_when_read_ = false;
        board_.open_tab   = explain_after_review_ ? 4 : 0;  // the Explained tab, when every move is to be explained
        startGameReview();
        if (review_ply_ >= 0) board_.ply = std::clamp(review_ply_, 0, static_cast<int>(board_.game.moves.size()));
    }
}

void App::showPgnSource(PgnSource source) {
    auto& b         = board_;
    const auto n    = source.index->size();
    b.message       = trn("{} game in {}", "{} games in {}", n, n, source.name);
    b.message_error = false;
    loadPgnGame(0, std::move(source));
    if (n > 1) b.open_tab = 1;  // the list of the games
}

void App::loadPgnGame(int index, std::optional<PgnSource> fresh) {
    auto& b         = board_;
    const auto take = [&] {
        if (fresh) b.pgn = std::move(fresh);
        fresh.reset();
    };
    const PgnSource* source = fresh ? &*fresh : b.pgn ? &*b.pgn : nullptr;
    if (!source || index < 0 || index >= static_cast<int>(source->index->size())) {
        take();
        return;
    }
    const auto text = pgnSourceGame(*source, static_cast<std::size_t>(index));
    // A game of one of Lichess's variants (#215), in the Chess space: read by its rules, with its variations. The
    // Engines space reads chess, as before.
    std::optional<GameTree> variant_tree;
    auto variant = study::Variant::Standard;
    if (text && chessBoard() && text->find("[Variant ") != std::string::npos) {
        auto read = study::readPgnGame(*text, true);
        if (read.tree && study::lichessVariant(read.variant)) {
            variant_tree = std::move(read.tree);
            variant      = read.variant;
        }
    }
    std::string error;
    auto game = variant_tree ? std::optional<ReplayGame>(variant_tree->main)
                : text       ? readPgnGame(*text, error)
                             : std::nullopt;
    if (!game) {
        take();
        b.pgn->selected = index;
        b.message       = trf("Game {}: {}", index + 1, text ? error : std::string(TR("it cannot be read.")));
        b.message_error = true;
        return;
    }
    const bool chess960 = !variant_tree && gameIsChess960(*game);
    auto title          = fmt::format("{} – {}", game->header("White"), game->header("Black"));
    if (const auto event = game->header("Event"); !event.empty() && event != "?") title += " · " + event;
    if (const auto round = game->header("Round"); !round.empty() && round != "?" && round != "-")
        title += " · " + trf("round {}", round);
    const auto back = board_back_;
    openOnBoard(std::move(*game), 0, chess960, std::move(title), false, variant);
    take();
    b.pgn->selected = index;
    board_back_     = back;
    if (variant_tree)
        b.tree.variations = std::move(variant_tree->variations);
    else
        b.tree.variations = readVariations(*text, b.tree.main, chess960);  // those of the file, kept
    b.message.clear();
}

void App::saveBoardPgn() {
    const auto& main = board_.tree.main;
    const auto white = main.header("White"), black = main.header("Black");
    const auto name = white.empty() && black.empty() ? std::string("game") : fileNameOf(white + " - " + black);
    dialogs_.saveFile([this](const std::string& path) { saveBoardPgnAs(path); }, {{"PGN", "pgn"}},
                      (storage_.root() / (name + ".pgn")).string());
}

void App::readOnBoard(const std::string& text, const std::string& name) {
    auto& b         = board_;
    const auto read = readBoardText(text, chessBoard());  // a variant's FEN in the Chess space (#215)
    switch (read.kind) {
        case BoardText::Kind::Nothing:
            if (page_ != Page::Board) openPositionOnBoard(boardFen(), b.chess960, b.title, false, b.variant);
            b.message       = read.error;
            b.message_error = true;
            return;
        case BoardText::Kind::Position:
            openPositionOnBoard(read.fen, read.chess960, name, false, read.variant);
            b.pgn.reset();
            // Read by a variant's rules, which its FEN alone says (#215): said, with how to read it as chess.
            if (study::lichessVariant(read.variant)) {
                b.message = trf("A position of {}: its FEN has {}.", variantLabel(read.variant),
                                read.variant == study::Variant::Crazyhouse ? TR("a reserve") : TR("the checks given"));
                b.message_error = false;
            }
            return;
        case BoardText::Kind::Games: {
            auto pasted = std::make_shared<const std::string>(read.pgn);
            std::istringstream in(*pasted);
            auto index = tour::indexPgn(in);
            if (index.games.empty()) {
                b.message       = TR("No position, game or move found in the text.");
                b.message_error = true;
                return;
            }
            if (page_ != Page::Board) {
                board_back_ =
                    BoardBack{page_, page_ == Page::Tournament ? std::optional<Tab>(shown_tab_) : std::nullopt};
            }
            page_ = Page::Board;
            PgnSource source;
            source.name  = name;
            source.text  = std::move(pasted);
            source.index = std::make_shared<const tour::PgnIndex>(std::move(index));
            if (source.index->size() == 1) {
                loadPgnGame(0, std::move(source));
                b.pgn.reset();  // one game: nothing to list
            } else {
                showPgnSource(std::move(source));
            }
            return;
        }
    }
}

void App::pasteOnBoard() {
    char* clip             = SDL_GetClipboardText();
    const std::string text = clip ? clip : "";
    SDL_free(clip);
    if (offerLichessLink(text)) {  // a Lichess link: its card (#47)
        page_ = Page::Board;
        return;
    }
    readOnBoard(text, TR("From the clipboard"));
    keepPastedRest(text);  // a score sheet that stops at a move: the rest waits (#166)
}

void App::openGivenFile(const std::string& path) {
    const std::filesystem::path file(path);
    auto ext = file.extension().string();
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (ext == ".pgn") {
        // On the Board; with several games, on the Databases page once read (pollBoardPgn()).
        given_pgn_ = file;
        openBoardPgn(file);
        return;
    }
    if (ext == ".fen" || ext == ".epd" || ext == ".txt") {
        std::ifstream in(file, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        int lines = 0;
        for (std::size_t at = 0; at < text.size() && lines < 2;) {
            const auto end = std::min(text.find('\n', at), text.size());
            if (text.find_first_not_of(" \t\r", at) < end) ++lines;
            at = end + 1;
        }
        if (lines <= 1) {
            readOnBoard(text.substr(0, 1 << 20), file.filename().string());
            return;
        }
        // Several positions: each a game of a new database named after the file.
        page_    = Page::Databases;
        db_list_ = false;
        importIntoDatabase(-1, file);
        return;
    }
    // A database's backup, a ChessBase or Scid database, an archive of PGN: into a new database named after it.
    page_    = Page::Databases;
    db_list_ = false;
    importIntoDatabase(-1, file);
}

void App::dropFile(const std::string& path) {
    const std::filesystem::path file(path);
    auto ext = file.extension().string();
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    // On the Databases page, games go into the database chosen, or into a new one named after the file.
    if (page_ == Page::Databases &&
        (ext == ".pgn" || ext == ".zst" || ext == ".gz" || ext == ".zip" || ext == ".7z" || ext == ".epd" ||
         ext == ".fen" || study::isChessBase(file) || study::isScid(file))) {
        importIntoDatabase(db_selected_, file);
        return;
    }
    // On the Training page, a file of exercises becomes a collection (#128).
    if (page_ == Page::Training && CollectionsPage::exerciseFile(file)) {
        collections_->importFile(file);
        return;
    }
    // On the Openings page, an annotated PGN becomes a theory study (#77).
    if (page_ == Page::Openings && ext == ".pgn") {
        addTheoryFile(file);
        return;
    }
    if (ext == ".pgn") {
        openBoardPgn(file);
        return;
    }
    if (ext == ".fen" || ext == ".epd" || ext == ".txt") {
        std::ifstream in(file, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        readOnBoard(text.substr(0, 1 << 20), file.filename().string());
        return;
    }
    Console::instance().add(trf("{}: only PGN files, FEN and EPD positions can be dropped here.", file.string()), true);
}

void App::drawPgnGames() {
    auto& src  = *board_.pgn;
    auto& list = *src.index;
    {
        char buffer[256];
        const auto n = std::min(src.filter.size(), sizeof(buffer) - 1);
        std::copy_n(src.filter.data(), n, buffer);
        buffer[n] = 0;
        ImGui::SetNextItemWidth(px(260));
        if (ImGui::InputTextWithHint("##pgn_filter", TR("Filter: players, event, opening, date…"), buffer,
                                     sizeof(buffer))) {
            src.filter       = buffer;
            src.filter_dirty = true;
        }
    }
    if (src.filter_dirty) {
        src.shown.clear();
        for (uint32_t i = 0; i < list.games.size(); ++i) {
            if (tour::pgnGameMatches(list, list.games[i], src.filter)) src.shown.push_back(i);
        }
        src.filter_dirty = false;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s", trf("{} of {}", src.shown.size(), list.games.size()).c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", src.file.empty() ? src.name.c_str() : src.file.string().c_str());

    constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV |
                                      ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;
    if (ImGui::BeginTable("##pgn_games", 6, flags)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("000000").x);
        ImGui::TableSetupColumn(TR("White"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Black"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Result"), ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("1/2-1/2").x);
        ImGui::TableSetupColumn(TR("Date"), ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("0000.00.00").x);
        ImGui::TableSetupColumn(TR("Event"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(src.shown.size()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const auto i  = src.shown[static_cast<std::size_t>(row)];
                const auto& g = list.games[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                if (ImGui::Selectable(fmt::format("{}##pg{}", i + 1, i).c_str(), src.selected == static_cast<int>(i),
                                      ImGuiSelectableFlags_SpanAllColumns)) {
                    loadPgnGame(static_cast<int>(i));
                }
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(list.str(g.white).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(list.str(g.black).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(list.str(g.result).c_str());
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", list.str(g.date).c_str());
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", list.str(g.event).c_str());
            }
        }
        ImGui::EndTable();
    }
}

// ---------------------------------------------------------------------------
// The position editor

void App::openPositionEditor() {
    auto& b = board_;
    if (variantRefuses(VariantOff::Other)) return;  // it sets up chess positions (#215)
    PositionEditor e;
    e.chess960 = b.chess960;
    (void)editorLoad(e, boardFen());
    b.editor = e;
    b.selected.reset();
}

void App::drawPositionEditor(float size) {
    auto& b = board_;
    auto& e = *b.editor;

    // The board: a click puts the piece chosen (again: takes it away), a right click takes it away.
    BoardDecor decor;
    decor.flipped    = b.flip;
    decor.eval_white = -1.0f;
    ImGui::BeginGroup();
    const ImVec2 top = ImGui::GetCursorScreenPos();
    drawBoard(atlas_, e.squares, size, decor);
    bool changed = false;
    if (ImGui::IsItemHovered()) {
        const bool left  = ImGui::IsMouseClicked(ImGuiMouseButton_Left),
                   right = ImGui::IsMouseClicked(ImGuiMouseButton_Right);
        if (left || right) {
            if (const auto square = boardSquareAt(ImGui::GetMousePos(), top, size, decor)) {
                auto& at = e.squares[static_cast<std::size_t>(square->index())];
                at       = right || e.erase || at == e.brush ? chess::Piece(chess::Piece::NONE) : e.brush;
                changed  = true;
                eboardEditorTouched();  // the mouse edits: the editor no longer follows an electronic board
            }
        }
    }
    ImGui::EndGroup();
    ImGui::SameLine();

    ImGui::BeginChild("##editor_side", ImVec2(0, 0));
    ui::beginCard("editor_tools");
    ImGui::TextUnformatted(TR("Edit the position"));
    ImGui::TextDisabled("%s", TR("Click: put the piece chosen (again: take it away). Right click: take it away."));
    drawEboardEditorSource();  // an electronic board connected: the editor following its pieces (#132)
    // The pieces, white then black, and the eraser.
    const float button = px(40);
    for (const auto colour : {chess::Color::WHITE, chess::Color::BLACK}) {
        for (const auto type : {chess::PieceType::KING, chess::PieceType::QUEEN, chess::PieceType::ROOK,
                                chess::PieceType::BISHOP, chess::PieceType::KNIGHT, chess::PieceType::PAWN}) {
            const auto piece = chess::Piece(type, colour);
            ImVec2 uv0, uv1;
            atlas_.uv(piece, uv0, uv1);
            const bool chosen = !e.erase && e.brush == piece;
            ImGui::PushID(static_cast<int>(piece));
            if (chosen) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
            if (ImGui::ImageButton("##brush", atlas_.texture(button), ImVec2(button, button), uv0, uv1)) {
                e.brush = piece;
                e.erase = false;
            }
            if (chosen) ImGui::PopStyleColor();
            ImGui::PopID();
            ImGui::SameLine();
        }
        if (colour == chess::Color::WHITE) ImGui::NewLine();
    }
    if (e.erase) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    if (ImGui::Button(TR("Eraser"), ImVec2(0, button + ImGui::GetStyle().FramePadding.y * 2))) e.erase = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("A click on a square then empties it. A right click empties a square whatever is "
                                   "chosen."));
    ui::topic(guide::topics::BoardOpen);
    if (e.erase) ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("To move"));
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("White"), e.stm == chess::Color::WHITE)) e.stm = chess::Color::WHITE, changed = true;
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("Black"), e.stm == chess::Color::BLACK)) e.stm = chess::Color::BLACK, changed = true;
    ImGui::SameLine(0, px(24));
    ImGui::TextUnformatted(TR("Move number"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(60));
    if (ui::inputInt("##editor_move", &e.fullmove)) {
        e.fullmove = std::clamp(e.fullmove, 1, 9999);
        changed    = true;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("The number of the move to play, as the FEN gives it."));

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Castling"));
    static constexpr const char* rights[] = {"O-O##wk", "O-O-O##wq", "O-O##bk", "O-O-O##bq"};
    for (int i = 0; i < 4; ++i) {
        ImGui::SameLine();
        if (i == 2) {
            ImGui::TextDisabled("%s", TR("Black"));
            ImGui::SameLine();
        } else if (i == 0) {
            ImGui::TextDisabled("%s", TR("White"));
            ImGui::SameLine();
        }
        const bool possible = editorCanCastle(e, i);
        ImGui::BeginDisabled(!possible);
        bool on = e.castle[i] && possible;
        if (ImGui::Checkbox(rights[i], &on)) {
            e.castle[i] = on;
            changed     = true;
        }
        ImGui::EndDisabled();
        if (!possible && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", TR("The king and the rook are not where it needs them."));
    }

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("En passant"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(80));
    {
        const std::string current =
            e.ep_file < 0 ? std::string(TR("none")) : std::string(1, static_cast<char>('a' + e.ep_file));
        if (ImGui::BeginCombo("##editor_ep", current.c_str())) {
            if (ImGui::Selectable(TR("none"), e.ep_file < 0)) e.ep_file = -1, changed = true;
            for (int f = 0; f < 8; ++f) {
                // Only where a pawn just moved two squares: the FEN's en passant field says it.
                auto test    = e;
                test.ep_file = f;
                std::istringstream fields(editorFen(test));
                std::string placement, side, castling, ep;
                fields >> placement >> side >> castling >> ep;
                if (ep == "-") continue;
                if (ImGui::Selectable(std::string(1, static_cast<char>('a' + f)).c_str(), e.ep_file == f))
                    e.ep_file = f, changed = true;
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", TR("The file of a pawn that just moved two squares, to be taken en passant: only "
                                       "such files are offered."));
        }
        ui::topic(guide::topics::BoardOpen);
    }
    ImGui::SameLine(0, px(24));
    if (ImGui::Checkbox("Chess960", &e.chess960)) changed = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Castling as in Chess960: with the rooks where they stand."));

    // The position as a FEN: typed, it sets the board.
    if (changed) e.fen_text = editorFen(e);
    {
        char buffer[256];
        const auto n = std::min(e.fen_text.size(), sizeof(buffer) - 1);
        std::copy_n(e.fen_text.data(), n, buffer);
        buffer[n] = 0;
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputText("##editor_fen", buffer, sizeof(buffer))) {
            e.fen_text  = buffer;
            auto loaded = e;
            if (editorLoad(loaded, e.fen_text)) {
                loaded.fen_text = e.fen_text;  // as typed, until it is left
                loaded.brush    = e.brush;
                loaded.erase    = e.erase;
                e               = loaded;
            }
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) e.fen_text = editorFen(e);
    }
    const auto fen     = editorFen(e);
    const auto problem = positionProblem(fen, e.chess960);
    if (!problem.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", problem.c_str());
        ImGui::PopStyleColor();
    }

    if (ImGui::Button(TR("Initial position"))) {
        (void)editorLoad(e, std::string(chess::constants::STARTPOS));
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Empty board"))) {
        (void)editorLoad(e, "8/8/8/8/8/8/8/8 w - - 0 1");
    }
    ImGui::SameLine();
    ImGui::Checkbox(TR("Flip##editor"), &b.flip);
    ImGui::SameLine();
    if (ImGui::Button(TR("Copy FEN"))) ImGui::SetClipboardText(fen.c_str());

    // The transformations and the Chess960 starts (#197), each in Ctrl+K too.
    if (chessBoard()) {
        ImGui::Spacing();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Transform"));
        ImGui::SameLine();
        if (ImGui::Button(TR("Mirror left to right"))) editorTransform(EditorTransform::Mirror);
        ImGui::SetItemTooltip("%s", TR("The position seen in a mirror: the a-file becomes the h-file. Castling usually "
                                       "goes with it."));
        ImGui::SameLine();
        if (ImGui::Button(TR("Top to bottom, colours swapped"))) editorTransform(EditorTransform::Flip);
        ImGui::SetItemTooltip("%s", TR("The same position seen from the other side: White's men become Black's, the "
                                       "side to move with them."));
        ImGui::SameLine();
        if (ImGui::Button(TR("Colours swapped"))) editorTransform(EditorTransform::Swap);
        ImGui::SetItemTooltip("%s", TR("Each man changes colour where it stands, the side to move with them: often a "
                                       "position that cannot occur, said below."));
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Chess960");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(80));
        if (ui::inputInt("##chess960_n", &e.chess960_n)) e.chess960_n = std::clamp(e.chess960_n, 0, 959);
        ImGui::SetItemTooltip("%s", TR("A start from 0 to 959; 518 is the usual position."));
        ImGui::SameLine();
        if (ImGui::Button(TR("Place##chess960"))) editorChess960(e.chess960_n);
        ImGui::SameLine();
        if (ImGui::Button(TR("At random##chess960"))) editorChess960(-1);
        if (!e.said.empty()) ImGui::TextDisabled("%s", e.said.c_str());
        // A free board (#195): any placement kept, as a diagram when it cannot occur.
        ImGui::Spacing();
        ImGui::Checkbox(TR("Free board"), &e.free);
        ImGui::SetItemTooltip("%s", TR("For a lesson, a composition, a diagram: Done keeps any placement on the Board, "
                                       "where the men are moved by hand without rules and nothing is written in the "
                                       "notation."));
        ui::topic(guide::topics::FreeBoard);
    }

    ImGui::Spacing();
    ImGui::BeginDisabled(!problem.empty() && !e.free);
    // Enter and Esc in the Chess space (M25, board 4), when no field has the keys.
    const bool keys_free = chessBoard() && keyboard::available();
    if (ImGui::Button(e.free && !problem.empty() ? TR("Keep as a diagram") : TR("Done")) ||
        (keys_free && (problem.empty() || e.free) && ImGui::IsKeyPressed(ImGuiKey_Enter, false))) {
        if (e.free) {
            b.free_board = e.squares;
            b.free_pick.reset();
            b.editor.reset();
        } else {
            const bool chess960 = e.chess960;
            b.editor.reset();
            openPositionOnBoard(fen, chess960, TR("Position set up"), false);
            b.pgn.reset();
        }
    }
    ImGui::EndDisabled();
    if (keys_free) {
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", TR("Enter"));
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Cancel")) || (keys_free && b.editor && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
        b.editor.reset();
    if (keys_free) {
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", TR("Esc"));
    }
    ui::endCard();
    ImGui::EndChild();
}

void App::editorTransform(EditorTransform t) {
    auto& b = board_;
    if (!b.editor) openPositionEditor();
    auto& e = *b.editor;
    switch (t) {
        case EditorTransform::Mirror:
            editorMirror(e);
            e.said = TR("Mirrored: the castling rights that no longer fit are dropped.");
            break;
        case EditorTransform::Flip:
            editorFlip(e);
            e.said = TR("Turned top to bottom, the colours swapped: the side to move with them.");
            break;
        case EditorTransform::Swap:
            editorSwapColours(e);
            e.said = TR("The colours swapped where the men stand: no en passant left.");
            break;
    }
    e.fen_text = editorFen(e);
}

void App::editorChess960(int n) {
    auto& b = board_;
    if (!b.editor) openPositionEditor();
    auto& e = *b.editor;
    if (n < 0) n = static_cast<int>(std::random_device{}() % 960);
    e.chess960_n = n;
    (void)editorLoad(e, chess960Fen(n));
    e.chess960 = true;
    e.fen_text = editorFen(e);
    e.said     = trf("Chess960 start {}: castling as in Chess960.", n);
}

std::string App::freeBoardFen() const {
    PositionEditor e;
    if (board_.free_board) e.squares = *board_.free_board;
    return editorFen(e);
}

void App::openFreeBoard() {
    if (variantRefuses(VariantOff::Other)) return;  // a free board of chess's men (#215)
    auto& b          = board_;
    const auto board = boardAt(b.game, b.chess960, b.ply);
    std::array<chess::Piece, 64> pieces{};
    for (int i = 0; i < 64; ++i) pieces[static_cast<std::size_t>(i)] = board.at(chess::Square(i));
    b.free_board = pieces;
    b.free_pick.reset();
    b.editor.reset();
    page_ = Page::Board;
}

void App::drawFreeBoardColumn(float size) {
    auto& b      = board_;
    auto& pieces = *b.free_board;
    ImGui::TextDisabled("%s", TR("Free board: the men go anywhere, by hand; nothing is written in the notation."));
    BoardDecor decor;
    decor.flipped    = b.flip;
    decor.eval_white = -1.0f;
    chessBoardDisplay(decor);
    decor.selected      = b.free_pick;
    const bool dragging = b.free_drag && b.free_pick && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
    if (dragging) decor.lifted = b.free_pick;
    const ImVec2 top = ImGui::GetCursorScreenPos();
    drawBoard(atlas_, pieces, size, decor);
    const bool hovered = ImGui::IsItemHovered();
    const auto hover   = boardSquareAt(ImGui::GetMousePos(), top, size, decor);
    const auto at = [&](chess::Square sq) -> chess::Piece& { return pieces[static_cast<std::size_t>(sq.index())]; };
    // A man taken up and put down anywhere, taking what stands there; dragged off the board, it goes.
    if (hovered && hover && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        if (b.free_pick && *b.free_pick != *hover) {
            at(*hover) = std::exchange(at(*b.free_pick), chess::Piece(chess::Piece::NONE));
            b.free_pick.reset();
        } else if (at(*hover) != chess::Piece::NONE) {
            b.free_pick = *hover;
            b.free_drag = true;
        }
    }
    if (b.free_drag && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        b.free_drag = false;
        if (b.free_pick) {
            if (!hover) {
                at(*b.free_pick) = chess::Piece::NONE;
                b.free_pick.reset();
            } else if (*hover != *b.free_pick) {
                at(*hover) = std::exchange(at(*b.free_pick), chess::Piece(chess::Piece::NONE));
                b.free_pick.reset();
            }
        }
    }
    if (hovered && hover && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        at(*hover) = chess::Piece::NONE;
        b.free_pick.reset();
    }
    if (dragging && b.free_pick) drawDraggedPiece(atlas_, at(*b.free_pick), size);

    // What can be done with it: a diagram, the editor, a game from it if it can occur, the game back.
    const auto fen     = freeBoardFen();
    const auto problem = positionProblem(fen, false);
    if (ImGui::Button(TR("Copy the diagram"))) copyDiagram();
    ImGui::SetItemTooltip("%s", TR("The position as a picture in the clipboard · Ctrl+Shift+C"));
    ImGui::SameLine();
    if (ImGui::Button(TR("Edit the position##free"))) {
        PositionEditor e;
        e.squares  = pieces;
        e.free     = true;
        e.fen_text = editorFen(e);
        b.editor   = e;
        b.free_board.reset();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!problem.empty());
    if (ImGui::Button(TR("Play from this position"))) {
        b.free_board.reset();
        openPositionOnBoard(fen, false, TR("Position set up"), false);
        b.pgn.reset();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(TR("Back to the game##free"))) b.free_board.reset();
    if (!problem.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
        ImGui::TextUnformatted(trf("A position that cannot occur, kept as a diagram: {}", problem).c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
}

void App::drawBoardColumn(float size) {
    auto& b = board_;
    if (b.variantGame()) return drawVariantBoardColumn(size);  // its own board (#215, view_board_variant.cpp)
    const auto board = boardAt(b.game, b.chess960, b.ply);
    const auto stm   = board.sideToMove();
    // The men the user may pick: during the opponent's turn of a live game on Lichess, theirs (#84).
    const auto pick = boardForPicking(board);

    BoardDecor decor;
    decor.flipped = b.flip;
    if (b.ply > 0) decor.last_move = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
    if (chessBoard()) {
        chessBoardDisplay(decor);
        boardSlide(board, decor);
    }
    // The bar: the analysis of this position, else the score of the move that led to it.
    decor.eval_white    = 0.5f;
    const auto& lines   = b.analyser->lines();
    const auto position = analysisPosition(b.game, b.chess960, b.ply);
    // Fair play (#48): no engine's arrow nor evaluation under the lock, those of the search it stopped included: every
    // engine of the study Board while the aids are locked (#78), the engines' Board's while a game is played live.
    const bool hidden = engineGameHidesAids();  // a game against an engine (#83)
    const bool aids   = searchShown(chessBoard(), aidsLocked() || hidden, liveGameOn() != nullptr || hidden);
    const bool fresh  = aids && b.analyser->active() && b.analyser->position() == position && b.analyser->whole();
    if (chessBoard()) {
        pollBoardSounds();
        if (fresh) evalSwingSound(lines, board.hash());
    }
    // The study Board's engines side by side (#78): one arrow per move, in the colour of the first engine that plays
    // it, how many play it beside its start.
    const bool side_by_side = aids && chessBoard() && analysisEngines(b.settings).size() > 1;
    const auto side_arrows  = side_by_side ? sideBySideArrows(board, position) : std::vector<BoardArrow>{};
    if (fresh && !lines.empty() && lines.front().score) {
        decor.eval_white = barFraction(*lines.front().score, stm);
    } else {
        for (int i = b.ply - 1; i >= 0; --i) {
            const auto& m = b.game.moves[static_cast<std::size_t>(i)];
            if (m.book || !m.score) continue;
            decor.eval_white = barFraction(*m.score, m.mover);
            break;
        }
    }
    if (!boardShowsBar()) decor.eval_white = -1.0f;  // hidden (#246)
    // Without the board's analysis, each analysis of the game's best move here, in its colour.
    const bool on_main = b.line < 0 || boardMainPly() == b.ply;
    if (!fresh && side_arrows.empty() && b.settings.arrows && on_main) {
        const auto reviews = shownReviews();
        for (std::size_t i = reviews.size(); i-- > 0;) {
            const auto& positions = reviews[i]->positions;
            if (static_cast<std::size_t>(b.ply) >= positions.size() ||
                positions[static_cast<std::size_t>(b.ply)].best.empty())
                continue;
            const auto moves = legalPrefix(board, {positions[static_cast<std::size_t>(b.ply)].best}, 1);
            if (!moves.empty()) {
                auto colour = reviewColour(i, reviews[i]->engine);
                colour      = (colour & ~IM_COL32_A_MASK) | (IM_COL32(0, 0, 0, 170) & IM_COL32_A_MASK);
                decor.arrows.push_back({moves.front(), colour});
            }
        }
    }
    // The practical moves while their card shows (#94): the engine's best in grey, the practical move in blue, in place
    // of the engines' arrows.
    const bool practical = aids && chessBoard() && practical_arrows_ && practical_arrows_->position == board.hash() &&
                           practical_arrows_->frame >= ImGui::GetFrameCount() - 1;
    if (practical) {
        const auto best = legalPrefix(board, {practical_arrows_->best}, 1);
        const auto move = legalPrefix(board, {practical_arrows_->practical}, 1);
        if (!best.empty() && practical_arrows_->best != practical_arrows_->practical)
            decor.arrows.push_back({best.front(), IM_COL32(110, 116, 128, 180)});
        if (!move.empty()) decor.arrows.push_back({move.front(), IM_COL32(47, 111, 222, 210)});
    } else if (side_by_side && b.settings.arrows) {
        decor.arrows.insert(decor.arrows.end(), side_arrows.begin(), side_arrows.end());
    } else if (fresh && b.settings.arrows) {
        // The first move of each line, the best on top; as many as the analysis shows, while every move is weighed
        // too (#198).
        const auto shown_lines = std::min<std::size_t>(lines.size(), std::max(1, b.settings.analysis.multipv));
        for (int i = static_cast<int>(shown_lines) - 1; i >= 0; --i) {
            const auto moves = legalPrefix(board, lines[static_cast<std::size_t>(i)].pv, 1);
            if (!moves.empty()) decor.arrows.push_back({moves.front(), arrowColour(i)});
        }
    }
    decor.selected = b.selected;
    if (b.selected) {
        for (const auto& m : movesFrom(pick, *b.selected)) decor.targets.push_back(shownTarget(m));
    } else if (b.move_typed && chessBoard()) {
        // A move being typed (#66): where the moves offered go, and the one Enter plays, in the accent's blue.
        const auto typed = typedMoves(pick, typedMoveText(), i18n::language());  // its times aside (#166)
        for (const auto& m : typed) decor.targets.push_back(shownTarget(m.move));
        if (b.move_choice >= 0 && b.move_choice < static_cast<int>(typed.size()) &&
            b.move_choice_of == b.move_typed->data())
            decor.arrows.push_back({typed[static_cast<std::size_t>(b.move_choice)].move, IM_COL32(47, 111, 222, 190)});
    }
    // The move the repair panel chose for a score sheet's first move waiting (#166), in the accent's blue.
    if (const auto repair = repairArrow(board)) decor.arrows.push_back({*repair, IM_COL32(47, 111, 222, 190)});
    // A game on Lichess (#84): a move made in advance, dashed; by correspondence, the move waiting for Enter.
    if (onlineShown() && b.line < 0 && b.ply == static_cast<int>(b.game.moves.size())) {
        if (online_game_->premove) decor.arrows.push_back({*online_game_->premove, IM_COL32(47, 111, 222, 160), true});
        if (online_game_->held) decor.arrows.push_back({*online_game_->held, IM_COL32(47, 111, 222, 210)});
    }
    // A piece dragged: off its square in 2D, a ghost of it in 3D; where it would land, tinted.
    const bool dragging = b.drag && b.drag->moved && b.selected == b.drag->from;
    if (dragging) {
        decor.lifted = b.drag->from;
        if (b.drag_over && std::find(decor.targets.begin(), decor.targets.end(), *b.drag_over) != decor.targets.end())
            decor.drop = b.drag_over;
    }
    // The threat, in red.
    if (aids && b.threat_on && !b.threat.lines().empty() && !b.threat.lines().front().pv.empty()) {
        if (const auto position = threatPosition(); position && b.threat.position() == *position) {
            auto passed = board;
            passed.makeNullMove();
            if (const auto moves = legalPrefix(passed, {b.threat.lines().front().pv.front()}, 1); !moves.empty())
                decor.arrows.push_back({moves.front(), IM_COL32(205, 40, 40, 200)});
        }
    }
    // A game against an engine (#83): the ladder of hints on the position it is for (#209), the piece ringed in blue,
    // then the move in a green arrow; the move the warning holds in orange, the move weighed dashed.
    if (engine_game_ && b.line < 0 && b.ply == engine_game_->hint_ply) {
        const auto& ladder = engine_game_->ladder;
        if (ladder.moveShown())
            decor.arrows.push_back({*ladder.move, IM_COL32(40, 160, 80, 210)});
        else if (ladder.ringShown())
            decor.rings.push_back({*ladder.piece, IM_COL32(47, 111, 222, 235)});
    }
    liveGuessDecor(decor);  // a live game's next move guessed, in blue (#210)
    if (engine_game_ && b.line < 0 && b.ply == static_cast<int>(b.game.moves.size())) {
        if (engine_game_->held) {
            const auto held = engine_game_->held->move;
            decor.tints.push_back({held.from(), IM_COL32(236, 140, 52, 150)});
            decor.tints.push_back({shownTarget(held), IM_COL32(236, 140, 52, 150)});
            decor.arrows.push_back({held, IM_COL32(236, 140, 52, 210)});
        } else if (engine_game_->pending) {
            decor.arrows.push_back({*engine_game_->pending, IM_COL32(47, 111, 222, 170), true});
        }
    }
    // The tree's move under the mouse or chosen (the Chess space's Tree tab), in the accent's blue.
    if (chessBoard() && tree_arrow_ && tree_arrow_->position == board.hash())
        decor.arrows.push_back({tree_arrow_->move, IM_COL32(47, 111, 222, 190)});
    // The arrows and squares of the theory note under the mouse in the Tree tab (#77), lighter than the game's own.
    if (chessBoard() && theory_marks_ && theory_marks_->frame >= ImGui::GetFrameCount() - 1 &&
        theory_marks_->position == board.hash()) {
        for (const auto& a : theory_marks_->arrows)
            if (a.from >= 0 && a.to >= 0)
                decor.arrows.push_back(
                    {chess::Move::make<chess::Move::NORMAL>(chess::Square(a.from), chess::Square(a.to)),
                     (markColour(a.colour, false) & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 150)});
        for (const auto& q : theory_marks_->squares)
            if (q.from >= 0) decor.tints.push_back({chess::Square(q.from), markColour(q.colour, true)});
    }
    // The marks of the move shown, and the arrow being drawn (the Chess space).
    if (chessBoard()) {
        const MoveNotes& notes = b.ply > 0 ? b.game.moves[static_cast<std::size_t>(b.ply - 1)].notes : b.start_notes;
        const auto* arrows     = &notes.arrows;
        const auto* squares    = &notes.squares;
        // A lesson played back (#186): the arrows and squares of its step, as they were drawn then.
        if (const auto* step = lessonStepShown()) {
            arrows  = &step->arrows;
            squares = &step->squares;
        }
        for (const auto& a : *arrows)
            if (a.from >= 0 && a.to >= 0)
                decor.arrows.push_back(
                    {chess::Move::make<chess::Move::NORMAL>(chess::Square(a.from), chess::Square(a.to)),
                     markColour(a.colour, false)});
        for (const auto& s : *squares)
            if (s.from >= 0) decor.tints.push_back({chess::Square(s.from), markColour(s.colour, true)});
        if (b.mark_from && b.mark_hover && *b.mark_hover != *b.mark_from)
            decor.arrows.push_back({chess::Move::make<chess::Move::NORMAL>(*b.mark_from, *b.mark_hover),
                                    (markColour(markColourKey(), false) & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 120)});
    }
    if (b.ply > 0) {
        const auto& m = b.game.moves[static_cast<std::size_t>(b.ply - 1)];
        // The move's judgement on its square.
        if (on_main && static_cast<std::size_t>(b.ply - 1) < b.judged.size()) {
            const auto j = b.judged[static_cast<std::size_t>(b.ply - 1)].judgement;
            if (j != Judgement::None)
                decor.badge = BoardBadge{shownTarget(m.move), judgementMark(j), judgementBadgeColour(j)};
        }
        // The reply the engine that played it expected, in dashes: its PV's second move.
        if (b.settings.arrows && !m.pv.empty()) {
            std::istringstream pv(m.pv);
            std::string first, reply;
            if (pv >> first >> reply) {
                if (const auto moves = legalPrefix(board, {reply}, 1); !moves.empty())
                    decor.arrows.insert(decor.arrows.begin(), {moves.front(), IM_COL32(60, 64, 74, 190), true});
            }
        }
    }

    // A line shown on the board instead of the game: its last position, framed.
    std::optional<LineBoard> line_board;
    int line_ply = 0, line_total = 0;
    if (b.preview) {
        auto at    = boardAt(b.game, b.chess960, std::clamp(b.preview->ply, 0, static_cast<int>(b.game.moves.size())));
        auto moves = legalPrefix(at, b.preview->moves, b.preview->moves.size());
        line_total = static_cast<int>(moves.size());
        line_ply   = b.preview->moves_played < 0 ? line_total : std::min(b.preview->moves_played, line_total);
        moves.resize(static_cast<std::size_t>(line_ply));
        for (const auto& mv : moves) at.makeMove(mv);
        line_board.emplace(at);
        const float bar  = decor.eval_white;  // kept: the board does not move
        decor            = BoardDecor{};
        decor.flipped    = b.flip;
        decor.eval_white = bar;
        if (!moves.empty()) decor.last_move = moves.back();
        decor.frame = ui::ACCENT;
    }
    const chess::Board& shown = line_board ? *line_board : board;

    if (chessBoard()) {
        const bool outside = appearance::current().coordinates == appearance::Coordinates::Outside;
        drawOverlayBar(size + boardBarSpace(size) + (outside ? coordinatesMargin(size) : 0.0f));
        if (!line_board) boardOverlays(board, decor, lines, fresh);
        if (!line_board) eboardDecor(decor);  // the squares an electronic board differs on (#132)
    }

    // The warning before a losing move (#209), over the board while the move is held; the pause's band (#218).
    if (!line_board) drawEngineWarning(size);
    if (!line_board) drawEnginePause(size);
    const bool strips = boardStrips() && !line_board;
    std::vector<std::optional<int64_t>> clocks;
    const ImVec2 above = ImGui::GetCursorScreenPos();  // the room of the player strip over the board
    const auto top_side = b.flip ? chess::Color::WHITE : chess::Color::BLACK;
    if (strips) {
        clocks = moveClocks(b.game);
        drawPlayerStrip(top_side, size, clocks);
    } else if (boardStrips()) {
        ImGui::Dummy(ImVec2(size, ImGui::GetFrameHeight()));
    }
    drawEngineRemark(size, top_side, !line_board);  // the opponent's remark under its name (#220)
    const ImVec2 top = ImGui::GetCursorScreenPos();
    if (appearance::current().board3d.on && board3d_.available()) {
        board3d_.setMarks(chessBoard() ? Board3d::Marks::A : Board3d::Marks::Off);
        const auto input = board3d_.draw(shown, size, decor);
        board_hover_     = line_board ? std::nullopt : input.hovered;  // Ctrl+K "This manoeuvre"
        if (chessBoard() && !line_board) {
            b.mark_from  = input.marking;
            b.mark_hover = input.hovered;
            if (input.marked) boardMark(input.marked->first, input.marked->second);
            if (input.clicked && !b.selected && board.at(*input.clicked) == chess::Piece::NONE) boardClearMarks();
        }
        if (line_board && (input.clicked || input.right_click)) {
            b.preview.reset();
        } else {
            boardPointer(pick, input.clicked, input.hovered, input.right_click);
        }
    } else {
        if (!appearance::current().board3d.on) board3d_.release();
        drawBoard(atlas_, shown, size, decor);
        const auto hover = boardSquareAt(ImGui::GetMousePos(), top, size, decor);
        board_hover_     = line_board || !ImGui::IsItemHovered() ? std::nullopt : hover;  // Ctrl+K "This manoeuvre"
        // The wheel through the moves, when asked (#187): taken from the page, which no longer scrolls under it.
        if (chessBoard() && b.settings.wheel_moves && !line_board && ImGui::IsItemHovered()) {
            ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
            if (const float wheel = ImGui::GetIO().MouseWheel; wheel != 0)
                b.ply = stepPly(wheel < 0 ? NavStep::Next : NavStep::Previous, b.ply,
                                static_cast<int>(b.game.moves.size()));
        }
        const bool left  = ImGui::IsItemClicked(ImGuiMouseButton_Left),
                   right = ImGui::IsItemClicked(ImGuiMouseButton_Right);
        // The right button: a square's mark where it is released on the square it pressed, an arrow elsewhere.
        if (chessBoard() && !line_board) {
            if (right && hover) b.mark_from = hover;
            if (b.mark_from) {
                b.mark_hover = hover;
                if (!ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
                    if (hover) boardMark(*b.mark_from, *hover);
                    b.mark_from.reset();
                    b.mark_hover.reset();
                }
            }
            if (left && hover && !b.selected && board.at(*hover) == chess::Piece::NONE) boardClearMarks();
        }
        if (line_board && (left || right)) {
            b.preview.reset();
        } else {
            boardPointer(pick, left ? hover : std::nullopt, hover, right);
        }
        // The piece dragged, at the pointer.
        if (dragging && b.drag) drawDraggedPiece(atlas_, board.at(b.drag->from), size);
    }
    // The evaluation bar (#246): its tooltip, and a right click on it offers to hide it.
    if (chessBoard() && decor.eval_white >= 0.0f) {
        const ImVec2 m    = ImGui::GetMousePos();
        const bool on_bar = ImGui::IsWindowHovered() && m.x >= top.x && m.x < top.x + evalBarSpace(size) &&
                            m.y >= top.y && m.y < top.y + size;
        if (on_bar && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            ImGui::OpenPopup("##eval_bar_menu");
        else if (on_bar && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
            ImGui::SetTooltip("%s", TR("The evaluation bar: the analysis's score, else that of the last move that has "
                                       "one. Right click: hide it."));
    }
    drawEvalBarMenu();
    drawPromotionPopup(pick);  // the piece a pawn becomes
    // A counted game paused (#218, #217): its board hidden, as a game adjourned under seal.
    if (engine_game_ && !line_board && pauseHidesBoard(engine_game_->kept, engineGamePaused())) {
        auto* dl      = ImGui::GetWindowDrawList();
        const float x = top.x + boardBarSpace(size);
        dl->AddRectFilled(ImVec2(x, top.y), ImVec2(x + size, top.y + size), ui::CARD_BG);
        const char* text = TR("Hidden during the pause");
        const ImVec2 ts  = ImGui::CalcTextSize(text);
        dl->AddText(ImVec2(x + (size - ts.x) / 2, top.y + (size - ts.y) / 2), ui::MUTED, text);
    }

    if (strips)
        drawPlayerStrip(~top_side, size, clocks);
    else if (boardStrips())
        ImGui::Dummy(ImVec2(size, ImGui::GetFrameHeight()));
    drawEngineRemark(size, ~top_side, !line_board);  // the board turned: the opponent at the bottom (#220)
    drawEnginePeriod(size);  // a game with periods or a delay: the user's period (#218)
    const float info_left = ImGui::GetCursorPosX();
    const ImVec2 info_at  = ImGui::GetCursorScreenPos();
    drawBoardInfo(atlas_, board, size, 0);
    // The name of the game's opening at the right of the line, whatever the Tree tab's source (#176).
    if (chessBoard() && boardOpeningNamed()) {
        ImGui::SameLine(0, px(16));
        drawBoardOpeningName(std::max(px(40), size - (ImGui::GetCursorPosX() - info_left)), true);
    }

    // What the line is: over the board's corner in the Engines space; in the Chess space beside the board, where it
    // hides no square, in the room of the player strip over it (left empty while a line is shown) or, without the
    // strips, over the line under it (the game's position, not the line's).
    if (line_board && b.preview) {
        auto* dl   = ImGui::GetWindowDrawList();
        auto label = b.preview->label + (b.preview->hover ? ""
                                                          : fmt::format("  ·  {}/{}  ·  {}", line_ply, line_total,
                                                                        TR("Esc or a click: the game")));
        ImVec2 ts  = ImGui::CalcTextSize(label.c_str());
        ImVec2 p0(top.x + boardBarSpace(size) + px(8), top.y + px(8));
        float h = ts.y + px(8), w = ts.x + px(16);
        int alpha = 215;
        if (chessBoard()) {
            const float room = size - boardBarSpace(size) - px(16);  // as wide as the board at most, then "…"
            if (ts.x > room) {
                while (!label.empty() && ImGui::CalcTextSize((label + "…").c_str()).x > room) {
                    while (!label.empty() && (static_cast<unsigned char>(label.back()) & 0xC0) == 0x80)
                        label.pop_back();
                    if (!label.empty()) label.pop_back();
                }
                label += "…";
                ts = ImGui::CalcTextSize(label.c_str());
            }
            const bool over_strip = boardStrips();  // else over the whole line
            p0    = over_strip ? ImVec2(top.x + boardBarSpace(size), above.y) : ImVec2(info_at.x, info_at.y - px(2));
            h     = over_strip ? ImGui::GetFrameHeight() : ImGui::GetTextLineHeight() + px(4);
            w     = over_strip ? ts.x + px(16) : size;
            alpha = over_strip ? 215 : 255;
        }
        dl->AddRectFilled(p0, ImVec2(p0.x + w, p0.y + h), IM_COL32(20, 24, 32, alpha), px(6));
        dl->AddText(ImVec2(p0.x + px(8), p0.y + (h - ts.y) / 2), IM_COL32(240, 243, 248, 255), label.c_str());
    }
    // The bar just hidden (#246): how to bring it back, over the line under the board until a move is made.
    if (eval_bar_note_pending_) {
        eval_bar_note_         = board.hash();
        eval_bar_note_pending_ = false;
    }
    if (eval_bar_note_ && (boardShowsBar() || *eval_bar_note_ != board.hash())) eval_bar_note_.reset();
    if (eval_bar_note_ && !(line_board && b.preview)) {
        auto* dl = ImGui::GetWindowDrawList();
        const auto label =
            fittedText(TR("Evaluation bar hidden: Ctrl+K or Settings › Appearance brings it back."), size - px(16));
        const ImVec2 ts = ImGui::CalcTextSize(label.c_str());
        const ImVec2 p0(info_at.x, info_at.y - px(2));
        const float h = ImGui::GetTextLineHeight() + px(4);
        dl->AddRectFilled(p0, ImVec2(p0.x + size, p0.y + h), IM_COL32(20, 24, 32, 255), px(6));
        dl->AddText(ImVec2(p0.x + px(8), p0.y + (h - ts.y) / 2), IM_COL32(240, 243, 248, 255), label.c_str());
    }

    // Through the moves, back to the move being played while a game from here goes on, and the position as text.
    const int total = static_cast<int>(b.game.moves.size());
    const bool live = (b.match && b.match_state.running && b.watching) || onlineShown() || botShown();
    if (setup_.nav_buttons || (live && b.ply < total)) {
        const float copy = ImGui::CalcTextSize(TR("Copy FEN")).x + ImGui::GetStyle().FramePadding.x * 2 +
                           ImGui::GetStyle().ItemSpacing.x;
        // A line shown on the board: the buttons go through it, as the keys do.
        const bool line  = b.preview && !b.preview->hover;
        const auto click = drawBoardNav("##board_nav", line ? line_ply : b.ply, line ? line_total : total, b.flip,
                                        setup_.nav_buttons, live && !line, size - copy, !chessBoard());
        stepBoard(click.step, total);
        if (click.hide) {
            setup_.nav_buttons = false;
            saveSetupSoon();
        }
        ImGui::SameLine();
    }
    if (chessBoard() && !live) drawReplayControls();  // the game replayed by itself (#196)
    // From one judged move to the next.
    if (std::any_of(b.judged.begin(), b.judged.end(), [](const auto& j) { return j.judgement != Judgement::None; })) {
        const int prev = judgedPly(-1), next = judgedPly(1);
        ImGui::BeginDisabled(prev < 0);
        if (ImGui::Button("< ?##prev_judged")) showBoardLine(-1, prev);
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", chessBoard()
                                        ? TR("Alt+Shift+N: the previous move the analysis marked (?!, ?, ?\?).")
                                        : TR("Shift+N: the previous move the analysis marked (?!, ?, ?\?)."));
        ImGui::SameLine(0, px(2));
        ImGui::BeginDisabled(next < 0);
        if (ImGui::Button("? >##next_judged")) showBoardLine(-1, next);
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", chessBoard() ? TR("Alt+N: the next move the analysis marked (?!, ?, ?\?).")
                                                 : TR("N: the next move the analysis marked (?!, ?, ?\?)."));
        ImGui::SameLine();
    }
    if (ImGui::Button(TR("Copy FEN"))) ImGui::SetClipboardText(board.getFen().c_str());
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", board.getFen().c_str());
    ImGui::SameLine();
    drawToLichessMenu();  // the position, the game, to lichess.org (#54)
    // The study Board's game as a page to replay, a diagram, a GIF or a PDF (#93).
    if (chessBoard()) {
        const char* label = TR("Export…");
        ui::sameLineOrWrap(ImGui::GetFrameHeight() * 0.42f + ImGui::CalcTextSize(label).x +
                           ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetStyle().ItemInnerSpacing.x);
        if (ui::iconButton("board_export", ui::Icon::Share, label)) openBoardExport();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s",
                              TR("The game as a page to replay, a diagram, an animated GIF or a PDF. Ctrl+Shift+C "
                                 "copies the diagram of the position."));
    }
    if (b.line >= 0) {
        ImGui::SameLine();
        if (ImGui::Button(TR("Back to the game"))) showBoardLine(-1, boardMainPly());
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The game's position this variation leaves it at; the variation stays in the "
                                       "moves."));
    }
    drawBoardBackButton();
    drawToLichessResult(size);  // a game shared, a position played out (#54)
    if (chessBoard()) {
        drawLessonBar(size);                        // a lesson being recorded (#186)
        if (!lesson_rec_) drawVideoControls(size);  // a video attached to the game, or a lesson played back (#186)
    }
}

void App::drawBoardBackButton() {
    if (boardBackToMosaic() && !tvOnBoard()) {  // a game followed from a mosaic; Lichess TV's card has it (#86)
        const char* back = TR("Back to the mosaic");
        ui::sameLineOrWrap(back);
        if (ui::iconButton("board_back", ui::Icon::Back, back)) backToMosaic();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Esc"));
    } else if (board_back_ && !tvOnBoard()) {
        const bool dossier    = board_back_->dossier && dossier_;
        const bool crosstable = board_back_->crosstable && crosstable_;  // #92
        const bool report     = board_back_->report && opening_report_;  // #91
        const bool text       = board_back_->text && db_reader_;         // #163
        const char* back      = dossier                                 ? TR("Back to the dossier")
                                : crosstable                            ? TR("Back to the crosstable")
                                : report                                ? TR("Back to the report")
                                : text                                  ? TR("Back to the text")
                                : board_back_->page == Page::Tournament ? TR("Back to the tournament")
                                : board_back_->page == Page::Books      ? TR("Back to the books")
                                                                        : TR("Back");
        ui::sameLineOrWrap(back);
        if (ui::iconButton("board_back", ui::Icon::Back, back)) {
            page_ = board_back_->page;
            if (board_back_->tab) tab_request_ = board_back_->tab;
            if (dossier) {  // the player's dossier again, over the page it was opened from (#90)
                dossier_->shown = true;
                dossier_->over  = page_;
            }
            if (report) {  // the opening report again, over the Board page (#91)
                opening_report_->shown = true;
                opening_report_->over  = page_;
            }
            board_back_.reset();
        }
    }
}

void App::drawPromotionPopup(const chess::Board& board) {
    auto& b = board_;
    if (!ImGui::BeginPopup("##promotion")) {
        b.promotion.reset();
        return;
    }
    static constexpr chess::PieceType types[] = {chess::PieceType::QUEEN, chess::PieceType::ROOK,
                                                 chess::PieceType::BISHOP, chess::PieceType::KNIGHT};
    for (const auto type : types) {
        ImVec2 uv0, uv1;
        atlas_.uv(chess::Piece(type, board.sideToMove()), uv0, uv1);
        ImGui::PushID(static_cast<int>(type));
        if (ImGui::ImageButton("##piece", atlas_.texture(px(44)), ImVec2(px(44), px(44)), uv0, uv1) && b.promotion) {
            for (const auto& m : movesFrom(board, b.promotion->from())) {
                if (shownTarget(m) == shownTarget(*b.promotion) && m.typeOf() == chess::Move::PROMOTION &&
                    m.promotionType() == type) {
                    boardMove(m);
                }
            }
            b.promotion.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopID();
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::EndPopup();
}

void App::drawBoardAnalysis() {
    if (aidsLocked()) {  // fair play (#48): no analysis of a locked position, nor of any while a live game lasts
        drawFairPlayBanner();
        return;
    }
    if (board_.variantGame()) return drawVariantAnalysis();  // by an engine that knows the variant (#215)
    // No engine in the library: the card that offers one (M9, board 2).
    if (engines_.empty()) {
        drawFirstEngineCard(
            TR("The analysis, the game's review, the questions and the assistant's comments need an "
               "engine."));
        return;
    }
    auto& b          = board_;
    auto& s          = b.settings.analysis;
    auto& a          = *b.analyser;
    bool changed     = false;
    const auto board = boardAt(b.game, b.chess960, b.ply);

    ui::beginCard("board_analysis");
    if (chessBoard()) {  // its button is on the page's title line
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Analysis"));
    } else {
        if (ui::iconButton("board_analyse", b.analysing ? ui::Icon::Stop : ui::Icon::Analyse,
                           b.analysing ? TR("Stop the analysis") : TR("Analyse")))
            setBoardAnalysis(!b.analysing);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("A: an engine of the library analyses the position."));
        ImGui::SameLine(0, px(4));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("A");
    }
    ImGui::SameLine();
    // The engine, among those of the library.
    ImGui::SetNextItemWidth(px(170));
    if (ImGui::BeginCombo("##analysis_engine", s.engine.empty() ? TR("Choose an engine") : s.engine.c_str(),
                          ImGuiComboFlags_HeightLargest)) {
        std::vector<std::string> names, more;
        for (const auto& e : engines_) {
            if (e.inactive && e.name != s.engine) continue;
            names.push_back(e.name);
            more.push_back(engineSearchText(e));
        }
        if (const int i = ui::searchComboItems(names, s.engine, &more); i >= 0 && names[i] != s.engine) {
            s.engine = names[i];
            saveBoardSettings();
            // Another engine: the one running ends, the new one starts if the analysis runs.
            a.stop();
            b.threat.stop();
            if (b.analysing) setBoardAnalysis(true);
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", TR("The engine of the library that searches the position shown. Its options other "
                                   "than those beside are the library's, sent as a game sends them."));
    }
    ui::topic(guide::topics::Analysis);
    // Stopped, the engine stays started for the next search, its memory held: this ends it.
    ImGui::SameLine(0, px(4));
    if (ui::iconOnlyButton("##analysis_unload", ui::Icon::Unload,
                           TR("Unload the engine: it ends and frees its memory. Analyse starts it again."),
                           a.active() || b.threat.active())) {
        unloadBoardEngines();
    }

    // Threads, hash and lines, folded into one line: a click opens them. The row wraps where the card is narrow.
    {
        const auto summary = trf("{} · {} · {}", trn("{} thread", "{} threads", s.threads, s.threads),
                                 s.hash > 0 ? fmt::format("{} MB", s.hash) : std::string(TR("hash of the engine")),
                                 trn("{} line", "{} lines", s.multipv, s.multipv));
        ui::sameLineOrWrap(ImGui::CalcTextSize(summary.c_str()).x + ImGui::GetFrameHeight() +
                           ImGui::GetStyle().FramePadding.x * 2);
        if (ui::iconButton("analysis_settings", ui::Icon::Settings, summary.c_str()))
            ImGui::OpenPopup("##analysis_settings_popup");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", TR("This analysis's own threads, hash and lines: they change neither the engine in "
                                       "the library nor a tournament."));
        }
        if (ImGui::BeginPopup("##analysis_settings_popup")) {
            const auto number = [&](const char* id, const char* label, int& value, int lo, int hi, const char* tip) {
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(label);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
                ImGui::SameLine(px(90));
                ImGui::SetNextItemWidth(px(80));
                if (ui::inputInt(id, &value)) {
                    value   = std::clamp(value, lo, hi);
                    changed = true;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
            };
            number("##analysis_threads", TR("Threads"), s.threads, 1, std::max(1, topology_.logical),
                   TR("The threads of the analysis: they count in the core budget, with a tournament's games."));
            number("##analysis_hash", TR("Hash"), s.hash, 0, 1 << 20, TR("MB; 0: the engine's own."));
            number("##analysis_lines", TR("Lines"), s.multipv, 1, 10, TR("How many best moves are shown (MultiPV)."));
            ImGui::TextDisabled("%s", TR("this analysis only"));
            ImGui::EndPopup();
        }
    }
    if (changed) {
        saveBoardSettings();
        a.update(s);
        auto one    = s;
        one.multipv = 1;
        b.threat.update(one);
    }
    // The threat: the opponent's best move, were it to move again.
    ui::sameLineOrWrap(ImGui::CalcTextSize(TR("Threat")).x + ImGui::GetStyle().FramePadding.x * 2 + px(4) +
                       ImGui::CalcTextSize("X").x);
    {
        const bool on = b.threat_on;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ui::SELECT);
        if (ImGui::SmallButton(TR("Threat"))) setBoardThreat(!b.threat_on);
        if (on) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", TR("X: the opponent's best move if it could move again, as a red arrow (another "
                                       "process of the engine, its threads counted)."));
        }
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("X");
    }
    // Its place among the cores, at the right.
    {
        const int threads = boardThreads();
        const int busy    = tournamentThreads();
        auto chip         = trf("{} / {} threads", threads, topology_.logical);
        if (busy > 0) chip += " · " + trf("tournament on {}", busy);
        const float width = ImGui::CalcTextSize(chip.c_str()).x;
        ui::sameLineOrWrap(width + px(8), px(8));
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - width - px(4)));
        ImGui::AlignTextToFramePadding();
        if (busy > 0)
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", chip.c_str());
        else
            ImGui::TextDisabled("%s", chip.c_str());
        if (ImGui::IsItemHovered()) {
            std::string tip = TR("The threads the analysis and the games of this page use now, out of the machine's.");
            if (busy > 0)
                tip += "\n" + trf("A tournament is running: the analysis competes with its games ({} threads).", busy);
            ImGui::SetTooltip("%s", tip.c_str());
        }
    }

    // How the search goes.
    const auto stm = board.sideToMove();
    if (a.state() == Analyser::State::Failed) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
        ImGui::TextWrapped("%s", a.error().c_str());
        ImGui::PopStyleColor();
    } else if (!a.active()) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", TR("Press A, or Analyse, for the engine's best moves here."));
        ImGui::PopTextWrapPos();
    } else if (!hasMoves(board)) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", TR("The game is over in this position: go back in its moves to analyse it."));
        ImGui::PopTextWrapPos();
    } else if (a.state() == Analyser::State::Starting) {
        ImGui::TextDisabled("%s", trf("Starting {}…", a.engine()).c_str());
    } else {
        const auto& lines = a.lines();
        const bool fresh  = a.position() == analysisPosition(b.game, b.chess960, b.ply);
        if (!fresh) {
            ImGui::TextDisabled("%s", b.analysing ? "…" : TR("Not this position."));
        } else if (!lines.empty()) {
            // The search in figures.
            const auto& best = lines.front();
            const std::array<std::pair<const char*, std::string>, 6> tiles{
                {{TR("Depth"), fmt::format("{}/{}", best.depth, best.seldepth)},
                 {TR("Nodes"), ui::formatCount(best.nodes)},
                 {TR("Speed"), ui::formatCount(best.nps) + "/s"},
                 {TR("Time"), ui::formatClock(best.time_ms)},
                 {TR("TB hits"), ui::formatCount(best.tbhits)},
                 {TR("Hash"), best.hashfull >= 0 ? fmt::format("{} %", best.hashfull / 10) : std::string("–")}}};
            const float gap = px(4);
            const float w   = (ImGui::GetContentRegionAvail().x - gap * 5) / 6;
            const float h   = ImGui::GetTextLineHeight() * 2.1f + px(6);
            auto* dl        = ImGui::GetWindowDrawList();
            const ImVec2 at = ImGui::GetCursorScreenPos();
            const ImU32 tile =
                ui::currentTheme() == ui::Theme::Light ? IM_COL32(243, 245, 248, 255) : IM_COL32(32, 36, 43, 255);
            for (std::size_t i = 0; i < tiles.size(); ++i) {
                const ImVec2 p0(at.x + static_cast<float>(i) * (w + gap), at.y);
                dl->AddRectFilled(p0, ImVec2(p0.x + w, p0.y + h), tile, px(5));
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.7f, ImVec2(p0.x + px(7), p0.y + px(3)),
                            ui::MUTED, tiles[i].first);
                dl->AddText(ImVec2(p0.x + px(7), p0.y + h - ImGui::GetTextLineHeight() - px(3)),
                            ImGui::GetColorU32(ImGuiCol_Text), tiles[i].second.c_str());
            }
            ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, h));
            if (best.wdl) {
                // The best line's chances, White's.
                auto wdl = *best.wdl;
                if (stm == chess::Color::BLACK) std::swap(wdl[0], wdl[2]);
                wdlLine(wdl);
            }
        }
        if (fresh) {
            const auto* figurines = appearance::current().figurines ? &atlas_ : nullptr;
            const float badge_w   = ImGui::CalcTextSize("+00.00").x + px(10);
            const float depth_w   = ImGui::CalcTextSize("d00").x + px(8);
            for (std::size_t i = 0; i < lines.size(); ++i) {
                const auto& line = lines[i];
                if (line.pv.empty()) continue;
                ImGui::PushID(static_cast<int>(i));
                // Its score, White's, the best one set apart; its depth; its moves on two lines at most.
                const auto score = whiteScoreText(line, stm);
                const ImVec2 p   = ImGui::GetCursorScreenPos();
                auto* dl         = ImGui::GetWindowDrawList();
                const float lh   = ImGui::GetTextLineHeight() + px(7);
                const ImU32 bg   = i == 0 ? (ui::currentTheme() == ui::Theme::Light ? IM_COL32(250, 251, 253, 255)
                                                                                    : IM_COL32(230, 234, 240, 255))
                                          : (ui::currentTheme() == ui::Theme::Light ? IM_COL32(236, 239, 244, 255)
                                                                                    : IM_COL32(40, 45, 54, 255));
                const ImU32 fg   = i == 0 && ui::currentTheme() != ui::Theme::Light ? IM_COL32(29, 35, 48, 255)
                                                                                    : ImGui::GetColorU32(ImGuiCol_Text);
                dl->AddRectFilled(ImVec2(p.x, p.y + px(2)), ImVec2(p.x + badge_w - px(6), p.y + lh - px(3)), bg, px(4));
                if (i == 0)
                    dl->AddRect(ImVec2(p.x, p.y + px(2)), ImVec2(p.x + badge_w - px(6), p.y + lh - px(3)), ui::CARD_BD,
                                px(4));
                const ImVec2 ts = ImGui::CalcTextSize(score.c_str());
                dl->AddText(ImVec2(p.x + (badge_w - px(6) - ts.x) / 2, p.y + (lh - ts.y) / 2), fg, score.c_str());
                dl->AddText(ImVec2(p.x + badge_w, p.y + (lh - ts.y) / 2), ui::MUTED,
                            fmt::format("d{}", line.depth).c_str());
                ImGui::SetCursorScreenPos(ImVec2(p.x + badge_w + depth_w, p.y));
                const auto items = lineItems(board, line.pv, 24);
                const auto ev    = drawNotation("##line", items, ImGui::GetContentRegionAvail().x, figurines, 2);
                // Hovered: the position after that move, on the board; clicked: the line played up to it.
                if (ev.hovered >= 0) {
                    BoardPreview preview;
                    preview.ply = preview.at = b.ply;
                    preview.moves.assign(
                        line.pv.begin(),
                        line.pv.begin() +
                            std::min<std::size_t>(line.pv.size(), static_cast<std::size_t>(ev.hovered) + 1));
                    preview.label     = pvToSan(board, preview.moves, preview.moves.size());
                    preview.hover     = true;
                    b.preview         = std::move(preview);
                    b.preview_hovered = true;
                    ImGui::SetTooltip("%s", TR("Click: the line played up to this move. Scores are White's."));
                }
                if (ev.clicked >= 0) {
                    for (const auto& m : legalPrefix(board, line.pv, static_cast<std::size_t>(ev.clicked) + 1))
                        boardPlay(m);
                    b.preview.reset();
                }
                ImGui::PopID();
            }
            // The threat.
            if (b.threat_on) {
                const auto& t = b.threat.lines();
                ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
                if (board.inCheck())
                    ImGui::TextUnformatted(TR("Threat: none while in check."));
                else if (!t.empty() && !t.front().pv.empty()) {
                    auto passed = board;
                    passed.makeNullMove();
                    ImGui::TextUnformatted(trf("Threat: {} ({})", pvToSan(passed, t.front().pv, 4),
                                               t.front().score ? whiteScoreText(t.front(), ~stm) : "")
                                               .c_str());
                } else {
                    ImGui::TextUnformatted(TR("Threat: …"));
                }
                ImGui::PopStyleColor();
            }
        }
    }
    ui::endCard();
}

void App::showBoardLine(int line, int ply) {
    auto& b = board_;
    if (line < -1 || line >= static_cast<int>(b.tree.variations.size())) line = -1;
    if (line != b.line || line >= 0) b.game = lineOf(b.tree, line);
    b.line = line;
    b.ply  = std::clamp(ply, 0, static_cast<int>(b.game.moves.size()));
    b.selected.reset();
}

void App::updateBoardTablebase() {
    auto& b = board_;
    if (b.variantGame()) {  // a variant's game (#215): the tables are chess's
        b.tb.clear();
        b.tb_key.clear();
        return;
    }
    // Fair play (#48): no tables while a live game lasts, nor on a game that passes through a correspondence game's
    // position.
    const bool hidden = liveGameOn() || correspondencePly(b.tree.main, b.chess960, INT32_MAX) >= 0 ||
                        engineGameHidesAids();  // a game against an engine (#83)
    const auto key    = fmt::format("{}|{}|{}", b.review_key, setup_.tb_paths, hidden);
    if (key == b.tb_key) return;
    if (hidden) b.tb.clear();  // at once, a tournament playing or not
    // fastchess' Syzygy tables are those of the process: not while a tournament plays in it.
    if (run_->running()) return;
    b.tb_key = key;
    if (!hidden) b.tb = tablebaseResults(b.tree.main, b.chess960, setup_.tb_paths);
}

int App::boardTablebasePly() const {
    const auto& tb = board_.tb;
    for (std::size_t p = 0; p < tb.size(); ++p)
        if (tb[p] != -2) return static_cast<int>(p);
    return -1;
}

bool App::boardStrips() const {
    const auto& g = board_.tree.main;
    const auto w = g.header("White"), k = g.header("Black");
    return (!w.empty() && w != "?") || (!k.empty() && k != "?");
}

void App::drawPlayerStrip(chess::Color side, float size, const std::vector<std::optional<int64_t>>& clocks) {
    const ui::TopicRegion region(guide::topics::BoardPlayers);
    const auto& b   = board_;
    const auto& g   = b.game;
    const float bar = boardBarSpace(size);
    auto* dl        = ImGui::GetWindowDrawList();
    const ImVec2 p  = ImGui::GetCursorScreenPos();
    const float h   = ImGui::GetFrameHeight();
    // Who has the move here, and what this side last played. A variant's position (#215) is its own board's, which
    // says beside the name its checks given or its king's distance to the centre.
    std::optional<study::VariantBoard> variant_board;
    if (b.variantGame()) variant_board = boardPosition(g, b.variant, b.ply);
    const bool to_move =
        variant_board ? variant_board->sideToMoveColor() == side : boardAt(g, b.chess960, b.ply).sideToMove() == side;
    int last           = -1;
    for (int i = std::min(b.ply, static_cast<int>(g.moves.size())) - 1; i >= 0; --i) {
        if (g.moves[static_cast<std::size_t>(i)].mover == side) {
            last = i;
            break;
        }
    }
    float x       = p.x + bar + px(4);
    const float r = ImGui::GetFontSize() * 0.32f;
    const ImVec2 c(x + r, p.y + h / 2);
    playerDot(dl, c, r, side);
    x += r * 2 + px(8);
    const float ty = p.y + (h - ImGui::GetTextLineHeight()) / 2;
    auto name      = g.header(side == chess::Color::WHITE ? "White" : "Black");
    if (name.empty() || name == "?") name = side == chess::Color::WHITE ? TR("White") : TR("Black");
    // A game against an engine on the board (#83): its strength, and the clocks as they run, or wait for Resume.
    const bool engine_game = engine_game_ && !engine_game_->over && (b.watching || engine_game_->waiting) &&
                             g.header(engine_game_->kept.white ? "Black" : "White") == engine_game_->kept.engine;
    const bool at_end      = b.line < 0 && b.ply == static_cast<int>(g.moves.size());
    const bool playing     = engine_game && b.match && b.match_state.running && at_end;
    if (engine_game && (side == chess::Color::WHITE) != engine_game_->kept.white) {
        name += " · " + strengthText(engine_game_->kept.strength);
        // Its variant (#215, mockup M28, board "Variants": "Fairy-Stockfish 14 · Elo 1600 · Crazyhouse").
        if (study::lichessVariant(engine_game_->kept.variant)) name += " · " + variantLabel(engine_game_->kept.variant);
    }
    // A game on Lichess (#84): the players' ratings, and the clocks as Lichess tells them, running.
    const bool online = online_game_ && online_game_->shown && online_game_->state.full;
    if (online) {
        const auto& player = side == chess::Color::WHITE ? online_game_->state.white : online_game_->state.black;
        if (player.rating > 0) name += " · " + std::to_string(player.rating) + (player.provisional ? "?" : "");
    }
    // The Lichess bot's game (#85): the same.
    const bool bot = !online && botShown() && botGame().full;
    if (bot) {
        const auto& player = side == chess::Color::WHITE ? botGame().white : botGame().black;
        if (player.rating > 0) name += " · " + std::to_string(player.rating) + (player.provisional ? "?" : "");
    }
    // A game followed from Lichess's TV or the followed players (#86): the ratings its PGN gives, Lichess's AI named.
    if (!online && !bot && board_broadcast_ && (tvOnBoard() || board_broadcast_->round == lichess::PLAYERS_MOSAIC)) {
        const auto said = tvName(name);
        const auto elo  = std::atoi(g.header(side == chess::Color::WHITE ? "WhiteElo" : "BlackElo").c_str());
        name            = said != name || elo <= 0 ? said : name + " · " + std::to_string(elo);
    }
    dl->AddText(ImVec2(x, ty), ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
    dl->AddText(ImVec2(x + 0.6f, ty), ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
    x += ImGui::CalcTextSize(name.c_str()).x + px(10);
    if (last >= 0) {
        const auto& m = g.moves[static_cast<std::size_t>(last)];
        // Its evaluation of the move, as a chip.
        if (m.score && !m.book) {
            auto white = *m.score;
            if (m.mover == chess::Color::BLACK) white.value = -white.value;
            const auto chip = ui::formatScore(white) + (m.depth > 0 ? fmt::format(" d{}", m.depth) : "");
            const ImVec2 cs = ImGui::CalcTextSize(chip.c_str());
            dl->AddRectFilled(ImVec2(x, ty - px(1)), ImVec2(x + cs.x + px(12), ty + cs.y + px(1)), ui::SELECT, px(4));
            dl->AddText(ImVec2(x + px(6), ty), ImGui::GetColorU32(ImGuiCol_Text), chip.c_str());
            x += cs.x + px(20);
        }
        if (!to_move) {
            // In the Chess space, a tournament's ChessBase style tells the time with its [%emt] (#87).
            const auto spent = chessBoard() ? moveTime(m) : m.time_ms;
            auto played =
                spent >= 0 && !m.book ? trf("played {} in {}", m.san, ui::formatClock(spent)) : trf("played {}", m.san);
            // The engine thinking on the user's time (#218): that it does, never on what.
            if (playing && b.match_state.pondering && b.match_state.you && side != *b.match_state.you)
                played += " · " + std::string(TR("thinks on your time"));
            dl->AddText(ImVec2(x, ty), ui::MUTED, played.c_str());
            // Said aloud (#250): its words beside it, where they fit before the clock.
            if (voice_said_.ply == last && m.move == voice_said_.move && !voice_said_.text.empty()) {
                const auto said  = trf("said: “{}”", voice_said_.text);
                const float sx   = x + ImGui::CalcTextSize(played.c_str()).x + px(10);
                const ImVec2 ts  = ImGui::CalcTextSize(said.c_str());
                const float icon = ImGui::GetFontSize();
                const float end  = sx + px(8) + icon + px(4) + ts.x + px(8);
                if (end < p.x + bar + size - px(100)) {
                    dl->AddRectFilled(ImVec2(sx, ty - px(2)), ImVec2(end, ty + ts.y + px(2)),
                                      ui::mix(ui::CARD_BG, ui::ACCENT, 0.12f), (ts.y + px(4)) / 2);
                    dl->AddRect(ImVec2(sx, ty - px(2)), ImVec2(end, ty + ts.y + px(2)),
                                ui::mix(ui::CARD_BG, ui::ACCENT, 0.45f), (ts.y + px(4)) / 2);
                    ui::drawIcon(dl, ui::Icon::Volume, ImVec2(sx + px(8) + icon / 2, ty + ts.y / 2), icon * 0.85f,
                                 ui::ACCENT);
                    dl->AddText(ImVec2(sx + px(8) + icon + px(4), ty), ui::ACCENT, said.c_str());
                }
            }
        }
    }
    if (to_move) dl->AddText(ImVec2(x, ty), ui::MUTED, TR("to move"));
    // Its clock after its last move, at the right, framed while it has the move; running in a game being played.
    bool has_clock = false;
    int64_t clock  = 0;
    if (last >= 0 && static_cast<std::size_t>(last) < clocks.size() && clocks[static_cast<std::size_t>(last)]) {
        has_clock = true;
        clock     = *clocks[static_cast<std::size_t>(last)];
    }
    const int side_at = side == chess::Color::WHITE ? 0 : 1;
    if (playing) {
        const auto& st = b.match_state;
        has_clock      = true;
        clock          = std::max<int64_t>(0, st.clockNow(side_at, std::chrono::steady_clock::now()));
    } else if (engine_game && engine_game_->waiting && at_end) {
        has_clock = true;
        clock     = engine_game_->kept.clock_ms[static_cast<std::size_t>(side_at)];  // as they wait for Resume
    }
    // A side without a clock (#218) has none to show.
    if (engine_game && engine_game_->kept.clocks[static_cast<std::size_t>(side_at)].none && (playing || at_end))
        has_clock = false;
    // Both clocks stopped by the pause (#218): drawn stopped.
    const bool stopped = (playing && b.match_state.paused) ||
                         (engine_game && engine_game_->waiting && engine_game_->kept.paused && at_end);
    std::optional<std::string> online_clock;
    if (online && at_end) online_clock = onlineStripClock(side);
    if (bot && at_end) online_clock = botStripClock(side);
    if (online_clock && online_clock->empty()) {  // by correspondence, the other side's time is not told
        online_clock.reset();
        has_clock = false;
    }
    float right = p.x + bar + size;  // where the variant's words end: before the clock
    if (has_clock || online_clock) {
        const auto text = online_clock ? *online_clock : ui::formatClock(clock);
        ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.1f);
        const ImVec2 ts = ImGui::CalcTextSize(text.c_str());
        const float x1 = p.x + bar + size, x0 = x1 - ts.x - px(20);
        right = x0 - px(10);
        dl->AddRectFilled(ImVec2(x0, p.y + px(1)), ImVec2(x1, p.y + h - px(1)), stopped ? ui::SELECT : ui::CARD_BG,
                          px(5));
        dl->AddRect(ImVec2(x0, p.y + px(1)), ImVec2(x1, p.y + h - px(1)),
                    stopped   ? ui::MUTED
                    : to_move ? ui::ACCENT
                              : ui::CARD_BD,
                    px(5), 0, to_move && !stopped ? px(2) : px(1));
        dl->AddText(ImVec2(x0 + px(10), p.y + (h - ts.y) / 2), stopped ? ui::MUTED : ImGui::GetColorU32(ImGuiCol_Text),
                    text.c_str());
        ImGui::PopFont();
    }
    if (variant_board) {
        const auto said =
            variantPlayerText(*variant_board, side == chess::Color::WHITE ? study::WHITE_SIDE : study::BLACK_SIDE);
        const float w = ImGui::CalcTextSize(said.c_str()).x;
        if (!said.empty() && right - w > x) dl->AddText(ImVec2(right - w, ty), ui::ACCENT, said.c_str());
    }
    ImGui::Dummy(ImVec2(bar + size, h));
}

int App::boardMainPly() const { return branchPly(board_.tree, board_.line, board_.ply); }

void App::drawBoardMoves(float height) {
    auto& b         = board_;
    const int total = static_cast<int>(b.game.moves.size());
    const auto& main = b.tree.main;

    ui::beginCard("board_game", ImVec2(0, height));
    // The moves, a table of them, and the games of the file when it has several.
    if (ImGui::BeginTabBar("##board_game_tabs")) {
        const auto tab = [&](const char* label, int index) {
            const ImGuiTabItemFlags flags = b.open_tab == index ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem(label, nullptr, flags)) {
                b.game_tab = index;
                ImGui::EndTabItem();
            }
        };
        tab(TR("Moves###board_moves_tab"), 0);
        // A variant's game (#215): its moves and its file's games; the table, the review and the explanations are
        // the analysis's, chess's.
        if (b.variantGame()) {
            if (b.game_tab >= 2) b.game_tab = 0;
        } else {
            tab(TR("Table###board_table_tab"), 2);
            tab(TR("Review###board_review_tab"), 3);
        }
        // Every move explained, beside the moves (#94): the Chess space's.
        if (chessBoard() && !b.variantGame())
            tab(TR("Explained###board_explained_tab"), 4);
        else if (b.game_tab == 4)
            b.game_tab = 0;
        if (b.pgn && b.pgn->index->size() > 1)
            tab(fmt::format("{} ({})###board_games_tab", b.pgn->name, b.pgn->index->size()).c_str(), 1);
        else if (b.game_tab == 1)
            b.game_tab = 0;
        b.open_tab = -1;
        // The game as PGN, with its variations, at the right of the tabs.
        const char* copy = TR("Copy PGN");
        if (ImGui::TabItemButton(copy, ImGuiTabItemFlags_Trailing | ImGuiTabItemFlags_NoTooltip))
            ImGui::SetClipboardText(gamePgn(b.tree, b.variant).c_str());  // a variant's with its Variant tag (#215)
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The game, with its tags, moves and variations, as PGN."));
        ImGui::EndTabBar();
    }
    if (b.game_tab == 1) {
        drawPgnGames();
        ui::endCard();
        return;
    }
    if (chessBoard()) {
        drawGameHeaders();  // the title line, and the headers unfolded on it (M2, board 7)
    } else {
        const auto white = main.header("White"), black = main.header("Black");
        if (!white.empty() || !black.empty()) {
            ImGui::TextUnformatted(
                fmt::format("{} – {}", white.empty() ? "?" : white, black.empty() ? "?" : black).c_str());
            if (!main.result.empty() && main.result != "*") {
                ImGui::SameLine();
                ImGui::TextDisabled("%s", main.result.c_str());
            }
        }
    }

    // Its analyses: kept with the game, read again when another game comes.
    if (const auto key = reviewKey(main); key != b.review_key || b.judged_chess != chessBoard()) {
        b.review_key   = key;
        b.judged_chess = chessBoard();
        b.reviews = !main.moves.empty() && !b.variantGame() ? loadReviews(storage_.root() / "analyses", main)
                                                            : std::vector<GameReview>{};  // none of a variant's (#215)
        b.judged  = b.reviews.empty() ? std::vector<MoveReview>{} : reviewMoves(main, b.chess960, b.reviews.front());
        // In the Chess space, the moves judged as its review and its comments judge them (M5).
        if (chessBoard() && !b.reviews.empty())
            if (const auto review = boardCommentaryReview()) b.judged = judgedMoves(*review);
    }
    updateBoardTablebase();

    // This move under the moves and the table; the review is about the whole game. In the Chess space, under the moves
    // of a tournament's game, what the notation shows beside them (#87).
    const float strip =
        b.ply > 0 && b.ply <= total && b.game_tab != 3 && b.game_tab != 4 && !b.variantGame() ? thisMoveHeight() : 0.0f;
    const float chips =
        chessBoard() && b.game_tab == 0 && hasPlayerEvaluations(main) ? ImGui::GetFrameHeightWithSpacing() : 0.0f;
    // The symbols and the search are the moves': not over a sheet that takes their place (#189).
    const bool sheet = b.merge_open || b.compare_open;
    if (chessBoard() && b.game_tab == 0 && !sheet) drawBoardNagBar();  // the move field is the column's, above its tabs
    if (chessBoard() && b.game_tab == 0 && !sheet) drawBoardFindBar();
    // The author's question being written (#130), under the moves.
    const float question = b.game_tab == 0 && !sheet ? questionEditorHeight() : 0.0f;
    ImGui::BeginChild("##board_moves", ImVec2(0, -(strip + chips + question)), ImGuiChildFlags_Borders);
    // What surrounds the moves in the card, and the card's height under a video's panel (#186): layoutVideo() leaves
    // the moves their room with them.
    if (chessBoard() && b.game_tab == 0 && !sheet && !b.clean_open && !b.earlier_open) {
        video_.chrome[videoCompact() ? 1 : 0] = height - ImGui::GetWindowSize().y - video_.toast_h;
        if (video_.drawn == ImGui::GetFrameCount()) {
            video_.card_h     = height;
            video_.card_below = video_.below;
        }
    }
    // The comment editor: the notation's topic, where comments are told; once it has tabs, a comment in several
    // languages (#190).
    std::optional<ui::TopicRegion> moves_region(
        std::in_place, b.comment_edit
                           ? (b.comment_edit->tabbed ? guide::topics::CommentLanguages : guide::topics::Notation)
                       : b.tree.variations.empty() ? guide::topics::BoardMoves
                                                   : guide::topics::Variations);
    if (b.game_tab == 3) {
        drawBoardReview();
    } else if (b.game_tab == 4) {
        drawBoardExplained();
    } else if (b.game_tab == 2) {
        drawBoardTable();
    } else if (b.compare_open && chessBoard() && b.game_tab == 0) {
        drawBoardCompare();  // in place of the moves (#189)
    } else if (b.merge_open && chessBoard() && b.game_tab == 0) {
        drawBoardMerge();  // in place of the moves (#189)
    } else if (b.earlier_open && chessBoard() && b.game_tab == 0) {
        drawBoardEarlier();  // in place of the moves (#188)
    } else if (b.clean_open && chessBoard() && b.game_tab == 0) {
        drawBoardClean();  // in place of the moves (#184)
    } else if (picture_zoom_ && chessBoard() && b.game_tab == 0 && drawPictureZoom()) {
        // A comment's picture enlarged over the notation (#186): Escape or a click closes it.
    } else if (total == 0 && main.moves.empty() && main.pending.empty()) {
        ImGui::TextDisabled("%s", TR("Play a move on the board, or open a game."));
    } else {
        // The game and its variations as flowing text; each move a click away.
        const auto id_of    = [](int line, int ply) { return (line + 1) * 100000 + ply; };
        const int owner     = b.ply > 0 ? ownerOf(b.tree, b.line, b.ply - 1) : -2;
        const ImU32 var_col = ImGui::GetColorU32(ImGuiCol_Text, 0.62f);
        // The cursor gone into a folded variation (a click, the arrows, a search, Ctrl+G) unfolds it (#183).
        if (chessBoard()) {
            if (owner >= 0) unfoldTo(b.tree, owner);
            drawFoldButtons();
        }
        std::vector<NotationItem> items;
        // In the Chess space: the comments, word by word, and the field where one is written.
        const bool proto        = chessBoard();
        const ImU32 comment_col = IM_COL32(52, 146, 92, 255);
        // The assistant's: blue grey, in italics, after a bubble (M5, board 3).
        const ImU32 assistant_col = ui::assistantColour();
        // A comment's words give back an id of their own: a click goes to its move, a double click corrects it.
        struct CommentAt {
            int line, ply;
            bool before;
            bool assistant;
        };
        std::vector<CommentAt> comments;
        std::vector<CommentLink> links;  // the comments' links, by their notation id past kLinkIds (#185)
        // The comments' pictures (#186), by their notation id past PICTURE_IDS: a thumbnail under the comment.
        struct PictureAt {
            std::filesystem::path file;
            std::string name, caption;
            int line = -1, ply = 0;
            bool missing = false;
        };
        std::vector<PictureAt> pictures;
        std::optional<std::filesystem::path> media_folder;  // found once, when a picture asks for it
        const auto picture_items = [&](const MoveNotes& notes, int line, int ply, float indent) {
            for (const auto& p : study::picturesOf(notes.commands)) {
                if (!media_folder) media_folder = boardMediaFolder();
                PictureAt at;
                at.file = *media_folder / std::filesystem::path(std::u8string(p.file.begin(), p.file.end()));
                const auto name =
                    std::filesystem::path(std::u8string(p.file.begin(), p.file.end())).filename().u8string();
                at.name          = std::string(name.begin(), name.end());
                at.caption       = p.caption;
                at.line          = line;
                at.ply           = ply;
                const auto& view = pictureView(at.file);
                at.missing       = view.missing;
                NotationItem item;
                item.kind            = NotationItem::Kind::Picture;
                item.picture         = view.texture;
                item.picture_aspect  = view.height > 0 ? static_cast<float>(view.width) / view.height : 0.0f;
                item.picture_missing = view.missing;
                item.text            = view.error.empty() ? at.name : at.name + " · " + view.error;
                item.title           = p.caption;
                item.indent          = indent;
                item.id              = PICTURE_IDS + static_cast<int>(pictures.size());
                items.push_back(std::move(item));
                pictures.push_back(std::move(at));
            }
        };
        // A comment in several languages (#190, mockup M24, board "Languages"): the text in the interface's language,
        // else English, else the first, a pill clicked showing another; the untagged text before it.
        const char* ui_lang = i18n::languageCode();
        struct Shown {
            std::string text;
            std::size_t key = 0;
            int index       = -1;
        };
        const auto shownOf = [&](const std::string& untagged, const LangTexts& langs) {
            Shown out;
            out.key           = commentKey(untagged, langs);
            const auto it     = b.lang_shown.find(out.key);
            const auto chosen = it == b.lang_shown.end() ? std::string_view{} : std::string_view(it->second);
            out.text          = study::shownText(untagged, langs, ui_lang, chosen);
            out.index         = study::shownLanguage(langs, ui_lang, chosen);
            return out;
        };
        // The pills after a comment in two languages or more: their codes, the one shown framed; by their notation
        // id past kLangPillIds, the comment's key and the language each shows.
        struct LangPill {
            std::size_t key;
            std::string lang;
            bool shown;
        };
        std::vector<LangPill> pills;
        const auto langPills = [&](const LangTexts& langs, const Shown& shown, float indent) {
            if (langs.size() < 2) return;
            for (std::size_t i = 0; i < langs.size(); ++i) {
                const bool on = static_cast<int>(i) == shown.index;
                NotationItem p;
                p.kind   = NotationItem::Kind::Text;
                p.chip   = true;
                p.text   = pillCode(langs[i].lang);
                p.colour = on ? ui::ACCENT : ui::MUTED;
                p.frame  = on ? ui::ACCENT : 0;
                p.indent = indent;
                p.id     = kLangPillIds + static_cast<int>(pills.size());
                items.push_back(std::move(p));
                pills.push_back({shown.key, langs[i].lang, on});
            }
        };
        const auto words = [&](const std::string& text, float indent, int line, int ply, bool before, bool assistant) {
            const int id = ply > 0 ? kCommentIds + static_cast<int>(comments.size()) : -1;  // the game's own: none
            if (ply > 0) comments.push_back({line, ply, before, assistant});
            if (assistant) {
                NotationItem bubble;
                bubble.kind   = NotationItem::Kind::Text;
                bubble.icon   = ui::Icon::Comment;
                bubble.colour = assistant_col;
                bubble.indent = indent;
                bubble.id     = id;
                items.push_back(std::move(bubble));
            }
            // Its links (#185): a quoted game's words and a web address, each a pill of its own; the rest word by word.
            struct Span {
                std::size_t begin, end;
                CommentLink link;
            };
            std::vector<Span> spans;
            if (!assistant && ply > 0)
                if (const MoveNotes* notes = notesAt(b.tree, line, ply)) {
                    for (const auto& c : notes->commands)
                        if (auto quoted = study::readGameLink(c); quoted && !quoted->label.empty())
                            if (const auto at = text.find(quoted->label); at != std::string::npos)
                                spans.push_back({at, at + quoted->label.size(), {false, {}, std::move(*quoted)}});
                }
            for (auto& web : study::webLinks(text))
                spans.push_back({web.begin, web.end, {true, std::move(web.url), {}}});
            std::sort(spans.begin(), spans.end(), [](const Span& a, const Span& c) { return a.begin < c.begin; });
            const auto plain = [&](std::string_view part) {
                std::istringstream in{std::string(part)};
                for (std::string word; in >> word;) {
                    NotationItem w;
                    w.kind   = NotationItem::Kind::Text;
                    w.text   = std::move(word);
                    w.colour = assistant ? assistant_col : comment_col;
                    w.italic = assistant;
                    w.indent = indent;
                    w.id     = id;
                    items.push_back(std::move(w));
                }
            };
            std::size_t at = 0;
            for (auto& span : spans) {
                if (span.begin < at) continue;  // overlapping: the first kept
                plain(std::string_view(text).substr(at, span.begin - at));
                NotationItem pill;
                pill.kind   = NotationItem::Kind::Text;
                pill.chip   = true;
                pill.text   = span.link.web ? "↗ " + study::linkHost(span.link.url) : "♟ " + span.link.game.label;
                pill.colour = ui::ACCENT;
                pill.indent = indent;
                pill.id     = kLinkIds + static_cast<int>(links.size());
                items.push_back(std::move(pill));
                links.push_back(std::move(span.link));
                at = span.end;
            }
            plain(std::string_view(text).substr(std::min(at, text.size())));
        };
        // The assistant's comment beside another (#60, mockup M11, board 5): apart, in a box of its colour, under its
        // name; what can be done with it said in the box of the move shown.
        const auto block = [&](const std::string& text, float indent, int line, int ply) {
            const int id = kCommentIds + static_cast<int>(comments.size());
            comments.push_back({line, ply, false, true});
            NotationItem box;
            box.kind   = NotationItem::Kind::Block;
            box.icon   = ui::Icon::Comment;
            box.colour = assistant_col;
            box.title  = TR("Assistant");
            box.text   = text;
            box.indent = indent;
            box.id     = id;
            if (line == owner && ply == b.ply)
                box.hint = TR("Ctrl+Z takes it back · a double click corrects it, and it then becomes yours");
            items.push_back(std::move(box));
        };
        const auto field = [&](float indent) {
            auto& e = *b.comment_edit;
            // Its languages (#190): a tab each once one is marked, "+ a language", Alt+L the next; on a line of their
            // own above the field. The assistant's comment is corrected in its language, without tabs.
            if (!e.assistant) {
                if (!items.empty() && items.back().kind != NotationItem::Kind::Block &&
                    items.back().kind != NotationItem::Kind::Field) {
                    NotationItem cut;
                    cut.kind = NotationItem::Kind::Break;
                    items.push_back(std::move(cut));
                }
                const auto names = tabNames(e);  // never two alike; the untagged text's "No mark" beside its language
                for (int i = 0; e.tabbed && i < static_cast<int>(e.tabs.size()); ++i) {
                    if (study::sameLanguage(tabLanguage(e, i), "zh")) ui::requestCjkFont();  // its name in its letters
                    NotationItem t;
                    t.kind   = NotationItem::Kind::Text;
                    t.chip   = true;
                    t.text   = names[static_cast<std::size_t>(i)];
                    t.colour = i == e.tab ? ui::ACCENT : ui::MUTED;
                    t.frame  = i == e.tab ? ui::ACCENT : 0;
                    t.indent = indent;
                    t.id     = kTabIds + i;
                    items.push_back(std::move(t));
                }
                NotationItem add;
                add.kind   = NotationItem::Kind::Text;
                add.chip   = true;
                add.text   = TR("+ a language");
                add.colour = ui::ACCENT;
                add.indent = indent;
                add.id     = kAddLangId;
                items.push_back(std::move(add));
                NotationItem keys;
                keys.kind = NotationItem::Kind::Tag;
                keys.text = e.tabbed ? TR("Alt+L: the next tab") : TR("Alt+L: another language");
                items.push_back(std::move(keys));
            }
            NotationItem f;
            f.kind         = NotationItem::Kind::Field;
            f.field        = e.text.data();
            f.field_size   = e.text.size();
            f.field_focus  = e.focus;
            f.field_end    = e.end;
            f.field_reload = e.reload;
            f.text        = e.before ? TR("A comment before the move · Enter keeps it, Esc leaves it · Ctrl+L: a link")
                            : e.assistant ? TR("The assistant's comment · Enter keeps it, and it becomes yours; Esc "
                                               "leaves it")
                                          : TR("A comment after the move · Enter keeps it, Esc leaves it · Ctrl+L: a "
                                               "link");
            f.colour      = e.assistant ? assistant_col : comment_col;
            f.indent      = indent;
            std::vector<NotationItem> under;  // its spelling (#183): the words unknown underlined, a dictionary offered
            spellField(f, under, indent);
            items.push_back(std::move(f));
            for (auto& u : under) items.push_back(std::move(u));
            if (!under.empty()) {  // a line of their own
                NotationItem cut;
                cut.kind = NotationItem::Kind::Break;
                items.push_back(std::move(cut));
            }
        };
        int last_book = -1;
        for (int i = 0; i < static_cast<int>(main.moves.size()) && main.moves[static_cast<std::size_t>(i)].book; ++i)
            last_book = i;
        // A game against an engine (#83): where its openings ended, the engine playing from there.
        std::string book_text = proto ? TR("end of book") : TR("· end of book ·");
        if (engine_game_ && b.match && b.watching && b.match_state.book_out && b.match_state.last_book >= 0 &&
            last_book < 0) {
            last_book = b.match_state.last_book;
            book_text = engine_game_->kept.settings.openings == Openings::Repertoire
                            ? TR("end of your repertoire · then the engine")
                            : TR("end of its openings · then the engine");
        }
        const auto tags = engineTags();  // what shows beside a tournament engine's moves (#87)
        const bool clocks = proto && notationClocks();  // the clock's times after the moves, typed or read (#166)

        // In the Chess space, letters rather than figurines are the language's (#66).
        const bool letters = chessBoard() && !appearance::current().figurines;
        // In the Chess space, each variation on a line of its own, a step further in and in its depth's colour, folded
        // or not (#183); the line it leaves goes on under it.
        const float step = proto ? px(16) : px(10);
        // A variation's moves start after its fold mark, on its lines that wrap too.
        const auto indent_of = [&](int depth) {
            return step * static_cast<float>(depth) + (proto && depth > 0 ? px(14) : 0.0f);
        };
        bool after_var    = false;
        const auto resume = [&] {
            if (!std::exchange(after_var, false) || items.empty()) return;
            const auto last = items.back().kind;
            if (last == NotationItem::Kind::Diagram || last == NotationItem::Kind::Block ||
                last == NotationItem::Kind::Field)
                return;  // a line of its own already ends there
            NotationItem cut;
            cut.kind = NotationItem::Kind::Break;
            items.push_back(std::move(cut));
        };

        // The positions walked: chess's board, or a variant's (#215), which has no diagram nor score sheet here.
        const std::function<void(int, int, GamePosition, int)> emit = [&](int line, int base, GamePosition at,
                                                                          int depth) {
            const auto& moves = line < 0 ? main.moves : b.tree.variations[static_cast<std::size_t>(line)].moves;
            bool number       = true;
            for (std::size_t i = 0; i < moves.size(); ++i) {
                const auto& m = moves[i];
                const int ply = base + static_cast<int>(i);  // the position before it
                resume();
                const bool editing =
                    proto && b.comment_edit && b.comment_edit->line == line && b.comment_edit->ply == ply + 1;
                if (proto && editing && b.comment_edit->before) {
                    field(indent_of(depth));
                    number = true;
                } else if (proto && study::hasText(m.notes.before, m.notes.before_langs)) {
                    const auto shown = shownOf(m.notes.before, m.notes.before_langs);
                    words(shown.text, indent_of(depth), line, ply + 1, true, false);
                    langPills(m.notes.before_langs, shown, indent_of(depth));
                    number = true;
                }
                // The video's time at the move (#186, M24 board "Lesson"): "▶ 6:40", small, before it; a lesson's
                // sparsely (each chapter's first move, the moves it stays on), its other moves a click away all the
                // same.
                if (proto)
                    if (const auto mark = videoMarkAt(line, ply + 1);
                        mark && *mark < video_.marks_shown.size() && video_.marks_shown[*mark]) {
                        NotationItem t;
                        t.kind   = NotationItem::Kind::Tag;
                        t.text   = "▶ " + video::clockText(video_.shown_marks[*mark].time);
                        t.colour = ui::ACCENT;
                        t.id     = VIDEO_MARK_IDS + static_cast<int>(*mark);
                        items.push_back(std::move(t));
                        number = true;
                    }
                // A sacrifice or a combination marked (#170): a pill in front of the move.
                if (proto && std::find(m.notes.commands.begin(), m.notes.commands.end(),
                                       std::string(study::SACRIFICE_MARK)) != m.notes.commands.end()) {
                    NotationItem sac;
                    sac.kind   = NotationItem::Kind::Text;
                    sac.chip   = true;
                    sac.text   = TR("sac.");
                    sac.colour = IM_COL32(214, 106, 40, 255);
                    sac.id     = id_of(line, ply + 1);
                    sac.indent = indent_of(depth);
                    items.push_back(std::move(sac));
                    number = true;
                }
                // An author's question (#130): a blue "?" in front of the move to find.
                if (proto && line < 0 && study::questionOf(m.notes)) {
                    NotationItem ask;
                    ask.kind   = NotationItem::Kind::Text;
                    ask.chip   = true;
                    ask.text   = "?";
                    ask.colour = ui::ACCENT;
                    ask.frame  = ui::ACCENT;
                    ask.id     = id_of(line, ply + 1);
                    ask.indent = indent_of(depth);
                    items.push_back(std::move(ask));
                    number = true;
                }
                // A symbol of before the move (better is, with the idea: #182) in front of it, its number then.
                if (proto)
                    for (const uint8_t nag : m.notes.nags) {
                        if (!study::nagBefore(nag)) continue;
                        NotationItem sign;
                        sign.kind   = NotationItem::Kind::Text;
                        sign.text   = nagText(nag);
                        sign.id     = id_of(line, ply + 1);
                        sign.indent = indent_of(depth);
                        items.push_back(std::move(sign));
                        number = true;
                    }
                if (at.sideToMove() == chess::Color::WHITE || number) {
                    NotationItem n;
                    n.kind = NotationItem::Kind::Number;
                    n.text = std::to_string(at.fullMoveNumber()) + (at.sideToMove() == chess::Color::WHITE ? "." : "…");
                    n.indent = indent_of(depth);
                    if (proto && line >= 0) n.colour = variationColour(depth);
                    items.push_back(std::move(n));
                }
                number = false;
                NotationItem item;
                item.text = m.san.empty() ? at.san(m.move) : m.san;
                if (letters) item.text = localSan(item.text);
                if (proto && isNullMove(m.move)) item.text = "—";  // a null move (#183), "--" in the PGN
                item.id      = id_of(line, ply + 1);
                item.current = line == owner && ply + 1 == b.ply;
                item.indent  = indent_of(depth);
                if (line >= 0) item.colour = proto ? variationColour(depth) : var_col;
                if (line < 0 && m.book) item.colour = ImGui::GetColorU32(ImGuiCol_TextDisabled);
                if (line < 0 && static_cast<std::size_t>(ply) < b.judged.size()) {
                    const auto j = b.judged[static_cast<std::size_t>(ply)].judgement;
                    if (j != Judgement::None) {
                        item.mark        = judgementMark(j);
                        item.mark_colour = judgementColour(j);
                    }
                }
                if (proto) {
                    for (const uint8_t nag : m.notes.nags) {
                        if (nag < 1 || nag > 6) continue;
                        item.mark        = nagText(nag);
                        item.mark_colour = nagColour(nag);
                    }
                }
                items.push_back(std::move(item));
                if (proto) {
                    for (const uint8_t nag : m.notes.nags) {
                        if ((nag >= 1 && nag <= 6) || study::nagBefore(nag)) continue;
                        NotationItem sign;
                        sign.kind = NotationItem::Kind::Text;
                        sign.text = nagText(nag);
                        sign.id   = id_of(line, ply + 1);  // its move's: a click shows it, hovered it is named
                        if (nag == study::DIAGRAM_NAG) {   // a diagram marked (#183): ⊞, drawn
                            sign.text.clear();
                            sign.icon   = ui::Icon::Grid;
                            sign.colour = ui::ACCENT;
                        }
                        items.push_back(std::move(sign));
                    }
                    // A tournament engine's evaluation (White's) and depth beside its move, the rest on hovering it
                    // (#87, mockup M12, board 8).
                    if (line < 0) {
                        if (auto tag = engineTag(m, tags); !tag.empty()) {
                            NotationItem t;
                            t.kind = NotationItem::Kind::Tag;
                            t.text = std::move(tag);
                            t.id   = id_of(line, ply + 1);
                            items.push_back(std::move(t));
                        }
                    }
                    // The clock's time after the move, small and grey, where no engine's tag says it (#166).
                    if (clocks && (line >= 0 || engineTag(m, tags).empty())) {
                        if (auto time = clockTag(m); !time.empty()) {
                            NotationItem t;
                            t.kind = NotationItem::Kind::Tag;
                            t.text = std::move(time);
                            t.id   = id_of(line, ply + 1);
                            items.push_back(std::move(t));
                        }
                    }
                    const float indent = indent_of(depth);
                    if (editing && !b.comment_edit->before && !b.comment_edit->assistant) {
                        field(indent);
                        number = true;
                    } else if (study::hasText(m.notes.after, m.notes.after_langs)) {
                        const auto shown = shownOf(m.notes.after, m.notes.after_langs);
                        words(shown.text, indent, line, ply + 1, false, false);
                        langPills(m.notes.after_langs, shown, indent);
                        number = true;
                    }
                    // The assistant's: inline after a bubble when the move has no other (M5, board 3), apart beside
                    // another (M11, board 5).
                    if (editing && b.comment_edit->assistant) {
                        field(indent);
                        number = true;
                    } else if (byAssistant(m.notes)) {
                        const auto shown = shownOf(m.notes.assistant, m.notes.assistant_langs);
                        if (!study::hasText(m.notes.after, m.notes.after_langs))
                            words(shown.text, indent, line, ply + 1, false, true);
                        else
                            block(shown.text, indent, line, ply + 1);
                        langPills(m.notes.assistant_langs, shown, indent);
                        number = true;
                    }
                    // The pictures of its comments (#186), under them.
                    if (!m.notes.commands.empty()) {
                        const auto before = items.size();
                        picture_items(m.notes, line, ply + 1, indent);
                        if (items.size() > before) number = true;
                    }
                }
                // A diagram after the move, marked or a key moment of the review (#183).
                if (proto && at.chessBoard()) {
                    auto after = *at.chessBoard();
                    playMove(after, m.move);
                    const bool key = line < 0 && static_cast<std::size_t>(ply) < b.judged.size() &&
                                     (b.judged[static_cast<std::size_t>(ply)].judgement == Judgement::Mistake ||
                                      b.judged[static_cast<std::size_t>(ply)].judgement == Judgement::Blunder);
                    if (diagramAfter(items, after, m, key, id_of(line, ply + 1), indent_of(depth))) number = true;
                }
                if (line < 0 && ply == last_book && last_book + 1 < static_cast<int>(main.moves.size())) {
                    NotationItem book;
                    book.kind   = NotationItem::Kind::Text;
                    book.text   = book_text;
                    book.chip   = proto;  // a pill in the Chess space (M12, board 8)
                    book.colour = ImGui::GetColorU32(ImGuiCol_TextDisabled);
                    items.push_back(std::move(book));
                }
                for (std::size_t v = 0; v < b.tree.variations.size(); ++v) {
                    const auto& var = b.tree.variations[v];
                    if (var.parent != line || var.from != ply || var.moves.empty()) continue;
                    if (proto) {                  // #183
                        after_var       = false;  // its head starts a line of its own already
                        const float in  = indent_of(depth + 1);
                        const ImU32 col = variationColour(depth + 1);
                        if (!variationHead(items, static_cast<int>(v), at, depth + 1,
                                           step * static_cast<float>(depth + 1), letters)) {
                            NotationItem open;
                            open.kind   = NotationItem::Kind::Text;
                            open.text   = "(";
                            open.colour = col;
                            open.indent = in;
                            items.push_back(std::move(open));
                            emit(static_cast<int>(v), ply, at, depth + 1);
                            NotationItem close;
                            close.kind   = NotationItem::Kind::Text;
                            close.text   = ")";
                            close.colour = col;
                            close.indent = in;
                            close.glue   = true;  // never alone on a line
                            items.push_back(std::move(close));
                        }
                        after_var = true;
                        number    = true;
                        continue;
                    }
                    NotationItem open;
                    open.kind   = NotationItem::Kind::Text;
                    open.text   = "(";
                    open.colour = var_col;
                    items.push_back(std::move(open));
                    emit(static_cast<int>(v), ply, at, depth + 1);
                    NotationItem close = items.back();
                    close              = NotationItem{};
                    close.kind         = NotationItem::Kind::Text;
                    close.text         = ")";
                    close.colour       = var_col;
                    items.push_back(std::move(close));
                    number = true;
                }
                at.play(m.move);
            }
            // A score sheet's moves waiting after the line's last move, in orange (#166).
            if (proto && at.chessBoard() &&
                !(line < 0 ? main.pending : b.tree.variations[static_cast<std::size_t>(line)].pending).empty())
                resume();
            if (proto && at.chessBoard()) pendingItems(line, *at.chessBoard(), indent_of(depth), items, depth);
        };
        if (proto && study::hasText(main.pre_comment, main.pre_langs)) {
            const auto shown = shownOf(main.pre_comment, main.pre_langs);
            words(shown.text, 0, -1, 0, true, false);
            langPills(main.pre_langs, shown, 0);
        }
        emit(-1, 0, GamePosition(main, b.chess960, b.variant, 0), 0);
        resume();
        if (b.variantGame()) {
            // A variant's game (#215): its end with its reason after the moves, "Crazyhouse · 1-0 · checkmate".
            NotationItem result;
            result.kind = NotationItem::Kind::Text;
            result.text = variantEndText(main, b.variant);
            if (proto) result.chip = true;
            items.push_back(std::move(result));
        } else if (!main.result.empty() && main.result != "*") {
            NotationItem result;
            result.kind = NotationItem::Kind::Text;
            result.text = main.result;
            items.push_back(std::move(result));
        }
        const bool follow = b.ply != b.followed || b.line != b.followed_line;
        if (follow && b.ply == 0) ImGui::SetScrollY(0);
        // The Chess space's notation in the font and size chosen (#192).
        const auto& look    = appearance::current();
        ImFont* font        = !chessBoard()                                           ? nullptr
                              : look.notation_font == appearance::NotationFont::Serif ? ui::serifFont()
                              : look.notation_font == appearance::NotationFont::Mono  ? ui::monoFont()
                                                                                      : nullptr;
        const bool restyled = chessBoard() && (font || look.notation_size != 100);
        if (restyled)
            ImGui::PushFont(font ? font : ImGui::GetFont(),
                            ImGui::GetStyle().FontSizeBase * static_cast<float>(look.notation_size) / 100.0f);
        const auto ev =
            drawNotation("##moves", items, ImGui::GetContentRegionAvail().x, look.figurines ? &atlas_ : nullptr);
        if (restyled) ImGui::PopFont();
        if (follow && ev.current_min) {
            const float top = ImGui::GetWindowPos().y, bottom = top + ImGui::GetWindowHeight();
            if (ev.current_min->y < top || ev.current_max->y > bottom)
                ImGui::SetScrollY(ImGui::GetScrollY() + ev.current_min->y - top - ImGui::GetWindowHeight() * 0.35f);
        }
        if (proto) drawPendingNote();  // a score sheet's moves waiting, said under the notation (#166)
        // Ctrl+L in a comment (#185): the card that inserts a link; the field, left for it, stays open.
        if (b.comment_edit && !b.comment_edit->assistant && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_L)) {
            b.link_card = true;
            b.link_tab  = 0;  // a game first, its list taking ↑ ↓ and → leading to a web page
            b.link_pick = 0;
            b.link_text.fill(0);
            b.link_url.fill(0);
            ImGui::OpenPopup("##comment_link");
        }
        // A tab of the comment's languages clicked, or "+ a language" (#190): the field, left for it, stays open.
        const bool tab_clicked = b.comment_edit && ev.clicked >= kTabIds && ev.clicked <= kAddLangId;
        // Its spelling's menu on a word, or the card of a dictionary (#183): the field, left for them, stays open.
        const bool spelling = spellEvents(ev.clicked, ev.hovered, ev.field_right_click);
        if (ev.field_done && !b.link_card && !b.lang_card && !tab_clicked && !spelling) boardCommentDone();
        if (ev.field_cancelled && !b.link_card && !b.lang_card && !spelling) b.comment_edit.reset();
        if (b.comment_edit) b.comment_edit->focus = b.comment_edit->end = b.comment_edit->reload = false;
        drawSpellPopups();
        if (b.comment_edit && std::exchange(spell_.refocus, false)) b.comment_edit->focus = b.comment_edit->end = true;
        if (tab_clicked && ev.clicked == kAddLangId)
            openCommentLangCard();
        else if (tab_clicked)
            commentTab(*b.comment_edit, ev.clicked - kTabIds);  // the field given the keys again
        // Alt+L in the field: the next tab, English on the last when the comment has none, else the list. Elsewhere
        // Alt+L stays Games like this one, which no field's keys reach.
        if (b.comment_edit && !b.comment_edit->assistant && !b.link_card && !b.lang_card && ev.field_active &&
            ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_L)) {
            if (!commentNextTab(*b.comment_edit))
                openCommentLangCard();
            else  // the field keeps the keys, its text replaced: focused again, it would be left and kept
                b.comment_edit->focus = b.comment_edit->end = false;
        }
        drawCommentLinkCard();
        drawCommentLangCard(ev.field_min && ev.field_max
                                ? std::optional<ImVec2>(ImVec2(ev.field_min->x, ev.field_max->y))
                                : std::nullopt);
        const auto comment = [&](int id) -> const CommentAt* {
            return id >= kCommentIds && id - kCommentIds < static_cast<int>(comments.size())
                       ? &comments[static_cast<std::size_t>(id - kCommentIds)]
                       : nullptr;
        };
        const auto link = [&](int id) -> const CommentLink* {
            return id >= kLinkIds && id - kLinkIds < static_cast<int>(links.size())
                       ? &links[static_cast<std::size_t>(id - kLinkIds)]
                       : nullptr;
        };
        if (const auto* l = link(ev.hovered)) {
            if (l->web)
                ImGui::SetTooltip("%s\n%s", l->url.c_str(), TR("A click opens it in your browser"));
            else
                ImGui::SetTooltip("%s", trf("{} – {}, {}, round {}\nIn “{}”, game {} · a click opens it on the Board; "
                                            "Ctrl+Tab comes back here",
                                            l->game.white, l->game.black, l->game.date, l->game.round, l->game.database,
                                            l->game.number + 1)
                                            .c_str());
        }
        const auto pill = [&](int id) -> const LangPill* {
            return id >= kLangPillIds && id - kLangPillIds < static_cast<int>(pills.size())
                       ? &pills[static_cast<std::size_t>(id - kLangPillIds)]
                       : nullptr;
        };
        if (const auto* p = pill(ev.hovered)) {
            ImGui::SetTooltip("%s",
                              (trf("{}: this comment in {}", i18n::ownName(p->lang), i18n::nameOf(p->lang)) + "\n" +
                               (p->shown ? std::string(TR("Shown: the others are a click away"))
                                         : std::string(TR("A click shows it, for this session"))))
                                  .c_str());
        }
        // The comment editor's tabs, and "+ a language" (#190).
        if (b.comment_edit && ev.hovered >= kTabIds && ev.hovered < kAddLangId) {
            const int tab = ev.hovered - kTabIds;
            if (noMarkTab(*b.comment_edit, tab))
                ImGui::SetTooltip("%s", TR("A text without a language mark: every reader sees it"));
            else
                ImGui::SetTooltip("%s", trf("The comment in {} · Alt+L: the next tab",
                                            i18n::nameOf(tabLanguage(*b.comment_edit, tab)))
                                            .c_str());
        } else if (b.comment_edit && ev.hovered == kAddLangId && ImGui::BeginTooltip()) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26);
            ImGui::TextUnformatted(
                TR("The same comment in another language, in a tab of its own: one of the "
                   "program's eight, or any by its code. Nothing is translated. Other programs "
                   "call these multilingual comments."));
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        const bool fold_mark =
            ev.clicked >= FOLD_IDS && ev.clicked - FOLD_IDS < static_cast<int>(b.tree.variations.size());
        // A video's mark (#186): a click goes to its time, a right click offers to take it off.
        const auto video_mark = [&](int id) -> std::optional<std::size_t> {
            if (id < VIDEO_MARK_IDS || id - VIDEO_MARK_IDS >= static_cast<int>(video_.shown_marks.size()))
                return std::nullopt;
            return static_cast<std::size_t>(id - VIDEO_MARK_IDS);
        };
        if (const auto m = video_mark(ev.hovered); m && *m < video_.places.size() && video_.places[*m])
            ImGui::SetTooltip(
                "%s",
                (video_.lesson_mode ? trf("At {} in the lesson, the first time it shows this move · a click goes there",
                                          video::clockText(video_.shown_marks[*m].time))
                                    : trf("At {} in the video · a click goes there; a right click takes the time off",
                                          video::clockText(video_.shown_marks[*m].time)))
                    .c_str());
        if (const auto m = video_mark(ev.right_clicked); m && !video_.lesson_mode) {
            video_.menu_mark = static_cast<int>(*m);
            ImGui::OpenPopup("##video_mark_menu");
        }
        if (ImGui::BeginPopup("##video_mark_menu")) {
            const int m = video_.menu_mark;
            if (m >= 0 && m < static_cast<int>(video_.media.marks.size()) && !video_.lesson_mode) {
                ImGui::TextDisabled(
                    "%s", ("▶ " + video::clockText(video_.media.marks[static_cast<std::size_t>(m)].time)).c_str());
                if (ImGui::MenuItem(TR("Remove its time"))) {
                    const auto path = video_.media.marks[static_cast<std::size_t>(m)].path;
                    study::removeMark(video_.media, path);
                    saveVideoMedia();
                    boardToast(TR("Its time removed from the video's marks"));
                }
                if (ImGui::MenuItem(TR("Go to its time")))
                    videoSeek(video_.media.marks[static_cast<std::size_t>(m)].time);
            }
            ImGui::EndPopup();
        }
        // A comment's picture (#186): a click enlarges it, or finds it when it is missing; a right click offers to take
        // it out of the comment.
        const auto picture_at = [&](int id) -> const PictureAt* {
            if (id < PICTURE_IDS || id - PICTURE_IDS >= static_cast<int>(pictures.size())) return nullptr;
            return &pictures[static_cast<std::size_t>(id - PICTURE_IDS)];
        };
        if (const auto* p = picture_at(ev.hovered))
            ImGui::SetTooltip(
                "%s", p->missing ? trf("“{}” is not in the game's media folder · a click finds it", p->name).c_str()
                                 : TR("A click enlarges it · a right click takes it out of the comment"));
        if (const auto* p = picture_at(ev.right_clicked)) {
            picture_menu_      = std::make_pair(p->line, p->ply);
            picture_menu_file_ = p->name;
            ImGui::OpenPopup("##picture_menu");
        }
        if (ImGui::BeginPopup("##picture_menu")) {
            ImGui::TextDisabled("%s", picture_menu_file_.c_str());
            if (ImGui::MenuItem(TR("Take the picture out of the comment"))) {
                auto before = boardSnapshot();
                if (MoveNotes* notes = notesAt(b.tree, picture_menu_.first, picture_menu_.second)) {
                    const auto n = std::erase_if(notes->commands, [&](const std::string& c) {
                        const auto p = study::readPicture(c);
                        if (!p) return false;
                        const auto name =
                            std::filesystem::path(std::u8string(p->file.begin(), p->file.end())).filename().u8string();
                        return std::string(name.begin(), name.end()) == picture_menu_file_;
                    });
                    if (n > 0) {
                        boardChanged(std::move(before));
                        b.game = lineOf(b.tree, b.line);
                        boardToast(
                            TR("The picture taken out of the comment; its file stays in the game's media folder"));
                    }
                }
            }
            ImGui::EndPopup();
        }
        if (const auto* p = picture_at(ev.clicked)) {
            if (p->missing)
                findCommentPicture(p->file);
            else
                picture_zoom_ = PictureZoom{p->file, p->caption};
        } else if (const auto m = video_mark(ev.clicked)) {
            const auto mark = video_.shown_marks[*m];
            if (*m < video_.places.size() && video_.places[*m])
                showBoardLine(video_.places[*m]->first, video_.places[*m]->second);
            videoSeek(mark.time);
            if (!video_.lesson_mode) video_.followed = static_cast<int>(*m);  // a lesson: its step found at the time
        } else if (fold_mark) {  // a variation's ▸ ▾, or what a folded one hides (#183)
            const int v = ev.clicked - FOLD_IDS;
            boardFoldVariation(v, !b.tree.variations[static_cast<std::size_t>(v)].folded);
        } else if (ev.clicked >= FOLD_IDS) {
            // The spelling's offer under the comment field: spellEvents() above.
        } else if (const auto* p = pill(ev.clicked)) {
            b.lang_shown[p->key] = p->lang;  // never written: the reader's choice
        } else if (ev.clicked >= kTabIds) {
            // The comment editor's tabs: above.
        } else if (const auto* l = link(ev.clicked)) {
            const auto opened = *l;  // the notation is made again by what it opens
            openCommentLink(opened);
        } else if (const auto* c = comment(ev.double_clicked)) {
            showBoardLine(c->line, c->ply);
            boardComment(c->before, c->assistant);
        } else if (ev.clicked >= PENDING_IDS) {
            b.repair_hidden = false;  // a move waiting: its repair panel (#166)
        } else if (sheetBoard() && ev.double_clicked > 0 && ev.double_clicked < kCommentIds) {
            // A move retyped in place: its time, or another move, the rest replayed (#166).
            const int line = ev.double_clicked / 100000 - 1, ply = ev.double_clicked % 100000;
            showBoardLine(line, ply);
            const int owner  = ownerOf(b.tree, line, ply - 1);
            const auto shown = lineOf(b.tree, owner);
            if (ply >= 1 && ply <= static_cast<int>(shown.moves.size()))
                openMoveFieldFor(BoardPage::MoveFor::Retype, owner, ply - 1,
                                 localSan(shown.moves[static_cast<std::size_t>(ply - 1)].san) + " ");
        } else if (const auto* at = comment(ev.clicked)) {
            showBoardLine(at->line, at->ply);
            b.preview.reset();
        } else if (ev.clicked >= 0) {
            showBoardLine(ev.clicked / 100000 - 1, ev.clicked % 100000);
            b.preview.reset();
            // The video (#186): the move marked at its time while syncing, else its time sought when it has one.
            (void)videoMoveClicked(b.line, b.ply);
        }
        if (const auto* c = comment(ev.hovered)) {
            std::string tip = c->assistant ? TR("The assistant's comment · a double click corrects it, and it "
                                                "becomes yours · Ctrl+Z takes it back")
                                           : TR("A double click corrects the comment");
            // What it rests on, when it was written in this session (R9).
            if (const MoveNotes* notes = c->assistant ? notesAt(b.tree, c->line, c->ply) : nullptr) {
                auto it = assistant_basis_.find(notes->assistant);
                for (const auto& l : notes->assistant_langs)  // put marked with its language (#190)
                    if (it == assistant_basis_.end()) it = assistant_basis_.find(l.text);
                if (it != assistant_basis_.end()) {
                    tip += "\n\n" + std::string(TR("What it rests on:"));
                    for (const auto& s : it->second) tip += "\n· " + s;
                }
            }
            if (ImGui::BeginTooltip()) {
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30);
                ImGui::TextUnformatted(tip.c_str());
                ImGui::PopTextWrapPos();
                ImGui::EndTooltip();
            }
        }
        // A variation's fold mark (#183).
        if (ev.hovered >= FOLD_IDS && ev.hovered - FOLD_IDS < static_cast<int>(b.tree.variations.size())) {
            const bool folded = b.tree.variations[static_cast<std::size_t>(ev.hovered - FOLD_IDS)].folded;
            const auto key    = keys::name("fold_variation");
            ImGui::SetTooltip("%s", folded ? trf("Unfold the variation{}\nOther programs call it expanding it",
                                                 key.empty() ? std::string() : " · " + key)
                                                 .c_str()
                                           : trf("Fold the variation{} · {}: all but the line you are on\nOther "
                                                 "programs call it collapsing it",
                                                 key.empty() ? std::string() : " · " + key, keys::name("fold_others"))
                                                 .c_str());
        }
        // The symbols of a hovered move, named (#182): beside what the main line's move says, alone for a variation's.
        std::string symbols;
        if (proto && ev.hovered >= 0 && ev.hovered < kCommentIds)
            if (const MoveNotes* notes = notesAt(b.tree, ev.hovered / 100000 - 1, ev.hovered % 100000))
                for (const uint8_t nag : notes->nags)
                    symbols += (symbols.empty() ? "" : "\n") + nagText(nag) + "  " + nagName(nag);
        if (!symbols.empty() && ev.hovered / 100000 > 0) ImGui::SetTooltip("%s", symbols.c_str());
        // A move of the game: what its engine said and its judgement; in the Chess space, a tournament engine's every
        // field (#87).
        if (ev.hovered >= 0 && ev.hovered < kCommentIds && ev.hovered / 100000 == 0) {
            const int i = ev.hovered % 100000 - 1;
            if (i >= 0 && i < static_cast<int>(main.moves.size()) && proto &&
                playerEvaluation(main.moves[static_cast<std::size_t>(i)])) {
                drawEngineMoveTip(i + 1, static_cast<std::size_t>(i) < b.judged.size()
                                             ? b.judged[static_cast<std::size_t>(i)]
                                             : MoveReview{});
            } else if (i >= 0 && i < static_cast<int>(main.moves.size())) {
                const auto& m = main.moves[static_cast<std::size_t>(i)];
                std::string tip;
                if (m.score && !m.book) {
                    tip = fmt::format("{}/{}  {}", ui::formatScore(m.score), m.depth,
                                      m.time_ms >= 0 ? ui::formatClock(m.time_ms) : "");
                }
                const auto judged = static_cast<std::size_t>(i) < b.judged.size()
                                        ? b.judged[static_cast<std::size_t>(i)]
                                        : MoveReview{};
                if (judged.judgement != Judgement::None) tip += (tip.empty() ? "" : "\n") + judgementTip(i, judged);
                if (!symbols.empty()) tip += (tip.empty() ? "" : "\n") + symbols;
                if (clocks && (m.clock_ms || m.notes.emt_ms)) tip += (tip.empty() ? "" : "\n") + clockTip(m);  // #166
                if (!tip.empty()) ImGui::SetTooltip("%s", tip.c_str());
            }
        }
        // A move a lesson showed (#186): its moment, whether marked or not, after what the move's own tooltip says.
        if (proto && video_.lesson_mode && ev.hovered > 0 && ev.hovered < kCommentIds)
            if (const auto m = videoMarkAt(ev.hovered / 100000 - 1, ev.hovered % 100000)) {
                ImGui::BeginTooltip();
                ImGui::TextUnformatted(
                    trf("▶ {} · a click goes there", video::clockText(video_.shown_marks[*m].time)).c_str());
                ImGui::EndTooltip();
            }
        // A null move (#183): what it is.
        if (proto && ev.hovered > 0 && ev.hovered < kCommentIds) {
            const auto hovered = lineOf(b.tree, ev.hovered / 100000 - 1);
            const int i        = ev.hovered % 100000 - 1;
            if (i >= 0 && i < static_cast<int>(hovered.moves.size()) &&
                isNullMove(hovered.moves[static_cast<std::size_t>(i)].move))
                ImGui::SetTooltip("%s", trf("A null move: the side to move passes, to show what the other threatens "
                                            "({}). Written -- in the PGN.",
                                            keys::name("null_move"))
                                            .c_str());
        }
        // A variation's move: promote it, remove it.
        if (ev.right_clicked >= 0 && ev.right_clicked < kCommentIds && ev.right_clicked / 100000 > 0) {
            b.menu_line    = ev.right_clicked / 100000 - 1;
            move_menu_ply_ = ev.right_clicked % 100000;
            ImGui::OpenPopup("##variation_menu");
        }
        // A tournament engine's move, in the Chess space: the line it expected on the board or as a variation, its
        // comment as it is (#87, mockup M12, board 8).
        if (proto && !b.variantGame() && ev.right_clicked > 0 && ev.right_clicked < kCommentIds &&
            ev.right_clicked / 100000 == 0 && ev.right_clicked <= static_cast<int>(main.moves.size()) &&
            playerEvaluation(main.moves[static_cast<std::size_t>(ev.right_clicked - 1)])) {
            engine_menu_ply_ = ev.right_clicked;
            ImGui::OpenPopup("##engine_move_menu");
        } else if (proto && ev.right_clicked > 0 && ev.right_clicked < kCommentIds && ev.right_clicked / 100000 == 0 &&
                   ev.right_clicked <= static_cast<int>(main.moves.size())) {
            // Another move of the main line: the game into the repertoire up to it (#178).
            move_menu_ply_ = ev.right_clicked;
            ImGui::OpenPopup("##move_menu");
        }
        // The game, its main line or a variation, into the repertoire up to the move (#178): the line shown there.
        const auto to_repertoire_item = [&](int line, int ply) {
            if (!proto || ply < 1) return;
            if (ImGui::MenuItem(TR("To the repertoire up to here"), keys::name("to_repertoire").c_str())) {
                showBoardLine(line, ply);
                openToRepertoire(static_cast<std::size_t>(ply));
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("The game's moves up to this one into a repertoire: what it adds is shown "
                                           "first, Enter adds it"));
        };
        // A video attached to the game (#186): attached, shown again, the move's time taken off.
        const auto video_items = [&](int line, int ply) {
            if (!proto) return;
            ImGui::Separator();
            if (const auto m = videoMarkAt(line, ply);
                m && !video_.lesson_mode && ImGui::MenuItem(TR("Remove its time"))) {
                study::removeMark(video_.media, video_.media.marks[*m].path);
                saveVideoMedia();
            }
            if (!video_.key.empty() && video_.closed && ImGui::MenuItem(TR("Show the video"))) openVideoPanel(true);
            if (ImGui::MenuItem(TR("Attach a video…"))) askAttachVideo();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("A video made elsewhere, played beside the board and synced to the moves. "
                                           "Other programs call this attaching media."));
            // A lesson recorded on the board (#186): recorded, or continued; removed, its files shown first.
            if (ImGui::MenuItem(lesson_rec_ ? TR("Stop recording the lesson") : TR("Record a lesson"),
                                keys::name("lesson_record").c_str()))
                toggleLessonRecording();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("The voice, the moves, the arrows and the going back and forth, each at its "
                                           "time. Other programs call this a voice-over or an audio commentary."));
            if (video_.media.lesson && !lesson_rec_ && ImGui::MenuItem(TR("Remove the lesson…"))) askRemoveLesson();
        };
        if (ImGui::BeginPopup("##move_menu")) {
            ImGui::TextDisabled("%s", boardMoveLabel(move_menu_ply_).c_str());
            to_repertoire_item(-1, move_menu_ply_);
            questionMenuItem(move_menu_ply_);        // the author's question (#130)
            pairMenuItems(-1, move_menu_ply_);       // a score sheet's pair inserted or taken out (#166)
            annotatorMenuItems(-1, move_menu_ply_);  // the game starts here (#183)
            video_items(-1, move_menu_ply_);
            ImGui::EndPopup();
        }
        if (ImGui::BeginPopup("##engine_move_menu")) {
            const int ply = engine_menu_ply_;
            if (ply >= 1 && ply <= static_cast<int>(main.moves.size())) {
                const auto& m    = main.moves[static_cast<std::size_t>(ply - 1)];
                const auto line  = expectedLine(m, b.chess960);
                const auto label = boardMoveLabel(ply);
                ImGui::TextDisabled("%s", label.c_str());
                ImGui::BeginDisabled(line.empty());
                if (ImGui::MenuItem(TR("The line it expected, on the board"))) {
                    showBoardLine(-1, ply);
                    auto name = main.header(m.mover == chess::Color::WHITE ? "White" : "Black");
                    if (name.empty() || name == "?") name = m.mover == chess::Color::WHITE ? TR("White") : TR("Black");
                    b.preview = BoardPreview{
                        ply, ply, line,
                        trf("{} expected {}", name, localLine(pvToSan(boardAt(main, b.chess960, ply), line, 6))),
                        false};
                }
                if (ImGui::MenuItem(TR("The line it expected, as a variation"))) boardExpectedVariation(ply);
                ImGui::EndDisabled();
                if (ImGui::MenuItem(TR("Copy its comment as it is")))
                    ImGui::SetClipboardText(study::engineComment(m).c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", TR("The engine's comment as the PGN has it: every field the tournament "
                                               "wrote."));
                to_repertoire_item(-1, ply);
                questionMenuItem(ply);        // #130
                annotatorMenuItems(-1, ply);  // #183
                video_items(-1, ply);         // #186
            }
            ImGui::EndPopup();
        }
        if (ImGui::BeginPopup("##variation_menu")) {
            if (ImGui::MenuItem(TR("Promote the variation"))) {
                const int line = promoteVariation(b.tree, b.menu_line);
                b.game         = lineOf(b.tree, line);
                showBoardLine(line, b.ply);
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s",
                                  TR("It becomes the line it branches from; that line's moves after it become the "
                                     "variation."));
            if (ImGui::MenuItem(TR("Delete the variation"))) {
                const int ply    = b.ply;
                const int branch = branchPly(b.tree, b.menu_line, b.ply);
                const bool shown = b.line >= 0;
                const int parent = removeVariation(b.tree, b.menu_line);
                b.game           = lineOf(b.tree, shown ? parent : -1);
                showBoardLine(shown ? parent : -1, shown ? std::min(ply, branch) : ply);
            }
            if (ImGui::MenuItem(TR("Copy the variation"))) {
                const auto line = lineOf(b.tree, b.menu_line);
                if (b.variantGame()) {  // a variant's (#215): its moves as the notation has them
                    std::string text;
                    const auto& var = b.tree.variations[static_cast<std::size_t>(b.menu_line)];
                    GamePosition at(line, false, b.variant, var.from);
                    for (std::size_t i = static_cast<std::size_t>(var.from); i < line.moves.size(); ++i) {
                        if (at.sideToMove() == chess::Color::WHITE || i == static_cast<std::size_t>(var.from))
                            text += fmt::format("{}{} ", at.fullMoveNumber(),
                                                at.sideToMove() == chess::Color::WHITE ? "." : "...");
                        text += line.moves[i].san + " ";
                        at.play(line.moves[i].move);
                    }
                    if (!text.empty()) text.pop_back();
                    ImGui::SetClipboardText(text.c_str());
                } else {
                    std::vector<std::string> uci;
                    for (const auto& m : line.moves) uci.push_back(chess::uci::moveToUci(m.move, b.chess960));
                    const auto& var = b.tree.variations[static_cast<std::size_t>(b.menu_line)];
                    const std::vector<std::string> own(uci.begin() + var.from, uci.end());
                    ImGui::SetClipboardText(pvToSan(boardAt(line, b.chess960, var.from), own, own.size()).c_str());
                }
            }
            to_repertoire_item(b.menu_line, move_menu_ply_);
            pairMenuItems(b.menu_line, move_menu_ply_);       // #166
            annotatorMenuItems(b.menu_line, move_menu_ply_);  // its moves inserted (#183)
            video_items(b.menu_line, move_menu_ply_);         // #186
            ImGui::EndPopup();
        }
    }
    b.followed      = b.ply;
    b.followed_line = b.line;
    moves_region.reset();  // its group ends inside the child
    ImGui::EndChild();
    if (question > 0) drawQuestionEditor();
    if (strip > 0) drawThisMove();
    if (chips > 0) drawEngineTagChips();
    ui::endCard();
}

void App::drawBoardTable() {
    auto& b          = board_;
    const auto& main = b.tree.main;
    if (main.moves.empty()) {
        ImGui::TextDisabled("%s", TR("Play a move on the board, or open a game."));
        return;
    }
    // Each move with what its engine said: score (White's), depth, time.
    int64_t longest = 1;
    for (const auto& m : main.moves) longest = std::max(longest, m.time_ms);
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY;
    if (!ImGui::BeginTable("##moves_table", 9, flags)) return;
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, px(34));
    for (const char* side : {TR("White"), TR("Black")}) {
        ImGui::TableSetupColumn(side, ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn(TR("Eval"), ImGuiTableColumnFlags_WidthStretch, 0.9f);
        ImGui::TableSetupColumn(TR("Depth"), ImGuiTableColumnFlags_WidthStretch, 0.7f);
        ImGui::TableSetupColumn(TR("Time"), ImGuiTableColumnFlags_WidthStretch, 1.3f);
    }
    ImGui::TableHeadersRow();
    const auto start  = boardAt(main, b.chess960, 0);
    const bool black  = start.sideToMove() == chess::Color::BLACK;
    const int first   = start.fullMoveNumber();
    const int on_main = boardMainPly();
    const int rows    = (static_cast<int>(main.moves.size()) + (black ? 1 : 0) + 1) / 2;
    ImGuiListClipper clipper;
    clipper.Begin(rows);
    while (clipper.Step()) {
        for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%d.", first + r);
            for (int side = 0; side < 2; ++side) {
                const int i = r * 2 + side - (black ? 1 : 0);  // the move's index
                if (i < 0 || i >= static_cast<int>(main.moves.size())) {
                    for (int k = 0; k < 4; ++k) ImGui::TableNextColumn();
                    continue;
                }
                const auto& m     = main.moves[static_cast<std::size_t>(i)];
                const auto judged = static_cast<std::size_t>(i) < b.judged.size()
                                        ? b.judged[static_cast<std::size_t>(i)].judgement
                                        : Judgement::None;
                ImGui::TableNextColumn();
                if (judged != Judgement::None) {
                    auto bg = judgementColour(judged);
                    bg      = (bg & ~IM_COL32_A_MASK) | (IM_COL32(0, 0, 0, 50) & IM_COL32_A_MASK);
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, bg);
                }
                if (m.book) ImGui::PushStyleColor(ImGuiCol_Text, ui::MUTED4);
                const auto label = fmt::format("{}{}##t{}", m.san, judgementMark(judged), i);
                if (ImGui::Selectable(label.c_str(), on_main == i + 1 && b.line < 0, ImGuiSelectableFlags_None))
                    showBoardLine(-1, i + 1);
                if (m.book) ImGui::PopStyleColor();
                ImGui::TableNextColumn();
                if (m.book) {
                    ImGui::TextDisabled("%s", TR("book"));
                } else if (m.score) {
                    ImGui::TextUnformatted(ui::formatScore(whiteScore(*m.score, m.mover)).c_str());
                }
                ImGui::TableNextColumn();
                if (!m.book && m.depth > 0) ImGui::Text("%d", m.depth);
                ImGui::TableNextColumn();
                if (!m.book && m.time_ms >= 0) {
                    ImGui::TextUnformatted(ui::formatClock(m.time_ms).c_str());
                    ImGui::SameLine(0, px(4));
                    const ImVec2 p = ImGui::GetCursorScreenPos();
                    const float w  = px(36) * static_cast<float>(m.time_ms) / static_cast<float>(longest);
                    ImGui::GetWindowDrawList()->AddRectFilled(
                        ImVec2(p.x, p.y + ImGui::GetTextLineHeight() * 0.35f),
                        ImVec2(p.x + std::max(1.0f, w), p.y + ImGui::GetTextLineHeight() * 0.7f),
                        ImGui::GetColorU32(ImGuiCol_TextDisabled), px(2));
                    ImGui::Dummy(ImVec2(px(36), ImGui::GetTextLineHeight()));
                }
            }
        }
    }
    ImGui::EndTable();
}

float App::thisMoveHeight() const {
    const auto& b = board_;
    const auto& m = b.game.moves[static_cast<std::size_t>(b.ply - 1)];
    int rows = 1 + (!m.book && m.pv.find(' ') != std::string::npos ? 1 : 0) +
               (static_cast<std::size_t>(b.ply) < b.tb.size() && b.tb[static_cast<std::size_t>(b.ply)] != -2 ? 1 : 0);
    for (const auto* r : shownReviews())
        if (static_cast<std::size_t>(b.ply) < r->positions.size()) ++rows;
    return static_cast<float>(rows) * ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y * 2;
}

int App::judgedPly(int direction) const {
    const auto& b   = board_;
    const int total = static_cast<int>(std::min(b.judged.size(), b.tree.main.moves.size()));
    for (int ply = boardMainPly() + direction; ply >= 1 && ply <= total; ply += direction) {
        if (b.judged[static_cast<std::size_t>(ply - 1)].judgement != Judgement::None) return ply;
    }
    return -1;
}

void App::drawThisMove() {
    const ui::TopicRegion region(guide::topics::ThisMove);
    auto& b       = board_;
    const int ply = b.ply;
    // Another game opened during the frame (a quoted game clicked, #185): its room was made for the game before.
    if (ply <= 0 || ply > static_cast<int>(b.game.moves.size())) return;
    const auto& m    = b.game.moves[static_cast<std::size_t>(ply - 1)];
    const auto prior = boardAt(b.game, b.chess960, ply - 1);
    const auto after = boardAt(b.game, b.chess960, ply);
    const auto split = [](const std::string& pv) {
        std::vector<std::string> out;
        std::istringstream in(pv);
        for (std::string w; in >> w;) out.push_back(w);
        return out;
    };
    const auto name_of = [&](chess::Color c) {
        auto name = b.game.header(c == chess::Color::WHITE ? "White" : "Black");
        return name.empty() || name == "?" ? std::string(c == chess::Color::WHITE ? TR("White") : TR("Black")) : name;
    };
    const auto white = [](fastchess::Score score, chess::Color stm) {
        if (stm == chess::Color::BLACK) score.value = -score.value;
        return ui::formatScore(score);
    };
    const auto reviews = shownReviews();
    float label_w      = ImGui::CalcTextSize(TR("This move")).x;
    label_w            = std::max(label_w, ImGui::CalcTextSize(TR("It expected")).x);
    for (const auto* r : reviews) label_w = std::max(label_w, ImGui::CalcTextSize(r->engine.c_str()).x);
    label_w += px(12);
    const float show_w = ImGui::CalcTextSize(TR("Show")).x + ImGui::GetStyle().FramePadding.x * 2;
    int row_id         = 0;
    // A row: its label, its text (cut to the room), a Show that lays a line on the board.
    const auto row = [&](const std::string& label, const std::string& text, int base, std::vector<std::string> line,
                         const std::string& line_label) {
        ImGui::PushID(row_id++);
        const float start = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", label.c_str());
        ImGui::SameLine(start + label_w);
        const float room  = ImGui::GetContentRegionAvail().x - (line.empty() ? 0.0f : show_w + px(8));
        std::string shown = text;
        while (!shown.empty() && ImGui::CalcTextSize(shown.c_str()).x > room) shown.pop_back();
        if (shown.size() < text.size() && shown.size() > 3) shown = shown.substr(0, shown.size() - 3) + "…";
        ImGui::TextUnformatted(shown.c_str());
        if (shown.size() < text.size() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text.c_str());
        if (!line.empty()) {
            ImGui::SameLine(ImGui::GetContentRegionMax().x - show_w);
            const bool on = b.preview && !b.preview->hover && b.preview->label == line_label;
            if (ImGui::SmallButton(on ? TR("Back") : TR("Show"))) {
                if (on)
                    b.preview.reset();
                else
                    b.preview = BoardPreview{base, b.ply, std::move(line), line_label, false};
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("The line on the board, the game untouched."));
        }
        ImGui::PopID();
    };

    ImGui::Separator();
    // The move, and what the engine that played it said.
    const int number  = prior.fullMoveNumber();
    const auto judged = (b.line < 0 || boardMainPly() == ply) && static_cast<std::size_t>(ply - 1) < b.judged.size()
                            ? b.judged[static_cast<std::size_t>(ply - 1)]
                            : MoveReview{};
    std::string text  = fmt::format("{}{}{}{}", number, m.mover == chess::Color::WHITE ? "." : "…", boardSan(m.san),
                                    judgementMark(judged.judgement));
    if (m.book) {
        text += "   " + std::string(TR("book move"));
    } else if (m.score) {
        text += "   " + name_of(m.mover) + ": " + white(*m.score, m.mover);
        if (m.depth > 0)
            text += m.seldepth > 0 ? fmt::format(" · d{}/{}", m.depth, m.seldepth) : fmt::format(" · d{}", m.depth);
        // In the Chess space, the time of a tournament's ChessBase style too, its [%emt] (#87).
        if (const auto t = chessBoard() ? moveTime(m) : m.time_ms; t >= 0) text += " · " + ui::formatClock(t);
        if (m.nodes > 0) text += " · " + ui::formatCount(m.nodes) + " n";
        if (m.nps > 0) text += " · " + ui::formatCount(static_cast<uint64_t>(m.nps)) + " n/s";
        if (m.tbhits > 0) text += " · TB " + ui::formatCount(m.tbhits);
    }
    row(TR("This move"), text, 0, {}, "");
    // The line it expected after it: in the Chess space, in the reader's piece letters.
    if (!m.book) {
        auto pv = split(m.pv);
        if (pv.size() > 1) {
            pv.erase(pv.begin());
            const auto local = [&](std::string line) { return chessBoard() ? localLine(line) : line; };
            const auto san   = local(pvToSan(after, pv, 10));
            row(TR("It expected"), san, ply, pv, trf("{} expected {}", name_of(m.mover), local(pvToSan(after, pv, 6))));
        }
    }
    // The tablebases: the result after the move, and whether the move kept the one before it.
    if ((b.line < 0 || boardMainPly() == ply) && static_cast<std::size_t>(ply) < b.tb.size() &&
        b.tb[static_cast<std::size_t>(ply)] != -2) {
        const int now  = b.tb[static_cast<std::size_t>(ply)];
        const auto stm = after.sideToMove();
        std::string tb = tablebaseScore(now, stm);
        const int was  = b.tb[static_cast<std::size_t>(ply - 1)];
        if (was != -2) {
            const char* before_score = tablebaseScore(was, prior.sideToMove());
            tb = std::string(before_score) == tb ? trf("{}, kept", tb)
                                                 : trf("{} → {}: the move spoils it", before_score, tb);
        }
        row(TR("Tablebases"), tb, 0, {}, "");
        ui::topic(guide::topics::BoardTablebases);
    }
    // Each analysis's verdict, and its best line from the position before the move: of the game's moves only.
    const bool on_main = b.line < 0 || boardMainPly() == b.ply;
    for (std::size_t i = 0; i < reviews.size() && on_main; ++i) {
        const auto& r = *reviews[i];
        if (static_cast<std::size_t>(ply) >= r.positions.size()) continue;
        const auto& before = r.positions[static_cast<std::size_t>(ply - 1)];
        MoveReview verdict;
        if (i == 0) {
            verdict = judged;
        } else if (const auto all = reviewMoves(b.game, b.chess960, r);
                   static_cast<std::size_t>(ply - 1) < all.size()) {
            verdict = all[static_cast<std::size_t>(ply - 1)];
        }
        std::string what;
        const auto best      = legalPrefix(prior, {before.best}, 1);
        const auto best_text = best.empty() || !before.score ? std::string()
                                                             : chess::uci::moveToSan(prior, best.front()) + " (" +
                                                                   white(*before.score, prior.sideToMove()) + ")";
        if (!before.score || !r.positions[static_cast<std::size_t>(ply)].score) {
            what = "…";
        } else if (verdict.best) {
            what = trf("The best move ({})", white(*before.score, prior.sideToMove()));
        } else {
            const char* kind = verdict.judgement == Judgement::Blunder      ? TR("Blunder")
                               : verdict.judgement == Judgement::Mistake    ? TR("Mistake")
                               : verdict.judgement == Judgement::Inaccuracy ? TR("Inaccuracy")
                                                                            : nullptr;
            what             = kind ? trf("{}: {:.0f} % of the winning chances lost", kind, verdict.loss)
                                    : trf("{:.0f} % of the winning chances lost", verdict.loss);
            if (!best_text.empty()) what += " · " + trf("best {}", best_text);
        }
        row(r.engine, what, ply - 1, split(before.pv), trf("{}: {}", r.engine, pvToSan(prior, split(before.pv), 6)));
    }
}

// ---------------------------------------------------------------------------
// The game graph

float App::boardGraphHeight() const {
    const auto& b = board_;
    if (b.game.moves.empty() || b.variantGame()) return 0.0f;  // a variant's game: no engine's curve (#215)
    const float pad = ImGui::GetStyle().WindowPadding.y * 2;
    if (b.settings.graph.folded) return foldedGraphHeight() + pad;
    return std::floor(std::max(px(230), std::min(px(320), ImGui::GetContentRegionAvail().y * 0.36f)));
}

std::string App::boardGraphTip(int ply) const {
    const auto& b     = board_;
    const auto judged = ply > 0 && static_cast<std::size_t>(ply - 1) < b.judged.size()
                            ? b.judged[static_cast<std::size_t>(ply - 1)]
                            : MoveReview{};
    auto tip =
        graphMoveTip(b.tree.main, ply, judged.judgement != Judgement::None ? judgementMark(judged.judgement) : "");
    const auto* review = shownReview();
    if (!tip.empty() && review && static_cast<std::size_t>(ply) < review->positions.size()) {
        const auto& pos = review->positions[static_cast<std::size_t>(ply)];
        if (const float v = graphPawns(pos.score, ~b.tree.main.moves[static_cast<std::size_t>(ply - 1)].mover);
            std::isfinite(v)) {
            const auto score =
                ui::formatScore(whiteScore(*pos.score, ~b.tree.main.moves[static_cast<std::size_t>(ply - 1)].mover));
            // A position taken as Lichess's evaluations kept offline have it (#58), not searched.
            tip += "\n" + (pos.known ? trf("Lichess offline, depth {}: {}", pos.depth, score)
                                     : trf("Analysis ({}): {}", review->engine, score));
        }
    }
    return tip;
}

std::string App::reviewCeilingText(int64_t ceiling) const {
    // The Chess space's passes are of nodes (#61): its last one, as many thousands as milliseconds.
    return ceiling <= 0   ? std::string(TR("until stopped"))
           : chessBoard() ? reviewNodesText(passNodes(reviewPasses(ceiling) - 1))
                          : trf("{} per position", ui::formatClock(ceiling));
}

void App::setReviewCeiling(int64_t ceiling) {
    board_.settings.review_ceiling_ms = ceiling;
    saveBoardSettings();
}

void App::drawBoardGraph(float height) {
    auto& b = board_;
    if (height <= 0) return;
    ui::beginCard("board_graph", ImVec2(0, height));
    std::optional<ui::TopicRegion> region(std::in_place, guide::topics::GameGraph);
    const auto reviews = shownReviews();
    std::vector<GraphAnalysis> analyses;
    for (std::size_t i = 0; i < reviews.size(); ++i) {
        analyses.push_back({reviews[i]->engine, i == 0 && reviews.size() > 1 ? TR("judge") : TR("analysis"),
                            reviewColour(i, reviews[i]->engine), reviews[i]});
    }
    // The study Board's engines side by side (#78): what each one's search said of the game's positions it reached,
    // a thin line of its colour, unless it has an analysis of the game; the first's is the curve when none has.
    const auto with_menu = analyses.size();
    if (chessBoard() && !b.trails.empty() && b.trails_key == reviewKey(b.tree.main)) {
        const auto list = analysisEngines(b.settings);
        for (std::size_t k = 0; k < list.size(); ++k) {
            if (std::any_of(reviews.begin(), reviews.end(), [&](const auto* r) { return r->engine == list[k].engine; }))
                continue;
            const auto it = b.trails.find(list[k].engine);
            if (it != b.trails.end())
                analyses.push_back({list[k].engine, TR("live analysis"), sideColour(k), &it->second});
        }
    }
    auto graph      = buildGameGraph(b.tree.main, b.chess960, b.settings.graph.chart, analyses, b.judged);
    graph.tablebase = boardTablebasePly();
    // A mark is settled when the last pass did not change it and every other analysis judged the move alike.
    if (!b.reviews.empty()) {
        const auto& previous = b.reviews.front().previous;
        std::vector<std::vector<MoveReview>> others;
        for (std::size_t i = 1; i < b.reviews.size(); ++i) {
            if (b.reviews[i].complete(b.tree.main.moves.size()))
                others.push_back(reviewMoves(b.tree.main, b.chess960, b.reviews[i]));
        }
        for (auto& m : graph.marks) {
            const auto i = static_cast<std::size_t>(m.ply - 1);
            m.hollow     = i < previous.size() && previous[i] != static_cast<int8_t>(m.judgement);
            for (const auto& o : others) m.hollow |= i < o.size() && o[i].judgement != m.judgement;
        }
    }
    GraphDraw draw;
    draw.current       = boardMainPly();
    draw.tip           = [this](int ply) { return boardGraphTip(ply); };
    draw.can_add       = !b.tree.main.moves.empty() && !(b.watching && b.match && b.match_state.running);
    draw.analyses_menu = true;
    draw.menu_analyses = static_cast<int>(with_menu);  // not the live analysis's lines
    // The analyses in passes: where they are, what each position got.
    const bool running = b.reviewing() && b.review_game_key == b.review_key;
    if (running) {
        const auto ceiling = b.settings.review_ceiling_ms;
        const int passes   = reviewPasses(ceiling);
        int pass           = 1 << 20;
        std::size_t done = 0, all = 0;
        for (const auto& t : b.review_tasks) pass = std::min(pass, t.state.pass);
        for (const auto& t : b.review_tasks) {
            if (t.state.pass != pass) {
                done += t.state.done.size();  // waiting for the others
            } else {
                done += static_cast<std::size_t>(std::count(t.state.done.begin(), t.state.done.end(), true));
            }
            all += t.state.done.size();
        }
        // The Chess space's passes are of nodes (#61).
        if (chessBoard())
            draw.progress =
                ceiling > 0
                    ? trf("pass {} of {} · {} · {}/{}", pass + 1, passes, reviewNodesText(passNodes(pass)), done, all)
                    : trf("pass {} · {} · {}/{}", pass + 1, reviewNodesText(passNodes(pass)), done, all);
        else
            draw.progress = ceiling > 0 ? trf("pass {} of {} · {} per position · {}/{}", pass + 1, passes,
                                              ui::formatClock(passTime(pass)), done, all)
                                        : trf("pass {} · {} per position · {}/{}", pass + 1,
                                              ui::formatClock(passTime(pass)), done, all);
        if (b.analysing)
            draw.progress +=
                " · " + std::string(chessBoard() ? TR("paused while Alt+A analyses") : TR("paused while A analyses"));
        const auto& job = b.review_tasks.front().state;
        // The positions Lichess's evaluations kept offline know deep enough, taken as they are (#58).
        const auto known = static_cast<int>(std::count_if(job.live.positions.begin(), job.live.positions.end(),
                                                          [](const PositionEval& p) { return p.known; }));
        if (known > 0)
            draw.progress +=
                " · " + trn("{} position known from Lichess", "{} positions known from Lichess", known, known);
        const int top   = ceiling > 0 ? passes : pass + 1;
        for (const int level : job.level)
            graph.level.push_back(level < 0 ? 0.0f : static_cast<float>(level + 1) / static_cast<float>(top));
        draw.action = TR("Stop");
        draw.action_tip =
            chessBoard() ? TR("Alt+G: stop the analysis of the game. Its passes done are kept, and it goes on from "
                              "there next time.")
                         : TR("G: stop the analysis of the game. Its passes done are kept, and it goes on from there "
                              "next time.");
    } else if (b.reviewing() && !chessBoard()) {  // another game's, still going
        draw.action = TR("Stop the game's analysis");
        draw.action_tip =
            TR("G: stop the analysis of the game. Its passes done are kept, and it goes on from there "
               "next time.");
    } else if (!b.reviewing() && draw.can_add) {
        // An analysis goes on from the passes done the same way: a number of nodes in the Chess space (#61), a time
        // in the Engines space; done the other way, it is made again.
        bool more = false, other_way = false;
        for (const auto& r : b.reviews) {
            const bool same_way = chessBoard() ? r.passes > 0 && r.nodes == passNodes(r.passes - 1) : r.nodes == 0;
            more |= same_way && r.passes > 0 && r.passes < reviewPasses(b.settings.review_ceiling_ms);
            other_way |= !same_way && r.passes > 0;
        }
        draw.action = more                                               ? TR("Continue the analysis")
                      : b.reviews.empty() || (other_way && chessBoard()) ? TR("Analyse the game")
                                                                         : nullptr;
        draw.action_tip =
            chessBoard() ? TR("Alt+G: the analysis engine goes through every position of the game, in the background, "
                              "then again further at each pass: the graph comes at once and sharpens.")
                         : TR("G: the analysis engine goes through every position of the game, in the background, "
                              "then again for longer at each pass: the graph comes at once and sharpens.");
    }
    // In the Chess space, both are on the page's title line.
    draw.action_key = draw.action && !chessBoard() ? "G" : nullptr;
    if ((draw.can_add || draw.action) && !chessBoard()) draw.menu_tip = TR("How far the analysis of the game goes.");
    const auto ev = drawGameGraph("##board_graph", graph, b.settings.graph, draw,
                                  ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y));
    if (ev.go_to >= 0) showBoardLine(-1, ev.go_to);
    if (ev.view_changed) saveBoardSettings();
    if (ev.action) b.reviewing() ? cancelGameReview() : startGameReview();
    if (ev.menu) ImGui::OpenPopup("##review_ceiling_menu");
    if (ImGui::BeginPopup("##review_ceiling_menu")) {
        ImGui::TextDisabled("%s", TR("Refine the analysis of the game up to"));
        for (const int64_t ceiling : REVIEW_CEILINGS) {
            if (ImGui::MenuItem(reviewCeilingText(ceiling).c_str(), nullptr, b.settings.review_ceiling_ms == ceiling))
                setReviewCeiling(ceiling);
        }
        ImGui::EndPopup();
    }
    if (ev.judge >= 0 && static_cast<std::size_t>(ev.judge) < reviews.size())
        judgeWith(reviews[static_cast<std::size_t>(ev.judge)]->engine);
    if (ev.remove >= 0 && static_cast<std::size_t>(ev.remove) < reviews.size())
        removeReview(reviews[static_cast<std::size_t>(ev.remove)]->engine);
    // Another engine: those of the library that have no analysis of the game yet.
    if (ev.add_analysis) ImGui::OpenPopup("##add_analysis");
    if (ImGui::BeginPopup("##add_analysis")) {
        ImGui::TextDisabled("%s", TR("Another engine analyses the game too, for as long at each pass:"));
        bool any = false;
        for (const auto& e : engines_) {
            if (e.inactive ||
                std::any_of(reviews.begin(), reviews.end(), [&](const auto* r) { return r->engine == e.name; }))
                continue;
            any = true;
            if (ImGui::MenuItem(e.name.c_str())) addReviewEngine(e.name);
        }
        if (!any) ImGui::TextDisabled("%s", TR("Every engine of the library analyses it already."));
        ImGui::EndPopup();
    }
    region.reset();  // its group ends inside the card
    ui::endCard();
}

std::string App::boardMoveLabel(int ply) const {
    const auto& main = board_.tree.main;
    if (ply <= 0 || ply > static_cast<int>(main.moves.size())) return {};
    const GamePosition before(main, board_.chess960, board_.variant, ply - 1);  // a variant's too (#215)
    const auto& m = main.moves[static_cast<std::size_t>(ply - 1)];
    return fmt::format("{}{}{}", before.fullMoveNumber(), m.mover == chess::Color::WHITE ? "." : "…", boardSan(m.san));
}

std::string App::boardSan(std::string san) const {
    if (!chessBoard()) return san;
    return sanIn(san, i18n::language());
}

void App::drawBoardReview() {
    auto& b          = board_;
    const auto& main = b.tree.main;
    // A tournament's game in the Chess space: the curve of its two engines first, from the game alone, without any
    // analysis; the review's over it once done (#87, mockup M12, board 8).
    const bool engines_curve = chessBoard() && hasPlayerEvaluations(main);
    if (engines_curve) {
        drawEnginesCurve();
        ImGui::Spacing();
    }
    if (b.reviews.empty() && engines_.empty()) {
        drawFirstEngineCard(TR("The game's review needs an engine: it analyses each position of the game."));
        return;
    }
    if (b.reviews.empty() || !b.reviews.front().complete(main.moves.size())) {
        ImGui::TextWrapped("%s", chessBoard() ? TR("Analyse the game (Alt+G) to review it: each side's accuracy, its "
                                                   "mistakes, the key moments, and who saw them coming.")
                                              : TR("Analyse the game (G) to review it: each side's accuracy, its "
                                                   "mistakes, the key moments, and who saw them coming."));
        if (!b.reviewing() && !main.moves.empty() && ImGui::Button(TR("Analyse the game"))) startGameReview();
        return;
    }
    if (chessBoard() && !engines_curve) {
        drawReviewCurve();
        ImGui::Spacing();
    }
    const auto& review = b.reviews.front();
    const auto phases  = gamePhases(main, b.chess960);
    const auto stats   = gameStats(main, b.chess960, review, b.judged, phases);
    const float gap    = px(10);
    const float half   = (ImGui::GetContentRegionAvail().x - gap) / 2;
    const ImU32 box = ui::currentTheme() == ui::Theme::Light ? IM_COL32(243, 245, 248, 255) : IM_COL32(32, 36, 43, 255);
    const auto name_of = [&](int side) {
        auto name = main.header(side == 0 ? "White" : "Black");
        return name.empty() || name == "?" ? std::string(side == 0 ? TR("White") : TR("Black")) : name;
    };
    const auto percent = [](const std::optional<double>& v, double scale = 1.0) {
        return v ? fmt::format("{:.0f} %", *v * scale) : std::string("–");
    };

    // Each side: its accuracy, then its figures.
    const float rows  = ImGui::GetTextLineHeightWithSpacing();
    const float box_h = ImGui::GetFontSize() * 2.4f + rows * 5.4f + px(16);
    const ImVec2 top  = ImGui::GetCursorScreenPos();
    auto* dl          = ImGui::GetWindowDrawList();
    for (int side = 0; side < 2; ++side) {
        const auto& st = stats[static_cast<std::size_t>(side)];
        const ImVec2 p0(top.x + static_cast<float>(side) * (half + gap), top.y);
        dl->AddRectFilled(p0, ImVec2(p0.x + half, p0.y + box_h), box, px(8));
        ImGui::SetCursorScreenPos(ImVec2(p0.x + px(12), p0.y + px(8)));
        ImGui::BeginGroup();
        const ImVec2 dot = ImGui::GetCursorScreenPos();
        const float r    = ImGui::GetFontSize() * 0.35f;
        const ImVec2 c(dot.x + r, dot.y + ImGui::GetTextLineHeight() / 2);
        playerDot(dl, c, r, side == 0 ? chess::Color::WHITE : chess::Color::BLACK);
        ImGui::Dummy(ImVec2(r * 2 + px(4), ImGui::GetTextLineHeight()));
        ImGui::SameLine();
        ImGui::TextUnformatted(name_of(side).c_str());
        ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.8f);
        ImGui::TextUnformatted(percent(st.accuracy).c_str());
        ImGui::PopFont();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("accuracy"));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("lichess's accuracy: each move's from the winning chances it lost, the moves "
                                       "of the game's sharp moments weighing more."));
        const float value_x = half - px(24);
        const auto kv       = [&](const char* label, const std::string& value) {
            ImGui::TextDisabled("%s", label);
            ImGui::SameLine(value_x - ImGui::CalcTextSize(value.c_str()).x);
            ImGui::TextUnformatted(value.c_str());
        };
        kv("?! · ? · ??", fmt::format("{} · {} · {}", st.judgements[0], st.judgements[1], st.judgements[2]));
        kv(TR("Average loss"), st.average_loss ? fmt::format("{:.0f} cp", *st.average_loss) : std::string("–"));
        kv(TR("Same move as the analysis"), percent(st.agreement, 100.0));
        kv(TR("Average depth"), st.depth ? fmt::format("{:.1f}", *st.depth) : std::string("–"));
        kv(TR("Time used"), st.time_ms > 0 ? ui::formatClock(st.time_ms) : std::string("–"));
        ImGui::EndGroup();
    }
    ImGui::SetCursorScreenPos(ImVec2(top.x, top.y + box_h + px(8)));

    // Two opinions on the same game (#49, mockup M8, board "Fairplay"): each analysis's accuracy, Lichess's too when
    // the game came with its evaluations.
    {
        std::vector<std::pair<std::string, std::array<SideStats, 2>>> opinions;
        for (std::size_t i = 1; i < b.reviews.size(); ++i)
            if (b.reviews[i].complete(main.moves.size()))
                opinions.emplace_back(
                    b.reviews[i].engine,
                    gameStats(main, b.chess960, b.reviews[i], reviewMoves(main, b.chess960, b.reviews[i]), phases));
        if (const auto own = commentsReview(main))
            opinions.emplace_back(lichessGame(main) ? TR("Lichess's analysis") : TR("The game's evaluations"),
                                  gameStats(main, b.chess960, *own, reviewMoves(main, b.chess960, *own), phases));
        if (!opinions.empty()) {
            opinions.insert(opinions.begin(), {review.engine, stats});
            for (const auto& [name, st] : opinions)
                ImGui::TextDisabled(
                    "%s", trf("{}: accuracy {} · {}", name, percent(st[0].accuracy), percent(st[1].accuracy)).c_str());
            ImGui::Spacing();
        }
    }

    // The accuracy in each phase.
    {
        const char* names[] = {TR("Opening"), TR("Middlegame"), TR("Endgame")};
        const float label_w = std::max({ImGui::CalcTextSize(names[0]).x, ImGui::CalcTextSize(names[1]).x,
                                        ImGui::CalcTextSize(names[2]).x}) +
                              px(12);
        const float bar_w   = (ImGui::GetContentRegionAvail().x - label_w - gap) / 2;
        for (std::size_t p = 0; p < 3; ++p) {
            if (!stats[0].phase_accuracy[p] && !stats[1].phase_accuracy[p]) continue;
            ImGui::TextDisabled("%s", names[p]);
            for (std::size_t side = 0; side < 2; ++side) {
                ImGui::SameLine(label_w + static_cast<float>(side) * (bar_w + gap));
                const ImVec2 q = ImGui::GetCursorScreenPos();
                const float h  = ImGui::GetTextLineHeight() * 0.45f;
                const float y  = q.y + (ImGui::GetTextLineHeight() - h) / 2;
                dl->AddRectFilled(ImVec2(q.x, y), ImVec2(q.x + bar_w - px(40), y + h), ui::SELECT, h / 2);
                if (const auto& a = stats[side].phase_accuracy[p]) {
                    dl->AddRectFilled(ImVec2(q.x, y),
                                      ImVec2(q.x + (bar_w - px(40)) * static_cast<float>(*a) / 100.0f, y + h),
                                      ui::ACCENT, h / 2);
                    dl->AddText(ImVec2(q.x + bar_w - px(34), q.y), ui::MUTED, fmt::format("{:.0f}", *a).c_str());
                }
                ImGui::Dummy(ImVec2(bar_w, ImGui::GetTextLineHeight()));
            }
        }
    }

    // How hard the game was to play for each side (#202).
    if (chessBoard()) drawGameDifficulty();

    // Several analyses: each one's accuracies.
    if (b.reviews.size() > 1) {
        std::string line;
        for (const auto& r : b.reviews) {
            if (!r.complete(main.moves.size())) continue;
            const auto judged = reviewMoves(main, b.chess960, r);
            const auto s      = gameStats(main, b.chess960, r, judged, phases);
            line += (line.empty() ? "" : " · ") +
                    fmt::format("{}: {} / {}", r.engine, percent(s[0].accuracy), percent(s[1].accuracy));
        }
        ImGui::TextDisabled("%s", trf("Accuracy by each analysis: {}", line).c_str());
    }

    // The key moments, each a click away.
    ImGui::Spacing();
    ImGui::TextDisabled("%s", TR("KEY MOMENTS"));
    // In the Chess space, the review's own: the dots of its curve, the verdicts of its symbols and words.
    const auto commentary = chessBoard() ? boardCommentaryReview() : nullptr;
    const auto moments    = commentary && commentary->report.complete
                                ? reviewKeyMoments(*commentary, main, review, b.judged, phases, boardTablebasePly())
                                : keyMoments(main, review, b.judged, phases, boardTablebasePly());
    if (moments.empty())
        ImGui::TextDisabled("%s", TR("No mistake: the game was lost little by little, or not at all."));
    const auto pawns = [](double v) {
        if (std::fabs(v) >= MATE_PAWNS * 0.99) return std::string(v > 0 ? "+M" : "-M");
        const double r = std::round(v * 100.0) / 100.0;
        return r == 0.0 ? std::string("0.00") : fmt::format("{:+.2f}", r);
    };
    const auto best_of = [&](int ply) -> std::string {
        if (ply <= 0 || static_cast<std::size_t>(ply - 1) >= review.positions.size()) return {};
        const auto& before = review.positions[static_cast<std::size_t>(ply - 1)];
        const auto board   = boardAt(main, b.chess960, ply - 1);
        const auto best    = legalPrefix(board, {before.best}, 1);
        return best.empty() ? std::string() : boardSan(chess::uci::moveToSan(board, best.front()));
    };
    const float move_w = px(96);
    for (std::size_t k = 0; k < moments.size(); ++k) {
        const auto& m = moments[k];
        std::string what;
        switch (m.kind) {
            case KeyMoment::Kind::TurningPoint:
                what = trf("Turning point: {} → {}.", pawns(m.before), pawns(m.after));
                if (const auto best = best_of(m.ply); !best.empty()) what += " " + trf("Best {}.", best);
                break;
            case KeyMoment::Kind::Judged:
                what = trf("{}: {:.0f} % of the winning chances lost.",
                           m.judgement == Judgement::Blunder   ? TR("Blunder")
                           : m.judgement == Judgement::Mistake ? TR("Mistake")
                                                               : TR("Inaccuracy"),
                           b.judged[static_cast<std::size_t>(m.ply - 1)].loss);
                if (const auto best = best_of(m.ply); !best.empty()) what += " " + trf("Best {}.", best);
                break;
            case KeyMoment::Kind::OnlyMove:
                // The engine's next best beside it (#63, mockup M5: "Gaia: +0.62, the next +0.31").
                what = m.exact ? std::string(TR("Only move, according to the tablebases."))
                       : std::isnan(m.after)
                           ? std::string(TR("Only move."))
                           : trf("Only move. {}: {}, the next {}.", review.engine, pawns(m.before), pawns(m.after));
                break;
            case KeyMoment::Kind::Disagreement:
                what = trf("The engines disagreed: {} against {}.", pawns(m.before), pawns(m.after));
                break;
            case KeyMoment::Kind::Endgame:
                what = TR("The endgame starts.");
                break;
            case KeyMoment::Kind::Tablebase:
                what = TR("The tablebases know the result from here.");
                break;
        }
        ImGui::PushID(static_cast<int>(k));
        const bool current = boardMainPly() == m.ply && b.line < 0;
        if (ImGui::Selectable("##moment", current, ImGuiSelectableFlags_None)) showBoardLine(-1, m.ply);
        ImGui::SameLine(px(4));
        auto label = boardMoveLabel(m.ply);
        if (m.judgement != Judgement::None) label += judgementMark(m.judgement);
        ImGui::TextUnformatted(label.c_str());
        // How hard the position was (#202): "very sharp: 1 move of 38 held, and it was played".
        if (chessBoard())
            if (const auto hard = momentDifficulty(m.ply); !hard.empty()) what += " " + hard + ".";
        ImGui::SameLine(move_w);
        ImGui::TextWrapped("%s", what.c_str());
        ImGui::PopID();
    }

    // Who saw the turning point coming first: the engines that played, the analyses.
    const auto turning = std::find_if(moments.begin(), moments.end(),
                                      [](const auto& m) { return m.kind == KeyMoment::Kind::TurningPoint; });
    if (turning != moments.end()) {
        const int sign = turning->after > turning->before ? 1 : -1;
        std::vector<GraphAnalysis> analyses;
        for (const auto& r : b.reviews) analyses.push_back({r.engine, "", 0, &r});
        const auto graph = buildGameGraph(main, b.chess960, GraphChart::Eval, analyses, b.judged);
        std::vector<std::pair<int, std::string>> seen;
        for (const auto& c : graph.players)
            if (!c.x.empty()) seen.emplace_back(sawItAt(c, turning->ply, sign), c.name);
        for (const auto& c : graph.analyses)
            seen.emplace_back(sawItAt(c, turning->ply, sign), trf("{} (analysis)", c.name));
        std::stable_sort(seen.begin(), seen.end(), [](const auto& x, const auto& y) {
            return (x.first < 0 ? 1 << 20 : x.first) < (y.first < 0 ? 1 << 20 : y.first);
        });
        std::string text;
        for (const auto& [ply, who] : seen) {
            // A sentence of its own each: "at at the start" and "at never" did not read.
            const auto said = ply < 0    ? trf("{}: never", who)
                              : ply == 0 ? trf("{} from the start", who)
                                         : trf("{} at {}", who, boardMoveLabel(ply));
            text += (text.empty() ? "" : " · ") + said;
        }
        ImGui::Spacing();
        ImGui::TextDisabled("%s", TR("WHO SAW IT FIRST"));
        ImGui::TextWrapped("%s", text.c_str());
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", TR("For each engine, the first position, from 12 plies before the turning point, "
                                       "where it gave the side that gains a pawn or more."));
        }
    }

    // The game with its analysis, to the clipboard; the review for a forum.
    ImGui::Spacing();
    if (ImGui::Button(TR("Copy PGN with the analysis")))
        ImGui::SetClipboardText(pgnWithAnalysis(b.tree, b.chess960, review, b.judged).c_str());
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", TR("The game as PGN with the analysis written in: each position's evaluation "
                                   "([%eval]), the judgements as NAGs, the line the analysis preferred after a marked "
                                   "move."));
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Copy as BBCode"))) {
        std::string out = fmt::format("[b]{} – {}[/b] {}\n", name_of(0), name_of(1), main.result);
        out += (review.nodes > 0
                    ? trf("Analysed by {}, {}.", review.engine, reviewNodesText(review.nodes))
                    : trf("Analysed by {}, {} per position.", review.engine, ui::formatClock(review.movetime_ms))) +
               "\n";
        for (int side = 0; side < 2; ++side) {
            const auto& st = stats[static_cast<std::size_t>(side)];
            out += fmt::format("[b]{}[/b]: {} {} · ?! {} · ? {} · ?? {} · {} {}\n", name_of(side), TR("accuracy"),
                               percent(st.accuracy), st.judgements[0], st.judgements[1], st.judgements[2],
                               TR("average loss"), st.average_loss ? fmt::format("{:.0f}", *st.average_loss) : "–");
        }
        for (const auto& m : moments) {
            if (m.kind != KeyMoment::Kind::TurningPoint && m.kind != KeyMoment::Kind::Judged) continue;
            out += fmt::format("{}{} ({} → {})\n", boardMoveLabel(m.ply), judgementMark(m.judgement), pawns(m.before),
                               pawns(m.after));
        }
        ImGui::SetClipboardText(out.c_str());
    }
    if (chessBoard()) drawReviewAssistant();  // the story, the key moments commented, the annotation (M5, board 4)
    ui::topic(guide::topics::GameAnalysis);
}

std::string App::judgementTip(int ply, const MoveReview& judged) const {
    const auto& b    = board_;
    const char* what = judged.judgement == Judgement::Blunder   ? TR("Blunder")
                       : judged.judgement == Judgement::Mistake ? TR("Mistake")
                                                                : TR("Inaccuracy");
    auto tip         = trf("{}: {:.0f} % of the winning chances lost.", what, judged.loss);
    // What the engine would have played.
    const auto* review = b.reviews.empty() ? nullptr : &b.reviews.front();
    if (review && static_cast<std::size_t>(ply) < review->positions.size()) {
        const auto& before = review->positions[static_cast<std::size_t>(ply)];
        const auto board   = boardAt(b.tree.main, b.chess960, ply);
        const auto best    = legalPrefix(board, {before.best}, 1);
        if (!best.empty() && before.score) {
            tip += "\n" + trf("Best: {} ({})", chess::uci::moveToSan(board, best.front()),
                              ui::formatScore(whiteScore(*before.score, board.sideToMove())));
        }
    }
    return tip;
}

std::vector<const GameReview*> App::shownReviews() const {
    const auto& b = board_;
    std::vector<const GameReview*> out;
    const bool running = b.reviewing() && b.review_game_key == b.review_key;
    const auto task    = [&](const std::string& engine) -> const GameReview* {
        if (!running) return nullptr;
        for (const auto& t : b.review_tasks)
            if (t.engine == engine) return &t.state.live;
        return nullptr;
    };
    for (const auto& r : b.reviews) {
        const auto* live = task(r.engine);
        out.push_back(live ? live : &r);
    }
    // Those started that have no pass done yet.
    if (running) {
        for (const auto& t : b.review_tasks) {
            if (std::none_of(b.reviews.begin(), b.reviews.end(), [&](const auto& r) { return r.engine == t.engine; }))
                out.push_back(&t.state.live);
        }
    }
    return out;
}

const GameReview* App::shownReview() const {
    const auto all = shownReviews();
    return all.empty() ? nullptr : all.front();
}

// ---------------------------------------------------------------------------
// Games played from the board's position

int App::engineThreads(const std::string& name) const {
    for (const auto& e : engines_) {
        if (e.name == name) return e.threads();
    }
    return 1;
}

void App::startBoardGames() {
    if (variantRefuses(VariantOff::Play)) return;               // chess's engines between them (#215)
    if (engine_game_ && engine_game_->over) closeEngineGame();  // a game against an engine ended: it gives way (#83)
    auto& b                  = board_;
    auto& s                  = b.settings;
    const EngineEntry *first = nullptr, *second = nullptr;
    for (const auto& e : engines_) {
        if (e.name == s.game_first) first = &e;
        if (e.name == s.game_second) second = &e;
    }
    // The user in place of an engine: only a name, the one their games give them.
    EngineEntry you;
    you.name = humanName();
    if (s.game_human == 0) first = &you;
    if (s.game_human == 1) second = &you;
    if (!first || !second) {
        b.message       = TR("Choose the two engines of the game.");
        b.message_error = true;
        return;
    }
    BoardMatchSetup setup;
    setup.first        = first->name;
    setup.second       = second->name;
    setup.first_clock  = s.first_clock;
    setup.second_clock = s.same_clock ? s.first_clock : s.second_clock;
    setup.pair         = s.game_pair;
    setup.fen          = boardFen();
    setup.chess960     = b.chess960;
    setup.human        = s.game_human;
    // The analysis would compete with the engines of the game.
    if (b.analysing) setBoardAnalysis(false);
    std::error_code ec;
    const auto dir = storage_.root() / "games";
    std::filesystem::create_directories(dir, ec);
    const auto pgn = dir / (makeRunDirName(first->name, second->name) + ".pgn");
    if (!b.match) b.match = std::make_unique<BoardMatch>();
    std::string error;
    if (!b.match->start(*first, *second, setup, pgn, error)) {
        b.message       = error;
        b.message_error = true;
        return;
    }
    takeBoardFor(setup);
}

void App::pollBoardGames() {
    auto& b = board_;
    if (!b.match) return;
    const bool changed = b.match->state(b.match_state, b.match_version);
    if (!b.match_state.running) b.match->reap();
    if (!changed || !b.watching) return;
    // The board follows the game being played, unless the user went back in it.
    const auto& st  = b.match_state;
    const bool last = b.line >= 0 || b.ply >= static_cast<int>(b.game.moves.size());
    b.game          = st.current;
    b.tree          = GameTree{b.game, {}};
    b.line          = -1;
    if (last) b.ply = static_cast<int>(b.game.moves.size());
    b.ply = std::min(b.ply, static_cast<int>(b.game.moves.size()));
    b.selected.reset();
    // A game the user plays: their side at the bottom, once a game, so that they can still turn the board.
    if (st.you && b.flipped_game != st.game) {
        b.flip         = *st.you == chess::Color::BLACK;
        b.flipped_game = st.game;
    }
    if (st.games > 1) {
        b.title = trf("{} – {} · game {} of {}", st.current.header("White"), st.current.header("Black"), st.game + 1,
                      st.games);
    }
}

void App::tournamentFromBoard(bool candidates) {
    auto& b             = board_;
    const auto& s       = b.settings;
    const auto openings = boardOpenings(b.game, b.tree, b.line, b.ply, candidates);
    // The engines of Play a game, unless one of them is the user.
    const auto white = s.game_human == 0 ? std::string() : s.game_first;
    const auto black = s.game_human == 1 ? std::string() : s.game_second;
    try {
        const auto book = setBoardBook(setup_, openings, storage_.root() / "books", b.chess960, white, black);
        saveSetupSoon();
        page_ = Page::NewMatch;
        Console::instance().add(trn("{} opening from the Board's position, in {}: the book of the next tournament.",
                                    "{} openings from the Board's position, in {}: the book of the next tournament.",
                                    openings.size(), openings.size(), book.string()));
    } catch (const std::exception& e) {
        b.message       = e.what();
        b.message_error = true;
    }
}

void App::drawBoardPlay() {
    auto& b             = board_;
    auto& s             = b.settings;
    const bool running  = b.match && b.match_state.running;
    const bool finished = b.match && !running && !b.match_state.finished.empty();
    bool changed        = false;

    ui::beginCard("board_play");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Play a game"));
    if (!running) {
        const char* close = TR("Close");
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(8),
                                 ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(close).x - px(12)));
        if (ImGui::SmallButton(close)) {
            b.play_open = false;
            if (finished) b.match.reset();
        }
    }

    if (running || finished) {
        const auto& st = b.match_state;
        if (running) {
            const auto& g = st.current;
            ImGui::TextUnformatted(
                trf("Game {} of {}: {} – {}", st.game + 1, st.games, g.header("White"), g.header("Black")).c_str());
            if (st.you) {
                ImGui::SameLine();
                if (ImGui::SmallButton(TR("Resign the game"))) b.match->resign();
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", TR("The game ends, won by the engine; the second game of a pair "
                                               "follows."));
                }
            }
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Stop##games"))) b.match->stop();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("The game being played ends without a result."));
            // The clocks, the one running counting down.
            const auto now = std::chrono::steady_clock::now();
            for (int side = 0; side < 2; ++side) {
                const auto colour = side == 0 ? chess::Color::WHITE : chess::Color::BLACK;
                const auto ms     = st.clockNow(side, now);
                const bool thinks = st.thinking == colour && !st.held;
                if (side == 1) ImGui::SameLine(0, px(24));
                const auto text = fmt::format("{} {}", g.header(side == 0 ? "White" : "Black"),
                                              ui::formatClock(std::max<int64_t>(0, ms)));
                if (thinks)
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", text.c_str());
                else
                    ImGui::TextDisabled("%s", text.c_str());
            }
            // What the side to move searches; in a game the user plays, whose turn it is (the engine's search
            // would tell its plan).
            if (b.humanTurn()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", TR("Your move"));
            if (st.thinking && !st.info.empty()) {
                const auto info  = fastchess::engine::UciEngine::parseInfo(st.info);
                const auto board = boardAt(st.current, b.chess960, static_cast<int>(st.current.moves.size()));
                std::string score;
                if (info.score) score = ui::formatScore(whiteScore(*info.score, board.sideToMove()));
                ImGui::TextDisabled("%s  d%lld  %s", score.c_str(), static_cast<long long>(info.depth.value_or(0)),
                                    pvToSan(board, info.pv, 8).c_str());
            }
        }
        for (std::size_t i = 0; i < st.finished.size(); ++i) {
            const auto& g = st.finished[i];
            ImGui::TextUnformatted(
                trf("Game {}: {} – {}  {}", i + 1, g.header("White"), g.header("Black"), g.result).c_str());
            if (!g.final_comment.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("(%s)", g.final_comment.c_str());
            }
        }
        if (!st.error.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
            ImGui::TextWrapped("%s", st.error.c_str());
            ImGui::PopStyleColor();
        }
        if (!st.finished.empty() || finished) {
            ImGui::TextDisabled("%s", trf("Saved in {}", st.pgn.filename().string()).c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", st.pgn.string().c_str());
        }
        if (finished) {
            if (ImGui::Button(TR("Open the games"))) {
                const auto file = st.pgn;
                b.match.reset();
                b.play_open = false;
                openBoardPgn(file);
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("Their PGN file, its games listed beside the moves."));
            ImGui::SameLine();
            if (ImGui::Button(TR("Folder##games"))) ui::openPath(st.pgn.parent_path());
            ImGui::SameLine();
            if (ImGui::Button(TR("New game"))) b.match.reset();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("Back to the choice of the engines and the clocks, for another game."));
        }
        ui::endCard();
        return;
    }

    // In the study Board, a game of the user's against an engine is the Play page's (#83, mockup M12, board 4).
    if (chessBoard()) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("Against an engine, at a strength, with its openings and a handicap:"));
        ImGui::PopTextWrapPos();
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("The Play page"))) {
            page_                     = Page::Play;
            playSettings().from_board = true;
            savePlaySettings();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The game from this position, chosen there; its aids hidden until the end."));
    }
    // The engines: the first has White in the first game. Human, first in each list, is the user, in place of its
    // engine, its moves made on the board.
    const auto engineCombo = [&](const char* id, std::string& name, int side) {
        const bool you = s.game_human == side;
        ImGui::SetNextItemWidth(px(150));
        if (ImGui::BeginCombo(id,
                              you            ? TR("Human")
                              : name.empty() ? TR("Choose an engine")
                                             : name.c_str(),
                              ImGuiComboFlags_HeightLargest)) {
            std::vector<std::string> names{TR("Human")}, more{std::string()};
            for (const auto& e : engines_) {
                if (e.inactive && e.name != name) continue;
                names.push_back(e.name);
                more.push_back(engineSearchText(e));
            }
            if (const int i = ui::searchComboItems(names, you ? names.front() : name, &more); i == 0) {
                s.game_human = side;
                changed      = true;
            } else if (i > 0) {
                name = names[static_cast<std::size_t>(i)];
                if (you) s.game_human = -1;
                changed = true;
            }
            ImGui::EndCombo();
        }
    };
    if (s.game_first.empty() && !engines_.empty()) s.game_first = engines_.front().name;
    if (s.game_second.empty() && engines_.size() > 1) s.game_second = engines_[1].name;
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("White"));
    ImGui::SameLine();
    engineCombo("##game_first", s.game_first, 0);
    ImGui::SameLine();
    if (ImGui::SmallButton("<->")) {
        std::swap(s.game_first, s.game_second);
        std::swap(s.first_clock, s.second_clock);
        if (s.game_human >= 0) s.game_human = 1 - s.game_human;
        changed = true;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Swap the engines and their clocks."));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Black"));
    ImGui::SameLine();
    engineCombo("##game_second", s.game_second, 1);

    // The clocks: minutes and an increment in seconds.
    const auto clockFields = [&](const char* id, const char* label, GameClock& clock) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", label);
        ImGui::SameLine();
        double minutes = clock.base_s / 60.0;
        ImGui::SetNextItemWidth(px(60));
        if (ui::inputDouble(fmt::format("##{}_base", id).c_str(), &minutes, "%g")) {
            clock.base_s = std::clamp(minutes, 0.01, 600.0) * 60.0;
            changed      = true;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Minutes for the game."));
        ImGui::SameLine(0, px(4));
        ImGui::TextUnformatted("+");
        ImGui::SameLine(0, px(4));
        ImGui::SetNextItemWidth(px(52));
        if (ui::inputDouble(fmt::format("##{}_inc", id).c_str(), &clock.inc_s, "%g")) {
            clock.inc_s = std::clamp(clock.inc_s, 0.0, 600.0);
            changed     = true;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Seconds added after each move."));
    };
    clockFields("game_first", s.same_clock ? TR("Clock") : TR("White's clock"), s.first_clock);
    ImGui::SameLine(0, px(16));
    if (ImGui::Checkbox(TR("The same for both"), &s.same_clock)) changed = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("One clock for both engines. Untick it to give each its own, for time odds."));
    ui::topic(guide::topics::BoardPlay);
    if (!s.same_clock) clockFields("game_second", TR("Black's clock"), s.second_clock);
    if (ImGui::Checkbox(TR("A second game, the colours reversed"), &s.game_pair)) changed = true;
    if (changed) saveBoardSettings();

    // From the position on the board.
    const auto fen = boardFen();
    ImGui::TextDisabled("%s", TR("From the position on the board"));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", fen.c_str());
    // More games than two, from the position or from each of its candidate moves: a tournament (#153).
    {
        const int moves = boardCandidates(b.game, b.tree, b.line, b.ply);
        ImGui::BeginDisabled(!positionProblem(fen, b.chess960).empty());
        if (ImGui::SmallButton(TR("A tournament from this position…"))) tournamentFromBoard(false);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", TR("The New tournament page, this position as its opening: as many games as you "
                                       "like, each pair with the colours reversed, between these two engines."));
        }
        if (moves > 1) {
            ImGui::SameLine();
            const auto label = trn("A tournament of its {} move…", "A tournament of its {} moves…",
                                   static_cast<uint64_t>(moves), moves);
            if (ImGui::SmallButton((label + "##board_candidates").c_str())) tournamentFromBoard(true);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                ImGui::SetTooltip("%s", TR("One opening for each move played from this position in the game and its "
                                           "variations, each played as often as the others: the Openings tab of "
                                           "the tournament gives the results of each."));
            }
        }
        ImGui::EndDisabled();
    }

    // Its place among the cores: refused, or played anyway, when the machine is full.
    const int need  = std::max(s.game_human == 0 ? 0 : engineThreads(s.game_first),
                               s.game_human == 1 ? 0 : engineThreads(s.game_second));
    const int busy  = tournamentThreads() + boardThreads() + botThreads();  // the Lichess bot's game too (#85)
    const bool full = busy + need > topology_.logical;
    ImGui::TextDisabled("%s", trf("Counts in the core budget · {} of {} threads", need, topology_.logical).c_str());
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", TR("The larger thread count of the two engines: they take turns. Their games are "
                                   "played apart from any tournament."));
    }
    if (full) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", trf("The machine is full: the tournament's games and the analysis use {} of its {} "
                                     "threads, and this game needs {}. It would slow them down, and its own engines.",
                                     busy, topology_.logical, need)
                                     .c_str());
        ImGui::PopStyleColor();
    }
    const bool ready = (s.game_human == 0 || !s.game_first.empty()) && (s.game_human == 1 || !s.game_second.empty()) &&
                       positionProblem(fen, b.chess960).empty();
    ImGui::BeginDisabled(!ready);
    if (!full || b.play_anyway) {
        if (ui::iconButton("board_play_start", ui::Icon::Play, s.game_pair ? TR("Play the two games") : TR("Play")))
            startBoardGames();
    } else if (ImGui::Button(TR("Play anyway"))) {
        b.play_anyway = true;
        startBoardGames();
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", TR("Shown here as they are played, and saved as PGN in games/ in the profile."));
    }
    ui::endCard();
}

}  // namespace fcg
