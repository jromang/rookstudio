// Games merged into the Board's game and two games compared (#189, mockup M24, board "Merge", points 13 and 14).
//
// Merge: Ctrl+K "Merge a game…" on the study Board puts a sheet in place of the moves: the recent games (Ctrl+Tab's)
// and the clipboard to choose from, what the merge adds in blue in a preview of the notation, a summary under it and
// the box that cuts each variation ten plies after its departure; Enter merges in one undo step, Escape goes back. In
// the Databases list, Ctrl+K "Merge into the Board's game" takes the chosen games (the first opened as the base when
// the Board has none). More than 50 games are read and merged in the background, their progress shown.
//
// Compare: Ctrl+K "Compare with…" offers the recent games, the game chosen in the list and the clipboard; the Moves
// tab then shows the two games side by side, aligned move by move, the moves that differ in orange, a banner saying
// where they part and meet again. The Board keeps showing A (R11); a click on a move of B shows its position, "B" in
// the board's banner. ← → follow the column chosen, F3 and Shift+F3 the differences.

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/background.hpp>
#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>
#include <study/merge_games.hpp>
#include <study/nags.hpp>
#include <study/pgn_reader.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr std::size_t BIG_MERGE       = 50;  // more games merge in the background
constexpr std::size_t MERGE_CUT       = 10;  // the box's plies after the departure
constexpr std::size_t CLIPBOARD_GAMES = 10000;

// The orange of the moves that differ, on its tint (#9a4a06 on #fdf0e1 in the light theme).
ImU32 differText() {
    return ui::currentTheme() == ui::Theme::Light ? IM_COL32(0x9a, 0x4a, 0x06, 255) : IM_COL32(240, 172, 104, 255);
}
ImU32 differTint() {
    return ui::currentTheme() == ui::Theme::Light ? IM_COL32(0xfd, 0xf0, 0xe1, 255) : IM_COL32(72, 50, 28, 255);
}
ImU32 tintOf(ImU32 colour, int alpha) { return (colour & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha) << 24); }

bool boardHasGameNow(const BoardPage& b) { return !b.tree.main.moves.empty() || !b.tree.variations.empty(); }

// The games of a PGN text: those with moves, up to CLIPBOARD_GAMES (Game: App::OtherGame).
template <typename Game>
std::vector<Game> pgnGames(std::string_view text) {
    std::vector<Game> out;
    while (!text.empty() && out.size() < CLIPBOARD_GAMES) {
        const auto r = study::readPgnGame(text);
        if (!r.tree || r.end == 0) break;
        if (!r.tree->main.moves.empty()) {
            Game g;
            g.tree     = *r.tree;
            g.chess960 = r.chess960;
            g.title    = mergeName(g.tree.main, trf("The clipboard, game {}", out.size() + 1));
            g.where    = TR("The clipboard");
            out.push_back(std::move(g));
        }
        text.remove_prefix(std::min(r.end, text.size()));
    }
    return out;
}

// --- The merge's preview ---

int rootFrom(const GameTree& tree, int line) {
    int from = 0;
    for (int l = line; l >= 0 && l < static_cast<int>(tree.variations.size());
         l     = tree.variations[static_cast<std::size_t>(l)].parent)
        from = tree.variations[static_cast<std::size_t>(l)].from;
    return from;
}

