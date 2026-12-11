#include "analysis_projects_page.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <set>
#include <sstream>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/analysis_store.hpp>
#include <study/deep_analysis.hpp>
#include <study/scan_board.hpp>
#include <tour/files.hpp>
#include <tour/pgn_book.hpp>

#include "board_variant.hpp"
#include "board_view.hpp"
#include "databases.hpp"
#include "focus_words.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_account.hpp"
#include "machines.hpp"
#include "repertoires.hpp"
#include "side_by_side.hpp"
#include "tablebases.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

int64_t nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

// "+0.24", "#3", "#-2", from White's side.
std::string evalText(int cp, int mate) {
    if (mate > 0) return fmt::format("#{}", mate);
    if (mate < 0) return fmt::format("#-{}", -mate);
    return fmt::format("{:+.2f}", cp / 100.0);
}

// A value from its side to move's point of view, as White's.
std::string whiteEval(int cp, int mate, chess::Color side) {
    return side == chess::Color::WHITE ? evalText(cp, mate) : evalText(-cp, -mate);
}

const char* presetLabel(ProjectPreset p) {
    switch (p) {
        case ProjectPreset::Glance:
            return TR("A quick look");
        case ProjectPreset::Night:
            return TR("A night");
        case ProjectPreset::Correspondence:
            return TR("A correspondence move");
        case ProjectPreset::Custom:
            return TR("Custom");
    }
    return "";
}

// A text of several lines, of any length.
bool editLines(const char* id, std::string& value, ImVec2 size) {
    const auto resize = [](ImGuiInputTextCallbackData* data) {
        if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
            auto* text = static_cast<std::string*>(data->UserData);
            text->resize(static_cast<std::size_t>(data->BufTextLen));
            data->Buf = text->data();
        }
        return 0;
    };
    return ImGui::InputTextMultiline(id, value.data(), value.capacity() + 1, size, ImGuiInputTextFlags_CallbackResize,
                                     resize, &value);
}

// A move as a line shows it: numbered when White plays it, or when it starts the line ("8…Nc6 9.Qe2 Rc8").
std::string inLine(const chess::Board& board, chess::Move move, bool first) {
    auto text = ui::numbered(board, move);
    if (first || board.sideToMove() == chess::Color::WHITE) return text;
    const auto dots = text.find("…");
    return dots == std::string::npos ? text : text.substr(dots + std::string("…").size());
}

// The moves of a line in SAN, numbered from `board`.
std::string lineText(chess::Board board, const std::vector<chess::Move>& line, std::size_t most = 99) {
    std::string out;
    for (std::size_t i = 0; i < line.size() && i < most; ++i) {
        if (!out.empty()) out += ' ';
        out += inLine(board, line[i], i == 0);
        board.makeMove(line[i]);
    }
    return out;
}

std::string lineSan(const chess::Board& start, const std::vector<std::string>& san, std::size_t most = 99) {
    std::vector<chess::Move> moves;
    chess::Board board = start;
    for (std::size_t i = 0; i < san.size() && i < most; ++i) {
        try {
            const auto m = chess::uci::parseSan(board, san[i]);
            moves.push_back(m);
            board.makeMove(m);
        } catch (...) {
            break;
        }
    }
    return lineText(start, moves, most);
}

}  // namespace

// The sheet that makes or changes a project, in the page's place (no window, R13).
struct AnalysisProjectsPage::Sheet {
    AnalysisProject project;
    bool editing = false;
    char name[128]{};
    int from = 0;  // 0 the Board's position, 1 positions pasted (EPD or FEN, one a line)
    std::string positions_text;
    char thematic[128]{};
    int width = 1;  // 0 narrow, 1 medium, 2 wide
    std::string error;
};

AnalysisProjectsPage::AnalysisProjectsPage(AnalysisProjectsContext& app) : app_(app) {
    AnalysisProjects::Hooks hooks;
    // The library's engines, as the window last saw them: read on the projects' thread.
    hooks.engine = [this](const std::string& name) -> std::optional<EngineEntry> {
        std::lock_guard lock(engines_mutex_);
        for (const auto& e : engines_)
            if (e.name == name) return e;
        return std::nullopt;
    };
    hooks.offline = [this](const chess::Board& board) -> std::optional<double> {
        std::function<std::optional<double>(const chess::Board&)> f;
        {
            std::lock_guard lock(engines_mutex_);
            f = offline_;
        }
        return f ? f(board) : std::nullopt;
    };
    hooks.tables = [this](const chess::Board& board) -> std::optional<study::EngineSearch> {
        std::string paths;
        int pieces = 0;
        {
            std::lock_guard lock(engines_mutex_);
            paths  = tables_paths_;
            pieces = tables_pieces_;
        }
        if (paths.empty() || tables_locked_ || static_cast<int>(board.occ().count()) > pieces) return std::nullopt;
        auto held = lockSyzygy();
        if (loadSyzygy(paths) <= 0) return std::nullopt;
        const auto verdict = probeTables(board, paths, true);
        if (!verdict) return std::nullopt;
        study::EngineSearch s;
        if (verdict->result > 0) {
            s.cp  = study::TABLES_WIN_CP;
            s.wdl = {1000, 0, 0};
        } else if (verdict->result < 0) {
            s.cp  = -study::TABLES_WIN_CP;
            s.wdl = {0, 0, 1000};
        } else {
            s.wdl = {0, 1000, 0};
        }
        return s;
    };
    hooks.seeds = [this](const chess::Board& board, const AnalysisProject& p) {
        std::vector<std::pair<chess::Move, study::EdgeOrigin>> out;
        std::shared_ptr<const std::unordered_map<uint64_t, std::vector<std::string>>> moves;
        study::MovesAt played;
        {
            std::lock_guard lock(engines_mutex_);
            if (const auto it = repertoire_moves_.find(p.repertoire); it != repertoire_moves_.end()) moves = it->second;
            played = db_moves_;
        }
        // The databases' moves, the strongest players' first; a tree that cannot be read gives none.
        if (p.seeds.databases && played) {
            study::ScanBoard scan;
            if (scan.setFen(board.getFen(), board.chess960())) {
                try {
                    if (const auto answer = played(scan))
                        for (const auto& m : databaseSeeds(*answer, board))
                            out.emplace_back(m, study::EdgeOrigin::Database);
                } catch (...) {
                }
            }
        }
        if (!p.seeds.repertoire || p.repertoire.empty() || !moves) return out;
        if (const auto it = moves->find(board.hash()); it != moves->end()) {
            for (const auto& san : it->second) {
                try {
                    out.emplace_back(chess::uci::parseSan(board, san), study::EdgeOrigin::Repertoire);
                } catch (...) {
                }
            }
        }
        return out;
    };
    projects_      = std::make_unique<AnalysisProjects>(app_.profileDir(), std::move(hooks));
    const auto all = projects_->projects();
    if (!all.empty()) chosen_ = all.front().id;
}

// The projects' thread reads members declared after them: it ends first.
AnalysisProjectsPage::~AnalysisProjectsPage() { projects_.reset(); }

bool AnalysisProjectsPage::running() const { return projects_->anyRunning(); }

const char* AnalysisProjectsPage::guideTopic() const { return guide::topics::AnalysisProjects; }

void AnalysisProjectsPage::poll() {
    if (app_.scripted() && !started_) {
        // Scripted captures: the projects shown as kept, their engines left alone.
        started_ = true;
        projects_->start();
        return;
    }
    if (!started_) {
        started_ = true;
        projects_->start();
    }
    // A game played live keeps every project waiting; the cores the tournaments and the Board leave are theirs, those
    // the searches of novelties use (#179) aside.
    projects_->setAllowance(
        app_.liveGameOn() || app_.scripted() ? 0 : std::max(0, app_.freeCores() - app_.noveltyThreads()));
    std::vector<chess::Board> locked;
    for (const auto& fen : app_.gamesInProgress()) {
        try {
            locked.emplace_back(fen);
        } catch (...) {
        }
    }
    projects_->setLocked(std::move(locked));
    const double now = app_.seconds();
    if (now - snapshot_at_ > 2.0) {
        snapshot_at_ = now;
        std::lock_guard lock(engines_mutex_);
        engines_       = app_.engines();
        offline_       = app_.offlineScores();
        tables_paths_  = app_.diskTablesPaths();
        tables_pieces_ = app_.diskTablesPieces();
        auto& shelf    = app_.repertoires();
        repertoire_moves_.clear();
        for (std::size_t i = 0; i < shelf.entries().size(); ++i) {
            auto moves = std::make_shared<std::unordered_map<uint64_t, std::vector<std::string>>>();
            for (const auto& [key, pos] : shelf.map(i).positions()) {
                auto& list = (*moves)[key];
                for (const auto& m : pos.moves) list.push_back(m.san);
            }
            repertoire_moves_[shelf.entries()[i].name] = std::move(moves);
        }
        // The databases' trees, while a project runs or the page is shown (a tree out of date is left out).
        if (projects_->anyRunning() || now - drawn_at_ < 3.0) {
            std::vector<study::TreeBase> bases;
            auto& dbs = app_.shelf();
            for (std::size_t i = 0; i < dbs.entries().size(); ++i)
                if (!dbs.entries()[i].source)
                    if (const auto src = dbs.treeSource(i); src && src->tree)
                        bases.push_back({src->snapshot, src->tree});
            db_moves_ = bases.empty() ? study::MovesAt{} : study::treeMoves(std::move(bases));
        }
    }
    tables_locked_ = app_.diskTablesLocked();
    pollHumans(now);
}

