#include "db_text_doc.hpp"

#include <algorithm>
#include <cctype>
#include <map>

#include <chess.hpp>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"
#include "publish_html.hpp"

namespace fcg {

namespace {

constexpr std::string_view TOKEN_LINK = "rs:";

// A label inside a Markdown link's brackets: every ASCII punctuation escaped, as CommonMark allows.
std::string escaped(std::string_view text) {
    std::string out;
    for (const char c : text) {
        if (c == '\n' || c == '\r') {
            out += ' ';
            continue;
        }
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x80 && std::ispunct(u)) out += '\\';
        out += c;
    }
    return out;
}

// The start of the UTF-8 character at or before `at`.
std::size_t charStart(std::string_view s, std::size_t at) {
    while (at > 0 && at < s.size() && (static_cast<unsigned char>(s[at]) & 0xC0) == 0x80) --at;
    return at;
}

publish::FontId fontOf(uint8_t style) {
    if (style & md::Bold) return publish::FontId::SemiBold;
    if (style & md::Italic) return publish::FontId::Italic;
    return publish::FontId::Regular;
}

}  // namespace

std::optional<std::size_t> tokenOfLink(std::string_view link) {
    if (link.substr(0, TOKEN_LINK.size()) != TOKEN_LINK) return std::nullopt;
    link.remove_prefix(TOKEN_LINK.size());
    if (link.empty() || link.size() > 9) return std::nullopt;
    std::size_t n = 0;
    for (const char c : link) {
        if (c < '0' || c > '9') return std::nullopt;
        n = n * 10 + static_cast<std::size_t>(c - '0');
    }
    return n;
}

std::string gameLinkWords(const study::GameLink& link) {
    if (!link.label.empty()) return link.label;
    if (!link.white.empty() || !link.black.empty()) return fmt::format("{} – {}", link.white, link.black);
    return trf("game {}", link.number + 1);
}

TextDoc parseText(std::string_view body) {
    TextDoc doc;
    doc.tokens = study::textTokens(body);
    std::string chunk;
    const auto flush = [&] {
        for (auto& b : md::parse(chunk)) {
            TextBlock t;
            t.block = std::move(b);
            doc.blocks.push_back(std::move(t));
        }
        chunk.clear();
    };
    std::size_t at = 0;
    for (std::size_t k = 0; k < doc.tokens.size(); ++k) {
        const auto& t = doc.tokens[k];
        chunk += body.substr(at, t.begin - at);
        at = t.end;
        if (t.kind == study::TextToken::Kind::Diagram) {
            flush();
            TextBlock d;
            d.kind = TextBlock::Kind::Diagram;
            d.fen  = t.fen;
            doc.blocks.push_back(std::move(d));
            continue;
        }
        std::string words = t.kind == study::TextToken::Kind::Game ? gameLinkWords(t.game) : t.label;
        if (words.empty()) words = TR("the position");
        chunk += "[" + escaped(words) + "](" + std::string(TOKEN_LINK) + std::to_string(k) + ")";
    }
    chunk += body.substr(std::min(at, body.size()));
    flush();
    return doc;
}

std::string textWords(const TextDoc& doc) {
    std::string out;
    const auto line = [&](const std::string& s) {
        if (s.empty()) return;
        if (!out.empty()) out += '\n';
        out += s;
    };
    for (const auto& b : doc.blocks) {
        if (b.kind != TextBlock::Kind::Markdown) continue;
        switch (b.block.kind) {
            case md::BlockKind::Table:
                for (const auto& row : b.block.rows) {
                    std::string cells;
                    for (const auto& cell : row) cells += (cells.empty() ? "" : " ") + md::plain(cell);
                    line(cells);
                }
                break;
            case md::BlockKind::Code:
            case md::BlockKind::Image:
                line(b.block.text);
                break;
            case md::BlockKind::Rule:
                break;
            default:
                line(md::plain(b.block.runs));
        }
    }
    return out;
}