// What the merge adds, in blue in the notation's own look: the game's moves up to a little past the last change,
// each new line at its place (its first ten plies, "…", its last move and the game named), the comments a copy joins;
// the lines the game had already muted and short.
std::vector<NotationItem> mergePreviewItems(const study::MergeResult& r, bool chess960) {
    const auto& t      = r.tree;
    const auto n_lines = t.variations.size();
    std::vector<bool> fresh(n_lines, false), holds(n_lines, false);
    for (std::size_t v = r.base_lines; v < n_lines; ++v) {
        fresh[v] = true;
        for (int p = t.variations[v].parent; p >= 0; p = t.variations[static_cast<std::size_t>(p)].parent)
            holds[static_cast<std::size_t>(p)] = true;
    }
    std::vector<std::pair<int, int>> extended = r.extended;
    const auto extendedFrom                   = [&](int line) {
        for (const auto& [l, before] : extended)
            if (l == line) return before;
        return -1;
    };
    for (const auto& [line, before] : extended)
        for (int p = line; p >= 0; p = t.variations[static_cast<std::size_t>(p)].parent)
            holds[static_cast<std::size_t>(p)] = true;
    const auto noted = [&](int line, int ply) {
        return std::binary_search(r.noted.begin(), r.noted.end(), std::pair<int, int>{line, ply});
    };
    for (const auto& [line, ply] : r.noted)
        for (int p = line; p >= 0; p = t.variations[static_cast<std::size_t>(p)].parent)
            holds[static_cast<std::size_t>(p)] = true;
    // The game's moves shown up to a little past the last change.
    int last = 0;
    for (std::size_t v = 0; v < n_lines; ++v)
        if (fresh[v] || holds[v]) last = std::max(last, rootFrom(t, static_cast<int>(v)) + 1);
    for (const auto& [line, ply] : r.noted) last = std::max(last, line < 0 ? ply : rootFrom(t, line) + 1);
    if (extendedFrom(-1) >= 0) last = static_cast<int>(t.main.moves.size());
    const int main_shown = std::min(static_cast<int>(t.main.moves.size()), std::max(last + 4, 8));

    std::vector<NotationItem> items;
    const auto text = [&](std::string s, ImU32 colour, float indent, bool bold = false) {
        NotationItem it;
        it.kind   = NotationItem::Kind::Text;
        it.text   = std::move(s);
        it.colour = colour;
        it.indent = indent;
        it.bold   = bold;
        items.push_back(std::move(it));
    };
    const auto words = [&](const std::string& s, ImU32 colour, float indent, bool bold = false) {
        std::size_t at = 0;
        while (at < s.size()) {
            const auto end = s.find(' ', at);
            const auto w   = s.substr(at, end == std::string::npos ? std::string::npos : end - at);
            if (!w.empty()) text(w, colour, indent, bold);
            if (end == std::string::npos) break;
            at = end + 1;
        }
    };
    const auto cut = [&] {
        if (!items.empty() && items.back().kind == NotationItem::Kind::Break)
            return;  // one line end, not an empty line
        NotationItem b;
        b.kind = NotationItem::Kind::Break;
        items.push_back(std::move(b));
    };
    const char* ui_lang = i18n::languageCode();
    // Each line from the position it starts at, its parent's board handed down.
    const std::function<void(int, int, chess::Board)> emit = [&](int line, int depth, chess::Board board) {
        const auto& moves  = line < 0 ? t.main.moves : t.variations[static_cast<std::size_t>(line)].moves;
        const int start    = line < 0 ? 0 : t.variations[static_cast<std::size_t>(line)].from;
        const bool is_new  = line >= 0 && fresh[static_cast<std::size_t>(line)];
        const ImU32 colour = line < 0 ? 0 : is_new ? ui::ACCENT : ui::MUTED;
        const float indent = px(18) * static_cast<float>(depth);
        const int length   = static_cast<int>(moves.size());
        // The moves shown: the game's up to main_shown; a line's first ones, up to a little past what is new in it.
        int upto = length;
        if (line >= 0) {
            int need = 0;
            for (std::size_t v = 0; v < n_lines; ++v) {
                const auto& c = t.variations[v];
                if (c.parent == line && (fresh[v] || holds[v])) need = std::max(need, c.from - start + 1);
            }
            for (const auto& [l, ply] : r.noted)
                if (l == line) need = std::max(need, ply - start);
            if (extendedFrom(line) >= 0) need = length;
            const int head = is_new ? static_cast<int>(MERGE_CUT) : holds[static_cast<std::size_t>(line)] ? 2 : 1;
            upto           = std::min(length, std::max(head, need + 2));
            if (upto >= length - 1) upto = length;
        } else {
            upto = main_shown;
        }
        const int ext_from = extendedFrom(line);
        bool number_due    = true;
        for (int i = 0; i < length; ++i) {
            const int ply = start + i + 1;
            const auto& m = moves[static_cast<std::size_t>(i)];
            if (line < 0 && i >= upto) {
                text("…", ui::MUTED, indent);
                break;
            }
            if (line >= 0 && i >= upto && i < length - 1) {
                if (i == upto) text("…", colour, indent);
                playMove(board, m.move);
                number_due = true;
                continue;
            }
            const bool white        = board.sideToMove() == chess::Color::WHITE;
            const ImU32 move_colour = ext_from >= 0 && ply > ext_from ? ui::ACCENT : colour;
            if (white || number_due) {
                NotationItem num;
                num.kind   = NotationItem::Kind::Number;
                num.text   = fmt::format("{}{}", board.fullMoveNumber(), white ? "." : "…");
                num.colour = move_colour;
                num.indent = indent;
                items.push_back(std::move(num));
            }
            number_due = false;
            NotationItem mv;
            mv.kind = NotationItem::Kind::Move;
            mv.text = localSan(m.san);
            for (const auto nag : m.notes.nags)
                if (study::nagJudgesMove(nag)) mv.text += nagText(nag);  // the move's judgement on it, the others after
            mv.colour = move_colour;
            mv.indent = indent;
            items.push_back(std::move(mv));
            for (const auto nag : m.notes.nags)
                if (!study::nagJudgesMove(nag)) text(nagText(nag), move_colour, indent);
            // A copy's comments joined, in blue; a new line's last comment, the game named, in bold.
            const auto said = study::shownText(m.notes.after, m.notes.after_langs, ui_lang);
            if (noted(line, ply) && !said.empty()) {
                words(said, ui::ACCENT, indent);
                number_due = true;
            } else if ((is_new || (ext_from >= 0 && ply > ext_from)) && i == length - 1 && !said.empty()) {
                words(said, ui::ACCENT, indent, true);
            }
            // The lines that replace the next move, each on a line of its own.
            for (std::size_t v = 0; v < n_lines; ++v) {
                const auto& c = t.variations[v];
                if (c.parent != line || c.from != ply - 1) continue;
                const ImU32 open = fresh[v] ? ui::ACCENT : ui::MUTED;
                cut();
                text("(", open, indent + px(18));
                emit(static_cast<int>(v), depth + 1, board);
                text(")", open, indent + px(18));
                items.back().glue = true;
                cut();
                number_due = true;
            }
            playMove(board, m.move);
        }
    };
    if (noted(-1, 0)) {
        words(study::shownText(t.main.pre_comment, t.main.pre_langs, ui_lang), ui::ACCENT, 0);
        cut();
    }
    emit(-1, 0, boardAt(t.main, chess960, 0));
    return items;
}

// A move of one column of the comparison: its SAN, orange on its tint where the games differ, framed when the board
// shows it, a blue dot where this side has notes the other lacks.
bool halfMove(const char* id, const std::string& san, bool differ, bool current, bool dot, float width, bool& hovered) {
    const ImVec2 size(std::max(width, px(20)), ImGui::GetTextLineHeight() + px(4));
    const ImVec2 p     = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, size);
    hovered            = ImGui::IsItemHovered();
    auto* dl           = ImGui::GetWindowDrawList();
    const ImVec2 q(p.x + size.x, p.y + size.y);
    if (current) {
        dl->AddRectFilled(p, q, tintOf(ui::ACCENT, 60), px(4));
        dl->AddRect(p, q, ui::ACCENT, px(4));
    } else if (differ) {
        dl->AddRectFilled(p, q, differTint(), px(4));
    } else if (hovered) {
        dl->AddRectFilled(p, q, ImGui::GetColorU32(ImGuiCol_FrameBgHovered), px(4));
    }
    dl->AddText(ImVec2(p.x + px(10), p.y + px(2)), differ ? differText() : ImGui::GetColorU32(ImGuiCol_Text),
                san.c_str());
    if (dot) dl->AddCircleFilled(ImVec2(p.x + px(5), p.y + size.y * 0.5f), px(2.5f), ui::ACCENT);
    return clicked;
}