void AnalysisProjectsPage::pollHumans(double now) {
    using namespace std::chrono_literals;
    if (human_job_.valid() && human_job_.wait_for(0s) == std::future_status::ready) {
        auto a          = human_job_.get();
        const auto key  = study::analysisKey(human_board_);
        const auto keep = [&](const lichess::Explorer* e) {
            study::HumanMoves h;
            h.at = nowSeconds();
            if (e) {
                h.games = e->white + e->draws + e->black;
                for (const auto& m : e->moves) {
                    try {
                        h.moves.emplace_back(chess::uci::uciToMove(human_board_, m.uci).move(),
                                             m.white + m.draws + m.black);
                    } catch (...) {
                    }
                }
            }
            if (projects_->keepHumans(human_board_, h)) {
                ++humans_asked_;
                human_error_.clear();
                return;
            }
            // Not written: the position is not asked again this session, and the store says why.
            human_refused_.insert(key);
            if (const auto* st = projects_->store()) human_error_ = st->error();
        };
        if (a.value)
            keep(&*a.value);
        else if (!a.failed())
            keep(nullptr);  // no game there
        else if (a.net != lichess::NetError::Cancelled) {
            human_error_ = lichess::describe(a);
            human_next_  = now + 60;
            // Lichess refusing this position (not the token, not the pace, not the network): not asked again.
            if (a.net == lichess::NetError::NotFound || a.net == lichess::NetError::BadAnswer ||
                (a.net == lichess::NetError::Server && a.status >= 400 && a.status < 500))
                human_refused_.insert(key);
        }
    }
    // Lichess's explorer asks for a linked account (the queue's card says so).
    const auto* account = app_.lichessAccount();
    if (human_job_.valid() || app_.scripted() || app_.liveGameOn() || now < human_next_ || !account ||
        account->token.empty() || !projects_->wantsHumans())
        return;
    human_next_ = now + 1.0;  // the next look for a position to ask, when this one finds none
    // The position looked at first, when its project asks the explorer; then the trees' nearest gaps.
    std::vector<chess::Board> gaps;
    if (const auto p = projects_->project(chosen_); p && p->running && p->seeds.explorer && !p->positions_only) {
        const auto b = here(*p);
        if (auto* st = projects_->store(); st && !st->humans(study::analysisKey(b))) {
            const auto locked  = app_.gamesInProgress();
            const bool in_game = std::any_of(locked.begin(), locked.end(), [&](const std::string& fen) {
                try {
                    return study::analysisKey(chess::Board(fen)) == study::analysisKey(b);
                } catch (...) {
                    return false;
                }
            });
            if (!in_game) gaps.push_back(b);
        }
    }
    for (auto& b : projects_->humanGaps(8)) gaps.push_back(std::move(b));
    for (const auto& b : gaps) {
        if (human_refused_.count(study::analysisKey(b)) > 0) continue;
        // What leaves the machine: the position, to lichess.org's explorer, with the account's token.
        lichess::ExplorerQuery q;
        q.source     = lichess::ExplorerSource::Lichess;
        q.fen        = b.getFen();
        q.speeds     = {"blitz", "rapid", "classical", "correspondence"};
        q.ratings    = {2000, 2200, 2500};
        q.moves      = 12;
        q.top_games  = 0;
        q.token      = account->token;
        human_board_ = b;
        human_job_   = std::async(std::launch::async,
                                  [q, stop = app_.jobs().cancelFlag()] { return lichess::explorer(q, stop.get()); });
        break;
    }
}

chess::Board AnalysisProjectsPage::here(const AnalysisProject& p) const {
    const auto roots = projectRoots(p);
    if (roots.empty()) return chess::Board();
    chess::Board b = roots[std::min(root_, roots.size() - 1)];
    for (const auto& m : path_) b.makeMove(m);
    for (const auto& m : played_) b.makeMove(m);
    return b;
}

void AnalysisProjectsPage::draw() {
    drawn_at_ = app_.seconds();
    ui::pageTitle(TR("Analysis projects"), guide::topics::AnalysisProjects);
    if (sheet_) {
        drawSheet();
        return;
    }
    if (app_.drawNoveltySheet()) return;  // novelties along a line (#179)
    ImGui::TextDisabled("%s",
                        TR("A project leaves positions to your engines for hours or days: its tree grows by itself, "
                           "and you steer it. Nothing leaves the machine, unless a project asks Lichess's explorer."));
    if (ui::primaryButton(TR("New project…"))) openSheet(std::nullopt);
    ImGui::SameLine();
    if (ImGui::Button(TR("Look for novelties…"))) app_.openNoveltiesFromBoard();
    tip(
        TR("Along the Board's line, the good moves your databases have rarely or never seen: novelties (other "
           "programs say TN, a theoretical novelty). Also Ctrl+K, and from a branch of a repertoire."));
    ImGui::SameLine();
    const bool any = projects_->anyRunning();
    if (ImGui::Button(any ? TR("Pause them all") : TR("Resume the last"))) {
        for (const auto& p : projects_->projects())
            if (any ? p.running : p.id == chosen_) projects_->setRunning(p.id, !any);
    }
    const auto all       = projects_->projects();
    const auto queues    = app_.gameQueueEntries();  // the queues of games (#199)
    const auto novelties = app_.noveltyEntries();    // the searches of novelties (#179)
    if (all.empty() && queues.empty() && novelties.empty()) {
        ImGui::Dummy(ImVec2(0, px(8)));
        ui::emptyState(
            TR("No project yet. A project lets your engines dig into a position for hours or days, and keeps "
               "everything they find."));
        if (ImGui::Button(TR("Analyse the Board's position"))) {
            const auto shown = app_.shownGame();
            if (study::lichessVariant(shown.variant)) {  // a project is chess's (#215)
                app_.toast(variantOffText(shown.variant, VariantOff::Analysis));
                return;
            }
            std::vector<chess::Move> moves;
            for (int i = 0; i < shown.ply && i < static_cast<int>(shown.game.moves.size()); ++i)
                moves.push_back(shown.game.moves[static_cast<std::size_t>(i)].move);
            newProjectFrom(shown.game.start_fen, moves);
        }
        ImGui::SameLine();
        if (ImGui::Button(TR("Look for novelties along the Board's line"))) app_.openNoveltiesFromBoard();
        return;
    }
    if (std::none_of(all.begin(), all.end(), [&](const AnalysisProject& p) { return p.id == chosen_; }) &&
        std::none_of(queues.begin(), queues.end(), [&](const auto& q) { return q.id == chosen_; }) &&
        std::none_of(novelties.begin(), novelties.end(), [&](const auto& q) { return q.id == chosen_; }))
        chosen_ = !all.empty() ? all.front().id : !queues.empty() ? queues.front().id : novelties.front().id;

    const float list_w  = px(250);
    const float queue_w = px(300);
    const float avail   = ImGui::GetContentRegionAvail().x;
    const bool wide     = avail > list_w + queue_w + px(560);
    {
        const ui::Child left("##projects_list", ImVec2(wide ? list_w : avail, wide ? 0 : px(170)));
        drawList();
    }
    if (wide) ImGui::SameLine();
    for (const auto& p : all) {
        if (p.id != chosen_) continue;
        const ui::Child middle("##project", ImVec2(wide ? avail - list_w - ImGui::GetStyle().ItemSpacing.x : 0, 0));
        drawProject(p);
    }
    for (const auto& q : queues) {
        if (q.id != chosen_) continue;
        const ui::Child middle("##queue", ImVec2(wide ? avail - list_w - ImGui::GetStyle().ItemSpacing.x : 0, 0));
        app_.drawGameQueue(q.id);
    }
    for (const auto& q : novelties) {
        if (q.id != chosen_) continue;
        const ui::Child middle("##novelties", ImVec2(wide ? avail - list_w - ImGui::GetStyle().ItemSpacing.x : 0, 0));
        app_.drawNoveltySearch(q.id);
    }
}

void AnalysisProjectsPage::show(const std::string& id) { chosen_ = id; }

