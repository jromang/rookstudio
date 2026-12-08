// A game typed from a score sheet (#166, mockup M24, board 1). A move that cannot be played where it was typed waits as
// written (Tab), with the moves typed after it, in orange after the line's last move; the repair panel under the move
// field offers the moves most likely meant for the first of them (study/score_sheet), ranked by how far the sheet then
// plays, a pair forgotten with the other side's move found when it alone fits and the missing move in the analysis
// engine's order. Times typed after a move ("Bd3 1:12" the time left, "+3:40" the time spent), a result typed ("1-0"),
// a move retyped in the middle of the game, and a pair inserted before a move or taken out with its reply from the
// notation's menu, the rest replayed. Every change is undone by Ctrl+Z.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/game_tree.hpp>
#include <study/scan_board.hpp>
#include <study/score_sheet.hpp>

#include "analysis_workers.hpp"
#include "app.hpp"
#include "appearance.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "piece_letters.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The orange of what waits (mockup M24): the text, and the frame of the first move waiting.
ImU32 waitingColour() { return ui::WARN; }

std::vector<PendingMove>& pendingOf(GameTree& tree, int line) {
    return line < 0 || line >= static_cast<int>(tree.variations.size())
               ? tree.main.pending
               : tree.variations[static_cast<std::size_t>(line)].pending;
}

int lineLength(const GameTree& tree, int line) { return static_cast<int>(lineOf(tree, line).moves.size()); }

// The move that leads to position `ply` of `line`, in the line that holds it.
ReplayMove* moveAt(GameTree& tree, int line, int ply) {
    if (ply <= 0) return nullptr;
    const int owner = ownerOf(tree, line, ply - 1);
    auto& moves     = owner < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(owner)].moves;
    const int i     = ply - 1 - (owner < 0 ? 0 : tree.variations[static_cast<std::size_t>(owner)].from);
    if (i < 0 || i >= static_cast<int>(moves.size())) return nullptr;
    return &moves[static_cast<std::size_t>(i)];
}

const char* pieceName(chess::PieceType t) {
    switch (static_cast<int>(t)) {
        case static_cast<int>(chess::PieceType::KING):
            return TR("king");
        case static_cast<int>(chess::PieceType::QUEEN):
            return TR("queen");
        case static_cast<int>(chess::PieceType::ROOK):
            return TR("rook");
        case static_cast<int>(chess::PieceType::BISHOP):
            return TR("bishop");
        case static_cast<int>(chess::PieceType::KNIGHT):
            return TR("knight");
        default:
            return TR("pawn");
    }
}

std::string squareName(int sq) {
    if (sq < 0 || sq > 63) return "?";
    return std::string{static_cast<char>('a' + sq % 8), static_cast<char>('1' + sq / 8)};
}

// A piece's letter as the notation writes it in the interface's language; none for a pawn.
std::string letterOf(chess::PieceType t) {
    const auto& letters = pieceLetters(i18n::language());
    switch (static_cast<int>(t)) {
        case static_cast<int>(chess::PieceType::KING):
            return std::string(letters[0]);
        case static_cast<int>(chess::PieceType::QUEEN):
            return std::string(letters[1]);
        case static_cast<int>(chess::PieceType::ROOK):
            return std::string(letters[2]);
        case static_cast<int>(chess::PieceType::BISHOP):
            return std::string(letters[3]);
        case static_cast<int>(chess::PieceType::KNIGHT):
            return std::string(letters[4]);
        default:
            return {};
    }
}

// The move waiting as the notation names it: its number from the position it follows, its letters the language's.
std::string waitingLabel(const chess::Board& at, const std::string& san) {
    return fmt::format("{}{}{}", at.fullMoveNumber(), at.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(san));
}

// "1:12" (h:mm) or "4:35" (m:ss), as the game's clock reads; seconds shown when they are not round.
std::string clockText(int64_t ms, study::ClockReading reading) {
    const int64_t s = (ms + 500) / 1000;
    if (reading == study::ClockReading::HoursMinutes || s >= 3600) {
        if (s % 60 == 0) return fmt::format("{}:{:02}", s / 3600, (s / 60) % 60);
        return fmt::format("{}:{:02}:{:02}", s / 3600, (s / 60) % 60, s % 60);
    }
    return fmt::format("{}:{:02}", s / 60, s % 60);
}

// The English SAN of what was typed in the interface's letters, its symbols kept off.
std::string englishMove(const std::string& typed) {
    auto san = englishTyped(typed, i18n::language());
    if (!study::sanParts(san).ok) san = englishTyped(typed, i18n::Language::English);
    std::erase_if(san, [](char c) { return c == '!' || c == '?'; });
    return san;
}

}  // namespace

bool App::sheetBoard() const {
    const auto& b = board_;
    return chessBoard() && page_ == Page::Board && !visit_ && !onlineShown() && !botShown() && !b.humanGame() &&
           !engine_game_ && !boardSession() && !b.editor && !b.free_board;
}

std::vector<PendingMove>* App::boardPending() {
    auto& p = pendingOf(board_.tree, board_.line);
    return p.empty() ? nullptr : &p;
}

bool App::repairShown() const {
    if (!sheetBoard()) return false;
    const auto& b = board_;
    const auto& p = b.line < 0 || b.line >= static_cast<int>(b.tree.variations.size())
                        ? b.tree.main.pending
                        : b.tree.variations[static_cast<std::size_t>(b.line)].pending;
    return !p.empty();
}

bool App::repairTakesKeys() const {
    const auto& b = board_;
    return repairShown() && !b.repair_hidden && !b.move_typed && !b.comment_edit && !b.clean_open && !b.earlier_open &&
           !b.merge_open && !b.compare_open && !headers_open_ && !ImGui::GetIO().WantTextInput &&
           !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
}

std::string App::typedMoveText() const {
    const auto& b = board_;
    if (!b.move_typed) return {};
    const std::string typed = b.move_typed->data();
    if (!sheetBoard()) return typed;
    return study::readTypedEntry(typed, study::clockReading(b.tree.main.header("TimeControl"))).move;
}