// A list of games to choose from, in the page: the row chosen framed, ↑ ↓ through it, a click choosing a row. The row
// clicked or chosen with Enter, else -1.
template <typename Rows>
int gameRows(const Rows& rows, int& row, bool enter_picks) {
    int picked = -1;
    if (keyboard::plain() && !rows.empty()) {
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) row = std::min(row + 1, static_cast<int>(rows.size()) - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) row = std::max(row - 1, 0);
        if (enter_picks && keyboard::enterPressed()) picked = row;
    }
    for (std::size_t i = 0; i < rows.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        const auto label =
            rows[i].where.empty() ? rows[i].label : fmt::format("{}  ·  {}", rows[i].label, rows[i].where);
        if (ImGui::Selectable(label.c_str(), row == static_cast<int>(i))) {
            row    = static_cast<int>(i);
            picked = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    return picked;
}

// The games of a merge: given, or read from a database (in the background for many).
template <typename Games>
std::vector<GameTree> treesOf(const Games& games) {
    std::vector<GameTree> out;
    out.reserve(games.size());
    for (const auto& g : games) out.push_back(g.tree);
    return out;
}

template <typename Found>
Found mergeBoth(const GameTree& base, const std::vector<GameTree>& trees, std::vector<std::string> names,
                const std::vector<std::string>& annotators, const std::atomic<bool>* cancel,
                std::atomic<std::size_t>* done) {
    Found f;
    study::MergeOptions options;
    options.annotators = annotators;
    options.cancel     = cancel;
    f.whole            = study::mergeGames(base, trees, options);
    options.cut        = MERGE_CUT;
    options.done       = done;
    f.cut              = study::mergeGames(base, trees, options);
    f.names            = std::move(names);
    return f;
}

}  // namespace

// --- The games offered ---

std::vector<App::GameRow> App::otherGameRows(bool chosen_one) {
    std::vector<GameRow> rows;
    for (const auto& r : recent_games_) {
        if (!standardRules(r.variant)) continue;  // a variant's game is merged with none (#215)
        OtherGame g;
        g.title    = r.title;
        g.where    = r.where;
        g.tree     = r.tree;
        g.chess960 = r.chess960;
        g.origin   = r.origin;
        if (r.origin) {
            g.database = r.origin->name;
            g.id       = r.origin->id;
        }
        g.recent = true;
        rows.push_back({r.title, r.where, {std::move(g)}});
    }
    // The game chosen in the Databases list, when one is.
    if (chosen_one && db_chosen_.size() == 1) {
        auto& s = shelf();
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].folder != db_chosen_of_) continue;
            const auto db = s.open(i);
            if (!db) break;
            const auto snap = db->snapshot();
            const auto id   = db_chosen_.front();
            if (id >= snap->games()) break;
            const auto chosen_game = snap->game(id);
            if (study::lichessVariant(chosen_game.variant)) break;  // a variant's game is merged with none (#215)
            const auto read = study::readPgnGame(study::importedPgn(chosen_game));
            if (!read.tree) break;
            OtherGame g;
            g.title    = trf("{}, game {}", s.entries()[i].name, ui::exactCount(id + 1));
            g.where    = TR("chosen in the list");
            g.tree     = *read.tree;
            g.chess960 = read.chess960;
            BoardOrigin origin;
            origin.folder = s.entries()[i].folder;
            origin.name   = s.entries()[i].name;
            origin.linked = s.entries()[i].source.has_value();
            origin.id     = id;
            g.origin      = std::move(origin);
            g.database    = s.entries()[i].name;
            g.id          = id;
            rows.push_back({mergeName(g.tree.main, g.title), g.where, {std::move(g)}});
            break;
        }
    }
    // The clipboard, when it holds a PGN: one game or several.
    char* clip             = SDL_GetClipboardText();
    const std::string text = clip ? clip : "";
    SDL_free(clip);
    if (auto games = pgnGames<OtherGame>(text); !games.empty()) {
        const auto n = games.size();
        rows.push_back({trn("The clipboard: {} game", "The clipboard: {} games", n, ui::exactCount(n)),
                        n == 1 ? games.front().title : std::string(), std::move(games)});
    }
    return rows;
}

// --- Merge ---

void App::openBoardMerge(std::vector<OtherGame> games, std::string said) {
    if (variantRefuses(VariantOff::Other)) return;  // a variant's game (#215)
    // Fair play (R17): nothing of other games during a game of the user's in progress.
    if (gameLocked()) {
        boardToast(TR("Not during your game on Lichess: merging waits for its end"));
        return;
    }
    MergeSheet m;
    m.serial = board_game_serial_;
    m.cut    = merge_cut_;
    m.said   = std::move(said);
    if (games.empty())
        m.rows = otherGameRows(false);
    else
        m.games = std::move(games);
    if (!m.rows.empty()) m.games = m.rows.front().games;
    merge_ = std::move(m);
    merge_found_.reset();
    merge_job_.drop();
    closeCompare();
    board_.merge_open   = true;
    board_.clean_open   = false;
    board_.earlier_open = false;
    board_.game_tab     = 0;
    board_side_tab_     = 0;
    page_               = Page::Board;
}

void App::closeBoardMerge() {
    merge_job_.drop();
    merge_.reset();
    merge_found_.reset();
    board_.merge_open = false;
}

