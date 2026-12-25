#include "publish_tables.hpp"

#include <algorithm>
#include <functional>
#include <memory>

#include <fmt/include/fmt/format.h>

#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>

#include "board_text.hpp"
#include "i18n.hpp"

namespace fcg::publish {

namespace {

// The lines of a repertoire as a tree of moves, in the order they were written.
struct Node {
    std::string san;  // as the notation shows it; "?" for a gap
    std::string note;
    chess::Color mover = chess::Color::WHITE;
    std::vector<std::unique_ptr<Node>> children;

    Node* child(const std::string& move, chess::Color by) {
        for (auto& c : children)
            if (c->san == move) return c.get();
        children.push_back(std::make_unique<Node>());
        children.back()->san   = move;
        children.back()->mover = by;
        return children.back().get();
    }
    [[nodiscard]] std::size_t leaves() const {
        if (children.empty()) return 1;
        std::size_t n = 0;
        for (const auto& c : children) n += c->leaves();
        return n;
    }
};

std::unique_ptr<Node> treeOf(const GameTree& lines, const std::string& reader) {
    auto root      = std::make_unique<Node>();
    const auto add = [&](const ReplayGame& line) {
        Node* at = root.get();
        for (const auto& m : line.moves) {
            at = at->child(localSan(m.san), m.mover);
            if (at->note.empty()) at->note = study::shownText(m.notes.after, m.notes.after_langs, reader);
        }
    };
    add(lines.main);
    for (std::size_t v = 0; v < lines.variations.size(); ++v) add(lineOf(lines, static_cast<int>(v)));
    return root;
}

const char* const SUPERSCRIPTS[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
std::string superscript(int n) {
    std::string out;
    for (const char c : std::to_string(n)) out += SUPERSCRIPTS[c - '0'];
    return out;
}

struct Theory {
    const TheoryOptions& options;
    const DocumentLook& look;
    Document& out;
    int tables = 0;

    static constexpr int COLUMNS        = 8;   // full moves
    static constexpr std::size_t INLINE = 34;  // a note longer than that goes under the table

    // The moves of `path` numbered from `ply`.
    static std::string numbered(const std::vector<const Node*>& path, std::size_t ply) {
        std::string text;
        for (std::size_t i = 0; i < path.size(); ++i) {
            const std::size_t at = ply + i;
            if (!text.empty()) text += ' ';
            if (at % 2 == 0)
                text += fmt::format("{}.", at / 2 + 1);
            else if (i == 0)
                text += fmt::format("{}…", at / 2 + 1);
            text += path[i]->san;
        }
        return text;
    }

    void table(const std::vector<const Node*>& prefix, const std::vector<const Node*>& from, const GameTree&,
               const std::function<DiagramSpec(const std::vector<const Node*>&)>& diagram) {
        // Its lines, each from the position where they part.
        std::vector<std::vector<const Node*>> rows;
        std::vector<const Node*> path;
        const std::function<void(const Node*)> walk = [&](const Node* n) {
            path.push_back(n);
            if (n->children.empty()) rows.push_back(path);
            for (const auto& c : n->children) walk(c.get());
            path.pop_back();
        };
        for (const auto* n : from) walk(n);
        if (rows.empty()) return;
        if (tables++ > 0) {
            Block page;
            page.kind = Block::Kind::PageBreak;
            out.blocks.push_back(page);
        }
        if (!prefix.empty()) {
            out.blocks.push_back(heading(numbered(prefix, 0)));
            Block d;
            d.kind         = Block::Kind::Diagram;
            d.diagram      = diagram(prefix);
            d.diagram_size = 118;
            out.blocks.push_back(std::move(d));
        }
        const std::size_t start = prefix.size();
        const std::size_t first = start / 2;  // the full move of the first column
        std::size_t last        = first;
        for (const auto& r : rows) last = std::max(last, (start + r.size() - 1) / 2);
        const std::size_t shown = std::min<std::size_t>(last - first + 1, COLUMNS);
        Block t;
        t.kind       = Block::Kind::Table;
        t.table.size = 8.5f;
        t.table.head.push_back("");
        for (std::size_t c = 0; c < shown; ++c) t.table.head.push_back(std::to_string(first + c + 1));
        const bool notes = options.last == TheoryLast::Notes;
        if (notes || last - first + 1 > shown) t.table.head.push_back(notes ? TR("Notes") : TR("Then"));
        const bool tail = t.table.head.size() > shown + 1;
        std::vector<std::string> under;
        for (std::size_t r = 0; r < rows.size(); ++r) {
            const auto& row = rows[r];
            // What it shares with the row above is not said again.
            std::size_t same = 0;
            if (r > 0)
                while (same < row.size() && same < rows[r - 1].size() && row[same] == rows[r - 1][same]) ++same;
            std::vector<Cell> cells{{std::to_string(r + 1), FontId::Regular, MUTED_COLOUR}};
            for (std::size_t c = 0; c < shown; ++c) {
                std::string text;
                bool any = false, repeated = true;
                for (std::size_t ply = (first + c) * 2; ply < (first + c + 1) * 2; ++ply) {
                    if (ply < start) {
                        text += "…";
                        continue;
                    }
                    const auto k = ply - start;
                    if (k >= row.size()) break;
                    any = true;
                    if (k >= same) repeated = false;
                    text += (text.empty() ? "" : " ") + row[k]->san;
                }
                cells.push_back({!any ? std::string() : repeated ? std::string("…") : text});
            }
            if (tail) {
                // What goes past the columns, then the notes of its own moves.
                std::string words;
                if (const std::size_t past = (first + shown) * 2 - start; past < row.size())
                    words = numbered({row.begin() + static_cast<std::ptrdiff_t>(past), row.end()}, start + past);
                if (notes)
                    for (std::size_t k = same; k < row.size(); ++k)
                        if (!row[k]->note.empty()) words += (words.empty() ? "" : " · ") + row[k]->note;
                if (utf32(words).size() > INLINE) {
                    under.push_back(words);
                    words = superscript(static_cast<int>(under.size()));
                }
                cells.push_back({words, FontId::Regular, COMMENT_COLOUR});
            }
            t.table.rows.push_back(std::move(cells));
        }
        out.blocks.push_back(std::move(t));
        for (std::size_t i = 0; i < under.size(); ++i)
            out.blocks.push_back(note(superscript(static_cast<int>(i) + 1) + " " + under[i]));
    }
};

}  // namespace

std::size_t theoryLines(const GameTree& lines) { return treeOf(lines, "en")->leaves(); }

Document theoryDocument(const std::string& name, chess::Color side, const GameTree& lines,
                        const std::optional<study::Coverage>& coverage, const TheoryOptions& options,
                        const DocumentLook& look) {
    Document d;
    d.pieces    = look.pieces;
    d.notice    = look.notice;
    d.colours   = look.colours;
    d.lang      = look.lang;
    d.landscape = true;
    d.title     = name;
    d.header    = trf("{} · {}", name, side == chess::Color::WHITE ? TR("White") : TR("Black"));
    auto root   = treeOf(lines, look.lang);
    if (coverage)
        for (const auto& gap : coverage->gaps) {
            Node* at   = root.get();
            auto mover = chess::Color::WHITE;
            for (const auto& san : gap.line) {
                at    = at->child(localSan(san), mover);
                mover = ~mover;
            }
            if (!gap.move.empty()) {
                at    = at->child(localSan(gap.move), mover);
                mover = ~mover;
            }
            (void)at->child("?", mover);
        }
    const auto count = root->leaves();
    d.blocks.push_back(title(name));
    d.blocks.push_back(subtitle(trf("{} · {}", side == chess::Color::WHITE ? TR("White") : TR("Black"),
                                    trn("{} line", "{} lines", count, count))));
    // The position of a line, found again among the repertoire's by its moves.
    const auto diagram = [&](const std::vector<const Node*>& prefix) {
        const auto matches = [&](const ReplayGame& line) {
            if (line.moves.size() < prefix.size()) return false;
            for (std::size_t i = 0; i < prefix.size(); ++i)
                if (localSan(line.moves[i].san) != prefix[i]->san) return false;
            return true;
        };
        for (int v = -1; v < static_cast<int>(lines.variations.size()); ++v)
            if (const auto line = lineOf(lines, v); matches(line)) {
                auto spec = diagramAt(line, false, static_cast<int>(prefix.size()), nullptr, look.colours);
                spec.last_move.reset();
                spec.flipped = side == chess::Color::BLACK;
                return spec;
            }
        return diagramAt(lines.main, false, 0, nullptr, look.colours);
    };
    Theory theory{options, look, d};
    const std::function<void(const Node*, std::vector<const Node*>)> split = [&](const Node* node,
                                                                                 std::vector<const Node*> prefix) {
        while (node->children.size() == 1 && node->leaves() > 1) {
            node = node->children.front().get();
            prefix.push_back(node);
        }
        std::vector<const Node*> here;
        std::vector<const Node*> apart;
        const bool whole = options.one_table || node->leaves() <= THEORY_ROWS;
        for (const auto& c : node->children) (whole || c->leaves() < 3 ? here : apart).push_back(c.get());
        if (node->children.empty() && !prefix.empty()) {  // a single line
            here = {prefix.front()};
            prefix.clear();
        }
        theory.table(prefix, here, lines, diagram);
        for (const auto* c : apart) {
            auto deeper = prefix;
            deeper.push_back(c);
            split(c, std::move(deeper));
        }
    };
    split(root.get(), {});
    return d;
}

// ---------------------------------------------------------------------------------------------------------------------
// Score sheets

std::vector<Page> scoreSheetPages(const std::vector<ScoreSheet>& sheets, const ScoreSheetOptions& o) {
    // A game longer than a sheet goes on on the next.
    struct Part {
        const ScoreSheet* sheet;
        std::size_t from;  // its first ply
        int number;        // 1, 2…
    };
    const std::size_t plies = static_cast<std::size_t>(o.moves <= 40 ? 40 : o.moves <= 60 ? 60 : 80) * 2;
    std::vector<Part> parts;
    for (const auto& s : sheets) {
        int n = 1;
        for (std::size_t from = 0; from == 0 || from < s.moves.size(); from += plies) parts.push_back({&s, from, n++});
    }
    const auto face               = [&](FontId f) { return o.setup.serif ? withSerifs(f) : f; };
    const auto [paper_w, paper_h] = paperSize(o.setup.paper);
    const int each                = o.two_up ? 2 : 1;
    std::vector<Page> pages;
    const Rgba ink{31, 35, 41, 255}, line{150, 156, 165, 255};
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const int slot = static_cast<int>(i) % each;
        if (slot == 0) {
            Page p;
            p.width  = o.two_up ? paper_h : paper_w;
            p.height = o.two_up ? paper_w : paper_h;
            // Where to cut.
            if (o.two_up) p.lines.push_back({p.width / 2, 0, p.width / 2, p.height, 0.3f, {200, 204, 210, 255}});
            pages.push_back(std::move(p));
        }
        auto& page         = pages.back();
        const auto& s      = *parts[i].sheet;
        const float margin = std::min(o.setup.margin, 34.0f);
        const float room   = page.width / static_cast<float>(each);
        const float x0 = room * static_cast<float>(slot) + margin, w = room - 2 * margin;
        float y        = margin;
        const auto say = [&](std::string text, FontId f, float size, float x, float base, float most) {
            text       = printable(text);
            auto chars = utf32(text);
            while (!chars.empty() && textWidth(text, face(f), size) > most) {
                chars.pop_back();
                text = utf8(chars) + "…";
            }
            if (!text.empty()) page.texts.push_back({x, base, face(f), size, ink, text});
            return textWidth(text, face(f), size);
        };
        const auto rule = [&](float ax, float ay, float bx, float by, float width, Rgba c) {
            page.lines.push_back({ax, ay, bx, by, width, c});
        };
        // The event, the round and the date; the players.
        std::string when = s.round;
        if (!s.date.empty()) when += (when.empty() ? "" : " · ") + s.date;
        if (parts[i].number > 1) when += (when.empty() ? "" : " · ") + trf("sheet {}", parts[i].number);
        const float when_w = textWidth(printable(when), face(FontId::Regular), 9);
        (void)say(when, FontId::Regular, 9, x0 + w - when_w, y + 11, w);
        (void)say(s.event, FontId::SemiBold, 11, x0, y + 11, w - when_w - 10);
        rule(x0, y + 17, x0 + w, y + 17, 0.8f, ink);
        y += 22;
        for (const bool white : {true, false}) {
            const float label = say(white ? TR("White") : TR("Black"), FontId::Regular, 9, x0, y + 13, 70);
            const float from  = x0 + std::max(46.0f, label + 6);
            rule(from, y + 15.5f, x0 + w, y + 15.5f, 0.4f, line);
            (void)say(white ? s.white : s.black, FontId::SemiBold, 10, from + 2, y + 13, x0 + w - from - 4);
            y += 19;
        }
        y += 5;
        // The moves, half of them at the left, half at the right.
        const float foot   = 30;
        const int rows     = static_cast<int>(plies / 4);
        const float height = page.height - margin - foot - y;
        const float head   = std::min(12.0f, height / static_cast<float>(rows + 1));
        const float row    = (height - head) / static_cast<float>(rows);
        const float size   = std::min(9.5f, row * 0.68f);
        const float half   = w / 2;
        const float number = 17, clock = o.times ? 22.0f : 0.0f;
        const float move = (half - number - 2 * clock) / 2;
        for (int side = 0; side < 2; ++side) {
            const float x = x0 + half * static_cast<float>(side);
            (void)say(TR("White"), FontId::Regular, 7, x + number + 3, y + head - 3.5f, move - 4);
            (void)say(TR("Black"), FontId::Regular, 7, x + number + move + clock + 3, y + head - 3.5f, move - 4);
            float at = x;
            for (const float step : {0.0f, number, move, clock, move, clock}) {
                at += step;
                if (step > 0 || at == x) rule(at, y, at, y + height, at == x ? 0.8f : 0.4f, at == x ? ink : line);
            }
            for (int r = 0; r < rows; ++r) {
                const float base      = y + head + row * static_cast<float>(r);
                const std::size_t ply = parts[i].from + static_cast<std::size_t>(side * rows + r) * 2;
                rule(x, base, x + half, base, r == 0 ? 0.8f : 0.4f, r == 0 ? ink : line);
                (void)say(std::to_string(ply / 2 + 1), FontId::Regular, std::min(7.5f, size), x + 2.5f,
                          base + row * 0.72f, number);
                if (ply < s.moves.size())
                    (void)say(s.moves[ply], FontId::Regular, size, x + number + 3, base + row * 0.74f, move - 4);
                if (ply + 1 < s.moves.size())
                    (void)say(s.moves[ply + 1], FontId::Regular, size, x + number + move + clock + 3,
                              base + row * 0.74f, move - 4);
            }
        }
        rule(x0, y, x0 + w, y, 0.8f, ink);
        rule(x0, y + height, x0 + w, y + height, 0.8f, ink);
        rule(x0 + w, y, x0 + w, y + height, 0.8f, ink);
        // The result, and the players' signatures.
        const float base = y + height + 20;
        const float r    = say(TR("Result"), FontId::Regular, 9, x0, base, 80) + 5;
        rule(x0 + r, base + 2, x0 + r + 54, base + 2, 0.4f, line);
        (void)say(s.result, FontId::SemiBold, 10, x0 + r + 3, base, 50);
        const float sign = x0 + r + 66;
        const float g    = say(TR("Signatures"), FontId::Regular, 9, sign, base, 90) + 5;
        rule(sign + g, base + 2, x0 + w, base + 2, 0.4f, line);
    }
    return pages;
}

}  // namespace fcg::publish
