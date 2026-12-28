// In your lines (#178, mockup M23, board 5; study/repertoire_games.hpp, repertoire_watch.hpp): the Openings page's
// fourth tab, for the active repertoire. The games arrived since the user's last visit that passed through its lines
// (an import, the user's Lichess games, a followed round kept in "Broadcasts"), by the line they leave it in, with
// where they leave it: an opponent's move without an answer (a gap, in orange), a prepared one the game's player
// answered otherwise, or the end of the lines. The followed rounds' games as they are played: the Live source. Measured
// in the background, whenever a database grew and no import runs, and while the tab shows; nothing asked of the
// network. A click on a line opens its games in the list; on where they leave it, the position on the Board with the
// Tree.
//
// A position followed: the Board's Tree tab's bell, Ctrl+K "Follow this position", or every position of a repertoire.
// When a game of a followed round reaches it (or leaves a repertoire followed whole), a notice at the window's corner
// says so, with "See it", and the mosaic marks the game; during one of the user's live games on Lichess the notices
// wait, and one about the position of a game of theirs in progress is dropped (fair play, R17).

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/background.hpp>
#include <study/repertoire_games.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_playing.hpp"
#include "pgn_store.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

ImVec4 colour(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

// The Live source's games in a group: told apart from the databases' by their source.
constexpr uint32_t LIVE = UINT32_MAX;

// The moves of `line` from `from`, numbered as one reads them, in the interface's piece letters.
std::string movesText(const std::vector<std::string>& line, std::size_t from) {
    std::string out;
    for (std::size_t i = from; i < line.size(); ++i) {
        if (!out.empty()) out += ' ';
        const auto number = std::to_string(i / 2 + 1);
        if (i % 2 == 0)
            out += number + "." + localSan(line[i]);
        else if (i == from)
            out += number + "…" + localSan(line[i]);
        else
            out += localSan(line[i]);
    }
    return out;
}

std::string moveText(std::size_t ply, const std::string& san) {
    return std::to_string(ply / 2 + 1) + (ply % 2 == 0 ? "." : "…") + localSan(san);
}

// Where the games of a line leave it, as its column says it: "4.Nf3 · 297 · a gap".
std::string exitText(const study::LineExit& e) {
    using study::Leaves;
    if (e.leaves == Leaves::Ended) return TR("— in your lines to its last move");
    if (e.leaves == Leaves::LineEnd || (e.leaves != Leaves::Gap && e.line.empty()))
        return TR("— in your lines to the end");
    // A gap's move is played after the line; the others' is its last.
    const auto move  = moveText(e.leaves == Leaves::Gap ? e.line.size() : e.line.size() - 1, e.san);
    const auto games = ui::exactCount(e.games);
    if (e.leaves == Leaves::Other) return trf("{} · {} · prepared", move, games);
    return trf("{} · {} · a gap", move, games);
}

std::string exitTip(const study::LineExit& e, chess::Color side) {
    using study::Leaves;
    const auto move = e.leaves == Leaves::Gap ? moveText(e.line.size(), e.san)
                      : e.line.empty()        ? std::string()
                                              : moveText(e.line.size() - 1, e.san);
    const auto games =
        trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(e.games, 1000000000)), ui::exactCount(e.games));
    switch (e.leaves) {
        case Leaves::Gap:
            return trf("{}: {}, and no answer of yours there: a gap.", move, games);
        case Leaves::Missing:
            return trf("{}: {}; your line ends on it, without your move: a gap.", move, games);
        case Leaves::Other:
            return trf("{}: {}; your answer is ready, and {} played another move.", move, games,
                       side == chess::Color::WHITE ? TR("White") : TR("Black"));
        case Leaves::LineEnd:
            return trf("{} to the end of your line, then on beyond your preparation.", games);
        case Leaves::Ended:
            break;
    }
    return trf("{} in your lines to their last move (a live game: so far).", games);
}