void App::drawBoardMerge() {
    const ui::TopicRegion topic(guide::topics::MergeCompare);
    auto& b = board_;
    if (!merge_ || merge_->serial != board_game_serial_) {
        closeBoardMerge();
        return;
    }
    if (gameLocked()) {
        closeBoardMerge();
        boardToast(TR("Not during your game on Lichess: merging waits for its end"));
        return;
    }
    auto& m = *merge_;
    ImGui::TextUnformatted(TR("Merge games into this one"));
    const char* hint = TR("in place of the moves · nothing changes before Enter · Escape goes back");
    ui::sameLineOrWrap(std::min(ImGui::CalcTextSize(hint).x, ImGui::GetContentRegionAvail().x * 0.6f));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", hint);
    ImGui::PopTextWrapPos();
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);

    // From the Board: the games to choose from.
    if (!m.rows.empty()) {
        ImGui::TextDisabled("%s", TR("The game to merge: a recent one (Ctrl+Tab's), or the clipboard's · ↑ ↓"));
        const int was = m.row;
        ImGui::BeginChild(
            "##merge_rows",
            ImVec2(0,
                   std::min(static_cast<float>(m.rows.size()), 5.0f) * ImGui::GetTextLineHeightWithSpacing() + px(8)),
            ImGuiChildFlags_Borders);
        (void)gameRows(m.rows, m.row, false);
        ImGui::EndChild();
        if (m.row != was) m.games = m.rows[static_cast<std::size_t>(m.row)].games;
    } else if (m.games.empty() && m.ids.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(
            TR("No other game to merge: open one (it joins the recent games, Ctrl+Tab), copy a "
               "PGN, or choose games in the Databases list and use Ctrl+K “Merge into the "
               "Board's game”."));
        ImGui::PopTextWrapPos();
        if (ImGui::Button(fmt::format("{} · {}", TR("Back"), TR("Esc")).c_str()) || escape) closeBoardMerge();
        return;
    }
    if (!m.said.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", m.said.c_str());
        ImGui::PopTextWrapPos();
    }

    // The merge, whole and cut: at once for a few games, in the background for many.
    const std::size_t count = m.ids.empty() ? m.games.size() : m.ids.size();
    const auto key          = fmt::format("{}|{}|{}|{}|{}", m.row, b.changes.count, b.undo.size(), board_game_serial_,
                                          b.tree.main.moves.size() + b.tree.variations.size());
    if (key != m.key) {
        m.key = key;
        merge_found_.reset();
        merge_job_.drop();
        std::vector<std::string> databases, names;
        std::vector<std::optional<uint32_t>> ids;
        for (const auto& g : m.games) {
            databases.push_back(g.database);
            ids.push_back(g.id);
            names.push_back(mergeName(g.tree.main, g.title));
        }
        if (count <= BIG_MERGE && m.ids.empty()) {
            const auto trees = treesOf(m.games);
            merge_found_ = mergeBoth<MergeFound>(b.tree, trees, std::move(names),
                                                 copyAnnotators(b.tree.main, trees, databases, ids), nullptr, nullptr);
        } else {
            // Read (a database's games) and merged in the background.
            auto& state =
                merge_job_.start([base = b.tree, games = m.games, snapshot = m.snapshot, chosen = m.ids,
                                  database = m.database, copy_words = std::string(TR("Copy {}")),
                                  game_words = std::string(TR("{}, game {}"))](TaskState<MergeProgress>& job) {
                    study::enterBackground();
                    std::vector<GameTree> trees;
                    std::vector<std::string> names, databases;
                    std::vector<std::optional<uint32_t>> numbers;
                    for (const auto& g : games) {
                        trees.push_back(g.tree);
                        names.push_back(mergeName(g.tree.main, g.title));
                        databases.push_back(g.database);
                        numbers.push_back(g.id);
                    }
                    MergeFound f;
                    try {
                        for (const auto id : chosen) {
                            if (job.cancel) break;
                            const auto stored = snapshot->game(id);
                            if (study::lichessVariant(stored.variant)) continue;  // #215
                            const auto read = study::readPgnGame(study::importedPgn(stored));
                            if (!read.tree) continue;
                            trees.push_back(*read.tree);
                            names.push_back(mergeName(read.tree->main, fmt::format(fmt::runtime(game_words), database,
                                                                                   ui::exactCount(id + 1))));
                            databases.push_back(database);
                            numbers.push_back(id);
                        }
                    } catch (const std::exception& e) {
                        f.error = e.what();
                        return f;
                    }
                    // A copy's annotator: its tag, its database and number, else "Copy N".
                    std::vector<std::string> annotators(trees.size());
                    int copies = 1;
                    for (std::size_t i = 0; i < trees.size(); ++i) {
                        if (!study::isCopyOf(base.main, trees[i].main)) continue;
                        ++copies;
                        const auto tag = trees[i].main.header("Annotator");
                        annotators[i]  = !tag.empty() && tag != "?" ? tag
                                         : numbers[i] && !databases[i].empty()
                                             ? fmt::format("{} #{}", databases[i], ui::exactCount(*numbers[i] + 1))
                                             : fmt::format(fmt::runtime(copy_words), copies);
                    }
                    return mergeBoth<MergeFound>(base, trees, std::move(names), annotators, &job.cancel, &job.done);
                });
            state.total = count;
        }
    }
    if (merge_job_.ready()) {
        try {
            merge_found_ = merge_job_.take();
        } catch (const std::exception& e) {
            merge_found_        = MergeFound{};
            merge_found_->error = e.what();
        }
    }
    if (!merge_found_) {
        const auto& st   = merge_job_.state();
        const auto total = std::max<std::size_t>(st.total, 1);
        ImGui::ProgressBar(static_cast<float>(std::min(st.done.load(), total)) / static_cast<float>(total),
                           ImVec2(px(260), 0),
                           trn("{} game of {} merged", "{} games of {} merged", st.done.load(),
                               ui::exactCount(st.done.load()), ui::exactCount(total))
                               .c_str());
        ImGui::TextDisabled("%s", TR("Merging in the background… Escape cancels."));
        if (escape) closeBoardMerge();
        return;
    }
    const auto& found = *merge_found_;
    if (!found.error.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s",
                           trf("The games could not be read: {}.", found.error).c_str());
        if (ImGui::Button(fmt::format("{} · {}", TR("Back"), TR("Esc")).c_str()) || escape) closeBoardMerge();
        return;
    }
    const auto& r = m.cut ? found.cut : found.whole;

    // The preview: what is added, in blue.
    ImGui::TextDisabled("%s", TR("What is added, in blue:"));
    const float avail_y = ImGui::GetContentRegionAvail().y;
    ImGui::BeginChild("##merge_preview", ImVec2(0, std::max(px(120), avail_y * 0.45f)), ImGuiChildFlags_Borders);
    (void)drawNotation("##merge_notation", mergePreviewItems(r, b.chess960), ImGui::GetContentRegionAvail().x, nullptr);
    ImGui::EndChild();

    // The summary, the buttons and the box (mockup: under the preview, on a blue tint).
    {
        const ui::Tinted tint("merge_summary", ui::ACCENT);
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(mergeHeadline(r).c_str());
        ImGui::PopTextWrapPos();
        // The buttons and the box first, in sight in a short column; what became of each game under them.
        const bool can = r.any();
        const bool go  = ui::primaryButton(fmt::format("{} · {}", TR("Merge"), TR("Enter")).c_str(), can) ||
                         (can && !ImGui::GetIO().WantTextInput && keyboard::enterPressed());
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", TR("Each game becomes a variation where it leaves the line, its players at its "
                                       "end; two copies of one game keep the notes of both. Other programs call it "
                                       "merging or joining games."));
        ImGui::SameLine();
        const bool back = ImGui::Button(TR("Esc"));
        const auto box  = trn("each variation cut {} plies after the departure ({} move added)",
                              "each variation cut {} plies after the departure ({} moves added)", found.cut.moves,
                              MERGE_CUT, ui::exactCount(found.cut.moves));
        // The box, its words wrapped beside it, a click on them ticking it too.
        ui::sameLineOrWrap(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x +
                           std::min(ImGui::CalcTextSize(box.c_str()).x, px(220)));
        ImGui::BeginGroup();
        bool tick = ImGui::Checkbox("##merge_cut", &m.cut);
        ImGui::SameLine(0, ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::AlignTextToFramePadding();
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(box.c_str());
        ImGui::PopTextWrapPos();
        if (ImGui::IsItemClicked()) {
            m.cut = !m.cut;
            tick  = true;
        }
        ImGui::EndGroup();
        if (tick) merge_cut_ = m.cut;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Unticked, the games are merged whole. Ticked, each keeps its first ten plies "
                                       "after it leaves the line, “…” before its players."));
        ImGui::PushTextWrapPos();
        const std::size_t lines = std::min<std::size_t>(r.games.size(), 6);
        for (std::size_t i = 0; i < lines; ++i)
            ImGui::TextDisabled("%s", mergeGameLine(r, i, b.chess960, found.names).c_str());
        if (r.games.size() > lines)
            ImGui::TextDisabled("%s", trn("And {} more game.", "And {} more games.", r.games.size() - lines,
                                          ui::exactCount(r.games.size() - lines))
                                          .c_str());
        if (r.cancelled) ImGui::TextDisabled("%s", TR("Cancelled: the games merged so far only."));
        ImGui::TextDisabled("%s", TR("Everything is undone with Ctrl+Z; the game is written to its database only with "
                                     "Ctrl+S, as always."));
        ImGui::PopTextWrapPos();
        if (go && can) {
            auto before = boardSnapshot();
            b.tree      = r.tree;
            boardChanged(std::move(before));
            b.game          = lineOf(b.tree, b.line);
            b.ply           = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
            const auto done = mergeDone(r);
            closeBoardMerge();
            boardToast(trf("Merged: {} · Ctrl+Z takes it all back", done));
            return;
        }
        if (back || escape) {
            closeBoardMerge();
            return;
        }
    }
}

