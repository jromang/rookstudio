// The catalogue of the named openings (#176, mockup M23, board 1), the Openings page's Catalogue part: Lichess's names
// (study/opening_catalogue.hpp) by family, the families by ECO letter with their number of named variations, the chosen
// family's variations as a tree (each under the one its moves come from, with its ECO code, its moves after its
// parent's, its games in the databases' trees), and the variation chosen on a board with what it leads to: the study
// Board (Enter), its games in the Databases list, its opening report (#91), the active repertoire. A search by a name
// or by moves (Ctrl+F), the keys ↑ ↓ → ← and Enter; Ctrl+K finds each opening by its words ("Opening: …"). And the name
// of the Board's opening, under the board and in the Tree tab, whatever the tree's source.

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner, ClearActiveID

#include <study/opening_catalogue.hpp>
#include <study/scan_board.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "dossier.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "repairs.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

using Place = study::OpeningCatalogue::Place;

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The catalogue of the table the program has (the dossier's and the opening report's), made once.
const study::OpeningCatalogue& openingsCatalogue() {
    static const study::OpeningCatalogue made(dossierOpenings());
    return made;
}

// Moves from the ply `from` as the notation writes them, in the interface's letters: "3…c5 4.Nf3".
std::string movesText(const std::vector<std::string>& moves, std::size_t from) {
    std::string out;
    for (std::size_t i = from; i < moves.size(); ++i) {
        if (!out.empty()) out += ' ';
        if (i % 2 == 0)
            out += fmt::format("{}.", i / 2 + 1);
        else if (i == from)
            out += fmt::format("{}…", i / 2 + 1);
        out += localSan(moves[i]);
    }
    return out;
}

// Moves broken into lines of `width` between moves only, never inside one ("6." left alone at a line's end).
std::string wrappedMoves(const std::string& text, float width) {
    std::string out, line;
    for (std::size_t at = 0; at < text.size();) {
        auto end = text.find(' ', at);
        if (end == std::string::npos) end = text.size();
        const auto word = text.substr(at, end - at);
        at              = end + 1;
        const auto with = line.empty() ? word : line + " " + word;
        if (!line.empty() && ImGui::CalcTextSize(with.c_str()).x > width) {
            out += (out.empty() ? "" : "\n") + line;
            line = word;
        } else {
            line = with;
        }
    }
    if (!line.empty()) out += (out.empty() ? "" : "\n") + line;
    return out;
}

// `text` cut with "…" to fit `width`.
std::string fitted(std::string text, float width) {
    if (ImGui::CalcTextSize(text.c_str()).x <= width) return text;
    while (!text.empty() && ImGui::CalcTextSize((text + "…").c_str()).x > width) {
        text.pop_back();
        while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) text.pop_back();
        if (!text.empty() && static_cast<unsigned char>(text.back()) >= 0xC0) text.pop_back();
    }
    return text + "…";
}

