// Novelties looked for along a line (#179, mockup M23, board 6), one more kind of analysis project. Its sheet opens in
// the Analysis projects page's place from the Board's line (Ctrl+K "Look for novelties along this line", or the page's
// button), or from a branch of a repertoire (the Openings page's tree, a row's right button, Ctrl+K): the side's
// positions along it, a good move (within 0.30 of the best, an engine of the library, MultiPV 6), a rare one (5 games
// at most in the databases with an opening tree, and Lichess's explorer when the account is linked and the source
// chosen), the time (depth 24, about a minute a position, or a night for a whole branch); ← → the time, Enter starts.
// Then each position a card as its search ends: the games' move, the candidates with their value (White's), their
// games and how far they are from the best, a move beyond the window kept for reference; a candidate chosen goes on the
// Board, into the repertoire as a variation (Ctrl+Z takes it back), or is searched longer with its continuation.
// The work itself is novelty_searches.hpp's, the rules study/novelties.hpp's.

#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>

#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <fmt/include/fmt/format.h>

#include <commentary/openings.hpp>
#include <commentary/position.hpp>
#include <study/novelties.hpp>
#include <study/repertoire_tree.hpp>
#include <study/scan_board.hpp>

#include "analysis_projects_page.hpp"
#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_api.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

int64_t nowSeconds() { return static_cast<int64_t>(std::time(nullptr)); }

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

