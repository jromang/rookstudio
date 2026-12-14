// The places played (#225, mockup M32, board "Players"): a map drawn by the program from Natural Earth's countries
// (study/places.hpp, shipped with it: no tile, nothing asked online), shaded by games. A card of a player's dossier
// (their games of the databases, the three countries with most named) and a tab of a database's Tournaments (its games
// by country, and its tournaments). A game's country is read from its Site, else its event's country; the games
// without one are counted and said. A click on a country: its games in the list.

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <study/background.hpp>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

ImU32 alpha(ImU32 colour, int a) { return (colour & 0x00FFFFFF) | (static_cast<ImU32>(std::clamp(a, 0, 255)) << 24); }

// A country's largest ring's box: what the view fits (France's mainland, not French Guiana).
std::array<float, 4> mainBox(const study::WorldMap::Country& c) {
    if (c.point || c.rings.empty()) return c.box;
    std::array<float, 4> best{};
    float area = -1;
    for (const auto& ring : c.rings) {
        std::array<float, 4> b{1e9f, 1e9f, -1e9f, -1e9f};
        for (const auto& p : ring)
            b = {std::min(b[0], p[0]), std::min(b[1], p[1]), std::max(b[2], p[0]), std::max(b[3], p[1])};
        const float a = (b[2] - b[0]) * (b[3] - b[1]);
        if (a > area) {
            area = a;
            best = b;
        }
    }
    return best;
}

std::string gamesText(uint64_t n) { return trn("{} game", "{} games", n, ui::exactCount(n)); }

}  // namespace

