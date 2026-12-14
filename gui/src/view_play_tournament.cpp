// A tournament of the user's own among engines (#219, mockup M28, Tournament and Main; play_tournament.hpp): the Play
// page's "A tournament" part, its new tournament's card (the field proposed around the user's rating, the form, the
// time control and the rules as the Play page has them, the count) and the tournament shown (its next game and what
// its round waits for, the standings, the crosstable, the rounds, giving it up in place with its preview); the user's
// games started as the Play page starts one, their end recorded and the next one offered on the Board; the engines'
// games among themselves played in the background and saved as the user's are; Home's line.
//
// The standings and the crosstable are drawn here rather than by the Engines space's tables (drawStandingsTable(),
// drawCrosstable()), which read its fastchess tournament and show what a tournament of the user's has not (Elo and its
// margin, time forfeits, the engines' health) where it needs what they have not (the players' strengths, the user's
// row, a result opening its game, the user's game to play). Their columns and tie-breaks are the Engines space's: the
// table is tour::computeTable()'s.

#include <algorithm>
#include <cstdio>
#include <map>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/import.hpp>
#include <tour/pgn_file.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "board_variant.hpp"
#include "game_analysis.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "maia_play.hpp"
#include "play_rating.hpp"
#include "play_rules.hpp"
#include "play_tournament.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::beginTinted;
using ui::chip;
using ui::endTinted;
using ui::primaryButton;
using ui::wrapped;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void heading(const char* text) {
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

// A row's label, then its content at the same place on each row.
void rowLabel(const char* label, float width) {
    const float x = ImGui::GetCursorPosX();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    ImGui::SetCursorPosX(x + width);
}

std::string formText(const PlayTournament& t) {
    switch (t.form) {
        case TourForm::RoundRobin:
            return TR("round robin");
        case TourForm::Double:
            return TR("double round robin");
        case TourForm::Swiss:
            return trn("Swiss, {} round", "Swiss, {} rounds", static_cast<uint64_t>(plannedRounds(t)),
                       plannedRounds(t));
    }
    return {};
}

const char* colourText(bool white) { return white ? TR("with White") : TR("with Black"); }

// The crosstable's cells: narrow enough for twelve players of a double round robin (two results a cell) at the Play
// page's width; its names' column; and its card's whole width.
float crosstableCell(const PlayTournament& t) { return t.form == TourForm::Double ? px(46) : px(36); }
float crosstableNames(int players) { return players > 8 ? px(150) : px(170); }
float crosstableWidth(const PlayTournament& t) {
    const int n = static_cast<int>(t.players.size());
    // Its columns (the names, a cell a player, the points), each with its cells' padding, then the card's.
    const float padding = 2 * ImGui::GetStyle().CellPadding.x * static_cast<float>(n + 2);
    return crosstableNames(n) + static_cast<float>(n) * crosstableCell(t) + px(36) + padding + px(64);
}

}  // namespace

// ---------------------------------------------------------------------------
// The tournaments

std::vector<PlayTournament>& App::playTournaments() {
    if (!play_tournaments_) {
        auto read         = readPlayTournaments(playFolder());
        play_tournaments_ = std::move(read.tournaments);
        tour_set_aside_   = std::move(read.set_aside);
        for (const auto& file : tour_set_aside_)
            Console::instance().add(trf("A tournament's file could not be read: set aside as {}", file.string()), true);
    }
    return *play_tournaments_;
}

PlayTournament* App::playTournament(const std::string& id) {
    for (auto& t : playTournaments())
        if (t.id == id) return &t;
    return nullptr;
}

void App::savePlayTournament(const PlayTournament& t) {
    std::string error;
    if (!writePlayTournament(playFolder(), t, &error))
        Console::instance().add(trf("The tournament “{}” is not saved: {}", t.name, error), true);
}

PlayTournament* App::shownTournament() {
    auto& list = playTournaments();
    if (list.empty()) return nullptr;
    if (auto* t = playTournament(tour_shown_)) return t;
    for (auto it = list.rbegin(); it != list.rend(); ++it)
        if (!tourOver(*it)) return &*it;
    return &list.back();
}

void App::showPlayTournament(const std::string& id) {
    page_               = Page::Play;
    play_part_          = 2;
    play_history_       = false;
    tour_giving_up_     = false;
    playSettings().part = 2;
    savePlaySettings();
    if (!id.empty()) {
        tour_shown_ = id;
        tour_new_   = false;
    }
}

std::string App::tournamentLine(const PlayTournament& t) {
    const int round  = currentRound(t);
    const auto next  = nextUserGame(t);
    const bool board = engine_game_ && !engine_game_->over && engine_game_->kept.tournament == t.id;
    if (next) {
        const auto& g   = t.games[*next];
        const auto& opp = t.players[static_cast<std::size_t>(opponentOf(g, 0))];
        if (board) return trf("{} · round {}: your game against {} is on the Board", t.name, g.round, playerText(opp));
        return trf("{} · round {}: your turn, against {}", t.name, g.round, playerText(opp));
    }
    return trf("{} · round {}: paired once the games of round {} are over", t.name, round, round - 1);
}

bool App::tournamentsWaiting() {
    const auto& list = playTournaments();
    return std::any_of(list.begin(), list.end(), [](const PlayTournament& t) { return !tourOver(t); });
}

void App::drawTournamentsHome(bool enter) {
    const ui::TopicRegion topic(guide::topics::TournamentOfYourOwn);
    bool first = true;
    for (const auto& t : playTournaments()) {
        if (tourOver(t)) continue;
        const ui::Id id(t.id.c_str());
        ui::inlineIcon(ui::Icon::Trophy, ui::ACCENT);
        ImGui::SameLine();
        const auto text = tournamentLine(t);
        bool go         = ImGui::Selectable(text.c_str(), false, 0, ImVec2(ImGui::CalcTextSize(text.c_str()).x, 0));
        tip(TR("The tournament on the Play page: its next game, the standings, the crosstable."));
        if (first) {
            ImGui::SameLine(0, px(8));
            ImGui::TextDisabled("%s", TR("Enter"));
            go = go || enter;
        }
        first = false;
        if (go) showPlayTournament(t.id);
    }
}

// ---------------------------------------------------------------------------
// The engines' games among themselves, the user's games' ends

