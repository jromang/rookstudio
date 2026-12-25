#include "publish_sheet.hpp"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <sstream>

#include <fmt/include/fmt/format.h>

#include <study/game_tree.hpp>

#include "board_text.hpp"
#include "collections.hpp"
#include "i18n.hpp"
#include "mistakes.hpp"
#include "qr.hpp"

namespace fcg::publish {

namespace {

constexpr float FOOT = 16;
constexpr float GAP  = 18;

const Rgba INK{31, 35, 41, 255};
const Rgba RULED{130, 136, 145, 255};

struct Solution {
    std::string text;
    int plies = 0;
    bool mate = false;
};

Solution solutionOf(const std::string& fen, const std::vector<std::string>& moves) {
    Solution s;
    chess::Board board;
    if (!board.setFen(fen)) return s;
    for (const auto& uci : moves) {
        if (s.plies == SOLUTION_PLIES) break;
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        const auto move = chess::uci::uciToMove(board, uci);
        if (std::find(legal.begin(), legal.end(), move) == legal.end()) break;
        const bool white = board.sideToMove() == chess::Color::WHITE;
        const int number = 1 + (s.plies + (white == (s.plies % 2 == 0) ? 0 : 1)) / 2;
        if (!s.text.empty()) s.text += ' ';
        if (white)
            s.text += fmt::format("{}.", number);
        else if (s.plies == 0)
            s.text += "1…";
        s.text += localSan(chess::uci::moveToSan(board, move));
        board.makeMove(move);
        ++s.plies;
    }
    if (s.plies > 0) {
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        s.mate = legal.empty() && board.inCheck();
    }
    return s;
}

DiagramSpec specOf(const std::string& fen, const appearance::BoardColours& colours) {
    ReplayGame game;
    game.start_fen = fen;
    return diagramAt(game, false, 0, nullptr, colours);
}

void solved(SheetPosition& p, const std::string& fen, const std::vector<std::string>& moves) {
    const auto s = solutionOf(fen, moves);
    if (s.plies == 0) return;
    const int mine = (s.plies + 1) / 2;
    p.solution     = s.text;
    p.level        = std::min(mine, 3);
    if (s.mate) p.prompt = trf("Mate in {}", mine);
}

// What one page's diagrams and texts are placed with.
struct Sheet {
    const std::vector<SheetPosition>& positions;
    const SheetOptions& o;
    Page page;
    float left = 0, top = 0, width = 0, bottom = 0;

    // The words' size as the page's setup scales it: larger for large print, never too small to read.
    [[nodiscard]] float sized(float size) const { return size * std::clamp(o.setup.scale, 0.9f, 1.5f); }
    [[nodiscard]] FontId face(FontId font) const { return o.setup.serif ? withSerifs(font) : font; }
    [[nodiscard]] float wide(const std::string& text, FontId font, float size) const {
        return textWidth(printable(text), face(font), size);
    }

    float say(const std::string& text, FontId font, float size, float x, float y, Rgba colour) {
        const auto t = printable(text);
        page.texts.push_back({x, y, face(font), size, colour, t});
        return textWidth(t, face(font), size);
    }
    void rule(float x0, float x1, float y, float w, Rgba colour) { page.lines.push_back({x0, y, x1, y, w, colour}); }

    // The title, and a line for the pupil's name and the date at its right.
    float head(bool first) {
        const float size = sized(14);
        float right      = left + width;
        const float base = top + size;
        if (o.name_line && !o.captions && first) {
            const float small = sized(9);
            const auto blank  = [&](const std::string& label, float room) {
                const float w = wide(label, FontId::Regular, small);
                right -= room;
                rule(right, right + room, base + 1, 0.5f, RULED);
                right -= w + 5;
                (void)say(label, FontId::Regular, small, right, base, INK);
                right -= 12;
            };
            blank(TR("Date"), 62);
            blank(TR("Name"), 130);
        }
        // The title takes what is left of the line.
        auto chars = utf32(o.title);
        auto shown = o.title;
        while (!chars.empty() && wide(shown, FontId::SemiBold, size) > right - left) {
            chars.pop_back();
            shown = utf8(chars) + "…";
        }
        (void)say(shown, FontId::SemiBold, size, left, base, INK);
        rule(left, left + width, base + 7, 0.6f, INK);
        return base + 7 + 12;
    }