// A button as wide as the column, its label at its left; filled with the accent for the main gesture.
bool wideButton(const char* label, bool primary, bool enabled = true) {
    const ui::Disabled disabled(!enabled);
    ui::StyleVar align(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.0f, 0.5f));
    ui::StyleColor colours;
    if (primary) {
        colours.push(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
        colours.push(ImGuiCol_ButtonHovered,
                     ImGui::ColorConvertU32ToFloat4(ui::mix(ui::ACCENT, IM_COL32_WHITE, 0.15f)));
        colours.push(ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4(ui::mix(ui::ACCENT, IM_COL32_BLACK, 0.15f)));
        colours.push(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
    }
    return ImGui::Button(label, ImVec2(-FLT_MIN, 0));
}

// A paragraph of muted text, wrapped at `width` from the cursor; its height when `measure`, nothing drawn.
float note(const char* text, float width, bool measure = false) {
    if (measure) return ImGui::CalcTextSize(text, nullptr, false, width).y + ImGui::GetStyle().ItemSpacing.y;
    const ui::TextWrap wrap(ImGui::GetCursorPosX() + width);
    ImGui::TextDisabled("%s", text);
    return 0;
}

constexpr const char* LETTERS[] = {"A", "B", "C", "D", "E"};

// The variations of a family the catalogue lists: all of them, or those the search shows.
std::vector<std::size_t> rowsOf(const study::CatalogueFamily& family, const std::vector<char>* shown) {
    std::vector<std::size_t> rows;
    rows.reserve(family.variations.size());
    for (std::size_t v = 0; v < family.variations.size(); ++v)
        if (!shown || (*shown)[v]) rows.push_back(v);
    return rows;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The search, and the variation chosen

void App::catalogueSearch() {
    auto& s = catalogue_;
    const std::string text(s.query.data());
    if (text == s.query_of) return;
    s.query_of = text;
    s.parsed   = study::catalogueQuery(text);
    s.shown.clear();
    s.found.clear();
    s.scroll = true;  // the search cleared too: the variation chosen stays in view (#243)
    if (s.parsed.empty()) return;
    const auto& c = openingsCatalogue();
    s.shown.resize(c.families().size());
    s.found.assign(c.families().size(), 0);
    for (std::size_t f = 0; f < c.families().size(); ++f) {
        const auto& family = c.families()[f];
        auto& shown        = s.shown[f];
        shown.assign(family.variations.size(), 0);
        // Those it finds, and those they are under (the parents come first: walked from the end, each marks its own).
        for (std::size_t v = family.variations.size(); v-- > 0;) {
            const auto& variation = family.variations[v];
            if (study::matches(c, variation, s.parsed)) {
                shown[v] = 2;
                ++s.found[f];
            }
            if (shown[v] && variation.parent >= 0 && !shown[static_cast<std::size_t>(variation.parent)])
                shown[static_cast<std::size_t>(variation.parent)] = 1;
        }
    }
    // The family that has the most of them, its first one found.
    const auto most = std::max_element(s.found.begin(), s.found.end());
    if (*most > 0 && static_cast<std::size_t>(most - s.found.begin()) != s.family) {
        s.family    = static_cast<std::size_t>(most - s.found.begin());
        s.variation = 0;
    }
    if (s.found[s.family] > 0 && s.shown[s.family][s.variation] != 2) {
        const auto& shown = s.shown[s.family];
        s.variation       = static_cast<std::size_t>(std::find(shown.begin(), shown.end(), 2) - shown.begin());
    }
}

void App::catalogueLists() {
    auto& s       = catalogue_;
    const auto& c = openingsCatalogue();
    // The families listed: those of the ECO letter chosen, those the search finds (the most found first).
    const bool searching = !s.shown.empty();
    s.listed.clear();
    for (std::size_t f = 0; f < c.families().size(); ++f) {
        if (s.letter > 0 && !(c.families()[f].letters & (1 << (s.letter - 1)))) continue;
        if (searching && s.found[f] == 0) continue;
        s.listed.push_back(f);
    }
    if (searching)
        std::stable_sort(s.listed.begin(), s.listed.end(),
                         [&](std::size_t a, std::size_t b) { return s.found[a] > s.found[b]; });
    if (!s.listed.empty() && std::find(s.listed.begin(), s.listed.end(), s.family) == s.listed.end()) {
        s.family    = s.listed.front();
        s.variation = 0;
    }
    // The chosen family's variations; the one chosen among them, else the first the search finds.
    s.rows.clear();
    if (s.listed.empty()) return;
    s.rows = rowsOf(c.families()[s.family], searching ? &s.shown[s.family] : nullptr);
    if (!s.rows.empty() && std::find(s.rows.begin(), s.rows.end(), s.variation) == s.rows.end()) {
        s.variation = s.rows.front();
        if (searching) {
            const auto& shown = s.shown[s.family];
            s.variation       = static_cast<std::size_t>(std::find(shown.begin(), shown.end(), 2) - shown.begin());
        }
    }
}

void App::showCatalogue(std::optional<Place> chosen) {
    page_          = Page::Openings;
    openings_part_ = OpeningsPart::Catalogue;
    catalogueSearch();
    if (chosen) catalogueChoose(*chosen);
}

void App::catalogueChoose(Place place) {
    auto& s = catalogue_;
    catalogueSearch();
    // The search cleared, or the ECO letter, when they hide it.
    if (!s.shown.empty() && !s.shown[place.family][place.variation]) {
        s.query.fill(0);
        catalogueSearch();
    }
    const auto& family = openingsCatalogue().families()[place.family];
    if (s.letter > 0 && !(family.letters & (1 << (s.letter - 1)))) s.letter = 0;
    s.family        = place.family;
    s.variation     = place.variation;
    s.in_variations = true;
    s.scroll        = true;
}

uint64_t App::catalogueGames(std::size_t entry) const {
    uint64_t n = 0;
    for (const auto& base : catalogue_.games)
        if (entry < base.size()) n += base[entry];
    return n;
}

void App::pollCatalogueGames() {
    auto& s      = catalogue_;
    auto& shelf_ = shelf();
    // The databases of the Tree tab's "My databases", whose trees cover their games.
    std::vector<study::TreeBase> bases;
    std::vector<std::size_t> indexes;
    std::string of;
    for (std::size_t i = 0; i < shelf_.entries().size(); ++i) {
        const auto& e = shelf_.entries()[i];
        if (e.source || tree_left_.count(e.folder)) continue;
        if (const auto source = shelf_.treeSource(i); source && source->tree) {
            bases.push_back({source->snapshot, source->tree});
            indexes.push_back(i);
            of += fmt::format("{}:{}:{}:{}|", e.folder.string(), source->snapshot->generation(),
                              source->tree->folderName(), source->tree->games());
        }
    }
    if (catalogue_job_.ready()) {
        try {
            s.games          = catalogue_job_.take();
            s.games_error    = {};
            s.games_database = -1;
        } catch (const std::exception& e) {
            // A tree that cannot be read: no count, why under the family's title, with its database's check (#149).
            s.games.clear();
            auto failed      = coverageFailure(shelf_, s.asked_bases, *s.reading, e);
            s.games_error    = std::move(failed.error);
            s.games_database = failed.database;
        }
        s.bases    = s.asked_bases;
        s.games_of = s.games_asked;
    }
    if (bases.empty()) {
        s.games.clear();
        s.bases.clear();
        s.games_of.clear();
        s.games_error = {};
        return;
    }
    if (of == s.games_of || (catalogue_job_.running() && of == s.games_asked)) return;
    s.games_asked = of;
    s.asked_bases = indexes;
    s.reading     = std::make_shared<std::size_t>(SIZE_MAX);
    catalogue_job_.start([bases = std::move(bases), reading = s.reading](Job<CatalogueCounts>::State& state) {
        const auto& c = openingsCatalogue();
        CatalogueCounts out;
        for (std::size_t b = 0; b < bases.size(); ++b) {
            *reading   = b;
            auto games = study::catalogueGames(c, {bases[b]}, state.cancel);
            if (games.empty()) return CatalogueCounts{};
            out.push_back(std::move(games.front()));
        }
        return out;
    });
}

// ---------------------------------------------------------------------------------------------------------------------
// What a variation leads to

void App::catalogueOnBoard(Place place) {
    const auto& c        = openingsCatalogue();
    const auto& o        = c.names()[c.at(place).entry];
    catalogue_.family    = place.family;
    catalogue_.variation = place.variation;
    catalogue_.scroll    = true;
    if (!chessBoard()) toStudyBoard();
    showLineOnBoard(o.moves, o.name);
}

void App::catalogueInList(Place place, std::size_t database) {
    const auto& c = openingsCatalogue();
    const auto& o = c.names()[c.at(place).entry];
    auto& s       = shelf();
    if (database >= s.entries().size()) return;
    const auto source = s.treeSource(database);
    if (!source || !source->tree) return;
    std::vector<study::GameId> ids;
    try {
        source->tree->visitAt(*source->snapshot, c.key(c.at(place).entry),
                              [&](study::GameId id, uint32_t) { ids.push_back(id); });
    } catch (const std::exception& e) {
        catalogue_.said = loggedStoreError(
            trf("The games of “{}” could not be read: {}.", s.entries()[database].name, storeErrorText(e)), e);
        return;
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    page_           = Page::Databases;
    db_selected_    = static_cast<int>(database);
    db_list_        = true;
    db_only_        = std::move(ids);
    db_only_said_   = trf("the games that reach “{}”", o.name);
    db_row_         = 0;
    db_search_open_ = false;
}

void App::catalogueToRepertoire(Place place) {
    const auto& c = openingsCatalogue();
    const auto& o = c.names()[c.at(place).entry];
    std::vector<chess::Move> moves;
    chess::Board board;
    try {
        for (const auto& san : o.moves) {
            moves.push_back(chess::uci::parseSan(board, san));
            if (moves.back() == chess::Move::NO_MOVE) return;
            board.makeMove(moves.back());
        }
    } catch (const std::exception&) {
        return;  // never: the table kept only the lines that replay
    }
    // The active repertoire; none yet, one of the side whose move the variation is named after.
    auto& reps       = repertoires();
    const auto side  = moves.size() % 2 == 1 ? chess::Color::WHITE : chess::Color::BLACK;
    const auto index = reps.active() >= 0 ? static_cast<std::size_t>(reps.active()) : reps.activeOrNew(side);
    auto before      = reps.entries()[index].lines;
    const auto added = reps.addLine(index, {}, moves);
    if (added == 0) {
        catalogue_.said = trf("“{}” has these moves already.", reps.entries()[index].name);
        return;
    }
    catalogue_.undo = std::pair{index, std::move(before)};
    catalogue_.said =
        trn("{} move added to “{}” · Ctrl+Z takes it out", "{} moves added to “{}” · Ctrl+Z takes them out",
            static_cast<int>(added), added, reps.entries()[index].name);
}

// ---------------------------------------------------------------------------------------------------------------------
// The part

void App::drawCataloguePart() {
    auto& s       = catalogue_;
    const auto& c = openingsCatalogue();
    catalogueSearch();
    pollCatalogueGames();
    ImGui::TextDisabled("%s", trf("The {} named openings of Lichess (CC0), by family, their names in English as in the "
                                  "games' headers · Ctrl+K: “Opening: …”",
                                  ui::exactCount(c.names().size()))
                                  .c_str());

    catalogueLists();
    const bool searching = !s.shown.empty();

    // The keys, unless a text field has them: ↑ ↓ choose, → opens the family, ← back to the families, Enter the
    // variation on the Board; Ctrl+F the search; Ctrl+Z what "To the repertoire" added taken out.
    if (!guide_.focused() && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) &&
        ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_F))
        s.focus_search = true;
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_Z) && s.undo) {
        repertoires().restore(s.undo->first, std::move(s.undo->second));
        s.undo.reset();
        s.said = TR("The repertoire is as it was.");
    }
    std::optional<Place> open;  // the variation to show on the Board, once the part is drawn
    if (keyboard::plain() && !s.listed.empty()) {
        const auto owner = ImGui::GetID("##catalogue_keys");
        for (const auto key : {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_LeftArrow, ImGuiKey_RightArrow,
                               ImGuiKey_PageUp, ImGuiKey_PageDown, ImGuiKey_Enter, ImGuiKey_KeypadEnter})
            ImGui::SetKeyOwner(key, owner);
        const int step = ImGui::IsKeyPressed(ImGuiKey_DownArrow)  ? 1
                         : ImGui::IsKeyPressed(ImGuiKey_UpArrow)  ? -1
                         : ImGui::IsKeyPressed(ImGuiKey_PageDown) ? 10
                         : ImGui::IsKeyPressed(ImGuiKey_PageUp)   ? -10
                                                                  : 0;
        if (s.in_variations && !s.rows.empty()) {
            if (step != 0) {
                const auto at = std::find(s.rows.begin(), s.rows.end(), s.variation) - s.rows.begin();
                s.variation   = s.rows[static_cast<std::size_t>(
                    std::clamp<std::ptrdiff_t>(at + step, 0, static_cast<std::ptrdiff_t>(s.rows.size()) - 1))];
                s.scroll      = true;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false)) s.in_variations = false;
            if (keyboard::enterPressed()) open = Place{s.family, s.variation};
        } else {
            if (step != 0) {
                const auto at   = std::find(s.listed.begin(), s.listed.end(), s.family) - s.listed.begin();
                s.family        = s.listed[static_cast<std::size_t>(
                    std::clamp<std::ptrdiff_t>(at + step, 0, static_cast<std::ptrdiff_t>(s.listed.size()) - 1))];
                const auto rows = rowsOf(c.families()[s.family], searching ? &s.shown[s.family] : nullptr);
                s.variation     = 0;
                if (searching) {
                    const auto& shown = s.shown[s.family];
                    s.variation = static_cast<std::size_t>(std::find(shown.begin(), shown.end(), 2) - shown.begin());
                } else if (!rows.empty()) {
                    s.variation = rows.front();
                }
                s.scroll = true;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false) || keyboard::enterPressed()) {
                s.in_variations = true;
                s.scroll        = true;
            }
        }
    }

    // Three columns, as wide as the window lets them: the families, the chosen one's variations, the variation chosen.
    const float avail   = ImGui::GetContentRegionAvail().x;
    const float gap     = px(14);
    const float left_w  = std::clamp(avail * 0.22f, px(220), px(300));
    const float right_w = std::clamp(avail * 0.26f, px(250), px(340));
    const float middle  = std::max(px(260), avail - left_w - right_w - 2 * gap);
    const float height  = ImGui::GetContentRegionAvail().y;
    {
        const ui::Card card("##catalogue_families", ImVec2(left_w, height));
        drawCatalogueFamilies(left_w - px(28));
    }
    catalogueLists();  // a family chosen, or another search, there: its variations
    ImGui::SameLine(0, gap);
    {
        const ui::Card card("##catalogue_variations", ImVec2(middle, height));
        drawCatalogueVariations(middle - px(28));
    }
    ImGui::SameLine(0, gap);
    {
        const ui::Card card("##catalogue_chosen", ImVec2(right_w, height));
        drawCatalogueChosen(right_w - px(28));
    }
    s.scroll = false;
    if (open) catalogueOnBoard(*open);
}