ImVec4 colour(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

// A label in the title font, with its tooltip.
void heading(const char* text, const std::string& tooltip) {
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
    tip(tooltip);
}

// A value from its mover's point of view, as White's: "+0.22", "#3", "#-2".
std::string whiteEval(int cp, int mate, chess::Color mover) {
    if (mover == chess::Color::BLACK) cp = -cp, mate = -mate;
    if (mate > 0) return fmt::format("#{}", mate);
    if (mate < 0) return fmt::format("#-{}", -mate);
    return fmt::format("{:+.2f}", cp / 100.0);
}

// The moves of a line, numbered from `board`, in the interface's letters: "4.c3 Nc6 5.Nf3", "5…Qb6 6.a3".
std::string lineText(chess::Board board, const std::vector<chess::Move>& line, std::size_t most = 99) {
    std::string out;
    for (std::size_t i = 0; i < line.size() && i < most; ++i) {
        if (!out.empty()) out += ' ';
        auto text = ui::numbered(board, line[i]);
        if (i > 0 && board.sideToMove() == chess::Color::BLACK) {
            const auto dots = text.find("…");
            if (dots != std::string::npos) text = text.substr(dots + std::string("…").size());
        }
        out += text;
        board.makeMove<false>(line[i]);
    }
    if (line.size() > most) out += " …";
    return out;
}

// UCI moves played from `board`, as far as they are legal.
std::vector<chess::Move> movesOf(chess::Board board, const std::vector<std::string>& uci) {
    std::vector<chess::Move> out;
    for (const auto& text : uci) {
        try {
            const auto move = chess::uci::uciToMove(board, text);
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (std::find(legal.begin(), legal.end(), move) == legal.end()) break;
            out.push_back(move);
            board.makeMove<false>(move);
        } catch (...) {
            break;
        }
    }
    return out;
}

// The opening a line from the usual start reaches, by its name.
std::optional<std::string> openingOf(const std::vector<chess::Move>& moves) {
    auto pos = commentary::Position::initial();
    std::vector<commentary::Move> list;
    for (const auto& m : moves) {
        const auto move = pos.parseUci(chess::uci::moveToUci(m, false));
        if (!move) break;
        list.push_back(*move);
        pos.playUnchecked(*move);
    }
    return commentary::openingName(list);
}

// Whether a search starts from the usual position: a repertoire's lines do.
bool standardStart(const NoveltySearch& s) { return s.start_fen.empty() || s.start_fen == chess::constants::STARTPOS; }

const char* sideName(chess::Color side) { return side == chess::Color::WHITE ? TR("White") : TR("Black"); }

const char* NOVELTY_TIP =
    N_("A novelty: a good move your databases have rarely or never seen, to surprise an opponent with. Other programs "
       "call it a TN, a theoretical novelty.");
const char* GOOD_TIP =
    N_("The engine searches each position's best moves together (MultiPV 6, other programs say several lines or "
       "variations); a move within 0.30 pawns of the best is good.");
const char* RARE_TIP =
    N_("Played in 5 games at most: those of your databases with an opening tree, and of Lichess's explorer (its "
       "players rated 2000 and more) when your account is linked and you tick it.");
const char* KEPT_TIP =
    N_("Each search is kept in your analyses, with the projects' and the Board's: the Board's Tree tab shows what each "
       "move is worth in its Yours column.");

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The searches, and what their thread reads of the program

NoveltySearches& App::novelties() {
    if (novelties_) return *novelties_;
    NoveltySearches::Hooks hooks;
    hooks.engine = [this](const std::string& name) -> std::optional<EngineEntry> {
        std::lock_guard lock(novelty_mutex_);
        for (const auto& e : novelty_engines_)
            if (e.name == name) return e;
        return std::nullopt;
    };
    hooks.games = [this](const chess::Board& board) -> std::optional<study::TreeAnswer> {
        study::MovesAt games;
        {
            std::lock_guard lock(novelty_mutex_);
            games = novelty_games_;
        }
        study::ScanBoard scan;
        if (!games || !scan.setFen(board.getFen(), board.chess960())) return std::nullopt;
        return games(scan);
    };
    hooks.linked = [this] { return novelty_linked_.load(); };
    hooks.store  = [this] { return analysis_projects_ ? analysis_projects_->projects().store() : nullptr; };
    // Lichess's explorer, as the projects ask it (its players rated 2000 and more), its answer kept with theirs: a
    // position asked once. What leaves the machine: the position, with the account's token.
    hooks.explorer = [this, stop = jobs_.cancelFlag()](const chess::Board& board,
                                                       std::string& error) -> std::optional<study::HumanMoves> {
        auto* store = analysis_projects_ ? analysis_projects_->projects().store() : nullptr;
        if (store)
            if (auto kept = store->humans(study::analysisKey(board))) return kept;
        lichess::ExplorerQuery q;
        q.source    = lichess::ExplorerSource::Lichess;
        q.fen       = board.getFen();
        q.speeds    = {"blitz", "rapid", "classical", "correspondence"};
        q.ratings   = {2000, 2200, 2500};
        q.moves     = static_cast<int>(study::EXPLORER_MOVES);
        q.top_games = 0;
        {
            std::lock_guard lock(novelty_mutex_);
            q.token = novelty_token_;
        }
        if (q.token.empty()) {
            error = TR("no Lichess account is linked");
            return std::nullopt;
        }
        const auto a = lichess::explorer(q, stop.get());
        if (a.failed() && a.value == std::nullopt) {
            error = lichess::describe(a);
            return std::nullopt;
        }
        study::HumanMoves h;
        h.at = nowSeconds();
        if (a.value) {
            h.games = a.value->white + a.value->draws + a.value->black;
            for (const auto& m : a.value->moves) {
                try {
                    h.moves.emplace_back(chess::uci::uciToMove(board, m.uci).move(), m.white + m.draws + m.black);
                } catch (...) {
                }
            }
        }
        if (store) (void)store->keepHumans(board, h);
        return h;
    };
    novelties_ = std::make_unique<NoveltySearches>(storage_.root() / "analysis-novelties", std::move(hooks));
    novelties_->start();
    return *novelties_;
}

void App::pollNovelties() {
    if (!novelties_ && !novelty_sheet_ && !std::filesystem::exists(storage_.root() / "analysis-novelties")) return;
    auto& n          = novelties();
    const bool live  = liveGameOn() != nullptr;
    const bool quiet = options_.scripted;  // the captures: the searches shown as kept, their engines left alone
    // The cores the projects have: a running search counts as one more project, with as much as each.
    int projects = 0;
    for (const auto& p : analysis_projects_->projects().projects()) projects += p.running ? 1 : 0;
    const int free = std::max(0, freeCores());
    n.setAllowance(live || quiet ? 0 : projects > 0 ? std::max(1, free / (1 + projects)) : free);
    // Fair play: the positions of the user's games in progress.
    std::vector<uint64_t> in_progress;
    for (const auto& g : lichess_playing_) {
        if (g.fen.empty()) continue;
        try {
            in_progress.push_back(study::analysisKey(chess::Board(g.fen)));
        } catch (...) {
        }
    }
    n.setHold(live, std::move(in_progress));
    novelty_linked_ = !quiet && study::asksExplorer(true, lichess_account_ && !lichess_account_->token.empty(), live);
    // What the thread reads, copied every few seconds: the library, the token, the databases' trees (while a search
    // runs or the sheet is open).
    const double now = ImGui::GetTime();
    if (now - novelty_copied_at_ < 2.0) return;
    novelty_copied_at_ = now;
    study::MovesAt games;
    if (n.anyRunning() || novelty_sheet_ || page_ == Page::Analysis) {
        std::vector<study::TreeBase> bases;
        auto& dbs = shelf();
        for (std::size_t i = 0; i < dbs.entries().size(); ++i)
            if (!dbs.entries()[i].source)
                if (const auto src = dbs.treeSource(i); src && src->tree) bases.push_back({src->snapshot, src->tree});
        novelty_trees_ = bases.size();
        if (!bases.empty()) games = study::treeMoves(std::move(bases));
    }
    std::lock_guard lock(novelty_mutex_);
    novelty_engines_ = engines_;
    novelty_token_   = lichess_account_ ? lichess_account_->token : std::string();
    if (games || !n.anyRunning()) novelty_games_ = std::move(games);
}

std::vector<GameQueueEntry> App::noveltyEntries() {
    if (!novelties_ && !std::filesystem::exists(storage_.root() / "analysis-novelties")) return {};
    auto& n = novelties();
    if (novelty_entries_of_ == n.version()) return novelty_entries_;
    novelty_entries_of_ = n.version();
    novelty_entries_.clear();
    novelty_progress_.clear();
    for (const auto& s : n.all()) {
        const auto c    = noveltyCounts(s);
        const bool work = c.waiting > 0 || std::any_of(s.positions.begin(), s.positions.end(),
                                                       [](const NoveltyPosition& p) { return !p.deepen.empty(); });
        auto sub        = trf("novelties · {} of {} positions", c.done + c.failed, s.positions.size()) + " · " +
                          (s.running ? std::string(TR("running"))
                           : work    ? std::string(TR("paused"))
                                     : std::string(TR("done")));
        novelty_entries_.push_back({s.id, s.name, std::move(sub), s.running});
        novelty_progress_.push_back(s.positions.empty() ? 0.0f
                                                        : static_cast<float>(c.done + c.failed) /
                                                              static_cast<float>(s.positions.size()));
    }
    return novelty_entries_;
}

// ---------------------------------------------------------------------------------------------------------------------
// The sheet

void App::openNoveltiesFromBoard() {
    if (variantRefuses(VariantOff::Tree)) return;  // a variant's game (#215)
    const auto& b = board_;
    NoveltySheet sheet;
    sheet.opened_at = ImGui::GetFrameCount();
    if (b.chess960) {
        boardToast(TR("Novelties are looked for in standard chess: this game is Chess960."));
        return;
    }
    try {
        sheet.start = b.game.start_fen.empty() ? chess::Board() : chess::Board(b.game.start_fen);
    } catch (...) {
        return;
    }
    chess::Board at = sheet.start;
    for (int i = 0; i < b.ply && i < static_cast<int>(b.game.moves.size()); ++i) {
        const auto m = b.game.moves[static_cast<std::size_t>(i)].move;
        sheet.line.push_back(m);
        at.makeMove<false>(m);
    }
    auto& s     = sheet.search;
    s.side      = at.sideToMove();
    s.start_fen = b.game.start_fen == chess::constants::STARTPOS ? std::string() : b.game.start_fen;
    s.from_move = study::defaultFromMove(sheet.start, sheet.line, s.side);
    s.lichess   = false;  // R16: only when ticked
    if (const auto* e = analysisEngine(); e && e->protocol == "uci") s.engine = e->name;
    for (const auto& e : engines_)
        if (s.engine.empty() && e.protocol == "uci") s.engine = e.name;
    novelty_sheet_     = std::move(sheet);
    novelty_copied_at_ = -100;  // the databases' trees counted at once
    makeNoveltyPositions();
    page_ = Page::Analysis;
    followPage();
}

bool App::openNoveltiesFromBranch(std::size_t index) {
    auto& r = repertoires();
    if (index >= r.entries().size()) return false;
    const auto& rows = repertoireRows(index);
    if (rows.empty()) return false;
    NoveltySheet sheet;
    sheet.opened_at  = ImGui::GetFrameCount();
    sheet.branch     = index;
    sheet.row        = std::min(rep_tree_.row, rows.size() - 1);
    sheet.from       = rep_tree_.from;
    sheet.board_side = false;
    auto& s          = sheet.search;
    s.side           = r.entries()[index].side;
    s.branch         = true;
    s.repertoire     = r.entries()[index].name;
    // The branch's first position: its row's moves before `from`.
    chess::Board b;
    for (const auto& san : rows[sheet.row].lineTo(sheet.from)) {
        try {
            const auto m = chess::uci::parseSan(b, san);
            sheet.line.push_back(m);
            b.makeMove<false>(m);
        } catch (...) {
            break;
        }
    }
    const auto all = study::branchSpots(rows, sheet.row, sheet.from, 1);
    s.from_move    = study::NOVELTY_FROM_MOVE;
    if (!all.empty() && static_cast<int>(all.back().board.fullMoveNumber()) < s.from_move)
        s.from_move = static_cast<int>(all.front().board.fullMoveNumber());
    if (const auto* e = analysisEngine(); e && e->protocol == "uci") s.engine = e->name;
    for (const auto& e : engines_)
        if (s.engine.empty() && e.protocol == "uci") s.engine = e.name;
    novelty_sheet_     = std::move(sheet);
    novelty_copied_at_ = -100;
    makeNoveltyPositions();
    page_ = Page::Analysis;
    followPage();
    return true;
}

void App::makeNoveltyPositions() {
    if (!novelty_sheet_) return;
    auto& sh = *novelty_sheet_;
    auto& s  = sh.search;
    s.line.clear();
    chess::Board b = sh.start;
    for (const auto& m : sh.line) {
        s.line.push_back(chess::uci::moveToUci(m, false));
        b.makeMove<false>(m);
    }
    std::vector<study::NoveltySpot> spots;
    std::vector<chess::Move> named = sh.line;  // what names it: the line, or the branch's first row
    if (sh.branch) {
        auto& r = repertoires();
        if (*sh.branch < r.entries().size()) {
            const auto& rows = repertoireRows(*sh.branch);
            if (sh.row < rows.size()) {
                spots = study::branchSpots(rows, sh.row, sh.from, s.from_move);
                named.clear();
                chess::Board at;
                for (const auto& san : rows[sh.row].line()) {
                    try {
                        const auto m = chess::uci::parseSan(at, san);
                        named.push_back(m);
                        at.makeMove<false>(m);
                    } catch (...) {
                        break;
                    }
                }
            }
        }
    } else {
        spots = study::lineSpots(sh.start, sh.line, s.side, s.from_move);
    }
    s.positions = waitingPositions(spots, sh.start);
    // Its name: the opening reached, and the side.
    const auto opening = s.start_fen.empty() ? openingOf(named) : std::nullopt;
    const auto where = opening ? *opening : named.empty() ? std::string(TR("The start")) : lineText(sh.start, named, 6);
    s.name           = trf("{}, {}", where, sideName(s.side));
}

bool App::drawNoveltySheet() {
    if (!novelty_sheet_) return false;
    auto& sh = *novelty_sheet_;
    auto& s  = sh.search;
    const ui::TopicRegion topic(guide::topics::Novelties);
    // Its keys: ← → the time, Enter starts, Escape goes back; not the Enter that chose the command.
    bool go = false;
    if (keyboard::plain()) {
        // The sheet's own: the window's keyboard navigation does not move with them.
        const auto owner = ImGui::GetID("##novelty_sheet_keys");
        for (const auto key :
             {ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Escape})
            ImGui::SetKeyOwner(key, owner);
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) s.night = false;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) s.night = true;
        if (keyboard::enterPressed() && ImGui::GetFrameCount() > sh.opened_at + 1) go = true;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            novelty_sheet_.reset();
            return true;
        }
    }
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(trf("Novelties · {}", s.name).c_str());
    ImGui::PopFont();
    tip(TR(NOVELTY_TIP));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("· one more kind of analysis project · Escape goes back without starting anything"));
    const float avail = ImGui::GetContentRegionAvail().x;
    const bool two    = avail > px(900);
    const float left  = two ? std::min(px(400), avail * 0.4f) : avail;
    {
        const ui::Child column("##novelty_sheet", ImVec2(left, 0));
        {
            const ui::Card card("##novelty_settings");
            drawNoveltySettings(s, true);
            if (!sh.error.empty()) ImGui::TextColored(colour(ui::WARN), "%s", sh.error.c_str());
            ImGui::Separator();
            const bool can = !s.engine.empty() && !s.positions.empty();
            if (ui::primaryButton(TR("Start · Enter"), can)) go = true;
            if (!can)
                tip(s.engine.empty() ? TR("An engine first: one of the library")
                                     : TR("No position of yours to look at"));
            ImGui::SameLine();
            if (ImGui::Button(TR("Cancel · Escape"))) {
                novelty_sheet_.reset();
                return true;
            }
            ImGui::TextDisabled("%s", TR("← → the time · Enter starts"));
        }
    }
    if (two) {
        ImGui::SameLine();
        const ui::Child column("##novelty_sheet_right", ImVec2(0, 0));
        const ui::Card card("##novelty_sheet_waiting");
        heading(TR("The candidates"), TR(NOVELTY_TIP));
        ImGui::PushTextWrapPos(0);
        ImGui::TextDisabled("%s",
                            TR("Each position's candidates come here as its search ends: the good moves rarely or "
                               "never played, their value (White's), their games and how far they are from the "
                               "best. A move a little beyond is kept for reference."));
        ImGui::PopTextWrapPos();
    }
    if (!go || s.engine.empty() || s.positions.empty()) return true;
    auto search    = s;
    search.running = true;
    const auto id  = novelties().add(std::move(search), nowSeconds());
    novelty_sheet_.reset();
    analysis_projects_->show(id);
    novelty_shown_ = {};
    return true;
}

