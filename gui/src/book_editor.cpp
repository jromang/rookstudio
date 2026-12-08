#include "book_editor.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <random>
#include <unordered_set>

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <fmt/include/fmt/format.h>

#include <study/scan_board.hpp>
#include <tour/pgn_book.hpp>
#include <tour/polyglot.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "board_view.hpp"
#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "piece_letters.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// A tooltip for the item just drawn, also when it is disabled, its lines wrapped.
void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// The position as a FEN gives it: an en passant square only when the capture is legal (the book's keys have it
// whenever a pawn stands beside, see tour::playForBook()).
std::string legalFen(const chess::Board& board) {
    return board.enpassantSq() == chess::Square::NO_SQ ? board.getFen() : chess::Board(board.getFen()).getFen();
}

// Wins, draws and losses, those there were: "3 losses", "1 win, 2 draws".
std::string results(uint32_t wins, uint32_t draws, uint32_t losses) {
    std::string out;
    const auto add = [&](std::string part) { out += (out.empty() ? "" : ", ") + part; };
    if (wins) add(trn("{} win", "{} wins", static_cast<int>(wins), wins));
    if (draws) add(trn("{} draw", "{} draws", static_cast<int>(draws), draws));
    if (losses) add(trn("{} loss", "{} losses", static_cast<int>(losses), losses));
    return out;
}

// A book of the library played by engines: a Polyglot one.
bool polyglot(const BookEntry& book) { return tour::isPolyglot(book.path); }

