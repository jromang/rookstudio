// Preparing a game against an opponent (#52, mockup M8, board "Prep"), now a way into their dossier (#90, mockup M13,
// board 3): the Lichess page's card takes a Lichess name and opens their dossier with its Lichess source ticked. Their
// games of the last year (blitz, rapid and classical) come into "Lichess · opponent" through their sync, their level
// from their public profile; the dossier reads that database beside the user's, each time the sync brings games. For an
// opponent who plays on chess.com (#236, mockup M38), from the Home page's chess.com card, Ctrl+K or their dossier:
// their last twelve months without bullet into "chess.com · opponent", asked for one at a time, and their ratings.
// Locked while a game of the user's against them is played (fair play).

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <ctime>
#include <utility>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <tour/util.hpp>

#include "app.hpp"
#include "chesscom_profile.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

bool lichessName(std::string_view name) {
    if (name.size() < 2 || name.size() > 30) return false;
    return std::all_of(name.begin(), name.end(),
                       [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; });
}

}  // namespace

void App::startPrep(const std::string& opponent) {
    if (prep_) {
        if (prep_->cancel) *prep_->cancel = true;
        prep_.reset();  // its jobs end first
    }
    lichess_.prep_player = opponent;
    saveLichessSettings();
    Prep p;
    p.opponent = opponent;
    p.cancel   = std::make_shared<std::atomic<bool>>(false);
    p.progress = std::make_shared<lichess::SyncProgress>();
    // Their database: "Lichess · opponent", made when missing; a sync already writing in it brings the games itself.
    const auto name = "Lichess · " + opponent;
    auto& s         = shelf();
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (!s.entries()[i].source && lower(s.entries()[i].name) == lower(name)) p.index = i;
    std::shared_ptr<study::Database> db;
    try {
        if (p.index == SIZE_MAX) p.index = s.create(name);
        if (!(lichess_sync_ && lichess_sync_->index == p.index)) db = s.open(p.index);
    } catch (const std::exception& e) {
        p.error = lichess::Failure::own(e.what());
    }
    // A year of their blitz, rapid and classical games (what Lichess's export is asked: their name and these filters).
    if (db) {
        lichess::SyncFilters filters;
        filters.perf_types = lichess::perfTypes(1);
        filters.since =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
                .count() -
            int64_t{365} * 24 * 3600 * 1000;
        const std::string token = lichess_account_ ? lichess_account_->token : std::string();
        p.sync =
            std::async(std::launch::async, [db, opponent, token, progress = p.progress, cancel = p.cancel, filters] {
                return lichess::syncGames(*db, opponent, token, *progress, *cancel, 500, filters);
            });
    }
    p.profile_job = std::async(std::launch::async, [opponent, stop = jobs_.cancelFlag()] {
        return lichess::publicProfile(opponent, stop.get());
    });
    prep_         = std::move(p);
}

// ---------------------------------------------------------------------------------------------------------------------
// An opponent on chess.com

chesscom::Followed* App::chesscomRecord(const std::string& player, const chesscom::Choice& choice,
                                        const std::string& folder) {
    loadChesscom();
    for (auto* list : {&chesscom_followed_, &chesscom_prepared_})
        for (auto& f : *list)
            if (f.name == player && f.holds(choice, folder)) return &f;
    return nullptr;
}

const App::ChesscomPrep* App::chesscomPrepOf(const std::string& player) const {
    return chesscom_prep_ && chesscom_prep_->player == chesscom::playerKey(player) ? &*chesscom_prep_ : nullptr;
}

