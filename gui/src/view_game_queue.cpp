// A queue of games left to the engines for a night (#199, mockup M22, board 3), one more kind of analysis project:
// started from the list (its chosen games, else its filter) or from the Board; each game reviewed as Alt+G reviews it
// (the review's passes in nodes, on one thread each, from an empty hash), a few games at once by the cores, kept in
// the profile; paused while the Board's analysis runs, a tournament keeping its cores first, and during a live game;
// when asked, each game's evaluations and annotation written into its database, after a version of it.

#include <algorithm>
#include <ctime>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <commentary/annotate.hpp>
#include <study/imported_game.hpp>
#include <study/pgn_reader.hpp>

#include "analysis_projects_page.hpp"
#include "app.hpp"
#include "board_text.hpp"
#include "engine_oracle.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "review_bridge.hpp"
#include "review_stats.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::string titleOf(const ReplayGame& game) {
    const auto name = [&](const char* key, const char* none) {
        auto n = game.header(key);
        return n.empty() || n == "?" ? std::string(none) : n;
    };
    return name("White", TR("White")) + " – " + name("Black", TR("Black"));
}

QueueGame queued(const ReplayGame& game) {
    QueueGame g;
    g.title  = titleOf(game);
    g.result = game.result;
    g.plies  = static_cast<int>(game.moves.size());
    return g;
}

const char* budgetLabel(int budget) {
    switch (budget) {
        case 0:
            return "320 000";
        case 1:
            return "1.28 M";
        case 2:
            return "5.12 M";
        default:
            return "20.5 M";
    }
}

}  // namespace

GameQueues& App::gameQueues() {
    if (!game_queues_) game_queues_ = std::make_unique<GameQueues>(storage_.root() / "analysis-queues");
    return *game_queues_;
}

std::pair<int, int> App::queueCores() const {
    const int processes = reviewProcesses(std::max(1, board_.settings.analysis.threads), topology_.physical,
                                          topology_.logical, tournamentCores());
    const int free      = std::max(1, (topology_.logical - tournamentCores()) / 2);
    return {std::clamp(free / std::max(1, processes), 1, 4), processes};
}

void App::queueGames(std::string name, std::vector<QueueGame> games) {
    if (games.empty()) return;
    GameQueue q;
    q.name        = std::move(name);
    q.running     = false;  // its sheet first: the time per position, what it writes; Start
    q.games       = std::move(games);
    const auto id = gameQueues().add(std::move(q), static_cast<int64_t>(std::time(nullptr)));
    analysis_projects_->show(id);
    page_ = Page::Analysis;
    followPage();
}

void App::queueListGames() {
    if (!db_view_ || !db_view_->snapshot || db_selected_ < 0) return;
    const auto& entry = shelf().entries()[static_cast<std::size_t>(db_selected_)];
    std::vector<study::GameId> ids;
    if (!db_chosen_.empty() && db_chosen_of_ == entry.folder) {
        for (const auto id : db_view_->ids)
            if (std::binary_search(db_chosen_.begin(), db_chosen_.end(), id)) ids.push_back(id);
    }
    if (ids.empty()) ids = db_view_->ids;
    constexpr std::size_t MOST = 5000;
    if (ids.size() > MOST) {
        boardToast(trf("A queue takes {} games at most: choose fewer, or filter the list.", MOST));
        return;
    }
    std::vector<QueueGame> games;
    for (const auto id : ids) {
        std::string error;
        const auto stored = db_view_->snapshot->game(id);
        if (study::lichessVariant(stored.variant)) continue;  // the engines analyse chess's games (#215)
        const auto game = readPgnGame(study::importedPgn(stored), error);
        if (!game || game->moves.empty()) continue;
        auto g   = queued(*game);
        g.folder = entry.folder.string();
        g.id     = id;
        games.push_back(std::move(g));
    }
    const auto count = games.size();
    queueGames(entry.name + " · " + trn("{} game", "{} games", count, count), std::move(games));
}