// The moves of a database's opening trees, followed from the starting position up to `plies`, those played by
// `min_games` games or more, weighed by their number or by their score for the side that played them (a win 2, a draw
// 1), as "Build a Polyglot book" weighs those of a PGN file: scaled to 16 bits per position when they go beyond.
constexpr std::size_t TREE_MAX_POSITIONS = 2'000'000;
std::vector<tour::PolyglotEntry> treeEntries(const study::MovesAt& moves, int plies, int min_games, bool by_score,
                                             const std::atomic<bool>& cancel) {
    struct Node {
        chess::Board book, game;  // the same position, with the book's key and as a game has it
        int depth = 0;
    };
    std::vector<Node> stack(1);
    std::unordered_set<uint64_t> seen{stack.front().book.hash()};
    std::vector<tour::PolyglotEntry> out;
    std::size_t positions = 0;
    while (!stack.empty() && !cancel.load()) {
        auto node = std::move(stack.back());
        stack.pop_back();
        study::ScanBoard scan;
        if (!scan.setFen(node.game.getFen(), false)) continue;
        const auto answer = moves(scan);
        if (!answer) continue;
        if (++positions > TREE_MAX_POSITIONS)
            throw std::runtime_error(
                trf("more than {} positions: fewer plies, or more games a move", ui::exactCount(TREE_MAX_POSITIONS)));
        const bool white = node.game.sideToMove() == chess::Color::WHITE;
        std::vector<std::pair<chess::Move, uint64_t>> kept;
        uint64_t most = 0;
        for (const auto& m : answer->moves) {
            if (m.code == study::TreeMove::END || m.stats.games < static_cast<uint64_t>(std::max(1, min_games)))
                continue;
            const auto move = study::moveOfCode(node.game, scan, m.code);
            if (!move) continue;
            const uint64_t w = by_score ? 2 * (white ? m.stats.white : m.stats.black) + m.stats.draws : m.stats.games;
            if (w == 0) continue;
            kept.emplace_back(*move, w);
            most = std::max(most, w);
        }
        for (const auto& [move, w] : kept) {
            const auto weight = most <= 65535 ? w : std::max<uint64_t>(1, (w * 65535 + most / 2) / most);
            out.push_back({node.book.hash(), tour::polyglotMove(move), static_cast<uint16_t>(weight)});
            if (node.depth + 1 >= plies) continue;
            Node next{node.book, node.game, node.depth + 1};
            tour::playForBook(next.book, move);
            next.game.makeMove(move);
            if (seen.insert(next.book.hash()).second) stack.push_back(std::move(next));
        }
    }
    return out;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The state of a book being edited

struct BookEditor::Change {
    std::string text;                    // as the list of changes to write says it
    std::vector<tour::EntryEdit> edits;  // empty for what it learnt, forgotten
    // What it learnt, forgotten: not a change to write, the record removed at once and written back by Ctrl+Z.
    std::optional<tour::BookLearning> forgotten;
    fs::path record;
};

struct BookEditor::JobDone {
    std::vector<tour::EntryEdit> edits;
    std::string text;  // the change's
    std::string error;
    bool cancelled = false;
};

struct BookEditor::Job {
    enum class Kind { Branch, Prune, Merge };
    Kind kind;
    std::string what;  // "Removing the branch…"
    std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
    std::future<JobDone> done;
};

struct BookEditor::Edit {
    std::string path;
    // The book, read in the background, then edited in memory.
    std::future<std::vector<tour::PolyglotEntry>> reading;
    std::string read_error;
    bool read = false;
    tour::EditedBook book;
    std::vector<Change> history;  // the changes to write, and what was forgotten, in their order
    // Where it is: the first `at` moves of `line` played; the move chosen among the position's.
    std::vector<chess::Move> line;
    std::size_t at  = 0;
    std::size_t row = 0;
    // A weight being typed for the move chosen.
    bool typing = false;
    std::string typed;
    std::optional<chess::Square> picked;  // a piece picked up on the board
    std::string adding;                   // a move typed in the + field
    bool focus_add    = false;
    bool write_at_end = false;  // Ctrl+S while a tournament or a game used it: written at its end
    std::string said;
    bool said_bad  = false;
    double said_at = -100;
    // What it learnt, read again when the record changes.
    std::optional<tour::BookLearning> learning;
    std::optional<std::pair<fs::file_time_type, std::uintmax_t>> learning_stamp;
    double learning_checked = -100;
    // The games of the moves of the position, in the databases with an opening tree.
    std::string games_of;
    bool games_known = false;
    std::map<uint16_t, uint64_t> games_here;
    // A sheet in the page: prune, or merge in; what it changes, counted before it applies.
    enum class Sheet { None, Prune, Merge };
    Sheet sheet           = Sheet::None;
    bool prune_weight     = true;
    int prune_under       = 2;
    bool prune_games      = false;
    int prune_games_under = 5;
    int merge_source      = 0;  // 0 a PGN file, 1 a database, 2 another book of the library
    std::string merge_pgn;
    int merge_db         = 0;
    int merge_book       = 0;
    int merge_plies      = 16;
    int merge_min_games  = 5;
    bool merge_by_score  = false;
    bool merge_defaulted = false;  // its options taken from Build a Polyglot book once
    std::optional<JobDone> counted;
    std::unique_ptr<Job> job;
};

BookEditor::BookEditor(App& app) : app_(app) {}

BookEditor::~BookEditor() {
    // What still runs is asked to stop and left to the program's jobs, waited for at the end.
    for (auto& [path, e] : edits_) {
        if (e->job) {
            *e->job->cancel = true;
            app_.jobs_.park(std::move(e->job->done));
        }
        if (e->reading.valid()) app_.jobs_.park(std::move(e->reading));
    }
}

BookEditor::Edit& BookEditor::editOf(const std::string& path) {
    auto& e = edits_[path];
    if (!e) {
        e          = std::make_unique<Edit>();
        e->path    = path;
        e->reading = std::async(std::launch::async, [path] { return tour::readPolyglotEntries(path); });
    }
    return *e;
}

BookEditor::Edit* BookEditor::shownEdit() {
    const auto it = edits_.find(shown_);
    return it == edits_.end() ? nullptr : it->second.get();
}

std::size_t BookEditor::unwritten(const std::string& path) const {
    const auto it = edits_.find(path);
    if (it == edits_.end()) return 0;
    return static_cast<std::size_t>(std::count_if(it->second->history.begin(), it->second->history.end(),
                                                  [](const Change& c) { return !c.edits.empty(); }));
}

void BookEditor::open(const std::string& path, std::vector<chess::Move> line) {
    auto& e  = editOf(path);
    e.line   = std::move(line);
    e.at     = e.line.size();
    e.row    = 0;
    e.typing = false;
    e.picked.reset();
    shown_ = path;
    // The Books page, the book chosen in its list, its detail rather than a form.
    app_.page_ = App::Page::Books;
    for (int i = 0; i < static_cast<int>(app_.books_.size()); ++i) {
        if (app_.books_[static_cast<std::size_t>(i)].path == path) app_.selected_book_ = i;
    }
    app_.book_build_shown_      = false;
    app_.opening_suite_shown_   = false;
    app_.evaluated_suite_shown_ = false;
}

void BookEditor::openAtBoard(const std::string& path) {
    std::vector<chess::Move> line;
    const auto& b = app_.board_;
    if ((b.game.start_fen.empty() || b.game.start_fen == chess::constants::STARTPOS) && !b.chess960) {
        for (int i = 0; i < b.ply && i < static_cast<int>(b.game.moves.size()); ++i)
            line.push_back(b.game.moves[static_cast<std::size_t>(i)].move);
    }
    open(path, std::move(line));
}

fs::path BookEditor::learningRecord(const std::string& path) const {
    for (const auto& b : app_.books_) {
        if (b.path == path && b.learns && polyglot(b)) return tour::learningRecordFile(b.path);
    }
    return {};
}

std::string BookEditor::inUse(const std::string& path) const {
    const auto same = [&](const std::string& p) {
        if (p.empty()) return false;
        if (p == path) return true;
        std::error_code ec;
        return fs::equivalent(p, path, ec);
    };
    const auto name = fs::path(path).filename().string();
    for (const auto& r : app_.runs_) {
        if (!r.run || !r.run->running()) continue;
        const auto* t = r.run->tournament();
        if (!t) continue;
        const auto& spec = t->spec();
        bool uses        = same(spec.polyglot_book) || same(spec.conditions.opening.file);
        for (const auto& p : spec.participants) uses = uses || (p.active && same(p.book));
        if (uses) return trf("{} is used by the tournament running: written at its end.", name);
    }
    if (const auto& g = app_.engine_game_;
        g && !g->over && g->kept.settings.openings == Openings::Book && same(g->kept.settings.book))
        return trf("{} is used by the game against the engine: written at its end.", name);
    return {};
}

// ---------------------------------------------------------------------------------------------------------------------
// Once a frame

void BookEditor::pollRead(Edit& e) {
    if (!isReady(e.reading)) return;
    try {
        e.book = tour::EditedBook(e.reading.get());
        e.read = true;
        e.read_error.clear();
    } catch (const std::exception& ex) {
        e.read_error = ex.what();
    }
}

void BookEditor::pollJob(Edit& e) {
    if (!e.job || !isReady(e.job->done)) return;
    const auto kind = e.job->kind;
    JobDone done;
    try {
        done = e.job->done.get();
    } catch (const std::exception& ex) {
        done.error = ex.what();
    }
    e.job.reset();
    if (done.cancelled) return;
    if (!done.error.empty()) {
        say(e, done.error, true);
        return;
    }
    if (kind == Job::Kind::Branch) {
        push(e, done.text, std::move(done.edits));
    } else {
        e.counted = std::move(done);
    }
}

void BookEditor::poll() {
    for (auto& [path, e] : edits_) {
        pollRead(*e);
        pollJob(*e);
        // Put off while a tournament or a game played from it: written now that it ended.
        if (e->write_at_end && e->read && !e->job && inUse(path).empty()) {
            e->write_at_end = false;
            write(*e);
        }
    }
}

void BookEditor::readLearning(Edit& e) {
    const double now = ImGui::GetTime();
    if (now - e.learning_checked < 1.0) return;
    e.learning_checked = now;
    const auto record  = tour::learningRecordFile(e.path);
    std::error_code ec;
    const auto time     = fs::last_write_time(record, ec);
    std::uintmax_t size = 0;
    if (!ec) size = fs::file_size(record, ec);
    const auto stamp = ec ? std::nullopt : std::optional(std::pair(time, size));
    if (stamp == e.learning_stamp && (stamp.has_value() == e.learning.has_value())) return;
    e.learning_stamp = stamp;
    e.learning       = stamp ? tour::readBookLearning(record) : std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------------------
// Where it is

chess::Board BookEditor::bookBoard(const Edit& e) {
    chess::Board board;
    for (std::size_t i = 0; i < e.at && i < e.line.size(); ++i) tour::playForBook(board, e.line[i]);
    return board;
}

chess::Board BookEditor::gameBoard(const Edit& e) {
    chess::Board board;
    for (std::size_t i = 0; i < e.at && i < e.line.size(); ++i) board.makeMove(e.line[i]);
    return board;
}

std::vector<const tour::PolyglotEntry*> BookEditor::rows(const Edit& e) const {
    std::vector<const tour::PolyglotEntry*> out;
    for (const auto& entry : e.book.at(bookBoard(e).hash())) out.push_back(&entry);
    return out;
}

void BookEditor::games(Edit& e, const chess::Board& board) {
    // The databases My databases counts, as the Board's Tree tab does.
    auto& s = app_.shelf();
    std::vector<study::TreeBase> bases;
    std::string of;
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        const auto& entry = s.entries()[i];
        if (entry.source || app_.tree_left_.count(entry.folder)) continue;
        if (const auto src = s.treeSource(i); src && src->tree) {
            bases.push_back({src->snapshot, src->tree});
            of += fmt::format("{}:{};", entry.folder.string(), s.facts(i).games);
        }
    }
    if (of != tree_of_) {
        tree_of_    = of;
        tree_moves_ = bases.empty() ? study::MovesAt{} : study::treeMoves(std::move(bases));
    }
    const auto fen = legalFen(board);
    if (e.games_of == of + fen) return;
    e.games_of    = of + fen;
    e.games_known = static_cast<bool>(tree_moves_);
    e.games_here.clear();
    if (!tree_moves_) return;
    study::ScanBoard scan;
    if (!scan.setFen(fen, false)) return;
    try {
        if (const auto answer = tree_moves_(scan)) {
            for (const auto& m : answer->moves) {
                if (m.code == study::TreeMove::END) continue;
                if (const auto move = study::moveOfCode(board, scan, m.code))
                    e.games_here[tour::polyglotMove(*move)] = m.stats.games;
            }
        }
    } catch (const std::exception&) {
        e.games_known = false;  // a damaged tree: its numbers are not shown
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The changes

void BookEditor::say(Edit& e, std::string text, bool bad) {
    e.said     = std::move(text);
    e.said_bad = bad;
    e.said_at  = ImGui::GetTime();
}

void BookEditor::push(Edit& e, std::string text, std::vector<tour::EntryEdit> edits) {
    if (edits.empty()) {
        say(e, TR("Nothing changes."));
        return;
    }
    e.book.apply(edits);
    e.history.push_back({std::move(text), std::move(edits), std::nullopt, {}});
    e.counted.reset();  // a prune or a merge counted before: counted again
    e.said.clear();
}

void BookEditor::setWeight(Edit& e, std::size_t row, uint16_t weight, const char* what) {
    const auto here = rows(e);
    if (row >= here.size()) return;
    const auto key   = here[row]->key;
    const auto code  = here[row]->move;
    const auto old   = here[row]->weight;
    const auto board = gameBoard(e);
    const auto move  = tour::polyglotMoveOf(bookBoard(e), code);
    const auto san   = move == chess::Move::NO_MOVE ? std::string("?") : ui::numbered(board, move);
    push(e, what ? trf("{} {}: {} → {}", san, what, old, weight) : trf("{}: {} → {}", san, old, weight),
         tour::weightEdit(e.book, key, code, weight));
}

void BookEditor::commitTyping(Edit& e) {
    if (!e.typing) return;
    e.typing = false;
    if (e.typed.empty()) return;
    unsigned long value = 0;
    std::from_chars(e.typed.data(), e.typed.data() + e.typed.size(), value);
    e.typed.clear();
    setWeight(e, e.row, static_cast<uint16_t>(std::min<unsigned long>(value, 65535)), nullptr);
}

void BookEditor::main(Edit& e, std::size_t row) {
    const auto here = rows(e);
    if (row >= here.size()) return;
    setWeight(e, row, tour::mainWeight(e.book.at(here[row]->key), here[row]->move), TR("main"));
}

void BookEditor::never(Edit& e, std::size_t row) { setWeight(e, row, 0, TR("never")); }

void BookEditor::playMove(Edit& e, chess::Move move) {
    const auto board = bookBoard(e);
    const auto code  = tour::polyglotMove(move);
    if (!e.book.find(board.hash(), code)) {
        auto edits = tour::addLine(e.book, {move}, board);
        if (!edits.empty() && !e.job) {
            const auto weight = edits.front().after.value_or(1);
            push(e, trf("{} added: {}", ui::numbered(gameBoard(e), move), weight), std::move(edits));
        }
    }
    if (e.at < e.line.size() && e.line[e.at] == move) {
        ++e.at;  // the line ahead kept
    } else {
        e.line.resize(e.at);
        e.line.push_back(move);
        e.at = e.line.size();
    }
    e.row    = 0;
    e.typing = false;
    e.picked.reset();
}

void BookEditor::enter(Edit& e, std::size_t row) {
    const auto here = rows(e);
    if (row >= here.size()) return;
    const auto move = tour::polyglotMoveOf(bookBoard(e), here[row]->move);
    if (move != chess::Move::NO_MOVE) playMove(e, move);
}

void BookEditor::back(Edit& e) {
    if (e.at == 0) return;
    --e.at;
    e.typing = false;
    // The move it came back from chosen.
    const auto here = rows(e);
    const auto code = tour::polyglotMove(e.line[e.at]);
    e.row           = 0;
    for (std::size_t i = 0; i < here.size(); ++i) {
        if (here[i]->move == code) e.row = i;
    }
}

void BookEditor::forward(Edit& e) {
    if (e.at >= e.line.size()) return;
    ++e.at;
    e.row    = 0;
    e.typing = false;
}

void BookEditor::addBoardLine(Edit& e) {
    const auto& game = app_.board_.tree.main;
    if (app_.board_.chess960) {
        say(e, TR("The Board's game is a Chess960 game: its moves cannot go into this book."), true);
        return;
    }
    chess::Board start;
    if (!game.start_fen.empty() && !start.setFen(game.start_fen)) return;
    std::vector<chess::Move> moves;
    for (const auto& m : game.moves) moves.push_back(m.move);
    if (moves.empty()) {
        say(e, TR("The Board has no game: play or open one there first."), true);
        return;
    }
    auto edits = tour::addLine(e.book, moves, start);
    if (edits.empty()) {
        say(e, TR("The book has every move of the Board's line already."));
        return;
    }
    const auto n = edits.size();
    push(e, trn("The Board's line: {} move added", "The Board's line: {} moves added", static_cast<int>(n), n),
         std::move(edits));
}

void BookEditor::removeBranch(Edit& e) {
    if (e.job) return;
    const auto here = rows(e);
    if (e.row >= here.size()) return;
    const auto board = bookBoard(e);
    const auto move  = tour::polyglotMoveOf(board, here[e.row]->move);
    if (move == chess::Move::NO_MOVE) return;
    const auto san      = ui::numbered(gameBoard(e), move);
    auto job            = std::make_unique<Job>();
    job->kind           = Job::Kind::Branch;
    job->what           = TR("Looking for the positions only reached through it…");
    const auto snapshot = std::make_shared<const tour::EditedBook>(e.book);
    job->done           = std::async(std::launch::async, [snapshot, board, move, san, cancel = job->cancel] {
        JobDone done;
        done.edits     = tour::removeBranch(*snapshot, board, move, cancel.get());
        done.cancelled = cancel->load();
        const auto n   = done.edits.size();
        done.text = n <= 1 ? trf("{} removed", san)
                           : trn("{} removed, with its branch: {} entry", "{} removed, with its branch: {} entries",
                                 static_cast<int>(n), san, ui::exactCount(n));
        return done;
    });
    e.job               = std::move(job);
}

void BookEditor::countPrune(Edit& e) {
    if (e.job || (!e.prune_weight && !e.prune_games)) return;
    const auto snapshot  = std::make_shared<const tour::EditedBook>(e.book);
    const bool by_weight = e.prune_weight, by_games = e.prune_games;
    const auto under = static_cast<uint32_t>(std::clamp(e.prune_under, 1, 65535));
    const auto games = static_cast<uint64_t>(std::max(1, e.prune_games_under));
    study::MovesAt moves;
    if (by_games) {
        auto& s = app_.shelf();
        std::vector<study::TreeBase> bases;
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            const auto& entry = s.entries()[i];
            if (entry.source || app_.tree_left_.count(entry.folder)) continue;
            if (const auto src = s.treeSource(i); src && src->tree) bases.push_back({src->snapshot, src->tree});
        }
        if (bases.empty()) {
            say(e, TR("No database has its opening tree: the games cannot be counted."), true);
            return;
        }
        moves = study::treeMoves(std::move(bases));
    }
    std::string how;
    if (by_weight) how = trf("under a weight of {}", under);
    if (by_games)
        how += (how.empty() ? "" : ", ") + trn("under {} game", "under {} games", static_cast<int>(games), games);
    auto job  = std::make_unique<Job>();
    job->kind = Job::Kind::Prune;
    job->what = TR("Counting what the prune removes…");
    job->done =
        std::async(std::launch::async, [snapshot, by_weight, by_games, under, games, moves, how, cancel = job->cancel] {
            JobDone done;
            // The games of the position looked at last, by move.
            std::string at_fen;
            std::map<uint16_t, uint64_t> here;
            done.edits = tour::pruneBook(
                *snapshot,
                [&](const chess::Board& board, const tour::PolyglotEntry& entry, chess::Move) {
                    if (entry.weight == 0) return false;  // never to play: kept on purpose
                    if (by_weight && entry.weight < under) return true;
                    if (!by_games) return false;
                    const auto fen = legalFen(board);
                    if (fen != at_fen) {
                        at_fen = fen;
                        here.clear();
                        study::ScanBoard scan;
                        if (scan.setFen(fen, false)) {
                            if (const auto answer = moves(scan)) {
                                for (const auto& m : answer->moves) {
                                    if (m.code == study::TreeMove::END) continue;
                                    if (const auto move = study::moveOfCode(board, scan, m.code))
                                        here[tour::polyglotMove(*move)] = m.stats.games;
                                }
                            }
                        }
                    }
                    const auto it = here.find(entry.move);
                    return (it == here.end() ? 0 : it->second) < games;
                },
                cancel.get());
            done.cancelled = cancel->load();
            const auto n   = done.edits.size();
            done.text = trn("Pruned {}: {} entry removed", "Pruned {}: {} entries removed", static_cast<int>(n), how,
                            ui::exactCount(n));
            return done;
        });
    e.counted.reset();
    e.job = std::move(job);
}

void BookEditor::countMerge(Edit& e) {
    if (e.job) return;
    const auto snapshot = std::make_shared<const tour::EditedBook>(e.book);
    tour::PgnBookOptions options;
    options.plies     = std::clamp(e.merge_plies, 1, 100);
    options.min_games = std::max(1, e.merge_min_games);
    options.weight    = e.merge_by_score ? tour::PgnBookOptions::Weight::Score : tour::PgnBookOptions::Weight::Count;
    std::function<std::vector<tour::PolyglotEntry>(const std::atomic<bool>&)> read;
    std::string name;
    if (e.merge_source == 0) {
        std::error_code ec;
        if (!fs::is_regular_file(e.merge_pgn, ec)) {
            say(e,
                e.merge_pgn.empty() ? std::string(TR("Choose a PGN file first."))
                                    : trf("File not found: {}", e.merge_pgn),
                true);
            return;
        }
        name = fs::path(e.merge_pgn).filename().string();
        read = [pgn = e.merge_pgn, options](const std::atomic<bool>& cancel) {
            // The program's own conversion, to a file of the system's temporary folder read back at once.
            std::random_device device;
            const auto tmp = fs::temp_directory_path() / fmt::format("rookstudio-merge-{:08x}.bin", device());
            const struct Gone {
                fs::path file;
                ~Gone() {
                    std::error_code ec;
                    fs::remove(file, ec);
                }
            } gone{tmp};
            try {
                (void)tour::pgnToPolyglot(pgn, tmp, options, [&](double) { return !cancel.load(); });
            } catch (const tour::EmptyPgnBook&) {
                throw std::runtime_error(
                    trf("No move of {} is left with these options.", fs::path(pgn).filename().string()));
            }
            return tour::readPolyglotEntries(tmp);
        };
    } else if (e.merge_source == 1) {
        auto& s = app_.shelf();
        std::optional<study::TreeBase> base;
        int n = 0;
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].source) continue;
            const auto src = s.treeSource(i);
            if (!src || !src->tree) continue;
            if (n++ == e.merge_db) {
                base = study::TreeBase{src->snapshot, src->tree};
                name = s.entries()[i].name;
            }
        }
        if (!base) {
            say(e, TR("Choose a database with its opening tree first."), true);
            return;
        }
        read = [moves = study::treeMoves({*base}), options](const std::atomic<bool>& cancel) {
            return treeEntries(moves, options.plies, options.min_games,
                               options.weight == tour::PgnBookOptions::Weight::Score, cancel);
        };
    } else {
        std::string other;
        int n = 0;
        for (const auto& b : app_.books_) {
            if (!polyglot(b) || b.path == e.path) continue;
            if (n++ == e.merge_book) {
                other = b.path;
                name  = fs::path(b.path).filename().string();
            }
        }
        if (other.empty()) {
            say(e, TR("Choose another Polyglot book of the library first."), true);
            return;
        }
        read = [other](const std::atomic<bool>&) { return tour::readPolyglotEntries(other); };
    }
    auto job  = std::make_unique<Job>();
    job->kind = Job::Kind::Merge;
    job->what = trf("Reading {}…", name);
    job->done = std::async(std::launch::async, [snapshot, read, name, cancel = job->cancel] {
        JobDone done;
        try {
            const auto entries = read(*cancel);
            done.cancelled     = cancel->load();
            if (done.cancelled) return done;
            done.edits       = tour::mergeBook(*snapshot, entries);
            const auto count = tour::countEdits(done.edits);
            done.text        = trf("Merged {}: {} moves added, {} reweighed", name, ui::exactCount(count.added),
                                   ui::exactCount(count.changed));
        } catch (const tour::BookCancelled&) {
            done.cancelled = true;
        } catch (const std::exception& ex) {
            done.error = trf("{} cannot be merged: {}", name, ex.what());
        }
        return done;
    });
    e.counted.reset();
    e.job = std::move(job);
}