void App::mergeChosenGames(std::size_t index, const std::vector<study::GameId>& chosen) {
    auto& s = shelf();
    if (index >= s.entries().size() || chosen.empty()) return;
    if (gameLocked()) {
        db_notice_    = TR("Not during your game on Lichess: merging waits for its end");
        db_notice_at_ = ImGui::GetTime();
        return;
    }
    const auto db = s.open(index);
    if (!db) return;
    const auto entry = s.entries()[index];
    const auto snap  = db->snapshot();
    std::vector<study::GameId> ids;
    for (const auto id : chosen)
        if (id < snap->games() && !(board_origin_ && board_origin_->folder == entry.folder && board_origin_->id == id))
            ids.push_back(id);  // the Board's game itself left out
    if (ids.empty()) return;
    std::string said;
    if (!boardHasGameNow(board_)) {
        // No game on the Board: the first chosen opens as the base, the others merge into it.
        const auto first = ids.front();
        ids.erase(ids.begin());
        const auto title = trf("{}, game {}", entry.name, ui::exactCount(first + 1));
        readOnBoard(study::importedPgn(snap->game(first)), title);
        BoardOrigin origin;
        origin.folder = entry.folder;
        origin.name   = entry.name;
        origin.linked = entry.source.has_value();
        origin.id     = first;
        board_origin_ = std::move(origin);
        page_         = Page::Board;
        said          = trf("The Board had no game: {} is opened as the base, the others merge into it.", title);
        if (ids.empty()) {
            boardToast(said);
            return;
        }
    }
    std::vector<OtherGame> games;
    if (ids.size() <= BIG_MERGE) {
        for (const auto id : ids) {
            const auto stored = snap->game(id);
            if (study::lichessVariant(stored.variant)) continue;  // a variant's game is merged with none (#215)
            const auto read = study::readPgnGame(study::importedPgn(stored));
            if (!read.tree) continue;
            OtherGame g;
            g.title    = trf("{}, game {}", entry.name, ui::exactCount(id + 1));
            g.where    = entry.name;
            g.tree     = *read.tree;
            g.chess960 = read.chess960;
            g.database = entry.name;
            g.id       = id;
            games.push_back(std::move(g));
        }
        if (games.empty()) return;
        openBoardMerge(std::move(games), said);
    } else {
        // Many: read in the background with the merge.
        openBoardMerge({OtherGame{}}, said);
        if (!merge_) return;
        merge_->games.clear();
        merge_->snapshot = snap;
        merge_->ids      = std::move(ids);
        merge_->database = entry.name;
    }
}

// --- Compare ---

bool App::compareShowsB() const {
    return compare_ && board_.compare_open && compare_->column == 1 && board_.preview && !board_.preview->hover;
}

bool App::boardSheetTakesArrows() const {
    const auto& b = board_;
    if (!chessBoard() || b.game_tab != 0) return false;
    if (b.merge_open && merge_ && !merge_->rows.empty()) return true;  // ↑ ↓ through the games offered
    if (b.compare_open && compare_pick_) return true;
    return b.compare_open && compare_ && compare_->column == 1;
}

void App::openComparePick() {
    if (gameLocked()) {
        boardToast(TR("Not during your game on Lichess: the comparison waits for its end"));
        return;
    }
    closeBoardMerge();
    closeCompare();
    ComparePick p;
    p.rows              = otherGameRows(true);
    p.serial            = board_game_serial_;
    compare_pick_       = std::move(p);
    board_.compare_open = true;
    board_.clean_open   = false;
    board_.earlier_open = false;
    board_.game_tab     = 0;
    board_side_tab_     = 0;
    page_               = Page::Board;
}

