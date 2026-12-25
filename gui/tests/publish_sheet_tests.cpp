// Positions published together (#214): solutions in words, a game's positions, a worksheet's pages.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include <study/pgn_reader.hpp>

#include "collections.hpp"
#include "export_sheet.hpp"
#include "publish_pdf.hpp"
#include "publish_sheet.hpp"
#include "test_support.hpp"

using namespace fcg;
using namespace fcg::publish;

namespace {

// The Opera game, Paris 1858.
const char* OPERA = R"([White "Morphy, Paul"]
[Black "Duke of Brunswick and Count Isouard"]
[Date "1858.??.??"]
[Result "1-0"]

1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 7. Qb3 Qe7 8. Nc3 c6 9. Bg5 b5 10. Nxb5 cxb5
11. Bxb5+ Nbd7 12. O-O-O Rd8 13. Rxd7 Rxd7 14. Rd1 Qe6 15. Bxd7+ Nxd7 16. Qb8+ Nxb8 17. Rd8# 1-0
)";

const char* MATE_IN_2  = "4rk2/p4q2/1p3Q1b/8/1p5N/2P1p3/P3P3/2K5 w - - 1 44";
const char* BLACK_PINS = "b6k/8/1Q4p1/4q2p/5r1P/P1N3R1/1PP3PK/8 b - - 4 35";

std::vector<SheetPosition> exercises(std::size_t n) {
    std::vector<SheetPosition> out;
    for (std::size_t i = 0; i < n; ++i) {
        Exercise e;
        e.fen   = i % 2 ? BLACK_PINS : MATE_IN_2;
        e.lines = {i % 2 ? std::vector<std::string>{"f4h4", "h2g1", "e5e1"}
                         : std::vector<std::string>{"h4g6", "f8g8", "f6h8"}};
        out.push_back(sheetPosition(e, {}));
    }
    return out;
}

std::string textOf(const Page& page) {
    std::string all;
    for (const auto& t : page.texts) all += t.text + "\n";
    return all;
}

DocumentLook look() {
    DocumentLook l;
    static const auto shapes = PieceShapes::make(appearance::builtInPieces("cburnett"));
    l.pieces                 = shapes;
    l.notice                 = piecesNotice("cburnett");
    return l;
}

}  // namespace

TEST_CASE("worksheet: a solution in words, numbered from 1, from the side to move; what does not play is left out") {
    CHECK(solutionText(MATE_IN_2, {"h4g6", "f8g8", "f6h8"}) == "1.Ng6+ Kg8 2.Qh8#");
    CHECK(solutionText(BLACK_PINS, {"f4h4", "h2g1", "e5e1"}) == "1…Rxh4+ 2.Kg1 Qe1#");
    CHECK(solutionText(MATE_IN_2, {"h4g6", "a1a2"}) == "1.Ng6+");
    CHECK(solutionText(MATE_IN_2, {}).empty());

    const auto all = exercises(2);
    CHECK(all[0].level == 2);
    CHECK(all[0].prompt == "Mate in 2");
    CHECK(all[1].spec.side == chess::Color::BLACK);

    // Moves to find, any of them; moves to avoid; nothing known.
    Exercise best;
    best.fen  = "4k3/8/8/8/8/8/4R3/4K3 w - - 0 1";
    best.best = {"e2e7", "e2a2"};
    CHECK(sheetPosition(best, {}).solution == "1.Re7+ or 1.Ra2");
    Exercise avoid;
    avoid.fen   = best.fen;
    avoid.avoid = {"e2e7"};
    CHECK(sheetPosition(avoid, {}).solution == "Any good move but 1.Re7+");
    Exercise none;
    none.fen = best.fen;
    CHECK(sheetPosition(none, {}).solution.empty());
    CHECK(sheetPosition(none, {}).level == 0);
}

TEST_CASE("worksheet: a game's positions every three moves, and its last") {
    const auto read = study::readPgnGame(OPERA);
    REQUIRE(read.tree);
    const auto& game = read.tree->main;
    const auto plies = everyMoves(game, false, 3);
    CHECK(plies == std::vector<int>{6, 12, 18, 24, 30, 33});
    CHECK(everyMoves(game, false, 100) == std::vector<int>{33});
    CHECK(everyMoves(ReplayGame{}, false, 3).empty());
    const auto positions = gamePositions(game, false, nullptr, plies, {});
    REQUIRE(positions.size() == 6);
    CHECK(positions[0].caption == "After 3…Bg4");
    CHECK(positions[0].number == "03");
    CHECK(positions[5].caption == "After 17.Rd8#");
    REQUIRE(positions[5].spec.last_move);
    // Two positions of one move have two names.
    const auto both = gamePositions(game, false, nullptr, {11, 12}, {});
    REQUIRE(both.size() == 2);
    CHECK(both[0].number != both[1].number);
}

