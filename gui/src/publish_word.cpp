#include "publish_word.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"
#include "publish_pdf.hpp"
#include "qr.hpp"

namespace fcg::publish {

namespace {

constexpr int DIAGRAM_PIXELS  = 960;
constexpr float DIAGRAM_CM    = 6.5f;
constexpr float QR_CM         = 3.0f;
constexpr int QR_MODULE_PIXEL = 8;

std::string xmlText(std::string_view text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            default:
                // XML 1.0 has no control character but these.
                if (static_cast<unsigned char>(c) >= 0x20 || c == '\n' || c == '\t') out += c;
        }
    }
    return out;
}

// What a run of text is, whatever its colours on the page.
enum class Run { Text, Moves, Comment, Variation, Assistant };
Run runOf(const Span& s) {
    if (s.cls == "cm") return Run::Comment;
    if (s.cls == "as") return Run::Assistant;
    if (s.cls == "var" || s.colour == VARIATION_COLOUR) return Run::Variation;
    if (s.font == FontId::SemiBold && s.cls.empty()) return Run::Moves;
    return Run::Text;
}

// A picture of the document: its PNG, its size in centimetres, what it shows in words.
struct Figure {
    std::string png, words;
    float cm_w = 0, cm_h = 0;
};

std::string wordsOf(const DiagramSpec& spec) {
    // The placement as a FEN writes it.
    std::string fen;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const auto piece = spec.pieces[static_cast<std::size_t>(rank * 8 + file)];
            if (piece == chess::Piece::NONE) {
                ++empty;
                continue;
            }
            if (empty) fen += std::to_string(std::exchange(empty, 0));
            fen += static_cast<std::string>(piece);
        }
        if (empty) fen += std::to_string(empty);
        if (rank > 0) fen += '/';
    }
    return trf("Chess diagram, {}: {}", spec.side == chess::Color::WHITE ? TR("White to play") : TR("Black to play"),
               fen);
}

std::optional<Figure> figureOf(const Block& b, const Document& doc) {
    if (b.kind == Block::Kind::Diagram && doc.pieces) {
        Figure f;
        const auto image = diagramImage(b.diagram, *doc.pieces, DIAGRAM_PIXELS);
        f.png            = pngBytes(image, doc.notice.line);
        f.words          = wordsOf(b.diagram);
        f.cm_w           = DIAGRAM_CM * static_cast<float>(image.width) / DIAGRAM_PIXELS;
        f.cm_h           = DIAGRAM_CM * static_cast<float>(image.height) / DIAGRAM_PIXELS;
        return f;
    }
    if (b.kind == Block::Kind::Qr) {
        const auto code = makeQr(b.caption);
        if (code.size == 0) return std::nullopt;
        const int side = (code.size + 8) * QR_MODULE_PIXEL;  // the four light modules around it
        Image image;
        image.width = image.height = side;
        image.rgba.assign(static_cast<std::size_t>(side) * side * 4, 255);
        for (int y = 0; y < code.size * QR_MODULE_PIXEL; ++y)
            for (int x = 0; x < code.size * QR_MODULE_PIXEL; ++x) {
                if (!code.at(x / QR_MODULE_PIXEL, y / QR_MODULE_PIXEL)) continue;
                const int margin = 4 * QR_MODULE_PIXEL;
                auto* p =
                    &image.rgba[(static_cast<std::size_t>(y + margin) * side + static_cast<std::size_t>(x + margin)) *
                                4];
                p[0] = p[1] = p[2] = 0;
            }
        return Figure{pngBytes(image), trf("QR code: {}", b.caption), QR_CM, QR_CM};
    }
    if (b.kind == Block::Kind::Picture && b.picture && b.picture->width > 0) {
        if (b.picture->jpeg) return std::nullopt;  // left out: only PNG pictures go in
        Figure f;
        f.png         = b.picture->bytes;
        f.words       = b.caption;
        const float k = std::min(1.0f, 12.0f / (static_cast<float>(b.picture->width) / 96 * 2.54f));
        f.cm_w        = static_cast<float>(b.picture->width) / 96 * 2.54f * k;
        f.cm_h        = static_cast<float>(b.picture->height) / 96 * 2.54f * k;
        return f;
    }
    return std::nullopt;
}