void App::openCompare(OtherGame other) {
    auto& b = board_;
    if (variantRefuses(VariantOff::Other)) return;  // a variant's game (#215)
    if (gameLocked()) {
        boardToast(TR("Not during your game on Lichess: the comparison waits for its end"));
        return;
    }
    if (!study::sameStart(b.tree.main, other.tree.main)) {
        boardToast(TR("The two games start from different positions: nothing to compare move by move."));
        return;
    }
    closeBoardMerge();
    compare_pick_.reset();
    CompareView c;
    c.b      = std::move(other);
    c.serial = board_game_serial_;
    compare_ = std::move(c);
    // A on its main line: the comparison is of the two games' moves.
    if (b.line != -1) {
        b.ply  = branchPly(b.tree, b.line, b.ply);
        b.line = -1;
        b.game = lineOf(b.tree, -1);
    }
    b.preview.reset();
    b.compare_open  = true;
    b.clean_open    = false;
    b.earlier_open  = false;
    b.game_tab      = 0;
    board_side_tab_ = 0;
    page_           = Page::Board;
}

void App::closeCompare() {
    if (compareShowsB()) board_.preview.reset();
    compare_.reset();
    compare_pick_.reset();
    board_.compare_open = false;
}

void App::compareChosenGame(std::size_t index, const std::vector<study::GameId>& chosen) {
    auto& s = shelf();
    if (index >= s.entries().size()) return;
    const auto notice = [&](std::string text) {
        db_notice_    = std::move(text);
        db_notice_at_ = ImGui::GetTime();
    };
    if (chosen.size() != 1) {
        notice(TR("Choose one game to compare with the Board's game."));
        return;
    }
    if (!boardHasGameNow(board_)) {
        notice(TR("Open a game on the Board first: the chosen game is compared with it."));
        return;
    }
    if (gameLocked()) {
        notice(TR("Not during your game on Lichess: the comparison waits for its end"));
        return;
    }
    const auto db = s.open(index);
    if (!db) return;
    const auto snap = db->snapshot();
    const auto id   = chosen.front();
    if (id >= snap->games()) return;
    const auto stored = snap->game(id);
    if (study::lichessVariant(stored.variant)) return;  // a variant's game is compared with none (#215)
    const auto read = study::readPgnGame(study::importedPgn(stored));
    if (!read.tree) return;
    const auto& entry = s.entries()[index];
    OtherGame g;
    g.title    = trf("{}, game {}", entry.name, ui::exactCount(id + 1));
    g.where    = entry.name;
    g.tree     = *read.tree;
    g.chess960 = read.chess960;
    BoardOrigin origin;
    origin.folder = entry.folder;
    origin.name   = entry.name;
    origin.linked = entry.source.has_value();
    origin.id     = id;
    g.origin      = std::move(origin);
    g.database    = entry.name;
    g.id          = id;
    openCompare(std::move(g));
}

void App::drawComparePick() {
    const ui::TopicRegion topic(guide::topics::MergeCompare);
    auto& p = *compare_pick_;
    ImGui::TextUnformatted(TR("Compare with…"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("a recent game, the one chosen in the list, or a copied one · ↑ ↓ Enter · Escape"));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The two games side by side, aligned move by move. Other programs call it comparing "
                                   "games."));
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    if (p.rows.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(
            TR("No other game to compare with: open one (it joins the recent games, Ctrl+Tab), "
               "choose one in the Databases list, or copy a PGN."));
        ImGui::PopTextWrapPos();
    }
    const int picked = gameRows(p.rows, p.row, true);
    if (ImGui::Button(fmt::format("{} · {}", TR("Back"), TR("Esc")).c_str()) || escape) {
        closeCompare();
        return;
    }
    if (picked >= 0 && !p.rows[static_cast<std::size_t>(picked)].games.empty())
        openCompare(p.rows[static_cast<std::size_t>(picked)].games.front());
}

void App::compareSwap() {
    if (!compare_) return;
    auto& b = board_;
    // A as it is now, to be B after.
    OtherGame a;
    a.title    = b.title.empty() ? std::string(TR("The game on the board")) : b.title;
    a.where    = board_origin_ ? board_origin_->name : b.pgn ? b.pgn->name : std::string();
    a.tree     = b.tree;
    a.chess960 = b.chess960;
    a.origin   = board_origin_;
    if (board_origin_) {
        a.database = board_origin_->name;
        a.id       = board_origin_->id;
    }
    a.recent     = true;
    auto other   = std::move(compare_->b);
    const int ap = b.ply;
    const int bp = compare_->b_ply;
    if (b.preview) b.preview.reset();
    // B on the board: from the recent games when it is one of them, as it was left there; A goes to them.
    std::optional<std::size_t> at;
    if (other.recent)
        for (std::size_t i = 0; i < recent_games_.size(); ++i) {
            const auto& r = recent_games_[i];
            if (r.title == other.title && r.tree.main.moves.size() == other.tree.main.moves.size() &&
                r.tree.variations.size() == other.tree.variations.size()) {
                at = i;
                break;
            }
        }
    if (at) {
        restoreRecentGame(*at);
    } else {
        openOnBoard(other.tree.main, 0, other.chess960, other.title, false, other.variant);
        b.tree        = other.tree;
        b.game        = lineOf(b.tree, -1);
        board_origin_ = other.origin;
    }
    b.line = -1;
    b.game = lineOf(b.tree, -1);
    b.ply  = std::clamp(bp, 0, static_cast<int>(b.game.moves.size()));
    // The comparison goes on, the other way round.
    CompareView c;
    c.b            = std::move(a);
    c.b_ply        = ap;
    c.serial       = board_game_serial_;
    compare_       = std::move(c);
    b.compare_open = true;
    boardToast(TR("A and B swapped: B is the Board's game now, A among the recent games"));
}