TEST_CASE("worksheet: its orders: the easy first, those without a solution last; a shuffle the same for its number") {
    auto list     = exercises(9);
    list[0].level = 3;
    list[1].level = 0;
    list[2].level = 1;
    auto easy     = list;
    orderPositions(easy, SheetOrder::EasyFirst, 0);
    CHECK(easy.front().level == 1);
    CHECK(easy.back().level == 0);
    for (std::size_t i = 0; i < list.size(); ++i) list[i].number = std::to_string(i);
    const auto numbers = [&](uint32_t seed) {
        auto one = list;
        orderPositions(one, SheetOrder::Shuffled, seed);
        std::vector<std::string> n;
        for (const auto& p : one) n.push_back(p.number);
        return n;
    };
    CHECK(numbers(1) == numbers(1));
    CHECK(numbers(1) != numbers(2));
    const auto n = numbers(1);
    CHECK(std::set<std::string>(n.begin(), n.end()).size() == 9);
}

TEST_CASE("worksheet: its pages: every position once, nothing outside the page or over another, for each layout") {
    const auto positions = exercises(13);
    for (const bool letter : {false, true})
        for (const int per_page : {4, 6, 9, 12})
            for (const auto solutions : {SolutionsAt::End, SolutionsAt::Qr, SolutionsAt::None}) {
                CAPTURE(letter);
                CAPTURE(per_page);
                CAPTURE(static_cast<int>(solutions));
                SheetOptions o;
                o.title     = "Wednesday, second group";
                o.setup.paper = letter ? PageSetup::Paper::Letter : PageSetup::Paper::A4;
                o.per_page  = per_page;
                o.solutions = solutions;
                o.levels = o.prompts = true;
                const auto pages     = sheetPages(positions, o, look());
                const auto sheets = (13 + static_cast<std::size_t>(per_page) - 1) / static_cast<std::size_t>(per_page);
                CHECK(pages.size() >= sheets + (solutions == SolutionsAt::End ? 1 : 0));
                std::size_t drawn = 0;
                for (const auto& page : pages) {
                    drawn += page.diagrams.size();
                    for (const auto& d : page.diagrams) {
                        CHECK(d.board > 90);
                        CHECK(d.x >= 40);
                        CHECK(d.x + d.board <= page.width - 40);
                        CHECK(d.y + d.board <= page.height - 58);
                        CHECK(d.spec.flipped == (d.spec.side == chess::Color::BLACK));
                    }
                    for (std::size_t a = 0; a < page.diagrams.size(); ++a)
                        for (std::size_t b = a + 1; b < page.diagrams.size(); ++b) {
                            const auto &p = page.diagrams[a], &q = page.diagrams[b];
                            CHECK((p.x + p.board <= q.x || q.x + q.board <= p.x || p.y + p.board <= q.y ||
                                   q.y + q.board <= p.y));
                        }
                    // The QR codes' modules under their own diagram, not over another's.
                    for (const auto& r : page.rects)
                        for (const auto& d : page.diagrams)
                            CHECK((r.x + r.w <= d.x + 0.01f || r.x >= d.x + d.board - 0.01f ||
                                   r.y + r.h <= d.y + 0.01f || r.y >= d.y + d.board - 0.01f));
                    for (const auto& t : page.texts) {
                        CHECK(t.x >= 20);
                        CHECK(t.x + textWidth(t.text, t.font, t.size) <= page.width - 20);
                    }
                }
                CHECK(drawn == 13);
                CHECK((textOf(pages[0]).find("Name") != std::string::npos));
                // The solutions apart, never beside the exercises.
                CHECK(textOf(pages[0]).find("Qh8#") == std::string::npos);
                std::string rest;
                for (std::size_t i = sheets; i < pages.size(); ++i) rest += textOf(pages[i]);
                CHECK((rest.find("Qh8#") != std::string::npos) == (solutions == SolutionsAt::End));
                const bool coded = !pages[0].rects.empty() && pages[0].rects.size() > 200;
                CHECK(coded == (solutions == SolutionsAt::Qr));
            }
}

TEST_CASE("worksheet: a page of diagrams says where each comes from and asks nothing; its PDF opens") {
    const auto read = study::readPgnGame(OPERA);
    REQUIRE(read.tree);
    const auto positions = gamePositions(read.tree->main, false, nullptr, everyMoves(read.tree->main, false, 3), {});
    SheetOptions o;
    o.title          = "Morphy – Brunswick, 1858";
    o.captions       = true;
    const auto pages = sheetPages(positions, o, look());
    REQUIRE(pages.size() == 1);
    const auto text = textOf(pages[0]);
    CHECK(text.find("After 17.Rd8#") != std::string::npos);
    CHECK(text.find("Name") == std::string::npos);
    CHECK(text.find("to play") == std::string::npos);
    CHECK_FALSE(pages[0].diagrams[0].spec.flipped);
    const auto pdf = pdfBytes(pages, look().pieces.get(), {o.title, "en", ""});
    CHECK(pdf.rfind("%PDF-", 0) == 0);
    // No position: a page that says its title.
    CHECK(sheetPages({}, o, look()).size() == 1);
}