    void qr(std::string text, float x, float y, float side) {
        for (std::size_t at; (at = text.find("…")) != std::string::npos;) text.replace(at, 3, "...");
        const auto code = makeQr(text);
        if (code.size == 0) return;
        const float m = side / static_cast<float>(code.size);
        for (int r = 0; r < code.size; ++r)
            for (int c = 0; c < code.size; ++c) {
                if (!code.at(c, r)) continue;
                int end = c;
                while (end + 1 < code.size && code.at(end + 1, r)) ++end;
                page.rects.push_back({x + static_cast<float>(c) * m, y + static_cast<float>(r) * m,
                                      static_cast<float>(end - c + 1) * m, m, INK});
                c = end;
            }
    }

    void place(std::size_t index, float x, float y, float w, float h) {
        const auto& p       = positions[index];
        const bool exercise = !o.captions;
        const bool coded    = exercise && o.solutions == SolutionsAt::Qr && !p.solution.empty();
        const float answers = !exercise ? 0 : o.solutions == SolutionsAt::Qr ? 44 : o.lines ? 32 : 0;
        const float label = sized(o.per_page > 9 ? 8 : 9), over = label + 5;
        const float board = std::min(w, h - over - answers - 12);
        // Its number, who plays, its level, what to find.
        float at = x;
        if (exercise) {
            at += say(fmt::format("{}", index + 1), FontId::SemiBold, label, at, y + label, INK) + 5;
            at += say(p.spec.side == chess::Color::WHITE ? TR("White to play") : TR("Black to play"), FontId::Regular,
                      label, at, y + label, INK) +
                  6;
            if (o.levels && p.level > 0)
                for (int k = 0; k < p.level; ++k, at += 6)
                    page.rects.push_back({at, y + label - 5.5f, 4, 4, MUTED_COLOUR});
            if (o.levels && p.level > 0) at += 4;
            if (o.prompts && !p.prompt.empty() && at + wide(p.prompt, FontId::Regular, label) <= x + std::max(w, board))
                (void)say(p.prompt, FontId::Regular, label, at, y + label, MUTED_COLOUR);
        } else {
            (void)say(p.caption, FontId::Regular, label, x, y + label, INK);
        }
        auto spec = p.spec;
        spec.caption.clear();
        spec.side_dot        = false;
        spec.coordinates     = o.coordinates;
        spec.black_and_white = o.black_and_white;
        spec.flipped         = exercise && o.solver_below && spec.side == chess::Color::BLACK;
        const float by       = y + over;
        page.diagrams.push_back({x, by, board, spec});
        // Its white squares at the edges need a frame.
        for (const float yy : {by, by + board}) page.lines.push_back({x, yy, x + board, yy, 0.6f, INK});
        for (const float xx : {x, x + board}) page.lines.push_back({xx, by, xx, by + board, 0.6f, INK});
        if (!exercise) return;
        const float under = by + board + 4;
        if (o.lines)
            for (const float dy : {13.0f, 27.0f})
                rule(x, x + board - (o.solutions == SolutionsAt::Qr ? 48.0f : 0.0f), under + dy, 0.4f, RULED);
        if (coded) qr(p.solution, x + board - 40, under + 1, 40);
    }
};

}  // namespace

std::string solutionText(const std::string& fen, const std::vector<std::string>& moves) {
    return solutionOf(fen, moves).text;
}

SheetPosition sheetPosition(const Exercise& e, const appearance::BoardColours& colours) {
    SheetPosition p;
    p.spec = specOf(e.fen, colours);
    switch (e.judge()) {
        case Exercise::Judge::Lines:
            solved(p, e.fen, e.lines.front());
            break;
        case Exercise::Judge::Best:
            // The engine's line of an exercise drawn from a game, else its moves to find, any of them.
            if (!e.solution.empty()) {
                solved(p, e.fen, e.solution);
            } else {
                for (const auto& move : e.best) {
                    SheetPosition one;
                    solved(one, e.fen, {move});
                    if (one.solution.empty()) continue;
                    p.solution = p.solution.empty() ? one.solution : trf("{} or {}", p.solution, one.solution);
                    p.level    = 1;
                    if (p.prompt.empty()) p.prompt = one.prompt;
                }
            }
            break;
        case Exercise::Judge::Avoid: {
            std::string moves;
            for (const auto& move : e.avoid)
                if (const auto s = solutionText(e.fen, {move}); !s.empty()) moves += (moves.empty() ? "" : ", ") + s;
            if (moves.empty()) break;
            p.solution = trf("Any good move but {}", moves);
            p.level    = 1;
            p.prompt   = TR("A move to avoid");
            break;
        }
        case Exercise::Judge::Engine:
            break;
    }
    return p;
}

SheetPosition sheetPosition(const MistakeExercise& e, const appearance::BoardColours& colours) {
    SheetPosition p;
    const auto fen = e.board().getFen();
    p.spec         = specOf(fen, colours);
    std::vector<std::string> moves;
    std::istringstream line(e.line);
    for (std::string move; line >> move;) moves.push_back(move);
    if (moves.empty() || moves.front() != e.best) moves = {e.best};
    solved(p, fen, moves);
    return p;
}

std::vector<int> everyMoves(const ReplayGame& game, bool chess960, int moves) {
    std::vector<int> plies;
    const int count = static_cast<int>(game.moves.size());
    const int start = boardAt(game, chess960, 0).fullMoveNumber();
    for (int ply = 1; ply <= count; ++ply) {
        const auto& m = game.moves[static_cast<std::size_t>(ply - 1)];
        // After Black's move, the whole move played.
        if (m.mover != chess::Color::BLACK) continue;
        const int played = boardAt(game, chess960, ply).fullMoveNumber() - start;
        if (played % std::max(1, moves) == 0) plies.push_back(ply);
    }
    if (count > 0 && (plies.empty() || plies.back() != count)) plies.push_back(count);
    return plies;
}

std::vector<SheetPosition> gamePositions(const ReplayGame& game, bool chess960, const MoveNotes* start_notes,
                                         const std::vector<int>& plies, const appearance::BoardColours& colours) {
    std::vector<SheetPosition> out;
    for (const int ply : plies) {
        if (ply < 0 || ply > static_cast<int>(game.moves.size())) continue;
        SheetPosition p;
        p.spec = diagramAt(game, chess960, ply, start_notes, colours);
        if (ply == 0) {
            p.caption = TR("The start");
            p.number  = "00";
        } else {
            const auto before = boardAt(game, chess960, ply - 1);
            const auto& m     = game.moves[static_cast<std::size_t>(ply - 1)];
            const bool white  = before.sideToMove() == chess::Color::WHITE;
            p.caption =
                trf("After {}", fmt::format("{}{}{}", before.fullMoveNumber(), white ? "." : "…", localSan(m.san)));
            p.number = fmt::format("{:02}", before.fullMoveNumber());
            // Two positions of the same move: White's told apart.
            if (white && std::find(plies.begin(), plies.end(), ply + 1) != plies.end()) p.number += "w";
        }
        out.push_back(std::move(p));
    }
    return out;
}

void orderPositions(std::vector<SheetPosition>& positions, SheetOrder order, uint32_t seed) {
    if (order == SheetOrder::EasyFirst) {
        // Those without a solution last.
        std::stable_sort(positions.begin(), positions.end(), [](const SheetPosition& a, const SheetPosition& b) {
            return (a.level ? a.level : 9) < (b.level ? b.level : 9);
        });
    } else if (order == SheetOrder::Shuffled) {
        // Fisher and Yates' with a generator of our own: the standard library's differs from one system to another.
        uint64_t state  = uint64_t{seed} * 0x9E3779B97F4A7C15ULL + 1;
        const auto next = [&] {
            state  = (state + 0x9E3779B97F4A7C15ULL);
            auto z = state;
            z      = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z      = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            return z ^ (z >> 31);
        };
        for (std::size_t i = positions.size(); i > 1; --i)
            std::swap(positions[i - 1], positions[static_cast<std::size_t>(next() % i)]);
    }
}

std::vector<Page> sheetPages(const std::vector<SheetPosition>& positions, const SheetOptions& options,
                             const DocumentLook& look) {
    const int per_page = options.per_page <= 4 ? 4 : options.per_page <= 6 ? 6 : options.per_page <= 9 ? 9 : 12;
    const int columns  = per_page <= 6 ? 2 : 3;
    const int rows     = per_page / columns;
    std::vector<Page> pages;
    for (std::size_t from = 0; from == 0 || from < positions.size(); from += static_cast<std::size_t>(per_page)) {
        Sheet s{positions, options, {}};
        const auto& setup             = options.setup;
        const auto [paper_w, paper_h] = paperSize(setup.paper);
        const float bind              = setup.binding ? PAGE_BIND : 0.0f;
        s.page.width                  = paper_w;
        s.page.height                 = paper_h;
        s.left                        = setup.margin + (pages.size() % 2 == 0 ? bind : 0.0f);
        s.top                         = setup.margin;
        s.width                       = paper_w - 2 * setup.margin - bind;
        s.bottom                      = paper_h - setup.margin - FOOT;
        const float y = s.head(from == 0);
        const float w = (s.width - GAP * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        const float h = (s.bottom - y) / static_cast<float>(rows);
        for (int k = 0; k < per_page && from + static_cast<std::size_t>(k) < positions.size(); ++k)
            s.place(from + static_cast<std::size_t>(k), s.left + static_cast<float>(k % columns) * (w + GAP),
                    y + static_cast<float>(k / columns) * h, w, h);
        pages.push_back(std::move(s.page));
    }
    const bool solutions = !options.captions && options.solutions == SolutionsAt::End && !positions.empty();
    if (solutions) {
        // On pages of their own, for the teacher to keep or give later; the pieces' notice under them.
        Document d;
        d.setup   = options.setup;
        d.columns = positions.size() > 12 ? 2 : 1;
        d.notice  = look.notice;
        d.size    = 10.5f;
        d.blocks.push_back(title(TR("Solutions")));
        d.blocks.push_back(subtitle(options.title));
        for (std::size_t i = 0; i < positions.size(); ++i) {
            const auto& p = positions[i];
            Block b;
            b.spans.push_back({fmt::format("{} · ", i + 1), FontId::SemiBold});
            if (p.solution.empty())
                b.spans.push_back({TR("no solution"), FontId::Italic, MUTED_COLOUR});
            else
                b.spans.push_back({p.solution});
            d.blocks.push_back(std::move(b));
        }
        auto more = flowPages(d, true, pages.size());
        pages.insert(pages.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
    } else if (!positions.empty() && !look.notice.line.empty()) {
        // No page of text to carry it: the notice alone at the last page's foot, its license in the file's properties.
        auto& last = pages.back();
        last.texts.push_back({options.setup.margin, last.height - options.setup.margin + 2, FontId::Regular, 5.6f,
                              MUTED_COLOUR, printable(look.notice.line)});
    }
    finishPages(pages, options.setup);
    return pages;
}

}  // namespace fcg::publish