std::vector<TextHit> searchTexts(const std::vector<std::string>& bodies, std::string_view query) {
    std::vector<TextHit> out;
    const auto words = md::queryWords(query);
    if (words.empty()) return out;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto text = textWords(parseText(bodies[i]));
        TextHit hit;
        hit.text = i;
        std::optional<std::pair<std::size_t, std::size_t>> first;
        bool all = true;
        for (const auto& w : words) {
            const auto found = md::matches(text, {w});
            if (found.empty()) {
                all = false;
                break;
            }
            hit.matches += found.size();
            if (!first || found.front().first < first->first) first = found.front();
        }
        if (!all || !first) continue;
        // A few words around it, cut between characters, on one line.
        std::size_t from = first->first > 40 ? charStart(text, first->first - 40) : 0;
        std::size_t to   = std::min(text.size(), first->second + 60);
        if (to < text.size()) to = charStart(text, to);
        if (from > 0)
            if (const auto space = text.find(' ', from); space != std::string::npos && space < first->first)
                from = space + 1;
        if (to < text.size())
            if (const auto space = text.rfind(' ', to); space != std::string::npos && space > first->second) to = space;
        auto snippet = text.substr(from, to - from);
        std::replace(snippet.begin(), snippet.end(), '\n', ' ');
        hit.snippet = (from > 0 ? "…" : "") + snippet + (to < text.size() ? "…" : "");
        out.push_back(std::move(hit));
    }
    return out;
}

std::string fullFen(std::string_view fen) {
    std::string out(fen);
    while (!out.empty() && out.back() == ' ') out.pop_back();
    int fields = out.empty() ? 0 : 1;
    for (std::size_t i = 1; i < out.size(); ++i)
        if (out[i] == ' ' && out[i - 1] != ' ') ++fields;
    static constexpr const char* REST[] = {" w", " -", " -", " 0", " 1"};
    for (int f = fields; f >= 1 && f < 6; ++f) out += REST[f - 1];
    return out;
}

publish::DiagramSpec diagramOfFen(std::string_view fen, const appearance::BoardColours& colours) {
    publish::DiagramSpec spec;
    chess::Board board;
    try {
        if (study::readDiagramToken(study::diagramToken(fen))) board = chess::Board(fullFen(fen));
    } catch (...) {
        board = chess::Board();
    }
    for (int i = 0; i < 64; ++i) spec.pieces[static_cast<std::size_t>(i)] = board.at(chess::Square(i));
    spec.side     = board.sideToMove();
    spec.side_dot = true;
    spec.colours  = colours;
    return spec;
}