void AnalysisProjectsPage::drawList() {
    ImGui::TextUnformatted(TR("Projects"));
    for (const auto& p : projects_->projects()) {
        const ui::Id id(p.id.c_str());
        const bool chosen = p.id == chosen_;
        const auto sub    = p.positions_only ? trf("positions alone · {}", p.positions.size())
                                             : (p.running ? TR("running") : TR("paused")) + std::string(" · ") +
                                                   trn("{} task done", "{} tasks done", p.tasks_done, p.tasks_done);
        const float h     = ImGui::GetTextLineHeightWithSpacing() * 2 + px(6);
        const auto p0     = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##project", chosen, ImGuiSelectableFlags_None, ImVec2(0, h)) && !chosen) {
            chosen_ = p.id;
            root_   = 0;
            path_.clear();
            played_.clear();
            row_ = 0;
        }
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddCircleFilled(ImVec2(p0.x + px(8), p0.y + px(10)), px(4), p.running ? ui::ACCENT : ui::MUTED);
        dl->AddText(ImVec2(p0.x + px(18), p0.y + px(2)), ImGui::GetColorU32(ImGuiCol_Text), p.name.c_str());
        dl->AddText(ImVec2(p0.x + px(18), p0.y + px(2) + ImGui::GetTextLineHeightWithSpacing()),
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), sub.c_str());
    }
    // The queues of games (#199), each a project of games.
    for (const auto& q : app_.gameQueueEntries()) {
        const ui::Id id(q.id.c_str());
        const bool chosen = q.id == chosen_;
        const float h     = ImGui::GetTextLineHeightWithSpacing() * 2 + px(6);
        const auto p0     = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##queue", chosen, ImGuiSelectableFlags_None, ImVec2(0, h)) && !chosen) chosen_ = q.id;
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddCircleFilled(ImVec2(p0.x + px(8), p0.y + px(10)), px(4), q.running ? ui::ACCENT : ui::MUTED);
        dl->AddText(ImVec2(p0.x + px(18), p0.y + px(2)), ImGui::GetColorU32(ImGuiCol_Text), q.name.c_str());
        dl->AddText(ImVec2(p0.x + px(18), p0.y + px(2) + ImGui::GetTextLineHeightWithSpacing()),
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), q.sub.c_str());
    }
    // The searches of novelties (#179), the same way.
    for (const auto& q : app_.noveltyEntries()) {
        const ui::Id id(q.id.c_str());
        const bool chosen = q.id == chosen_;
        const float h     = ImGui::GetTextLineHeightWithSpacing() * 2 + px(6);
        const auto p0     = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##novelties", chosen, ImGuiSelectableFlags_None, ImVec2(0, h)) && !chosen)
            chosen_ = q.id;
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddCircleFilled(ImVec2(p0.x + px(8), p0.y + px(10)), px(4), q.running ? ui::ACCENT : ui::MUTED);
        dl->PushClipRect(p0, ImVec2(p0.x + ImGui::GetContentRegionAvail().x, p0.y + h), true);
        dl->AddText(ImVec2(p0.x + px(18), p0.y + px(2)), ImGui::GetColorU32(ImGuiCol_Text), q.name.c_str());
        dl->AddText(ImVec2(p0.x + px(18), p0.y + px(2) + ImGui::GetTextLineHeightWithSpacing()),
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), q.sub.c_str());
        dl->PopClipRect();
    }
    ImGui::Separator();
    if (const auto* store = projects_->store()) {
        const auto n = store->size();
        ImGui::TextDisabled("%s",
                            trn("Your kept analyses: {} position", "Your kept analyses: {} positions", n, n).c_str());
        ImGui::TextDisabled("%s", formatBytes(store->diskBytes()).c_str());
        tip(TR("One graph for every project and the Board's analysis: a position seen once is never analysed again."));
    } else if (!projects_->storeError().empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", projects_->storeError().c_str());
    }
}

void AnalysisProjectsPage::drawProject(const AnalysisProject& p) {
    const auto roots = projectRoots(p);
    if (root_ >= std::max<std::size_t>(1, roots.size())) root_ = 0;
    const auto v = projects_->view(p.id, root_, path_);
    // The header: its name, its state, the commands.
    {
        const ui::Card card("##project_head");
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(p.name.c_str());
        ImGui::PopFont();
        ImGui::SameLine();
        const char* state =
            v.locked ? TR("waiting: a game in progress")
                     : (p.running ? (app_.liveGameOn() ? TR("waiting: a live game") : TR("running")) : TR("paused"));
        ImGui::TextDisabled("· %s", state);
        if (v.locked)
            tip(TR("One of your games in progress reaches this tree: the project waits for its end (fair play)."));
        ImGui::SameLine();
        if (ImGui::Button(p.running ? TR("Pause · Space") : TR("Resume · Space")) ||
            (app_.shortcutPressed(ImGuiKey_Space) && !ImGui::GetIO().WantTextInput))
            projects_->setRunning(p.id, !p.running);
        ImGui::SameLine();
        if (ImGui::Button(TR("Project settings"))) openSheet(p);
        ImGui::SameLine();
        if (ImGui::Button(TR("Export…"))) ImGui::OpenPopup("##export");
        exportMenu(p, v);
        ImGui::SameLine();
        if (ImGui::Button(TR("Delete…"))) ImGui::OpenPopup("##delete");
        if (const ui::Popup pop("##delete"); pop) {
            ImGui::TextUnformatted(
                TR("The project goes; the analyses it made stay kept, for the Board and the other "
                   "projects."));
            if (ImGui::Button(TR("Delete the project"))) {
                projects_->remove(p.id);
                chosen_.clear();
                ImGui::CloseCurrentPopup();
            }
        }
        // Its root, its side, its preset.
        std::string root_text;
        if (p.positions_only) {
            root_text = trf("Positions alone: {} positions, each analysed and kept, no tree grown", p.positions.size());
        } else if (!p.roots.empty()) {
            chess::Board start = p.roots[0].fen.empty() ? chess::Board() : chess::Board(p.roots[0].fen);
            std::vector<chess::Move> moves;
            chess::Board b = start;
            for (const auto& m : p.roots[0].moves) {
                const auto move = chess::uci::uciToMove(b, m);
                moves.push_back(move);
                b.makeMove(move);
            }
            root_text = trf("Root: {}", moves.empty() ? TR("the position set up") : lineText(start, moves));
        }
        const char* side = p.shape.preferred == study::PreferredSide::White   ? TR("White")
                           : p.shape.preferred == study::PreferredSide::Black ? TR("Black")
                                                                              : TR("none");
        ui::wrapped(trf("{} · preferred side: {} · preset: {}", root_text, side, presetLabel(p.preset)), true);
        if (!v.errors.empty()) {
            for (const auto& e : v.errors) {
                ImGui::TextColored(
                    ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                    e.find(' ') == std::string::npos
                        ? trf("{} is not in the library: choose another engine in the project's settings.", e).c_str()
                        : e.c_str());
            }
        }
        // Fair play (R17): while a live game is played, or when the tree reaches a game in progress, its values stay
        // hidden, as the Board's aids are.
        const bool hidden = v.locked || app_.liveGameOn();
        if (v.known && !p.positions_only && !hidden) {
            const auto root_side = roots.empty() ? chess::Color::WHITE : here(p).sideToMove();
            ImGui::Text("%s", trn("{} position", "{} positions", v.positions, v.positions).c_str());
            ImGui::SameLine(0, px(18));
            ImGui::Text("%s", whiteEval(v.cp, v.mate, root_side).c_str());
            tip(
                TR("The value of the whole tree from this position, for White: what its best line keeps, the answers "
                   "considered."));
            ImGui::SameLine(0, px(18));
            const auto line = lineSan(here(p), v.best_line, 12);
            ImGui::TextDisabled("%s", line.c_str());
            tip(TR("The best line the tree knows. F4 writes it on the Board."));
        }
    }
    if (v.locked || app_.liveGameOn()) {
        ImGui::Dummy(ImVec2(0, px(8)));
        ui::emptyState(v.locked ? TR("Hidden while one of your games in progress reaches this tree (fair play).")
                                : TR("Hidden while you play a live game (fair play)."));
        return;
    }
    if (p.positions_only) {
        drawQueue(p, v);
        return;
    }
    const float avail     = ImGui::GetContentRegionAvail().x;
    const float queue_w   = px(300);
    const bool side_queue = avail > px(900);
    {
        const ui::Child tree("##tree", ImVec2(side_queue ? avail - queue_w - ImGui::GetStyle().ItemSpacing.x : 0,
                                              side_queue ? 0 : px(560)));
        drawTree(p, v);
    }
    if (side_queue) ImGui::SameLine();
    {
        const ui::Child queue("##queue", ImVec2(0, 0));
        drawQueue(p, v);
    }
}