void App::openMoveFieldFor(BoardPage::MoveFor what, int line, int ply, const std::string& text) {
    auto& b = board_;
    b.move_typed.emplace();
    std::snprintf(b.move_typed->data(), b.move_typed->size(), "%s", text.c_str());
    b.move_for      = what;
    b.move_for_line = line;
    b.move_for_ply  = ply;
    b.move_focus    = true;
    b.move_error.clear();
}

bool App::sheetFieldEnter(const std::string& typed, bool keep, std::optional<chess::Move>& play) {
    auto& b            = board_;
    const auto reading = study::clockReading(b.tree.main.header("TimeControl"));
    const auto entry   = study::readTypedEntry(typed, reading);
    const auto close   = [&] {
        b.move_typed.reset();
        b.move_for = BoardPage::MoveFor::Play;
        b.move_error.clear();
    };
    const auto fail = [&](std::string why) {
        b.move_error = std::move(why);
        b.move_focus = true;
        return true;
    };
    // Two moves inserted are two words: no time there.
    if (!entry.bad_time.empty() && b.move_for != BoardPage::MoveFor::Insert)
        return fail(trf("“{}” is not a time: 1:12, 1:12:30, or +3:40 for the time spent", entry.bad_time));
    const auto english = englishMove(entry.move);
    switch (b.move_for) {
        case BoardPage::MoveFor::Insert: {
            // Two moves before the move: the first from the position before it, the second after the first.
            const auto words = study::readSheetMoves(typed, reading);
            if (words.size() != 2) return fail(TR("Two moves, one of each side: Rf1 Qh4"));
            const int line = b.move_for_line, ply = b.move_for_ply;
            auto board    = boardAt(lineOf(b.tree, line), b.chess960, ply);
            const auto m1 = study::sheetMove(board, englishMove(words[0].san));
            if (!m1) return fail(trf("{} cannot be played there", waitingLabel(board, words[0].san)));
            board.makeMove<true>(*m1);
            const auto m2 = study::sheetMove(board, englishMove(words[1].san));
            if (!m2) return fail(trf("{} cannot be played after it", waitingLabel(board, words[1].san)));
            auto before               = boardSnapshot();
            const auto [now, waiting] = study::rewriteLine(b.tree, line, b.chess960, ply, 0, {*m1, *m2});
            if (auto* first = moveAt(b.tree, now, ply + 1)) {
                first->clock_ms     = words[0].clock_ms;
                first->notes.emt_ms = words[0].emt_ms;
            }
            if (auto* second = moveAt(b.tree, now, ply + 2)) {
                second->clock_ms     = words[1].clock_ms;
                second->notes.emt_ms = words[1].emt_ms;
            }
            boardChanged(std::move(before));
            b.game = lineOf(b.tree, now);
            showBoardLine(now, ply + 2);
            b.repair_hidden = false;
            close();
            boardToast(waiting > 0 ? trn("Two moves inserted · the rest replayed: {} move waits · Ctrl+Z undoes it",
                                         "Two moves inserted · the rest replayed: {} moves wait · Ctrl+Z undoes it",
                                         waiting, waiting)
                                   : std::string(TR("Two moves inserted · the rest replayed · Ctrl+Z undoes it")));
            return true;
        }
        case BoardPage::MoveFor::Retype: {
            // The move shown: its times, or another move in its place, the rest replayed.
            const int line = b.move_for_line, ply = b.move_for_ply;
            auto* m = moveAt(b.tree, line, ply + 1);
            if (!m) {
                close();
                return true;
            }
            const auto board = boardAt(lineOf(b.tree, line), b.chess960, ply);
            if (entry.move.empty()) return fail(TR("The move, then its time: Bd3 1:12"));
            const auto now_move = study::sheetMove(board, english);
            if (!now_move) return fail(TR("Not a legal move here"));
            auto before = boardSnapshot();
            int at      = line;
            int waiting = 0;
            if (*now_move != m->move) {
                std::tie(at, waiting) = study::rewriteLine(b.tree, line, b.chess960, ply, 1, {*now_move});
            }
            if (auto* changed = moveAt(b.tree, at, ply + 1)) {
                if (entry.clock_ms) changed->clock_ms = entry.clock_ms;
                if (entry.emt_ms) changed->notes.emt_ms = entry.emt_ms;
            }
            boardChanged(std::move(before));
            b.game = lineOf(b.tree, at);
            showBoardLine(at, ply + 1);
            close();
            boardToast(waiting > 0 ? trn("Move replaced · the rest replayed: {} move waits · Ctrl+Z undoes it",
                                         "Move replaced · the rest replayed: {} moves wait · Ctrl+Z undoes it", waiting,
                                         waiting)
                                   : std::string(TR("Changed · Ctrl+Z undoes it")));
            return true;
        }
        case BoardPage::MoveFor::Correct: {
            auto* pending = boardPending();
            if (!pending) {
                close();
                return true;
            }
            if (english.empty()) return fail(TR("The move as it should read"));
            const auto end   = study::lineEnd(b.tree, b.line, b.chess960);
            const auto legal = study::sheetMove(end, english);
            if (!legal && !keep) return fail(TR("Not a legal move here · Tab keeps it as written"));
            if (!legal && !study::sanParts(english).ok) return fail(trf("“{}” is no move as written", entry.move));
            auto before          = boardSnapshot();
            pending->front().san = english;
            if (entry.clock_ms) pending->front().clock_ms = entry.clock_ms;
            if (entry.emt_ms) pending->front().emt_ms = entry.emt_ms;
            const int played = study::replayPending(b.tree, b.line, b.chess960);
            boardChanged(std::move(before));
            b.game = lineOf(b.tree, b.line);
            b.ply  = static_cast<int>(b.game.moves.size());
            close();
            const auto left = boardPending() ? boardPending()->size() : 0;
            boardToast(left > 0 ? trf("{} · {}", trn("{} move played", "{} moves played", played, played),
                                      trn("{} waits", "{} wait", left, left))
                                : trn("{} move played · nothing waits now", "{} moves played · nothing waits now",
                                      played, played));
            return true;
        }
        case BoardPage::MoveFor::PairFirst: {
            const auto& found = sheet_repair_.found;
            const auto end    = study::lineEnd(b.tree, b.line, b.chess960);
            const auto x      = study::sheetMove(end, english);
            if (!x) return fail(TR("Not a legal move here"));
            const auto choice = static_cast<std::size_t>(std::max(0, b.repair_choice));
            if (!found || choice >= found->candidates.size() ||
                found->candidates[choice].kind != study::RepairKind::Pair) {
                close();
                return true;
            }
            const auto undos = b.undo.size();
            takeRepair(choice, *x);
            if (b.undo.size() == undos)
                return fail(TR("After it, the pair's other move or the move waiting no longer plays"));
            close();
            return true;
        }
        case BoardPage::MoveFor::Play:
            break;
    }
    // A result, as the sheet ends.
    if (const auto result = study::typedResult(typed)) {
        setGameHeader("Result", *result);
        close();
        boardToast(trf("Result: {} · Ctrl+Z undoes it", *result));
        return true;
    }
    const int end_ply = lineLength(b.tree, b.line);
    auto* pending     = boardPending();
    if (entry.move.empty()) {
        // A time alone: on the move shown.
        if (entry.clock_ms || entry.emt_ms) {
            auto* m = moveAt(b.tree, b.line, b.ply);
            if (!m) return fail(TR("No move shown to put the time on"));
            auto before = boardSnapshot();
            if (entry.clock_ms) m->clock_ms = entry.clock_ms;
            if (entry.emt_ms) m->notes.emt_ms = entry.emt_ms;
            boardChanged(std::move(before));
            b.game = lineOf(b.tree, b.line);
            close();
            boardToast(TR("Time put on the move shown · Ctrl+Z undoes it"));
            return true;
        }
        // Nothing typed: the repair chosen, when moves wait.
        if (pending && !keep) {
            close();
            takeRepair(static_cast<std::size_t>(std::max(0, b.repair_choice)));
            return true;
        }
        close();
        return true;
    }
    // Moves wait after the line's end: this one waits after them, as typed, until they are repaired.
    if (pending && b.ply == end_ply) {
        if (!study::sanParts(english).ok) return fail(trf("“{}” is no move as written", entry.move));
        auto before = boardSnapshot();
        pending->push_back({english, entry.clock_ms, entry.emt_ms});
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, b.line);
        close();
        return true;
    }
    if (!keep) return false;  // a move to play: the field's own Enter
    // Tab: kept as written when it cannot be played.
    if (b.ply != end_ply) return fail(TR("A move is kept as written only at the end of a line"));
    const auto end = study::lineEnd(b.tree, b.line, b.chess960);
    if (const auto legal = study::sheetMove(end, english)) {
        play = legal;
        return false;
    }
    if (!study::sanParts(english).ok) return fail(trf("“{}” is no move as written", entry.move));
    auto before = boardSnapshot();
    (void)study::appendToLine(b.tree, b.line, b.chess960, {{english, entry.clock_ms, entry.emt_ms}});
    boardChanged(std::move(before));
    b.game          = lineOf(b.tree, b.line);
    b.repair_hidden = false;
    b.repair_choice = 0;
    close();
    return true;
}

