// A game annotated with the earlier games of its line (#188, mockup M24, board "References", point 12). On the Board,
// Ctrl+K "Annotate with earlier games…" puts a sheet in place of the moves: what will be written, in blue in a preview
// of the notation, and the settings beside it; the databases are read in the background, Lichess's masters too when
// asked (one request a position); Enter writes it all in one undo step, Escape goes back. In the Databases list, the
// same for the chosen games, the filter or the whole database, in the background through startListEdit().

#include <algorithm>
#include <string>
#include <vector>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/background.hpp>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "game_analysis.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The preview's items the mouse tells of: N, and a reference's players.
constexpr int PREVIEW_NOVELTY = 1, PREVIEW_GAME = 2;

// What will be written, in blue in the notation's own look: the first comment, the game's moves up to a little past
// where the earlier games stop, N, each reference as a variation of its own line, each "so far" after its move. A note
// the game has already is shown muted.
std::vector<NotationItem> previewItems(const GameTree& tree, bool chess960, const commentary::EarlierFindings& f,
                                       const commentary::EarlierWritten& w, const std::string& head,
                                       const commentary::EarlierWords& words) {
    std::vector<NotationItem> items;
    const auto& main = tree.main;
    const auto text  = [&](std::string t, ImU32 colour, float indent = 0) {
        NotationItem it;
        it.kind   = NotationItem::Kind::Text;
        it.text   = std::move(t);
        it.colour = colour;
        it.indent = indent;
        items.push_back(std::move(it));
    };
    const auto words_of = [&](const std::string& t, ImU32 colour, float indent = 0) {
        std::size_t at = 0;
        while (at < t.size()) {
            const auto end = t.find(' ', at);
            const auto w   = t.substr(at, end == std::string::npos ? std::string::npos : end - at);
            if (!w.empty()) text(w, colour, indent);
            if (end == std::string::npos) break;
            at = end + 1;
        }
    };
    const auto cut = [&] {
        NotationItem b;
        b.kind = NotationItem::Kind::Break;
        items.push_back(std::move(b));
    };
    const auto chip = [&](std::string t, ImU32 colour, float indent = 0, int id = -1) {
        NotationItem c;
        c.kind   = NotationItem::Kind::Text;
        c.chip   = true;
        c.text   = std::move(t);
        c.colour = colour;
        c.frame  = colour;
        c.indent = indent;
        c.id     = id;
        items.push_back(std::move(c));
    };
    if (!head.empty()) {
        words_of(head, ui::ACCENT);
        cut();
    }
    const auto n   = main.moves.size();
    std::size_t to = f.book_plies;
    if (f.novelty) to = std::max(to, *f.novelty);
    for (const auto& note : f.notes) to = std::max(to, note.ply);
    const std::size_t last = std::min(n, to + 5);
    auto board             = boardAt(main, chess960, 0);
    for (std::size_t i = 0; i < last; ++i) {
        const bool white = board.sideToMove() == chess::Color::WHITE;
        if (white || i == 0 || (!items.empty() && items.back().kind == NotationItem::Kind::Break)) {
            NotationItem num;
            num.kind = NotationItem::Kind::Number;
            num.text = fmt::format("{}{}", board.fullMoveNumber(), white ? "." : "…");
            items.push_back(std::move(num));
        }
        NotationItem mv;
        mv.kind = NotationItem::Kind::Move;
        mv.text = localSan(main.moves[i].san);
        mv.bold = f.novelty && *f.novelty == i;
        items.push_back(std::move(mv));
        if (f.novelty && *f.novelty == i) chip("N", w.novelty ? ui::ACCENT : ui::MUTED, 0, PREVIEW_NOVELTY);
        for (std::size_t k = 0; k < f.notes.size(); ++k) {
            const auto& note   = f.notes[k];
            const ImU32 colour = k < w.written.size() && w.written[k] ? ui::ACCENT : ui::MUTED;
            const auto label   = commentary::earlierLabel(note.game);
            if (note.kind == commentary::EarlierNote::Kind::SoFar && note.ply == i + 1) {
                const auto said = fmt::format(fmt::runtime(words.so_far), label);
                words_of(said.substr(0, said.find(label)), colour);
                chip("♟ " + label, colour, 0, PREVIEW_GAME);
            }
        }
        // The references that replace this move, each on a line of its own.
        for (std::size_t k = 0; k < f.notes.size(); ++k) {
            const auto& note = f.notes[k];
            if (note.kind == commentary::EarlierNote::Kind::SoFar || note.ply != i) continue;
            const ImU32 colour = k < w.written.size() && w.written[k] ? ui::ACCENT : ui::MUTED;
            const auto label   = commentary::earlierLabel(note.game);
            const float indent = px(18);
            cut();
            text("(", colour, indent);
            auto vb = board;
            for (std::size_t j = 0; j < note.game.sans.size(); ++j) {
                const bool vw = vb.sideToMove() == chess::Color::WHITE;
                if (vw || j == 0) {
                    NotationItem num;
                    num.kind   = NotationItem::Kind::Number;
                    num.text   = fmt::format("{}{}", vb.fullMoveNumber(), vw ? "." : "…");
                    num.colour = colour;
                    num.indent = indent;
                    items.push_back(std::move(num));
                }
                NotationItem vm;
                vm.kind   = NotationItem::Kind::Move;
                vm.text   = localSan(note.game.sans[j]);
                vm.colour = colour;
                vm.indent = indent;
                items.push_back(std::move(vm));
                try {
                    playMove(vb, chess::uci::parseSan(vb, note.game.sans[j]));
                } catch (const std::exception&) {
                    break;
                }
            }
            chip("♟ " + label, colour, indent, PREVIEW_GAME);
            if (note.kind == commentary::EarlierNote::Kind::LastKnown) {
                const auto said = fmt::format(fmt::runtime(words.last_known), label);
                const auto at   = said.find(label);
                const auto rest = at == std::string::npos ? said : said.substr(at + label.size());
                words_of(rest, colour, indent);
            }
            if (!(k < w.written.size() && w.written[k])) words_of(TR("(there already)"), ui::MUTED, indent);
            text(")", colour, indent);
            items.back().glue = true;
            cut();
        }
        playMove(board, main.moves[i].move);
    }
    if (last < n) text("…", ui::MUTED);
    return items;
}

}  // namespace