std::string textOf(const std::vector<Span>& spans) {
    std::string out;
    for (const auto& s : spans) out += s.text;
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// The zip

uint32_t crc32(std::string_view bytes) {
    static const auto table = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320U ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    uint32_t c = 0xFFFFFFFFU;
    for (const char b : bytes) c = table[(c ^ static_cast<unsigned char>(b)) & 0xFF] ^ (c >> 8);
    return ~c;
}

void le(std::string& out, uint32_t v, int bytes) {
    for (int i = 0; i < bytes; ++i) out += static_cast<char>(v >> (8 * i) & 0xFF);
}

// ---------------------------------------------------------------------------------------------------------------------
// Word's XML

std::string styleOf(Run run) {
    switch (run) {
        case Run::Moves:
            return "GameMoves";
        case Run::Comment:
            return "GameComment";
        case Run::Variation:
            return "GameVariation";
        case Run::Assistant:
            return "GameAssistant";
        default:
            return {};
    }
}

std::string runXml(const Span& s, bool styled) {
    if (s.text.empty()) return {};
    std::string props;
    if (const auto style = styled ? styleOf(runOf(s)) : std::string(); !style.empty()) {
        props = "<w:rStyle w:val=\"" + style + "\"/>";
    } else if (styled) {
        if (s.font == FontId::SemiBold) props += "<w:b/>";
        if (s.font == FontId::Italic) props += "<w:i/>";
    }
    return "<w:r>" + (props.empty() ? std::string() : "<w:rPr>" + props + "</w:rPr>") + "<w:t xml:space=\"preserve\">" +
           xmlText(s.text) + "</w:t></w:r>";
}

std::string paragraphXml(const std::string& style, const std::string& runs) {
    return "<w:p><w:pPr><w:pStyle w:val=\"" + style + "\"/></w:pPr>" + runs + "</w:p>";
}

std::string figureXml(const Figure& f, std::size_t n) {
    const auto emu = [](float cm) { return std::to_string(static_cast<long>(cm * 360000)); };
    return fmt::format(
        "<w:r><w:drawing><wp:inline distT=\"0\" distB=\"0\" distL=\"0\" distR=\"0\"><wp:extent cx=\"{0}\" cy=\"{1}\"/>"
        "<wp:docPr id=\"{2}\" name=\"{3} {2}\" descr=\"{4}\"/><a:graphic "
        "xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\"><a:graphicData "
        "uri=\"http://schemas.openxmlformats.org/drawingml/2006/picture\"><pic:pic "
        "xmlns:pic=\"http://schemas.openxmlformats.org/drawingml/2006/picture\"><pic:nvPicPr><pic:cNvPr id=\"{2}\" "
        "name=\"image{2}.png\" descr=\"{4}\"/><pic:cNvPicPr/></pic:nvPicPr><pic:blipFill><a:blip r:embed=\"img{2}\"/>"
        "<a:stretch><a:fillRect/></a:stretch></pic:blipFill><pic:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext "
        "cx=\"{0}\" cy=\"{1}\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></pic:spPr></pic:pic>"
        "</a:graphicData></a:graphic></wp:inline></w:drawing></w:r>",
        emu(f.cm_w), emu(f.cm_h), n, "Diagram", xmlText(f.words));
}

std::string tableXml(const Table& t) {
    std::string out =
        "<w:tbl><w:tblPr><w:tblStyle w:val=\"GameTable\"/><w:tblW w:w=\"5000\" w:type=\"pct\"/></w:tblPr><w:tblGrid>";
    for (std::size_t c = 0; c < t.head.size(); ++c) out += "<w:gridCol/>";
    out += "</w:tblGrid>";
    const auto cell = [&](std::size_t c, const std::string& text, bool bold) {
        const int a       = c < t.align.size() ? t.align[c] : 0;
        const char* align = a == 1 ? "right" : a == 2 ? "center" : "left";
        out += fmt::format("<w:tc><w:p><w:pPr><w:pStyle w:val=\"GameTableText\"/><w:jc w:val=\"{}\"/></w:pPr>", align) +
               "<w:r>" + (bold ? "<w:rPr><w:b/></w:rPr>" : "") + "<w:t xml:space=\"preserve\">" + xmlText(text) +
               "</w:t></w:r></w:p></w:tc>";
    };
    out += "<w:tr><w:trPr><w:tblHeader/></w:trPr>";
    for (std::size_t c = 0; c < t.head.size(); ++c) cell(c, t.head[c], true);
    out += "</w:tr>";
    for (const auto& row : t.rows) {
        out += "<w:tr>";
        for (std::size_t c = 0; c < t.head.size(); ++c)
            cell(c, c < row.size() ? row[c].text : std::string(), c < row.size() && row[c].font == FontId::SemiBold);
        out += "</w:tr>";
    }
    return out + "</w:tbl>";
}

// The styles: Word's own names for the titles, ours in the interface's language for a game's.
std::string stylesXml(const Document& doc) {
    const auto colour      = [](Rgba c) { return fmt::format("{:02X}{:02X}{:02X}", c.r, c.g, c.b); };
    const std::string font = doc.setup.serif ? "Source Serif 4" : "Calibri";
    const auto paragraph   = [](const char* id, const std::string& name, const char* based, const std::string& p,
                                const std::string& r) {
        return fmt::format(
            "<w:style w:type=\"paragraph\" w:styleId=\"{}\"><w:name w:val=\"{}\"/>{}<w:qFormat/>"
            "<w:pPr>{}</w:pPr><w:rPr>{}</w:rPr></w:style>",
            id, xmlText(name), based[0] ? fmt::format("<w:basedOn w:val=\"{}\"/>", based) : "", p, r);
    };
    const auto character = [](const char* id, const std::string& name, const std::string& r) {
        return fmt::format(
            "<w:style w:type=\"character\" w:customStyle=\"1\" w:styleId=\"{}\"><w:name w:val=\"{}\"/>"
            "<w:qFormat/><w:rPr>{}</w:rPr></w:style>",
            id, xmlText(name), r);
    };
    return "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n<w:styles "
           "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:docDefaults><w:rPrDefault>"
           "<w:rPr><w:rFonts w:ascii=\"" +
           font + "\" w:hAnsi=\"" + font + "\"/><w:sz w:val=\"22\"/><w:lang w:val=\"" + xmlText(doc.lang) +
           "\"/></w:rPr></w:rPrDefault></w:docDefaults>" +
           "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/><w:pPr>"
           "<w:spacing w:after=\"120\"/></w:pPr></w:style>" +
           paragraph("Title", "Title", "Normal", "<w:spacing w:after=\"40\"/>", "<w:b/><w:sz w:val=\"36\"/>") +
           paragraph("Subtitle", "Subtitle", "Normal", "<w:spacing w:after=\"200\"/>",
                     "<w:color w:val=\"" + colour(MUTED_COLOUR) + "\"/>") +
           paragraph("Heading1", "heading 1", "Normal", "<w:keepNext/><w:spacing w:before=\"240\" w:after=\"80\"/>",
                     "<w:b/><w:sz w:val=\"26\"/>") +
           paragraph("GameText", TR("Chess game"), "Normal", "", "") +
           paragraph("GameNote", TR("Chess note"), "Normal", "",
                     "<w:color w:val=\"" + colour(MUTED_COLOUR) + "\"/><w:sz w:val=\"18\"/>") +
           paragraph("GameDiagram", TR("Chess diagram"), "Normal", "<w:keepLines/><w:jc w:val=\"center\"/>", "") +
           paragraph("GameTableText", TR("Chess table"), "Normal", "<w:spacing w:after=\"0\"/>",
                     "<w:sz w:val=\"18\"/>") +
           character("GameMoves", TR("Chess moves"), "<w:b/>") +
           character("GameComment", TR("Chess comment"), "<w:color w:val=\"" + colour(COMMENT_COLOUR) + "\"/>") +
           character("GameVariation", TR("Chess variation"), "<w:color w:val=\"" + colour(VARIATION_COLOUR) + "\"/>") +
           character("GameAssistant", TR("Chess assistant"),
                     "<w:i/><w:color w:val=\"" + colour(ASSISTANT_COLOUR) + "\"/>") +
           "<w:style w:type=\"table\" w:styleId=\"GameTable\"><w:name w:val=\"" + xmlText(TR("Chess table lines")) +
           "\"/><w:tblPr><w:tblBorders><w:top w:val=\"single\" w:sz=\"4\" w:color=\"C8CCD2\"/><w:bottom "
           "w:val=\"single\" w:sz=\"4\" w:color=\"C8CCD2\"/><w:insideH w:val=\"single\" w:sz=\"4\" "
           "w:color=\"E1E4E9\"/></w:tblBorders></w:tblPr></w:style></w:styles>";
}

// ---------------------------------------------------------------------------------------------------------------------
// RTF

std::string rtfEscaped(std::string_view text) {
    std::string out;
    for (const char32_t c : utf32(text)) {
        if (c == U'\\' || c == U'{' || c == U'}') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c == U'\n') {
            out += "\\line ";
        } else if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x10000) {
            out += fmt::format("\\u{}?", static_cast<int16_t>(c));
        } else {
            const auto v = static_cast<uint32_t>(c) - 0x10000;
            out += fmt::format("\\u{}?\\u{}?", static_cast<int16_t>(0xD800 + (v >> 10)),
                               static_cast<int16_t>(0xDC00 + (v & 0x3FF)));
        }
    }
    return out;
}