void App::drawCatalogueFamilies(float width) {
    auto& s       = catalogue_;
    const auto& c = openingsCatalogue();
    // The search: a name or moves.
    ImGui::TextDisabled("%s", TR("Search a name or moves · Ctrl+F"));
    if (s.focus_search) {
        ImGui::SetKeyboardFocusHere();
        s.focus_search = false;
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##catalogue_search", TR("French, Milner, 1.e4 e6 2.d4, C02…"), s.query.data(),
                             s.query.size(), ImGuiInputTextFlags_EscapeClearsAll);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal | ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("Words of a name; moves from the start (e4 e6 d4), or where their number puts them "
                                   "(3…c5 4.Nf3); an ECO code (C02, B9). Enter or ↓: to the variations found; Esc "
                                   "clears it."));
    // Enter, or ↓, leaves the field for the variations found.
    const bool down = ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_DownArrow, false);
    if (down) ImGui::ClearActiveID();
    if (down || (ImGui::IsItemDeactivated() && keyboard::enterPressed())) {
        s.in_variations = true;
        s.scroll        = true;
    }
    catalogueSearch();
    catalogueLists();  // of this search: what is scrolled to is among them

    // The ECO letters.
    if (ui::chip(TR("All"), s.letter == 0, "eco_all")) s.letter = 0;
    for (int i = 0; i < 5; ++i) {
        ImGui::SameLine(0, px(4));
        if (ui::chip(LETTERS[i], s.letter == i + 1, LETTERS[i])) s.letter = i + 1;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(
                "%s", trf("The families with a line of the ECO codes {}00 to {}99", LETTERS[i], LETTERS[i]).c_str());
    }
    // How many.
    std::size_t variations = 0;
    for (const auto f : s.listed)
        variations += !s.shown.empty() ? s.found[f] : s.letter > 0 ? 0 : c.families()[f].variations.size();
    if (s.letter > 0 && s.shown.empty()) variations = c.variations(LETTERS[s.letter - 1][0]);
    const auto families = trn("{} family", "{} families", static_cast<int>(s.listed.size()), s.listed.size());
    const auto named =
        trn("{} named variation", "{} named variations", static_cast<int>(variations), ui::exactCount(variations));
    ImGui::TextDisabled("%s", (s.letter > 0 ? trf("{}: {}, {}", LETTERS[s.letter - 1], families, named)
                                            : trf("{}, {}", families, named))
                                  .c_str());

    ImGui::Dummy(ImVec2(0, px(2)));
    // The families, the chosen one marked; a note under them.
    const char* how =
        TR("The number: its named variations (those found while searching). ↑ ↓ choose, → opens the "
           "family; the Games column comes from your databases' opening trees.");
    const float below = note(how, width, true);
    {
        const ui::Child list("##catalogue_family_list",
                             ImVec2(0, std::max(px(80), ImGui::GetContentRegionAvail().y - below)));
        if (s.listed.empty()) ImGui::TextDisabled("%s", TR("No named opening has these words or moves."));
        auto* dl = ImGui::GetWindowDrawList();
        for (const auto f : s.listed) {
            const auto& family = c.families()[f];
            const ui::Id id(static_cast<int>(f));
            const bool chosen = f == s.family;
            const auto count  = ui::exactCount(!s.shown.empty() ? s.found[f] : family.variations.size());
            const ui::StyleColor header(
                ImGuiCol_Header,
                ImGui::ColorConvertU32ToFloat4(chosen && !s.in_variations ? ui::mix(ui::CARD_BG, ui::ACCENT, 0.35f)
                                                                          : ui::mix(ui::CARD_BG, ui::ACCENT, 0.18f)));
            if (ImGui::Selectable("##family", chosen)) {
                if (s.family != f) {
                    s.family        = f;
                    const auto rows = rowsOf(family, !s.shown.empty() ? &s.shown[f] : nullptr);
                    s.variation     = rows.empty() ? 0 : rows.front();
                    if (!s.shown.empty()) {
                        const auto& shown = s.shown[f];
                        s.variation =
                            static_cast<std::size_t>(std::find(shown.begin(), shown.end(), 2) - shown.begin());
                    }
                }
                s.in_variations = false;
            }
            if (chosen && s.scroll) ImGui::SetScrollHereY(0.3f);
            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const float count_w = ImGui::CalcTextSize(count.c_str()).x;
            const auto name     = fitted(family.name, max.x - min.x - count_w - px(16));
            dl->AddText(ImVec2(min.x + px(4), min.y), chosen ? ui::ACCENT : ImGui::GetColorU32(ImGuiCol_Text),
                        name.c_str());
            dl->AddText(ImVec2(max.x - count_w - px(4), min.y), ImGui::GetColorU32(ImGuiCol_TextDisabled),
                        count.c_str());
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", trf("{} · {}–{}", family.name, family.first_eco, family.last_eco).c_str());
        }
    }
    note(how, width);
}