void App::queueBoardGame() {
    const auto& main = board_.tree.main;
    if (main.moves.empty() || variantRefuses(VariantOff::Analysis)) return;  // a variant's game (#215)
    auto g = queued(main);
    g.pgn  = gamePgn(board_.tree, board_.chess960);
    // The last queue that is not done takes it; else a new one.
    for (auto it = gameQueues().all().rbegin(); it != gameQueues().all().rend(); ++it) {
        if (!nextQueueGame(*it) && queueCounts(*it).running == 0) continue;
        auto* q = gameQueues().find(it->id);
        q->games.push_back(std::move(g));
        gameQueues().save(*q);
        boardToast(trf("Added to the queue “{}”", q->name));
        return;
    }
    queueGames(TR("The Board's games"), {std::move(g)});
}

std::vector<GameQueueEntry> App::gameQueueEntries() {
    std::vector<GameQueueEntry> out;
    for (const auto& q : gameQueues().all()) {
        const auto c = queueCounts(q);
        std::string sub =
            trf("games · {} of {} done", c.done, static_cast<int>(q.games.size())) + " · " +
            (q.running ? (nextQueueGame(q) || c.running > 0 ? std::string(TR("running")) : std::string(TR("done")))
                       : std::string(TR("paused")));
        out.push_back({q.id, q.name, std::move(sub), q.running && (nextQueueGame(q) || c.running > 0)});
    }
    return out;
}

void App::pollGameQueues() {
    if (!game_queues_ && !std::filesystem::exists(storage_.root() / "analysis-queues")) return;
    auto& queues   = gameQueues();
    const auto dir = storage_.root() / "analyses";
    // Fair play (#48): nothing during a live game; the Board's analysis has the machine first.
    const bool hold = liveGameOn() || aidsLocked();
    const bool wait = board_.analysing || board_.reviewing();
    // The games under way: their passes kept as they end, the game done once its last pass is.
    for (auto& r : queue_runs_) {
        r.runner->setPaused(wait);
        (void)r.runner->state(r.state, r.version);
    }
    for (auto it = queue_runs_.begin(); it != queue_runs_.end();) {
        auto* q   = queues.find(it->queue);
        auto* own = [&]() -> QueueGame* {
            if (!q) return nullptr;
            for (auto& g : q->games)
                if (g.folder == it->folder && g.id == it->id && g.pgn == it->pgn) return &g;
            return nullptr;
        }();
        const bool gone = !q || !own || own->state != QueueGame::State::Running || !q->running || hold;
        if (it->state.settled.passes > 0) (void)saveReview(dir, it->game, it->state.settled);
        if (!gone && it->state.running) {
            ++it;
            continue;
        }
        if (!gone) {
            if (!it->state.error.empty()) {
                own->state = QueueGame::State::Failed;
                own->error = it->state.error;
            } else {
                own->state     = QueueGame::State::Done;
                const auto& rv = it->state.settled;
                const auto stats =
                    gameStats(it->game, false, rv, reviewMoves(it->game, false, rv), gamePhases(it->game, false));
                own->white = stats[0].accuracy;
                own->black = stats[1].accuracy;
            }
            queues.save(*q);
        } else if (own && own->state == QueueGame::State::Running) {
            own->state = QueueGame::State::Waiting;  // paused or stopped: again later, from its passes kept
            queues.save(*q);
        }
        it->runner->stop();
        it = queue_runs_.erase(it);
    }
    if (hold) return;
    // Its next games, as many at once as the cores allow.
    const auto [at_once, processes] = queueCores();
    const auto* engine              = analysisEngine();
    for (const auto& view : queues.all()) {
        auto* q = queues.find(view.id);
        if (!q->running) continue;
        if (q->write && !wait) writeQueueGames(*q);
        while (static_cast<int>(queue_runs_.size()) < at_once) {
            const auto next = nextQueueGame(*q);
            if (!next || !engine) break;
            auto& g = q->games[*next];
            // The game: from its database, or as the queue holds it.
            std::optional<ReplayGame> game;
            std::string error;
            if (!g.pgn.empty()) {
                game = readPgnGame(g.pgn, error);
            } else {
                const auto& entries = shelf().entries();
                for (std::size_t i = 0; i < entries.size(); ++i) {
                    if (entries[i].folder.string() != g.folder) continue;
                    if (const auto db = shelf().open(i))
                        if (const auto snap = db->snapshot(); snap && g.id < snap->games())
                            game = readPgnGame(study::importedPgn(snap->game(g.id)), error);
                }
                if (!game && error.empty()) error = TR("its database is no longer on the Databases page");
            }
            if (!game || game->moves.empty()) {
                g.state = QueueGame::State::Failed;
                g.error = error.empty() ? std::string(TR("no move")) : error;
                queues.save(*q);
                continue;
            }
            ReviewRunner::Setup setup;
            setup.engine       = *engine;
            setup.settings     = board_.settings.analysis;
            setup.game         = *game;
            setup.ceiling_ms   = queueCeiling(q->budget);
            setup.known        = reviewKnown();
            setup.reproducible = true;
            setup.processes    = processes;
            setup.second_line  = secondLines(*game, false);
            // Resumed after the passes kept the same way.
            for (const auto& r : loadReviews(dir, *game))
                if (r.engine == engine->name && r.passes > 0 && r.complete(game->moves.size()) &&
                    r.nodes == passNodes(r.passes - 1) && r.passes < reviewPasses(setup.ceiling_ms))
                    setup.resume = r;
            QueueRun run;
            run.queue  = q->id;
            run.folder = g.folder;
            run.pgn    = g.pgn;
            run.id     = g.id;
            run.game   = *game;
            run.runner = std::make_unique<ReviewRunner>();
            run.runner->start(std::move(setup));
            (void)run.runner->state(run.state, run.version);
            g.state = QueueGame::State::Running;
            queues.save(*q);
            queue_runs_.push_back(std::move(run));
        }
    }
}