std::string hex(std::string_view bytes) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2 + bytes.size() / 64);
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        const auto b = static_cast<unsigned char>(bytes[i]);
        out += digits[b >> 4];
        out += digits[b & 15];
        if (i % 64 == 63) out += '\n';
    }
    return out;
}

std::string base64(std::string_view bytes) {
    static constexpr char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(bytes.size() * 4 / 3 + 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        uint32_t v = 0;
        for (std::size_t k = 0; k < 3; ++k)
            v = v << 8 | (i + k < bytes.size() ? static_cast<unsigned char>(bytes[i + k]) : 0U);
        for (std::size_t k = 0; k < 4; ++k) out += k <= bytes.size() - i ? digits[v >> (18 - 6 * k) & 63] : '=';
    }
    return out;
}

}  // namespace

std::string zipBytes(const std::vector<std::pair<std::string, std::string>>& files) {
    std::string out, central;
    for (const auto& [name, bytes] : files) {
        // The data of a deflate stream, without zlib's header and checksum around it.
        const auto z      = deflate(bytes);
        const auto packed = z.size() > 6 ? z.substr(2, z.size() - 6) : std::string();
        const bool stored = packed.empty() || packed.size() >= bytes.size();
        const auto& data  = stored ? bytes : packed;
        const auto at     = static_cast<uint32_t>(out.size());
        const auto entry  = [&](std::string& to) {
            le(to, 20, 2);              // the version needed: 2.0
            le(to, 0x0800, 2);          // names in UTF-8
            le(to, stored ? 0 : 8, 2);  // deflated
            le(to, 0, 2);               // the time, and 1 January 1980: the same file from the same document
            le(to, 0x0021, 2);
            le(to, crc32(bytes), 4);
            le(to, static_cast<uint32_t>(data.size()), 4);
            le(to, static_cast<uint32_t>(bytes.size()), 4);
            le(to, static_cast<uint32_t>(name.size()), 2);
            le(to, 0, 2);
        };
        le(out, 0x04034b50, 4);
        entry(out);
        out += name + data;
        le(central, 0x02014b50, 4);
        le(central, 20, 2);
        entry(central);
        le(central, 0, 2);  // comment, disk, attributes
        le(central, 0, 2);
        le(central, 0, 2);
        le(central, 0, 4);
        le(central, at, 4);
        central += name;
    }
    const auto start = static_cast<uint32_t>(out.size());
    out += central;
    le(out, 0x06054b50, 4);
    le(out, 0, 4);
    le(out, static_cast<uint32_t>(files.size()), 2);
    le(out, static_cast<uint32_t>(files.size()), 2);
    le(out, static_cast<uint32_t>(central.size()), 4);
    le(out, start, 4);
    le(out, 0, 2);
    return out;
}