void App::drawBoardCompare() {
    if (compare_pick_) {
        if (compare_pick_->serial != board_game_serial_) {
            closeCompare();
            return;
        }
        drawComparePick();
        return;
    }
    const ui::TopicRegion topic(guide::topics::MergeCompare);
    auto& b = board_;
    if (!compare_ || compare_->serial != board_game_serial_) {
        closeCompare();
        return;
    }
    if (gameLocked()) {
        closeCompare();
        boardToast(TR("Not during your game on Lichess: the comparison waits for its end"));
        return;
    }
    auto& c         = *compare_;
    const auto& a   = b.tree.main;
    const auto& bg  = c.b.tree.main;
    const bool c960 = b.chess960;
    const auto ckey =
        fmt::format("{}|{}|{}|{}", a.moves.size(), b.changes.count, b.undo.size(), b.tree.variations.size());
    if (ckey != c.cmp_key) {
        // The first time, the move shown brought into sight, else where they part.
        if (c.cmp_key.empty()) c.scroll_to = -2;
        c.cmp_key = ckey;
        c.cmp     = compareGames(b.tree, c.b.tree, c960);
        c.stops   = differenceStops(c.cmp);
        if (c.scroll_to == -2)
            c.scroll_to = c.column == 1 ? c.b_ply : b.ply > 0 ? b.ply : static_cast<int>(c.cmp.parting.value_or(0));
    }
    const bool showing_b = c.column == 1;
    const auto& cmp      = c.cmp;
    const bool free_keys = keyboard::available() && !ImGui::GetIO().KeyCtrl && !ImGui::GetIO().KeyAlt;
    // A on its main line while B is shown.
    if (c.column == 1 && b.line != -1) {
        b.ply  = branchPly(b.tree, b.line, b.ply);
        b.line = -1;
        b.game = lineOf(b.tree, -1);
    }
    // ← → in B's column; F3 and Shift+F3 to the differences.
    if (free_keys && c.column == 1) {
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) c.b_ply = std::max(0, c.b_ply - 1), c.scroll_to = c.b_ply;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
            c.b_ply = std::min(static_cast<int>(cmp.b_plies), c.b_ply + 1), c.scroll_to = c.b_ply;
        if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) c.b_ply = 0, c.scroll_to = 0;
        if (ImGui::IsKeyPressed(ImGuiKey_End, false)) c.b_ply = static_cast<int>(cmp.b_plies), c.scroll_to = c.b_ply;
    }
    const bool next = keys::pressed("next_difference"), previous = keys::pressed("previous_difference");
    if (next || previous) {
        const auto from = static_cast<std::size_t>(c.column == 1 ? c.b_ply : (b.line == -1 ? b.ply : 0));
        if (const auto to = nextDifference(c.stops, from, next); to && *to == from) {
            boardToast(TR("No other difference"));
        } else if (to) {
            // In the column chosen, or the other when it has no move there.
            const auto own = c.column == 1 ? cmp.b_plies : cmp.a_plies;
            if (*to > own) c.column = 1 - c.column;
            if (c.column == 1) {
                c.b_ply = static_cast<int>(*to);
            } else {
                b.preview.reset();
                b.line = -1;
                b.game = lineOf(b.tree, -1);
                b.ply  = static_cast<int>(std::min(*to, cmp.a_plies));
            }
            c.scroll_to = static_cast<int>(*to);
        } else {
            boardToast(TR("No difference: the same moves and the same notes"));
        }
    }
    // B's position on the board, A unchanged; a click on the board or Escape gives A back.
    if (c.column == 1) {
        const auto key = fmt::format("{}|{}", c.b_ply, b.ply);
        if (key == c.shown && !b.preview) {
            c.column = 0;
            c.shown.clear();
        } else if (key != c.shown) {
            BoardPreview p;
            const auto from = std::min<std::size_t>(cmp.shared, static_cast<std::size_t>(c.b_ply));
            p.ply           = static_cast<int>(from);
            p.at            = b.ply;
            for (std::size_t q = from + 1; q <= static_cast<std::size_t>(c.b_ply) && q <= bg.moves.size(); ++q)
                p.moves.push_back(chess::uci::moveToUci(bg.moves[q - 1].move, c960));
            p.label   = c.b_ply > 0 ? trf("B · {}", numberedPly(bg, c960, static_cast<std::size_t>(c.b_ply)))
                                    : std::string(TR("B · the start"));
            p.hover   = false;
            b.preview = std::move(p);
            c.shown   = key;
        }
    }

    // The banner: where they part, where they meet again; for copies, what each has more.
    {
        const ui::Tinted tint("compare_banner", ui::ACCENT);
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(compareBanner(cmp, a, bg, c960).c_str());
        ImGui::PopTextWrapPos();
    }
    const float number_w = px(34);
    const auto rows      = compareRows(a, c960, std::max(cmp.a_plies, cmp.b_plies));
    // Room under the rows: the line that says what the board shows, the buttons (on two or three lines when narrow).
    const float buttons = ImGui::GetFrameHeightWithSpacing() * 3 + ImGui::GetTextLineHeightWithSpacing() * 3;
    const auto a_name   = mergeName(a, b.title.empty() ? std::string(TR("The game on the board")) : b.title);
    const auto b_name   = mergeName(bg, c.b.title);
    // Which game is which, then the columns' heads.
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", trf("A: {} (on the Board) · B: {}", a_name, b_name).c_str());
    ImGui::PopTextWrapPos();
    if (!c.b.where.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", trf("B: {}", c.b.where).c_str());
    const char* ui_lang = i18n::languageCode();
    // The rows, scrolled under their heads: a move number, A's two moves, B's.
    const float rows_h = std::max(px(120), ImGui::GetContentRegionAvail().y - buttons);
    if (ImGui::BeginTable("##compare", 3,
                          ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersOuter,
                          ImVec2(0, rows_h))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, number_w);
        ImGui::TableSetupColumn("A", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("B", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(rows.size()));
        int scroll_row = -1;
        if (c.scroll_to >= 0)
            for (std::size_t r = 0; r < rows.size(); ++r)
                if (rows[r].white == static_cast<std::size_t>(c.scroll_to) ||
                    rows[r].black == static_cast<std::size_t>(c.scroll_to))
                    scroll_row = static_cast<int>(r);
        if (scroll_row >= 0) clipper.IncludeItemByIndex(scroll_row);
        while (clipper.Step()) {
            for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
                const auto& row = rows[static_cast<std::size_t>(r)];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%d.", row.number);
                if (r == scroll_row) {
                    ImGui::SetScrollHereY(0.4f);
                    c.scroll_to = -1;
                }
                for (int side = 0; side < 2; ++side) {
                    ImGui::TableNextColumn();
                    const auto& game = side == 0 ? a : bg;
                    const auto plies = side == 0 ? cmp.a_plies : cmp.b_plies;
                    const float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                    for (int h = 0; h < 2; ++h) {
                        if (h == 1) ImGui::SameLine();
                        const auto q = h == 0 ? row.white : row.black;
                        if (q == 0 || q > plies) {
                            ImGui::Dummy(ImVec2(half, ImGui::GetTextLineHeight() + px(4)));
                            continue;
                        }
                        const auto& m    = game.moves[q - 1];
                        const bool cur   = side == 0 ? (c.column == 0 && b.line == -1 && b.ply == static_cast<int>(q))
                                                     : (c.column == 1 && c.b_ply == static_cast<int>(q));
                        const auto& more = side == 0 ? cmp.a_more : cmp.b_more;
                        const bool dot   = q <= more.size() && more[q - 1].any();
                        std::string san  = localSan(m.san);
                        std::string signs;  // the position's symbols and the others, in the tooltip
                        for (const auto nag : m.notes.nags) (study::nagJudgesMove(nag) ? san : signs) += nagText(nag);
                        bool hovered  = false;
                        const auto id = fmt::format("##cmp{}_{}", side, q);
                        if (halfMove(id.c_str(), san, cmp.differ[q - 1], cur, dot, half, hovered)) {
                            if (side == 0) {
                                c.column = 0;
                                b.preview.reset();
                                b.line = -1;
                                b.game = lineOf(b.tree, -1);
                                b.ply  = static_cast<int>(q);
                            } else {
                                c.column = 1;
                                c.b_ply  = static_cast<int>(q);
                            }
                        }
                        if (hovered) {
                            // The move's comments and symbols, and what this side has that the other lacks.
                            std::string tip = numberedPly(game, c960, q);
                            if (!signs.empty()) tip += " " + signs;
                            const auto said = study::shownText(m.notes.after, m.notes.after_langs, ui_lang);
                            if (!said.empty()) tip += "\n" + said;
                            if (dot)
                                tip +=
                                    "\n" + (side == 0 ? trf("A has {} that B lacks here.", notesMoreText(more[q - 1]))
                                                      : trf("B has {} that A lacks here.", notesMoreText(more[q - 1])));
                            ImGui::SetTooltip("%s", tip.c_str());
                        }
                    }
                }
            }
        }
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", c.column == 1
                                  ? TR("The Board shows B at the move chosen (“B” in its banner); A stays the "
                                       "Board's game, and the analysis stays on A.")
                                  : TR("The Board shows A, at the move chosen; a click on a move of B shows "
                                       "B's position."));
    ImGui::PopTextWrapPos();

    // The buttons.
    const bool copies = !cmp.parting && cmp.b_plies <= cmp.a_plies;
    bool take         = false;
    if (copies) {
        ImGui::BeginDisabled(!cmp.b_total.any());
        take = ImGui::Button(TR("Merge"));
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", TR("B's comments, symbols, arrows and variations joined to A's, as Merge games "
                                       "does: the second of two different comments after its annotator's name."));
    } else {
        take = ImGui::Button(TR("Take B here as a variation"));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("B's moves from where it leaves A, as a variation of A, its players at its end: "
                                       "the merge's rule for one game, cut or not as the merge's box says."));
    }
    ui::sameLineOrWrap(TR("Swap A and B"));
    const bool swap = ImGui::Button(TR("Swap A and B"));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("B becomes the Board's game; A goes to the recent games (Ctrl+Tab)."));
    const auto close_label = fmt::format("{} · {}", TR("Close"), TR("Esc"));
    ui::sameLineOrWrap(close_label.c_str());
    const bool close    = ImGui::Button(close_label.c_str());
    const auto f3_label = trf("{}: the next difference", keys::name("next_difference"));
    ui::sameLineOrWrap(ImGui::CalcTextSize(f3_label.c_str()).x);
    ImGui::TextDisabled("%s", f3_label.c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("{} the next difference, {} the one before: where the games part, where one goes "
                                    "on alone, a move where one has notes the other lacks.",
                                    keys::name("next_difference"), keys::name("previous_difference"))
                                    .c_str());
    if (take) {
        study::MergeOptions options;
        options.cut = merge_cut_ && !copies ? MERGE_CUT : 0;
        const std::vector<GameTree> games{c.b.tree};
        options.annotators = copyAnnotators(a, games, {c.b.database}, {c.b.id});
        const auto r       = study::mergeGames(b.tree, games, options);
        if (r.any()) {
            auto before = boardSnapshot();
            b.tree      = r.tree;
            boardChanged(std::move(before));
            b.game = lineOf(b.tree, b.line);
            b.ply  = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
            boardToast(trf("Merged: {} · Ctrl+Z takes it back", mergeDone(r)));
        } else {
            boardToast(TR("Nothing to take: A has B's moves and notes already"));
        }
        return;
    }
    if (swap) {
        compareSwap();
        return;
    }
    // Escape gives A back when the board shows B (as the board's label says), else ends the comparison.
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    if (escape && showing_b) {
        b.preview.reset();
        c.column = 0;
        c.shown.clear();
    } else if (close || escape) {
        closeCompare();
    }
}