std::optional<std::string> App::drawPlacesMap(const char* id,
                                              const std::vector<std::pair<std::string, uint64_t>>& games, ImVec2 size) {
    const auto& map       = study::worldMap();
    const auto& countries = map.countries();
    std::vector<uint64_t> of(countries.size(), 0);
    uint64_t most = 0;
    for (const auto& [code, n] : games)
        if (const auto i = map.find(code)) {
            of[*i] += n;
            most = std::max(most, of[*i]);
        }

    // The view: the countries with games, else the world; a margin around, never closer than about fifteen degrees.
    std::array<float, 4> view{1e9f, 1e9f, -1e9f, -1e9f};
    const auto extend = [&](const std::array<float, 4>& b) {
        view = {std::min(view[0], b[0]), std::min(view[1], b[1]), std::max(view[2], b[2]), std::max(view[3], b[3])};
    };
    for (std::size_t i = 0; i < countries.size(); ++i)
        if (of[i] > 0) extend(mainBox(countries[i]));
    if (most == 0)
        for (const auto& c : countries) extend(c.box);
    {
        const float cx = (view[0] + view[2]) / 2, cy = (view[1] + view[3]) / 2;
        const float hw = std::max((view[2] - view[0]) * 0.62f, 0.14f),
                    hh = std::max((view[3] - view[1]) * 0.62f, 0.10f);
        view           = {cx - hw, cy - hh, cx + hw, cy + hh};
    }
    const float scale = std::min(size.x / (view[2] - view[0]), size.y / (view[3] - view[1]));
    const auto at     = ImGui::GetCursorScreenPos();
    const float ox    = at.x + (size.x - (view[2] - view[0]) * scale) / 2;
    const float oy    = at.y + (size.y - (view[3] - view[1]) * scale) / 2;
    const auto screen = [&](const std::array<float, 2>& p) {
        return ImVec2(ox + (p[0] - view[0]) * scale, oy + (view[3] - p[1]) * scale);
    };

    ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    auto* dl           = ImGui::GetWindowDrawList();
    dl->PushClipRect(at, ImVec2(at.x + size.x, at.y + size.y), true);
    dl->AddRectFilled(at, ImVec2(at.x + size.x, at.y + size.y), ImGui::GetColorU32(ImGuiCol_FrameBg), px(6));
    const ImU32 land   = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.22f);
    const ImU32 border = ImGui::GetColorU32(ImGuiCol_WindowBg);
    const ImVec2 uv    = ImGui::GetFontTexUvWhitePixel();
    const auto shade   = [&](uint64_t n) {
        if (n == 0 || most == 0) return land;
        const double t = std::log1p(static_cast<double>(n)) / std::log1p(static_cast<double>(most));
        return alpha(ui::ACCENT, 70 + static_cast<int>(185 * t));
    };
    const ImVec2 clip_min = at, clip_max(at.x + size.x, at.y + size.y);
    std::vector<ImVec2> points;
    for (std::size_t i = 0; i < countries.size(); ++i) {
        const auto& c = countries[i];
        if (c.point) continue;
        const auto a = screen({c.box[0], c.box[3]}), b = screen({c.box[2], c.box[1]});
        if (b.x < clip_min.x || a.x > clip_max.x || b.y < clip_min.y || a.y > clip_max.y) continue;
        const ImU32 colour = shade(of[i]);
        for (std::size_t r = 0; r < c.rings.size(); ++r) {
            const auto& ring = c.rings[r];
            const auto& tris = c.triangles[r];
            if (tris.empty()) continue;
            dl->PrimReserve(static_cast<int>(tris.size()), static_cast<int>(ring.size()));
            const auto base = dl->_VtxCurrentIdx;
            for (const auto& p : ring) dl->PrimWriteVtx(screen(p), uv, colour);
            for (const auto t : tris) dl->PrimWriteIdx(static_cast<ImDrawIdx>(base + t));
        }
        for (const auto& ring : c.rings) {
            points.clear();
            for (const auto& p : ring) points.push_back(screen(p));
            dl->AddPolyline(points.data(), static_cast<int>(points.size()), border, ImDrawFlags_Closed, 1.0f);
        }
    }
    // The small countries with games: points.
    for (std::size_t i = 0; i < countries.size(); ++i)
        if (countries[i].point && of[i] > 0) {
            const auto p = screen({countries[i].box[0], countries[i].box[1]});
            dl->AddCircleFilled(p, px(3.5f), shade(of[i]));
            dl->AddCircle(p, px(3.5f), border, 0, 1.0f);
        }

    // Under the mouse: the country, outlined, its games said.
    std::optional<std::size_t> under;
    if (hovered) {
        const auto m  = ImGui::GetIO().MousePos;
        const float x = view[0] + (m.x - ox) / scale, y = view[3] - (m.y - oy) / scale;
        under = map.at(x, y, px(6) / scale);
        if (under) {
            const auto& c = countries[*under];
            for (const auto& ring : c.rings) {
                points.clear();
                for (const auto& p : ring) points.push_back(screen(p));
                dl->AddPolyline(points.data(), static_cast<int>(points.size()), ImGui::GetColorU32(ImGuiCol_Text),
                                ImDrawFlags_Closed, px(1.5f));
            }
            if (c.point) dl->AddCircle(screen({c.box[0], c.box[1]}), px(5), ImGui::GetColorU32(ImGuiCol_Text));
            ImGui::SetTooltip("%s", of[*under] > 0
                                        ? trf("{} · {}", study::countryName(c.code), gamesText(of[*under])).c_str()
                                        : trf("{} · {}", study::countryName(c.code), TR("no game")).c_str());
        }
    }

    // The three with most games named on the map.
    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < countries.size(); ++i)
        if (of[i] > 0) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return of[a] > of[b]; });
    std::vector<ImRect> placed;  // the labels drawn: the next one moved clear of them, else left out
    for (std::size_t k = 0; k < order.size() && k < 3; ++k) {
        const auto& c     = countries[order[k]];
        const auto box    = mainBox(c);
        const auto centre = screen({(box[0] + box[2]) / 2, (box[1] + box[3]) / 2});
        const auto label  = fmt::format("{} {}", study::countryName(c.code), ui::exactCount(of[order[k]]));
        const auto ts     = ImGui::CalcTextSize(label.c_str());
        std::optional<ImRect> where;
        for (const float shift : {0.0f, 1.2f, -1.2f, 2.4f, -2.4f}) {
            ImVec2 p(centre.x - ts.x / 2, centre.y - ts.y / 2 + shift * ts.y);
            p.x = std::clamp(p.x, at.x + px(4), at.x + size.x - ts.x - px(4));
            p.y = std::clamp(p.y, at.y + px(4), at.y + size.y - ts.y - px(4));
            const ImRect r(ImVec2(p.x - px(3), p.y - px(1)), ImVec2(p.x + ts.x + px(3), p.y + ts.y + px(1)));
            if (std::none_of(placed.begin(), placed.end(), [&](const ImRect& o) { return o.Overlaps(r); })) {
                where = r;
                break;
            }
        }
        if (!where) continue;
        placed.push_back(*where);
        dl->AddRectFilled(where->Min, where->Max, alpha(ImGui::GetColorU32(ImGuiCol_WindowBg), 210), px(3));
        dl->AddText(ImVec2(where->Min.x + px(3), where->Min.y + px(1)), ImGui::GetColorU32(ImGuiCol_Text),
                    label.c_str());
    }
    dl->PopClipRect();
    if (clicked && under && of[*under] > 0) return countries[*under].code;
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------------------
// A database's Tournaments: the map