// A followed round's name for a sentence: "Round 4".
std::string roundName(const std::string& round, const std::string& fallback) {
    return round.empty() ? fallback : trf("Round {}", round);
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The measure

void App::startLinesMeasure(bool visit) {
    if (!shelf_ && !visit) return;  // no database opened yet: nothing came
    auto& r = repertoires();
    if (r.active() < 0) return;
    auto& s = shelf();
    if (s.import() || lichess_sync_) return;  // an import under way: measured at its end
    const auto index = static_cast<std::size_t>(r.active());
    const auto& e    = r.entries()[index];
    const auto now   = static_cast<int64_t>(std::time(nullptr));
    // The marks of the last visits; at the first measure ever, the databases changed long ago marked as they are, so
    // that an import into one of them later brings its own games only.
    if (!lines_seen_) {
        lines_seen_ = readLinesSeen(storage_.root());
        bool marked = false;
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].source) continue;
            const auto folder = s.entries()[i].folder.string();
            if (lines_seen_->seen.count(folder)) continue;
            const auto db = s.open(i);
            if (!db) continue;
            const auto changed = static_cast<int64_t>(s.facts(i).changed);
            if (changed > 0 && now - changed <= LINES_LATELY) continue;
            lines_seen_->seen[folder] = db->snapshot()->games();
            marked                    = true;
        }
        if (marked) writeLinesSeen(storage_.root(), *lines_seen_);
    }
    const auto& marks = lines_visit_.previous ? lines_seen_->before : lines_seen_->seen;
    std::vector<LinesSourceInfo> infos;
    std::vector<study::LinesSource> sources;
    auto of = fmt::format("{}|{}|{}", e.file.string(), e.revision, lines_visit_.previous ? "before" : "last");
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].source) continue;
        const auto db = s.open(i);
        if (!db) continue;
        auto snapshot      = db->snapshot();
        const auto folder  = s.entries()[i].folder;
        const auto changed = s.facts(i).changed;
        const auto from    = firstNew(marks, folder.string(), snapshot->games(), static_cast<int64_t>(changed), now);
        if (from >= snapshot->games()) continue;
        of += fmt::format("|{}:{}:{}", folder.string(), from, snapshot->games());
        infos.push_back({folder, s.entries()[i].name, changed, from, snapshot->games()});
        sources.push_back({std::move(snapshot), from});
    }
    if (of == lines_job_of_ || of == lines_cancelled_) return;  // measured, being measured, or cancelled
    lines_job_of_ = of;
    if (sources.empty()) {
        lines_job_.drop();
        lines_             = LinesResult{};
        lines_->of         = of;
        lines_->repertoire = e.file;
        lines_groups_of_.clear();
        return;
    }
    lines_job_.start(
        [map = r.map(index), infos, sources, of, file = e.file](Job<LinesResult, study::JobProgress>::State& state) {
            study::enterBackground();
            const auto started = std::chrono::steady_clock::now();
            LinesResult out;
            out.of         = of;
            out.repertoire = file;
            out.sources    = infos;
            out.measure    = study::measureLines(map, study::repertoireRows(map), sources, state.cancel, &state);
            out.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
            return out;
        });
}