void BookEditor::applySheet(Edit& e) {
    if (!e.counted) return;
    auto counted = std::move(*e.counted);
    e.counted.reset();
    e.sheet = Edit::Sheet::None;
    push(e, std::move(counted.text), std::move(counted.edits));
}

void BookEditor::undo(Edit& e) {
    if (e.history.empty() || e.job) return;
    auto last = std::move(e.history.back());
    e.history.pop_back();
    e.typing = false;
    e.counted.reset();
    if (last.forgotten) {
        try {
            tour::writeBookLearning(last.record, *last.forgotten);
            e.learning_checked = -100;
            say(e, TR("What it learnt is back."));
        } catch (const std::exception& ex) {
            say(e, trf("What it learnt cannot be written back: {}", ex.what()), true);
        }
        return;
    }
    e.book.undo(last.edits);
    say(e, trf("Undone: {}", last.text));
}

void BookEditor::write(Edit& e) {
    const auto n    = unwritten(e.path);
    const auto name = fs::path(e.path).filename().string();
    if (!e.read || n == 0 || e.job) return;
    if (const auto why = inUse(e.path); !why.empty()) {
        e.write_at_end = true;
        say(e, why);
        return;
    }
    // The Board's Tree tab lets go of the book first: Windows does not replace a file being read.
    app_.tree_books_.erase(e.path);
    app_.tree_rows_of_.clear();
    try {
        tour::writeEditedBook(e.path, e.book.entries());
    } catch (const std::exception& ex) {
        say(e, trf("{} cannot be written: {}", name, ex.what()), true);
        Console::instance().add(e.said, true);
        return;
    }
    // The changes are the book's now; what was forgotten can still be given back.
    std::erase_if(e.history, [](const Change& c) { return !c.edits.empty(); });
    // What it learnt of a move whose weight changed by hand, or that is gone, no longer holds.
    const auto record = tour::learningRecordFile(e.path);
    if (auto learning = record.empty() ? std::nullopt : tour::readBookLearning(record)) {
        const auto before = learning->moves.size();
        std::erase_if(learning->moves, [&](const tour::LearntMove& m) {
            const auto* entry = e.book.find(m.key, m.move);
            return !entry || entry->weight != m.before;
        });
        try {
            if (learning->moves.empty()) {
                std::error_code ec;
                fs::remove(record, ec);
            } else if (learning->moves.size() != before) {
                tour::writeBookLearning(record, *learning);
            }
        } catch (const std::exception&) {
        }
        e.learning_checked = -100;
    }
    // The library's summary of it, read again.
    for (int i = 0; i < static_cast<int>(app_.books_.size()); ++i) {
        auto& b = app_.books_[static_cast<std::size_t>(i)];
        if (b.path != e.path) continue;
        b.file = tour::fingerprint(b.path);
        if (app_.book_scan_index_ == i) app_.startBookScan(i);
    }
    app_.storage_.saveBooks(app_.books_);
    const auto text =
        trf("{} written: {} moves of {} positions; the book before is kept as {}.", name, ui::exactCount(e.book.size()),
            ui::exactCount(e.book.positions()), tour::previousBook(e.path).filename().string());
    say(e, text);
    Console::instance().add(text);
}