void App::startChesscomPrep(const std::string& name) {
    const auto player = chesscom::playerKey(name);
    if (player.empty() || playingOnChesscom(player)) return;  // fair play (#238): not while they play each other
    if (chesscom_prep_ && chesscom_prep_->job.valid()) {
        if (chesscom_prep_->player == player) return;  // on its way
        *chesscom_prep_->cancel = true;
        chesscom_prep_->job.wait();  // stopped within a tenth of a second
        takeChesscomPrep();
    }
    const auto synced = chesscom_prep_ && chesscom_prep_->player == player ? chesscom_prep_->synced : 0;
    chesscom_prep_.reset();
    ChesscomPrep p;
    p.player   = player;
    p.synced   = synced;
    p.cancel   = jobs_.cancelFlag();
    p.progress = std::make_shared<chesscom::PrepProgress>();
    // Their database: "chess.com · opponent", made when missing.
    std::size_t index = SIZE_MAX;
    const auto base   = "chess.com · " + player;
    auto& s           = shelf();
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (!s.entries()[i].source && lower(s.entries()[i].name) == base) index = i;
    std::shared_ptr<study::Database> db;
    try {
        if (index == SIZE_MAX) {
            index  = s.create(base);
            p.made = true;
        }
        p.folder = s.entries()[index].folder.string();
        // Made again where one was deleted: the months it had are not there.
        if (p.made) {
            loadChesscom();
            for (auto* list : {&chesscom_followed_, &chesscom_prepared_})
                for (auto& f : *list)
                    if (f.database == p.folder) f.restart(chesscom::Choice(f.choice), p.folder);
        }
        db = s.open(index);
        if (!db) {  // its folder gone, or not readable: why, as the Databases page says it
            p.refused = s.facts(index).error.said;
            if (p.refused.empty()) p.refused = trf("“{}” cannot be opened", s.entries()[index].name);
        }
    } catch (const std::exception& e) {
        p.refused = e.what();
    }
    if (db) {
        const auto choice = chesscom::prepChoice();
        const auto* known = chesscomRecord(player, choice, p.folder);
        auto record       = known ? *known : chesscom::Followed{.name = player, .database = p.folder, .choice = choice};
        p.job =
            std::async(std::launch::async, [db, record = std::move(record), progress = p.progress, cancel = p.cancel] {
                return chesscom::fetchRecent(*db, record, *progress, *cancel);
            });
    }
    p.stats_job    = std::async(std::launch::async,
                                [player, cancel = p.cancel] { return chesscom::fetchStats(player, cancel.get()); });
    chesscom_prep_ = std::move(p);
}

void App::takeChesscomPrep() {
    auto& p     = *chesscom_prep_;
    auto report = p.job.get();
    p.error     = std::move(report.failure);
    p.refused   = std::move(report.refused);
    p.cancelled = report.cancelled;
    // The months that came, beside what another request for the same player brought meanwhile.
    if (!report.record.months.empty()) {
        if (auto* f = chesscomRecord(p.player, report.record.choice, report.record.database)) {
            f->merge(report.record);
        } else {
            std::erase_if(chesscom_prepared_, [&](const auto& f) { return f.name == p.player; });
            chesscom_prepared_.push_back(std::move(report.record));
        }
        saveChesscom();
    }
    const int index = databaseAt(p.folder);
    if (report.added > 0 && index >= 0) shelf().rebuildTree(static_cast<std::size_t>(index));
    // Nothing came into a database made for them: not kept.
    if (p.made && index >= 0 && !twic_add_ && !shelf().import() &&
        shelf().facts(static_cast<std::size_t>(index)).games == 0) {
        shelf().discard(static_cast<std::size_t>(index));
        if (db_selected_ >= static_cast<int>(shelf().entries().size())) db_selected_ = -1;
        std::erase_if(chesscom_prepared_, [&](const auto& f) { return f.name == p.player; });
        saveChesscom();
    }
    ++p.synced;
}

void App::openChesscomPrep(const std::string& player) {
    startChesscomPrep(player);  // the newest month asked for again, as each time
    study::DossierSubject subject;
    subject.name     = player;
    subject.chesscom = chesscom::playerKey(player);
    openDossier(std::move(subject), false, true);
}