void App::drawCatalogueVariations(float width) {
    auto& s       = catalogue_;
    const auto& c = openingsCatalogue();
    if (s.listed.empty()) {
        ImGui::TextDisabled("%s", TR("Nothing found: another word, or fewer moves."));
        return;
    }
    const auto& family = c.families()[s.family];
    const auto& names  = c.names();
    const bool trees   = !s.bases.empty() || catalogue_job_.running();
    const bool counted = !s.games.empty();
    // Its name; its codes, its variations and its games.
    {
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.15f);
        ImGui::TextUnformatted(family.name.c_str());
        ImGui::PopFont();
        ImGui::SameLine(0, px(10));
        std::string line =
            family.first_eco == family.last_eco ? family.first_eco : family.first_eco + "–" + family.last_eco;
        line += " · " + trn("{} named variation", "{} named variations", static_cast<int>(family.variations.size()),
                            ui::exactCount(family.variations.size()));
        if (counted) {
            uint64_t games = 0;
            for (const auto& v : family.variations)
                if (v.parent < 0) games += catalogueGames(v.entry);
            line += " · " + trn("{} game in your databases", "{} games in your databases",
                                static_cast<int>(std::min<uint64_t>(games, 1000000000)), ui::exactCount(games));
        } else if (catalogue_job_.running()) {
            line += " · " + std::string(TR("counting their games…"));
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", fitted(line, std::max(px(60), ImGui::GetContentRegionAvail().x)).c_str());
    }
    // Without a tree, nothing in a Games column: why, and what builds one (R6).
    if (!s.games_error.empty()) {
        const auto& entries = shelf().entries();
        const bool one      = s.games_database >= 0 && s.games_database < static_cast<int>(entries.size());
        const ui::TextWrap wrap;
        drawRepairNotice(
            storeNotice(s.games_error, one ? s.games_database : -1,
                        one ? entries[static_cast<std::size_t>(s.games_database)].folder : std::filesystem::path()),
            "catalogue_games_error");
    } else if (!trees) {
        note(TR("The Games column comes from your databases' opening trees: none has one yet."), width);
        auto& sh = shelf();
        for (std::size_t i = 0; i < sh.entries().size(); ++i) {
            const auto& e = sh.entries()[i];
            if (e.source || tree_left_.count(e.folder) || !sh.open(i) || sh.facts(i).games == 0) continue;
            if (ImGui::SmallButton(trf("Rebuild the tree of “{}”##rebuild{}", e.name, i).c_str())) sh.rebuildTree(i);
            ImGui::SameLine();
        }
        if (ImGui::SmallButton(TR("Import a database"))) page_ = Page::Databases;
    }

    // The variations: each under its parent, its ECO code, its name, its moves after its parent's, its games.
    const char* how =
        TR("Each variation under the one its moves come from, in the order of their codes and moves; "
           "a position without a name of its own keeps the one of the variation it is in. The names "
           "are Lichess's, in English, as in the games' headers.");
    const float below   = note(how, width, true);
    const int columns   = trees ? 4 : 3;
    const float table_h = std::max(px(120), ImGui::GetContentRegionAvail().y - below);
    if (const ui::Table table("##catalogue_rows", columns,
                              ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit,
                              ImVec2(0, table_h));
        table) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(TR("ECO"), ImGuiTableColumnFlags_WidthFixed, px(40));
        ImGui::TableSetupColumn(TR("Variation"), ImGuiTableColumnFlags_WidthStretch, 2.2f);
        ImGui::TableSetupColumn(TR("Moves"), ImGuiTableColumnFlags_WidthStretch, 2.0f);
        if (trees) ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(64));
        ImGui::TableHeadersRow();
        const auto chosen_row = std::find(s.rows.begin(), s.rows.end(), s.variation) - s.rows.begin();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(s.rows.size()));
        if (s.scroll && chosen_row < static_cast<std::ptrdiff_t>(s.rows.size()))
            clipper.IncludeItemByIndex(static_cast<int>(chosen_row));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const auto v          = s.rows[static_cast<std::size_t>(row)];
                const auto& variation = family.variations[v];
                const auto& o         = names[variation.entry];
                // While searching, the variations shown only for those under them are greyed.
                const bool context = !s.shown.empty() && s.shown[s.family][v] != 2;
                const bool chosen  = v == s.variation;
                const ui::Id id(static_cast<int>(v));
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextDisabled("%s", o.eco.c_str());
                ImGui::TableSetColumnIndex(1);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + px(14) * static_cast<float>(variation.depth));
                {
                    ui::StyleColor colours(ImGuiCol_Header,
                                           ImGui::ColorConvertU32ToFloat4(
                                               ui::mix(ui::CARD_BG, ui::ACCENT, s.in_variations ? 0.35f : 0.18f)));
                    if (chosen) colours.push(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
                    if (context && !chosen)
                        colours.push(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    const auto shown = fitted(variation.shown, ImGui::GetContentRegionAvail().x);
                    if (ImGui::Selectable(
                            fmt::format("{}##variation", shown).c_str(), chosen,
                            ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                        s.variation     = v;
                        s.in_variations = true;
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                            catalogueOnBoard({s.family, v});
                            return;
                        }
                    }
                }
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                    ImGui::SetTooltip("%s", trf("{} {}\n{}\nA double click or Enter: on the Board", o.eco, o.name,
                                                movesText(o.moves, 0))
                                                .c_str());
                if (chosen && s.scroll) ImGui::SetScrollHereY(0.4f);
                ImGui::TableSetColumnIndex(2);
                ImGui::TextDisabled(
                    "%s", fitted(movesText(o.moves, variation.from), ImGui::GetContentRegionAvail().x).c_str());
                if (trees) {
                    ImGui::TableSetColumnIndex(3);
                    const auto n    = catalogueGames(variation.entry);
                    const auto text = counted ? (n > 0 ? ui::exactCount(n) : std::string("–")) : std::string("…");
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x -
                                         ImGui::CalcTextSize(text.c_str()).x);
                    if (n > 0)
                        ImGui::TextUnformatted(text.c_str());
                    else
                        ImGui::TextDisabled("%s", text.c_str());
                }
            }
        }
    }
    note(how, width);
}