void BookEditor::restore(Edit& e) {
    const auto name = fs::path(e.path).filename().string();
    if (unwritten(e.path) > 0 || e.job) return;
    if (const auto why = inUse(e.path); !why.empty()) {
        say(e, why, true);
        return;
    }
    app_.tree_books_.erase(e.path);
    app_.tree_rows_of_.clear();
    try {
        tour::restorePreviousBook(e.path);
    } catch (const std::exception& ex) {
        say(e, ex.what(), true);
        return;
    }
    e.read    = false;
    e.reading = std::async(std::launch::async, [path = e.path] { return tour::readPolyglotEntries(path); });
    for (int i = 0; i < static_cast<int>(app_.books_.size()); ++i) {
        if (app_.books_[static_cast<std::size_t>(i)].path == e.path && app_.book_scan_index_ == i)
            app_.startBookScan(i);
    }
    say(e, trf("{} is back to the version before; the one it replaced is kept as {}.", name,
               tour::previousBook(e.path).filename().string()));
    Console::instance().add(e.said);
}

void BookEditor::forget(Edit& e, const BookEntry& book) {
    const auto record = tour::learningRecordFile(book.path);
    auto learning     = record.empty() ? std::nullopt : tour::readBookLearning(record);
    if (!learning) return;
    std::error_code ec;
    fs::remove(record, ec);
    if (ec) {
        say(e, trf("What it learnt cannot be forgotten: {}", ec.message()), true);
        return;
    }
    e.history.push_back({TR("What it learnt, forgotten"), {}, std::move(learning), record});
    e.learning_checked = -100;
    say(e, TR("What it learnt is forgotten: Ctrl+Z gives it back."));
}

// ---------------------------------------------------------------------------------------------------------------------
// The page

void BookEditor::drawDetailControls(BookEntry& book) {
    if (ImGui::Button(TR("Edit…"))) open(book.path);
    tip(
        TR("Its moves weighed by hand, a line added, a branch removed, the book pruned or merged: each change seen "
           "before Ctrl+S writes it, the book before kept beside it. Also Ctrl+K “Edit the book…”."));
    if (const auto n = unwritten(book.path)) {
        ImGui::SameLine();
        ui::inlineIcon(ui::Icon::Pencil, ui::ACCENT);
        ImGui::SameLine();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                           trn("{} change not written", "{} changes not written", static_cast<int>(n), n).c_str());
    }
    ImGui::SameLine(0, px(16));
    if (ImGui::Checkbox(TR("It learns from its games"), &book.learns)) app_.storage_.saveBooks(app_.books_);
    ui::help(
        TR("As a tournament participant's own book or as the Play page's opponent's (other programs call it a "
           "learning book): after each game, the moves it played lose 10 % of their weight for a loss and 2 % "
           "for a draw, and gain 5 % for a win. What it learnt is kept apart from the book and read in its "
           "editor. A tournament learns with the books ticked when it was made; a book left unticked, and the "
           "tournament's openings, stay as they are."));
}

void BookEditor::draw(BookEntry& book) {
    auto& e = editOf(book.path);
    pollRead(e);
    pollJob(e);
    const ui::TopicRegion topic(guide::topics::BookEditing);
    drawHeader(e, book);
    if (!e.read) {
        ImGui::Spacing();
        if (!e.read_error.empty()) {
            const ui::StyleColor red(ImGuiCol_Text, ui::BAD);
            ui::wrapped(e.read_error);
        } else {
            ImGui::TextDisabled("%s", TR("Reading the book…"));
        }
        if (keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) close();
        return;
    }
    readLearning(e);
    keys(e, book);
    if (!shown(book.path)) return;

    const float width = ImGui::GetContentRegionAvail().x;
    const float gap   = px(16);
    const bool beside = width >= px(760);
    const float left  = beside ? std::clamp(width * 0.36f, px(250), px(360)) : width;
    ImGui::BeginGroup();
    drawPosition(e, beside ? left : std::min(width, px(330)));
    if (beside) {
        ImGui::Spacing();
        ImGui::PushItemWidth(left);
        {
            const ui::Child column("##book_learning_column", ImVec2(left, 0),
                                   ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysAutoResize);
            drawLearning(e, book);
        }
        ImGui::PopItemWidth();
    }
    ImGui::EndGroup();
    if (beside) ImGui::SameLine(0, gap);
    ImGui::BeginGroup();
    drawMoves(e, book);
    if (!beside) drawLearning(e, book);
    ImGui::EndGroup();
}

void BookEditor::drawHeader(Edit& e, const BookEntry& book) {
    const auto name = fs::path(book.path).filename().string();
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.1f);
    ImGui::TextUnformatted(trf("Books › {} › Edit", name).c_str());
    ImGui::PopFont();
    ui::topic(guide::topics::BookEditing);
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Back · Esc"))) close();
    tip(TR("The book's detail again; its changes wait here while the program runs, marked in the list."));
    ui::wrapped(TR("A Polyglot book of the library, its moves weighed by hand. Each change is seen before it is "
                   "written, and Ctrl+Z takes it back."),
                true);
    if (!e.said.empty() && ImGui::GetTime() - e.said_at < 10) {
        const ui::StyleColor colour(ImGuiCol_Text, e.said_bad ? ui::BAD : ui::ACCENT);
        ui::wrapped(e.said);
    }
    ImGui::Spacing();
}