void App::sheetMovePlayed(BoardPage::Snapshot before, std::size_t undos, std::optional<int64_t> clock,
                          std::optional<int64_t> emt) {
    auto& b = board_;
    if (!clock && !emt) return;
    auto* m = moveAt(b.tree, b.line, b.ply);
    if (!m) return;
    if (clock) m->clock_ms = clock;
    if (emt) m->notes.emt_ms = emt;
    // The move was the line's already: the times are the change.
    if (b.undo.size() == undos) boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
}

bool App::drawSheetFieldHint(const std::string& typed) {
    auto& b            = board_;
    const auto reading = study::clockReading(b.tree.main.header("TimeControl"));
    const auto entry   = study::readTypedEntry(typed, reading);
    std::string hint;
    const auto shown_move = [&](int line, int ply) {
        const auto game = lineOf(b.tree, line);
        if (ply < 1 || ply > static_cast<int>(game.moves.size())) return std::string();
        return waitingLabel(boardAt(game, b.chess960, ply - 1), game.moves[static_cast<std::size_t>(ply - 1)].san);
    };
    switch (b.move_for) {
        case BoardPage::MoveFor::Insert:
            hint = trf("Two moves inserted before {}: one of each side (Rf1 Qh4), Enter · Esc",
                       shown_move(b.move_for_line, b.move_for_ply + 1));
            break;
        case BoardPage::MoveFor::Retype:
            hint =
                trf("{}: its time after it (1:12, or +3:40 the time spent), or another move in its place, the rest "
                    "replayed · Enter · Esc",
                    shown_move(b.move_for_line, b.move_for_ply + 1));
            break;
        case BoardPage::MoveFor::Correct:
            hint =
                TR("The first move waiting, as it should read · Enter plays it and replays the rest · Tab keeps it "
                   "as typed · Esc");
            break;
        case BoardPage::MoveFor::PairFirst:
            hint = TR("The move forgotten before the other side's: Enter inserts the pair · Esc");
            break;
        case BoardPage::MoveFor::Play:
            if (study::typedResult(typed)) {
                hint = trf("Enter: the result, {}", *study::typedResult(typed));
            } else if (entry.move.empty() && (entry.clock_ms || entry.emt_ms)) {
                hint = entry.clock_ms ? trf("Enter: the time left on {}, {}", shown_move(b.line, b.ply),
                                            study::sheetTime(*entry.clock_ms))
                                      : trf("Enter: the time spent on {}, {}", shown_move(b.line, b.ply),
                                            study::sheetTime(*entry.emt_ms));
            } else if (boardPending() && b.ply == lineLength(b.tree, b.line)) {
                hint = TR("Waits after the moves waiting, as typed · Enter");
            }
            break;
    }
    const bool bad_time = !entry.bad_time.empty() && b.move_for != BoardPage::MoveFor::Insert;
    if (bad_time) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s",
                           trf("“{}” is not a time", entry.bad_time).c_str());
        if (!hint.empty()) ImGui::SameLine();
    }
    if (!hint.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", hint.c_str());
        ImGui::PopTextWrapPos();
    }
    return !hint.empty() || bad_time;
}