std::string docxBytes(const Document& doc) {
    std::string body;
    std::vector<Figure> figures;
    for (const auto& b : doc.blocks) {
        std::string runs;
        const bool styled = b.kind == Block::Kind::Paragraph || b.kind == Block::Kind::Note;
        for (const auto& s : b.spans) runs += runXml(s, styled);
        switch (b.kind) {
            case Block::Kind::Title:
                body += paragraphXml("Title", runs);
                break;
            case Block::Kind::Subtitle:
                body += paragraphXml("Subtitle", runs);
                break;
            case Block::Kind::Heading:
                body += paragraphXml("Heading1", runs);
                break;
            case Block::Kind::Paragraph:
                body += paragraphXml("GameText", runs);
                break;
            case Block::Kind::Note:
                body += paragraphXml("GameNote", runs);
                break;
            case Block::Kind::Table:
                body += tableXml(b.table) + "<w:p/>";
                break;
            case Block::Kind::Diagram:
            case Block::Kind::Picture:
            case Block::Kind::Qr:
                if (auto f = figureOf(b, doc)) {
                    figures.push_back(std::move(*f));
                    body += paragraphXml("GameDiagram", figureXml(figures.back(), figures.size()));
                    if (!b.caption.empty() && b.kind != Block::Kind::Qr)
                        body += paragraphXml("GameDiagram", runXml({b.caption}, false));
                }
                break;
            case Block::Kind::Bars:
                for (const auto& bar : b.bars)
                    body += paragraphXml("GameText", runXml({bar.label + "  " + bar.value}, false));
                break;
            case Block::Kind::PageBreak:
                body += "<w:p><w:r><w:br w:type=\"page\"/></w:r></w:p>";
                break;
            case Block::Kind::Rule:
            case Block::Kind::Space:
                break;
        }
    }
    if (!figures.empty() && !doc.notice.line.empty())
        body += paragraphXml("GameNote", runXml({doc.notice.line}, false));
    const auto [w, h] = paperSize(doc.letter ? PageSetup::Paper::Letter : doc.setup.paper);
    const auto twips  = [](float points) { return static_cast<int>(points * 20 + 0.5f); };
    const int margin  = twips(doc.setup.margin);
    body += fmt::format(
        "<w:sectPr><w:pgSz w:w=\"{}\" w:h=\"{}\"/><w:pgMar w:top=\"{}\" w:right=\"{}\" w:bottom=\"{}\" "
        "w:left=\"{}\" w:header=\"400\" w:footer=\"400\" w:gutter=\"0\"/></w:sectPr>",
        twips(w), twips(h), margin, margin, margin, margin);
    const std::string head = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n";
    const std::string document =
        head +
        "<w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" "
        "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" "
        "xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\"><w:body>" +
        body + "</w:body></w:document>";
    std::string rels = head +
                       "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
                       "<Relationship Id=\"styles\" "
                       "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" "
                       "Target=\"styles.xml\"/>";
    for (std::size_t i = 1; i <= figures.size(); ++i)
        rels += fmt::format(
            "<Relationship Id=\"img{0}\" "
            "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image\" "
            "Target=\"media/image{0}.png\"/>",
            i);
    rels += "</Relationships>";
    std::vector<std::pair<std::string, std::string>> files = {
        {"[Content_Types].xml",
         head + "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default "
                "Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Default "
                "Extension=\"xml\" ContentType=\"application/xml\"/><Default Extension=\"png\" "
                "ContentType=\"image/png\"/><Override PartName=\"/word/document.xml\" "
                "ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
                "<Override PartName=\"/word/styles.xml\" "
                "ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml\"/><Override "
                "PartName=\"/docProps/core.xml\" "
                "ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/></Types>"},
        {"_rels/.rels",
         head +
             "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship "
             "Id=\"doc\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" "
             "Target=\"word/document.xml\"/><Relationship Id=\"core\" "
             "Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" "
             "Target=\"docProps/core.xml\"/></Relationships>"},
        {"docProps/core.xml",
         head +
             "<cp:coreProperties "
             "xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" "
             "xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><dc:title>" +
             xmlText(doc.title) + "</dc:title><dc:language>" + xmlText(doc.lang) +
             "</dc:language></cp:coreProperties>"},
        {"word/document.xml", document},
        {"word/styles.xml", stylesXml(doc)},
        {"word/_rels/document.xml.rels", rels},
    };
    for (std::size_t i = 0; i < figures.size(); ++i)
        files.emplace_back(fmt::format("word/media/image{}.png", i + 1), std::move(figures[i].png));
    return zipBytes(files);
}