void BookEditor::drawPosition(Edit& e, float size) {
    const auto board = gameBoard(e);
    BoardDecor decor;
    decor.eval_white = -1;
    if (e.at > 0) decor.last_move = e.line[e.at - 1];
    const auto here = rows(e);
    if (e.row < here.size()) {
        const auto move = tour::polyglotMoveOf(bookBoard(e), here[e.row]->move);
        if (move != chess::Move::NO_MOVE) decor.arrows.push_back({move, ui::ACCENT});
    }
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    if (e.picked) {
        decor.selected = *e.picked;
        for (const auto& m : legal)
            if (m.from() == *e.picked) decor.targets.push_back(m.to());
    }
    const ImVec2 top = ImGui::GetCursorScreenPos();
    fcg::drawBoard(app_.atlas_, board, size, decor);
    tip(TR("A move played here goes there, added to the book when it does not have it."));
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        if (const auto sq = boardSquareAt(ImGui::GetMousePos(), top, size, decor)) {
            std::optional<chess::Move> played;
            if (e.picked) {
                for (const auto& m : legal) {
                    if (m.from() != *e.picked || displayedTarget(m) != *sq) continue;
                    if (m.typeOf() == chess::Move::PROMOTION && m.promotionType() != chess::PieceType::QUEEN) continue;
                    played = m;
                    break;
                }
            }
            e.picked.reset();
            if (played) {
                playMove(e, *played);
            } else if (board.at(*sq) != chess::Piece::NONE && board.at(*sq).color() == board.sideToMove()) {
                e.picked = *sq;
            }
        }
    }

    // The line: a click on a move goes there; the moves ahead in grey.
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size);
    chess::Board b;
    const auto& style = ImGui::GetStyle();
    const float start = ImGui::GetCursorPosX();
    for (std::size_t i = 0; i < e.line.size(); ++i) {
        const auto& move  = e.line[i];
        const auto label  = i == 0 || b.sideToMove() == chess::Color::WHITE ? ui::numbered(b, move)
                                                                            : localSan(chess::uci::moveToSan(b, move));
        const ImVec2 room = ImGui::CalcTextSize(label.c_str());
        if (i > 0) {
            ImGui::SameLine(0, px(5));
            if (ImGui::GetCursorPosX() + room.x > start + size) ImGui::NewLine();
        }
        const ui::Id id(static_cast<int>(i));
        const ui::StyleColor colour(ImGuiCol_Text, i < e.at ? ImGui::GetStyleColorVec4(ImGuiCol_Text)
                                                            : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if (ImGui::Selectable(label.c_str(), i + 1 == e.at, ImGuiSelectableFlags_None, room)) {
            e.at     = i + 1;
            e.row    = 0;
            e.typing = false;
        }
        b.makeMove(move);
    }
    (void)style;
    std::string where = e.at == 0 ? std::string(TR("The starting position")) : std::string();
    where += (where.empty() ? "" : ", ") +
             std::string(board.sideToMove() == chess::Color::WHITE ? TR("White to move") : TR("Black to move"));
    where += " · " + std::string(TR("← → along the line, a click on a move goes there"));
    if (!e.line.empty()) ImGui::SameLine(0, px(5));
    if (!e.line.empty() && ImGui::GetCursorPosX() + ImGui::CalcTextSize(where.c_str()).x > start + size)
        ImGui::NewLine();
    ImGui::TextDisabled("%s", where.c_str());
    ImGui::PopTextWrapPos();
}

void BookEditor::drawMoves(Edit& e, const BookEntry& book) {
    const ui::Card card("##book_moves");
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("The book's moves here"));
    ImGui::PopFont();
    drawTable(e, book);
    ui::wrapped(TR("A weight is typed. Main gives the move twice the weight of the next one. Never sets it to 0: an "
                   "engine no longer plays it, and it stays in the book for reference. + adds a move, or the Board's "
                   "line."),
                true);
    ui::wrapped(TR("Keys: ↑ ↓ choose a move · Enter goes into it · ← → or Backspace along the line · M main · N never "
                   "· digits type its weight · Delete removes its branch · Ctrl+S writes · Ctrl+Z undoes · Esc leaves"),
                true);
    ImGui::Separator();
    drawButtons(e);
    if (e.sheet == Edit::Sheet::Prune) drawPrune(e);
    if (e.sheet == Edit::Sheet::Merge) drawMerge(e);
    ImGui::Spacing();
    drawPending(e, book);
}

void BookEditor::drawTable(Edit& e, const BookEntry& book) {
    const auto bboard = bookBoard(e);
    const auto board  = gameBoard(e);
    games(e, board);
    const auto here = rows(e);
    if (!here.empty()) e.row = std::min(e.row, here.size() - 1);
    const auto learnt = book.learns && e.learning ? &*e.learning : nullptr;
    // What an engine plays: the learnt weight in place of the file's, where it still holds.
    const auto played = [&](const tour::PolyglotEntry& x) -> std::pair<uint16_t, const tour::LearntMove*> {
        if (x.weight == 0 || !learnt) return {x.weight, nullptr};
        const auto* m = learnt->find(x.key, x.move);
        if (!m || m->before != x.weight) return {x.weight, nullptr};
        return {tour::playedWeight(m->now), m};
    };
    uint64_t total = 0;
    for (const auto* x : here) total += played(*x).first;

    enum class Act { None, Select, Enter, Type, Main, Never };
    Act act         = Act::None;
    std::size_t row = 0;
    if (here.empty()) {
        ImGui::TextDisabled("%s",
                            TR("The book has no move here: a move played on the board, or typed below, adds one."));
    } else if (const ui::Table table(
                   "##book_moves_table", 5,
                   ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_PadOuterX);
               table) {
        ImGui::TableSetupColumn(TR("Move"), ImGuiTableColumnFlags_WidthFixed, px(90));
        ImGui::TableSetupColumn(TR("Weight"), ImGuiTableColumnFlags_WidthFixed, px(86));
        ImGui::TableSetupColumn(TR("Share"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(70));
        ImGui::TableSetupColumn("##book_move_buttons", ImGuiTableColumnFlags_WidthFixed,
                                ImGui::CalcTextSize(TR("Main")).x + ImGui::CalcTextSize(TR("Never")).x +
                                    ImGui::GetStyle().FramePadding.x * 4 + px(12));
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        const char* heads[] = {TR("Move"), TR("Weight"), TR("Share (what an engine will draw)"), TR("Games"), ""};
        const char* tips[]  = {
            TR("The book's moves in this position, those that weigh nothing too. Enter or a double click: the position "
               "after it."),
            TR("How often an engine plays it, against the other moves here (other programs call it the move's priority "
               "or value): 0 to 65,535, typed. The weight it learnt from its games, when it learns."),
            TR("Its weight's share of the position's: how often an engine draws it, as Polyglot and the tournaments' "
               "own books choose."),
            TR("The games of your databases with an opening tree that play it, as the Board's Tree tab counts them."),
            ""};
        for (int c = 0; c < 5; ++c) {
            ImGui::TableSetColumnIndex(c);
            ImGui::TableHeader(heads[c]);
            if (*tips[c]) tip(tips[c]);
        }
        for (std::size_t i = 0; i < here.size(); ++i) {
            const auto& x               = *here[i];
            const auto [weight, lesson] = played(x);
            const auto move             = tour::polyglotMoveOf(bboard, x.move);
            const ui::Id id(static_cast<int>(i));
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            const auto san =
                move == chess::Move::NO_MOVE ? fmt::format("? ({:04x})", x.move) : ui::numbered(board, move);
            ImGui::AlignTextToFramePadding();
            if (ImGui::Selectable(san.c_str(), e.row == i,
                                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap |
                                      ImGuiSelectableFlags_AllowDoubleClick)) {
                act = ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) ? Act::Enter : Act::Select;
                row = i;
            }
            if (move == chess::Move::NO_MOVE) tip(TR("Not a legal move in this position: an engine never plays it."));

            // The weight, a field of its own: a click and digits type it, Enter or a click elsewhere keeps it.
            ImGui::TableNextColumn();
            const bool typing = e.typing && e.row == i;
            const ImVec2 at   = ImGui::GetCursorScreenPos();
            const ImVec2 cell(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight());
            if (ImGui::InvisibleButton("##weight", cell)) {
                act = Act::Type;
                row = i;
            }
            auto* dl = ImGui::GetWindowDrawList();
            dl->AddRectFilled(at, ImVec2(at.x + cell.x, at.y + cell.y), ImGui::GetColorU32(ImGuiCol_FrameBg), px(5));
            if (typing) dl->AddRect(at, ImVec2(at.x + cell.x, at.y + cell.y), ui::ACCENT, px(5), 0, px(1.5f));
            const auto shown =
                typing ? e.typed + ((static_cast<int>(ImGui::GetTime() * 2) % 2) ? "|" : " ") : std::to_string(weight);
            const auto colour = typing          ? ImGui::GetColorU32(ImGuiCol_Text)
                                : x.weight == 0 ? ui::MUTED
                                : lesson        ? ui::ACCENT
                                                : ImGui::GetColorU32(ImGuiCol_Text);
            dl->AddText(ImVec2(at.x + px(6), at.y + ImGui::GetStyle().FramePadding.y), colour,
                        typing && e.typed.empty() ? (std::to_string(x.weight) + "|").c_str() : shown.c_str());
            if (lesson) {
                tip(trf("In the file: {}. It learnt {} from {}.", x.weight, weight,
                        results(lesson->wins, lesson->draws, lesson->losses)));
            } else {
                tip(x.weight == 0 ? std::string(TR("0: never played, kept in the book for reference."))
                                  : std::string(TR("A click, then digits and Enter: its new weight.")));
            }

            ImGui::TableNextColumn();
            {
                const float w      = ImGui::GetContentRegionAvail().x;
                const float bar_w  = std::max(px(40), w - px(48));
                const ImVec2 p     = ImGui::GetCursorScreenPos();
                const float h      = px(8);
                const float y      = p.y + (ImGui::GetFrameHeight() - h) / 2;
                const double share = total ? static_cast<double>(weight) / static_cast<double>(total) : 0.0;
                dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + bar_w, y + h), ImGui::GetColorU32(ImGuiCol_FrameBg),
                                  h / 2);
                if (share > 0)
                    dl->AddRectFilled(ImVec2(p.x, y),
                                      ImVec2(p.x + std::max(h, bar_w * static_cast<float>(share)), y + h), ui::ACCENT,
                                      h / 2);
                ImGui::Dummy(ImVec2(bar_w, ImGui::GetFrameHeight()));
                ImGui::SameLine(0, px(6));
                ImGui::AlignTextToFramePadding();
                if (x.weight == 0)
                    ImGui::TextDisabled("%s", TR("never"));
                else
                    ImGui::TextUnformatted(fmt::format("{} %", static_cast<int>(std::lround(share * 100))).c_str());
            }

            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            if (!e.games_known) {
                ImGui::TextDisabled("—");
                tip(TR("No database with its opening tree: import games on the Databases page."));
            } else {
                const auto g = e.games_here.find(x.move);
                ImGui::TextUnformatted(ui::formatCount(g == e.games_here.end() ? 0 : g->second).c_str());
            }

            ImGui::TableNextColumn();
            const bool job = e.job != nullptr;
            {
                const ui::Disabled off(job || x.weight == tour::mainWeight(e.book.at(x.key), x.move));
                if (ImGui::SmallButton(TR("Main"))) {
                    act = Act::Main;
                    row = i;
                }
            }
            tip(TR("M: twice the weight of the next move, so that an engine plays it most (65,535 at most)."));
            ImGui::SameLine(0, px(4));
            {
                const ui::Disabled off(job || x.weight == 0);
                if (ImGui::SmallButton(TR("Never"))) {
                    act = Act::Never;
                    row = i;
                }
            }
            tip(
                TR("N: a weight of 0. An engine no longer plays it; it stays in the book for reference (other programs "
                   "call it a move marked not to play)."));
        }
    }

    // The + field: a move typed in SAN, added here.
    ImGui::SetNextItemWidth(std::min(px(240), ImGui::GetContentRegionAvail().x));
    if (std::exchange(e.focus_add, false)) ImGui::SetKeyboardFocusHere();
    char buffer[32];
    const auto n = std::min(e.adding.size(), sizeof(buffer) - 1);
    std::copy_n(e.adding.data(), n, buffer);
    buffer[n]     = 0;
    const bool go = ImGui::InputTextWithHint("##book_add", TR("+ a move (SAN), Enter"), buffer, sizeof(buffer),
                                             ImGuiInputTextFlags_EnterReturnsTrue);
    e.adding      = buffer;
    tip(TR("+: a move of this position, in SAN (Nf3, exd5, O-O), added with the least weight of the others here."));
    if (go && !e.adding.empty() && !e.job) {
        const auto typed        = typedMoves(board, e.adding, notationLanguage());
        const TypedMove* chosen = nullptr;
        for (const auto& t : typed) {
            if (t.san == e.adding || t.shown == e.adding) chosen = &t;
        }
        if (!chosen && typed.size() == 1) chosen = &typed.front();
        if (!chosen) {
            say(e, trf("{}: no such move here.", e.adding), true);
        } else {
            const auto code = tour::polyglotMove(chosen->move);
            if (e.book.find(bboard.hash(), code)) {
                say(e, trf("{} is in the book already.", chosen->shown));
            } else {
                auto edits        = tour::addLine(e.book, {chosen->move}, bboard);
                const auto weight = edits.empty() ? 1 : edits.front().after.value_or(1);
                push(e, trf("{} added: {}", ui::numbered(board, chosen->move), weight), std::move(edits));
            }
            const auto again = rows(e);
            for (std::size_t i = 0; i < again.size(); ++i) {
                if (again[i]->move == code) e.row = i;
            }
            e.adding.clear();
        }
    }

    // What was clicked, once the table no longer reads the book.
    switch (act) {
        case Act::None:
            break;
        case Act::Select:
            commitTyping(e);
            e.row = row;
            break;
        case Act::Enter:
            e.typing = false;
            enter(e, row);
            break;
        case Act::Type:
            if (e.typing && e.row != row) commitTyping(e);
            e.row    = row;
            e.typing = !e.job;
            e.typed.clear();
            break;
        case Act::Main:
            e.typing = false;
            e.row    = row;
            main(e, row);
            break;
        case Act::Never:
            e.typing = false;
            e.row    = row;
            never(e, row);
            break;
    }
    // A click elsewhere keeps what was typed.
    if (e.typing && act == Act::None && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) commitTyping(e);
}