void App::pollSheetRepair() {
    auto& r = sheet_repair_;
    auto& b = board_;
    if (!repairShown()) {
        if (r.cancel) r.cancel->store(true);
        r.workers.reset();
        r.key.clear();
        r.found.reset();
        return;
    }
    // The first move waiting plays now (the moves forgotten were played before it, on the board or typed): they are
    // replayed, a part of that change.
    if (const auto end = study::lineEnd(b.tree, b.line, b.chess960);
        study::sheetMove(end, boardPending()->front().san)) {
        const bool at_end = b.ply == static_cast<int>(b.game.moves.size());
        const int played  = study::replayPending(b.tree, b.line, b.chess960);
        b.game            = lineOf(b.tree, b.line);
        if (at_end) b.ply = static_cast<int>(b.game.moves.size());
        boardToast(trn("The move waiting plays now: {} move played", "The moves waiting play now: {} moves played",
                       played, played));
        if (!repairShown()) return pollSheetRepair();
    }
    const auto* pending = boardPending();
    const auto end      = study::lineEnd(b.tree, b.line, b.chess960);
    std::string key     = end.getFen();
    for (const auto& p : *pending) key += " " + p.san;
    if (key != r.key) {
        if (r.cancel) r.cancel->store(true);
        r.workers.reset();
        r.key     = key;
        r.board   = end;
        r.pending = *pending;
        r.found.reset();
        r.order   = SheetRepair::Order::San;
        r.cancel  = std::make_shared<std::atomic<bool>>(false);
        r.started = std::chrono::steady_clock::now();
        // In the background: a sheet's pairs replay its rest for each pair that lets its first move play.
        r.job = std::async(std::launch::async, [board = end, moves = *pending, cancel = r.cancel] {
            return study::findRepairs(board, moves, cancel.get());
        });
        if (b.repair_choice < 0) b.repair_choice = 0;
    }
    if (r.job.valid() && r.job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        r.found = r.job.get();
        r.ms    = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - r.started).count();
        if (b.repair_choice >= static_cast<int>(r.found->candidates.size())) b.repair_choice = 0;
        // A pair's moves of the side to move: by the games of the databases' trees at the position, the most played
        // first.
        bool pair = false;
        for (const auto& c : r.found->candidates) pair = pair || c.kind == study::RepairKind::Pair;
        if (pair) {
            auto& sh = shelf();
            std::vector<DatabaseShelf::TreeSource> trees;
            for (std::size_t i = 0; i < sh.entries().size(); ++i)
                if (!sh.entries()[i].source)
                    if (auto source = sh.treeSource(i); source && source->tree) trees.push_back(std::move(*source));
            study::ScanBoard scan;
            std::vector<chess::Move> order;
            if (!trees.empty() && scan.set(r.board)) {
                const auto read = treesAt(trees, scan.key());
                if (read.answer) {
                    chess::Movelist legal;
                    chess::movegen::legalmoves(legal, r.board);
                    for (const auto& t : read.answer->moves) {
                        if (t.code == study::TreeMove::END) continue;
                        const auto coded = scan.decode(t.code);
                        for (const auto& m : legal)
                            if (m.from().index() == coded.from &&
                                (m.to().index() == coded.to || shownTarget(m).index() == coded.to))
                                order.push_back(m);
                    }
                }
            }
            if (!order.empty()) {
                for (auto& c : r.found->candidates)
                    if (c.kind == study::RepairKind::Pair) study::orderPairFirsts(c, order);
                r.order = SheetRepair::Order::Trees;
            }
            // Then by the analysis engine, a short MultiPV search of the moves that fit, in the background; never
            // during one of the user's games played online, nor on a correspondence game's position (R17).
            const EngineEntry* engine                = liveGameOn() || aidsLocked() ? nullptr : analysisEngine();
            const study::RepairCandidate* first_pair = nullptr;
            for (const auto& c : r.found->candidates)
                if (c.kind == study::RepairKind::Pair && !first_pair) first_pair = &c;
            if (engine && first_pair && first_pair->firsts.size() > 1) {
                ProjectEngineSpec spec;
                spec.entry   = *engine;
                spec.threads = 1;
                spec.hash    = 64;
                r.workers    = std::make_shared<EngineWorkers>(std::vector<ProjectEngineSpec>{std::move(spec)});
                r.workers->setAllowance(1);
                EngineTask t;
                t.id       = ++r.task;
                t.fen      = r.board.getFen();
                t.chess960 = b.chess960;
                for (const auto& m : first_pair->firsts) t.searchmoves.push_back(chess::uci::moveToUci(m, b.chess960));
                t.multipv     = std::min(static_cast<int>(first_pair->firsts.size()), 40);
                t.seconds     = 2;
                t.max_seconds = 4;
                t.next_depth  = false;
                r.workers->submit(std::move(t));
                r.engine = engine->name;
                r.order  = SheetRepair::Order::Searching;
            }
        }
    }
    if (r.workers) {
        for (const auto& a : r.workers->take()) {
            if (a.task != r.task) continue;
            if (a.ok && r.found) {
                std::vector<chess::Move> order;
                const auto& lines = a.lines.empty() ? std::vector<AnalysisLine>{a.line} : a.lines;
                for (const auto& l : lines)
                    if (!l.pv.empty()) order.push_back(chess::uci::uciToMove(r.board, l.pv.front()));
                for (auto& c : r.found->candidates)
                    if (c.kind == study::RepairKind::Pair) study::orderPairFirsts(c, order);
                r.order = SheetRepair::Order::Engine;
            } else if (r.order == SheetRepair::Order::Searching) {
                r.order = SheetRepair::Order::San;
            }
            r.workers.reset();
            break;
        }
        // An engine that does not answer: the order stays the one before.
        if (r.workers && std::chrono::steady_clock::now() - r.started > std::chrono::seconds(15)) {
            r.workers.reset();
            if (r.order == SheetRepair::Order::Searching) r.order = SheetRepair::Order::San;
        }
    }
}