void AnalysisProjectsPage::drawTree(const AnalysisProject& p, const ProjectView& v) {
    const auto roots = projectRoots(p);
    if (roots.empty()) {
        ui::emptyState(TR("This project has no position to start from: add one in its settings."));
        return;
    }
    const chess::Board board = here(p);
    // The board: the position looked at, the preferred side below; the tree's best move in blue, the move chosen in
    // grey. A move played on it joins the line, sent with Enter.
    BoardDecor decor;
    decor.flipped                  = p.shape.preferred == study::PreferredSide::Black;
    decor.eval_white               = -1;
    std::vector<ProjectMove> moves = v.moves;
    if (disagree_only_)
        moves.erase(std::remove_if(moves.begin(), moves.end(), [](const ProjectMove& m) { return !m.disagree; }),
                    moves.end());
    if (row_ >= moves.size()) row_ = 0;
    if (played_.empty()) {
        if (!v.moves.empty() && v.moves.front().known) decor.arrows.push_back({v.moves.front().move, ui::ACCENT});
        if (!moves.empty() && row_ > 0) decor.arrows.push_back({moves[row_].move, ui::MUTED});
    }
    if (picked_) {
        decor.selected = *picked_;
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        for (const auto& m : legal)
            if (m.from() == *picked_) decor.targets.push_back(m.to());
    }
    const float size = std::min(px(304), ImGui::GetContentRegionAvail().x * 0.45f);
    ImGui::BeginGroup();
    const ImVec2 top = ImGui::GetCursorScreenPos();
    drawBoard(app_.pieces(), board, size, decor);
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        if (const auto sq = boardSquareAt(ImGui::GetMousePos(), top, size, decor)) {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            bool moved = false;
            if (picked_) {
                for (const auto& m : legal) {
                    if (m.from() != *picked_ || m.to() != *sq) continue;
                    if (m.typeOf() == chess::Move::PROMOTION && m.promotionType() != chess::PieceType::QUEEN) continue;
                    played_.push_back(m);
                    moved = true;
                    break;
                }
            }
            picked_.reset();
            if (!moved && board.at(*sq) != chess::Piece::NONE && board.at(*sq).color() == board.sideToMove())
                picked_ = *sq;
        }
    }
    // Where the line is: the root, then each move, a click going back there.
    if (ImGui::SmallButton(TR("Root"))) {
        path_.clear();
        played_.clear();
        row_ = 0;
    }
    chess::Board b = roots[root_];
    for (std::size_t i = 0; i < path_.size(); ++i) {
        ImGui::SameLine(0, px(4));
        const auto label = fmt::format("{}##path{}", ui::numbered(b, path_[i]), i);
        if (ImGui::SmallButton(label.c_str())) {
            path_.resize(i + 1);
            played_.clear();
            row_ = 0;
        }
        b.makeMove(path_[i]);
    }
    if (!played_.empty()) {
        ImGui::SameLine(0, px(6));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", lineText(b, played_).c_str());
        tip(TR("Moves you played, not in the tree yet: Enter sends them to the head of the queue."));
    }
    ImGui::EndGroup();
    ImGui::SameLine();
    ImGui::BeginGroup();
    // The moves of the position.
    if (ImGui::Checkbox(TR("Disagreements only"), &disagree_only_)) row_ = 0;
    tip(TR("The moves whose position two engines judge more than 0.25 apart: each becomes a task."));
    const auto side = board.sideToMove();
    // The Humans column: the explorer's answer kept, else the databases' games, read in the background.
    {
        using namespace std::chrono_literals;
        const auto key = study::analysisKey(board);
        if (db_share_job_.valid() && db_share_job_.wait_for(0s) == std::future_status::ready) {
            const auto answer = db_share_job_.get();
            db_share_.reset();
            if (answer) {
                study::ScanBoard scan;
                if (scan.setFen(db_share_board_.getFen(), db_share_board_.chess960())) {
                    study::HumanMoves h;
                    h.games = answer->total.games;
                    for (const auto& m : answer->moves)
                        if (m.code != study::TreeMove::END)
                            if (const auto mv = study::moveOfCode(db_share_board_, scan, m.code))
                                h.moves.emplace_back(mv->move(), m.stats.games);
                    db_share_ = std::move(h);
                }
            }
        }
        auto* st          = projects_->store();
        const bool kept_h = st && st->humans(key).has_value();
        if (!kept_h && key != db_share_key_ && !db_share_job_.valid()) {
            study::MovesAt played;
            {
                std::lock_guard lock(engines_mutex_);
                played = db_moves_;
            }
            // Asked once the databases' trees are read (poll()); until then, tried again each frame.
            if (played) {
                db_share_key_   = key;
                db_share_board_ = board;
                db_share_.reset();
                db_share_job_ = std::async(std::launch::async, [played, board]() -> std::optional<study::TreeAnswer> {
                    study::ScanBoard scan;
                    if (!scan.setFen(board.getFen(), board.chess960())) return std::nullopt;
                    try {
                        return played(scan);
                    } catch (...) {
                        return std::nullopt;  // a tree that cannot be read: no numbers
                    }
                });
            }
        }
    }
    if (played_.empty()) {
        if (const ui::Table table("##moves", 7, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp); table) {
            ImGui::TableSetupColumn(TR("Move"));
            ImGui::TableSetupColumn(TR("Minimax"));
            ImGui::TableSetupColumn(TR("Engine here"));
            ImGui::TableSetupColumn(TR("Positions"));
            ImGui::TableSetupColumn(TR("Engines"));
            ImGui::TableSetupColumn(TR("Humans"));
            ImGui::TableSetupColumn(TR("You"));
            ImGui::TableHeadersRow();
            for (std::size_t i = 0; i < moves.size(); ++i) {
                const auto& m = moves[i];
                const ui::Id id(static_cast<int>(i));
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                const auto label = m.san + (m.best ? std::string(" ") + TR("best") : std::string());
                if (ImGui::Selectable(label.c_str(), row_ == i,
                                      ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick |
                                          ImGuiSelectableFlags_AllowOverlap)) {
                    row_ = i;
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        path_.push_back(m.move);
                        row_ = 0;
                    }
                }
                ImGui::TableNextColumn();
                if (m.known) ImGui::TextUnformatted(whiteEval(m.cp, m.mate, side).c_str());
                tip(TR("What the move is worth once the best answers the tree knows are played, for White."));
                ImGui::TableNextColumn();
                if (m.here_cp) ImGui::TextDisabled("%s · d%d", whiteEval(*m.here_cp, 0, side).c_str(), m.here_depth);
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%llu", static_cast<unsigned long long>(m.positions));
                ImGui::TableNextColumn();
                // Each engine's value, its name in the tooltip (the column stays narrow).
                std::string engines, named;
                for (const auto& [name, cp] : m.engines) {
                    if (!engines.empty()) engines += " · ";
                    engines += whiteEval(cp, 0, side);
                    if (!named.empty()) named += '\n';
                    named += name + " " + whiteEval(cp, 0, side);
                }
                if (m.disagree)
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", engines.c_str());
                else
                    ImGui::TextDisabled("%s", engines.c_str());
                if (!named.empty()) tip(named);
                ImGui::TableNextColumn();
                drawHumans(m, board);
                ImGui::TableNextColumn();
                const bool follow = m.mark == study::EdgeMark::Follow, exclude = m.mark == study::EdgeMark::Exclude;
                if (ui::chip(TR("Follow"), follow, "follow"))
                    projects_->markMove(board, m.move, follow ? study::EdgeMark::None : study::EdgeMark::Follow);
                tip(TR("Only this move is analysed further in this position (S)."));
                ImGui::SameLine(0, px(4));
                if (ui::chip(TR("Exclude"), exclude, "exclude"))
                    projects_->markMove(board, m.move, exclude ? study::EdgeMark::None : study::EdgeMark::Exclude);
                tip(TR("This move is no longer analysed (E)."));
            }
        }
        if (moves.empty())
            ImGui::TextDisabled("%s", v.known ? TR("No move of this position in the tree yet: its first search adds "
                                                   "them.")
                                              : TR("This position is not analysed yet."));
    }
    ImGui::TextDisabled("%s",
                        TR("↑ ↓ the moves · → into the move · ← back · S follow · E exclude · F4 the best line on "
                           "the Board · Space pause"));
    // Asking more here.
    {
        const ui::Card ask("##ask");
        ImGui::TextUnformatted(TR("Ask more here"));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("play your moves on the board: they join the line, Enter sends them first"));
        std::vector<chess::Move> line = path_;
        line.insert(line.end(), played_.begin(), played_.end());
        if (ImGui::Button(TR("Analyse these positions · Enter")) ||
            (app_.shortcutPressed(ImGuiKey_Enter) && !ImGui::GetIO().WantTextInput)) {
            projects_->analyse(p.id, root_, line);
            path_ = line;
            played_.clear();
            say(TR("Sent to the head of the queue"));
        }
        ui::sameLineOrWrap(TR("An alternative here"));
        if (ImGui::Button(TR("An alternative here"))) {
            projects_->alternative(p.id, root_, line);
            say(TR("An alternative asked"));
        }
        ui::sameLineOrWrap(TR("Play 10 moves from here"));
        if (ImGui::Button(TR("Play 10 moves from here"))) {
            projects_->autoplay(p.id, root_, line, 10);
            say(TR("Ten moves asked"));
        }
        ui::sameLineOrWrap(TR("Infinite analysis here"));
        if (ImGui::Button(TR("Infinite analysis here"))) {
            projects_->infinite(p.id, root_, line);
            say(TR("An infinite analysis: Finish in the queue keeps it"));
        }
        ui::sameLineOrWrap(TR("Make it a root"));
        if (ImGui::Button(TR("Make it a root"))) {
            auto changed      = p;
            ProjectRoot r     = p.roots.empty() ? ProjectRoot{} : p.roots[std::min(root_, p.roots.size() - 1)];
            chess::Board walk = r.fen.empty() ? chess::Board() : chess::Board(r.fen);
            for (const auto& m : r.moves) walk.makeMove(chess::uci::uciToMove(walk, m));
            for (const auto& m : line) {
                r.moves.push_back(chess::uci::moveToUci(m, walk.chess960()));
                walk.makeMove(m);
            }
            changed.roots.push_back(r);
            projects_->update(changed);
            say(TR("A root added: the project's time is shared between its roots"));
        }
        ui::sameLineOrWrap(TR("Mark…"));
        if (ImGui::Button(TR("Mark…"))) ImGui::OpenPopup("##mark");
        if (const ui::Popup pop("##mark"); pop) {
            static char note[160]{};
            ImGui::SetNextItemWidth(px(260));
            ImGui::InputTextWithHint("##note", TR("Your note"), note, sizeof note);
            for (const auto& [mark, label] : std::vector<std::pair<study::PositionMark, const char*>>{
                     {study::PositionMark::Critical, TR("Critical")},
                     {study::PositionMark::Interesting, TR("Interesting")},
                     {study::PositionMark::Good, TR("Good")},
                     {study::PositionMark::Dubious, TR("Dubious")},
                     {study::PositionMark::None, TR("No mark")}}) {
                if (ImGui::Button(label)) {
                    projects_->markPosition(board, mark, note);
                    note[0] = 0;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
            }
            ImGui::NewLine();
        }
        if (v.mark != study::PositionMark::None) ImGui::TextDisabled("%s", trf("Marked: {}", v.note).c_str());
        if (app_.seconds() - notice_at_ < 4) ImGui::TextDisabled("%s", notice_.c_str());
    }
    ImGui::EndGroup();
    // The keys.
    // The page's keys, while it is shown and nothing is typed.
    if (!ImGui::GetIO().WantTextInput && !ImGui::IsAnyItemActive()) {
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) && row_ + 1 < moves.size()) ++row_;
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && row_ > 0) --row_;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) && row_ < moves.size() && played_.empty()) {
            path_.push_back(moves[row_].move);
            row_ = 0;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) {
            if (!played_.empty())
                played_.pop_back();
            else if (!path_.empty())
                path_.pop_back();
            row_ = 0;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_S) && row_ < moves.size()) {
            const auto& m = moves[row_];
            projects_->markMove(board, m.move,
                                m.mark == study::EdgeMark::Follow ? study::EdgeMark::None : study::EdgeMark::Follow);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_E) && row_ < moves.size()) {
            const auto& m = moves[row_];
            projects_->markMove(board, m.move,
                                m.mark == study::EdgeMark::Exclude ? study::EdgeMark::None : study::EdgeMark::Exclude);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_F4)) toNotation(p);
    }
}