std::string rtfText(const Document& doc) {
    const auto colour = [](Rgba c) { return fmt::format("\\red{}\\green{}\\blue{};", c.r, c.g, c.b); };
    std::string out  = "{\\rtf1\\ansi\\ansicpg1252\\uc1\\deff0{\\fonttbl{\\f0 " +
                       std::string(doc.setup.serif ? "Georgia" : "Calibri") + ";}}{\\colortbl;" + colour(MUTED_COLOUR) +
                       colour(COMMENT_COLOUR) + colour(VARIATION_COLOUR) + colour(ASSISTANT_COLOUR) + "}\n";
    const auto spans = [&](const std::vector<Span>& list) {
        std::string text;
        for (const auto& s : list) {
            const char* look = "";
            switch (runOf(s)) {
                case Run::Moves:
                    look = "\\b ";
                    break;
                case Run::Comment:
                    look = "\\cf2 ";
                    break;
                case Run::Variation:
                    look = "\\cf3 ";
                    break;
                case Run::Assistant:
                    look = "\\i\\cf4 ";
                    break;
                case Run::Text:
                    look = s.font == FontId::Italic ? "\\i " : "\\plain\\f0\\fs22 ";
                    break;
            }
            text += "{" + std::string(look) + rtfEscaped(s.text) + "}";
        }
        return text;
    };
    for (const auto& b : doc.blocks) {
        switch (b.kind) {
            case Block::Kind::Title:
                out += "{\\pard\\sa60\\f0\\fs36\\b " + rtfEscaped(textOf(b.spans)) + "\\par}\n";
                break;
            case Block::Kind::Subtitle:
                out += "{\\pard\\sa200\\f0\\fs22\\cf1 " + rtfEscaped(textOf(b.spans)) + "\\par}\n";
                break;
            case Block::Kind::Heading:
                out += "{\\pard\\sb200\\sa80\\keepn\\f0\\fs26\\b " + rtfEscaped(textOf(b.spans)) + "\\par}\n";
                break;
            case Block::Kind::Paragraph:
            case Block::Kind::Note:
                out += "{\\pard\\sa120\\f0\\fs22 " + spans(b.spans) + "\\par}\n";
                break;
            case Block::Kind::Diagram:
            case Block::Kind::Picture:
            case Block::Kind::Qr:
                if (const auto f = figureOf(b, doc)) {
                    const auto twips = [](float cm) { return static_cast<int>(cm / 2.54f * 1440); };
                    out += fmt::format("{{\\pard\\sa120\\qc{{\\pict\\pngblip\\picwgoal{}\\pichgoal{}\n", twips(f->cm_w),
                                       twips(f->cm_h)) +
                           hex(f->png) + "}\\par}\n";
                }
                break;
            case Block::Kind::Table:
                for (std::size_t r = 0; r <= b.table.rows.size(); ++r) {
                    std::string line;
                    for (std::size_t c = 0; c < b.table.head.size(); ++c) {
                        const std::string text = r == 0                           ? b.table.head[c]
                                                 : c < b.table.rows[r - 1].size() ? b.table.rows[r - 1][c].text
                                                                                  : std::string();
                        line += (c ? "\\tab " : "") + rtfEscaped(text);
                    }
                    out += "{\\pard\\f0\\fs20" + std::string(r == 0 ? "\\b " : " ") + line + "\\par}\n";
                }
                break;
            default:
                break;
        }
    }
    return out + "}";
}