void App::drawCatalogueChosen(float width) {
    auto& s       = catalogue_;
    const auto& c = openingsCatalogue();
    if (s.listed.empty() || s.rows.empty()) return;
    const Place place{s.family, s.variation};
    const auto& variation = c.at(place);
    const auto& o         = c.names()[variation.entry];
    {
        const ui::TextWrap wrap(ImGui::GetCursorPosX() + width);
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(fmt::format("{} · {}", o.eco, o.name).c_str());
        ImGui::PopFont();
        ImGui::TextDisabled("%s", wrappedMoves(movesText(o.moves, 0), width).c_str());
    }
    // Its position.
    chess::Board board;
    chess::Move last = chess::Move::NO_MOVE;
    for (const auto& san : o.moves) {
        last = chess::uci::parseSan(board, san);
        if (last == chess::Move::NO_MOVE) break;
        board.makeMove(last);
    }
    BoardDecor decor;
    decor.eval_white = -1.0f;
    if (last != chess::Move::NO_MOVE) decor.last_move = last;
    const float size = std::floor(std::min(width, px(312)));
    drawBoard(atlas_, board, size, decor);
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        catalogueOnBoard(place);
        return;
    }

    // What it leads to.
    ImGui::Dummy(ImVec2(0, px(2)));
    if (wideButton(TR("On the Board · Enter"), true)) {
        catalogueOnBoard(place);
        return;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The position and its moves in the notation, the Tree tab open on it"));
    // Its games, in the list of a database: the one that has them, or one chosen among those that do.
    const auto games = catalogueGames(variation.entry);
    std::vector<std::pair<std::size_t, uint64_t>> with;  // by the shelf's index, its games
    for (std::size_t b = 0; b < s.games.size() && b < s.bases.size(); ++b)
        if (variation.entry < s.games[b].size() && s.games[b][variation.entry] > 0)
            with.push_back({s.bases[b], s.games[b][variation.entry]});
    std::sort(with.begin(), with.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    const auto label = trn("Its game ({}) in the list", "Its games ({}) in the list",
                           static_cast<int>(std::min<uint64_t>(games, 1000000000)), ui::exactCount(games));
    if (wideButton(fmt::format("{}##catalogue_list", label).c_str(), false, !with.empty())) {
        if (with.size() == 1) {
            catalogueInList(place, with.front().first);
            return;
        }
        ImGui::OpenPopup("##catalogue_in_list");
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", s.bases.empty() && !catalogue_job_.running()
                                    ? TR("Its games come from your databases' opening trees: none has one yet.")
                                : s.games.empty() ? TR("Counting…")
                                : with.empty()    ? TR("No two games of your databases reach it.")
                                                  : TR("The games of your databases that reach it, by any move order, "
                                                       "in the Databases page's list"));
    std::optional<std::size_t> in_list;  // the database chosen, once the popup is ended
    if (const ui::Popup popup("##catalogue_in_list"); popup) {
        ImGui::TextDisabled("%s", TR("In the list of"));
        const auto& entries = shelf().entries();
        for (const auto& [database, n] : with)
            if (database < entries.size() &&
                ImGui::MenuItem(fmt::format("{}##in_list{}", entries[database].name, database).c_str(),
                                ui::exactCount(n).c_str()))
                in_list = database;
    }
    if (in_list) {
        catalogueInList(place, *in_list);
        return;
    }
    if (wideButton(TR("Its opening report"), false)) {
        catalogueOnBoard(place);
        openOpeningReport(Page::Board);
        return;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Its moves and lines with their figures, its structures and plans, key games and "
                                   "novelties, in place of the Board page"));
    if (wideButton(TR("To the repertoire"), false)) catalogueToRepertoire(place);
    if (ImGui::IsItemHovered()) {
        const auto& reps = repertoires();
        ImGui::SetTooltip("%s", reps.active() >= 0
                                    ? trf("Its moves added to “{}”, the active repertoire (Ctrl+Z takes them out)",
                                          reps.entries()[static_cast<std::size_t>(reps.active())].name)
                                          .c_str()
                                    : TR("Its moves added to a new repertoire of the side that plays its last move "
                                         "(Ctrl+Z takes them out)"));
    }
    if (!s.said.empty()) {
        const ui::TextWrap wrap(ImGui::GetCursorPosX() + width);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", s.said.c_str());
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    note(TR("On the Board: the position and its moves in the notation, the Tree tab open on it; the name shows under "
            "the board and in the Tree tab, whatever the source."),
         width);
}

// ---------------------------------------------------------------------------------------------------------------------
// Ctrl+K

void App::addCatalogueCommands(const PaletteAdd& add) {
    auto& s       = catalogue_;
    const auto& c = openingsCatalogue();
    if (palette_query_ != s.palette_of) {
        s.palette_of = palette_query_;
        s.palette_found.clear();
        // The words typed, less the start of the command's own name ("Opening:"), three letters at least.
        const auto command = study::foldName(TR("Opening"));
        std::vector<std::string> words;
        std::size_t letters = 0;
        const auto folded   = study::foldName(palette_query_);
        for (std::size_t at = 0; at < folded.size();) {
            auto end = folded.find(' ', at);
            if (end == std::string::npos) end = folded.size();
            auto word = folded.substr(at, end - at);
            at        = end + 1;
            if (!word.empty() && word.back() == ':') word.pop_back();
            if (word.empty() || (word.size() >= 3 && command.starts_with(word))) continue;
            letters += word.size();
            words.push_back(std::move(word));
        }
        if (letters >= 3) {
            std::set<std::string_view> named;
            for (std::size_t f = 0; f < c.families().size(); ++f)
                for (std::size_t v = 0; v < c.families()[f].variations.size(); ++v) {
                    const auto entry = c.families()[f].variations[v].entry;
                    const auto& o    = c.names()[entry];
                    std::string eco  = o.eco;
                    for (auto& ch : eco) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    if (std::all_of(words.begin(), words.end(),
                                    [&](const std::string& w) {
                                        return c.folded(entry).find(w) != std::string::npos || eco.starts_with(w);
                                    }) &&
                        named.insert(o.name).second)
                        s.palette_found.push_back({f, v});
                }
            // The shortest names first: the general one before its variations ("Milner" the French's gambit).
            std::stable_sort(s.palette_found.begin(), s.palette_found.end(), [&](const Place& a, const Place& b) {
                return c.names()[c.at(a).entry].name.size() < c.names()[c.at(b).entry].name.size();
            });
            if (s.palette_found.size() > 300) s.palette_found.resize(300);
        }
    }
    for (const auto& place : s.palette_found) {
        const auto& o = c.names()[c.at(place).entry];
        add(trf("Opening: {}", o.name), fmt::format("{} · {}", o.eco, TR("Openings")), [this, place] {
            catalogueChoose(place);  // the catalogue at it, once the Board is left for it
            catalogueOnBoard(place);
        });
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The Board's opening

std::optional<std::size_t> App::boardOpeningNamed() {
    const auto& b = board_;
    if (b.chess960 || b.variantGame()) return std::nullopt;  // chess's openings (#215)
    const auto& names = dossierOpenings();
    const auto path   = boardPath();
    if (!path) {
        // A game from a position of its own: the position's name, if it has one.
        study::ScanBoard scan;
        if (!scan.set(boardAt(b.game, b.chess960, b.ply))) return std::nullopt;
        return names.at(scan.key());
    }
    std::vector<uint16_t> of;
    of.reserve(path->size());
    for (const auto& m : *path) of.push_back(m.move());
    if (of != catalogue_.board_of) {
        catalogue_.board_of    = std::move(of);
        catalogue_.board_named = study::lastNamed(names, *path);
    }
    return catalogue_.board_named;
}

void App::drawBoardOpeningName(float width, bool right) {
    const auto named = boardOpeningNamed();
    if (!named) return;
    const auto& o    = dossierOpenings()[*named];
    const auto whole = fmt::format("{} · {}", o.eco, o.name);
    const auto shown = fitted(whole, width);
    if (right)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, width - ImGui::CalcTextSize(shown.c_str()).x));
    ImGui::TextDisabled("%s", shown.c_str());
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::SetTooltip("%s", trf("{}\nA click: it in the openings catalogue", whole).c_str());
    }
    ui::topic(guide::topics::OpeningsCatalogue);
    if (ImGui::IsItemClicked()) showCatalogue(openingsCatalogue().place(*named));
}

}  // namespace fcg