void App::endLinesVisit() {
    lines_visit_.on       = false;
    const bool previous   = lines_visit_.previous;
    lines_visit_.previous = false;
    // A glance (under two seconds), or the last ones shown again, marks nothing; nor a measure not made.
    if (previous || ImGui::GetTime() - lines_visit_.since < 2.0 || !lines_ || lines_->of != lines_job_of_ ||
        lines_->measure.cancelled || !lines_seen_ || !shelf_)
        return;
    std::map<std::string, uint64_t> games;
    for (std::size_t i = 0; i < shelf_->entries().size(); ++i) {
        if (shelf_->entries()[i].source) continue;
        if (const auto db = shelf_->open(i)) games[shelf_->entries()[i].folder.string()] = db->snapshot()->games();
    }
    for (const auto& s : lines_->sources) games[s.folder.string()] = s.games;  // as far as the visit showed them
    lines_seen_ = afterVisit(*lines_seen_, games, static_cast<int64_t>(std::time(nullptr)));
    try {
        writeLinesSeen(storage_.root(), *lines_seen_);
    } catch (const std::exception& e) {
        Console::instance().add(trf("What you saw of your lines could not be kept: {}", e.what()), true);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Followed positions

FollowedPositions& App::followed() {
    if (!followed_) followed_ = readFollowed(storage_.root());
    return *followed_;
}

void App::saveFollowed() {
    try {
        writeFollowed(storage_.root(), followed());
    } catch (const std::exception& e) {
        Console::instance().add(trf("The positions followed could not be kept: {}", e.what()), true);
    }
    follow_watch_.reset();  // made again with them
}

std::optional<std::vector<std::string>> App::boardLine() const {
    const auto path = boardPath();
    if (!path) return std::nullopt;
    std::vector<std::string> line;
    chess::Board board;
    for (const auto& m : *path) {
        line.push_back(chess::uci::moveToSan(board, m));
        board.makeMove<false>(m);
    }
    return line;
}

bool App::boardFollowed() {
    const auto line = boardLine();
    if (!line) return false;
    const auto key = lineKey(*line);
    return key && std::any_of(followed().lines.begin(), followed().lines.end(),
                              [&](const auto& l) { return lineKey(l) == key; });
}

void App::toggleFollowBoard() {
    const auto line = boardLine();
    if (!line) return;
    const auto key = lineKey(*line);
    auto& f        = followed();
    if (boardFollowed()) {
        std::erase_if(f.lines, [&](const auto& l) { return lineKey(l) == key; });
        boardToast(TR("This position is no longer followed"));
    } else {
        f.lines.push_back(*line);
        boardToast(followed_rounds_.empty()
                       ? TR("Followed: a notice when a game of a round you follow reaches it (the Lichess page lists "
                            "the broadcasts)")
                       : TR("Followed: a notice when a game of a round you follow reaches it"));
    }
    saveFollowed();
}

void App::followRepertoire(const std::string& name, bool on) {
    auto& f       = followed();
    const bool in = std::find(f.repertoires.begin(), f.repertoires.end(), name) != f.repertoires.end();
    if (on == in) return;
    if (on)
        f.repertoires.push_back(name);
    else
        std::erase(f.repertoires, name);
    follow_reps_.erase(name);
    saveFollowed();
}

void App::drawFollowBell() {
    const auto line = boardLine();
    const bool on   = line && boardFollowed();
    const float h   = ImGui::GetFrameHeight();
    const auto at   = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##follow_bell", ImVec2(h, h)) && line) toggleFollowBoard();
    const bool hovered = ImGui::IsItemHovered();
    auto* dl           = ImGui::GetWindowDrawList();
    if (hovered) dl->AddRectFilled(at, ImVec2(at.x + h, at.y + h), ImGui::GetColorU32(ImGuiCol_ButtonHovered), px(4));
    ui::drawIcon(dl, ui::Icon::Bell, ImVec2(at.x + h * 0.5f, at.y + h * 0.5f), h * 0.62f,
                 on        ? ui::ACCENT
                 : hovered ? ImGui::GetColorU32(ImGuiCol_Text)
                           : ui::MUTED);
    if (hovered) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(px(380));
        ImGui::TextUnformatted(!line ? TR("Only a position from the standard start can be followed")
                               : on  ? TR("A position you follow: a notice when a game of a broadcast round you "
                                          "follow reaches it. A click stops following it (Ctrl+K: Stop following this "
                                          "position)")
                                     : TR("Follow this position: a notice when a game of a broadcast round you follow "
                                          "reaches it (Ctrl+K: Follow this position). The right button: every position "
                                          "of your repertoire"));
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    ui::topic(guide::topics::InYourLines);
    if (ImGui::BeginPopupContextItem("##follow_bell_menu")) {
        auto& r = repertoires();
        if (line && ImGui::MenuItem(on ? TR("Stop following this position") : TR("Follow this position")))
            toggleFollowBoard();
        for (const auto& e : r.entries()) {
            const auto& names = followed().repertoires;
            const bool whole  = std::find(names.begin(), names.end(), e.name) != names.end();
            if (ImGui::MenuItem(trf("Every position of “{}”", e.name).c_str(), nullptr, whole))
                followRepertoire(e.name, !whole);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("A notice when a game of a round you follow leaves your lines: the move "
                                           "that leaves them, a gap or the end of a line"));
        }
        ImGui::EndPopup();
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Each frame: the measure, the live games, the followed positions

void App::pollRepertoireGames() {
    // Alt+R asked by a focus word, once the game is on the board.
    if (to_rep_open_asked_ && !board_.game.moves.empty()) {
        to_rep_open_asked_ = false;
        openToRepertoire();
    }
    // A visit of the tab ended: what it showed is seen.
    if (lines_visit_.on && lines_visit_.frame < ImGui::GetFrameCount() - 1) endLinesVisit();
    if (lines_job_.ready()) {
        try {
            lines_ = lines_job_.take();
            if (!lines_->measure.cancelled) {
                uint64_t read = 0, through = 0;
                for (std::size_t i = 0; i < lines_->sources.size(); ++i) {
                    read += lines_->measure.read[i];
                    through += lines_->measure.in_lines[i];
                }
                Console::instance().add(
                    trf("In your lines of “{}”: {} new games read in {:.1f} ms, {} through its lines.",
                        lines_->repertoire.stem().string(), ui::exactCount(read), lines_->ms, ui::exactCount(through)),
                    false);
            }
        } catch (const std::exception& e) {
            lines_.reset();
            Console::instance().add(trf("The new games through your lines could not be read: {}", e.what()), true);
        }
        lines_groups_of_.clear();
    }
    // The databases looked at for new games: every two seconds, twice a second while the tab shows.
    const double now = ImGui::GetTime();
    if (now - lines_checked_ >= (lines_visit_.on ? 0.5 : 2.0)) {
        lines_checked_ = now;
        startLinesMeasure(lines_visit_.on);
    }

    // The followed rounds' games, read again when they changed: along the active repertoire's lines (Live), and
    // watched for the positions followed.
    auto& r                      = repertoires();
    const int active             = r.active();
    const study::Repertoire* rep = active >= 0 && active < static_cast<int>(r.entries().size())
                                       ? &r.map(static_cast<std::size_t>(active))
                                       : nullptr;
    const auto rep_file          = rep ? r.entries()[static_cast<std::size_t>(active)].file : std::filesystem::path();
    const auto rep_rev           = rep ? r.entries()[static_cast<std::size_t>(active)].revision : UINT64_MAX;
    if (rep_file != live_lines_of_ || rep_rev != live_lines_revision_) {
        live_lines_of_       = rep_file;
        live_lines_revision_ = rep_rev;
        for (auto& [url, l] : live_lines_) l.passage = rep ? study::passage(*rep, l.moves) : study::Passage{};
        ++live_lines_changes_;
    }
    // The watches: the positions followed, each repertoire followed whole as its lines are.
    auto& f = followed();
    if (!follow_watch_ && !f.lines.empty()) {
        std::unordered_set<uint64_t> keys;
        for (const auto& l : f.lines)
            if (const auto key = lineKey(l)) keys.insert(*key);
        follow_watch_ = std::make_unique<study::PositionWatch>(std::move(keys));
    }
    if (f.lines.empty()) follow_watch_.reset();
    std::erase_if(follow_reps_, [&](const auto& kv) {
        return std::find(f.repertoires.begin(), f.repertoires.end(), kv.first) == f.repertoires.end();
    });
    for (const auto& name : f.repertoires)
        for (std::size_t i = 0; i < r.entries().size(); ++i) {
            if (r.entries()[i].name != name) continue;
            auto& w = follow_reps_[name];
            if (!w.watch || w.revision != r.entries()[i].revision) {
                w.revision = r.entries()[i].revision;
                w.watch = std::make_unique<study::PositionWatch>(std::make_shared<const study::Repertoire>(r.map(i)));
            }
        }
    std::set<std::string> rounds;
    for (const auto& fr : followed_rounds_) {
        rounds.insert(fr.key());
        const auto changes = fr.follower->changes();
        auto& seen         = live_round_changes_[fr.key()];
        if (seen == changes) continue;
        seen = changes;
        for (const auto& g : fr.follower->games()) {
            auto& l = live_lines_[g.url];
            if (l.version == g.version) continue;
            const auto game = parseReplay(g.pgn);
            if (!game || (!game->start_fen.empty() && game->start_fen != chess::constants::STARTPOS)) continue;
            l.version    = g.version;
            l.round      = fr.key();
            l.round_name = roundName(g.round, fr.entry.round.name);
            l.white      = g.white;
            l.black      = g.black;
            l.moves.clear();
            for (const auto& m : game->moves) l.moves.push_back(m.move);
            l.passage = rep ? study::passage(*rep, l.moves) : study::Passage{};
            ++live_lines_changes_;
            // What the watches tell of its new moves.
            std::vector<std::pair<study::WatchEvent, std::string>> events;  // with the repertoire's name
            if (follow_watch_)
                for (auto& e : follow_watch_->update(g.url, l.moves)) events.emplace_back(std::move(e), std::string());
            for (auto& [name, w] : follow_reps_)
                for (auto& e : w.watch->update(g.url, l.moves)) events.emplace_back(std::move(e), name);
            for (const auto& [e, name] : events) {
                FollowNotice n;
                n.url   = g.url;
                n.round = fr.key();
                std::vector<std::string> sans;
                chess::Board board;
                for (std::size_t i = 0; i <= e.ply && i < l.moves.size(); ++i) {
                    sans.push_back(chess::uci::moveToSan(board, l.moves[i]));
                    board.makeMove<false>(l.moves[i]);
                }
                // Fair play: nothing about the position of a game of the user's in progress.
                const auto men = lichess::menOf(board);
                const auto played = gamesPlayed();
                if (std::any_of(played.begin(), played.end(), [&](const auto* p) {
                        const auto theirs = lichess::menOf(std::string_view(p->fen));
                        return theirs && *theirs == men;
                    }))
                    continue;
                const auto players = fmt::format("{} – {}", g.white, g.black);
                const auto move    = moveText(e.ply, e.san);
                n.line             = sans;
                if (!e.left) {
                    n.text = trf("{} has just played {}, a position you follow ({})", players, move, l.round_name);
                } else {
                    n.text = trf("{} has just played {} in your {} ({})", players, move, name, l.round_name);
                    using study::Leaves;
                    n.detail = e.leaves == Leaves::Gap       ? TR("No answer of yours there: a gap.")
                               : e.leaves == Leaves::Missing ? TR("Your move is missing there: a gap.")
                               : e.leaves == Leaves::LineEnd ? TR("Past the end of your line.")
                                                             : TR("Another move than yours.");
                }
                follow_marked_[g.url] = n.text;
                follow_notices_.push_back(std::move(n));
            }
        }
    }
    // The games of rounds no longer followed: out of Live.
    const auto before = live_lines_.size();
    std::erase_if(live_lines_, [&](const auto& kv) { return !rounds.count(kv.second.round); });
    std::erase_if(live_round_changes_, [&](const auto& kv) { return !rounds.count(kv.first); });
    if (live_lines_.size() != before) ++live_lines_changes_;
    std::erase_if(follow_notices_, [&](const auto& n) { return !rounds.count(n.round); });
}

// ---------------------------------------------------------------------------------------------------------------------
// The tab

void App::openLineGames(const study::LineGroup& group) {
    // The databases' games of the line, by their source; the live ones.
    std::map<uint32_t, std::vector<study::GameId>> by_source;
    for (const auto& ref : group.games_of) by_source[ref.source].push_back(ref.id);
    const auto line  = movesText(group.line, 0);
    uint32_t best    = LIVE;
    std::size_t most = 0;
    for (const auto& [source, ids] : by_source)
        if (source != LIVE && ids.size() > most) {
            best = source;
            most = ids.size();
        }
    if (best == LIVE) {
        // Live: the round's mosaic, the game chosen.
        const auto& ids = by_source[LIVE];
        if (ids.empty() || ids.front() >= live_order_.size()) return;
        const auto it = live_lines_.find(live_order_[ids.front()]);
        if (it == live_lines_.end()) return;
        openBroadcastMosaic(it->second.round);
        broadcast_selected_ = it->first;
        return;
    }
    if (!lines_ || best >= lines_->sources.size()) return;
    const auto& folder = lines_->sources[best].folder;
    auto& s            = shelf();
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].folder != folder) continue;
        auto ids = by_source[best];
        std::sort(ids.begin(), ids.end());
        page_           = Page::Databases;
        db_selected_    = static_cast<int>(i);
        db_list_        = true;
        db_only_        = std::move(ids);
        db_only_said_   = trf("the new games through {}", line);
        db_row_         = 0;
        db_search_open_ = false;
        return;
    }
}