void App::pollPlayTournaments() {
    // A game asked from the end of the user's last one: started now, that end no longer drawn.
    if (!tour_play_next_.empty()) {
        const auto id = std::exchange(tour_play_next_, {});
        if (engine_game_ && engine_game_->over) closeEngineGame();
        if (!playTournamentGame(id)) showPlayTournament(id);
    }
    // Nothing of the engines' during a scripted capture: its states come from files.
    if (options_.scripted) return;
    auto& list = playTournaments();
    if (list.empty() && !tour_engines_) return;
    if (!tour_engines_) tour_engines_ = std::make_unique<TourEngines>();
    const auto resolve = [this](const PlayTournament&, const TourPlayer& p) {
        TourEngines::Seat s;
        if (p.band > 0) {
            // The human-like opponent, as the Play page's (#129): Maia-3 at the player's rating (#252), its opponent
            // taken for one of its own rating, its moves drawn from a seed of the game's own.
            s.entry.name = maiaName(p.band);
            std::string why;
            const auto net = maia3Network(storage_.root(), &why);
            if (!net) {
                s.error = trf("Maia-3 is not in your profile: {}", why);
                return s;
            }
            s.computed = maiaPlayer(net, p.band, p.band, maiaSeed());
            return s;
        }
        const auto* e = engineNamed(p.engine);
        if (!e) {
            s.entry.name = p.engine;
            s.error      = trf("{} is no longer in your library", p.engine);
            return s;
        }
        s.entry = tourEngineEntry(*e, p);
        return s;
    };
    // During a game on Lichess, and while one holds the Board, nothing of the engines' (R17).
    const bool hold = liveGameOn() != nullptr;
    auto ended      = tour_engines_->poll(list, resolve, freeCores(), hold);
    for (auto& f : ended) {
        auto* t = playTournament(f.tournament);
        if (!t || f.game >= t->games.size() || t->games[f.game].played() || f.result.empty()) continue;
        auto& g = t->games[f.game];
        // Saved as the user's games are, its result as it counts.
        if (!f.pgn.moves.empty()) {
            f.pgn.result        = f.result;
            const bool chess960 = t->rules == study::Variant::Chess960;
            const auto pgn =
                study::lichessVariant(t->rules) ? gamePgn(GameTree{f.pgn, {}}, t->rules) : gamePgn(f.pgn, chess960);
            std::string error;
            if (const auto saved = appendPlayGame(pgn, error)) {
                g.database = shelf().entries()[saved->first].name;
                g.id       = static_cast<int64_t>(saved->second);
            } else {
                Console::instance().add(
                    trf("A game of “{}” is not saved in “{}”: {}", t->name, TR("My games against engines"), error),
                    true);
            }
            g.key = reviewKey(f.pgn);
        }
        recordTourGame(*t, f.game, f.result, f.reason, f.fault, epochNow(), tour_rng_);
        savePlayTournament(*t);
    }
}

void App::tagTournamentGame(ReplayGame& game, std::optional<int> you_rating) {
    const auto& k = engine_game_->kept;
    auto* t       = playTournament(k.tournament);
    if (!t || k.tournament_game < 0 || static_cast<std::size_t>(k.tournament_game) >= t->games.size()) return;
    setTourTags(game, *t, t->games[static_cast<std::size_t>(k.tournament_game)], you_rating);
}

void App::recordTournamentGame(const ReplayGame& game) {
    const auto& g = *engine_game_;
    auto* t       = playTournament(g.kept.tournament);
    const int i   = g.kept.tournament_game;
    if (!t || i < 0 || static_cast<std::size_t>(i) >= t->games.size()) return;
    auto& tg = t->games[static_cast<std::size_t>(i)];
    // A game stopped without a result is played again; one recorded already stays as it is.
    if (tg.played() || (game.result != "1-0" && game.result != "0-1" && game.result != "1/2-1/2")) return;
    if (g.origin) {
        tg.database = g.origin->name;
        tg.id       = static_cast<int64_t>(g.origin->id);
    }
    tg.key = reviewKey(game);
    recordTourGame(*t, static_cast<std::size_t>(i), game.result, game.final_comment, false, epochNow(), tour_rng_);
    savePlayTournament(*t);
    tour_shown_ = t->id;
}

bool App::playTournamentGame(const std::string& id) {
    tour_error_.clear();
    auto* t = playTournament(id);
    if (!t) return false;
    const auto next = nextUserGame(*t);
    if (!next) {
        tour_error_ = TR("No game of yours is paired yet.");
        return false;
    }
    // That game kept when RookStudio closed: resumed where it was.
    if (engine_game_ && engine_game_->waiting && engine_game_->kept.tournament == id &&
        engine_game_->kept.tournament_game == static_cast<int>(*next)) {
        resumeEngineGame();
        tour_error_ = play_error_;
        return play_error_.empty();
    }
    if (engine_game_ && engine_game_->over) closeEngineGame();
    const auto& g = t->games[*next];
    TourStart start;
    start.id       = t->id;
    start.name     = t->name;
    start.game     = *next;
    start.round    = g.round;
    start.settings = tourPlaySettings(*t, g, playSettings());
    start.white    = t->players[static_cast<std::size_t>(g.white)].you;
    if (!startEngineGame(std::nullopt, nullptr, &start)) {
        tour_error_ = play_error_;
        return false;
    }
    tour_shown_ = id;
    return true;
}

void App::openTournamentGame(const PlayTournament& t, std::size_t index) {
    if (index >= t.games.size()) return;
    const auto& tg = t.games[index];
    tour_error_.clear();
    // The user's game going on: back to it.
    if (engine_game_ && !engine_game_->over && engine_game_->kept.tournament == t.id &&
        engine_game_->kept.tournament_game == static_cast<int>(index)) {
        if (engine_game_->waiting || board_.watching)
            toStudyBoard();
        else
            backToEngineGame();
        return;
    }
    auto& sh = shelf();
    for (std::size_t i = 0; i < sh.entries().size(); ++i) {
        const auto& e = sh.entries()[i];
        if (e.source || e.name != tg.database) continue;
        std::shared_ptr<study::Database> db;
        try {
            db = sh.open(i);
        } catch (const std::exception&) {
        }
        if (!db) break;
        const auto snapshot = db->snapshot();
        const auto total    = snapshot->games();
        // Its number first, then the others from the last: the database may have changed since.
        std::vector<uint64_t> ids;
        if (tg.id >= 0 && static_cast<uint64_t>(tg.id) < total) ids.push_back(static_cast<uint64_t>(tg.id));
        for (uint64_t k = total; k-- > 0;)
            if (static_cast<int64_t>(k) != tg.id) ids.push_back(k);
        for (const auto id : ids) {
            if (snapshot->deleted(id)) continue;
            const auto pgn = study::importedPgn(snapshot->game(id));
            std::string error;
            const auto read = readPgnGame(pgn, error);
            if (!read || (!tg.key.empty() && reviewKey(*read) != tg.key)) continue;
            readOnBoard(pgn, trf("{}, game {}", e.name, ui::exactCount(id + 1)));
            BoardOrigin origin;
            origin.folder = e.folder;
            origin.name   = e.name;
            origin.id     = id;
            board_origin_ = std::move(origin);
            board_.ply    = static_cast<int>(board_.game.moves.size());
            board_.flip   = tg.black >= 0 && t.players[static_cast<std::size_t>(tg.black)].you;
            return;
        }
        break;
    }
    tour_error_ = tg.forfeit            ? std::string(TR("A game given up: nothing was played."))
                  : tg.database.empty() ? std::string(TR("This game was not saved in a database: nothing was played, "
                                                         "an engine could not start."))
                                        : trf("This game is no longer in “{}”.", tg.database);
}