App::EarlierSources App::earlierSources(const EarlierSettings& settings, bool with_masters) {
    EarlierSources out;
    auto& s = shelf();
    std::string chosen_name;
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        const auto& e     = s.entries()[i];
        const bool mine   = !e.source;
        const bool chosen = !settings.chosen.empty() && e.folder == std::filesystem::path(settings.chosen);
        if (mine) ++out.user_databases;
        if (chosen) chosen_name = e.name;
        if (!((settings.mine && mine) || chosen)) continue;
        auto source = s.treeSource(i);
        if (!source || !source->snapshot) continue;
        out.games += source->snapshot->games() - source->snapshot->deletedCount();
        out.bases.push_back({source->name, source->snapshot, source->tree});
        out.folders.push_back(e.folder);
    }
    // In the first comment: "My databases", a database's name, both.
    const bool chosen_apart = !chosen_name.empty() && !(settings.mine && [&] {
        for (const auto& e : s.entries())
            if (e.folder == std::filesystem::path(settings.chosen)) return !e.source;
        return false;
    }());
    if (settings.mine && chosen_apart)
        out.label = trf("My databases and “{}”", chosen_name);
    else if (settings.mine)
        out.label = TR("My databases");
    else if (!chosen_name.empty())
        out.label = trf("“{}”", chosen_name);
    if (with_masters)
        out.label = out.label.empty() ? std::string(TR("Lichess Masters")) : trf("{} and Lichess Masters", out.label);
    return out;
}

void App::openBoardEarlier() {
    if (variantRefuses(VariantOff::Tree)) return;  // a variant's game (#215)
    // Fair play (R17): nothing about a game of the user's in progress.
    if (gameLocked()) {
        boardToast(TR("Not during your game on Lichess: the earlier games wait for its end"));
        return;
    }
    loadBoardSettings();
    closeBoardMerge();  // one sheet in place of the moves
    closeCompare();
    board_.earlier_open = true;
    board_.clean_open   = false;
    board_.game_tab     = 0;
    page_               = Page::Board;
}

void App::closeBoardEarlier() {
    earlier_job_.cancel();
    earlier_asked_.clear();
    earlier_found_.reset();
    earlier_pick_       = false;
    board_.earlier_open = false;
}

