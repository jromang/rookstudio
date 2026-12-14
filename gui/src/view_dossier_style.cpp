// A player's style (#174, mockup M32, Style): the dossier's fourth tab (Alt+4). Statistics of their games beside the
// average of the games of the dossier's databases (study/style.hpp): six cards of traits, each row their figure and
// the average, in the accent colour when the difference is larger than its 95 % margin, grey otherwise, nothing
// compared under 30 games; a score's rows (the endgames', the themes') beside their own score in their other games
// instead; their score by the opponents' strength against FIDE's table; their opponents and events.
// Each row opens its games in the list of their database. Made in the background once the dossier is, the sample of
// the databases' games kept for the next dossier of the same databases.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <map>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/background.hpp>
#include <study/tree.hpp>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "theme_labels.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

int percent(double share) { return static_cast<int>(std::lround(share * 100)); }

std::string percentText(double share) { return fmt::format("{} %", percent(share)); }

// A difference in points of percentage, its sign always said: "+8 %", "−3 %".
std::string differenceText(double difference) {
    const int p = percent(difference);
    return p > 0 ? fmt::format("+{} %", p) : p < 0 ? fmt::format("−{} %", -p) : std::string("0 %");
}

std::string score(const study::DossierScore& s) { return fmt::format("+{} ={} −{}", s.won, s.drawn, s.lost); }

// A tooltip of several sentences, wrapped at a reading width rather than at the screen's edge.
void wrappedTip(const std::string& text) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 36.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// Today, for the lines new this year (packDate()).
uint32_t today() {
    const auto day =
        std::chrono::year_month_day(std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()));
    return static_cast<uint32_t>(static_cast<int>(day.year())) << 9 | static_cast<unsigned>(day.month()) << 5 |
           static_cast<unsigned>(day.day());
}

// A row of a card: what it is, theirs, the average beside it, and how it was told.
struct Row {
    std::string label;
    std::string theirs;
    std::string average;  // "average 61 %", or "–"
    bool apart = false;   // larger than the margin: in the accent colour
    std::string tip;      // how it is computed, then the numbers
    const std::vector<uint32_t>* games = nullptr;
};

// What a figure's numbers say at the cursor: theirs, the average, the margin (a mean's as `margin` says it) and the
// test.
std::string numbersSaid(const study::StyleFigure& f, const std::string& theirs, const std::string& average, bool mean,
                        const std::function<std::string(double)>& margin_text) {
    std::string out =
        trn("Theirs: {}, over {} game.", "Theirs: {}, over {} games.", f.games, theirs, ui::exactCount(f.games));
    if (!f.base) return out + " " + TR("No game of these databases to compare it with.");
    out += " " + trf("The average of these databases' games, at the same speeds and colours: {}.", average);
    if (!f.test) return out + " " + TR("Fewer than 30 games: not compared.");
    const auto margin = mean ? margin_text(f.test->margin) : fmt::format("{:.1f}", f.test->margin * 100);
    out += " " + (mean ? trf("The margin at 95 % (a t-interval): ±{}.", margin)
                       : trf("The margin at 95 % (a test of proportions): ±{} points.", margin));
    out += " " + std::string(f.test->apart ? TR("The difference is larger: in blue.")
                                           : TR("The difference stays within it: in grey."));
    return out;
}