void App::takeRepair(std::size_t choice, std::optional<chess::Move> first) {
    auto& b           = board_;
    const auto& found = sheet_repair_.found;
    if (!found || choice >= found->candidates.size() || !boardPending()) return;
    const auto candidate = found->candidates[choice];  // the search is made again by what it changes
    const auto end       = study::lineEnd(b.tree, b.line, b.chess960);
    // A pair played twice (#183) plays no move: the two it drops name it.
    const bool twice = candidate.kind == study::RepairKind::Twice && boardPending()->size() >= 2;
    const auto label = twice ? waitingLabel(end, (*boardPending())[0].san) + " " + localSan((*boardPending())[1].san)
                             : waitingLabel(end, chess::uci::moveToSan(end, first ? *first : candidate.moves.front()));
    auto before          = boardSnapshot();
    const int played     = study::applyRepair(b.tree, b.line, b.chess960, candidate, first);
    if (played == 0) {
        boardToast(TR("This repair no longer plays here"));
        return;
    }
    boardChanged(std::move(before));
    b.game          = lineOf(b.tree, b.line);
    b.ply           = static_cast<int>(b.game.moves.size());
    b.repair_choice = 0;
    b.repair_hidden = false;
    b.message.clear();  // what the paste said is done
    const auto left = boardPending() ? boardPending()->size() : 0;
    if (twice) {
        boardToast(left > 0 ? trf("{} dropped, played already: {} · {} · Ctrl+Z takes it back", label,
                                  trn("{} move played", "{} moves played", played, played),
                                  trn("{} waits", "{} wait", left, left))
                            : trf("{} dropped, played already: {} · Ctrl+Z takes it back", label,
                                  trn("{} move played", "{} moves played", played, played)));
        return;
    }
    boardToast(left > 0 ? trf("{} taken: {} · {} · Ctrl+Z takes it back", label,
                              trn("{} move played", "{} moves played", played, played),
                              trn("{} waits", "{} wait", left, left))
                        : trf("{} taken: {} · Ctrl+Z takes it back", label,
                              trn("{} move played", "{} moves played", played, played)));
}

void App::repairKeys() {
    auto& b           = board_;
    const auto& found = sheet_repair_.found;
    const int n       = found ? static_cast<int>(std::min<std::size_t>(found->candidates.size(), 4)) : 0;
    for (int d = 1; d <= n; ++d)
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_0 + d), false) ||
            ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_Keypad0 + d), false))
            b.repair_choice = d - 1;
    if (keyboard::enterPressed() && n > 0) takeRepair(static_cast<std::size_t>(std::max(0, b.repair_choice)));
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) b.repair_hidden = true;
}