void BookEditor::drawButtons(Edit& e) {
    const bool job = e.job != nullptr;
    {
        const ui::Disabled off(job);
        if (ImGui::Button(TR("+ The Board's line"))) addBoardLine(e);
        tip(TR(
            "Each move of the Board's game the book does not have, for both sides, with the least weight of the other "
            "moves of its position (1 when it has none): one change."));
        const char* remove = TR("Remove this branch");
        ui::sameLineOrWrap(remove);
        {
            const ui::Disabled none(rows(e).empty());
            if (ImGui::Button(remove)) removeBranch(e);
        }
        tip(
            TR("Delete: the move chosen and every position only reached through it; a position another line of the "
               "book reaches stays."));
        const char* prune = TR("Prune… (under a weight, under N games)");
        ui::sameLineOrWrap(prune);
        if (ImGui::Button(prune)) {
            e.sheet = e.sheet == Edit::Sheet::Prune ? Edit::Sheet::None : Edit::Sheet::Prune;
            e.counted.reset();
        }
        tip(
            TR("Moves of little weight, or few games in your databases, taken out with the positions only reached "
               "through them: counted first, then one change."));
        const char* merge = TR("Merge in… (games, a database, another book)");
        ui::sameLineOrWrap(merge);
        if (ImGui::Button(merge)) {
            e.sheet = e.sheet == Edit::Sheet::Merge ? Edit::Sheet::None : Edit::Sheet::Merge;
            e.counted.reset();
        }
        tip(
            TR("The moves of a PGN file's games, of a database, or of another book of the library added to this one, "
               "weighed as Build a Polyglot book weighs them: counted first, then one change."));
    }
    if (job) {
        ImGui::TextDisabled("%s", e.job->what.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) *e.job->cancel = true;
    }
}

void BookEditor::drawPrune(Edit& e) {
    const ui::Tinted sheet("##book_prune", ui::ACCENT);
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("Prune"));
    ImGui::PopFont();
    bool changed = ImGui::Checkbox(TR("The moves weighing less than"), &e.prune_weight);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(100));
    {
        const ui::Disabled off(!e.prune_weight);
        if (ui::inputInt("##prune_under", &e.prune_under)) {
            e.prune_under = std::clamp(e.prune_under, 1, 65535);
            changed       = true;
        }
    }
    const bool trees = static_cast<bool>(tree_moves_);
    {
        const ui::Disabled off(!trees);
        if (!trees) e.prune_games = false;
        changed |= ImGui::Checkbox(TR("The moves played in fewer than"), &e.prune_games);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(100));
        {
            const ui::Disabled off_games(!e.prune_games);
            if (ui::inputInt("##prune_games", &e.prune_games_under)) {
                e.prune_games_under = std::clamp(e.prune_games_under, 1, 1000000);
                changed             = true;
            }
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(TR("games of your databases"));
    }
    if (!trees) tip(TR("No database with its opening tree: import games on the Databases page."));
    if (changed) e.counted.reset();
    ui::wrapped(TR("A move pruned goes with every position only reached through it. The moves never to play (0) stay: "
                   "they are kept on purpose."),
                true);
    if (e.counted) {
        const auto removed = e.counted->edits.size();
        std::unordered_set<uint64_t> positions;
        for (const auto& x : e.counted->edits) positions.insert(x.key);
        ImGui::TextUnformatted(removed == 0 ? TR("Nothing to prune with these options.")
                                            : trn("It removes {} entry, of {} position.",
                                                  "It removes {} entries, of {} positions.", static_cast<int>(removed),
                                                  ui::exactCount(removed), ui::exactCount(positions.size()))
                                                  .c_str());
        if (removed > 0 && ui::primaryButton(TR("Prune · Enter"))) applySheet(e);
    } else {
        const ui::Disabled off(e.job != nullptr || (!e.prune_weight && !e.prune_games));
        if (ImGui::Button(TR("Count what it removes"))) countPrune(e);
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Close · Esc"))) {
        e.sheet = Edit::Sheet::None;
        e.counted.reset();
    }
}