void App::pollPlaces() {
    if (!db_places_job_.ready()) return;
    const auto folder     = db_places_job_.state().folder;
    const auto generation = db_places_job_.state().generation;
    try {
        auto places = db_places_job_.take();
        if (!places.cancelled)
            db_places_ = PlacesKept{folder, generation, std::make_shared<const study::Places>(std::move(places))};
    } catch (const std::exception& e) {
        sayListChange(trf("The places of the games could not be read: {}.", storeErrorText(e)));
    }
}

void App::drawTournamentsMap(std::size_t database) {
    const ui::TopicRegion topic(guide::topics::PlacesPlayed);
    pollPlaces();
    auto& s       = shelf();
    const auto db = s.open(database);
    if (!db) return;
    const auto snapshot = db->snapshot();
    const auto& folder  = s.entries()[database].folder;
    const bool current = db_places_ && db_places_->folder == folder && db_places_->generation == snapshot->generation();
    if (!current) {
        const bool running = !db_places_job_.idle() && db_places_job_.state().folder == folder &&
                             db_places_job_.state().generation == snapshot->generation();
        if (!running) {
            auto& state      = db_places_job_.start([snapshot](TaskState<PlacesState>& job) {
                study::enterBackground();
                return study::placesOf(*snapshot, job, job.cancel);
            });
            state.folder     = folder;
            state.generation = snapshot->generation();
        }
        const auto& job  = db_places_job_.state();
        const auto total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(job.done.load()) / static_cast<float>(total), ImVec2(px(260), 0),
                           TR("Reading the games' sites…"));
        ImGui::SameLine();
        if (ImGui::Button(TR("Cancel"))) {
            db_places_job_.cancel();
            tournaments_map_ = false;
            return;
        }
        if (!db_places_ || db_places_->folder != folder) return;  // the map before stays while it is made again
    }
    const auto places = db_places_->places;
    const auto& p     = *places;
    // Its tournaments by country, from their sites.
    std::map<std::string, uint64_t> tournaments;
    if (const auto* kept = tournamentsOf(database, true))  // listed in the background, if not yet
        for (const auto& e : kept->list->tournaments)
            if (auto c = study::siteCountry(kept->snapshot->name(e.site)); !c.empty()) ++tournaments[c];

    std::vector<std::pair<std::string, uint64_t>> games;
    for (std::size_t k = 0; k < p.countries.size(); ++k) games.emplace_back(p.countries[k], p.games[k]);
    const float side_w = std::min(px(300), ImGui::GetContentRegionAvail().x * 0.3f);
    const float map_h = std::max(px(240), ImGui::GetContentRegionAvail().y - ImGui::GetTextLineHeightWithSpacing() * 3);
    std::optional<std::string> chosen =
        drawPlacesMap("##tournaments_map", games, ImVec2(ImGui::GetContentRegionAvail().x - side_w - px(14), map_h));
    ImGui::SameLine(0, px(14));
    ImGui::BeginChild("##places_side", ImVec2(0, map_h), ImGuiChildFlags_Borders);
    if (games.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("No game of this database says where it was played."));
        ImGui::PopTextWrapPos();
    } else if (ImGui::BeginTable("##places", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn(TR("Country"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(64));
        ImGui::TableSetupColumn(TR("Tournaments"), ImGuiTableColumnFlags_WidthFixed, px(84));
        ImGui::TableHeadersRow();
        for (std::size_t k = 0; k < games.size(); ++k) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushID(static_cast<int>(k));
            if (ImGui::Selectable(study::countryName(games[k].first).c_str(), false,
                                  ImGuiSelectableFlags_SpanAllColumns))
                chosen = games[k].first;
            ImGui::PopID();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(ui::exactCount(games[k].second).c_str());
            ImGui::TableNextColumn();
            if (const auto it = tournaments.find(games[k].first); it != tournaments.end())
                ImGui::TextDisabled("%s", ui::exactCount(it->second).c_str());
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();
    ImGui::PushTextWrapPos();
    std::string said = p.without > 0 ? trf("{} of {} without a country: neither their site nor their event's "
                                           "country says one (online games, a city alone). ",
                                           gamesText(p.without), ui::exactCount(p.total))
                                     : std::string();
    said +=
        TR("A click on a country: its games in the list. The map comes with RookStudio (Natural Earth, public "
           "domain): nothing is asked online.");
    ImGui::TextDisabled("%s", said.c_str());
    ImGui::PopTextWrapPos();
    if (chosen) {
        for (std::size_t k = 0; k < p.countries.size(); ++k)
            if (p.countries[k] == *chosen) {
                db_only_        = p.gamesOf(k);
                db_only_said_   = trf("the games played in {}", study::countryName(*chosen));
                db_tournaments_ = false;
                db_names_tab_   = 0;
                db_row_         = 0;
            }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// A player's dossier: the card

void App::drawDossierPlaces() {
    auto& d             = *dossier_;
    const auto& dossier = *d.report->dossier;
    auto& pl            = d.places;
    if (pl.of != &dossier) {
        // Read once for this dossier: each source's sites and events once.
        pl    = {};
        pl.of = &dossier;
        std::vector<std::unique_ptr<study::PlaceReader>> readers;
        for (const auto& source : dossier.sources)
            readers.push_back(source.snapshot ? std::make_unique<study::PlaceReader>(*source.snapshot) : nullptr);
        std::map<std::string, std::size_t> index;
        for (uint32_t i = 0; i < dossier.games.size(); ++i) {
            const auto& g = dossier.games[i];
            if (g.online || g.source >= readers.size() || !readers[g.source]) continue;
            ++pl.games_read;
            const auto& code = readers[g.source]->country(g.id);
            if (code.empty()) {
                ++pl.without;
                continue;
            }
            auto it = index.find(code);
            if (it == index.end()) {
                it = index.emplace(code, pl.countries.size()).first;
                pl.countries.emplace_back(code, 0);
                pl.games.emplace_back();
            }
            ++pl.countries[it->second].second;
            pl.games[it->second].push_back(i);
        }
        std::vector<std::size_t> order(pl.countries.size());
        for (std::size_t k = 0; k < order.size(); ++k) order[k] = k;
        std::stable_sort(order.begin(), order.end(),
                         [&](std::size_t a, std::size_t b) { return pl.countries[a].second > pl.countries[b].second; });
        decltype(pl.countries) countries;
        decltype(pl.games) games;
        for (const auto k : order) {
            countries.push_back(pl.countries[k]);
            games.push_back(std::move(pl.games[k]));
        }
        pl.countries = std::move(countries);
        pl.games     = std::move(games);
    }
    const ui::TopicRegion topic(guide::topics::PlacesPlayed);
    ui::beginCard("dossier_places");
    if (std::exchange(d.places_focus, false)) ImGui::SetScrollHereY(0.2f);
    ImGui::TextUnformatted(TR("The places played"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("· from their games' sites, else their events' country"));
    if (pl.countries.empty()) {
        ImGui::TextDisabled("%s", TR("None of their games says where it was played."));
    } else {
        // The map, and beside it their countries, the most games first: a click on either, those games.
        const float w                   = ImGui::GetContentRegionAvail().x;
        const float side_w              = std::min(px(280), w * 0.32f);
        const float map_w               = w - side_w - px(12);
        const float map_h               = std::clamp(map_w * 0.42f, px(170), px(280));
        std::optional<std::string> code = drawPlacesMap("##dossier_map", pl.countries, ImVec2(map_w, map_h));
        ImGui::SameLine(0, px(12));
        ImGui::BeginChild("##dossier_places_list", ImVec2(side_w, map_h));
        if (ImGui::BeginTable("##dossier_places_rows", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn(TR("Country"), ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(56));
            ImGui::TableHeadersRow();
            for (std::size_t k = 0; k < pl.countries.size(); ++k) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(static_cast<int>(k));
                if (ImGui::Selectable(study::countryName(pl.countries[k].first).c_str(), false,
                                      ImGuiSelectableFlags_SpanAllColumns))
                    code = pl.countries[k].first;
                ImGui::PopID();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(ui::exactCount(pl.countries[k].second).c_str());
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
        if (code) {
            for (std::size_t k = 0; k < pl.countries.size(); ++k)
                if (pl.countries[k].first == *code)
                    dossierGamesInList(pl.games[k],
                                       trf("the games of {} played in {}", d.subject.name, study::countryName(*code)));
        }
        std::vector<std::string> top;
        for (std::size_t k = 0; k < pl.countries.size() && k < 3; ++k)
            top.push_back(fmt::format("{} {}", study::countryName(pl.countries[k].first),
                                      ui::exactCount(pl.countries[k].second)));
        std::string line;
        for (const auto& t : top) line += (line.empty() ? "" : " · ") + t;
        if (pl.countries.size() > 3)
            line += " · " + trn("{} other country", "{} other countries", pl.countries.size() - 3,
                                ui::exactCount(pl.countries.size() - 3));
        ImGui::TextUnformatted(line.c_str());
    }
    ImGui::PushTextWrapPos();
    std::string said =
        pl.without > 0 ? trf("{} without a country (online, or a city alone). ", gamesText(pl.without)) : std::string();
    said +=
        TR("A click on a country: those games in the list. The map comes with RookStudio: nothing is asked online.");
    ImGui::TextDisabled("%s", said.c_str());
    ImGui::PopTextWrapPos();
    ui::endCard();
    drawDossierPick();
}

}  // namespace fcg