void App::drawTournamentEndLine() {
    const auto& g = *engine_game_;
    const auto* t = playTournament(g.kept.tournament);
    if (!t) return;
    const auto table = tourTable(*t);
    const int place  = placeOf(table, 0);
    double points    = 0;
    for (const auto& row : table.rows)
        if (row.id == 0) points = row.points;
    {
        const ui::TopicRegion topic(guide::topics::TournamentOfYourOwn);
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(trf("{} · after round {}: you are {} of {}, {} points.", t->name, g.kept.tournament_round,
                    roundOrdinal(place), t->players.size(), tour::pointsText(points)));
        ImGui::PopStyleColor();
    }
    if (const auto next = nextUserGame(*t)) {
        const auto& n   = t->games[*next];
        const auto& opp = t->players[static_cast<std::size_t>(opponentOf(n, 0))];
        const auto label =
            trf("Next game · Enter: round {}, against {}, {}", n.round, playerText(opp), colourText(n.white == 0));
        if (primaryButton(fmt::format("{}###tour_next", label).c_str())) tour_play_next_ = t->id;
        tip(TR("The round's other games are being played, or played already, in the background."));
        ImGui::SameLine();
    } else {
        wrapped(tourOver(*t) ? std::string(TR("The tournament is over: its final standings are on its card."))
                             : trf("Round {} is paired once the round's other games are over: the tournament's card "
                                   "says which.",
                                   currentRound(*t)),
                true);
    }
    if (ImGui::Button(TR("The tournament ›"))) showPlayTournament(t->id);
}

// ---------------------------------------------------------------------------
// The Play page's part

void App::drawPlayTournament() {
    const ui::TopicRegion topic(guide::topics::TournamentOfYourOwn);
    auto& list       = playTournaments();
    const bool enter = keyboard::plain() && keyboard::enterPressed();
    ImGui::PushTextWrapPos();
    // The files that could not be read, said here once.
    if (!tour_set_aside_.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        for (const auto& file : tour_set_aside_)
            wrapped(trf("A tournament's file could not be read (damaged, or written by hand): it is set aside as {}.",
                        file.string()));
        ImGui::PopStyleColor();
        if (ImGui::SmallButton(TR("Understood##tour_aside"))) tour_set_aside_.clear();
    }
    // The tournaments: the one shown chosen, a new one.
    auto* shown = tour_new_ ? nullptr : shownTournament();
    if (!list.empty()) {
        bool first = true;
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            const auto& t    = *it;
            const auto label = tourOver(t) ? trf("{} · over", t.name)
                                           : trf("{} · round {} of {}", t.name,
                                                 std::min(currentRound(t), plannedRounds(t)), plannedRounds(t));
            if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(4));
            first = false;
            if (chip(label.c_str(), shown == &t, t.id.c_str())) showPlayTournament(t.id);
        }
        const char* add = TR("+ A new tournament");
        ui::sameLineOrWrap(ImGui::CalcTextSize(add).x + px(24), px(4));
        if (chip(add, shown == nullptr, "tour_new")) {
            tour_new_       = true;
            tour_giving_up_ = false;
        }
        tip(TR("Several tournaments may wait; one game is played at a time."));
        ImGui::Dummy(ImVec2(0, px(4)));
    }
    ImGui::PopTextWrapPos();
    if (!shown) {
        drawTournamentNew(enter);
        return;
    }
    drawTournamentShown(*shown, enter);
}

// ---------------------------------------------------------------------------
// A new tournament

void App::proposeTournament() {
    auto& d    = tour_draft_;
    d.proposed = true;
    d.edited   = false;
    if (d.name.empty()) {
        d.name  = proposedTourName(epochNow());
        d.clock = playSettings().clock;  // the Play page's time control, at first
        d.count = playSettings().count;
    }
    std::vector<FieldEngine> engines;
    for (const auto& e : engines_)
        if (!e.inactive && enginePlays(e, d.rules))
            if (const auto r = eloRange(e)) engines.push_back({e.name, r->min, r->max});
    // Maia-3 at any rating (#252), when it is in the profile; it knows chess from its start: not Chess960, nor a
    // variant.
    const bool maia = d.rules == study::Variant::Standard && maia3Present();
    d.opponents     = proposeField(playLevel().rating, engines, maia);
    // No engine with an Elo setting nor a network: the library's engines at full strength.
    for (const auto& e : engines_)
        if (static_cast<int>(d.opponents.size()) < TOUR_OPPONENTS && !e.inactive && enginePlays(e, d.rules) &&
            !eloRange(e)) {
            TourPlayer p;
            p.engine = e.name;
            d.opponents.push_back(p);
        }
    d.swiss_rounds = proposedSwissRounds(static_cast<int>(d.opponents.size()) + 1);
}

std::string App::tournamentDraftProblem() {
    const auto& d = tour_draft_;
    const int n   = static_cast<int>(d.opponents.size()) + 1;
    if (n < TOUR_MIN_PLAYERS)
        return trf("A tournament needs {} players at least: you and {} opponents.", TOUR_MIN_PLAYERS,
                   TOUR_MIN_PLAYERS - 1);
    if (n > TOUR_MAX_PLAYERS) return trf("{} players at most: remove an opponent.", TOUR_MAX_PLAYERS);
    for (const auto& p : d.opponents) {
        if (p.band > 0) {
            if (const auto off = wayOff(d.rules, PlayWay::Human); !off.empty())
                return trf("{}: {}", maiaName(p.band), off);
            if (!maia3Present())
                return TR("Maia-3 is not in your profile yet: the Play page downloads it once (Like a human).");
            continue;
        }
        const auto* e = engineNamed(p.engine);
        if (!e || e->inactive) return trf("{} is not in your library: choose another opponent.", p.engine);
        if (!enginePlays(*e, d.rules)) return enginePlaysText(*e, d.rules);
    }
    return {};
}

bool App::startTournament() {
    tour_error_.clear();
    if (auto problem = tournamentDraftProblem(); !problem.empty()) {
        tour_error_ = std::move(problem);
        return false;
    }
    const auto& d = tour_draft_;
    PlayTournament t;
    const auto now = epochNow();
    t.id           = newTournamentId(playFolder(), now);
    t.name         = d.name.empty() ? proposedTourName(now) : d.name;
    t.form         = d.form;
    TourPlayer you;
    you.you = true;
    you.elo = playLevel().rating;
    t.players.push_back(you);
    t.players.insert(t.players.end(), d.opponents.begin(), d.opponents.end());
    t.swiss_rounds    = std::clamp(d.swiss_rounds, 1, maxSwissRounds(static_cast<int>(t.players.size())));
    t.clock           = d.clock;
    t.fixed_too       = d.fixed_too;
    t.rules           = d.rules;
    t.chess960_number = d.chess960_number;
    t.count           = d.count;
    t.started         = now;
    t.maia3           = true;  // its Maia players are Maia-3's (#252)
    pairStart(t, tour_rng_);
    playTournaments().push_back(t);
    savePlayTournament(t);
    tour_shown_ = t.id;
    tour_new_   = false;
    tour_draft_ = {};
    // The user's first game at once, unless something else holds the Board: it then waits on the tournament's card.
    if (playLock().empty()) (void)playTournamentGame(t.id);
    return true;
}