void App::drawRepairPanel() {
    pollSheetRepair();
    if (!repairShown()) return;
    auto& b             = board_;
    const auto* pending = boardPending();
    const auto& r       = sheet_repair_;
    const auto end      = study::lineEnd(b.tree, b.line, b.chess960);
    const auto first    = waitingLabel(end, pending->front().san);
    const auto n_after  = pending->size() - 1;
    const ui::TopicRegion region(guide::topics::ScoreSheets);
    if (b.repair_hidden) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(waitingColour()), "%s",
                           (n_after > 0 ? trn("{} waits, with {} move after it", "{} waits, with {} moves after it",
                                              n_after, first, n_after)
                                        : trf("{} waits, with no move after it", first))
                               .c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Repair"))) b.repair_hidden = false;
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
            ImGui::SetTooltip("%s", TR("The moves most likely meant, with how far the sheet then plays · Ctrl+K "
                                       "“Repair the waiting moves”"));
        return;
    }
    ui::beginCard("sheet_repair");
    // Why the first move waiting cannot be played: the piece, the square, what stands in the way.
    const auto fault = study::sheetFault(end, pending->front().san);
    const auto side  = end.sideToMove() == chess::Color::WHITE ? std::string(TR("White")) : std::string(TR("Black"));
    std::string why;
    switch (fault.fault) {
        case study::SheetFault::NotAMove:
            why = trf("{} cannot be played: it is no move as written.", first);
            break;
        case study::SheetFault::NoPiece:
            why = trf("{} cannot be played: {} has no {}.", first, side, pieceName(fault.piece));
            break;
        case study::SheetFault::NoneReaches:
            why =
                trf("{} cannot be played: no {} goes to {}.", first, pieceName(fault.piece), squareName(fault.square));
            break;
        case study::SheetFault::OwnPiece:
            why = trf("{} cannot be played: {} holds a piece of its own side.", first, squareName(fault.square));
            break;
        case study::SheetFault::NothingToTake:
            why = trf("{} cannot be played: there is nothing to take on {}.", first, squareName(fault.square));
            break;
        case study::SheetFault::TakesUnsaid:
            why = trf("{} cannot be played: it takes on {}, and no capture sign is written.", first,
                      squareName(fault.square));
            break;
        case study::SheetFault::Pinned:
            why = trf("{} cannot be played: the {} on {} is pinned to its king.", first, pieceName(fault.piece),
                      squareName(fault.pieces.empty() ? -1 : fault.pieces.front()));
            break;
        case study::SheetFault::InCheck:
            why = trf("{} cannot be played: {} is in check and must answer it.", first, side);
            break;
        case study::SheetFault::Ambiguous: {
            std::string from;
            for (std::size_t i = 0; i < fault.pieces.size(); ++i)
                from += (i == 0 ? "" : i + 1 == fault.pieces.size() ? TR(" and ") : ", ") + squareName(fault.pieces[i]);
            why = trf("{} cannot be played: the pieces on {} can each go to {}; the move must say which.", first, from,
                      squareName(fault.square));
            break;
        }
        case study::SheetFault::Promotion:
            why = trf("{} cannot be played: the pawn reaches the last rank without saying what it becomes.", first);
            break;
        case study::SheetFault::Castling:
            why = trf("{} cannot be played: castling is not possible here.", first);
            break;
        case study::SheetFault::None:
            why = trf("{} plays now: Enter replays the moves waiting.", first);
            break;
    }
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(why.c_str());
    ImGui::PopTextWrapPos();
    const bool searching = !r.found;
    std::vector<study::RepairCandidate> candidates;
    if (r.found) candidates = r.found->candidates;
    if (searching) {
        ImGui::TextDisabled("%s", TR("Looking for the moves meant…"));
    } else if (candidates.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("No move close to it lets the sheet play: correct it by hand."));
        ImGui::PopTextWrapPos();
    } else {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("The moves most likely meant, with how far the sheet then plays:"));
        ImGui::PopTextWrapPos();
    }
    const int shown = static_cast<int>(std::min<std::size_t>(candidates.size(), 4));
    b.repair_choice = std::clamp(b.repair_choice, 0, std::max(0, shown - 1));
    const auto t    = study::sanParts(pending->front().san);
    const auto result =
        b.tree.main.result.empty() || b.tree.main.result == "*" ? std::string() : " " + b.tree.main.result;
    // Narrow (a narrow window, a layout's narrow column), why it was offered and how far the sheet plays go under one
    // another, in one column.
    const bool narrow = ImGui::GetContentRegionAvail().x < px(560);
    if (shown > 0 && ImGui::BeginTable("##repair_candidates", narrow ? 3 : 5, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("##n", ImGuiTableColumnFlags_WidthFixed, px(18));
        ImGui::TableSetupColumn(TR("Move"), ImGuiTableColumnFlags_WidthFixed, px(narrow ? 92 : 100));
        if (narrow) {
            ImGui::TableSetupColumn(TR("Why, and how far the sheet then plays"), ImGuiTableColumnFlags_WidthStretch);
        } else {
            ImGui::TableSetupColumn(TR("Why"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn(TR("The sheet then plays"), ImGuiTableColumnFlags_WidthStretch, 1.1f);
            ImGui::TableSetupColumn("##bar", ImGuiTableColumnFlags_WidthFixed, px(64));
        }
        ImGui::TableHeadersRow();
        for (int i = 0; i < shown; ++i) {
            const auto& c = candidates[static_cast<std::size_t>(i)];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%d", i + 1);
            ImGui::TableNextColumn();
            // The candidate's moves as the notation would write them.
            std::string label;
            auto at                 = end;
            const std::size_t count = c.kind == study::RepairKind::Pair ? 2 : 1;
            if (c.kind == study::RepairKind::Twice && pending->size() >= 2)  // the two it drops (#183)
                label = waitingLabel(end, (*pending)[0].san) + " " + localSan((*pending)[1].san);
            for (std::size_t k = 0; k < count && k < c.moves.size(); ++k) {
                label += (k == 0 ? waitingLabel(at, chess::uci::moveToSan(at, c.moves[k]))
                                 : " " + localSan(chess::uci::moveToSan(at, c.moves[k])));
                at.makeMove<true>(c.moves[k]);
            }
            const bool chosen = i == b.repair_choice;
            if (chosen) ImGui::PushStyleColor(ImGuiCol_Button, ui::ACCENT);
            if (ImGui::SmallButton(fmt::format("{}##cand{}", label, i).c_str())) b.repair_choice = i;
            if (chosen) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride)) {
                ImGui::SetTooltip("%s", TR("A click chooses it; Enter takes the one chosen · 1 to 4 choose too"));
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride) && !c.moves.empty()) {
                // Its moves shown on the board while the mouse is on it.
                std::vector<std::string> uci;
                for (const auto& m : c.moves) uci.push_back(chess::uci::moveToUci(m, b.chess960));
                b.preview         = BoardPreview{static_cast<int>(b.game.moves.size()), b.ply, uci, label, true};
                b.preview_hovered = true;
            }
            ImGui::TableNextColumn();
            // Why it was offered.
            std::string reason;
            const auto m0 = c.moves.empty() ? chess::Move() : c.moves.front();
            switch (c.kind) {
                case study::RepairKind::Letter: {
                    const auto actual = end.at(m0.from()).type();
                    if (actual == chess::PieceType::PAWN)
                        reason = trf("a pawn's move, the letter {} read in it", letterOf(t.piece));
                    else if (t.piece == chess::PieceType::PAWN)
                        reason = trf("the letter {} forgotten", letterOf(actual));
                    else
                        reason = trf("the letter {} read {}", letterOf(actual), letterOf(t.piece));
                    break;
                }
                case study::RepairKind::Square:
                    reason = trf("the square {} read {}", squareName(m0.to().index()), squareName(t.to));
                    break;
                case study::RepairKind::Capture:
                    reason = t.capture ? std::string(TR("the capture sign, nothing taken"))
                                       : std::string(TR("the capture sign forgotten"));
                    break;
                case study::RepairKind::Piece:
                    reason =
                        m0.typeOf() == chess::Move::PROMOTION && t.promotion == chess::PieceType::NONE
                            ? std::string(TR("the promotion, to a queen"))
                            : trf("the {} from {}", pieceName(end.at(m0.from()).type()), squareName(m0.from().index()));
                    break;
                case study::RepairKind::Swap:
                    reason = TR("swapped with the next move");
                    break;
                case study::RepairKind::Pair:
                    reason = TR("a pair forgotten before it");
                    break;
                case study::RepairKind::Twice:
                    reason = TR("already played: both dropped");
                    break;
            }
            // Wrapped in their cells, whatever their width: never cut.
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(reason.c_str());
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
                ImGui::SetTooltip("%s",
                                  TR("What this move supposes was misread or miswritten on the sheet: a letter, a "
                                     "square, the capture sign, another piece of the same kind, two moves swapped, a "
                                     "pair of moves forgotten."));
            if (!narrow) ImGui::TableNextColumn();
            const int total = static_cast<int>(n_after);
            const auto goes =
                c.stop < 0 ? trn("all {}, to {}", "all {}, to {}", c.plays, c.plays, c.reach + result)
                           : trn("{} move, stops at {}", "{} moves, stops at {}", c.plays, c.plays, localSan(c.reach));
            if (narrow)
                ImGui::TextDisabled("%s", goes.c_str());
            else
                ImGui::TextUnformatted(goes.c_str());
            ImGui::PopTextWrapPos();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
                ImGui::SetTooltip("%s", TR("The moves waiting after it that then play, one after the other, and where "
                                           "they stop. Ties go to the line that costs less right after it (the "
                                           "material two plies on), then to a letter or a square before the capture "
                                           "sign, a swap or a pair."));
            // The bar: its own column, or under the words when narrow.
            if (!narrow) ImGui::TableNextColumn();
            const ImVec2 at0 = ImGui::GetCursorScreenPos();
            const float w    = narrow ? std::max(px(40), ImGui::GetContentRegionAvail().x) : px(60),
                        h    = px(narrow ? 4 : 8);
            auto* dl         = ImGui::GetWindowDrawList();
            const float y    = at0.y + (ImGui::GetTextLineHeight() - h) / 2;
            dl->AddRectFilled(ImVec2(at0.x, y), ImVec2(at0.x + w, y + h), ImGui::GetColorU32(ImGuiCol_FrameBg), h / 2);
            const float share = total > 0 ? static_cast<float>(c.plays) / static_cast<float>(total) : 0.0f;
            if (share > 0)
                dl->AddRectFilled(ImVec2(at0.x, y), ImVec2(at0.x + w * std::clamp(share, 0.0f, 1.0f), y + h),
                                  ui::ACCENT, h / 2);
            ImGui::Dummy(ImVec2(w, ImGui::GetTextLineHeight()));
        }
        ImGui::EndTable();
    }
    if (candidates.size() > 4)
        ImGui::TextDisabled("%s", trn("{} other move lets the sheet play less far",
                                      "{} other moves let the sheet play "
                                      "less far",
                                      candidates.size() - 4, candidates.size() - 4)
                                      .c_str());
    // A pair chosen: the other side's move, and the order of the moves that fit before it.
    if (shown > 0) {
        const auto& c = candidates[static_cast<std::size_t>(b.repair_choice)];
        if (c.kind == study::RepairKind::Pair && c.moves.size() >= 3) {
            auto after_x = end;
            after_x.makeMove<true>(c.moves[0]);
            const auto reply = waitingLabel(after_x, chess::uci::moveToSan(after_x, c.moves[1]));
            const auto x     = waitingLabel(end, chess::uci::moveToSan(end, c.moves[0]));
            const auto n     = c.firsts.size();
            std::string order;
            switch (r.order) {
                case SheetRepair::Order::Engine:
                    order = trn("{} puts {} first among the {} move that fits before it.",
                                "{} puts {} first among the {} moves that fit before it.", n, r.engine, x, n);
                    break;
                case SheetRepair::Order::Searching:
                    order = trf("{} is ordering the {} moves that fit before it…", r.engine, n);
                    break;
                case SheetRepair::Order::Trees:
                    order =
                        trn("{} first among the {} move that fits before it, by the games of your databases.",
                            "{} first among the {} moves that fit before it, by the games of your databases.", n, x, n);
                    break;
                case SheetRepair::Order::San:
                    order =
                        trn("{} first among the {} move that fits before it, in alphabetical order (no analysis "
                            "engine to order them).",
                            "{} first among the {} moves that fit before it, in alphabetical order (no analysis "
                            "engine to order them).",
                            n, x, n);
                    break;
            }
            ImGui::PushTextWrapPos();
            ImGui::TextUnformatted((c.only_reply ? trf("{} is the only move after which {} plays as far.", reply,
                                                       localSan(pending->front().san))
                                                 : trf("{}, then {}.", reply, localSan(pending->front().san)))
                                       .c_str());
            ImGui::TextDisabled("%s", order.c_str());
            ImGui::PopTextWrapPos();
            if (ImGui::SmallButton(TR("Another move before it…")))
                openMoveFieldFor(BoardPage::MoveFor::PairFirst, b.line, static_cast<int>(b.game.moves.size()));
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
                ImGui::SetTooltip("%s",
                                  TR("Type the move of the sheet that was forgotten: the pair is inserted with it"));
        }
    }
    // The gestures: taking a candidate only when there is one.
    if (shown > 0) {
        const auto& c   = candidates[static_cast<std::size_t>(b.repair_choice)];
        const auto take = c.moves.empty() && pending->size() >= 2
                              ? trf("Drop {} {}", waitingLabel(end, (*pending)[0].san), localSan((*pending)[1].san))
                              : trf("Take {}", waitingLabel(end, chess::uci::moveToSan(end, c.moves.front())));
        ImGui::PushStyleColor(ImGuiCol_Button, ui::ACCENT);
        if (ImGui::Button(fmt::format("{} · {}", take, TR("Enter")).c_str()))
            takeRepair(static_cast<std::size_t>(b.repair_choice));
        ImGui::PopStyleColor();
        ui::sameLineOrWrap(TR("Correct by hand"));
    }
    if (ImGui::Button(TR("Correct by hand")))
        openMoveFieldFor(BoardPage::MoveFor::Correct, b.line, static_cast<int>(b.game.moves.size()),
                         localSan(pending->front().san));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("The first move waiting in the move field, to write as it should read"));
    const auto leave = fmt::format("{} · {}", TR("Leave them waiting"), TR("Esc"));
    ui::sameLineOrWrap(leave.c_str());
    if (ImGui::Button(leave.c_str())) b.repair_hidden = true;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("They stay in orange, kept with the game (and in its PGN) until they are repaired"));
    if (shown > 0) {
        const char* keys = TR("1 to 4 choose · Ctrl+Z takes it back");
        ui::sameLineOrWrap(ImGui::CalcTextSize(keys).x);
        ImGui::TextDisabled("%s", keys);
    }
    ui::endCard();
}