// A move's share of the games people played in the position: Lichess's explorer's answer kept, else the databases'.
void AnalysisProjectsPage::drawHumans(const ProjectMove& m, const chess::Board& board) {
    const auto key = study::analysisKey(board);
    std::optional<study::HumanMoves> h;
    bool lichess = false;
    if (auto* st = projects_->store()) h = st->humans(key);
    if (h)
        lichess = true;
    else if (db_share_ && db_share_key_ == key)
        h = db_share_;
    if (!h || h->games == 0) return;
    uint64_t games = 0;
    for (const auto& [code, n] : h->moves)
        if (code == m.move.move()) games = n;
    if (games == 0) return;
    // A short bar on the text's line, then the share.
    const float share = static_cast<float>(static_cast<double>(games) / static_cast<double>(h->games));
    const ImVec2 at   = ImGui::GetCursorScreenPos();
    const float line = ImGui::GetTextLineHeight(), width = px(28);
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(at.x, at.y + line * 0.35f), ImVec2(at.x + width, at.y + line * 0.65f), ui::CARD_BD,
                        px(2));
    draw->AddRectFilled(ImVec2(at.x, at.y + line * 0.35f), ImVec2(at.x + width * share, at.y + line * 0.65f),
                        ui::ACCENT, px(2));
    ImGui::Dummy(ImVec2(width, line));
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("%.0f %%", 100.0 * share);
    tip(lichess ? trn("{} game of Lichess's players rated 2000 and more, from its explorer (kept on the disk)",
                      "{} games of Lichess's players rated 2000 and more, from its explorer (kept on the disk)", games,
                      games)
                : trn("{} game of your databases", "{} games of your databases", games, games));
}

void AnalysisProjectsPage::drawQueue(const AnalysisProject& p, const ProjectView& v) {
    {
        const ui::Card card("##queue_card");
        ImGui::TextUnformatted(TR("The queue"));
        if (v.stage > 0) {
            ImGui::SameLine();
            ImGui::TextDisabled(
                "· %s", trf("stage {} · {}", v.stage,
                            v.stage_kind == "alternatives" ? TR("looking for alternatives") : TR("extending the lines"))
                            .c_str());
        }
        ImGui::Text(
            "%s",
            trf("{} running + {} waiting, {} asked by you", v.running_tasks, v.waiting_tasks, v.asked_tasks).c_str());
        // The stage's tasks, a square each: done grey, running blue, asked orange, waiting light.
        const float sq = px(14), gap = px(4);
        const int per = std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + gap) / (sq + gap)));
        auto* dl      = ImGui::GetWindowDrawList();
        ImVec2 at     = ImGui::GetCursorScreenPos();
        const auto x0 = at.x;
        int n         = 0;
        for (const auto& c : v.cells) {
            const ImU32 col = c.state == ProjectCell::State::Done      ? ui::MUTED
                              : c.state == ProjectCell::State::Running ? ui::ACCENT
                              : c.state == ProjectCell::State::Asked   ? ui::WARN
                                                                       : ImGui::GetColorU32(ImGuiCol_FrameBg);
            ImGui::SetCursorScreenPos(at);
            const ui::Id id(static_cast<int>(c.id));
            if (ImGui::InvisibleButton("##cell", ImVec2(sq, sq))) task_ = c.id;
            dl->AddRectFilled(at, ImVec2(at.x + sq, at.y + sq), col, px(3));
            if (task_ == c.id)
                dl->AddRect(at, ImVec2(at.x + sq, at.y + sq), ImGui::GetColorU32(ImGuiCol_Text), px(3), 0, px(2));
            if (++n % per == 0) {
                at.x = x0;
                at.y += sq + gap;
            } else {
                at.x += sq + gap;
            }
        }
        if (!v.cells.empty()) ImGui::SetCursorScreenPos(ImVec2(x0, at.y + (n % per ? sq + gap : 0)));
        ImGui::Dummy(ImVec2(0, 0));
        if (task_) {
            const auto t = projects_->task(p.id, task_);
            if (t.found) {
                ImGui::Separator();
                ImGui::TextUnformatted(t.what == "alternative" ? TR("An alternative") : TR("A position analysed"));
                const auto roots = projectRoots(p);
                if (!roots.empty()) ImGui::TextDisabled("%s", lineText(roots[0], t.path, 16).c_str());
                if (t.running) {
                    std::string pv;
                    chess::Board b = t.board;
                    for (const auto& m : t.line.pv) {
                        try {
                            const auto move = chess::uci::uciToMove(b, m);
                            if (!pv.empty()) pv += ' ';
                            pv += ui::numbered(b, move);
                            b.makeMove(move);
                        } catch (...) {
                            break;
                        }
                    }
                    ImGui::TextWrapped("[%s · d%lld · %.0f s] %s",
                                       t.line.score ? fmt::format("{}", t.line.score->value).c_str() : "?",
                                       static_cast<long long>(t.line.depth), t.seconds, pv.c_str());
                    ImGui::TextDisabled("%s", t.engine.c_str());
                    if (ImGui::SmallButton(TR("Finish"))) projects_->finishTask(p.id, task_);
                    ImGui::SameLine();
                }
                if (!t.done && ImGui::SmallButton(TR("Remove"))) projects_->removeTask(p.id, task_);
                if (ImGui::SmallButton(TR("See the position"))) {
                    path_ = t.path;
                    played_.clear();
                    row_ = 0;
                }
            }
        }
        if (v.stage_seconds_left > 0 && v.running_tasks > 0)
            ImGui::TextDisabled("%s",
                                trf("The stage ends in about {}", ui::formatDuration(v.stage_seconds_left)).c_str());
        ImGui::TextDisabled("%s", TR("Each task done is written to the disk at once."));
        if (p.seeds.explorer && !p.positions_only) {
            const auto* st = projects_->store();
            ImGui::TextDisabled("%s", trf("Lichess's explorer: {} positions known, {} asked since the start",
                                          st ? static_cast<unsigned long long>(st->humansKept()) : 0ULL, humans_asked_)
                                          .c_str());
            tip(
                TR("One request at a time, and a minute's wait when Lichess asks for it; none while you play a live "
                   "game, nor for a position of your games in progress."));
            if (const auto* account = app_.lichessAccount(); !account || account->token.empty())
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                   TR("Lichess's explorer asks for a linked account: link it on the Lichess page. "
                                      "Meanwhile the tree grows without it."));
            else if (!human_error_.empty())
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                   trf("Lichess's explorer: {}. Asked again in a minute.", human_error_).c_str());
        }
    }
    {
        const ui::Card card("##engines_card");
        ImGui::TextUnformatted(TR("The project's engines"));
        for (const auto& e : p.engines) {
            int working = 0;
            for (const auto& w : v.workers)
                if (w.engine == e.name && w.task) ++working;
            ImGui::TextDisabled(
                "%s", trf("{} · {} × {} thread(s) · {} searching", e.name, e.copies, e.threads, working).c_str());
        }
        ImGui::TextDisabled("%s", trf("{} s a position, or {} plies", p.seconds, p.depth).c_str());
    }
}