void App::drawChesscomPrepInput() {
    const ui::TopicRegion topic(guide::topics::Prep);
    const ui::TextWrap wrap;
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Prepare a game against"));
    ImGui::SameLine();
    if (std::exchange(chesscom_prep_focus_, false)) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(px(180));
    const bool enter =
        ImGui::InputTextWithHint("##chesscom_prep_name", TR("A chess.com name"), chesscom_prep_name_.data(),
                                 chesscom_prep_name_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const auto player = chesscom::playerKey(chesscom_prep_name_.data());
    ImGui::BeginDisabled(player.empty());
    if (ImGui::Button(TR("Prepare")) || (enter && !player.empty())) openChesscomPrep(player);
    ImGui::EndDisabled();
    ImGui::TextDisabled("%s", TR("Asked of chess.com: their name, their last twelve months one at a time, their "
                                 "ratings. Nothing of yours."));
}

void App::pollPrep() {
    if (chesscom_prep_) {
        if (isReady(chesscom_prep_->job)) takeChesscomPrep();
        if (isReady(chesscom_prep_->stats_job)) chesscom_prep_->stats = chesscom_prep_->stats_job.get().stats;
    }
    if (!prep_) return;
    auto& p          = *prep_;
    if (isReady(p.profile_job)) {
        auto answer = p.profile_job.get();
        if (answer.value)
            p.profile = std::move(*answer.value);
        else
            p.profile_error = answer;
    }
    if (isReady(p.sync)) {
        const auto report = p.sync.get();
        if (report.failed() && !report.cancelled) p.error = report;
        if (report.added > 0 && p.index < shelf().entries().size()) shelf().rebuildTree(p.index);
        ++p.synced;
    }
    // The day their database last took games: what the dossier says of the source offline.
    if (p.index < shelf().entries().size() && p.last_sync.empty() && !p.sync.valid()) {
        const auto facts = shelf().facts(p.index);
        if (facts.games > 0 && facts.changed > 0) {
            char day[32]  = "";
            if (const auto tm = localTimeOf(facts.changed)) std::strftime(day, sizeof day, "%Y-%m-%d", &*tm);
            p.last_sync = day;
        }
    }
}

void App::drawPrepCard() {
    const ui::TopicRegion topic(guide::topics::Prep);
    ui::beginCard("lichess_prep");
    ImGui::PushTextWrapPos();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Prepare a game against"));
    ImGui::SameLine();
    if (!prep_prefilled_) {
        prep_prefilled_   = true;
        const auto length = std::min(lichess_.prep_player.size(), prep_name_.size() - 1);
        std::copy_n(lichess_.prep_player.data(), length, prep_name_.data());
    }
    if (prep_focus_) {
        ImGui::SetKeyboardFocusHere();
        prep_focus_ = false;
    }
    ImGui::SetNextItemWidth(px(200));
    const bool enter = ImGui::InputTextWithHint("##prep_name", TR("A Lichess name"), prep_name_.data(),
                                                prep_name_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const std::string typed = prep_name_.data();
    ImGui::BeginDisabled(!lichessName(typed));
    if (ImGui::SmallButton(TR("Prepare")) || (enter && lichessName(typed))) {
        startPrep(typed);  // their games synced again, as each time
        study::DossierSubject subject;
        subject.name    = typed;
        subject.lichess = typed;
        openDossier(std::move(subject), true);
    }
    ImGui::EndDisabled();
    ImGui::TextDisabled("%s",
                        TR("Their dossier opens with its Lichess source: their games of the last year come into a "
                           "database of their own; then what they play on the board and online, your games "
                           "against them, and the lines they play that your repertoires do not answer."));
    // Their dossier again, while it is kept.
    if (dossier_ && !dossier_->subject.lichess.empty() && !dossier_->shown) {
        if (ImGui::SmallButton(trf("Dossier of {}", dossier_->subject.name).c_str())) {
            dossier_->shown = true;
            dossier_->over  = page_;
        }
    }
    ImGui::TextDisabled("%s", TR("Asked of Lichess: their name with a year of blitz, rapid and classical games, and "
                                 "their public profile. Nothing of yours."));
    ImGui::PopTextWrapPos();
    ui::endCard();
}

}  // namespace fcg