void App::drawNoveltySettings(const NoveltySearch& shown, bool sheet) {
    auto* sh         = sheet && novelty_sheet_ ? &*novelty_sheet_ : nullptr;
    auto& s          = sh ? sh->search : const_cast<NoveltySearch&>(shown);
    bool remake      = false;
    const auto start = noveltyStart(s);
    const auto line  = movesOf(start, s.line);
    ImGui::PushTextWrapPos(0);
    // The line, or the branch.
    if (s.branch) {
        heading(TR("The branch"), TR("A branch of your repertoire: each of your positions in it, where it is your "
                                     "move."));
        ImGui::TextUnformatted(line.empty() ? trf("All of “{}”", s.repertoire).c_str()
                                            : trf("From {}, in “{}”", lineText(start, line), s.repertoire).c_str());
    } else {
        heading(TR("The line"), TR("The Board's line, up to the position it shows."));
        ImGui::TextUnformatted(line.empty() ? TR("The starting position") : lineText(start, line).c_str());
    }
    // Its positions, the side, from which move.
    const auto n = s.positions.size();
    const auto where =
        s.branch ? trn("{}'s positions in it: {}", "{}'s positions in it: {}", n, sideName(s.side), ui::exactCount(n))
                 : trn("The positions where {} moves along it: {}", "The positions where {} moves along it: {}", n,
                       sideName(s.side), ui::exactCount(n));
    ImGui::TextDisabled("%s", where.c_str());
    ImGui::TextDisabled("%s", trf("from move {}", s.from_move).c_str());
    tip(TR("The first moves are left out: every good move there has been played. − and + move the first."));
    if (sh) {
        ImGui::SameLine();
        if (ImGui::SmallButton("−") && s.from_move > 1) {
            --s.from_move;
            remake = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("+") && s.from_move < 60) {
            ++s.from_move;
            remake = true;
        }
        if (sh->board_side) {
            ImGui::TextDisabled("%s", TR("Your side"));
            for (const auto side : {chess::Color::WHITE, chess::Color::BLACK}) {
                ImGui::SameLine();
                if (ui::chip(sideName(side), s.side == side, side == chess::Color::WHITE ? "##white" : "##black") &&
                    s.side != side) {
                    s.side      = side;
                    s.from_move = study::defaultFromMove(sh->start, sh->line, side);
                    remake      = true;
                }
            }
        }
    }
    ImGui::Spacing();
    // A good move.
    heading(TR("A good move"), TR(GOOD_TIP));
    ImGui::TextUnformatted(trf("within {:.2f} of the best", s.window_cp / 100.0).c_str());
    const auto how = s.night ? trf("{}, a night's share of time (each move searched, MultiPV {})", s.engine, s.multipv)
                             : trf("{}, depth {} (each move searched, MultiPV {})", s.engine, s.depth, s.multipv);
    if (!sh) {
        ImGui::TextDisabled("%s", how.c_str());
    } else {
        std::vector<const EngineEntry*> uci;
        for (const auto& e : engines_)
            if (e.protocol == "uci") uci.push_back(&e);
        if (uci.empty()) {
            // R6: what the program offers elsewhere to get one.
            const ui::Tinted box("##novelty_no_engine", ui::WARN);
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted(TR("No engine in the library yet: the search needs one."));
            if (ui::primaryButton(TR("Popular engines…"))) {
                page_ = Page::Engines;
                openEnginePicker();
            }
            tip(
                TR("The strongest engines, from their authors' releases (the Engines page); or Add there an engine "
                   "of your disk."));
            ImGui::TextDisabled("%s", TR("This sheet stays open meanwhile: Analysis projects brings it back."));
            ImGui::PopTextWrapPos();
        } else {
            if (std::none_of(uci.begin(), uci.end(), [&](const EngineEntry* e) { return e->name == s.engine; }))
                s.engine = uci.front()->name;  // one added since the sheet opened, or the one chosen gone
            ImGui::SetNextItemWidth(px(220));
            if (ImGui::BeginCombo("##novelty_engine", s.engine.c_str())) {
                for (const auto* e : uci)
                    if (ImGui::Selectable(e->name.c_str(), e->name == s.engine)) s.engine = e->name;
                ImGui::EndCombo();
            }
            tip(TR("An engine of your library; it uses the cores the analysis projects have."));
            ImGui::SameLine();
            ImGui::TextDisabled("%s", s.night ? trf("MultiPV {}", s.multipv).c_str()
                                              : trf("depth {} · MultiPV {}", s.depth, s.multipv).c_str());
        }
    }
    ImGui::Spacing();
    // Rare.
    heading(TR("Rare"), TR(RARE_TIP));
    ImGui::TextUnformatted(trn("played in {} game at most", "played in {} games at most", s.rare, s.rare).c_str());
    const auto trees    = novelty_trees_;
    const auto* account = lichess_account_ ? &*lichess_account_ : nullptr;
    const bool linked   = account && !account->token.empty();
    ImGui::TextDisabled("%s", trn("of your {} database with an opening tree",
                                  "of your {} databases with an opening tree", trees, ui::exactCount(trees))
                                  .c_str());
    if (trees == 0)
        ImGui::TextColored(colour(ui::WARN), "%s",
                           TR("No database has an opening tree: every move counts as never played. The Databases "
                              "page builds a database's tree (its menu, Build the opening tree)."));
    if (sh) {
        ImGui::BeginDisabled(!linked);
        bool lichess = s.lichess && linked;
        if (ImGui::Checkbox(TR("And Lichess's explorer"), &lichess)) s.lichess = lichess;
        ImGui::EndDisabled();
        tip(
            TR("Its players rated 2000 and more: each position searched is asked once, with your account's token, and "
               "the answer kept on the disk."));
        if (!linked)
            ImGui::TextDisabled("%s", TR("Lichess's explorer asks for a linked account: link it on the Lichess page."));
    } else if (s.lichess) {
        ImGui::TextDisabled("%s", linked ? TR("and Lichess's explorer (its players rated 2000 and more)")
                                         : TR("and Lichess's explorer once your account is linked again"));
    }
    ImGui::Spacing();
    // The time.
    heading(TR("The time"), TR("Depth 24 takes about a minute a position on a few cores. A night shares eight hours "
                               "between the positions (a minute to half an hour each), and stops at its end: "
                               "Resume goes on."));
    {
        const auto depth_label = trf("depth {} · ~1 min a position###novelty_depth", s.depth);
        const auto night_label = std::string(TR("a night, the branch")) + "###novelty_night";
        if (sh) {
            if (ui::chip(depth_label.c_str(), !s.night)) s.night = false;
            ImGui::SameLine();
            if (ui::chip(night_label.c_str(), s.night)) s.night = true;
        } else {
            ImGui::BeginDisabled();
            (void)ui::chip(depth_label.c_str(), !s.night);
            ui::sameLineOrWrap(TR("a night, the branch"));
            (void)ui::chip(night_label.c_str(), s.night);
            ImGui::EndDisabled();
        }
        NoveltySearch estimate = s;
        if (sh && s.night) startNight(estimate, nowSeconds());
        const auto left = noveltySecondsLeft(estimate);
        if (estimate.night)
            ImGui::TextDisabled("%s", trf("{} a position, about {} in all", ui::formatDuration(estimate.seconds),
                                          ui::formatDuration(left))
                                          .c_str());
        else if (sh)
            ImGui::TextDisabled("%s", trf("about {} in all", ui::formatDuration(left)).c_str());
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", TR("In the background, with its progress and Pause, on the cores the projects have; each "
                                 "search kept in your analyses (the Board's Tree tab shows it, column Yours). During "
                                 "one of your online games, nothing is searched."));
    tip(TR(KEPT_TIP));
    ImGui::TextDisabled("%s", s.lichess ? TR("What leaves the machine: the positions searched, asked of Lichess's "
                                             "explorer one at a time with your account's token, then kept on the disk.")
                                        : TR("What leaves the machine: nothing."));
    ImGui::PopTextWrapPos();
    if (remake) makeNoveltyPositions();
}