void AnalysisProjectsPage::exportMenu(const AnalysisProject& p, const ProjectView&) {
    if (const ui::Popup pop("##export"); pop) {
        if (ImGui::Selectable(TR("The best line on the Board · F4"))) toNotation(p);
        if (!p.repertoire.empty() && ImGui::Selectable(trf("Into the repertoire {}", p.repertoire).c_str()))
            toRepertoire(p);
        if (ImGui::Selectable(TR("A Polyglot book…"))) toPolyglot(p);
        if (ImGui::Selectable(TR("An EPD file of its positions…"))) toEpd(p);
    }
}

void AnalysisProjectsPage::say(std::string text) {
    notice_    = std::move(text);
    notice_at_ = app_.seconds();
}

void AnalysisProjectsPage::toNotation(const AnalysisProject& p) {
    const auto roots = projectRoots(p);
    if (roots.empty() || p.roots.empty()) return;
    const auto board = here(p);
    const auto line  = projects_->bestLine(p.id, board, 30);
    if (line.empty()) {
        say(TR("The tree has no line from here yet"));
        return;
    }
    // The moves from the root's start to the position, then the line.
    const auto& r  = p.roots[std::min(root_, p.roots.size() - 1)];
    chess::Board b = r.fen.empty() ? chess::Board() : chess::Board(r.fen);
    std::vector<chess::Move> moves;
    for (const auto& m : r.moves) {
        const auto move = chess::uci::uciToMove(b, m);
        moves.push_back(move);
        b.makeMove(move);
    }
    moves.insert(moves.end(), path_.begin(), path_.end());
    moves.insert(moves.end(), played_.begin(), played_.end());
    app_.lineOnBoard(r.fen, moves, line, p.name);
    say(TR("The best line is on the Board"));
}

void AnalysisProjectsPage::toRepertoire(const AnalysisProject& p) {
    auto& shelf = app_.repertoires();
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < shelf.entries().size(); ++i)
        if (shelf.entries()[i].name == p.repertoire) index = i;
    if (!index || p.roots.empty()) return;
    const auto& r = p.roots[0];
    if (!r.fen.empty()) {
        say(TR("A repertoire starts from the standard position: this root does not"));
        return;
    }
    chess::Board b;
    std::vector<chess::Move> path;
    for (const auto& m : r.moves) {
        const auto move = chess::uci::uciToMove(b, m);
        path.push_back(move);
        b.makeMove(move);
    }
    const auto line  = projects_->bestLine(p.id, b, 16);
    const auto added = shelf.addLine(*index, path, line);
    say(trn("{} move added to the repertoire", "{} moves added to the repertoire", added, added));
}

void AnalysisProjectsPage::toPolyglot(const AnalysisProject& p) {
    auto* store = projects_->store();
    if (!store) return;
    // Every move of the tree from the roots, its weight by how close it is to its position's best.
    std::vector<tour::PolyglotEntry> entries;
    {
        const auto roots = projectRoots(p);
        std::vector<uint64_t> keys;
        for (const auto& b : roots) keys.push_back(study::analysisKey(b));
        auto held         = store->lock();
        const auto values = study::minimax(*store, keys);
        std::set<uint64_t> seen;
        std::vector<chess::Board> todo(roots.begin(), roots.end());
        while (!todo.empty() && entries.size() < 2000000) {
            const auto board = todo.back();
            todo.pop_back();
            const auto key = study::analysisKey(board);
            if (!seen.insert(key).second) continue;
            const auto* node = store->find(key);
            const auto vit   = values.find(key);
            if (!node || vit == values.end() || !vit->second.known) continue;
            for (const auto& e : node->edges) {
                if (e.mark == study::EdgeMark::Exclude) continue;
                const auto mv = study::moveValue(*node, e, values);
                if (!mv) continue;
                const double gap  = std::max(0.0, vit->second.score - *mv);
                const auto weight = static_cast<uint16_t>(std::clamp(1000.0 * std::exp(-gap * 40.0), 1.0, 65535.0));
                entries.push_back({board.hash(), tour::polyglotMove(chess::Move(e.move)), weight});
                chess::Board next = board;
                next.makeMove(chess::Move(e.move));
                todo.push_back(next);
            }
        }
    }
    if (entries.empty()) {
        say(TR("The tree has no move with a value yet"));
        return;
    }
    const auto file = app_.profileDir() / "books" / (tour::fileNameOf(p.name) + ".bin");
    try {
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);
        tour::writePolyglotBook(file, std::move(entries));
        say(trf("The book is written: {}", file.string()));
    } catch (const std::exception& e) {
        say(trf("The book could not be written: {}", e.what()));
    }
}

void AnalysisProjectsPage::toEpd(const AnalysisProject& p) {
    auto* store = projects_->store();
    if (!store) return;
    std::string text;
    {
        const auto roots = projectRoots(p);
        std::vector<uint64_t> keys;
        for (const auto& b : roots) keys.push_back(study::analysisKey(b));
        auto held         = store->lock();
        const auto values = study::minimax(*store, keys);
        std::set<uint64_t> seen;
        std::vector<chess::Board> todo(roots.begin(), roots.end());
        std::size_t lines = 0;
        while (!todo.empty() && lines < 200000) {
            const auto board = todo.back();
            todo.pop_back();
            const auto key = study::analysisKey(board);
            if (!seen.insert(key).second) continue;
            const auto* node = store->find(key);
            if (!node) continue;
            const auto vit = values.find(key);
            if (vit != values.end() && vit->second.known && vit->second.best_move) {
                const auto fen = board.getFen(false);
                text += fmt::format("{} bm {}; ce {}; acd {};\n", fen,
                                    chess::uci::moveToSan(board, chess::Move(vit->second.best_move)), vit->second.cp,
                                    vit->second.depth);
                ++lines;
            }
            for (const auto& e : node->edges) {
                chess::Board next = board;
                next.makeMove(chess::Move(e.move));
                todo.push_back(next);
            }
        }
    }
    app_.saveExerciseFile(tour::fileNameOf(p.name) + ".epd", "EPD", std::move(text));
}

void AnalysisProjectsPage::openSheet(std::optional<AnalysisProject> editing) {
    sheet_  = std::make_unique<Sheet>();
    auto& s = *sheet_;
    if (editing) {
        s.project = *editing;
        s.editing = true;
    } else {
        s.project.name = TR("A new project");
        s.project.roots.push_back(ProjectRoot{});
        applyPreset(s.project, ProjectPreset::Correspondence, nowSeconds());
        // The engines: the Board's analysis engine, one copy a free core.
        const auto& engines = app_.engines();
        if (!engines.empty()) {
            ProjectEngine e;
            e.name   = engines.front().name;
            e.copies = std::max(1, app_.freeCores());
            s.project.engines.push_back(e);
        }
    }
    std::snprintf(s.name, sizeof s.name, "%s", s.project.name.c_str());
    std::string thematic;
    for (const auto& t : s.project.shape.thematic) thematic += (thematic.empty() ? "" : ", ") + t;
    std::snprintf(s.thematic, sizeof s.thematic, "%s", thematic.c_str());
    s.width = s.project.shape.width < 0.045 ? 0 : s.project.shape.width > 0.09 ? 2 : 1;
    if (s.project.positions_only) {
        s.from = 1;
        for (const auto& f : s.project.positions) s.positions_text += f + "\n";
    }
}

void AnalysisProjectsPage::newProjectFrom(const std::string& start_fen, const std::vector<chess::Move>& moves) {
    openSheet(std::nullopt);
    auto& r = sheet_->project.roots.front();
    r.fen   = start_fen;
    r.moves.clear();
    chess::Board b = start_fen.empty() ? chess::Board() : chess::Board(start_fen);
    for (const auto& m : moves) {
        r.moves.push_back(chess::uci::moveToUci(m, b.chess960()));
        b.makeMove(m);
    }
    std::snprintf(sheet_->name, sizeof sheet_->name, "%s",
                  moves.empty()
                      ? TR("A new project")
                      : lineText(start_fen.empty() ? chess::Board() : chess::Board(start_fen), moves, 8).c_str());
    app_.toAnalysisPage();
}