std::string pastedHtml(const Document& doc) {
    const auto colour = [](Rgba c) { return fmt::format("#{:02x}{:02x}{:02x}", c.r, c.g, c.b); };
    std::string out;
    for (const auto& b : doc.blocks) {
        switch (b.kind) {
            case Block::Kind::Title:
                out += "<h1>" + xmlText(textOf(b.spans)) + "</h1>\n";
                break;
            case Block::Kind::Subtitle:
                out += "<p style=\"color:" + colour(MUTED_COLOUR) + "\">" + xmlText(textOf(b.spans)) + "</p>\n";
                break;
            case Block::Kind::Heading:
                out += "<h2>" + xmlText(textOf(b.spans)) + "</h2>\n";
                break;
            case Block::Kind::Paragraph:
            case Block::Kind::Note:
                out += "<p>";
                for (const auto& s : b.spans) {
                    const auto text = xmlText(s.text);
                    switch (runOf(s)) {
                        case Run::Moves:
                            out += "<b>" + text + "</b>";
                            break;
                        case Run::Comment:
                            out += "<span style=\"color:" + colour(COMMENT_COLOUR) + "\">" + text + "</span>";
                            break;
                        case Run::Variation:
                            out += "<span style=\"color:" + colour(VARIATION_COLOUR) + "\">" + text + "</span>";
                            break;
                        case Run::Assistant:
                            out += "<i style=\"color:" + colour(ASSISTANT_COLOUR) + "\">" + text + "</i>";
                            break;
                        case Run::Text:
                            out += text;
                            break;
                    }
                }
                out += "</p>\n";
                break;
            case Block::Kind::Diagram:
            case Block::Kind::Picture:
            case Block::Kind::Qr:
                if (const auto f = figureOf(b, doc))
                    out += fmt::format("<p><img width=\"{}\" alt=\"{}\" src=\"data:image/png;base64,{}\"></p>\n",
                                       static_cast<int>(f->cm_w / 2.54f * 96), xmlText(f->words), base64(f->png));
                break;
            case Block::Kind::Table:
                out += "<table>";
                for (std::size_t r = 0; r <= b.table.rows.size(); ++r) {
                    out += "<tr>";
                    for (std::size_t c = 0; c < b.table.head.size(); ++c)
                        out += r == 0 ? "<th>" + xmlText(b.table.head[c]) + "</th>"
                                      : "<td>" +
                                            xmlText(c < b.table.rows[r - 1].size() ? b.table.rows[r - 1][c].text
                                                                                   : std::string()) +
                                            "</td>";
                    out += "</tr>";
                }
                out += "</table>\n";
                break;
            default:
                break;
        }
    }
    return out;
}