// ---------------------------------------------------------------------------------------------------------------------
// A search: its head, its settings, its candidates

void App::refreshNoveltyShown(const std::string& id) {
    auto& v            = novelty_shown_;
    const auto version = novelties().version();
    if (v.id == id && v.version == version) return;
    const auto found = novelties().find(id);
    if (!found) {
        v = {};
        return;
    }
    if (v.id != id) {
        v               = {};
        v.pick_position = SIZE_MAX;
    }
    v.id      = id;
    v.version = version;
    v.search  = *found;
    v.counts  = noveltyCounts(v.search);
    v.left    = noveltySecondsLeft(v.search);
    v.cards.clear();
    const auto& s = v.search;
    // The titles: each position's last move, or its last moves when another position's would be the same.
    std::vector<std::vector<chess::Move>> paths;
    for (const auto& p : s.positions) paths.push_back(movesOf(noveltyStart(s), p.path));
    const auto plies = study::titlePlies(paths);
    for (std::size_t i = 0; i < s.positions.size(); ++i) {
        const auto& p    = s.positions[i];
        const auto board = positionBoard(s, p);
        const auto side  = board.sideToMove();
        NoveltyCard c;
        c.position        = i;
        c.state           = p.state;
        c.error           = p.error;
        const auto number = board.fullMoveNumber();
        const auto& path  = paths[i];
        if (path.empty()) {
            c.title = side == chess::Color::WHITE ? trf("The start, White's move {}", number)
                                                  : trf("The start, Black's move {}", number);
        } else {
            const auto shown    = std::min(plies[i], path.size());
            chess::Board before = noveltyStart(s);
            for (std::size_t k = 0; k + shown < path.size(); ++k) before.makeMove<false>(path[k]);
            const auto last =
                lineText(before, std::vector<chess::Move>(path.end() - static_cast<std::ptrdiff_t>(shown), path.end()));
            c.title         = side == chess::Color::WHITE ? trf("After {}, White's move {}", last, number)
                                                          : trf("After {}, Black's move {}", last, number);
            c.line          = lineText(noveltyStart(s), path);
        }
        if (p.state != NoveltyPosition::State::Done) {
            v.cards.push_back(std::move(c));
            continue;
        }
        // The games' move, with its value when the engine searched it; the engine's best move played, when another.
        const auto sources  = noveltySources(board, p);
        const auto searched = searchedMoves(board, p);
        const auto valueOf  = [&](uint16_t code) -> std::optional<std::string> {
            for (const auto& m : searched)
                if (m.move.move() == code) return whiteEval(m.cp, m.mate, side);
            return std::nullopt;
        };
        const auto gamesOf = [&](uint16_t code) {
            uint64_t n = 0;
            for (const auto& [m, games] : sources.moves)
                if (m == code) n += games;
            if (sources.lichess)
                for (const auto& [m, games] : sources.lichess->moves)
                    if (m == code) n += games;
            return n;
        };
        if (const auto main = study::gamesMove(sources)) {
            const auto san   = ui::numbered(board, chess::Move(main->move));
            const auto value = valueOf(main->move);
            const auto games = main->lichess ? trn("{} game on Lichess", "{} games on Lichess", main->games,
                                                   ui::exactCount(main->games))
                                             : trn("{} game", "{} games", main->games, ui::exactCount(main->games));
            c.main = value ? trf("the games' move: {}, {}, {}", san, *value, games)
                           : trf("the games' move: {}, not among the engine's {} best, {}", san, s.multipv, games);
            for (const auto& m : searched) {
                if (gamesOf(m.move.move()) <= s.rare) continue;
                if (m.move.move() != main->move)
                    c.main += fmt::format(" ({} {}, {})", ui::numbered(board, m.move), whiteEval(m.cp, m.mate, side),
                                          ui::exactCount(gamesOf(m.move.move())));
                break;
            }
        } else {
            c.main = p.lichess ? TR("no game of your databases nor of Lichess's reaches it")
                               : TR("no game of your databases reaches it");
        }
        for (const auto& k : study::noveltyCandidates(searched, sources, study::NoveltyRules{s.window_cp, s.rare})) {
            NoveltyRow r;
            r.uci            = chess::uci::moveToUci(k.searched.move, board.chess960());
            r.san            = ui::numbered(board, k.searched.move);
            r.eval           = whiteEval(k.searched.cp, k.searched.mate, side);
            r.in_window      = k.in_window;
            const auto total = k.total();
            r.games          = total == 0 ? std::string(k.lichess_at_most ? TR("hardly played") : TR("never played"))
                                          : (k.lichess_at_most ? "≤ " : "") + ui::exactCount(total);
            r.games_tip =
                trn("{} game in your databases", "{} games in your databases", k.games, ui::exactCount(k.games));
            if (k.lichess)
                r.games_tip +=
                    "; " + (k.lichess_at_most ? trf("at most {} on Lichess (not among the {} moves its explorer lists)",
                                                    ui::exactCount(*k.lichess), study::EXPLORER_MOVES)
                                              : trn("{} on Lichess (its players rated 2000 and more)",
                                                    "{} on Lichess (its players rated 2000 and more)", *k.lichess,
                                                    ui::exactCount(*k.lichess)));
            else if (s.lichess)
                r.games_tip += "; " + std::string(TR("Lichess's explorer not asked yet"));
            const double gap = k.gap_cp / 100.0;
            r.note           = !k.in_window    ? trf("{:.2f}: outside the window, kept for reference", gap)
                               : k.gap_cp == 0 ? std::string(TR("the engine's best"))
                                               : trf("{:.2f} from the best", gap);
            for (const auto& d : p.deeper) {
                if (d.uci != r.uci) continue;
                const auto cont = movesOf(board, d.pv);
                r.deeper        = trf("searched longer: {} at depth {} · {}", whiteEval(d.cp, d.mate, side), d.depth,
                                      lineText(board, cont, 12));
            }
            r.waiting_deeper = std::find(p.deepen.begin(), p.deepen.end(), r.uci) != p.deepen.end();
            c.rows.push_back(std::move(r));
        }
        v.cards.push_back(std::move(c));
    }
    // The candidate chosen stays; else the first.
    bool kept = false;
    for (const auto& c : v.cards)
        for (const auto& r : c.rows) kept = kept || (c.position == v.pick_position && r.uci == v.pick_uci);
    if (!kept) {
        v.pick_position = SIZE_MAX;
        v.pick_uci.clear();
        for (const auto& c : v.cards)
            if (!c.rows.empty() && v.pick_position == SIZE_MAX) {
                v.pick_position = c.position;
                v.pick_uci      = c.rows.front().uci;
            }
    }
}