void AnalysisProjectsPage::drawSheet() {
    auto& s = *sheet_;
    auto& p = s.project;
    ImGui::TextUnformatted(s.editing ? TR("The project's settings") : TR("A new project"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Escape goes back without changing anything"));
    const bool two_columns = ImGui::GetContentRegionAvail().x > px(1000) &&
                             ImGui::BeginTable("##sheet_columns", 2, ImGuiTableFlags_SizingStretchProp);
    if (two_columns) {
        ImGui::TableSetupColumn("left", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("right", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
    }
    ImGui::SetNextItemWidth(px(420));
    ImGui::InputText(TR("Name"), s.name, sizeof s.name);
    if (!s.editing) {
        ImGui::TextUnformatted(TR("Where to start"));
        if (ImGui::RadioButton(TR("The position given (the Board's)"), s.from == 0)) s.from = 0;
        ImGui::SameLine();
        if (ImGui::RadioButton(TR("Positions of an EPD file or FENs, analysed alone"), s.from == 1)) s.from = 1;
        if (s.from == 0 && !p.roots.empty()) {
            const auto& r      = p.roots.front();
            chess::Board start = r.fen.empty() ? chess::Board() : chess::Board(r.fen);
            std::vector<chess::Move> moves;
            chess::Board b = start;
            for (const auto& m : r.moves) {
                const auto move = chess::uci::uciToMove(b, m);
                moves.push_back(move);
                b.makeMove(move);
            }
            ImGui::TextDisabled("%s", moves.empty() ? TR("the starting position") : lineText(start, moves).c_str());
        } else if (s.from == 1) {
            editLines("##positions", s.positions_text, ImVec2(-1, px(90)));
            if (ImGui::Button(TR("Read a file…")))
                app_.chooseExerciseFile([this](const std::string& path) {
                    if (!sheet_) return;
                    std::ifstream in(path);
                    std::stringstream text;
                    text << in.rdbuf();
                    sheet_->positions_text = text.str();
                });
        }
    }
    if (s.from == 0) {
        ImGui::TextUnformatted(TR("Preset"));
        for (const auto preset :
             {ProjectPreset::Glance, ProjectPreset::Night, ProjectPreset::Correspondence, ProjectPreset::Custom}) {
            ImGui::SameLine();
            if (ui::chip(presetLabel(preset), p.preset == preset, presetLabel(preset)))
                applyPreset(p, preset, nowSeconds());
        }
        const char* what = p.preset == ProjectPreset::Glance  ? TR("10 minutes, 8 s a position, a narrow tree.")
                           : p.preset == ProjectPreset::Night ? TR("8 hours, 15 s a position, a medium tree.")
                           : p.preset == ProjectPreset::Correspondence
                               ? TR("Until you stop it, 20 s a position, a medium tree.")
                               : TR("Your settings below.");
        ImGui::TextDisabled("%s", what);
        ImGui::TextUnformatted(TR("Preferred side"));
        for (const auto side : {study::PreferredSide::None, study::PreferredSide::White, study::PreferredSide::Black}) {
            ImGui::SameLine();
            const char* label = side == study::PreferredSide::None    ? TR("None")
                                : side == study::PreferredSide::White ? TR("White")
                                                                      : TR("Black");
            if (ui::chip(label, p.shape.preferred == side, label)) {
                p.shape.preferred = side;
                if (p.preset != ProjectPreset::Custom) applyPreset(p, p.preset, nowSeconds());
            }
        }
        ImGui::TextDisabled("%s", p.shape.preferred == study::PreferredSide::None
                                      ? TR("Both sides alike: a whole analysis of the position.")
                                      : TR("The preferred side's best move against every sensible answer: far fewer "
                                           "positions for the same confidence."));
        if (ImGui::TreeNodeEx(TR("The tree's shape"), ImGuiTreeNodeFlags_DefaultOpen)) {
            const char* widths[] = {TR("Narrow: the best moves"), TR("Medium"), TR("Wide: more alternatives")};
            ImGui::SetNextItemWidth(px(260));
            if (ImGui::Combo(TR("Width"), &s.width, widths, 3)) p.preset = ProjectPreset::Custom;
            ImGui::SetNextItemWidth(px(120));
            if (ImGui::InputInt(TR("Alternatives at most, White"), &p.shape.alternatives_white))
                p.preset = ProjectPreset::Custom;
            ImGui::SetNextItemWidth(px(120));
            if (ImGui::InputInt(TR("Alternatives at most, Black"), &p.shape.alternatives_black))
                p.preset = ProjectPreset::Custom;
            ImGui::SetNextItemWidth(px(120));
            if (ImGui::InputInt(TR("Seconds a position"), &p.seconds)) p.preset = ProjectPreset::Custom;
            ImGui::SetNextItemWidth(px(120));
            if (ImGui::InputInt(TR("Or plies"), &p.depth)) p.preset = ProjectPreset::Custom;
            ImGui::SetNextItemWidth(px(120));
            if (ImGui::InputInt(TR("Line length at most (plies)"), &p.shape.max_plies))
                p.preset = ProjectPreset::Custom;
            ImGui::SetNextItemWidth(px(260));
            ImGui::InputTextWithHint(TR("Thematic moves, always tried"), "Nd5, g4", s.thematic, sizeof s.thematic);
            ImGui::SetNextItemWidth(px(120));
            ImGui::InputInt(TR("Lines kept above (centipawns, White)"), &p.shape.lower_cp);
            ImGui::SetNextItemWidth(px(120));
            ImGui::InputInt(TR("And below"), &p.shape.upper_cp);
            bool alarm = p.shape.false_alarm_plies > 0;
            if (ImGui::Checkbox(TR("A move that looks better than all is checked at once, 6 plies further"), &alarm))
                p.shape.false_alarm_plies = alarm ? 6 : 0;
            ImGui::TreePop();
        }
    }
    // The seeds, the engines and the cores in a column of their own when the page is wide enough (M16, board 2).
    if (two_columns) ImGui::TableNextColumn();
    ImGui::TextUnformatted(TR("What the tree knows from the start"));
    ImGui::Checkbox(TR("Lichess's evaluations kept offline: where to dig, never a value"), &p.seeds.lichess_offline);
    ImGui::Checkbox(TR("Your databases: the moves played, the strongest players' first"), &p.seeds.databases);
    ImGui::Checkbox(TR("The tablebases: a line reaching their pieces takes their exact result"), &p.seeds.tables);
    ImGui::Checkbox(TR("The moves people play, Lichess's explorer"), &p.seeds.explorer);
    tip(
        TR("The games of Lichess's players rated 2000 and more; its explorer asks for a linked account. Each answer "
           "is kept on the disk: a position is asked once."));
    ImGui::Indent(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("%s", TR("Online, one request at a time: the replies your opponents will really play come "
                                 "first."));
    ImGui::PopTextWrapPos();
    if (const auto* account = app_.lichessAccount(); p.seeds.explorer && (!account || account->token.empty()))
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           TR("Link your Lichess account on the Lichess page first."));
    ImGui::Unindent(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::Checkbox(TR("The repertoire's moves"), &p.seeds.repertoire);
    if (p.seeds.repertoire) {
        auto& shelf = app_.repertoires();
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(200));
        if (ImGui::BeginCombo("##repertoire", p.repertoire.empty() ? TR("none") : p.repertoire.c_str())) {
            if (ImGui::Selectable(TR("none"), p.repertoire.empty())) p.repertoire.clear();
            for (const auto& e : shelf.entries()) {
                if (ImGui::Selectable(e.name.c_str(), p.repertoire == e.name)) {
                    p.repertoire = e.name;
                    p.shape.preferred =
                        e.side == chess::Color::WHITE ? study::PreferredSide::White : study::PreferredSide::Black;
                }
            }
            ImGui::EndCombo();
        }
    }
    ImGui::TextUnformatted(TR("Engines"));
    for (std::size_t i = 0; i < p.engines.size(); ++i) {
        auto& e = p.engines[i];
        const ui::Id id(static_cast<int>(i));
        ImGui::SetNextItemWidth(px(220));
        if (ImGui::BeginCombo("##engine", e.name.c_str())) {
            for (const auto& entry : app_.engines())
                if (ImGui::Selectable(entry.name.c_str(), entry.name == e.name)) e.name = entry.name;
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(90));
        ImGui::InputInt(TR("copies"), &e.copies);
        e.copies = std::clamp(e.copies, 1, 256);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(90));
        ImGui::InputInt(TR("threads each"), &e.threads);
        e.threads = std::clamp(e.threads, 1, 256);
        ui::sameLineOrWrap(TR("Remove"));
        if (ImGui::SmallButton(TR("Remove"))) {
            p.engines.erase(p.engines.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    if (ImGui::SmallButton(TR("+ an engine, here or of a machine")) && !app_.engines().empty())
        p.engines.push_back(ProjectEngine{app_.engines().front().name, 1, 1, 64});
    ImGui::SetNextItemWidth(px(260));
    ImGui::SliderInt(TR("Share of the cores"), &p.share, 5, 100, "%d %%");
    tip(TR(
        "Shared with your other running projects; a tournament that starts comes first, the project goes on after."));
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("%s", p.seeds.explorer
                                  ? TR("What leaves the machine: the tree's positions, asked of Lichess's explorer one "
                                       "at a time with your account's token, then kept on the disk.")
                                  : TR("What leaves the machine: nothing. Everything is computed here and on your "
                                       "machines."));
    ImGui::PopTextWrapPos();
    if (two_columns) ImGui::EndTable();
    if (!s.error.empty()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", s.error.c_str());
    ImGui::Separator();
    const bool go = ui::primaryButton(s.editing ? TR("Save · Enter") : TR("Start · Enter")) ||
                    (ImGui::IsKeyPressed(ImGuiKey_Enter) && !ImGui::GetIO().WantTextInput);
    ImGui::SameLine();
    if (ImGui::Button(TR("Cancel · Escape")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        sheet_.reset();
        return;
    }
    if (!go) return;
    p.name = s.name;
    if (p.name.empty()) p.name = TR("A project");
    const double widths[] = {0.03, 0.06, 0.12};
    if (p.preset == ProjectPreset::Custom) p.shape.width = widths[std::clamp(s.width, 0, 2)];
    p.shape.thematic.clear();
    std::stringstream thematic(s.thematic);
    for (std::string t; std::getline(thematic, t, ',');) {
        t.erase(0, t.find_first_not_of(' '));
        t.erase(t.find_last_not_of(' ') + 1);
        if (!t.empty()) p.shape.thematic.push_back(t);
    }
    if (s.from == 1) {
        p.positions_only = true;
        p.positions.clear();
        std::stringstream lines(s.positions_text);
        for (std::string line; std::getline(lines, line);) {
            // An EPD line's four fields, or a FEN's six.
            std::stringstream words(line);
            std::vector<std::string> w;
            for (std::string x; words >> x && w.size() < 6;) w.push_back(x);
            if (w.size() < 4) continue;
            std::string fen = w[0] + " " + w[1] + " " + w[2] + " " + w[3];
            fen += (w.size() == 6 && std::all_of(w[4].begin(), w[4].end(), ::isdigit)) ? " " + w[4] + " " + w[5]
                                                                                       : std::string(" 0 1");
            try {
                chess::Board b(fen);
                p.positions.push_back(fen);
            } catch (...) {
            }
        }
        if (p.positions.empty()) {
            s.error = TR("No position could be read: one FEN or EPD record a line.");
            return;
        }
    }
    if (p.engines.empty()) {
        s.error = TR("A project needs an engine: add one from the library.");
        return;
    }
    if (s.editing) {
        projects_->update(p);
    } else {
        p.running = true;
        chosen_   = projects_->create(p);
        path_.clear();
        played_.clear();
        root_ = 0;
        row_  = 0;
    }
    sheet_.reset();
}

void AnalysisProjectsPage::drawHome() {
    for (const auto& p : projects_->projects()) {
        if (!p.running) continue;
        const ui::Id id(p.id.c_str());
        ui::inlineIcon(ui::Icon::Tree, ui::ACCENT);
        ImGui::SameLine();
        const auto v = projects_->view(p.id, 0, {});
        ImGui::TextUnformatted(
            trf("{} · {}", p.name, trn("{} position", "{} positions", v.positions, v.positions)).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Open"))) {
            chosen_ = p.id;
            app_.toAnalysisPage();
        }
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Pause"))) projects_->setRunning(p.id, false);
    }
}

void AnalysisProjectsPage::addCommands(const PaletteAdd& add, const std::string& where) {
    add(TR("Analysis projects"), where, [this] { app_.toAnalysisPage(); });
    add(TR("Analysis projects: a new project"), where, [this] {
        openSheet(std::nullopt);
        app_.toAnalysisPage();
    });
    add(TR("Analyse this position in depth"), where, [this] {
        const auto shown = app_.shownGame();
        if (study::lichessVariant(shown.variant)) {  // a project is chess's (#215)
            app_.toast(variantOffText(shown.variant, VariantOff::Analysis));
            return;
        }
        std::vector<chess::Move> moves;
        for (int i = 0; i < shown.ply && i < static_cast<int>(shown.game.moves.size()); ++i)
            moves.push_back(shown.game.moves[static_cast<std::size_t>(i)].move);
        newProjectFrom(shown.game.start_fen, moves);
    });
    if (projects_->anyRunning())
        add(TR("Analysis projects: pause them all"), where, [this] {
            for (const auto& p : projects_->projects())
                if (p.running) projects_->setRunning(p.id, false);
        });
    if (const auto p = projects_->project(chosen_))
        add(TR("Analysis projects: the best line on the Board"), "F4", [this, id = p->id] {
            if (const auto q = projects_->project(id)) toNotation(*q);
        });
}

void AnalysisProjectsPage::addFocusWords(FocusWords& words, const std::string& w) {
    words.on({"analysis-projects", "analysis-projects=*"}, [this, w] {
        // analysis-projects[=new|N[,MOVES]]: the page; "new" its sheet open; N its Nth project shown (from 1), at the
        // position its UCI moves after the comma reach from its root.
        app_.toAnalysisPage();
        const auto eq = w.find('=');
        if (eq == std::string::npos) return;
        const auto value = w.substr(eq + 1);
        if (value == "new") {
            openSheet(std::nullopt);
            return;
        }
        const auto all = projects_->projects();
        const int n    = std::atoi(value.c_str());
        if (n < 1 || n > static_cast<int>(all.size())) return;
        const auto& p = all[static_cast<std::size_t>(n - 1)];
        chosen_       = p.id;
        root_         = 0;
        path_.clear();
        played_.clear();
        row_             = 0;
        const auto roots = projectRoots(p);
        if (const auto comma = value.find(','); comma != std::string::npos && !roots.empty()) {
            chess::Board b = roots[0];
            std::stringstream moves(value.substr(comma + 1));
            for (std::string m; std::getline(moves, m, ',');) {
                try {
                    const auto move = chess::uci::uciToMove(b, m);
                    path_.push_back(move);
                    b.makeMove(move);
                } catch (...) {
                    break;
                }
            }
        }
    });
}

std::optional<AnalysisProjectsPage::Kept> AnalysisProjectsPage::kept(const chess::Board& board) const {
    const auto* store = projects_->store();
    if (!store) return std::nullopt;
    auto held        = store->lock();
    const auto* node = store->find(study::analysisKey(board));
    if (!node) return std::nullopt;
    const auto* s = node->best();
    if (!s || s->engine == study::EXACT_ENGINE) return std::nullopt;
    Kept k;
    k.engine       = store->engineNameLocked(s->engine);
    k.cp           = s->cp;
    k.mate         = s->mate;
    k.depth        = s->depth;
    k.at           = s->at;
    k.score        = study::expectedScore(*s);
    chess::Board b = board;
    for (const auto code : s->pv) {
        const chess::Move m(code);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, b);
        if (std::find(legal.begin(), legal.end(), m) == legal.end()) break;
        k.line.push_back(m);
        b.makeMove(m);
    }
    return k;
}

bool AnalysisProjectsPage::knows(const chess::Board& board) const {
    const auto* store = projects_->store();
    if (!store) return false;
    auto held        = store->lock();
    const auto* node = store->find(study::analysisKey(board));
    return node && (node->best() || !node->edges.empty());
}

std::optional<int> AnalysisProjectsPage::keptMove(const chess::Board& board, chess::Move move) const {
    const auto* store = projects_->store();
    if (!store) return std::nullopt;
    auto held        = store->lock();
    const auto* node = store->find(study::analysisKey(board));
    if (!node) return std::nullopt;
    const auto* e = node->edge(move.move());
    if (!e) return std::nullopt;
    if (const auto* child = store->find(e->child); child && child->best()) return -child->best()->cp;
    if (const auto* s = node->best(); s && !s->pv.empty() && s->pv.front() == move.move()) return s->cp;
    if (e->search) return e->search->cp;
    return std::nullopt;
}

void AnalysisProjectsPage::keep(const chess::Board& board, const std::string& engine, const AnalysisLine& line) {
    auto* store = projects_->store();
    if (!store || app_.scripted() || line.depth < KEPT_DEPTH || !line.score || line.pv.empty() || line.lowerbound ||
        line.upperbound)
        return;
    // Once per position and depth: the Board's lines come every frame.
    const auto key = study::analysisKey(board) ^ static_cast<uint64_t>(line.depth);
    auto& last     = kept_last_[engine];
    if (key == last) return;
    last = key;
    study::EngineSearch s;
    s.engine   = store->engineId(engine);
    s.depth    = static_cast<uint16_t>(std::clamp<int64_t>(line.depth, 0, 250));
    s.seldepth = static_cast<uint16_t>(std::clamp<int64_t>(line.seldepth, 0, 1000));
    if (line.score->type == fastchess::ScoreType::MATE)
        s.mate = static_cast<int16_t>(line.score->value);
    else
        s.cp = static_cast<int32_t>(std::clamp<int64_t>(line.score->value, -30000, 30000));
    if (line.wdl)
        for (int i = 0; i < 3; ++i)
            s.wdl[static_cast<std::size_t>(i)] =
                static_cast<uint16_t>(std::clamp<int64_t>((*line.wdl)[static_cast<std::size_t>(i)], 0, 1000));
    s.millis       = static_cast<uint32_t>(std::max<int64_t>(0, line.time_ms));
    s.nodes        = line.nodes;
    s.at           = nowSeconds();
    chess::Board b = board;
    for (const auto& text : line.pv) {
        if (s.pv.size() >= study::PV_KEPT) break;
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, b);
        const auto m = chess::uci::uciToMove(b, text);
        if (std::find(legal.begin(), legal.end(), m) == legal.end()) break;
        s.pv.push_back(m.move());
        b.makeMove(m);
    }
    if (s.pv.empty()) return;
    (void)store->addSearch(board, s);
}

}  // namespace fcg