void App::drawYourLines(std::size_t index) {
    auto& r       = repertoires();
    const auto& e = r.entries()[index];
    // The visit: what it shows is seen once it ends (after two seconds at least).
    if (!lines_visit_.on) {
        lines_visit_.on    = true;
        lines_visit_.since = ImGui::GetTime();
        lines_checked_     = -100;  // looked at now
    }
    lines_visit_.frame = ImGui::GetFrameCount();
    const ui::TopicRegion topic(guide::topics::InYourLines);
    ImGui::BeginChild("##rep_lines", ImVec2(0, 0));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);

    // Since when.
    const auto seen_at = lines_seen_ ? (lines_visit_.previous ? lines_seen_->before_at : lines_seen_->at) : 0;
    ImGui::TextDisabled("%s", lines_visit_.previous
                                  ? trf("The games arrived since the visit before ({}).", ui::dayText(seen_at)).c_str()
                              : seen_at > 0
                                  ? trf("The games arrived since your last visit ({}).", ui::dayText(seen_at)).c_str()
                                  : TR("The games arrived lately: your databases imported these two weeks."));

    // The groups of Live and of All with Live, made again when either changed.
    const bool measured = lines_ && lines_->repertoire == e.file && !lines_->measure.cancelled;
    const auto groups_of =
        fmt::format("{}|{}|{}", measured ? lines_->of : std::string(), live_lines_changes_, e.revision);
    if (groups_of != lines_groups_of_) {
        lines_groups_of_ = groups_of;
        std::vector<study::GamePassage> live;
        live_order_.clear();
        for (const auto& [url, l] : live_lines_) {
            if (!l.passage.inLines()) continue;
            live.push_back({{LIVE, live_order_.size()}, l.passage});
            live_order_.push_back(url);
        }
        lines_live_groups_ = study::groupByLine(r.map(index), repertoireRows(index), live);
        lines_all_groups_  = measured ? lines_->measure.all : std::vector<study::LineGroup>{};
        study::mergeGroups(lines_all_groups_, lines_live_groups_);
    }

    // The sources as chips: all, each database with new games, Live.
    const std::size_t sources = measured ? lines_->sources.size() : 0;
    const int live_chip       = static_cast<int>(sources) + 1;
    lines_source_             = std::clamp(lines_source_, 0, live_chip);
    const auto lichess        = lichessBase();
    const auto chip_label     = [&](std::size_t i) {
        const auto& s = lines_->sources[i];
        if (lichess && *lichess < shelf().entries().size() && shelf().entries()[*lichess].folder == s.folder)
            return std::string(TR("Your Lichess games"));
        if (s.name == TR("Broadcasts")) return std::string(TR("Broadcasts"));
        return s.changed > 0 ? trf("{}, imported {}", s.name, ui::dayText(s.changed)) : s.name;
    };
    for (int c = 0; c <= live_chip; ++c) {
        std::string label;
        std::string tip;
        if (c == 0) {
            label = TR("All");
            tip   = TR("Every source together");
        } else if (c < live_chip) {
            const auto& s = lines_->sources[static_cast<std::size_t>(c - 1)];
            label         = chip_label(static_cast<std::size_t>(c - 1));
            tip           = trf("“{}”: {} new, {} through your lines", s.name, ui::exactCount(s.games - s.from),
                                ui::exactCount(lines_->measure.in_lines[static_cast<std::size_t>(c - 1)]));
        } else {
            label = TR("Live");
            tip   = followed_rounds_.empty()
                        ? TR("The games of the broadcast rounds you follow, as they are played: no round followed now "
                             "(the Lichess page lists them)")
                        : TR("The games of the broadcast rounds you follow, as they are played");
        }
        if (c > 0) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24));
        if (ui::chip(label.c_str(), lines_source_ == c, fmt::format("lines_chip{}", c).c_str())) lines_source_ = c;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip.c_str());
    }

    // The measure going on, else what it found.
    if (lines_job_.running()) {
        const auto& p    = lines_job_.state();
        const auto total = p.total.load(), done = p.done.load();
        ImGui::TextDisabled("%s", total > 0 ? trf("Measuring the new games… {} %", done * 100 / total).c_str()
                                            : TR("Measuring the new games…"));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) {
            lines_cancelled_ = lines_job_of_;
            lines_job_.cancel();
        }
    } else if (lines_ && lines_->repertoire == e.file && lines_->measure.cancelled) {
        ImGui::TextDisabled("%s", TR("The measure was cancelled: it starts again at the next import."));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Measure now"))) {
            lines_cancelled_.clear();
            lines_job_of_.clear();
            lines_checked_ = -100;
        }
    }
    const std::vector<study::LineGroup>* groups =
        lines_source_ == 0           ? &lines_all_groups_
        : lines_source_ == live_chip ? &lines_live_groups_
        : measured                   ? &lines_->measure.by_source[static_cast<std::size_t>(lines_source_ - 1)]
                                     : nullptr;
    uint64_t read = 0, through = 0;
    if (measured)
        for (std::size_t i = 0; i < sources; ++i)
            if (lines_source_ == 0 || lines_source_ == static_cast<int>(i) + 1) {
                read += lines_->measure.read[i];
                through += lines_->measure.in_lines[i];
            }
    if (lines_source_ == 0 || lines_source_ == live_chip) {
        read += live_lines_.size();
        for (const auto& [url, l] : live_lines_) through += l.passage.inLines() ? 1 : 0;
    }
    if (measured || !live_lines_.empty())
        ImGui::TextUnformatted(trf("{} · {} through your lines",
                                   trn("{} new game", "{} new games",
                                       static_cast<int>(std::min<uint64_t>(read, 1000000000)), ui::exactCount(read)),
                                   ui::exactCount(through))
                                   .c_str());
    if (measured && lines_source_ != live_chip && lines_->ms > 0 && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("Measured in {:.1f} ms, in the background", lines_->ms).c_str());

    if (!groups || groups->empty()) {
        if (!lines_job_.running()) {
            ImGui::Spacing();
            if (lines_source_ == live_chip)
                ImGui::TextDisabled("%s", TR("No live game through your lines now."));
            else if (read == 0)
                ImGui::TextDisabled("%s", TR("No new game since then: the games you import, your Lichess games and "
                                             "the rounds kept in “Broadcasts” come here."));
            else
                ImGui::TextDisabled("%s", TR("None of them passed through your lines."));
            if (!lines_visit_.previous && lines_seen_ && !lines_seen_->before.empty()) {
                if (ImGui::SmallButton(TR("Show the last ones again"))) {
                    lines_visit_.previous = true;
                    lines_checked_        = -100;
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", TR("The games arrived since the visit before the last"));
            }
        }
    } else {
        // Your line · Games · Where they leave it.
        constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY |
                               ImGuiTableFlags_PadOuterX;
        const float table_h  = std::max(px(120), ImGui::GetContentRegionAvail().y - px(240));
        if (ImGui::BeginTable("##lines_table", 3, flags, ImVec2(0, table_h))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(TR("Your line"), ImGuiTableColumnFlags_WidthStretch, 2.0f);
            ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(70));
            ImGui::TableSetupColumn(TR("Where they leave it"), ImGuiTableColumnFlags_WidthStretch, 1.6f);
            ImGui::TableHeadersRow();
            const auto& rows = repertoireRows(index);
            for (std::size_t g = 0; g < groups->size(); ++g) {
                const auto& group = (*groups)[g];
                ImGui::TableNextRow();
                ImGui::PushID(static_cast<int>(g));
                ImGui::TableSetColumnIndex(0);
                // A row under another: its own moves, indented by its depth in the tree.
                const bool deeper = group.row < rows.size() && rows[group.row].parent != study::NO_ROW;
                const auto from   = deeper ? rows[group.row].before.size() : 0;
                const auto text   = (deeper ? "… " : "") + movesText(group.line, from);
                if (deeper) ImGui::Indent(px(14) * static_cast<float>(std::min(rows[group.row].depth, 6)));
                if (ImGui::Selectable(fmt::format("{}##line", text).c_str())) openLineGames(group);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s",
                                      trf("{}\nA click opens its games in the list", movesText(group.line, 0)).c_str());
                if (deeper) ImGui::Unindent(px(14) * static_cast<float>(std::min(rows[group.row].depth, 6)));
                ImGui::TableSetColumnIndex(1);
                const auto count = ui::exactCount(group.games);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x -
                                     ImGui::CalcTextSize(count.c_str()).x);
                ImGui::TextUnformatted(count.c_str());
                ImGui::TableSetColumnIndex(2);
                if (!group.exits.empty()) {
                    const auto& x  = group.exits.front();
                    const bool gap = x.leaves == study::Leaves::Gap || x.leaves == study::Leaves::Missing;
                    if (gap) ImGui::PushStyleColor(ImGuiCol_Text, colour(ui::WARN));
                    if (!gap) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    if (ImGui::Selectable(fmt::format("{}##leave", exitText(x)).c_str())) {
                        // The position they leave the line from, the Tree beside it, a gap's move chosen there.
                        showLineOnBoard(x.line, e.name);
                        if (x.leaves == study::Leaves::Gap && !x.san.empty()) {
                            chess::Board at;
                            for (const auto& m : x.line) at.makeMove<false>(chess::uci::parseSan(at, m));
                            tree_pick_    = x.san;
                            tree_pick_at_ = at.hash();
                        }
                    }
                    ImGui::PopStyleColor();
                    if (ImGui::IsItemHovered()) {
                        std::string tip;
                        for (const auto& other : group.exits) tip += (tip.empty() ? "" : "\n") + exitTip(other, e.side);
                        tip += "\n\n" + std::string(TR("A click shows the position they leave the line from on the "
                                                       "Board, with the Tree; a gap's move chosen there"));
                        ImGui::BeginTooltip();
                        ImGui::PushTextWrapPos(px(420));
                        ImGui::TextUnformatted(tip.c_str());
                        ImGui::PopTextWrapPos();
                        ImGui::EndTooltip();
                    }
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::TextDisabled("%s", TR("A click on a line opens its games in the list; on where they leave it, the "
                                     "position on the Board with the Tree: an opponent's move you have not prepared is "
                                     "a gap there, in orange."));
    }
    ImGui::TextDisabled("%s", TR("Measured at each import (a database, your Lichess games, a followed round kept in "
                                 "“Broadcasts”), without any network."));

    // The positions followed.
    ImGui::Spacing();
    {
        const ui::Tinted card("##lines_followed", ui::MUTED, ui::Tint{0.06f, 0.0f, true, ImVec2(12, 10)});
        ImGui::PushTextWrapPos(0.0f);  // at its own edge
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("Followed positions"));
        ImGui::PopFont();
        auto& f = followed();
        std::optional<std::size_t> drop_line;
        for (std::size_t i = 0; i < f.lines.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            ImGui::AlignTextToFramePadding();
            ui::inlineIcon(ui::Icon::Bell, ui::ACCENT);
            ImGui::SameLine();
            const auto text = f.lines[i].empty() ? std::string(TR("the start")) : movesText(f.lines[i], 0);
            if (ImGui::Selectable(fmt::format("{}##followed", text).c_str(), false, 0,
                                  ImVec2(std::min(ImGui::CalcTextSize(text.c_str()).x, px(520)), 0)))
                showLineOnBoard(f.lines[i], TR("Followed position"));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("A click shows it on the Board, with the Tree"));
            ImGui::SameLine();
            if (ui::iconOnlyButton("##unfollow", ui::Icon::Close, TR("Stop following it"))) drop_line = i;
            ImGui::PopID();
        }
        if (drop_line) {
            f.lines.erase(f.lines.begin() + static_cast<std::ptrdiff_t>(*drop_line));
            saveFollowed();
        }
        const bool whole = std::find(f.repertoires.begin(), f.repertoires.end(), e.name) != f.repertoires.end();
        bool on          = whole;
        if (ImGui::Checkbox(trf("Every position of “{}”", e.name).c_str(), &on)) followRepertoire(e.name, on);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("A notice when a game of a round you follow leaves these lines: the move that "
                                       "leaves them, a gap or the end of a line"));
        for (const auto& name : f.repertoires) {
            if (name == e.name) continue;
            ImGui::TextDisabled("%s", trf("Every position of “{}” too", name).c_str());
        }
        ImGui::TextDisabled("%s",
                            TR("On the Board, the bell of the Tree tab (or Ctrl+K “Follow this position”) "
                               "follows a position. When a game of a round you follow reaches it, a notice in the "
                               "corner says so, with “See it”; the mosaic marks the game. Nothing more is asked "
                               "of Lichess than the rounds you follow."));
        if (followed_rounds_.empty())
            ImGui::TextColored(colour(ui::WARN), "%s",
                               TR("No round followed now: the Lichess page lists the broadcasts."));
        ImGui::PopTextWrapPos();
    }
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
}