void App::drawNoveltySearch(const std::string& id) {
    refreshNoveltyShown(id);
    auto& v = novelty_shown_;
    if (v.id != id) return;
    const ui::TopicRegion topic(guide::topics::Novelties);
    const auto& s   = v.search;
    const auto live = novelties().live(id);
    const auto& c   = v.counts;
    const bool work = c.waiting > 0 || std::any_of(s.positions.begin(), s.positions.end(),
                                                   [](const NoveltyPosition& p) { return !p.deepen.empty(); });
    const bool keys = keyboard::plain() && !guide_.focused();
    // Its keys: Space pauses, ↑ ↓ choose a candidate, Enter on the Board, R into the repertoire, D deepens, Ctrl+Z.
    // A search done, with nothing left to search, has no Pause nor Resume.
    const bool toggles = s.running || work;
    if (keys && toggles) ImGui::SetKeyOwner(ImGuiKey_Space, ImGui::GetID("##novelty_keys"));
    if (keys && toggles && ImGui::IsKeyPressed(ImGuiKey_Space, false)) novelties().setRunning(id, !s.running);
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_Z) && v.undo) undoNoveltyToRepertoire();
    {
        const ui::Card card("##novelty_head");
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(s.name.c_str());
        ImGui::PopFont();
        ImGui::SameLine();
        const char* state = !s.running                                        ? (work ? TR("paused") : TR("done"))
                            : live.hold == study::NoveltyHold::LiveGame       ? TR("waiting: a live game")
                            : live.hold == study::NoveltyHold::GameInProgress ? TR("waiting: a game in progress")
                                                                              : TR("running");
        ImGui::TextDisabled("· %s · %s", TR("novelties"), state);
        if (live.hold != study::NoveltyHold::None)
            tip(
                TR("Fair play: nothing is searched while you play a live game, nor while one of your games in progress "
                   "is at one of its positions. It goes on after."));
        std::string done = trf("{} of {} positions", c.done + c.failed, s.positions.size()) + " · " +
                           trn("{} candidate", "{} candidates", c.candidates, c.candidates);
        if (c.failed > 0) done += " · " + trn("{} failed", "{} failed", c.failed, c.failed);
        if (s.running && c.waiting > 0) done += " · " + trf("about {} left", ui::formatDuration(v.left));
        if (live.threads > 0) done += " · " + trn("{} thread", "{} threads", live.threads, live.threads);
        if (s.night && s.until > 0 && s.running) {
            std::array<char, 16> at{};
            const auto until = static_cast<std::time_t>(s.until);
            std::strftime(at.data(), at.size(), "%H:%M", std::localtime(&until));
            done += " · " + trf("the night ends at {}", at.data());
        }
        ImGui::TextUnformatted(done.c_str());
        ImGui::ProgressBar(
            s.positions.empty() ? 0.0f : static_cast<float>(c.done + c.failed) / static_cast<float>(s.positions.size()),
            ImVec2(-1, px(6)), "");
        if (!live.error.empty())
            ImGui::TextColored(colour(ui::WARN), "%s",
                               trf("{}: the search is paused. Check the engine on the Engines page, then Resume; or "
                                   "delete this search and start one with another engine.",
                                   live.error)
                                   .c_str());
        if (toggles) {
            if (ui::primaryButton(s.running ? TR("Pause · Space") : TR("Resume · Space")))
                novelties().setRunning(id, !s.running);
            ImGui::SameLine();
        }
        if (ImGui::Button(TR("Delete…"))) ImGui::OpenPopup("##novelty_delete");
        if (const ui::Popup pop("##novelty_delete"); pop) {
            ImGui::TextUnformatted(
                TR("The search goes; the analyses it made stay kept, for the Board and the "
                   "projects."));
            if (ImGui::Button(TR("Delete the search"))) {
                novelties().remove(id);
                novelty_shown_ = {};
                ImGui::CloseCurrentPopup();
                return;
            }
        }
    }
    const float avail = ImGui::GetContentRegionAvail().x;
    const bool two    = avail > px(1040);  // else the candidates first, the settings under them
    if (two) {
        {
            const ui::Child column("##novelty_settings_column", ImVec2(std::min(px(380), avail * 0.36f), 0));
            const ui::Card card("##novelty_settings_card");
            drawNoveltySettings(s, false);
        }
        ImGui::SameLine();
        const ui::Child column("##novelty_candidates_column", ImVec2(0, 0));
        drawNoveltyCandidates(id, ImGui::GetContentRegionAvail().y);
    } else {
        drawNoveltyCandidates(id, std::max(px(360), ImGui::GetContentRegionAvail().y * 0.7f));
        const ui::Card card("##novelty_settings_card");
        drawNoveltySettings(s, false);
    }
}