// --- Captures (--focus) ---

void App::focusMerge(const std::string& word, const std::string& file) {
    std::ifstream in(file, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto games = pgnGames<OtherGame>(text);
    if (games.size() < 2) return;
    auto first = std::move(games.front());
    games.erase(games.begin());
    for (auto& g : games) g.where = std::filesystem::path(file).filename().string();
    openOnBoard(first.tree.main, 0, first.chess960, first.title, false);
    auto& b = board_;
    b.tree  = first.tree;
    b.game  = lineOf(b.tree, -1);
    if (word.rfind("board-compare", 0) == 0) {
        const auto cmp = compareGames(b.tree, games.front().tree, b.chess960);
        b.ply          = static_cast<int>(cmp.parting.value_or(0));
        openCompare(std::move(games.front()));
        if (word == "board-compare-b" && compare_) {
            compare_->column = 1;
            compare_->b_ply  = static_cast<int>(std::min(cmp.b_plies, cmp.parting.value_or(0) + 2));
        }
        return;
    }
    if (word == "board-merged") {
        const auto trees = treesOf(games);
        study::MergeOptions options;
        options.annotators = copyAnnotators(b.tree.main, trees, {}, {});
        const auto r       = study::mergeGames(b.tree, trees, options);
        auto before        = boardSnapshot();
        b.tree             = r.tree;
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, -1);
        b.ply  = r.games.empty() ? 0 : r.games.front().ply;
        return;
    }
    openBoardMerge(std::move(games));
    if (merge_) merge_->cut = word == "board-merge-cut";
}

}  // namespace fcg