std::string plainText(const Document& doc) {
    std::string out;
    for (const auto& b : doc.blocks) {
        std::string line;
        bool in_comment  = false;
        const auto close = [&] {
            if (!in_comment) return;
            while (!line.empty() && line.back() == ' ') line.pop_back();
            line += ") ";
            in_comment = false;
        };
        switch (b.kind) {
            case Block::Kind::Title:
            case Block::Kind::Subtitle:
            case Block::Kind::Heading:
            case Block::Kind::Paragraph:
            case Block::Kind::Note:
                for (const auto& s : b.spans) {
                    const auto run     = runOf(s);
                    const bool comment = run == Run::Comment || run == Run::Assistant;
                    if (comment && !in_comment) {
                        line += "(";
                        in_comment = true;
                    } else if (!comment) {
                        close();
                    }
                    line += s.text;
                }
                close();
                break;
            case Block::Kind::Table:
                for (std::size_t r = 0; r <= b.table.rows.size(); ++r) {
                    for (std::size_t c = 0; c < b.table.head.size(); ++c)
                        line += (c ? "\t" : "") + (r == 0                           ? b.table.head[c]
                                                   : c < b.table.rows[r - 1].size() ? b.table.rows[r - 1][c].text
                                                                                    : std::string());
                    line += '\n';
                }
                break;
            default:
                continue;
        }
        while (!line.empty() && (line.back() == ' ' || line.back() == '\n')) line.pop_back();
        if (!line.empty()) out += line + "\n";
        if (b.kind == Block::Kind::Subtitle) out += "\n";
    }
    return out;
}

}  // namespace fcg::publish