void App::drawNoveltyCandidates(const std::string& id, float height) {
    auto& v         = novelty_shown_;
    const auto& s   = v.search;
    const auto live = novelties().live(id);
    // ↑ ↓ through the candidates of every card.
    std::vector<std::pair<std::size_t, std::string>> order;
    for (const auto& c : v.cards)
        for (const auto& r : c.rows) order.emplace_back(c.position, r.uci);
    const bool keys = keyboard::plain() && !guide_.focused();
    if (keys) {
        const auto owner = ImGui::GetID("##novelty_keys");
        for (const auto key : {ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_Enter, ImGuiKey_KeypadEnter})
            ImGui::SetKeyOwner(key, owner);
    }
    if (keys && !order.empty()) {
        auto at        = std::find(order.begin(), order.end(), std::pair{v.pick_position, v.pick_uci}) - order.begin();
        const int step = ImGui::IsKeyPressed(ImGuiKey_DownArrow) ? 1 : ImGui::IsKeyPressed(ImGuiKey_UpArrow) ? -1 : 0;
        if (at == static_cast<std::ptrdiff_t>(order.size()) && step > 0) at = -1;  // none chosen: the first
        if (step != 0) {
            at              = std::clamp<std::ptrdiff_t>(at + step, 0, static_cast<std::ptrdiff_t>(order.size()) - 1);
            v.pick_position = order[static_cast<std::size_t>(at)].first;
            v.pick_uci      = order[static_cast<std::size_t>(at)].second;
            v.scroll        = true;
        }
    }
    const bool picked = std::find(order.begin(), order.end(), std::pair{v.pick_position, v.pick_uci}) != order.end();
    bool to_board = false, to_repertoire = false, deepen = false;
    if (keys && picked) {
        to_board      = keyboard::enterPressed();
        to_repertoire = ImGui::IsKeyPressed(ImGuiKey_R, false);
        deepen        = ImGui::IsKeyPressed(ImGuiKey_D, false);
    }
    const ui::Card card("##novelty_candidates", ImVec2(0, height));
    heading(trf("{} of {} positions · {}", v.counts.done + v.counts.failed, s.positions.size(),
                trn("{} candidate", "{} candidates", v.counts.candidates, v.counts.candidates))
                .c_str(),
            TR(NOVELTY_TIP));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("the evaluations are White's"));
    tip(TR("Scores in pawns, from White's side, whoever moves; a move's distance from the best is the mover's."));
    // The actions, under the cards: as high as they wrap.
    const float actions_h = ImGui::GetFrameHeightWithSpacing() + ImGui::GetTextLineHeightWithSpacing() * 2 +
                            ImGui::GetStyle().ItemSpacing.y * 2;
    {
        const ui::Child list("##novelty_cards",
                             ImVec2(0, std::max(px(160), ImGui::GetContentRegionAvail().y - actions_h)));
        for (const auto& c : v.cards) {
            const ui::Id cid(static_cast<int>(c.position));
            const bool here = live.searching && live.position == c.position;
            {
                const ui::Tinted box("##novelty_card", here ? ui::ACCENT : ui::MUTED,
                                     ui::Tint{0.03f, 0.25f, true, ImVec2(10, 8)});
                ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
                ImGui::TextUnformatted(c.title.c_str());
                ImGui::PopFont();
                if (!c.line.empty()) tip(c.line);  // the whole line from the start
                if (!c.main.empty()) {
                    ImGui::SameLine();
                    ImGui::PushTextWrapPos(0);
                    ImGui::TextDisabled("· %s", c.main.c_str());
                    ImGui::PopTextWrapPos();
                    tip(
                        TR("The move your databases' games play most here, its value, and the engine's best move "
                           "played when it is another."));
                }
                if (here && live.deepening.empty()) {
                    ImGui::TextColored(
                        colour(ui::ACCENT), "%s",
                        trf("being searched · depth {} · {}", live.depth, ui::formatDuration(live.seconds)).c_str());
                } else if (c.state == NoveltyPosition::State::Waiting) {
                    ImGui::TextDisabled("%s", TR("waiting"));
                } else if (c.state == NoveltyPosition::State::Failed) {
                    ImGui::TextColored(colour(ui::WARN), "%s", trf("failed: {}", c.error).c_str());
                } else if (c.rows.empty()) {
                    ImGui::TextDisabled("%s", trf("No rare move within {:.2f} of the best: the good moves here have "
                                                  "all been played.",
                                                  2 * s.window_cp / 100.0)
                                                  .c_str());
                }
                if (!c.rows.empty() &&
                    ImGui::BeginTable("##novelty_rows", 4,
                                      ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings)) {
                    ImGui::TableSetupColumn(TR("Candidate"), ImGuiTableColumnFlags_WidthFixed, px(110));
                    ImGui::TableSetupColumn(TR("Eval."), ImGuiTableColumnFlags_WidthFixed, px(70));
                    ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(110));
                    ImGui::TableSetupColumn("##note", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                    const char* tips[] = {TR(NOVELTY_TIP), TR("The engine's value of the move, in pawns, White's"),
                                          TR(RARE_TIP), ""};
                    for (int col = 0; col < 3; ++col) {
                        ImGui::TableSetColumnIndex(col);
                        ImGui::TextDisabled("%s", ImGui::TableGetColumnName(col));
                        tip(tips[col]);
                    }
                    for (const auto& r : c.rows) {
                        const ui::Id rid(r.uci.c_str());
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        const bool chosen = c.position == v.pick_position && r.uci == v.pick_uci;
                        if (ImGui::Selectable(
                                r.san.c_str(), chosen,
                                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                            v.pick_position = c.position;
                            v.pick_uci      = r.uci;
                            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) to_board = true;
                        }
                        if (chosen && v.scroll) {
                            ImGui::SetScrollHereY(0.4f);
                            v.scroll = false;
                        }
                        tip(TR("A click chooses it, a double click shows it on the Board."));
                        ImGui::TableSetColumnIndex(1);
                        ImGui::TextUnformatted(r.eval.c_str());
                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(r.games.c_str());
                        tip(r.games_tip);
                        ImGui::TableSetColumnIndex(3);
                        if (r.in_window)
                            ImGui::TextDisabled("%s", r.note.c_str());
                        else
                            ImGui::TextColored(colour(ui::MUTED), "%s", r.note.c_str());
                        if (!r.in_window)
                            tip(trf("Beyond {:.2f} of the best: not a candidate, kept for reference.",
                                    s.window_cp / 100.0));
                        if (!r.deeper.empty() || r.waiting_deeper || (here && live.deepening == r.uci)) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(3);
                            ImGui::PushTextWrapPos(0);
                            if (here && live.deepening == r.uci)
                                ImGui::TextColored(colour(ui::ACCENT), "%s",
                                                   trf("being searched longer · depth {} · {}", live.depth,
                                                       ui::formatDuration(live.seconds))
                                                       .c_str());
                            else if (r.waiting_deeper)
                                ImGui::TextDisabled("%s", TR("to be searched longer"));
                            else
                                ImGui::TextUnformatted(r.deeper.c_str());
                            ImGui::PopTextWrapPos();
                        }
                    }
                    ImGui::EndTable();
                }
            }
            ImGui::Dummy(ImVec2(0, px(2)));
        }
    }
    // The candidate chosen: on the Board, into the repertoire, searched longer.
    ImGui::Separator();
    const bool standard = standardStart(s);
    ImGui::BeginDisabled(!picked);
    if (ImGui::Button(TR("On the Board · Enter"))) to_board = true;
    ImGui::EndDisabled();
    tip(TR("The position with the move, and the engine's line after it, in a game of its own on the Board."));
    ImGui::SameLine();
    ImGui::BeginDisabled(!picked || !standard);
    if (ImGui::Button(TR("To the repertoire, as a variation · R"))) to_repertoire = true;
    ImGui::EndDisabled();
    tip(!standard ? TR("A repertoire starts from the standard position: this line does not.")
                  : TR("Added to the repertoire's PGN where its lines reach the position, by any move order, else as a "
                       "variation with the moves before it; Ctrl+Z takes it back."));
    ImGui::SameLine();
    ImGui::BeginDisabled(!picked);
    if (ImGui::Button(TR("Deepen this candidate · D"))) deepen = true;
    ImGui::EndDisabled();
    tip(trf("Searched alone, {} plies deeper, with its continuation; before the positions left.",
            study::NOVELTY_DEEPER));
    ImGui::PushTextWrapPos(0);
    if (!v.said.empty() && ImGui::GetTime() - v.said_at < 10) {
        ImGui::TextColored(colour(ui::ACCENT), "%s", v.said.c_str());
        if (v.undo) {
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Undo"))) undoNoveltyToRepertoire();
        }
    } else {
        ImGui::TextDisabled("%s", picked ? TR("A candidate chosen · ↑ ↓ another · Deepen searches it longer, with its "
                                              "continuation")
                                         : TR("A candidate chosen in a card comes here: ↑ ↓ or a click."));
    }
    ImGui::PopTextWrapPos();
    if (!picked) return;
    if (to_board) noveltyOnBoard();
    if (to_repertoire && standard) noveltyToRepertoire();
    if (deepen) deepenNovelty();
}