void App::pendingItems(int line, chess::Board at, float indent, std::vector<NotationItem>& items, int depth) {
    (void)depth;
    if (!sheetBoard() && !chessBoard()) return;
    const auto& pending = pendingOf(board_.tree, line);
    if (pending.empty()) return;
    const ImU32 colour = waitingColour();
    int number         = at.fullMoveNumber();
    bool white         = at.sideToMove() == chess::Color::WHITE;
    const bool letters = !appearance::current().figurines;
    for (std::size_t i = 0; i < pending.size(); ++i) {
        if (white || i == 0) {
            NotationItem n;
            n.kind   = NotationItem::Kind::Number;
            n.text   = std::to_string(number) + (white ? "." : "…");
            n.indent = indent;
            n.colour = colour;
            items.push_back(std::move(n));
        }
        NotationItem m;
        m.text   = letters ? localSan(pending[i].san) : pending[i].san;
        m.colour = colour;
        m.indent = indent;
        m.id     = PENDING_IDS + static_cast<int>(i);
        if (i == 0) m.frame = colour;
        items.push_back(std::move(m));
        if (pending[i].clock_ms || pending[i].emt_ms) {
            NotationItem tag;
            tag.kind = NotationItem::Kind::Tag;
            tag.text = pending[i].clock_ms ? clockText(*pending[i].clock_ms,
                                                       study::clockReading(board_.tree.main.header("TimeControl")))
                                           : "+" + clockText(*pending[i].emt_ms, study::ClockReading::MinutesSeconds);
            tag.id   = m.id;
            items.push_back(std::move(tag));
        }
        if (!white) ++number;
        white = !white;
    }
}