void BookEditor::drawMerge(Edit& e) {
    const ui::Tinted sheet("##book_merge", ui::ACCENT);
    if (!std::exchange(e.merge_defaulted, true)) {
        // As Build a Polyglot book was last set.
        const auto& f     = app_.book_build_form_;
        e.merge_plies     = f.plies;
        e.merge_min_games = f.min_games;
        e.merge_by_score  = f.by_score;
    }
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("Merge in"));
    ImGui::PopFont();
    bool changed = false;
    changed |= ImGui::RadioButton(TR("The games of a PGN file"), &e.merge_source, 0);
    ImGui::SameLine();
    changed |= ImGui::RadioButton(TR("A database of yours"), &e.merge_source, 1);
    ImGui::SameLine();
    changed |= ImGui::RadioButton(TR("Another book of the library"), &e.merge_source, 2);
    const float label = px(140);
    if (e.merge_source == 0) {
        ui::label(TR("PGN file"), label);
        char buffer[4096];
        const auto n = std::min(e.merge_pgn.size(), sizeof(buffer) - 1);
        std::copy_n(e.merge_pgn.data(), n, buffer);
        buffer[n] = 0;
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeight() - px(8));
        if (ImGui::InputText("##merge_pgn", buffer, sizeof(buffer))) {
            e.merge_pgn = buffer;
            changed     = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("…##merge_pgn_file")) {
            app_.dialogs_.openFile(
                [this, path = e.path](const std::string& chosen) {
                    if (const auto it = edits_.find(path); it != edits_.end()) {
                        it->second->merge_pgn = chosen;
                        it->second->counted.reset();
                    }
                },
                {{"PGN", "pgn"}, {TR("All files"), "*"}}, e.merge_pgn);
        }
    } else if (e.merge_source == 1) {
        ui::label(TR("Database"), label);
        auto& s = app_.shelf();
        std::vector<std::string> names;
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].source) continue;
            if (const auto src = s.treeSource(i); src && src->tree) names.push_back(s.entries()[i].name);
        }
        if (names.empty()) {
            ImGui::TextDisabled("%s", TR("No database with its opening tree: import games on the Databases page."));
        } else {
            e.merge_db = std::clamp(e.merge_db, 0, static_cast<int>(names.size()) - 1);
            ImGui::SetNextItemWidth(px(320));
            if (const ui::StyleVar pad(ImGuiStyleVar_FramePadding, ImGui::GetStyle().FramePadding);
                ImGui::BeginCombo("##merge_db", names[static_cast<std::size_t>(e.merge_db)].c_str())) {
                for (int i = 0; i < static_cast<int>(names.size()); ++i) {
                    if (ImGui::Selectable(names[static_cast<std::size_t>(i)].c_str(), i == e.merge_db)) {
                        e.merge_db = i;
                        changed    = true;
                    }
                }
                ImGui::EndCombo();
            }
        }
    } else {
        ui::label(TR("Book"), label);
        std::vector<std::string> names;
        for (const auto& b : app_.books_) {
            if (polyglot(b) && b.path != e.path) names.push_back(b.name);
        }
        if (names.empty()) {
            ImGui::TextDisabled("%s", TR("No other Polyglot book in the library."));
        } else {
            e.merge_book = std::clamp(e.merge_book, 0, static_cast<int>(names.size()) - 1);
            ImGui::SetNextItemWidth(px(320));
            if (ImGui::BeginCombo("##merge_book", names[static_cast<std::size_t>(e.merge_book)].c_str())) {
                for (int i = 0; i < static_cast<int>(names.size()); ++i) {
                    if (ImGui::Selectable(names[static_cast<std::size_t>(i)].c_str(), i == e.merge_book)) {
                        e.merge_book = i;
                        changed      = true;
                    }
                }
                ImGui::EndCombo();
            }
        }
    }
    if (e.merge_source != 2) {
        ui::label(TR("Depth (plies)"), label);
        ImGui::SetNextItemWidth(px(100));
        if (ui::inputInt("##merge_plies", &e.merge_plies)) {
            e.merge_plies = std::clamp(e.merge_plies, 1, 100);
            changed       = true;
        }
        ImGui::SameLine(0, px(16));
        ImGui::TextUnformatted(TR("Minimum games"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(100));
        if (ui::inputInt("##merge_min_games", &e.merge_min_games)) {
            e.merge_min_games = std::clamp(e.merge_min_games, 1, 1000000);
            changed           = true;
        }
        ui::label(TR("Weights"), label);
        if (ImGui::RadioButton(TR("By count"), !e.merge_by_score)) {
            e.merge_by_score = false;
            changed          = true;
        }
        tip(TR("A move weighs the number of games that play it, whatever their results."));
        ImGui::SameLine();
        if (ImGui::RadioButton(TR("By score"), e.merge_by_score)) {
            e.merge_by_score = true;
            changed          = true;
        }
        tip(
            TR("A move weighs the points the side that played it made in its games: a win 2, a draw 1, a loss 0, as "
               "Polyglot counts."));
    }
    if (changed) e.counted.reset();
    ui::wrapped(
        TR("A move found in both weighs the sum of its two weights (65,535 at most); the others come with their "
           "own."),
        true);
    if (e.counted) {
        const auto count = tour::countEdits(e.counted->edits);
        ImGui::TextUnformatted(count.added + count.changed == 0
                                   ? TR("Nothing to merge: the book has these moves with these weights already.")
                                   : trf("It adds {} moves and adds weight to {}.", ui::exactCount(count.added),
                                         ui::exactCount(count.changed))
                                         .c_str());
        if (count.added + count.changed > 0 && ui::primaryButton(TR("Merge · Enter"))) applySheet(e);
    } else {
        const ui::Disabled off(e.job != nullptr);
        if (ImGui::Button(TR("Count what it adds"))) countMerge(e);
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Close · Esc"))) {
        e.sheet = Edit::Sheet::None;
        e.counted.reset();
    }
}

void BookEditor::drawPending(Edit& e, const BookEntry& book) {
    const ui::Tinted box("##book_pending", ui::ACCENT, ui::Tint{0.10f, 0.0f, true, ImVec2(12, 10)});
    const auto n    = unwritten(book.path);
    const auto name = fs::path(book.path).filename().string();
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(n ? trn("{} change to write", "{} changes to write", static_cast<int>(n), n).c_str()
                             : TR("Nothing to write"));
    ImGui::PopFont();
    // The last ones, the earlier ones counted.
    std::vector<const Change*> shown;
    for (const auto& c : e.history)
        if (!c.edits.empty()) shown.push_back(&c);
    constexpr std::size_t MOST = 8;
    if (shown.size() > MOST) {
        ImGui::TextDisabled("%s", trn("and {} earlier change", "and {} earlier changes",
                                      static_cast<int>(shown.size() - MOST), shown.size() - MOST)
                                      .c_str());
    }
    for (std::size_t i = shown.size() > MOST ? shown.size() - MOST : 0; i < shown.size(); ++i)
        ui::wrapped(shown[i]->text);
    if (e.write_at_end) {
        const ui::StyleColor warn(ImGuiCol_Text, ui::WARN);
        ui::wrapped(inUse(e.path).empty() ? trf("{}: written in a moment.", name) : inUse(e.path));
    }
    const bool job = e.job != nullptr;
    if (ui::primaryButton(TR("Write the book · Ctrl+S"), n > 0 && !job)) write(e);
    tip(trf("{} written with these changes; the book before is kept beside it as {}.", name,
            tour::previousBook(book.path).filename().string()));
    ImGui::SameLine();
    {
        const ui::Disabled off(e.history.empty() || job);
        if (ImGui::Button(TR("Undo the last · Ctrl+Z"))) undo(e);
    }
    if (!e.history.empty()) tip(trf("Undoes: {}", e.history.back().text));
    std::error_code ec;
    const bool before = fs::is_regular_file(tour::previousBook(book.path), ec);
    const auto kept   = trf("the old book kept beside it ({}), given back by “Back to the version before”",
                            tour::previousBook(book.path).filename().string());
    ui::sameLineOrWrap(kept.c_str());
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", kept.c_str());
    if (before) {
        const ui::Disabled off(n > 0 || job);
        if (ImGui::Button(TR("Back to the version before"))) restore(e);
        tip(n > 0 ? std::string(TR("Write or undo the changes first."))
                  : trf("{} back in place of the book, which is kept as {} in turn: a second click gives it back.",
                        tour::previousBook(book.path).filename().string(),
                        tour::previousBook(book.path).filename().string()));
    }
}