void App::drawTournamentPlayers(bool& changed) {
    auto& d              = tour_draft_;
    const auto level     = playLevel();
    const auto rules     = d.rules;
    int remove           = -1;
    constexpr auto flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##tour_players", 3, flags)) {
        ImGui::TableSetupColumn("##who", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("##strength", ImGuiTableColumnFlags_WidthFixed, px(150));
        ImGui::TableSetupColumn("##remove", ImGuiTableColumnFlags_WidthFixed, px(28));
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        heading(TR("You"));
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%d", level.rating);
        tip(level.from == LevelRating::From::Engines ? TR("Your rating against engines.")
            : level.from == LevelRating::From::Lichess
                ? TR("Your Lichess rapid rating: you have no rating against engines yet.")
                : TR("1500: you have no rating against engines yet, nor a Lichess account linked."));
        ImGui::TableNextColumn();
        std::vector<const EngineEntry*> library;
        for (const auto& e : engines_)
            if (!e.inactive) library.push_back(&e);
        const bool maia_here = maia3Present();
        for (std::size_t i = 0; i < d.opponents.size(); ++i) {
            auto& p = d.opponents[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            // Who: an engine of the library, or Maia.
            const auto name = p.band > 0 ? std::string("Maia-3") : p.engine;
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##who", name.c_str())) {
                for (const auto* e : library) {
                    const auto why = enginePlaysText(*e, rules);
                    ImGui::BeginDisabled(!why.empty());
                    if (ImGui::Selectable(e->name.c_str(), p.band <= 0 && p.engine == e->name)) {
                        p.engine     = e->name;
                        p.band       = 0;
                        const auto r = eloRange(*e);
                        p.elo        = r ? std::clamp(p.elo > 0 ? p.elo : level.rating, r->min, r->max) : 0;
                        changed      = true;
                    }
                    ImGui::EndDisabled();
                    if (!why.empty()) tip(why);
                }
                const auto off = wayOff(rules, PlayWay::Human);
                ImGui::BeginDisabled(!off.empty() || !maia_here);
                if (ImGui::Selectable(TR("Maia-3, like a human"), p.band > 0)) {
                    p.band = maiaRating(level.rating);
                    p.engine.clear();
                    p.elo   = 0;
                    changed = true;
                }
                ImGui::EndDisabled();
                if (!off.empty())
                    tip(off);
                else if (!maia_here)
                    tip(TR("Maia-3 is not in your profile yet: the Play page downloads it once (Like a human)."));
                ImGui::EndCombo();
            }
            // Its strength: an Elo, Maia's rating, or its full strength.
            ImGui::TableNextColumn();
            if (p.band > 0) {
                int rating = p.band;
                ImGui::SetNextItemWidth(-1);
                if (ImGui::InputInt("##band", &rating, MAIA_RATING_STEP, 2 * MAIA_RATING_STEP)) {
                    p.band  = maiaRating(rating);
                    changed = true;
                }
                tip(trf("A Lichess blitz rating, from {} to {} by {}: Maia-3 plays as its players do.", MAIA_RATING_LOW,
                        MAIA_RATING_HIGH, MAIA_RATING_STEP));
            } else if (const auto* e = engineNamed(p.engine); e && eloRange(*e)) {
                const auto r = *eloRange(*e);
                int elo      = p.elo > 0 ? p.elo : level.rating;
                ImGui::SetNextItemWidth(-1);
                if (ImGui::InputInt("##elo", &elo, 50, 100)) {
                    p.elo   = std::clamp(elo, r.min, r.max);
                    changed = true;
                }
                tip(trf("The Elo {} aims at (UCI_Elo), on its own scale: from {} to {}.", e->name, r.min, r.max));
            } else {
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("%s", TR("full strength"));
                tip(
                    TR("No UCI_Elo setting: it plays at its full strength, and your games against it do not count for "
                       "your rating."));
            }
            ImGui::TableNextColumn();
            ImGui::BeginDisabled(static_cast<int>(d.opponents.size()) + 1 <= TOUR_MIN_PLAYERS);
            if (ImGui::SmallButton("×")) remove = static_cast<int>(i);
            ImGui::EndDisabled();
            tip(trf("{} players at least.", TOUR_MIN_PLAYERS));
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (remove >= 0) {
        d.opponents.erase(d.opponents.begin() + remove);
        changed = true;
    }
    // One more: the next engine of the library with an Elo, at the user's rating, else Maia, else an engine at its full
    // strength.
    ImGui::BeginDisabled(static_cast<int>(d.opponents.size()) + 1 >= TOUR_MAX_PLAYERS);
    if (ImGui::SmallButton(TR("+ An opponent"))) {
        TourPlayer p;
        const auto taken = [&](const TourPlayer& q) {
            return std::any_of(d.opponents.begin(), d.opponents.end(), [&](const TourPlayer& o) { return o == q; });
        };
        for (const auto& e : engines_) {
            if (e.inactive || !enginePlays(e, rules)) continue;
            const auto r = eloRange(e);
            TourPlayer q;
            q.engine = e.name;
            q.elo    = r ? std::clamp(level.rating, r->min, r->max) : 0;
            if (!taken(q)) {
                p = q;
                break;
            }
        }
        if (p.engine.empty() && wayOff(rules, PlayWay::Human).empty() && maia3Present())
            for (int b = maiaRating(level.rating); b <= MAIA_RATING_HIGH; b += MAIA_RATING_STEP)
                if (TourPlayer q{false, {}, 0, b}; !taken(q)) {
                    p = q;
                    break;
                }
        if (p.engine.empty() && p.band <= 0)
            for (const auto& e : engines_)
                if (!e.inactive && enginePlays(e, rules)) {
                    p.engine = e.name;
                    p.elo    = eloRange(e) ? std::clamp(level.rating + 50, eloRange(e)->min, eloRange(e)->max) : 0;
                    break;
                }
        if (!p.engine.empty() || p.band > 0) {
            d.opponents.push_back(p);
            changed = true;
        }
    }
    ImGui::EndDisabled();
    tip(trf("{} players at most: a round robin of {} already asks {} games of you.", TOUR_MAX_PLAYERS, TOUR_MAX_PLAYERS,
            TOUR_MAX_PLAYERS - 1));
    ImGui::SameLine(0, px(8));
    ImGui::PushTextWrapPos();
    wrapped(trf("Proposed around your rating ({}), from −{} to +{}: Maia-3 and engines set by their Elo, mixed; an "
                "engine may come twice at two strengths.",
                level.rating, TOUR_SPREAD, TOUR_SPREAD),
            true);
    ImGui::PopTextWrapPos();
    if (ImGui::SmallButton(TR("Propose again##tour"))) {
        proposeTournament();
        changed = false;
    }
    tip(TR("The field proposed anew around your rating, what you changed left aside."));
}

void App::drawTournamentNew(bool enter) {
    auto& d = tour_draft_;
    // Nobody to play against: an engine first, as the Play page says.
    if (engines_.empty() && !maia3Present()) {
        drawFirstEngineCard(TR("A tournament needs engines in your library, or Maia-3."));
        return;
    }
    if (!d.proposed) proposeTournament();
    const auto lock = playLock();
    if (ImGui::BeginTable("##tour_new_columns", 2, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("##form", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("##about", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ui::beginCard("##tour_new");
        const float label_w =
            std::max({ImGui::CalcTextSize(TR("Name")).x, ImGui::CalcTextSize(TR("Form")).x,
                      ImGui::CalcTextSize(TR("Time control")).x, ImGui::CalcTextSize(TR("The rules")).x}) +
            px(16);
        bool changed = false;
        // Its name.
        rowLabel(TR("Name"), label_w);
        char name[160];
        std::snprintf(name, sizeof(name), "%s", d.name.c_str());
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##tour_name", name, sizeof(name))) d.name = name;
        tip(TR("The games' Event."));
        // Its form.
        rowLabel(TR("Form"), label_w);
        ImGui::BeginGroup();
        const int n = static_cast<int>(d.opponents.size()) + 1;
        if (chip(TR("round robin"), d.form == TourForm::RoundRobin, "tour_rr")) d.form = TourForm::RoundRobin;
        tip(
            TR("Each player meets each other once, as FIDE's Berger tables pair them; with an odd number, each rests "
               "once, without a point."));
        const char* dbl = TR("double round robin");
        ui::sameLineOrWrap(ImGui::CalcTextSize(dbl).x + px(24), px(4));
        if (chip(dbl, d.form == TourForm::Double, "tour_double")) d.form = TourForm::Double;
        tip(TR("Twice: the return games with the colours reversed."));
        const auto swiss =
            trn("Swiss, {} round", "Swiss, {} rounds", static_cast<uint64_t>(d.swiss_rounds), d.swiss_rounds);
        ui::sameLineOrWrap(ImGui::CalcTextSize(swiss.c_str()).x + px(24), px(4));
        if (chip(swiss.c_str(), d.form == TourForm::Swiss, "tour_swiss")) d.form = TourForm::Swiss;
        tip(
            TR("Each round paired from the results, those with as many points against each other, never twice the same "
               "pair while it can be helped; a player without an opponent has a bye, one point."));
        if (d.form == TourForm::Swiss) {
            ImGui::SameLine(0, px(6));
            ImGui::SetNextItemWidth(px(90));
            int rounds = d.swiss_rounds;
            if (ImGui::InputInt("##tour_rounds", &rounds, 1, 1))
                d.swiss_rounds = std::clamp(rounds, 1, maxSwissRounds(n));
            tip(trf("From 1 to {} rounds with {} players.", maxSwissRounds(n), n));
        }
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, px(2)));
        // The players.
        heading(trn("The players · you and {} opponent", "The players · you and {} opponents",
                    static_cast<uint64_t>(d.opponents.size()), d.opponents.size())
                    .c_str());
        drawTournamentPlayers(changed);
        if (changed) d.edited = true;
        ImGui::Dummy(ImVec2(0, px(2)));
        // The time control: the Play page's chips, "Other…" included.
        {
            const ui::TopicRegion clock_topic(guide::topics::TimeControls);
            rowLabel(TR("Time control"), label_w);
            bool clock_changed = false;
            drawPlayClock(playSettings(), d.clock, 2, clock_changed);
            if (clock_changed) savePlaySettings();  // "Other…" kept for the Play page too
            if (d.clock.move_s > 0) {
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
                ImGui::Checkbox(
                    trf("You too: {} s a move (else without a clock)", fmt::format("{:g}", d.clock.move_s)).c_str(),
                    &d.fixed_too);
            }
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
            ImGui::TextDisabled(
                "%s", trf("your games; theirs among themselves at {}", timeControlText(TOUR_ENGINE_CLOCK)).c_str());
        }
        // The rules: chess, Chess960, a variant; every opponent must play it.
        {
            const ui::TopicRegion rules_topic(guide::topics::Variants);
            rowLabel(TR("The rules"), label_w);
            ImGui::BeginGroup();
            bool first = true;
            for (const auto rules : playRules()) {
                const auto label = rulesLabel(rules);
                if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(4));
                first = false;
                if (chip(label.c_str(), d.rules == rules,
                         fmt::format("tour_rules{}", static_cast<int>(rules)).c_str()) &&
                    d.rules != rules) {
                    d.rules = rules;
                    if (!d.edited) proposeTournament();  // the field proposed again for them, until edited by hand
                }
                tip(rulesTip(rules));
            }
            if (d.rules == study::Variant::Chess960) {
                const bool random = d.chess960_number < 0;
                if (chip(TR("at random"), random, "tour_960_random")) d.chess960_number = -1;
                tip(TR("A start drawn among the 960 at each round, the same for every game of the round."));
                ImGui::SameLine(0, px(4));
                if (chip(TR("by its number"), !random, "tour_960_number") && random) d.chess960_number = 518;
                if (!random) {
                    ImGui::SameLine(0, px(6));
                    ImGui::SetNextItemWidth(px(64));
                    int number = d.chess960_number;
                    if (ui::inputInt("##tour_960", &number)) d.chess960_number = std::clamp(number, 0, 959);
                }
            }
            ImGui::EndGroup();
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
            ImGui::PushTextWrapPos();
            wrapped(study::lichessVariant(d.rules)
                        ? trf("Every opponent plays {}: the engines whose UCI_Variant setting offers it; Maia knows "
                              "chess only.",
                              variantInSentence(d.rules))
                        : std::string(TR("Chess, or Chess960, or a variant: then every opponent must play it.")),
                    true);
            ImGui::PopTextWrapPos();
        }
        // The count, as the Play page's.
        {
            const ui::TopicRegion rating_topic(guide::topics::RatingAgainstEngines);
            PlayTournament probe;
            probe.players.push_back(TourPlayer{true, {}, playLevel().rating, 0});
            probe.clock     = d.clock;
            probe.fixed_too = d.fixed_too;
            probe.rules     = d.rules;
            // What the rule says of a game against the first opponent that could count, else the first; Maia-3 by the
            // model that plays (#253).
            auto why         = NotCounted::FullStrength;
            const auto model = maia3Model();
            for (const auto& p : d.opponents) {
                probe.players.resize(1);
                probe.players.push_back(p);
                TourGame g;
                g.round = 1, g.white = 0, g.black = 1, g.chess960 = d.chess960_number;
                why = tourCountWhy(probe, g, model);
                if (why == NotCounted::None) break;
            }
            const bool can = why == NotCounted::None;
            bool ticked    = d.count && can;
            ImGui::BeginDisabled(!can);
            if (ImGui::Checkbox(TR("Count your games for your rating (without aids, as on the Play page)"), &ticked))
                d.count = ticked;
            ImGui::EndDisabled();
            tip(can ? TR("Each game counts as the Play page's counted games do, against its opponent's declared "
                         "strength (an engine at full strength does not count; Maia-3 counts for its strength measured "
                         "against engines); until its end it has no takeback, no hint, no warning and no remarks. "
                         "Unticked, your games have the Play page's aids.")
                    : TR("These games cannot count: the words below say why."));
            if (!can) {
                ImGui::PushTextWrapPos();
                wrapped(countText(why, PlayWay::Engine, 0, why == NotCounted::Human ? model : std::string()), true);
                if (const auto more = countTip(why, PlayWay::Engine); !more.empty()) tip(more);  // Maia-3 (#253)
                ImGui::PopTextWrapPos();
            }
        }
        ImGui::Dummy(ImVec2(0, px(4)));
        // Start.
        const auto problem = tournamentDraftProblem();
        const bool ready   = problem.empty() && lock.empty();
        if (primaryButton((std::string(TR("Start")) + " · " + TR("Enter")).c_str(), ready) || (enter && ready))
            (void)startTournament();
        ImGui::SameLine(0, px(10));
        ImGui::AlignTextToFramePadding();
        {
            PlayTournament probe;
            probe.form         = d.form;
            probe.swiss_rounds = d.swiss_rounds;
            probe.players.resize(static_cast<std::size_t>(std::max(1, n)));
            ImGui::TextDisabled("%s", trn("{} round; your first game now", "{} rounds; your first game now",
                                          static_cast<uint64_t>(plannedRounds(probe)), plannedRounds(probe))
                                          .c_str());
        }
        ImGui::PushTextWrapPos();
        for (const std::string* text : std::initializer_list<const std::string*>{&lock, &problem, &tour_error_}) {
            if (text->empty()) continue;
            ImGui::PushStyleColor(ImGuiCol_Text, text == &tour_error_ ? ui::BAD : ui::WARN);
            wrapped(*text);
            ImGui::PopStyleColor();
        }
        ImGui::PopTextWrapPos();
        ui::endCard();

        // What happens, beside it.
        ImGui::TableNextColumn();
        ImGui::PushTextWrapPos();
        ui::beginCard("##tour_theirs");
        heading(TR("Their games among themselves"));
        wrapped(
            trf("Played in the background while you play yours, at {}: a round is ready when you finish yours. "
                "Their time control changes their strength little: Maia does not search, an engine set by its Elo "
                "keeps it.",
                timeControlText(TOUR_ENGINE_CLOCK)));
        wrapped(trf("One thread each, {} games at once at most, within the core budget (Settings): when it is short "
                    "they wait their turn. They wait during a game on Lichess.",
                    TOUR_PARALLEL),
                true);
        ui::endCard();
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::beginCard("##tour_pace");
        heading(TR("At your pace"));
        wrapped(
            TR("One game, then another tomorrow: the tournament waits between your games as long as it takes. "
               "Closing RookStudio during a game keeps it, as for any game (Resume)."));
        wrapped(
            TR("Home's “In progress” says where it stands; Enter leads there. Several tournaments may wait; one game "
               "is played at a time. Giving a tournament up loses your remaining games, after a preview."),
            true);
        ui::endCard();
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::beginCard("##tour_kept");
        heading(TR("What is kept"));
        wrapped(
            TR("Every game in “My games against engines”: Event the tournament's name, Round, WhiteElo and "
               "BlackElo. The tournament in your profile, read again at the next launch."));
        ui::endCard();
        ImGui::PopTextWrapPos();
        ImGui::EndTable();
    }
}

// ---------------------------------------------------------------------------
// The tournament shown

void App::drawTournamentShown(PlayTournament& t, bool enter) {
    const int planned = plannedRounds(t);
    const int round   = std::min(currentRound(t), planned);
    // Its name and what it is.
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.3f);
    ImGui::TextUnformatted(t.name.c_str());
    ImGui::PopFont();
    ImGui::SameLine(0, px(12));
    ImGui::AlignTextToFramePadding();
    auto details =
        fmt::format("{} · {} · {}", formText(t), trn("{} player", "{} players", t.players.size(), t.players.size()),
                    timeControlText(t.clock));
    if (t.rules != study::Variant::Standard) details += " · " + rulesLabel(t.rules);
    details += " · " + (tourOver(t) ? std::string(TR("over")) : trf("round {} of {}", round, planned));
    details += " · " + trf("started {}", ui::dayText(static_cast<std::time_t>(t.started)));
    ImGui::TextDisabled("%s", details.c_str());
    // Begun with Maia 1 (#252, point 9): its Maia players go on as Maia-3, said once, here.
    if (maiaNowMaia3(t)) {
        ImGui::PushTextWrapPos();
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(TR("Begun with Maia 1: its Maia players now play as Maia-3, at the same ratings."));
        ImGui::PopStyleColor();
        ImGui::PopTextWrapPos();
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    drawTournamentNext(t, enter && !tour_giving_up_);
    ImGui::Dummy(ImVec2(0, px(4)));
    const auto table = tourTable(t);
    // The standings and the crosstable side by side, the crosstable at its width; one under the other when the
    // standings would not keep their names whole beside it (a narrow window, the guide open, twelve players).
    const float crosstable = crosstableWidth(t);
    if (ImGui::GetContentRegionAvail().x - crosstable >= px(540)) {
        if (ImGui::BeginTable("##tour_tables", 2, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("##standings", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("##crosstable", ImGuiTableColumnFlags_WidthFixed, crosstable);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            drawTournamentStandings(t, table);
            ImGui::TableNextColumn();
            drawTournamentCrosstable(t, table);
            ImGui::EndTable();
        }
    } else {
        drawTournamentStandings(t, table);
        ImGui::Dummy(ImVec2(0, px(4)));
        drawTournamentCrosstable(t, table);
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    drawTournamentRounds(t);
    ImGui::Dummy(ImVec2(0, px(4)));
    if (tourOver(t)) return;
    if (tour_giving_up_) {
        drawTournamentGiveUp(t, enter);
        return;
    }
    const bool playing =
        engine_game_ && !engine_game_->over && !engine_game_->waiting && engine_game_->kept.tournament == t.id;
    ImGui::BeginDisabled(playing);
    if (ImGui::Button(TR("Give the tournament up…"))) tour_giving_up_ = true;
    ImGui::EndDisabled();
    tip(playing ? TR("Your game on the Board first: finish it, or resign it.")
                : TR("Your remaining games lost; what it writes and the standings after it are shown first."));
}

void App::drawTournamentNext(PlayTournament& t, bool enter) {
    const auto lock = playLock();
    beginTinted("##tour_next", ui::ACCENT, ui::Tint{0.08f, 0.55f, false, ImVec2(16, 10)});
    ImGui::PushTextWrapPos();
    const auto next    = nextUserGame(t);
    const auto table   = tourTable(t);
    const int place    = placeOf(table, 0);
    const bool here    = engine_game_ && !engine_game_->over && engine_game_->kept.tournament == t.id;
    const auto playing = [&](std::size_t i) { return tour_engines_ && tour_engines_->playing(t.id, i); };
    if (tourOver(t)) {
        double points = 0;
        for (const auto& row : table.rows)
            if (row.id == 0) points = row.points;
        heading((t.given_up ? trf("Given up: your remaining games were lost. You are {} of {}, {} points.",
                                  roundOrdinal(place), t.players.size(), tour::pointsText(points))
                            : trf("Over: you are {} of {}, {} points.", roundOrdinal(place), t.players.size(),
                                  tour::pointsText(points)))
                    .c_str());
        if (t.ended > 0) wrapped(trf("ended {}", ui::dayText(static_cast<std::time_t>(t.ended))), true);
    } else if (next) {
        const auto& g    = t.games[*next];
        const bool white = t.players[static_cast<std::size_t>(g.white)].you;
        const auto& opp  = t.players[static_cast<std::size_t>(opponentOf(g, 0))];
        const bool kept  = here && engine_game_->waiting;
        const auto text =
            here && !kept ? trf("Round {}: your game against {} is being played on the Board", g.round, playerText(opp))
            : kept ? trf("Round {}: your game against {} was kept when RookStudio closed", g.round, playerText(opp))
                   : trf("Round {}: your turn, against {}, {}", g.round, playerText(opp), colourText(white));
        ImGui::AlignTextToFramePadding();
        heading(text.c_str());
        ImGui::SameLine(0, px(14));
        const auto label = here && !kept ? std::string(TR("Back to it")) + " · " + TR("Enter")
                           : kept        ? std::string(TR("Resume")) + " · " + TR("Enter")
                                         : std::string(TR("Play")) + " · " + TR("Enter");
        const bool can   = here || lock.empty();
        if (primaryButton(fmt::format("{}###tour_play", label).c_str(), can) || (enter && can)) {
            if (here && !kept)
                openTournamentGame(t, *next);
            else
                (void)playTournamentGame(t.id);
        }
        if (!here && !lock.empty()) tip(lock);
        // What the round waits for, and the next one.
        auto waits = roundWaitText(t, g.round, playing);
        if (g.round < plannedRounds(t))
            waits += (waits.empty() ? "" : "; ") + trf("round {} starts after yours", g.round + 1);
        if (!waits.empty()) wrapped(waits, true);
        // Counted or not; against Maia-3, what it counts for (#253: its strength measured against engines, by the
        // model that plays).
        const auto model   = opp.band > 0 ? maia3Model() : std::string();
        const auto why     = tourCountWhy(t, g, model);
        const auto counted = opp.band > 0 ? maia3Strength(opp.band, model) : std::nullopt;
        wrapped(
            !t.count ? std::string(TR(
                           "Not counted for your rating: “Count your games” was unticked when the tournament began."))
            : why == NotCounted::None
                ? (counted ? trf("Counted for your rating: Maia-3 at {} counts for {} against engines.", opp.band,
                                 *counted)
                           : std::string(TR("Counted for your rating.")))  // the opponent's Elo is in the line above
                : countText(why, PlayWay::Engine, 0, model),
            true);
        if (const auto more = countTip(why, opp.band > 0 ? PlayWay::Human : PlayWay::Engine); t.count && !more.empty())
            tip(more);  // Maia-3 (#253)
    } else {
        // A Swiss's next round, paired once the last is over.
        const auto waits = roundWaitText(t, currentRound(t) - 1, playing);
        heading(trf("Round {} is paired once round {} is over", currentRound(t), currentRound(t) - 1).c_str());
        if (!waits.empty()) wrapped(waits, true);
    }
    // The engines' games, in the background.
    if (!tourOver(t) && tour_engines_) {
        const int going = tour_engines_->playingCount(t.id), waiting = tour_engines_->waitingCount(t.id);
        if (tour_engines_->held())
            wrapped(TR("The engines' games wait during your game on Lichess, and start again from the beginning after "
                       "it."),
                    true);
        else if (going > 0 || waiting > 0)
            wrapped(trf("The engines' games in the background: {} being played, {} waiting for a free core of the "
                        "budget.",
                        going, waiting),
                    true);
    }
    if (!tour_error_.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
        wrapped(tour_error_);
        ImGui::PopStyleColor();
    }
    ImGui::PopTextWrapPos();
    endTinted();
}

void App::drawTournamentStandings(const PlayTournament& t, const tour::Table& table) {
    ui::beginCard("##tour_standings");
    heading(TR("The standings"));
    const bool swiss     = t.form == TourForm::Swiss;
    const int columns    = swiss ? 10 : 9;
    constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit |
                           ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##tour_standings_table", columns, flags)) {
        ImGui::TableSetupColumn("#");
        ImGui::TableSetupColumn(TR("Player"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Strength"));
        ImGui::TableSetupColumn(TR("Points"));
        ImGui::TableSetupColumn(TR("Games"));
        ImGui::TableSetupColumn("+");
        ImGui::TableSetupColumn("=");
        ImGui::TableSetupColumn("−");
        if (swiss) ImGui::TableSetupColumn("BH");
        ImGui::TableSetupColumn("SB");
        ImGui::TableHeadersRow();
        for (std::size_t i = 0; i < table.rows.size(); ++i) {
            const auto& r     = table.rows[i];
            const auto& p     = t.players[static_cast<std::size_t>(r.id)];
            const bool you    = p.you;
            const auto colour = ImGui::ColorConvertU32ToFloat4(ui::ACCENT);
            const auto cell   = [&](const std::string& text, bool grey = false) {
                ImGui::TableNextColumn();
                if (you)
                    ImGui::TextColored(colour, "%s", text.c_str());
                else if (grey)
                    ImGui::TextDisabled("%s", text.c_str());
                else
                    ImGui::TextUnformatted(text.c_str());
            };
            ImGui::TableNextRow();
            cell(std::to_string(i + 1), true);
            cell(r.name);
            cell(declaredStrength(p) > 0 ? std::to_string(declaredStrength(p)) : std::string(TR("full")), true);
            cell(tour::pointsText(r.points));
            cell(std::to_string(r.games), true);
            cell(std::to_string(r.wins), true);
            cell(std::to_string(r.draws), true);
            cell(std::to_string(r.losses), true);
            if (swiss) cell(fmt::format("{:.1f}", r.buchholz), true);
            cell(fmt::format("{:.2f}", r.sb), true);
            if (r.byes > 0 && ImGui::IsItemHovered())
                ImGui::SetTooltip(
                    "%s",
                    trn("{} bye, one point", "{} byes, a point each", static_cast<uint64_t>(r.byes), r.byes).c_str());
        }
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos();
    wrapped(swiss ? TR("Ranked by points, then Buchholz (BH), then Sonneborn-Berger (SB).")
                  : TR("Ranked by points, then Sonneborn-Berger (SB), then the games among those tied."),
            true);
    ImGui::PopTextWrapPos();
    ui::endCard();
}

void App::drawTournamentCrosstable(const PlayTournament& t, const tour::Table& table) {
    ui::beginCard("##tour_crosstable");
    heading(TR("The crosstable"));
    const int n          = static_cast<int>(table.rows.size());
    const auto next      = nextUserGame(t);
    const int current    = currentRound(t);
    constexpr auto flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_PadOuterX;
    const float cell     = crosstableCell(t);
    std::optional<std::size_t> open;
    if (ImGui::BeginTable("##tour_xt", n + 2, flags)) {
        ImGui::TableSetupColumn("##name", ImGuiTableColumnFlags_WidthFixed, crosstableNames(n));
        for (int c = 0; c < n; ++c)
            ImGui::TableSetupColumn(fmt::format("{}##c{}", c + 1, c).c_str(), ImGuiTableColumnFlags_WidthFixed, cell);
        ImGui::TableSetupColumn(TR("Pts"), ImGuiTableColumnFlags_WidthFixed, px(36));
        ImGui::TableHeadersRow();
        for (int i = 0; i < n; ++i) {
            const auto& r  = table.rows[static_cast<std::size_t>(i)];
            const bool you = t.players[static_cast<std::size_t>(r.id)].you;
            ImGui::PushID(i);
            ImGui::TableNextRow(0, px(26));
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            const auto name = fmt::format("{}. {}", i + 1, r.name);
            if (you)
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", name.c_str());
            else
                ImGui::TextUnformatted(name.c_str());
            for (int c = 0; c < n; ++c) {
                ImGui::TableNextColumn();
                const auto& col = table.rows[static_cast<std::size_t>(c)];
                const auto at   = ImGui::GetCursorScreenPos();
                auto* dl        = ImGui::GetWindowDrawList();
                if (col.id == r.id) {
                    dl->AddRectFilled(at, ImVec2(at.x + cell - px(6), at.y + ImGui::GetFrameHeight()),
                                      ImGui::GetColorU32(ImGuiCol_FrameBg), px(4));
                    continue;
                }
                // Their games, in round order: a result shown, the user's game to play by its round, one being played.
                bool first = true;
                for (std::size_t k = 0; k < t.games.size(); ++k) {
                    const auto& g = t.games[k];
                    if (g.bye() || !g.has(r.id) || !g.has(col.id)) continue;
                    std::string text;
                    bool mark = false;
                    if (g.played() && g.round <= current)
                        text = resultFor(g, r.id);
                    else if (next && *next == k)
                        text = roundOrdinal(g.round), mark = true;
                    else if (!g.played() && tour_engines_ && tour_engines_->playing(t.id, k) && g.round <= current)
                        text = "…";
                    if (text.empty()) continue;
                    if (!first) ImGui::SameLine(0, px(4));
                    first          = false;
                    const auto pos = ImGui::GetCursorScreenPos();
                    const auto sz  = ImGui::CalcTextSize(text.c_str());
                    if (mark)
                        dl->AddRect(ImVec2(pos.x - px(3), pos.y - px(1)),
                                    ImVec2(pos.x + sz.x + px(3), pos.y + ImGui::GetFrameHeight() - px(3)), ui::ACCENT,
                                    px(4));
                    if (mark) ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
                    ImGui::AlignTextToFramePadding();
                    if (ImGui::Selectable(fmt::format("{}##g{}", text, k).c_str(), false, 0, ImVec2(sz.x, 0)) &&
                        (g.played() || mark))
                        open = k;
                    if (mark) ImGui::PopStyleColor();
                    if (ImGui::IsItemHovered()) {
                        const auto& w = t.players[static_cast<std::size_t>(g.white)];
                        const auto& b = t.players[static_cast<std::size_t>(g.black)];
                        ImGui::SetTooltip(
                            "%s", (g.played() ? trf("Round {}: {} – {} {}{} · a click opens it on the Board", g.round,
                                                    playerText(w), playerText(b), resultText(g.result),
                                                    g.reason.empty() ? "" : " (" + g.reason + ")")
                                   : mark     ? trf("Round {}: your game, to play · a click plays it", g.round)
                                              : trf("Round {}: being played", g.round))
                                      .c_str());
                    }
                }
            }
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(tour::pointsText(r.points).c_str());
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos();
    if (next)
        wrapped(trf("A click on a result opens the game on the Board; “{}”: your game of round {}, to play.",
                    roundOrdinal(t.games[*next].round), t.games[*next].round),
                true);
    else
        wrapped(TR("A click on a result opens the game on the Board."), true);
    ImGui::PopTextWrapPos();
    ui::endCard();
    if (open) {
        if (next && *next == *open)
            (void)playTournamentGame(t.id);
        else
            openTournamentGame(t, *open);
    }
}

void App::drawTournamentRounds(const PlayTournament& t) {
    ui::beginCard("##tour_rounds");
    heading(TR("The rounds"));
    ImGui::PushTextWrapPos();
    const int current = std::min(currentRound(t), plannedRounds(t));
    const int last    = tourOver(t) ? plannedRounds(t) : current;
    for (int round = 1; round <= last; ++round) {
        std::string line = std::to_string(round);
        std::vector<bool> in(t.players.size(), false);
        bool any = false;
        for (std::size_t k = 0; k < t.games.size(); ++k) {
            const auto& g = t.games[k];
            if (g.round != round) continue;
            any                                   = true;
            in[static_cast<std::size_t>(g.white)] = true;
            const auto& w                         = t.players[static_cast<std::size_t>(g.white)];
            if (g.bye()) {
                line += " · " + trf("{}: a bye, one point", playerShort(w));
                continue;
            }
            in[static_cast<std::size_t>(g.black)] = true;
            const auto& b                         = t.players[static_cast<std::size_t>(g.black)];
            auto game                             = fmt::format("{}–{}", playerShort(w), playerShort(b));
            if (g.played()) {
                game += " " + resultText(g.result);
                if (g.forfeit)
                    game += " " + std::string(TR("(given up)"));
                else if (g.fault)
                    game += " (" + g.reason + ")";
            } else if (g.has(0)) {
                game += ", " + std::string(TR("to play"));
            } else if (tour_engines_ && tour_engines_->playing(t.id, k)) {
                game += ", " + std::string(TR("being played"));
            } else {
                game += ", " + std::string(TR("waiting"));
            }
            line += " · " + game;
        }
        if (!any) {
            line += " · " + std::string(TR("paired once the round before is over"));
        } else {
            // A round robin with an odd number: who rests.
            for (std::size_t p = 0; p < t.players.size(); ++p)
                if (!in[p] && t.form != TourForm::Swiss)
                    line += " · " + (t.players[p].you ? std::string(TR("you rest"))
                                                      : trf("{} rests", playerShort(t.players[p])));
        }
        wrapped(line, round < current);
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
}

void App::drawTournamentGiveUp(PlayTournament& t, bool enter) {
    const auto preview = giveUpPreview(t);
    beginTinted("##tour_give_up", ui::WARN);
    ImGui::PushTextWrapPos();
    heading(trf("Give “{}” up?", t.name).c_str());
    std::string lost;
    for (const auto i : preview.lost) {
        const auto& g = t.games[i];
        lost += (lost.empty() ? "" : ", ") +
                trf("round {} against {}", g.round, playerShort(t.players[static_cast<std::size_t>(opponentOf(g, 0))]));
    }
    if (!preview.lost.empty())
        wrapped(
            trn("Your {0} remaining game is lost, written “given up” in the tournament (nothing in your databases: it "
                "is not played): {1}.",
                "Your {0} remaining games are lost, written “given up” in the tournament (nothing in your "
                "databases: they are not played): {1}.",
                preview.lost.size(), preview.lost.size(), lost));
    if (!preview.unplayed.empty() || preview.unpaired > 0)
        wrapped(
            trf("The engines' games not played yet ({}) are not played{}; the tournament ends here.",
                preview.unplayed.size(),
                preview.unpaired > 0 ? trn(", nor the {} round not paired yet", ", nor the {} rounds not paired yet",
                                           static_cast<uint64_t>(preview.unpaired), preview.unpaired)
                                     : std::string()),
            true);
    wrapped(TR("Not counted for your rating: those games are not played. The standings then:"), true);
    std::string standings;
    for (std::size_t i = 0; i < preview.after.rows.size(); ++i) {
        const auto& r = preview.after.rows[i];
        standings +=
            (standings.empty() ? "" : " · ") + fmt::format("{}. {} {}", i + 1, r.name, tour::pointsText(r.points));
    }
    wrapped(standings);
    const bool esc = keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (primaryButton((std::string(TR("Give it up")) + " · " + TR("Enter")).c_str(), true, ui::WARN) || enter) {
        if (tour_engines_) tour_engines_->stop(t.id);
        giveUp(t, epochNow());
        savePlayTournament(t);
        tour_giving_up_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button((std::string(TR("Keep playing")) + " · " + TR("Esc")).c_str()) || esc) tour_giving_up_ = false;
    ImGui::PopTextWrapPos();
    endTinted();
}

}  // namespace fcg