// ---------------------------------------------------------------------------------------------------------------------
// The pages' layout (#221)

namespace {

Document story(int paragraphs) {
    Document d;
    d.title  = "Morphy – Brunswick";
    d.header = "Morphy – Brunswick · Paris 1858";
    d.blocks.push_back(title(d.title));
    for (int i = 0; i < paragraphs; ++i)
        d.blocks.push_back(
            paragraph("Un comentario sobre la partida, y luego otro: Ефим, Ł, ♘f3 and a few words more."));
    return d;
}

}  // namespace

TEST_CASE("page layout: the papers, the margins, the binding at the inner edge, nothing outside them") {
    for (const auto paper : {PageSetup::Paper::A4, PageSetup::Paper::Letter, PageSetup::Paper::A5})
        for (const float margin : {28.0f, 42.0f, 62.0f})
            for (const bool binding : {false, true})
                for (const bool serif : {false, true}) {
                    auto d           = story(60);
                    d.columns        = 2;
                    d.setup.paper    = paper;
                    d.setup.margin   = margin;
                    d.setup.binding  = binding;
                    d.setup.serif    = serif;
                    const auto pages = layOut(d);
                    REQUIRE(pages.size() > 1);
                    for (std::size_t i = 0; i < pages.size(); ++i) {
                        const auto& p   = pages[i];
                        const auto size = paperSize(paper);
                        CHECK(p.width == size[0]);
                        const float left  = margin + (binding && i % 2 == 0 ? PAGE_BIND : 0.0f);
                        const float right = p.width - margin - (binding && i % 2 == 1 ? PAGE_BIND : 0.0f);
                        for (const auto& t : p.texts) {
                            CHECK(t.x >= left - 0.5f);
                            CHECK(t.x + textWidth(t.text, t.font, t.size) <= right + 0.5f);
                            CHECK((t.font >= FontId::Serif) == serif);
                            CHECK(t.y < p.height);
                        }
                    }
                }
}

TEST_CASE("page layout: a header and the page numbers on every page, the text's size, large print longer") {
    auto d             = story(30);
    const auto normal  = layOut(d);
    d.setup.head_left  = "Club d'échecs";
    d.setup.head_right = "2026.12.25";
    const auto headed  = layOut(d);
    REQUIRE(headed.size() == normal.size());  // in the margin: the text keeps its room
    for (const auto& p : headed) {
        CHECK(textOf(p).find("Club d'échecs") != std::string::npos);
        CHECK(textOf(p).find("2026.12.25") != std::string::npos);
        CHECK(textOf(p).find("Paris 1858") == std::string::npos);  // in place of the document's own
    }
    CHECK(textOf(normal[0]).find("1 / ") != std::string::npos);
    d.setup.numbers = false;
    CHECK(textOf(layOut(d)[0]).find("1 / ") == std::string::npos);
    d.setup.scale = 14.0f / 9.5f;
    CHECK(layOut(d).size() > normal.size());
}

TEST_CASE("page layout: a PDF set in Source Serif embeds it, a sign it lacks taken from Inter; worksheets too") {
    auto d         = story(3);
    d.setup.serif  = true;
    const auto pdf = pdfBytes(layOut(d), nullptr, {d.title, "en", "", ""});
    CHECK(pdf.find("+SourceSerif4-Regular") != std::string::npos);
    CHECK(pdf.find("+SourceSerif4-Semibold") != std::string::npos);
    SheetOptions o;
    o.title          = "Exercises";
    o.setup.serif    = true;
    o.setup.paper    = PageSetup::Paper::A5;
    o.setup.binding  = true;
    const auto pages = sheetPages(exercises(8), o, look());
    for (const auto& p : pages)
        for (const auto& t : p.texts) CHECK(t.x + textWidth(t.text, t.font, t.size) <= p.width - 20);
}

TEST_CASE("page layout: each kind of document keeps its style; one of the user's under its name") {
    ExportSettings s;
    s.columns = 1;  // chosen before there were styles
    CHECK(pageStyle(s, "game").columns == 1);
    auto style  = pageStyle(s, "game");
    style.serif = true;
    CHECK_FALSE(keepPageStyle(s, style, "normal"));
    CHECK_FALSE(keepPageStyle(s, style, ""));
    CHECK(keepPageStyle(s, style, "Club"));
    style.size = 11;
    CHECK(keepPageStyle(s, style, "Club"));
    REQUIRE(s.page_styles.size() == 1);
    CHECK(keptPageStyle(s, "Club")->size == 11);
    s.pages["game"]  = *keptPageStyle(s, "Club");
    s.pages["sheet"] = readyPageStyles()[2];
    const auto back  = nlohmann::json::parse(nlohmann::json(s).dump()).get<ExportSettings>();
    CHECK(back.pages == s.pages);
    CHECK(back.page_styles == s.page_styles);
    CHECK(pageStyle(back, "sheet").name == "large");
    // What a file written by hand may hold.
    s.pages["game"].size = 900;
    CHECK(pageStyle(s, "game").size <= 18);
}