// ---------------------------------------------------------------------------------------------------------------------
// The notice

void App::drawFollowNotice() {
    // Fair play: during one of the user's live games, the notices wait for its end.
    if (follow_notices_.empty() || liveGameOn()) return;
    const auto n         = follow_notices_.front();
    const auto* viewport = ImGui::GetMainViewport();
    // Above the challenges' notice when one shows.
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - px(18),
                                   viewport->WorkPos.y + viewport->WorkSize.y - px(18)),
                            ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(px(300), 0), ImVec2(px(440), FLT_MAX));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, colour(ui::mix(ui::CARD_BG, ui::ACCENT, 0.10f)));
    ImGui::PushStyleColor(ImGuiCol_Border, colour(ui::ACCENT));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(14), px(12)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, px(10));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    if (ImGui::Begin("##follow_notice", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                         ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking)) {
        const ui::TopicRegion topic(guide::topics::InYourLines);
        ImGui::PushTextWrapPos(px(420));
        ui::inlineIcon(ui::Icon::Bell, ui::ACCENT);
        ImGui::SameLine();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(n.text.c_str());
        ImGui::PopFont();
        if (!n.detail.empty()) ImGui::TextDisabled("%s", n.detail.c_str());
        if (follow_notices_.size() > 1)
            ImGui::TextDisabled("%s", trn("{} more", "{} more", static_cast<int>(follow_notices_.size() - 1),
                                          follow_notices_.size() - 1)
                                          .c_str());
        bool done = false;
        if (ui::primaryButton(TR("See it"))) {
            // The game on the Board at that move, following it live, the Tree beside it.
            for (const auto& fr : followed_rounds_) {
                if (fr.key() != n.round) continue;
                for (const auto& g : fr.follower->games()) {
                    if (g.url != n.url) continue;
                    if (auto game = parseReplay(g.pgn)) {
                        openOnBoard(std::move(*game), static_cast<int>(n.line.size()), false,
                                    fmt::format("{} – {}", g.white, g.black), false);
                        board_broadcast_ = BoardBroadcast{n.round, n.url, g.version};
                        board_side_tab_  = 2;
                        page_            = Page::Board;
                    }
                }
            }
            done = true;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The game on the Board at this move, following it live, the Tree beside it"));
        ImGui::SameLine();
        if (ImGui::Button(TR("Later"))) done = true;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("The broadcast mosaic keeps the game marked"));
        if (follow_notices_.size() > 1) {
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Dismiss all"))) {
                follow_notices_.clear();
                done = false;
            }
        }
        if (done && !follow_notices_.empty()) follow_notices_.erase(follow_notices_.begin());
        ImGui::PopTextWrapPos();
    }
    ImGui::End();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