// ---------------------------------------------------------------------------------------------------------------------
// The candidate chosen

void App::noveltyOnBoard() {
    const auto& v = novelty_shown_;
    const auto& s = v.search;
    if (v.pick_position >= s.positions.size()) return;
    const auto& p    = s.positions[v.pick_position];
    const auto board = positionBoard(s, p);
    // Its line: the deeper search's when it was deepened, else its search's.
    std::vector<std::string> pv{v.pick_uci};
    for (const auto& m : p.moves)
        if (m.uci == v.pick_uci && !m.pv.empty()) pv = m.pv;
    for (const auto& m : p.deeper)
        if (m.uci == v.pick_uci && !m.pv.empty()) pv = m.pv;
    const auto line = movesOf(board, pv);
    if (line.empty()) return;
    ReplayGame game;
    game.start_fen = s.start_fen;
    chess::Board b = noveltyStart(s);
    const auto add = [&](chess::Move m) {
        ReplayMove r;
        r.move  = m;
        r.san   = chess::uci::moveToSan(b, m);
        r.mover = b.sideToMove();
        b.makeMove<true>(m);
        game.moves.push_back(std::move(r));
    };
    const auto path = movesOf(noveltyStart(s), p.path);
    for (const auto& m : path) add(m);
    for (const auto& m : line) add(m);
    const auto title = trf("Novelty: {}", ui::numbered(board, line.front()));
    openOnBoard(std::move(game), static_cast<int>(path.size()) + 1, false, title, false);
    board_side_tab_ = 2;  // the Tree beside it: its games, and the Yours column
    page_           = Page::Board;
    followPage();
}