void App::writeQueueGames(GameQueue& q) {
    if (!db_edit_job_.idle()) return;
    // The games reviewed and not written yet, of one database at a time.
    std::string folder;
    std::vector<study::GameId> ids;
    for (const auto& g : q.games)
        if (g.state == QueueGame::State::Done && !g.written && !g.folder.empty() &&
            (folder.empty() || g.folder == folder)) {
            folder = g.folder;
            ids.push_back(g.id);
        }
    if (ids.empty()) return;
    const auto& entries = shelf().entries();
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (entries[i].folder.string() == folder) index = i;
    if (!index) return;
    // A version of the database before the first game written (Databases › Versions gives it back).
    if (!q.versioned) {
        (void)shelf().makeVersion(*index, "analysis", q.name);
        q.versioned = true;
    }
    for (auto& g : q.games)
        if (g.folder == folder && std::find(ids.begin(), ids.end(), g.id) != ids.end()) g.written = true;
    gameQueues().save(q);
    loadBoardSettings();
    auto options  = annotateOptions(board_.settings.annotate);
    options.evals = true;  // the evaluations are what the queue writes first
    std::shared_ptr<EngineOracle> oracle;
    if (const auto* engine = analysisEngine(); engine && options.refutations)
        oracle = std::make_shared<EngineOracle>(*engine);
    else
        options.refutations = false;
    const auto dir = storage_.root() / "analyses";
    startListEdit(
        *index, ids,
        [dir, options, oracle](study::GameId, study::ImportedGame& game) mutable {
            if (study::lichessVariant(game.variant)) return false;  // never a variant's game, read as chess (#215)
            auto read = study::readPgnGame(study::importedPgn(game));
            if (!read.tree || read.tree->main.moves.empty()) return false;
            auto tree         = *read.tree;
            const auto review = loadReview(dir, tree.main);
            if (!review || !review->complete(tree.main.moves.size())) return false;
            const auto commentary = commentaryReview(tree.main, false, *review);
            if (!commentary || !commentary->report.complete) return false;
            options.oracle = oracle.get();
            (void)commentary::annotate(tree, commentary->line, commentary->report, commentary->analyses, options);
            return study::readImportedGame(gamePgn(tree, false), game);
        },
        trf("The analysis of “{}” written into its games", q.name));
}