void BookEditor::drawLearning(Edit& e, BookEntry& book) {
    const ui::Card card("##book_learning");
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("A book that learns"));
    ImGui::PopFont();
    if (ImGui::Checkbox("##book_learns", &book.learns)) app_.storage_.saveBooks(app_.books_);
    tip(TR("Other programs call it a learning book. A tournament learns with the books ticked when it was made."));
    ImGui::SameLine();
    ui::wrapped(
        TR("It learns from its games, as a tournament participant's own book or as the Play page's opponent's"));
    ui::wrapped(TR("After each game, the moves it played: a loss takes 10 % off their weight, a draw 2 %, a win adds "
                   "5 %. A move does not go below 1. A test tournament's book stays fixed: only a ticked book learns."),
                true);
    ImGui::Spacing();
    const auto* learning = e.learning ? &*e.learning : nullptr;
    // Those still played (their weight in the book unchanged by hand since), the largest changes first.
    std::vector<const tour::LearntMove*> moves;
    if (learning) {
        for (const auto& m : learning->moves) {
            const auto* entry = e.book.find(m.key, m.move);
            if (entry && entry->weight == m.before) moves.push_back(&m);
        }
    }
    std::sort(moves.begin(), moves.end(), [](const tour::LearntMove* a, const tour::LearntMove* b) {
        const auto da = std::abs(static_cast<int>(tour::playedWeight(a->now)) - static_cast<int>(a->before));
        const auto db = std::abs(static_cast<int>(tour::playedWeight(b->now)) - static_cast<int>(b->before));
        return da != db ? da > db : a->games() > b->games();
    });
    if (moves.empty()) {
        ImGui::TextDisabled("%s", book.learns ? TR("Nothing learnt yet: its first games will tell.")
                                              : TR("Nothing learnt: it is not ticked."));
    } else {
        ImGui::TextUnformatted(
            trn("What it learnt, {} move:", "What it learnt, {} moves:", static_cast<int>(moves.size()), moves.size())
                .c_str());
        if (!book.learns) {
            const ui::StyleColor warn(ImGuiCol_Text, ui::WARN);
            ui::wrapped(TR("Not ticked: it plays the book's own weights, and what it learnt waits."));
        }
        constexpr std::size_t MOST = 12;
        for (std::size_t i = 0; i < moves.size() && i < MOST; ++i) {
            const auto& m   = *moves[i];
            std::string san = m.san;
            chess::Board at;
            if (!m.fen.empty() && at.setFen(m.fen)) {
                const auto move = tour::polyglotMoveOf(at, m.move);
                if (move != chess::Move::NO_MOVE) san = ui::numbered(at, move);
            }
            // The change in percent too: a small weight keeps its fraction (7 after a draw is 6.86, still played 7).
            const int change =
                m.before > 0 ? static_cast<int>(std::lround(100.0 * (m.now / static_cast<double>(m.before) - 1.0))) : 0;
            ui::wrapped(trf("{}: {} → {} ({:+} %), {}", san, m.before, tour::playedWeight(m.now), change,
                            results(m.wins, m.draws, m.losses)));
        }
        if (moves.size() > MOST) ImGui::TextDisabled("%s", trf("and {} more", moves.size() - MOST).c_str());
    }
    {
        const ui::Disabled off(!learning);
        if (ImGui::Button(TR("Forget what it learnt"))) forget(e, book);
    }
    tip(TR("The book's own weights again, what it learnt removed; Ctrl+Z gives it back while this page is open."));
    ImGui::Spacing();
    ui::wrapped(TR("CTG books stay read only: “For engines: make a Polyglot book…” in their detail gives one that can "
                   "be edited."),
                true);
}

void BookEditor::keys(Edit& e, BookEntry& book) {
    if (!keyboard::available() || app_.guide_.focused()) return;
    auto& io         = ImGui::GetIO();
    const auto owner = ImGui::GetID("##book_edit_keys");
    for (const auto key :
         {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_Enter,
          ImGuiKey_KeypadEnter, ImGuiKey_Escape, ImGuiKey_Backspace, ImGuiKey_Delete, ImGuiKey_M, ImGuiKey_N})
        ImGui::SetKeyOwner(key, owner);
    // The digits typed reach the weight whatever the keyboard's layout.
    if (!SDL_TextInputActive(app_.window_)) SDL_StartTextInput(app_.window_);

    if (keyboard::shortcut(keyboard::SAVE)) write(e);
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_Z)) undo(e);
    if (!keyboard::plain()) return;

    const bool sheet = e.sheet != Edit::Sheet::None;
    for (const ImWchar c : io.InputQueueCharacters) {
        if (c >= '0' && c <= '9' && !e.job && !sheet) {
            if (!e.typing) {
                e.typing = true;
                e.typed.clear();
            }
            if (e.typed.size() < 5) e.typed += static_cast<char>(c);
        } else if (c == '+') {
            e.focus_add = true;
        }
    }
    // A weight being typed has Enter, Escape and Backspace; ↑ ↓ keep it and choose another move.
    if (e.typing) {
        if (keyboard::enterPressed()) {
            commitTyping(e);
            return;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            e.typing = false;
            e.typed.clear();
            return;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Backspace)) {
            if (e.typed.empty())
                e.typing = false;
            else
                e.typed.pop_back();
            return;
        }
        if (!ImGui::IsKeyPressed(ImGuiKey_UpArrow) && !ImGui::IsKeyPressed(ImGuiKey_DownArrow)) return;
        commitTyping(e);
    }
    if (sheet) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            e.sheet = Edit::Sheet::None;
            e.counted.reset();
        }
        if (keyboard::enterPressed()) {
            if (e.counted)
                applySheet(e);
            else if (e.sheet == Edit::Sheet::Prune)
                countPrune(e);
            else
                countMerge(e);
        }
        return;
    }
    const auto here = rows(e);
    if (!here.empty()) {
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) e.row = std::min(e.row + 1, here.size() - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && e.row > 0) --e.row;
        if (keyboard::enterPressed()) enter(e, e.row);
        if (!e.job) {
            if (ImGui::IsKeyPressed(ImGuiKey_M, false)) main(e, e.row);
            if (ImGui::IsKeyPressed(ImGuiKey_N, false)) never(e, e.row);
            if (ImGui::IsKeyPressed(ImGuiKey_Delete, false)) removeBranch(e);
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_Backspace)) back(e);
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) forward(e);
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) close();
    (void)book;
}

// ---------------------------------------------------------------------------------------------------------------------
// Ctrl+K and the captures

void BookEditor::addCommands(const PaletteAdd& add) {
    // The book to edit: the Tree tab's on the Board, at its position; else the one chosen in the library.
    std::string tree_book;
    if (app_.page_ == App::Page::Board && app_.board_side_tab_ == 2 && app_.tree_book_)
        tree_book = app_.tree_book_path_;
    const bool selected = app_.selected_book_ >= 0 && app_.selected_book_ < static_cast<int>(app_.books_.size()) &&
                          polyglot(app_.books_[static_cast<std::size_t>(app_.selected_book_)]);
    if (!tree_book.empty()) {
        add(TR("Edit the book…"), fs::path(tree_book).filename().string(),
            [this, tree_book] { openAtBoard(tree_book); });
    } else if (selected && !shown(app_.books_[static_cast<std::size_t>(app_.selected_book_)].path)) {
        const auto path = app_.books_[static_cast<std::size_t>(app_.selected_book_)].path;
        add(TR("Edit the book…"), fs::path(path).filename().string(), [this, path] { open(path); });
    }
    auto* e = shownEdit();
    if (!e || app_.page_ != App::Page::Books || !e->read) return;
    const auto where = fs::path(e->path).filename().string();
    if (unwritten(e->path))
        add(TR("Book: write it"), where, [this] {
            if (auto* x = shownEdit()) write(*x);
        });
    if (!e->history.empty())
        add(TR("Book: undo the last change"), where, [this] {
            if (auto* x = shownEdit()) undo(*x);
        });
    add(TR("Book: the Board's line into it"), where, [this] {
        if (auto* x = shownEdit()) addBoardLine(*x);
    });
    if (!rows(*e).empty())
        add(TR("Book: remove this branch"), where, [this] {
            if (auto* x = shownEdit()) removeBranch(*x);
        });
    add(TR("Book: prune…"), where, [this] {
        if (auto* x = shownEdit()) x->sheet = Edit::Sheet::Prune;
    });
    add(TR("Book: merge in…"), where, [this] {
        if (auto* x = shownEdit()) x->sheet = Edit::Sheet::Merge;
    });
    std::error_code ec;
    if (!unwritten(e->path) && fs::is_regular_file(tour::previousBook(e->path), ec))
        add(TR("Book: back to the version before"), where, [this] {
            if (auto* x = shownEdit()) restore(*x);
        });
    if (e->learning) {
        add(TR("Book: forget what it learnt"), where, [this] {
            auto* x = shownEdit();
            if (!x) return;
            for (const auto& b : app_.books_)
                if (b.path == x->path) forget(*x, b);
        });
    }
    add(TR("Book: back to its detail"), where, [this] { close(); });
}

void BookEditor::focus(const std::string& word) {
    // books-edit=NAME[@SAN,SAN,…], books-edit-prune=NAME, books-edit-merge=NAME
    const auto eq = word.find('=');
    if (eq == std::string::npos) return;
    const auto kind = word.substr(0, eq);
    auto arg        = word.substr(eq + 1);
    std::string moves;
    if (const auto at = arg.find('@'); at != std::string::npos) {
        moves = arg.substr(at + 1);
        arg.resize(at);
    }
    std::string path;
    for (const auto& b : app_.books_) {
        const auto file = fs::path(b.path);
        if (polyglot(b) && (b.name == arg || file.filename().string() == arg || file.stem().string() == arg))
            path = b.path;
    }
    if (path.empty()) return;
    std::vector<chess::Move> line;
    chess::Board board;
    for (std::size_t from = 0; from < moves.size();) {
        auto to = moves.find(',', from);
        if (to == std::string::npos) to = moves.size();
        const auto san   = moves.substr(from, to - from);
        from             = to + 1;
        chess::Move move = chess::Move::NO_MOVE;
        try {
            move = chess::uci::parseSan(board, san);
        } catch (const std::exception&) {
        }
        if (move == chess::Move::NO_MOVE) break;
        line.push_back(move);
        board.makeMove(move);
    }
    open(path, std::move(line));
    auto& e = editOf(path);
    if (kind == "books-edit-prune") e.sheet = Edit::Sheet::Prune;
    if (kind == "books-edit-merge") e.sheet = Edit::Sheet::Merge;
}

}  // namespace fcg