void App::drawEarlierSettings(EarlierSettings& s, bool board) {
    const auto was = s;
    ImGui::TextUnformatted(TR("The references"));
    // The two ways, each with what it writes.
    const struct {
        const char* name;
        const char* what;
    } modes[] = {
        {N_("The departures, as short variations (proposed)"),
         N_("where earlier games played another move more often than the game's: the strongest game of another "
            "move, its next moves, players, year and result; at the novelty, the last game known there")},
        {N_("The games followed, as comments"),
         N_("the strongest game that had followed the line so far, named where it stops following, up to the "
            "novelty")},
    };
    for (int m = 0; m < 2; ++m) {
        ImGui::PushID(m);
        if (ImGui::RadioButton(TR(modes[m].name), s.mode == m)) s.mode = m;
        ImGui::Indent(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR(modes[m].what));
        ImGui::PopTextWrapPos();
        ImGui::Unindent(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::PopID();
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", TR("Read in"));
    if (ui::chip(TR("My databases"), s.mine, "earlier_mine")) s.mine = !s.mine;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Every database of yours on the Databases page, as the References tab reads them"));
    ImGui::SameLine();
    std::string chosen_name;
    for (const auto& e : shelf().entries())
        if (!s.chosen.empty() && e.folder == std::filesystem::path(s.chosen)) chosen_name = e.name;
    if (ui::chip(chosen_name.empty() ? TR("A chosen database…") : chosen_name.c_str(), !chosen_name.empty(),
                 "earlier_chosen"))
        earlier_pick_ = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("One database besides yours, or alone: a tournament's, a file opened, one of "
                                   "yours"));
    if (earlier_pick_) {
        ImGui::OpenPopup("##earlier_pick");
        earlier_pick_ = false;
    }
    if (ImGui::BeginPopup("##earlier_pick")) {
        if (ImGui::Selectable(TR("None"), s.chosen.empty())) s.chosen.clear();
        for (const auto& e : shelf().entries())
            if (ImGui::Selectable(fmt::format("{}##{}", e.name, e.folder.string()).c_str(),
                                  e.folder == std::filesystem::path(s.chosen)))
                s.chosen = e.folder.string();
        ImGui::EndPopup();
    }
    if (board) {
        // Lichess's masters (one request a position), offered with the account linked, never during a game of the
        // user's (fair play).
        ImGui::SameLine();
        const bool linked = lichess_account_.has_value();
        const bool usable = linked && lichess_.explorer && !board_.chess960;
        ImGui::BeginDisabled(!usable);
        if (ui::chip(TR("Lichess · Masters"), usable && s.masters, "earlier_masters")) s.masters = !s.masters;
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", TR("Lichess's masters' games of the years before the game's, asked with your "
                                       "linked account: one request for each position of the line, one more for each "
                                       "reference written. Each position's FEN goes to Lichess with your token, "
                                       "nothing of your databases."));
        if (!linked) {
            ImGui::TextDisabled("%s", TR("Lichess · Masters: link your account on the Lichess page first."));
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Lichess ›"))) page_ = Page::Lichess;
        } else if (!lichess_.explorer) {
            ImGui::TextDisabled("%s", TR("Lichess · Masters: the explorer is turned off on the Lichess page."));
        }
    } else {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("Lichess's masters are not offered for many games: a request for each position "
                                     "of each game would be too many. The Board offers them for one game."));
        ImGui::PopTextWrapPos();
    }
    ImGui::Spacing();
    // A number between its words, "A theory move: played in at least [5] earlier games", its help over all of it.
    const auto number = [&](const char* id, const char* before, int& value, const char* after, int low, int high,
                            const char* help) {
        ImGui::BeginGroup();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(before);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(90));
        ImGui::InputInt(id, &value);
        value = std::clamp(value, low, high);
        ImGui::SameLine();
        ImGui::TextUnformatted(after);
        ImGui::EndGroup();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", help);
    };
    number("##earlier_book", TR("A theory move: played in at least"), s.book_games, TR("earlier games"),
           EARLIER_BOOK_MIN, EARLIER_BOOK_MAX,
           TR("Where the first comment says theory ends. N, the novelty, is the first move no earlier game had "
              "played, as the review's theory says: other programs call it a novelty, or TN"));
    ImGui::BeginDisabled(s.mode == 1);
    number("##earlier_plies", TR("A reference stops after"), s.plies, TR("plies"), EARLIER_PLIES_MIN, EARLIER_PLIES_MAX,
           TR("The earlier game's moves from where it left the line, at most: other programs call these games "
              "reference games"));
    ImGui::EndDisabled();
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("Earlier than the game: before its date; a game without a date takes them all."));
    ImGui::TextDisabled("%s", TR("A reference: only where the game's move is not the most played; the strongest "
                                 "game of another move (mean rating, then newest), when stronger than the game."));
    ImGui::TextDisabled("%s", TR("The game itself and its copies do not count. Positions more than a tenth of the "
                                 "games reach, early in the opening, have no reference."));
    ImGui::PopTextWrapPos();
    if (ImGui::SmallButton(TR("The settings as they came"))) s = EarlierSettings{};
    if (!(s == was)) saveBoardSettings();
}