void App::drawGameQueue(const std::string& id) {
    auto& queues = gameQueues();
    auto* q      = queues.find(id);
    if (!q) return;
    const ui::TopicRegion topic(guide::topics::GameQueue);
    const auto c                    = queueCounts(*q);
    const auto [at_once, processes] = queueCores();
    const int total                 = static_cast<int>(q->games.size());
    bool changed                    = false;
    // Its head: its name, how far it is, Pause or Start.
    {
        const ui::Card card("##queue_head");
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(q->name.c_str());
        ImGui::PopFont();
        std::string done = trf("{} of {} done", c.done, total);
        if (c.skipped > 0) done += " · " + trn("{} skipped", "{} skipped", c.skipped, c.skipped);
        if (c.failed > 0) done += " · " + trn("{} failed", "{} failed", c.failed, c.failed);
        if (c.running > 0) done += " · " + trn("{} under way", "{} under way", c.running, c.running);
        ImGui::TextUnformatted(done.c_str());
        ImGui::SameLine();
        const double left = queueSecondsLeft(*q, at_once, processes);
        if (!nextQueueGame(*q) && c.running == 0)
            ImGui::TextDisabled("%s", TR("· all done"));
        else if (q->running)
            ImGui::TextDisabled(
                "%s",
                trf("· about {} left · {} nodes a position", ui::formatDuration(left), budgetLabel(q->budget)).c_str());
        else
            ImGui::TextDisabled("%s", TR("· paused: the engines are stopped, nothing is lost"));
        ImGui::ProgressBar(total > 0 ? static_cast<float>(c.done + c.skipped + c.failed) / total : 0.0f,
                           ImVec2(-1, px(6)), "");
        const char* toggle =
            q->running ? TR("Pause") : (c.done == 0 && c.running == 0 ? TR("Start · Enter") : TR("Resume"));
        if (ui::primaryButton(toggle) ||
            (!q->running && ImGui::IsKeyPressed(ImGuiKey_Enter, false) && !ImGui::GetIO().WantTextInput)) {
            q->running = !q->running;
            changed    = true;
        }
        ImGui::SameLine();
        if (ImGui::Button(TR("Delete the queue"))) {
            queues.remove(id);
            return;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The queue goes; the reviews it made stay with their games."));
    }
    // Its games.
    {
        const ui::Card card("##queue_games");
        if (ImGui::BeginTable("##queue_table", 6,
                              ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp,
                              ImVec2(0, std::min(14, total + 1) * ImGui::GetFrameHeightWithSpacing() + px(8)))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(TR("No."), ImGuiTableColumnFlags_WidthFixed, px(40));
            ImGui::TableSetupColumn(TR("Game"), ImGuiTableColumnFlags_WidthStretch, 3.0f);
            ImGui::TableSetupColumn(TR("Res."), ImGuiTableColumnFlags_WidthFixed, px(44));
            ImGui::TableSetupColumn(TR("Moves"), ImGuiTableColumnFlags_WidthFixed, px(52));
            ImGui::TableSetupColumn(TR("State"), ImGuiTableColumnFlags_WidthStretch, 2.0f);
            ImGui::TableSetupColumn(TR("Accuracy"), ImGuiTableColumnFlags_WidthStretch, 1.6f);
            ImGui::TableHeadersRow();
            std::optional<std::size_t> skip, restart, open;
            for (std::size_t i = 0; i < q->games.size(); ++i) {
                const auto& g = q->games[i];
                const ui::Id row(static_cast<int>(i));
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%d", static_cast<int>(i + 1));
                ImGui::TableNextColumn();
                if (ImGui::Selectable(g.title.c_str(), false, ImGuiSelectableFlags_AllowDoubleClick) &&
                    ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    open = i;
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", TR("A double click opens it on the Board, with its review."));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(g.result.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(std::to_string((g.plies + 1) / 2).c_str());
                ImGui::TableNextColumn();
                switch (g.state) {
                    case QueueGame::State::Waiting:
                        ImGui::TextDisabled("%s", TR("waiting"));
                        break;
                    case QueueGame::State::Running: {
                        std::string said = TR("under way");
                        for (const auto& r : queue_runs_)
                            if (r.queue == q->id && r.folder == g.folder && r.id == g.id && r.pgn == g.pgn) {
                                const auto n = std::count(r.state.done.begin(), r.state.done.end(), true);
                                said = trf("pass {}, {} %", r.state.pass + 1,
                                           r.state.done.empty() ? 0 : static_cast<int>(100 * n / r.state.done.size()));
                            }
                        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", said.c_str());
                        ImGui::SameLine();
                        if (ImGui::SmallButton(TR("Skip"))) skip = i;
                        break;
                    }
                    case QueueGame::State::Done:
                        ImGui::TextDisabled("%s", g.written ? TR("reviewed, written") : TR("reviewed"));
                        break;
                    case QueueGame::State::Skipped:
                    case QueueGame::State::Failed:
                        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                           g.state == QueueGame::State::Skipped ? TR("skipped") : TR("failed"));
                        if (!g.error.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", g.error.c_str());
                        ImGui::SameLine();
                        if (ImGui::SmallButton(TR("Restart"))) restart = i;
                        break;
                }
                ImGui::TableNextColumn();
                if (g.white || g.black)
                    ImGui::TextUnformatted(fmt::format("{} · {}", g.white ? fmt::format("{:.0f}", *g.white) : "–",
                                                       g.black ? fmt::format("{:.0f}", *g.black) : "–")
                                               .c_str());
            }
            ImGui::EndTable();
            if (skip) {
                skipQueueGame(*q, *skip);
                changed = true;
            }
            if (restart) {
                restartQueueGame(*q, *restart);
                changed = true;
            }
            if (open) {
                const auto& g = q->games[*open];
                if (!g.pgn.empty()) {
                    readOnBoard(g.pgn, g.title);
                } else {
                    const auto& entries = shelf().entries();
                    for (std::size_t i = 0; i < entries.size(); ++i) {
                        if (entries[i].folder.string() != g.folder) continue;
                        if (const auto db = shelf().open(i))
                            if (const auto snap = db->snapshot(); snap && g.id < snap->games()) {
                                readOnBoard(study::importedPgn(snap->game(g.id)), g.title);
                                BoardOrigin origin;
                                origin.folder = entries[i].folder;
                                origin.name   = entries[i].name;
                                origin.id     = g.id;
                                board_origin_ = std::move(origin);
                            }
                    }
                }
                page_           = Page::Board;
                board_.open_tab = 3;  // its review
                followPage();
            }
        }
        ImGui::TextDisabled("%s",
                            TR("A skipped game stays in the list; Restart puts it at the head. Each pass done is "
                               "written to the disk: a power cut loses nothing, the queue goes on where it was."));
    }
    // Its time, its cores, what it writes.
    {
        const ui::Card card("##queue_sheet");
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted(TR("A position, at the last pass"));
        for (int b = 0; b < QUEUE_BUDGETS; ++b) {
            GameQueue copy = *q;
            copy.budget    = b;
            for (auto& g : copy.games)
                if (g.state != QueueGame::State::Done) g.state = QueueGame::State::Waiting;
            const auto label = fmt::format("{} · {}###budget{}", budgetLabel(b),
                                           ui::formatDuration(queueSecondsLeft(copy, at_once, processes)), b);
            if (b > 0) ImGui::SameLine();
            if (ImGui::RadioButton(label.c_str(), q->budget == b)) {
                q->budget = b;
                changed   = true;
            }
        }
        ImGui::TextDisabled("%s",
                            trf("The review's passes, as the Board's (20,000 nodes, then four times more at each), "
                                "on one thread, from an empty hash: a game's review is the same as by hand. {}, "
                                "the analysis's first engine.",
                                analysisEngine() ? analysisEngine()->name : std::string(TR("No engine yet")))
                                .c_str());
        ImGui::TextDisabled("%s", trf("{} games at once, {} engine processes each. A tournament that starts goes "
                                      "first; the Board's analysis (Alt+A) too, the queue goes on after.",
                                      at_once, processes)
                                      .c_str());
        ImGui::Spacing();
        ImGui::TextUnformatted(TR("What it writes"));
        bool always = true;
        ImGui::BeginDisabled();
        ImGui::Checkbox(TR("Each game's review, kept with it in the profile: opening the game shows it at once"),
                        &always);
        ImGui::EndDisabled();
        const bool any_db =
            std::any_of(q->games.begin(), q->games.end(), [](const QueueGame& g) { return !g.folder.empty(); });
        ImGui::BeginDisabled(!any_db);
        if (ImGui::Checkbox(TR("In the database's games: the evaluations ([%eval]) and the annotation, with your "
                               "settings of “Annotate the game”"),
                            &q->write))
            changed = true;
        ImGui::EndDisabled();
        if (q->write) {
            ImGui::TextWrapped("%s", TR("A version of the database is taken before the first game written (Databases "
                                        "› Versions gives it back). What an annotator wrote stays: a move they judged "
                                        "keeps its symbol."));
            ImGui::TextDisabled("%s", trf("Annotation: {}", annotateSummary(board_.settings.annotate)).c_str());
            const auto first = std::find_if(q->games.begin(), q->games.end(),
                                            [](const QueueGame& g) { return g.state == QueueGame::State::Done; });
            ImGui::BeginDisabled(first == q->games.end());
            if (ImGui::Button(TR("Preview: the first game done, annotated"))) {
                // The game read, annotated as it would be written (the tempting moves aside: the engine weighs them
                // when it writes), on the Board in a game of its own.
                std::string pgn = first->pgn;
                if (pgn.empty()) {
                    const auto& entries = shelf().entries();
                    for (std::size_t i = 0; i < entries.size(); ++i)
                        if (entries[i].folder.string() == first->folder)
                            if (const auto db = shelf().open(i))
                                if (const auto snap = db->snapshot(); snap && first->id < snap->games())
                                    pgn = study::importedPgn(snap->game(first->id));
                }
                auto read = study::readPgnGame(pgn);
                if (read.tree) {
                    auto tree = *read.tree;
                    if (const auto review = loadReview(storage_.root() / "analyses", tree.main))
                        if (const auto cr = commentaryReview(tree.main, false, *review); cr && cr->report.complete) {
                            auto options        = annotateOptions(board_.settings.annotate);
                            options.evals       = true;
                            options.refutations = false;
                            (void)commentary::annotate(tree, cr->line, cr->report, cr->analyses, options);
                        }
                    readOnBoard(gamePgn(tree, false), trf("Preview: {}", first->title));
                    page_ = Page::Board;
                    followPage();
                }
            }
            ImGui::EndDisabled();
        }
        ImGui::TextDisabled("%s",
                            TR("Nothing leaves the machine. The queue shows in “In progress” on the Home page too."));
        ImGui::PopTextWrapPos();
    }
    if (changed) queues.save(*q);
}

}  // namespace fcg