publish::Document textsDocument(const std::vector<PrintedText>& texts, const std::string& name,
                                const LinkedGames& games, const std::filesystem::path& pictures, bool letter,
                                const publish::DocumentLook& look) {
    using publish::Block;
    using publish::FontId;
    using publish::Span;
    publish::Document d;
    d.letter       = letter;
    d.columns      = 1;
    d.pieces       = look.pieces;
    d.notice       = look.notice;
    d.colours      = look.colours;
    d.lang         = look.lang;
    const bool one = texts.size() == 1;
    d.title        = one ? texts.front().title : name;
    d.header       = one ? fmt::format("{} · {}", texts.front().title, name) : name;
    d.blocks.push_back(publish::title(d.title));
    if (one && !name.empty()) d.blocks.push_back(publish::subtitle(name));

    // The games the texts link, numbered as they are first named.
    std::vector<LinkedGame> printed;
    std::map<std::string, int> numbers;
    const auto number = [&](const study::GameLink& link) -> std::optional<int> {
        auto game = games ? games(link) : std::nullopt;
        if (!game) return std::nullopt;
        const auto [it, fresh] = numbers.emplace(game->key, static_cast<int>(printed.size()) + 1);
        if (fresh) printed.push_back(std::move(*game));
        return it->second;
    };
    const auto spansOf = [&](const TextDoc& doc, const std::vector<md::Run>& runs) {
        std::vector<Span> spans;
        for (std::size_t i = 0; i < runs.size(); ++i) {
            const auto& r = runs[i];
            if (!(r.style & md::Link)) {
                spans.emplace_back(r.text, fontOf(r.style));
                continue;
            }
            spans.emplace_back(r.text, fontOf(r.style), publish::ACCENT_COLOUR);
            // The reference after the link's last run.
            if (i + 1 < runs.size() && (runs[i + 1].style & md::Link) && runs[i + 1].link == r.link) continue;
            const auto token = tokenOfLink(r.link);
            if (!token || *token >= doc.tokens.size()) continue;
            const auto& t = doc.tokens[*token];
            if (t.kind == study::TextToken::Kind::Game) {
                const auto n = number(t.game);
                spans.emplace_back(n ? " " + trf("(game {})", *n) : " " + std::string(TR("(game removed)")),
                                   FontId::Regular, publish::MUTED_COLOUR);
            }
        }
        return spans;
    };

    for (const auto& text : texts) {
        if (!one) d.blocks.push_back(publish::heading(text.title));
        const auto doc = parseText(text.body);
        for (const auto& b : doc.blocks) {
            if (b.kind == TextBlock::Kind::Diagram) {
                Block diagram;
                diagram.kind    = Block::Kind::Diagram;
                diagram.diagram = diagramOfFen(b.fen, look.colours);
                d.blocks.push_back(std::move(diagram));
                continue;
            }
            const auto& m = b.block;
            switch (m.kind) {
                case md::BlockKind::Heading: {
                    auto h = publish::heading(md::plain(m.runs));
                    h.kind = m.level <= 2 ? Block::Kind::Heading : Block::Kind::Paragraph;
                    d.blocks.push_back(std::move(h));
                    break;
                }
                case md::BlockKind::Paragraph:
                case md::BlockKind::ListItem: {
                    Block p;
                    p.spans = spansOf(doc, m.runs);
                    if (m.kind == md::BlockKind::ListItem && !m.marker.empty())
                        p.spans.insert(p.spans.begin(),
                                       Span(std::string(static_cast<std::size_t>(std::max(0, m.level - 1)) * 4, ' ') +
                                                m.marker + " ",
                                            FontId::Regular, publish::MUTED_COLOUR));
                    d.blocks.push_back(std::move(p));
                    break;
                }
                case md::BlockKind::Code:
                    d.blocks.push_back(publish::paragraph(m.text, publish::MUTED_COLOUR));
                    break;
                case md::BlockKind::Table: {
                    Block t;
                    t.kind = Block::Kind::Table;
                    for (std::size_t r = 0; r < m.rows.size(); ++r) {
                        std::vector<publish::Cell> cells;
                        for (const auto& cell : m.rows[r]) {
                            if (r == 0)
                                t.table.head.push_back(md::plain(cell));
                            else
                                cells.emplace_back(md::plain(cell));
                        }
                        if (r > 0) t.table.rows.push_back(std::move(cells));
                    }
                    for (const int a : m.align) t.table.align.push_back(a == 2 ? 1 : a == 1 ? 2 : 0);
                    d.blocks.push_back(std::move(t));
                    break;
                }
                case md::BlockKind::Image: {
                    // A picture of the texts' folder: neither absolute nor going up.
                    const auto& src = m.src;
                    if (pictures.empty() || src.empty() || src.front() == '/' || src.front() == '\\' ||
                        src.find("..") != std::string::npos || src.find(':') != std::string::npos)
                        break;
                    if (auto picture = publish::readPicture(pictures / std::filesystem::path(src))) {
                        Block p;
                        p.kind    = Block::Kind::Picture;
                        p.picture = std::move(picture);
                        p.caption = m.text;
                        d.blocks.push_back(std::move(p));
                    }
                    break;
                }
                case md::BlockKind::Rule: {
                    Block r;
                    r.kind = Block::Kind::Rule;
                    d.blocks.push_back(std::move(r));
                    break;
                }
            }
        }
    }

    if (printed.empty()) return d;
    Block page;
    page.kind = Block::Kind::PageBreak;
    d.blocks.push_back(std::move(page));
    d.blocks.push_back(publish::heading(TR("The games")));
    publish::GamePrintOptions options;
    options.letter  = letter;
    options.columns = 1;
    options.headers = false;
    for (std::size_t k = 0; k < printed.size(); ++k) {
        const auto& g = printed[k].game;
        publish::HtmlGame h;
        h.tree     = g.tree;
        h.chess960 = g.chess960;
        h.white    = g.white;
        h.black    = g.black;
        d.blocks.push_back(publish::heading(trf("Game {}: {}", k + 1, publish::gameTitle(h))));
        if (const auto sub = publish::gameSubtitle(h); !sub.empty()) d.blocks.push_back(publish::subtitle(sub));
        auto game = publish::gameDocument(g, options, look);
        for (auto& b : game.blocks) d.blocks.push_back(std::move(b));
        d.blocks.push_back(publish::space(8));
    }
    return d;
}

}  // namespace fcg