void App::noveltyToRepertoire() {
    auto& v       = novelty_shown_;
    const auto& s = v.search;
    if (v.pick_position >= s.positions.size() || !standardStart(s)) return;
    const auto& p    = s.positions[v.pick_position];
    const auto board = positionBoard(s, p);
    const auto path  = movesOf(chess::Board(), p.path);
    const auto moves = movesOf(board, {v.pick_uci});
    if (moves.empty()) return;
    // The repertoire: the branch's; else the active one of the side, the first of it; else a new one.
    auto& r = repertoires();
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < r.entries().size() && !index; ++i)
        if (!s.repertoire.empty() && r.entries()[i].name == s.repertoire) index = i;
    if (!index && r.active() >= 0 && r.entries()[static_cast<std::size_t>(r.active())].side == s.side)
        index = static_cast<std::size_t>(r.active());
    for (std::size_t i = 0; i < r.entries().size() && !index; ++i)
        if (r.entries()[i].side == s.side) index = i;
    bool made = false;
    if (!index) {
        try {
            index = r.create(s.side == chess::Color::WHITE ? "White" : "Black", s.side);
            made  = true;
        } catch (const std::exception& e) {
            v.said    = trf("No repertoire could be made: {}", e.what());
            v.said_at = ImGui::GetTime();
            return;
        }
    }
    auto before      = r.entries()[*index].lines;
    const auto added = r.addLine(*index, path, moves);
    const auto shown = ui::numbered(board, moves.front());
    const auto& name = r.entries()[*index].name;
    v.said_at        = ImGui::GetTime();
    if (added == 0) {
        v.said = trf("{} is in “{}” already", shown, name);
        if (made) {
            r.remove(*index);
            repertoireRemoved(*index);
        }
        return;
    }
    v.undo = NoveltyShown::Undo{*index, std::move(before), made};
    v.said = trf("{} added to “{}” as a variation · Ctrl+Z takes it back", shown, name);
}

void App::undoNoveltyToRepertoire() {
    auto& v = novelty_shown_;
    if (!v.undo) return;
    auto undo = std::move(*v.undo);
    v.undo.reset();
    auto& r = repertoires();
    if (undo.index >= r.entries().size()) return;
    if (undo.made) {
        if (r.remove(undo.index)) repertoireRemoved(undo.index);
    } else {
        r.restore(undo.index, std::move(undo.lines));
    }
    v.said    = TR("Taken back.");
    v.said_at = ImGui::GetTime();
}

void App::deepenNovelty() {
    auto& v = novelty_shown_;
    if (v.pick_position >= v.search.positions.size() || v.pick_uci.empty()) return;
    novelties().deepen(v.id, v.pick_position, v.pick_uci);
}

// ---------------------------------------------------------------------------------------------------------------------
// Home, Ctrl+K

void App::drawNoveltiesHome() {
    const auto entries = noveltyEntries();  // made again only when a search changes
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        if (!e.running) continue;
        const ui::Id id(e.id.c_str());
        ui::inlineIcon(ui::Icon::Tree, ui::ACCENT);
        ImGui::SameLine();
        ImGui::TextUnformatted(trf("{} · {}", e.name, e.sub).c_str());
        ImGui::SameLine();
        ImGui::ProgressBar(i < novelty_progress_.size() ? novelty_progress_[i] : 0.0f, ImVec2(px(120), 0));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Open"))) {
            analysis_projects_->show(e.id);
            page_ = Page::Analysis;
            followPage();
        }
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Pause"))) novelties().setRunning(e.id, false);
    }
}

void App::addNoveltyCommands(const PaletteAdd& add) {
    if (!board_.chess960)
        add(TR("Look for novelties along this line"), TR("Analysis projects"), [this] { openNoveltiesFromBoard(); });
    // From the row chosen in the Openings page's repertoire tree: its branch.
    if (page_ == Page::Openings && openings_part_ == OpeningsPart::Repertoires && !new_rep_.open &&
        repertoires().active() >= 0 && !repertoireRows(static_cast<std::size_t>(repertoires().active())).empty())
        add(TR("Look for novelties in this branch"), TR("Openings"),
            [this] { (void)openNoveltiesFromBranch(static_cast<std::size_t>(repertoires().active())); });
    // The search shown: its candidate chosen.
    if (page_ == Page::Analysis && !novelty_shown_.id.empty() && novelty_shown_.pick_position != SIZE_MAX) {
        add(TR("Novelties: the candidate on the Board"), "Enter", [this] { noveltyOnBoard(); });
        if (standardStart(novelty_shown_.search))
            add(TR("Novelties: the candidate to the repertoire, as a variation"), "R",
                [this] { noveltyToRepertoire(); });
        add(TR("Novelties: deepen the candidate"), "D", [this] { deepenNovelty(); });
    }
}

}  // namespace fcg