// What a score's numbers say at the cursor (#174): theirs, their score in their other games it is compared with, the
// margin and the test, then why, with the databases' average for information.
std::string scoreSaid(const study::StyleFigure& f) {
    std::string out = trn("Theirs: {}, over {} game.", "Theirs: {}, over {} games.", f.games, percentText(f.value),
                          ui::exactCount(f.games));
    if (!f.own) {
        out += " " + std::string(TR("None of their other games to compare it with."));
    } else {
        out += " " + trn("Their score in their other game, at the same speeds and colours: {}, over {} game.",
                         "Their score in their other games, at the same speeds and colours: {}, over {} games.",
                         f.own_games, percentText(*f.own), ui::exactCount(f.own_games));
        if (!f.test) {
            out += " " + std::string(TR("Fewer than 30 games here or in their other games: not compared."));
        } else {
            out += " " + trf("The margin at 95 % (a t-interval of the difference, each group with its own spread, a "
                             "draw a half): ±{} points.",
                             fmt::format("{:.1f}", f.test->margin * 100));
            out += " " + std::string(f.test->apart ? TR("The difference is larger: in blue.")
                                                   : TR("The difference stays within it: in grey."));
        }
    }
    out += "\n" + std::string(TR("Compared with their own score rather than with the average of these databases' "
                                 "games, which a strong player's score is above everywhere: that would say their "
                                 "strength, not their style."));
    if (f.base) out += " " + trf("That average, for information: {}.", percentText(*f.base));
    return out;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Made in the background

void App::startDossierStyle() {
    if (!dossier_) return;
    auto& d = *dossier_;
    d.style.reset();
    d.style_error.clear();
    d.style_cancelled = false;
    if (!d.report || !d.report->dossier || d.report->board.games == 0) {
        dossier_style_job_.drop();
        return;
    }
    const auto& dossier = *d.report->dossier;
    study::StyleAsk ask;
    ask.dossier  = d.report->dossier;
    ask.openings = &dossierOpenings();
    ask.today    = today();
    // Each database's opening tree, for where their games leave the known games; the sample of the same databases,
    // with the same trees, taken again when kept.
    std::vector<std::shared_ptr<const study::Tree>> trees;
    std::vector<std::pair<std::filesystem::path, uint64_t>> of;
    auto& s = shelf();
    for (std::size_t i = 0; i < dossier.sources.size(); ++i) {
        const auto& source = dossier.sources[i];
        std::shared_ptr<const study::Tree> tree;
        if (!source.online && i < d.folders.size()) {
            for (std::size_t e = 0; e < s.entries().size(); ++e)
                if (s.entries()[e].folder == d.folders[i].first) {
                    if (const auto t = s.treeSource(e)) tree = t->tree;
                    break;
                }
            of.emplace_back(d.folders[i].first,
                            (source.snapshot ? source.snapshot->generation() : 0) * 2 + (tree ? 1 : 0));
        }
        ask.trees.push_back(tree.get());
        trees.push_back(std::move(tree));
    }
    if (style_sample_ && style_sample_->of == of) ask.sample = style_sample_->sample;
    style_sample_of_ = std::move(of);
    dossier_style_job_.start([ask = std::move(ask), trees = std::move(trees)](TaskState<DossierStyleState>& state) {
        study::enterBackground();  // the lowest priority: a tournament beside it loses no time
        return study::dossierStyle(ask, state, state.cancel);
    });
}

void App::dossierGamesInList(const std::vector<uint32_t>& games, std::string said) {
    if (!dossier_ || !dossier_->report || !dossier_->report->dossier || games.empty()) return;
    const auto& dossier = *dossier_->report->dossier;
    std::map<uint32_t, std::vector<study::GameId>> by;
    for (const auto i : games)
        if (i < dossier.games.size()) by[dossier.games[i].source].push_back(dossier.games[i].id);
    if (by.size() == 1) {
        dossierInList(by.begin()->first, std::move(by.begin()->second), std::move(said));
        return;
    }
    // In several databases: which one's list, at the cursor.
    dossier_->pick_games = games;
    dossier_->pick_said  = std::move(said);
    dossier_->pick_open  = true;
}

void App::drawDossierPick() {
    auto& d = *dossier_;
    if (!d.report || !d.report->dossier) return;
    const auto& dossier = *d.report->dossier;
    if (d.pick_open) {
        ImGui::OpenPopup("##dossier_pick");
        d.pick_open = false;
    }
    if (const ui::Popup popup("##dossier_pick"); popup) {
        std::map<uint32_t, std::vector<study::GameId>> by;
        for (const auto i : d.pick_games)
            if (i < dossier.games.size()) by[dossier.games[i].source].push_back(dossier.games[i].id);
        for (auto& [source, ids] : by) {
            if (source >= d.folders.size()) continue;
            if (ImGui::Selectable(fmt::format("{} · {}##pick{}", d.folders[source].second,
                                              trn("{} game", "{} games", ids.size(), ui::exactCount(ids.size())),
                                              source)
                                      .c_str())) {
                dossierInList(source, std::move(ids), d.pick_said);
                ImGui::CloseCurrentPopup();
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The tab

void App::drawDossierStyle() {
    auto& d = *dossier_;
    const ui::TopicRegion topic(guide::topics::DossierStyle);
    const ui::TextWrap wrap;
    const auto* st = d.style ? &*d.style : nullptr;
    if (!st) {
        if (!d.style_error.empty()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", d.style_error.c_str());
            if (ImGui::SmallButton(TR("Make it again"))) startDossierStyle();
        } else if (dossier_style_job_.running()) {
            const auto& state = dossier_style_job_.state();
            const auto total = state.total.load(), done = state.done.load();
            const float fraction = total ? static_cast<float>(done) / static_cast<float>(total) : 0.0f;
            ImGui::ProgressBar(fraction, ImVec2(px(360), 0),
                               trf("Comparing with the games of these databases… {} %", percent(fraction)).c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Cancel"))) dossier_style_job_.cancel();
            ImGui::TextDisabled("%s", TR("A sample of their databases' games is read once, then kept for the next "
                                         "dossiers of the same databases."));
        } else {
            ImGui::TextDisabled("%s", TR("Cancelled."));
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Compare again"))) startDossierStyle();
        }
        return;
    }
    const auto& name = d.subject.name;

    ImGui::TextDisabled("%s",
                        TR("Statistics of their games, compared with the average of the games of these databases "
                           "(a score of theirs with their score in their other games): in blue what differs from it "
                           "more than chance would explain (a margin at 95 %), in grey what stays within it. Each line "
                           "opens its games."));
    if (st->games < study::style_rule::COMPARED) {
        ui::inlineIcon(ui::Icon::Info, ui::MUTED);
        ImGui::SameLine();
        ImGui::TextUnformatted(trn("{} game at the clock: too few to compare, their figures alone.",
                                   "{} games at the clock: too few to compare, their figures alone.", st->games,
                                   ui::exactCount(st->games))
                                   .c_str());
    }
    ImGui::Dummy(ImVec2(0, px(2)));

    // A card of rows: a click on one opens its games.
    const auto card = [&](const char* id, const char* title, const std::vector<Row>& rows, const char* empty) {
        const ui::Card c(id);
        const ui::TextWrap card_wrap;  // a card is a window of its own: its text wraps at its edge
        ImGui::TextUnformatted(title);
        if (rows.empty()) {
            ImGui::TextDisabled("%s", empty);
            return;
        }
        // The last column as wide as its longest words ("other games 54 %", a score's), else as the mockup's.
        float average_w = px(98);
        for (const auto& row : rows) average_w = std::max(average_w, ImGui::CalcTextSize(row.average.c_str()).x);
        if (const ui::Table t(id, 3, ImGuiTableFlags_SizingFixedFit); t) {
            ImGui::TableSetupColumn("##what", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("##theirs", ImGuiTableColumnFlags_WidthFixed, px(66));
            ImGui::TableSetupColumn("##average", ImGuiTableColumnFlags_WidthFixed, average_w);
            for (std::size_t i = 0; i < rows.size(); ++i) {
                const auto& row = rows[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                const ui::Id rid(static_cast<int>(i));
                const bool opens = row.games && !row.games->empty();
                if (ImGui::Selectable(
                        "##row", false,
                        ImGuiSelectableFlags_SpanAllColumns | (opens ? 0 : ImGuiSelectableFlags_Disabled)) &&
                    opens)
                    dossierGamesInList(*row.games, trf("the games of {}: {}", name, row.label));
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !row.tip.empty()) wrappedTip(row.tip);
                ImGui::SameLine(0, 0);
                ImGui::TextUnformatted(row.label.c_str());
                ImGui::TableNextColumn();
                if (row.apart) {
                    ImGui::PushFont(ui::titleFont(), 0.0f);
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", row.theirs.c_str());
                    ImGui::PopFont();
                } else {
                    ImGui::TextDisabled("%s", row.theirs.c_str());
                }
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", row.average.c_str());
            }
        }
    };

    // A figure's row: theirs and the average as `text` says them. A score's (#174): beside their score in their other
    // games, the databases' average said at the cursor.
    using study::StyleTrait;
    const auto figureRow = [&](std::size_t figure, std::string label, const char* rule,
                               const std::function<std::string(double)>& text,
                               const std::function<std::string(double)>& margin = {}) {
        const auto& f = st->figures[figure];
        Row row;
        row.label  = std::move(label);
        row.games  = &f.shown;
        row.theirs = f.games ? text(f.value) : std::string("–");
        row.apart  = f.test && f.test->apart;
        if (study::styleScore(figure)) {
            row.average =
                f.own && f.test ? trf("other games {}", text(*f.own)) : std::string(f.own ? TR("too few") : "–");
            row.tip = std::string(rule) + "\n\n" +
                      (f.games ? scoreSaid(f) : std::string(TR("None of their games counts here.")));
            return row;
        }
        row.average = f.base && f.test ? trf("average {}", text(*f.base)) : std::string(f.base ? TR("too few") : "–");
        row.tip     = std::string(rule) + "\n\n" +
                      (f.games ? numbersSaid(f, row.theirs, f.base ? text(*f.base) : std::string(),
                                             study::styleMean(figure), margin ? margin : text)
                               : std::string(TR("None of their games counts here.")));
        return row;
    };
    const auto share = [](double v) { return percentText(v); };
    const auto trait = [](StyleTrait t) { return static_cast<std::size_t>(t); };
    const auto moves = [](double v) { return trn("{} move", "{} moves", std::lround(v), std::lround(v)); };
    const auto whole = [](double v) { return fmt::format("{}", std::lround(v)); };
    const auto tenth = [](double v) { return fmt::format("{:.1f}", v); };
    const auto per10 = [](double v) { return fmt::format("{:.1f}", v * 10); };

    std::vector<Row> results{
        figureRow(trait(StyleTrait::Decisive), TR("Decisive games"),
                  TR("Their games won or lost, of those with a result."), share),
        figureRow(trait(StyleTrait::ShortDraws), TR("Draws in fewer than 25 moves"),
                  TR("Their games drawn before move 25, of those with a result."), share),
        figureRow(trait(StyleTrait::Length), TR("Average length"), TR("The moves of their games, on average."), moves,
                  tenth),
        figureRow(trait(StyleTrait::EndgameWins), TR("Won in the endgame"),
                  TR("Of their wins, those that reached an endgame: six pieces or fewer besides the kings and pawns, "
                     "as the reviews divide a game."),
                  share),
    };
    // The length's average said without its word, as the mockup has it.
    if (const auto& f = st->figures[trait(StyleTrait::Length)]; f.base && f.test)
        results[2].average = trf("average {}", whole(*f.base));
    std::vector<Row> risk{
        figureRow(trait(StyleTrait::Sacrifices), TR("Sacrifices, per 10 games"),
                  TR("The sacrifices the Striking column finds, without an engine: material given, two pawns or more "
                     "behind after the reply and still after the next one."),
                  per10),
        figureRow(trait(StyleTrait::Gambits), TR("Gambits played with White"),
                  TR("Of their games with White, those where they played a gambit (the Themes tab's rule: a pawn "
                     "pushed in the first ten moves, taken at once, and still a pawn behind five moves later)."),
                  share),
        figureRow(trait(StyleTrait::OppositeCastling), TR("Opposite castling"),
                  TR("The kings castled on opposite wings, the queens still on."), share),
        figureRow(trait(StyleTrait::ShortLosses), TR("Losses in fewer than 30 moves"),
                  TR("Their games lost before move 30, of those with a result."), share),
    };
    std::vector<Row> king{
        figureRow(trait(StyleTrait::QueensOff), TR("Queens off before move 25"),
                  TR("Both queens off the board by the start of move 25."), share),
        figureRow(trait(StyleTrait::ShortCastling), TR("Short castling"), TR("Their first castling, short."), share),
        figureRow(trait(StyleTrait::LongCastling), TR("Long castling"), TR("Their first castling, long."), share),
        figureRow(trait(StyleTrait::KingCentre), TR("King in the centre at move 20"),
                  TR("Of their games that reached move 20, those where they had not castled and their king stood on "
                     "the d- or e-file."),
                  share),
    };
    // A score's row: their score in all their games too, at the cursor.
    const auto overall = [&](Row row) {
        if (st->score) row.tip += "\n" + trf("Their score in all their games compared: {}.", percentText(*st->score));
        return row;
    };
    std::vector<Row> endgames{
        figureRow(trait(StyleTrait::Endgames), TR("Reached"),
                  TR("Their games that reached an endgame: six pieces or fewer besides the kings and pawns."), share),
        overall(figureRow(trait(StyleTrait::EndgameScore), TR("Their score in them"),
                          TR("Their score in the games that reached an endgame, against their score in their other "
                             "games."),
                          share)),
        figureRow(trait(StyleTrait::RookEndgames), TR("Rook endgames"),
                  TR("Of their endgames, those of rooks alone (and pawns), as the Themes tab finds them."), share),
        figureRow(trait(StyleTrait::MinorEndgames), TR("Minor-piece endgames"),
                  TR("Of their endgames, those of bishops and knights alone (and pawns)."), share),
        figureRow(trait(StyleTrait::PawnEndgames), TR("Pawn endgames"),
                  TR("Of their endgames, those of kings and pawns alone."), share),
    };

    // The repertoire: its breadth against players with as many games, the known games, the new lines.
    std::vector<Row> repertoire;
    for (int side = 0; side < 2; ++side) {
        const auto& rep = st->repertoire[static_cast<std::size_t>(side)];
        Row row;
        row.label   = side == 0 ? TR("Openings for 80 % of the games (White)") : TR("With Black");
        row.games   = &rep.shown;
        row.theirs  = rep.games ? fmt::format("{}", rep.openings) : std::string("–");
        row.average = rep.base && rep.test                                   ? trf("average {}", whole(*rep.base))
                      : rep.games && rep.games < study::style_rule::COMPARED ? std::string(TR("too few"))
                                                                             : std::string("–");
        row.apart   = rep.test && rep.test->apart;
        row.tip =
            TR("The openings (ECO codes, as the dossier names them by their positions) that 80 % of their last "
               "100 games with that colour reach, the most played first. The average: players of these "
               "databases with as many games, each counted on as many of their last games.");
        if (rep.games) {
            row.tip += "\n\n" + trn("Theirs: {}, over {} game.", "Theirs: {}, over {} games.", rep.games, rep.openings,
                                    ui::exactCount(rep.games));
            if (rep.games < study::style_rule::COMPARED)
                row.tip += " " + std::string(TR("Fewer than 30 games: not compared."));
            else if (!rep.test)
                row.tip += " " + trn("{} player of these databases has as many games: too few to compare.",
                                     "{} players of these databases have as many games: too few to compare.", rep.peers,
                                     rep.peers);
            else
                row.tip += " " +
                           trf("The average of {} players with as many games: {:.1f}; 95 % of such players "
                               "fall within ±{:.1f} of it (a t prediction interval).",
                               rep.peers, *rep.base, rep.test->margin) +
                           " " +
                           (rep.test->apart ? TR("Theirs is outside: in blue.") : TR("Theirs is within: in grey."));
        }
        repertoire.push_back(std::move(row));
    }
    {
        auto row = figureRow(trait(StyleTrait::KnownUntil), TR("Out of the known games at move"),
                             TR("The move where each of their games leaves the games of its database: the first after "
                                "which fewer than five other games of it reach the position (the database's opening "
                                "tree, their own other games counted), on average."),
                             tenth);
        if (!st->known_measured) {
            row.theirs  = "–";
            row.average = "–";
            row.tip     = TR("These databases have no opening tree yet: it is built after an import.");
        }
        repertoire.push_back(std::move(row));
        Row lines;
        lines.label   = TR("New lines in the last 12 months");
        lines.games   = &st->new_lines.shown;
        lines.theirs  = st->new_lines.games ? fmt::format("{}", std::lround(st->new_lines.value)) : std::string("–");
        lines.average = "–";
        lines.tip =
            TR("The named openings they played with a colour for the first time in the last twelve months, "
               "when they have older games. Not compared: the average would say nothing of them.");
        repertoire.push_back(std::move(lines));
    }

    // By theme: the themes of their games (the Themes tab's), those whose score stands apart from their score in their
    // other games first, then the most met (study::styleThemes()).
    std::vector<Row> by_theme;
    for (const auto theme : study::styleThemes(*st)) {
        const char* name_of = themeName(theme);
        // A winning sacrifice's score, 100 % by its rule, against the databases' as before (study::styleScore()).
        by_theme.push_back(figureRow(
            study::themeFigure(theme), study::themeSided(theme) ? trf("{}, theirs", name_of) : std::string(name_of),
            study::styleScore(study::themeFigure(theme))
                ? TR("Their score in their games with that theme (theirs: they had it), against their score in their "
                     "other games.")
                : TR("Their score in their games with that theme (theirs: they had it), against the score of the side "
                     "that had it in these databases' games, in the same colours."),
            share));
        by_theme.back()     = overall(std::move(by_theme.back()));
        by_theme.back().tip = std::string(themeRule(theme)) + "\n\n" + by_theme.back().tip;
    }

    if (const ui::Table grid("##style_cards", 3, ImGuiTableFlags_SizingStretchSame); grid) {
        ImGui::TableNextColumn();
        card("style_results", TR("Results and length"), results, "");
        ImGui::TableNextColumn();
        card("style_risk", TR("The risk"), risk, "");
        ImGui::TableNextColumn();
        card("style_king", TR("Exchanges and the king"), king, "");
        ImGui::TableNextColumn();
        card("style_endgames", TR("The endgames"), endgames, "");
        ImGui::TableNextColumn();
        card("style_repertoire", TR("Their repertoire"), repertoire, "");
        ImGui::TableNextColumn();
        card("style_themes", TR("By theme"), by_theme, TR("No theme in their games."));
    }

    // By the opponents' strength, and their opponents and events.
    ImGui::Dummy(ImVec2(0, px(4)));
    if (const ui::Table halves("##style_bottom", 2, ImGuiTableFlags_SizingStretchProp); halves) {
        ImGui::TableSetupColumn("##bands", ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn("##names", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableNextColumn();
        {
            const ui::Card c("style_bands");
            const ui::TextWrap card_wrap;
            ImGui::TextUnformatted(TR("By the opponent's strength"));
            const char* labels[] = {TR("200 points or more below them"), TR("100 to 199 points below"),
                                    TR("Within 100 points"), TR("100 to 199 points above"),
                                    TR("200 points or more above them")};
            if (const ui::Table t("##style_bands_table", 5, ImGuiTableFlags_SizingFixedFit); t) {
                ImGui::TableSetupColumn(TR("Opponents"), ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(56));
                ImGui::TableSetupColumn(TR("Score"), ImGuiTableColumnFlags_WidthFixed, px(56));
                ImGui::TableSetupColumn(TR("Expected"), ImGuiTableColumnFlags_WidthFixed, px(70));
                ImGui::TableSetupColumn(TR("Difference"), ImGuiTableColumnFlags_WidthFixed, px(112));
                ImGui::TableHeadersRow();
                for (std::size_t b = 0; b < st->bands.size(); ++b) {
                    const auto& band = st->bands[b];
                    if (band.games.empty()) continue;
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    const ui::Id bid(static_cast<int>(b));
                    if (ImGui::Selectable("##band", false, ImGuiSelectableFlags_SpanAllColumns))
                        dossierGamesInList(band.games, trf("the games of {}: {}", name, labels[b]));
                    if (ImGui::IsItemHovered()) {
                        std::string tip =
                            trf("Their score {} against the {} FIDE's table expects from the rating "
                                "differences, game by game.",
                                percentText(band.points), percentText(band.expected));
                        if (band.test)
                            tip += " " + trf("The margin at 95 % (a t-interval): ±{} points.",
                                             fmt::format("{:.1f}", band.test->margin * 100));
                        else
                            tip += " " + std::string(TR("Fewer than 30 games: nothing said."));
                        wrappedTip(tip);
                    }
                    ImGui::SameLine(0, 0);
                    ImGui::TextUnformatted(labels[b]);
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(ui::exactCount(band.games.size()).c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(percentText(band.points).c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(percentText(band.expected).c_str());
                    ImGui::TableNextColumn();
                    const auto diff = differenceText(band.points - band.expected);
                    if (band.test && band.test->apart)
                        ImGui::TextColored(
                            ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                            (band.points > band.expected ? trf("{}, above", diff) : trf("{}, below", diff)).c_str());
                    else
                        ImGui::TextDisabled("%s", diff.c_str());
                }
            }
            if (std::all_of(st->bands.begin(), st->bands.end(), [](const auto& b) { return b.games.empty(); })) {
                ImGui::TextDisabled("%s", TR("No game of theirs gives both ratings."));
            } else {
                // The verdict: against stronger and weaker opponents.
                const auto said = [](const std::optional<study::StyleBand>& band) -> std::string {
                    if (!band || !band->test) return TR("too few games to say");
                    if (!band->test->apart) return TR("as expected");
                    return band->points > band->expected ? TR("above the expected score")
                                                         : TR("below the expected score");
                };
                ImGui::TextUnformatted(trf("Against stronger opponents (100 points or more): {}; against weaker "
                                           "ones: {}.",
                                           said(st->stronger), said(st->weaker))
                                           .c_str());
            }
            ImGui::TextDisabled("%s", TR("Their opponents' rating less theirs, in each game. The expected score: the "
                                         "one FIDE's table gives for the rating difference. \"Above\" or \"below\" "
                                         "only when the difference is larger than its margin at 95 %, from 30 "
                                         "games."));
        }
        ImGui::TableNextColumn();
        {
            const ui::Card c("style_names");
            const ui::TextWrap card_wrap;
            ImGui::TextUnformatted(TR("Their opponents and events"));
            const auto line = [&](const char* id, std::size_t i, const study::StyleNamed& named,
                                  const std::string& text) {
                const ui::Id lid(id);
                const ui::Id nid(static_cast<int>(i));
                if (ImGui::Selectable(text.c_str()))
                    dossierGamesInList(named.games, trf("the games of {}: {}", name, named.name));
            };
            if (st->opponents.empty()) {
                ImGui::TextDisabled("%s", TR("No opponent named in their games."));
            } else {
                ImGui::TextDisabled("%s", TR("Most often:"));
                for (std::size_t i = 0; i < st->opponents.size() && i < 5; ++i) {
                    const auto& o = st->opponents[i];
                    line("opponent", i, o,
                         trn("{} · {} game ({})", "{} · {} games ({})", o.score.games, o.name,
                             ui::exactCount(o.score.games), score(o.score)));
                }
            }
            ImGui::Dummy(ImVec2(0, px(2)));
            if (st->events.empty()) {
                ImGui::TextDisabled("%s", TR("No event named in their games."));
            } else {
                ImGui::TextDisabled("%s",
                                    trn("Their events: {}, the most played:", "Their events: {}, the most played:",
                                        st->event_count, ui::exactCount(st->event_count))
                                        .c_str());
                for (std::size_t i = 0; i < st->events.size() && i < 5; ++i) {
                    const auto& e = st->events[i];
                    line("event", i, e,
                         e.times > 1 ? trn("{} · {} times · {} game", "{} · {} times · {} games", e.score.games, e.name,
                                           e.times, ui::exactCount(e.score.games))
                                     : trn("{} · {} game", "{} · {} games", e.score.games, e.name,
                                           ui::exactCount(e.score.games)));
                }
            }
            ImGui::Dummy(ImVec2(0, px(2)));
            ImGui::TextDisabled("%s", TR("Their games at the clock only (not correspondence), each compared with "
                                         "games of its speed, as in the rest of the dossier."));
        }
    }

    drawDossierPick();  // their games in several databases: which one's list

    ImGui::Dummy(ImVec2(0, px(4)));
    ImGui::TextDisabled(
        "%s", trf("{} of their games at the clock, compared with {} games of these databases read in an order of "
                  "their own (their own left out), in {:.1f} s; nothing leaves the machine.",
                  ui::exactCount(st->games), ui::exactCount(st->sample), std::max(0.1, st->seconds))
                  .c_str());
}

}  // namespace fcg