// ---------------------------------------------------------------------------------------------------------------------
// Ctrl+K

void App::addRepertoireGamesCommands(const PaletteAdd& add) {
    auto& r = repertoires();
    add(TR("In your lines: the new games through your repertoire"), TR("Openings"), [this] {
        page_          = Page::Openings;
        openings_part_ = OpeningsPart::Repertoires;
        new_rep_.open  = false;
        rep_tab_       = RepertoireTab::Lines;
    });
    if (page_ == Page::Board && chessBoard()) {
        if (boardPath() && !board_.game.moves.empty())
            add(TR("Add the game to the repertoire"), TR("Board"), [this] { openToRepertoire(); });
        if (boardLine())
            add(boardFollowed() ? TR("Stop following this position") : TR("Follow this position"), TR("Board"),
                [this] { toggleFollowBoard(); });
    }
    if (r.active() >= 0) {
        const auto name   = r.entries()[static_cast<std::size_t>(r.active())].name;
        const auto& names = followed().repertoires;
        const bool whole  = std::find(names.begin(), names.end(), name) != names.end();
        add(whole ? trf("Stop following every position of “{}”", name) : trf("Follow every position of “{}”", name),
            TR("Openings"), [this, name, whole] { followRepertoire(name, !whole); });
    }
}

}  // namespace fcg