void App::drawPendingNote() {
    if (!repairShown()) return;
    const auto* pending = boardPending();
    const auto end      = study::lineEnd(board_.tree, board_.line, board_.chess960);
    const auto first    = waitingLabel(end, pending->front().san);
    const auto n        = pending->size() - 1;
    ImGui::PushTextWrapPos();
    ImGui::TextColored(
        ImGui::ColorConvertU32ToFloat4(waitingColour()), "%s",
        (n > 0 ? trn("Waiting, as typed: {} and {} move after it. Nothing is lost; Escape leaves them waiting "
                     "for later.",
                     "Waiting, as typed: {} and {} moves after it. Nothing is lost; Escape leaves them waiting "
                     "for later.",
                     n, first, n)
               : trf("Waiting, as typed: {}. Nothing is lost; Escape leaves it waiting for later.", first))
            .c_str());
    ImGui::PopTextWrapPos();
}

std::optional<chess::Move> App::repairArrow(const chess::Board& board) const {
    const auto& r = sheet_repair_;
    if (!repairShown() || board_.repair_hidden || !r.found || r.found->candidates.empty()) return std::nullopt;
    if (board.hash() != r.board.hash()) return std::nullopt;
    const auto choice =
        static_cast<std::size_t>(std::clamp(board_.repair_choice, 0, static_cast<int>(r.found->candidates.size()) - 1));
    if (r.found->candidates[choice].moves.empty()) return std::nullopt;  // a pair played twice: nothing to play
    return r.found->candidates[choice].moves.front();
}

void App::pairMenuItems(int line, int ply) {
    if (!chessBoard() || ply < 1) return;
    auto& b         = board_;
    const int owner = ownerOf(b.tree, line, ply - 1);
    ImGui::Separator();
    if (ImGui::MenuItem(TR("Insert two moves before…"))) {
        showBoardLine(line, ply - 1);
        openMoveFieldFor(BoardPage::MoveFor::Insert, owner, ply - 1);
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("A pair forgotten on the sheet: type its two moves; the rest of the line is "
                                   "replayed, a move that no longer fits waits in orange · Ctrl+Z undoes it"));
    if (ImGui::MenuItem(TR("Remove this move and its reply"))) removePair(owner, ply);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("A pair written twice on the sheet: the rest of the line is replayed, a move that "
                                   "no longer fits waits in orange · Ctrl+Z undoes it"));
    if (ImGui::MenuItem(TR("Retype this move…"))) {
        showBoardLine(line, ply);
        const auto game = lineOf(b.tree, owner);
        std::string text;
        if (ply - 1 < static_cast<int>(game.moves.size())) {
            const auto& m = game.moves[static_cast<std::size_t>(ply - 1)];
            text          = localSan(m.san) + " ";
        }
        openMoveFieldFor(BoardPage::MoveFor::Retype, owner, ply - 1, text);
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("Its time after it (1:12, +3:40 the time spent), or another move in its place, the "
                                   "rest replayed · a double click on the move does the same"));
}

void App::removePair(int line, int ply) {
    auto& b = board_;
    if (ply < 1) return;
    auto before               = boardSnapshot();
    const auto [now, waiting] = study::rewriteLine(b.tree, line, b.chess960, ply - 1, 2, {});
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, now);
    showBoardLine(now, ply - 1);
    b.repair_hidden = false;
    boardToast(waiting > 0
                   ? trn("Two moves taken out · the rest replayed: {} move waits · Ctrl+Z undoes it",
                         "Two moves taken out · the rest replayed: {} moves wait · Ctrl+Z undoes it", waiting, waiting)
                   : std::string(TR("Two moves taken out · the rest replayed · Ctrl+Z undoes it")));
}

bool App::notationClocks() const {
    const auto& main = board_.tree.main;
    return std::any_of(main.moves.begin(), main.moves.end(),
                       [](const ReplayMove& m) { return m.clock_ms.has_value() || m.notes.emt_ms.has_value(); });
}

std::string App::clockTag(const ReplayMove& m) const {
    const auto reading = study::clockReading(board_.tree.main.header("TimeControl"));
    if (m.clock_ms) return clockText(*m.clock_ms, reading);
    if (m.notes.emt_ms) return "+" + clockText(*m.notes.emt_ms, study::ClockReading::MinutesSeconds);
    return {};
}

std::string App::clockTip(const ReplayMove& m) const {
    std::string out;
    if (m.clock_ms) out = trf("Time left after it: {}", study::sheetTime(*m.clock_ms));
    if (m.notes.emt_ms)
        out += (out.empty() ? "" : " · ") + trf("time spent on it: {}", study::sheetTime(*m.notes.emt_ms));
    return out + "\n" +
           TR("A double click opens the move field on it: its time (1:12, or +3:40 the time spent), or another move in "
              "its place");
}

void App::keepPastedRest(const std::string& text) {
    auto& b = board_;
    if (page_ != Page::Board || b.pgn || !chessBoard() || !b.tree.main.pending.empty()) return;
    const auto read = readBoardText(text);
    if (read.kind != BoardText::Kind::Games) return;
    std::string result;
    auto rest = study::sheetRemainder(read.pgn, b.tree.main.moves.size(), &result);
    if (rest.empty()) return;
    // The sheet's result, when the text has no Result tag that says it.
    if ((b.tree.main.result.empty() || b.tree.main.result == "*") && !result.empty() && result != "*")
        b.tree.main.result = result;
    const auto end      = study::lineEnd(b.tree, -1, b.chess960);
    const auto n        = rest.size();
    const auto at       = waitingLabel(end, rest.front().san);
    b.tree.main.pending = std::move(rest);
    b.line              = -1;
    b.game              = lineOf(b.tree, -1);
    b.ply               = static_cast<int>(b.game.moves.size());
    b.repair_hidden     = false;
    b.repair_choice     = 0;
    b.message =
        n > 1 ? trn("Pasted up to {}: it waits in orange with {} move after it, to be repaired.",
                    "Pasted up to {}: it waits in orange with {} moves after it, to be repaired.", n - 1, at, n - 1)
              : trf("Pasted up to {}: it waits in orange, to be repaired.", at);
    b.message_error = false;
}

}  // namespace fcg