void App::drawBoardEarlier() {
    const ui::TopicRegion topic(guide::topics::EarlierGames);
    auto& b = board_;
    loadBoardSettings();
    auto& s = b.settings.earlier;
    if (gameLocked()) {
        closeBoardEarlier();
        boardToast(TR("Not during your game on Lichess: the earlier games wait for its end"));
        return;
    }
    const auto& main = b.tree.main;
    ImGui::TextUnformatted(TR("Annotate with earlier games"));
    const char* hint = TR("in place of the moves · nothing is written before Enter · Escape goes back");
    ui::sameLineOrWrap(std::min(ImGui::CalcTextSize(hint).x, ImGui::GetContentRegionAvail().x * 0.6f));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", hint);
    ImGui::PopTextWrapPos();

    const bool masters = s.masters && lichess_account_ && lichess_.explorer && !b.chess960;
    const auto sources = earlierSources(s, masters);
    const bool none    = sources.bases.empty() && !masters;
    // What is read (R8).
    ImGui::PushTextWrapPos();
    if (!sources.bases.empty())
        ImGui::TextDisabled(
            "%s", trn("Read in {}: {} database, {} games", "Read in {}: {} databases, {} games", sources.bases.size(),
                      sources.label, sources.bases.size(), ui::exactCount(sources.games))
                      .c_str());
    else if (masters)
        ImGui::TextDisabled("%s", trf("Read in {}", sources.label).c_str());
    ImGui::PopTextWrapPos();

    // Looked for again when the game, its date and ratings, the settings or the databases change.
    std::string key = fmt::format("{}|{}|{}|{}|{}|{}|{}|{}|{}|{}", reviewKey(main), main.start_fen, main.header("Date"),
                                  main.header("WhiteElo"), main.header("BlackElo"), s.mode, s.book_games, s.plies,
                                  masters, b.chess960);
    for (const auto& base : sources.bases) key += fmt::format("|{}:{}", base.name, base.snapshot->generation());
    if (!none && !main.moves.empty() && key != earlier_asked_) {
        earlier_asked_ = key;
        earlier_found_.reset();
        earlier_names_.clear();
        for (const auto& base : sources.bases) earlier_names_.push_back(base.name);
        earlier_label_   = sources.label;
        earlier_masters_ = masters;
        auto options     = earlierOptions(s, main);
        // The game itself, when it came from one of them: its own record never counts.
        if (board_origin_)
            for (std::size_t i = 0; i < sources.folders.size(); ++i)
                if (sources.folders[i] == board_origin_->folder) options.itself.emplace_back(i, board_origin_->id);
        std::shared_ptr<MastersAsking> asking;
        if (masters) {
            asking        = std::make_shared<MastersAsking>();
            asking->token = lichess_account_->token;
            asking->year  = static_cast<int>(options.date >> 9);
        }
        auto& state     = earlier_job_.start([main, chess960 = b.chess960, bases = sources.bases, options,
                                              asking](TaskState<EarlierState>& job) mutable {
            study::enterBackground();
            EarlierResult r;
            std::optional<commentary::OuterSource> outer;
            if (asking) {
                asking->cancel = &job.cancel;
                outer          = mastersSource(asking);
                options.outer  = &*outer;
            }
            options.cancel = &job.cancel;
            options.walked = &job.walked;
            options.asked  = &job.asked;
            try {
                r.findings = commentary::findEarlierGames(main, chess960, bases, options);
            } catch (const std::exception& e) {
                r.error = storeErrorText(e);
            }
            if (asking) {
                std::lock_guard lock(asking->mutex);
                r.masters = asking->failure;
            }
            return r;
        });
        state.positions = main.moves.size() + 1;
    }
    if (earlier_job_.ready()) {
        try {
            earlier_found_ = earlier_job_.take();
        } catch (const std::exception& e) {
            earlier_found_        = EarlierResult{};
            earlier_found_->error = storeErrorText(e);
        }
    }
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);

    // The preview and what it writes, the settings beside it (under it when the column is narrow).
    std::optional<GameTree> after;
    commentary::EarlierWritten written;
    commentary::EarlierWords words;
    std::string head;
    const bool found = earlier_found_ && !earlier_job_.running() && earlier_asked_ == key;
    if (found && earlier_found_->error.empty()) {
        const auto& f = earlier_found_->findings;
        head          = earlierHead(f, main, b.chess960, earlier_label_);
        words         = earlierWords(head, earlier_names_);
        after         = b.tree;
        written       = commentary::writeEarlierGames(*after, b.chess960, f, words);
    }
    const auto drawPreview = [&] {
        if (main.moves.empty()) {
            ImGui::TextDisabled("%s", TR("The game has no moves yet: play or open one first."));
            return;
        }
        if (none) {
            ImGui::PushTextWrapPos();
            if (sources.user_databases == 0 && shelf().entries().empty())
                ImGui::TextUnformatted(
                    TR("No database to read the earlier games in. Import games on the Databases "
                       "page, or choose a database."));
            else
                ImGui::TextUnformatted(TR("No database chosen: tick My databases, or choose one."));
            ImGui::PopTextWrapPos();
            if (ImGui::Button(TR("Choose a database…"))) earlier_pick_ = true;
            ImGui::SameLine();
            if (ImGui::Button(TR("The Databases page ›"))) page_ = Page::Databases;
            return;
        }
        if (earlier_job_.running() || !found) {
            const auto& st   = earlier_job_.state();
            const auto total = std::max<uint64_t>(st.positions, 1);
            ImGui::ProgressBar(static_cast<float>(std::min(st.walked.load(), total)) / static_cast<float>(total),
                               ImVec2(px(260), 0),
                               trf("{} positions of the line read", ui::exactCount(st.walked.load())).c_str());
            if (masters)
                ImGui::TextDisabled("%s", trn("Lichess Masters: {} request", "Lichess Masters: {} requests",
                                              st.asked.load(), ui::exactCount(st.asked.load()))
                                              .c_str());
            ImGui::TextDisabled("%s", TR("Looking through the earlier games… Escape cancels."));
            return;
        }
        const auto& r = *earlier_found_;
        if (!r.error.empty()) {
            ImGui::PushTextWrapPos();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s",
                               trf("The earlier games could not be read: {}.", r.error).c_str());
            ImGui::PopTextWrapPos();
            return;
        }
        const auto& f = r.findings;
        if (!f.reached) {
            ImGui::PushTextWrapPos();
            ImGui::TextUnformatted(
                trf("No earlier game of {} reaches the game's first position: nothing to write.", earlier_label_)
                    .c_str());
            ImGui::PopTextWrapPos();
            return;
        }
        ImGui::TextDisabled("%s", TR("What will be written, in blue:"));
        const auto ev = drawNotation("##earlier_preview", previewItems(b.tree, b.chess960, f, written, head, words),
                                     ImGui::GetContentRegionAvail().x, nullptr);
        if (ev.hovered == PREVIEW_NOVELTY)
            ImGui::SetTooltip("%s", trf("N, the novelty: the first move no earlier game had played (theory: a move "
                                        "{} earlier games played at least). Other programs call it a novelty, or TN.",
                                        s.book_games)
                                        .c_str());
        else if (ev.hovered == PREVIEW_GAME)
            ImGui::SetTooltip("%s", TR("Its players, year and result; once written, a click on them opens the game, "
                                       "when it comes from one of your databases. Other programs call these games "
                                       "reference games."));
        ImGui::PushTextWrapPos();
        if (s.mode == 0)
            ImGui::TextDisabled("%s", TR("A variation only where another move was played more often than the "
                                         "game's, from a game stronger than this one; a click on its players opens "
                                         "their game."));
        else
            ImGui::TextDisabled("%s", TR("Shorter to read, without the other moves: who followed the line, not what "
                                         "else was played."));
        if (written.already > 0)
            ImGui::TextDisabled(
                "%s", trn("{} of them the game has already: left as they are.",
                          "{} of them the game has already: left as they are.", written.already, written.already)
                          .c_str());
        if (f.skipped > 0)
            ImGui::TextDisabled(
                "%s", trn("{} position too common for a reference, early in the opening.",
                          "{} positions too common for a reference, early in the opening.", f.skipped, f.skipped)
                          .c_str());
        if (earlier_masters_) {
            ImGui::TextDisabled("%s", trn("Lichess Masters: {} request", "Lichess Masters: {} requests", f.asked,
                                          ui::exactCount(f.asked))
                                          .c_str());
            if (f.outer_failed)
                ImGui::TextColored(
                    ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                    trf("Lichess stopped answering at {}: {}. From there, your databases alone.",
                        f.outer_until > 0 ? localLine(commentary::numberedMove(main, b.chess960, f.outer_until - 1))
                                          : std::string(TR("the start")),
                        lichess::describe(r.masters))
                        .c_str());
        }
        ImGui::PopTextWrapPos();
    };
    const auto drawButtons = [&] {
        const bool can = written.any() && after.has_value();
        ImGui::BeginDisabled(!can);
        const auto label = found ? earlierButton(written, s.mode) : std::string(TR("Write"));
        const bool go    = ImGui::Button(fmt::format("{} · {}", label, TR("Enter")).c_str()) ||
                           (can && !ImGui::GetIO().WantTextInput && keyboard::enterPressed());
        ImGui::EndDisabled();
        const auto cancel = fmt::format("{} · {}", TR("Cancel"), TR("Esc"));
        ui::sameLineOrWrap(ImGui::CalcTextSize(cancel.c_str()).x + ImGui::GetStyle().FramePadding.x * 2);
        const bool back = ImGui::Button(cancel.c_str());
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("Ctrl+Z takes it all back at once; “Clean the game…” removes references later."));
        ImGui::PopTextWrapPos();
        if (go && can) {
            auto before = boardSnapshot();
            b.tree      = std::move(*after);
            boardChanged(std::move(before));
            b.game = lineOf(b.tree, b.line);
            b.ply  = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
            std::vector<std::string> parts;
            if (written.references > 0)
                parts.push_back(trn("{} reference", "{} references", written.references, written.references));
            if (written.comments > 0)
                parts.push_back(trn("{} comment", "{} comments", written.comments, written.comments));
            if (written.novelty) parts.emplace_back("N");
            if (parts.empty()) parts.emplace_back(TR("the first comment"));
            std::string said;
            for (std::size_t i = 0; i < parts.size(); ++i)
                said += (i == 0 ? "" : i + 1 == parts.size() ? std::string(TR(" and ")) : ", ") + parts[i];
            closeBoardEarlier();
            boardToast(trf("Written: {} · Ctrl+Z takes it all back", said));
            return;
        }
        if (back || escape) closeBoardEarlier();
    };

    const float avail = ImGui::GetContentRegionAvail().x;
    if (avail >= px(640) && ImGui::BeginTable("##earlier_sheet", 2, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("preview", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("settings", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableNextColumn();
        drawPreview();
        ImGui::Spacing();
        drawButtons();
        ImGui::TableNextColumn();
        if (b.earlier_open) drawEarlierSettings(s, true);
        ImGui::EndTable();
    } else {
        // A narrow column: the buttons first, the preview and the settings under them.
        drawButtons();
        ImGui::Separator();
        if (b.earlier_open) drawPreview();
        ImGui::Separator();
        if (b.earlier_open) drawEarlierSettings(s, true);
    }
}

void App::openEarlierListSheet(std::size_t index, std::vector<study::GameId> chosen) {
    auto& s = shelf();
    if (index >= s.entries().size() || s.entries()[index].source) return;
    EarlierListSheet sheet;
    sheet.folder = s.entries()[index].folder;
    sheet.chosen = std::move(chosen);
    if (db_view_) sheet.filter = db_view_->ids;
    sheet.scope = sheet.chosen.empty() ? 1 : 0;
    db_earlier_ = std::move(sheet);
    db_clean_.reset();
    loadBoardSettings();
}

bool App::drawEarlierListSheet(std::size_t index) {
    if (!db_earlier_) return false;
    auto& s = shelf();
    if (db_earlier_->folder != s.entries()[index].folder) return false;
    const ui::TopicRegion topic(guide::topics::EarlierGames);
    auto& c       = *db_earlier_;
    const auto db = s.open(index);
    if (!db) {
        db_earlier_.reset();
        return false;
    }
    const auto snap = db->snapshot();
    ImGui::TextUnformatted(TR("Annotate games with earlier games"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("nothing changes before Enter · Escape goes back"));
    const auto choice = [&](int value, const std::string& label, bool enabled) {
        ImGui::BeginDisabled(!enabled);
        if (ImGui::RadioButton(label.c_str(), c.scope == value)) c.scope = value;
        ImGui::EndDisabled();
        ImGui::SameLine();
    };
    choice(0, trn("The {} chosen", "The {} chosen", c.chosen.size(), ui::exactCount(c.chosen.size())),
           !c.chosen.empty());
    choice(1, trf("The filter · {}", ui::exactCount(c.filter.size())), !c.filter.empty());
    choice(2, trf("The whole database · {}", ui::exactCount(snap->games() - snap->deletedCount())), true);
    ImGui::NewLine();
    std::vector<study::GameId> all;
    if (c.scope == 2) {
        all.reserve(snap->games());
        for (study::GameId id = 0; id < snap->games(); ++id)
            if (!snap->deleted(id)) all.push_back(id);
    }
    const auto& ids = c.scope == 0 ? c.chosen : c.scope == 1 ? c.filter : all;
    loadBoardSettings();
    auto& settings     = board_.settings.earlier;
    const auto sources = earlierSources(settings, false);
    ImGui::PushTextWrapPos();
    if (sources.bases.empty())
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           TR("No database chosen to read the earlier games in: tick My databases, or choose one."));
    else
        ImGui::TextDisabled(
            "%s", trn("Read in {}: {} database, {} games", "Read in {}: {} databases, {} games", sources.bases.size(),
                      sources.label, sources.bases.size(), ui::exactCount(sources.games))
                      .c_str());
    ImGui::PopTextWrapPos();
    drawEarlierSettings(settings, false);
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("In the background, with its progress and Cancel; Ctrl+Z undoes it in one gesture. "
                                 "Over 1,000 games, a version of the database is kept before. A game is earlier than "
                                 "another by its date, and never its own reference; a reference only where the "
                                 "game's move is not the most played."));
    ImGui::PopTextWrapPos();
    const bool can = !sources.bases.empty() && !ids.empty() && db_edit_job_.idle();
    ImGui::BeginDisabled(!can);
    const auto label = trn("Annotate the {} game", "Annotate the {} games", ids.size(), ui::exactCount(ids.size()));
    const bool go    = ImGui::Button(fmt::format("{} · {}", label, TR("Enter")).c_str()) ||
                       (can && !ImGui::GetIO().WantTextInput && keyboard::enterPressed());
    ImGui::EndDisabled();
    ImGui::SameLine();
    const bool back = ImGui::Button(fmt::format("{} · {}", TR("Cancel"), TR("Esc")).c_str()) ||
                      (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape) &&
                       !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup));
    if (go && can) {
        EarlierBatch batch;
        batch.bases    = sources.bases;
        batch.settings = settings;
        batch.sources  = sources.label;
        for (std::size_t i = 0; i < sources.folders.size(); ++i)
            if (sources.folders[i] == c.folder) batch.self = i;
        startListEdit(
            index, ids,
            [batch = std::move(batch)](study::GameId id, study::ImportedGame& g) {
                return annotateWithEarlier(batch, id, g);
            },
            TR("Annotated with earlier games"));
        db_earlier_.reset();
        return true;  // this frame's Enter was the sheet's
    }
    if (back) db_earlier_.reset();
    return true;
}

}  // namespace fcg
