// A game for a word processor, in plain text, as tables of theory and on score sheets (#221).

#include <doctest/doctest.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <string_view>

#include <stb_image.h>
#include <study/pgn_reader.hpp>

#include "i18n.hpp"
#include "lichess_share.hpp"
#include "publish_tables.hpp"
#include "publish_word.hpp"

using namespace fcg;
using namespace fcg::publish;

namespace {

const char* OPERA = R"([White "Morphy, Paul"]
[Black "Brunswick & <Isouard>"]
[Date "1858.??.??"]
[Result "1-0"]

1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 7. Qb3 {A double threat.} 7... Qe7 (7... Bc5
8. Bxf7+) 8. Nc3 c6 9. Bg5 b5 {[#]} 10. Nxb5 cxb5 11. Bxb5+ Nbd7 12. O-O-O Rd8 13. Rxd7 Rxd7 14. Rd1 Qe6 15. Bxd7+
Nxd7 16. Qb8+ Nxb8 17. Rd8# 1-0
)";

GameTree treeOf(const char* pgn) {
    const auto read = study::readPgnGame(pgn);
    REQUIRE(read.tree);
    return *read.tree;
}

Document document(GamePrintOptions::Letters letters = GamePrintOptions::Letters::Interface, std::string qr = {}) {
    static const auto shapes = PieceShapes::make(appearance::builtInPieces("cburnett"));
    PrintGame g;
    g.tree = treeOf(OPERA);
    GamePrintOptions o;
    o.columns  = 1;
    o.diagrams = DiagramsAt::MarkedComments;
    o.letters  = letters;
    o.qr       = std::move(qr);
    DocumentLook look;
    look.pieces = shapes;
    look.notice = piecesNotice("cburnett");
    return gameDocument(g, o, look);
}

uint32_t number(std::string_view b, std::size_t at, int bytes) {
    uint32_t v = 0;
    for (int i = 0; i < bytes; ++i) v |= static_cast<uint32_t>(static_cast<unsigned char>(b[at + i])) << (8 * i);
    return v;
}

// The files of a zip, by its central directory, inflated.
std::map<std::string, std::string> unzip(const std::string& zip) {
    std::map<std::string, std::string> files;
    const auto end = zip.rfind("PK\x05\x06");
    REQUIRE(end != std::string::npos);
    const auto count = number(zip, end + 10, 2);
    std::size_t at   = number(zip, end + 16, 4);
    for (uint32_t i = 0; i < count; ++i) {
        REQUIRE(zip.compare(at, 4, "PK\x01\x02") == 0);
        const auto method = number(zip, at + 10, 2), packed = number(zip, at + 20, 4), size = number(zip, at + 24, 4);
        const auto name_n = number(zip, at + 28, 2), local = number(zip, at + 42, 4);
        const auto name   = zip.substr(at + 46, name_n);
        const auto data   = zip.substr(local + 30 + number(zip, local + 26, 2) + number(zip, local + 28, 2), packed);
        std::string bytes = data;
        if (method == 8) {
            bytes.resize(size);
            const int n = stbi_zlib_decode_noheader_buffer(bytes.data(), static_cast<int>(size), data.data(),
                                                           static_cast<int>(data.size()));
            CHECK(n == static_cast<int>(size));
        }
        files[name] = bytes;
        at += 46 + name_n;
    }
    return files;
}

// Every element of an XML text closed in its order; how many of each.
std::map<std::string, int> elements(const std::string& xml) {
    std::map<std::string, int> count;
    std::vector<std::string> open;
    for (std::size_t at = xml.find('<'); at != std::string::npos; at = xml.find('<', at + 1)) {
        const auto end = xml.find('>', at);
        REQUIRE(end != std::string::npos);
        const auto tag = xml.substr(at + 1, end - at - 1);
        if (tag[0] == '?') continue;
        const auto name = tag.substr(tag[0] == '/' ? 1 : 0, tag.find_first_of(" /", 1) - (tag[0] == '/' ? 1 : 0));
        if (tag[0] == '/') {
            REQUIRE_FALSE(open.empty());
            CHECK(open.back() == name);
            open.pop_back();
        } else {
            ++count[name];
            if (tag.back() != '/') open.push_back(name);
        }
    }
    CHECK(open.empty());
    return count;
}

}  // namespace

TEST_CASE("word: a .docx: its parts, its XML closed, its styles, its diagram a picture with its position in words") {
    const auto files = unzip(docxBytes(document({}, "https://lichess.org/analysis/pgn/e4")));
    for (const char* part : {"[Content_Types].xml", "_rels/.rels", "word/document.xml", "word/styles.xml",
                             "word/_rels/document.xml.rels", "docProps/core.xml", "word/media/image1.png"})
        CHECK_MESSAGE(files.count(part), part);
    for (const auto& [name, bytes] : files)
        if (name.find(".xml") != std::string::npos || name.find(".rels") != std::string::npos) (void)elements(bytes);
    const auto& body = files.at("word/document.xml");
    CHECK(body.find("Brunswick &amp; &lt;Isouard&gt;") != std::string::npos);
    CHECK(body.find("<w:rStyle w:val=\"GameMoves\"/>") != std::string::npos);
    CHECK(body.find("<w:rStyle w:val=\"GameComment\"/></w:rPr><w:t xml:space=\"preserve\">A double threat.") !=
          std::string::npos);
    CHECK(body.find("rn2kb1r/p3qppp/2p2n2/1p2p1B1/2B1P3/1QN5/PPP2PPP/R3K2R") != std::string::npos);
    CHECK(elements(body)["w:drawing"] == 2);  // the QR code and the diagram
    for (const char* style : {"GameMoves", "GameComment", "GameVariation", "GameText", "Title"})
        CHECK(files.at("word/styles.xml").find("w:styleId=\"" + std::string(style) + "\"") != std::string::npos);
    int w = 0, h = 0, n = 0;
    const auto& png = files.at("word/media/image2.png");
    REQUIRE(
        stbi_info_from_memory(reinterpret_cast<const stbi_uc*>(png.data()), static_cast<int>(png.size()), &w, &h, &n));
    CHECK(w == 960);
    // The same document, the same file.
    CHECK(docxBytes(document()) == docxBytes(document()));
}

TEST_CASE("word: what is pasted: RTF in plain ASCII with its pictures, HTML with them inside") {
    const auto rtf = rtfText(document(GamePrintOptions::Letters::Figurines));
    CHECK(rtf.rfind("{\\rtf1", 0) == 0);
    int depth = 0, least = 1;
    for (std::size_t i = 0; i < rtf.size(); ++i) {
        CHECK(static_cast<unsigned char>(rtf[i]) < 0x80);
        if (rtf[i] == '\\') {
            ++i;
            continue;
        }
        depth += rtf[i] == '{' ? 1 : rtf[i] == '}' ? -1 : 0;
        if (i + 1 < rtf.size()) least = std::min(least, depth);
    }
    CHECK(depth == 0);
    CHECK(least == 1);
    CHECK(rtf.find("\\pngblip") != std::string::npos);
    CHECK(rtf.find("\\u9816?f3") != std::string::npos);  // a knight
    const auto html = pastedHtml(document());
    CHECK(html.find("<b>Nf3 </b>") != std::string::npos);
    CHECK(html.find("src=\"data:image/png;base64,iVBOR") != std::string::npos);
    CHECK(html.find("<Isouard>") == std::string::npos);
}

TEST_CASE("word: plain text: the comments between parentheses, no code of a PGN") {
    const auto text = plainText(document());
    CHECK(text.find("7.Qb3 (A double threat.) 7…Qe7 (7…Bc5 8.Bxf7+) 8.Nc3") != std::string::npos);
    CHECK(text.find('[') == std::string::npos);
    CHECK(text.find("17.Rd8# 1-0") != std::string::npos);
    CHECK(plainText(document(GamePrintOptions::Letters::Figurines)).find("2.♘f3") != std::string::npos);
    CHECK(sanIn(GamePrintOptions::Letters::Figurines, "bxc8=Q+") == "bxc8=♕+");
    CHECK(sanIn(GamePrintOptions::Letters::Figurines, "O-O") == "O-O");
}

TEST_CASE("a game's address: its moves, nothing else, what an address would lose left out") {
    const auto tree = treeOf(OPERA);
    std::vector<std::string> sans;
    for (const auto& m : tree.main.moves) sans.push_back(m.san);
    const auto url = lichess::gameUrl(sans);
    CHECK(url.find("/analysis/pgn/e4_e5_Nf3_d6_") != std::string::npos);
    CHECK(url.find("Bxb5_Nbd7_O-O-O_") != std::string::npos);
    CHECK(url.find('+') == std::string::npos);
    CHECK(url.find("Morphy") == std::string::npos);
    CHECK(lichess::gameUrl({}).empty());
    CHECK(lichess::gameUrl(std::vector<std::string>(2000, "Nf3")).empty());
}

TEST_CASE("theory: a row a line, what a row shares with the one above not said again, the notes, a gap") {
    const auto tree = treeOf(R"([White "Italian"]

1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 (5. d4 exd4 6. cxd4 Bb4+ 7. Bd2 {Quiet.} (7. Nc3 Nxe4 {White gives a
pawn for quicker development, which is worth knowing.})) 5... d6 6. O-O *
)");
    CHECK(theoryLines(tree) == 3);
    std::optional<study::Coverage> cover;
    cover.emplace();
    study::RepertoireGap gap;
    gap.line = {"e4", "e5", "Nf3", "Nc6", "Bc4"};
    gap.move = "Be7";
    cover->gaps.push_back(gap);
    const auto d = theoryDocument("Italian", chess::Color::WHITE, tree, cover, {}, {});
    CHECK(d.landscape);
    std::vector<const Block*> tables;
    std::string notes;
    for (const auto& b : d.blocks) {
        if (b.kind == Block::Kind::Table) tables.push_back(&b);
        if (b.kind == Block::Kind::Note) notes += b.spans[0].text + "\n";
    }
    REQUIRE(tables.size() == 1);
    const auto& t = tables[0]->table;
    REQUIRE(t.rows.size() == 4);
    // From the position after 3.Bc4, where the lines and the gap part: Black to move.
    CHECK(t.head[1] == "3");
    CHECK(t.rows[0][1].text == "… Bc5");
    CHECK(t.rows[0][2].text == "c3 Nf6");
    CHECK(t.rows[1][2].text == "…");
    CHECK(t.rows[1][3].text == "d4 exd4");
    CHECK(t.rows[2][3].text == "…");
    CHECK(t.rows[1].back().text == "Quiet.");
    CHECK(t.rows[2].back().text == "¹");
    CHECK(notes.find("¹ White gives a pawn") != std::string::npos);
    CHECK(t.rows[3][1].text == "… Be7");
    CHECK(t.rows[3][2].text == "?");
    // A line alone: one row, from the first move.
    const auto alone = theoryDocument("One", chess::Color::WHITE, treeOf("1. e4 e5 *"), {}, {}, {});
    CHECK(std::count_if(alone.blocks.begin(), alone.blocks.end(),
                        [](const Block& b) { return b.kind == Block::Kind::Table; }) == 1);
}

TEST_CASE("theory: a large repertoire in several tables, each line in one of them") {
    // Ten other first moves of White's, each with three answers.
    const char* first[] = {"a3", "b3", "c3", "d3", "e3", "f3", "g3", "h3", "a4", "b4"};
    std::string pgn     = "1. e4 ";
    for (const char* m : first)
        pgn += std::string("(1. ") + m + " d5 2. Nf3) (1. " + m + " e5 2. Nf3) (1. " + m + " c5 2. Nf3) ";
    const auto tree  = treeOf((pgn + "1... e5 *").c_str());
    const auto lines = theoryLines(tree);
    CHECK(lines == 31);
    const auto rows = [&](const Document& d) {
        std::size_t n = 0, tables = 0;
        for (const auto& b : d.blocks)
            if (b.kind == Block::Kind::Table) {
                n += b.table.rows.size();
                ++tables;
            }
        return std::pair{n, tables};
    };
    const auto many = rows(theoryDocument("Many", chess::Color::WHITE, tree, {}, {}, {}));
    CHECK(many.first == lines);
    CHECK(many.second == 11);
    TheoryOptions one;
    one.one_table = true;
    CHECK(rows(theoryDocument("Many", chess::Color::WHITE, tree, {}, one, {})) == std::pair{lines, std::size_t{1}});
}

TEST_CASE("score sheets: blank, with names, filled; a long game goes on on another; nothing out of the page") {
    ScoreSheet blank;
    blank.event      = "Winter Open";
    ScoreSheet named = blank;
    named.round      = "Round 5";
    named.white      = "A player with a name that is a good deal longer than the line of a sheet can take in full";
    named.black      = "Vidal, Marc";
    ScoreSheet full  = named;
    full.result      = "1-0";
    for (int i = 0; i < 131; ++i) full.moves.push_back("Nbxd7+");
    for (const auto paper : {PageSetup::Paper::A4, PageSetup::Paper::Letter})
        for (const bool two_up : {true, false})
            for (const bool times : {true, false})
                for (const int moves : {40, 60, 80}) {
                    ScoreSheetOptions o;
                    o.setup.paper    = paper;
                    o.two_up         = two_up;
                    o.times          = times;
                    o.moves          = moves;
                    const auto pages = scoreSheetPages({blank, named, full}, o);
                    const int sheets = 2 + (moves == 40 ? 2 : moves == 60 ? 2 : 1);
                    CHECK(pages.size() == static_cast<std::size_t>(two_up ? (sheets + 1) / 2 : sheets));
                    std::size_t written = 0;
                    for (const auto& p : pages) {
                        CHECK((p.width > p.height) == two_up);
                        for (const auto& t : p.texts) {
                            written += t.text == "Nbxd7+";
                            CHECK(t.x >= 0);
                            CHECK(t.x + textWidth(t.text, t.font, t.size) <= p.width);
                            CHECK(t.y <= p.height);
                        }
                        for (const auto& l : p.lines) CHECK(l.y1 <= p.height);
                    }
                    CHECK(written == 131);
                }
}
