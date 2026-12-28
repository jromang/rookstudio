// A chess.com player's games (#74, mockup M10; #239, mockup M37), among the Databases page's sources: the player looked
// up, the games wanted (speeds, variants), their months asked for one at a time and each imported as it comes; the
// report, with the games left out; the player said to be the user (#235), as in Settings › Your names; a followed
// player's new games in one click, only what changed asked for again.

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>

#include <fmt/include/fmt/format.h>
#include <tour/files.hpp>
#include <tour/util.hpp>

#include "app.hpp"
#include "chesscom.hpp"
#include "i18n.hpp"
#include "training_page.hpp"
#include "ui.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

int many(uint64_t n) { return static_cast<int>(std::min<uint64_t>(n, 1000000000)); }

std::string baseName(const std::string& player) { return fmt::format("chess.com · {}", player); }

// The games left out, and why: "345 games (bullet, rapid), 12 bughouse games, …".
std::string leftOutSaid(const chesscom::LeftOut& left) {
    static const char* speeds[] = {N_("bullet"), N_("blitz"), N_("rapid"), N_("daily")};
    std::vector<std::string> parts;
    uint64_t of_speeds = 0;
    std::string which;
    for (std::size_t i = 0; i < left.speeds.size(); ++i) {
        if (left.speeds[i] == 0) continue;
        of_speeds += left.speeds[i];
        which += (which.empty() ? "" : ", ") + std::string(TR(speeds[i]));
    }
    if (of_speeds > 0)
        parts.push_back(trn("{} game ({})", "{} games ({})", many(of_speeds), ui::exactCount(of_speeds), which));
    if (left.variants > 0)
        parts.push_back(
            trn("{} game of a variant", "{} games of variants", many(left.variants), ui::exactCount(left.variants)));
    if (left.bughouse > 0)
        parts.push_back(trn("{} bughouse game, whose moves chess.com does not give",
                            "{} bughouse games, whose moves chess.com does not give", many(left.bughouse),
                            ui::exactCount(left.bughouse)));
    if (left.unread > 0)
        parts.push_back(trn("{} game RookStudio cannot read", "{} games RookStudio cannot read", many(left.unread),
                            ui::exactCount(left.unread)));
    std::string out;
    for (const auto& part : parts) out += (out.empty() ? "" : " · ") + part;
    return out;
}

}  // namespace

// ---------------------------------------------------------------------------
// The followed players, kept in the profile

void App::loadChesscom() {
    if (std::exchange(chesscom_loaded_, true)) return;
    std::ifstream in(storage_.root() / "chesscom.json", std::ios::binary);
    if (!in) return;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto players       = chesscom::fromJson(text);
    chesscom_followed_ = std::move(players.followed);
    chesscom_prepared_ = std::move(players.prepared);
}

void App::saveChesscom() {
    try {
        tour::replaceFile(storage_.root() / "chesscom.json",
                          chesscom::toJson({chesscom_followed_, chesscom_prepared_}));
    } catch (const std::exception& e) {
        Console::instance().add(e.what(), true);
    }
}

chesscom::Followed* App::chesscomFollowed(const std::string& player) {
    loadChesscom();
    for (auto& f : chesscom_followed_)
        if (f.name == player) return &f;
    return nullptr;
}

int App::databaseAt(const std::string& folder) {
    auto& entries = shelf().entries();
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (!entries[i].source && !folder.empty() && entries[i].folder.string() == folder) return static_cast<int>(i);
    return -1;
}

// ---------------------------------------------------------------------------
// The months: asked for one at a time, each imported as it comes

void App::startChesscomLookup(const std::string& player) {
    if (chesscom_job_ || player.empty()) return;
    chesscom_months_ = {};
    chesscom_asked_  = false;
    chesscom_player_ = player;
    chesscom_target_ = -2;
    // The games wanted before, for a player followed.
    const auto* followed = chesscomFollowed(player);
    chesscom_choice_     = followed ? followed->choice : chesscom::Choice{};
    chesscom_job_        = std::async(
        std::launch::async, [player, stop = jobs_.cancelFlag()] { return chesscom::fetchMonths(player, stop.get()); });
}

void App::openChesscomSheet(const std::string& player) {
    page_            = Page::Databases;
    db_list_         = false;
    twic_sheet_      = false;
    broadcast_sheet_ = false;
    month_sheet_     = false;
    lumbra_sheet_    = false;
    chesscom_sheet_  = true;
    twic_done_.reset();
    if (player.empty()) return;
    chesscom_name_.fill(0);
    std::copy_n(player.begin(), std::min(player.size(), chesscom_name_.size() - 1), chesscom_name_.begin());
    startChesscomLookup(player);
}

void App::startChesscomNew(const std::string& player) {
    const auto* f = chesscomFollowed(player);
    if (!f || chesscom_new_ || twic_add_) return;
    if (databaseAt(f->database) < 0) {  // its database deleted: the sheet, to choose another
        openChesscomSheet(player);
        return;
    }
    twic_done_.reset();
    ChesscomNew job;
    job.player    = player;
    job.cancel    = jobs_.cancelFlag();
    job.months    = std::async(std::launch::async, [player, etag = f->list_etag, cancel = job.cancel] {
        return chesscom::fetchMonths(player, cancel.get(), etag);
    });
    chesscom_new_ = std::move(job);
}

void App::startChesscomAdd(ChesscomAsk ask, int database, int* target) {
    if (twic_add_ || !shelf_) return;
    TwicAdd add;
    add.title = baseName(ask.player);
    if (!readyFileAdd(add, database, add.title, target)) return;
    if (ask.follow) {
        auto* f = chesscomFollowed(ask.player);
        if (!f) {
            chesscom_followed_.push_back({.name = ask.player});
            f = &chesscom_followed_.back();
        }
        if (f->holds(ask.choice, add.folder.string()))
            f->choice = ask.choice;
        else
            f->restart(ask.choice, add.folder.string());
        saveChesscom();
    }
    add.chesscom = std::move(ask);
    twic_done_.reset();
    twic_add_ = std::move(add);
}

void App::endChesscomAdd(NetFailure failure, bool cancelled) {
    auto& add = *twic_add_;
    auto& ask = *add.chesscom;
    if (add.added > 0) chesscom_ended_.erase(ask.player);  // the games that ended came (#238)
    if (!failure.failed() && !cancelled && ask.follow) {
        if (auto* f = chesscomFollowed(ask.player)) {
            if (!ask.list_etag.empty()) f->list_etag = ask.list_etag;
            f->looked = nowSeconds();
            saveChesscom();
        }
    }
    if (!twic_done_ || !twic_done_->failed()) {  // else a month's import failed: said already
        TwicDone done;
        done.title      = add.title;
        done.index      = add.index;
        done.database   = add.index < shelf_->entries().size() ? shelf_->entries()[add.index].name : std::string();
        done.added      = add.added;
        done.duplicates = add.duplicates;
        done.others     = add.others;
        done.from       = add.from;
        done.download   = std::move(failure);
        twic_done_      = std::move(done);
    }
    twic_done_->cancelled = cancelled;
    ask.newest            = ask.months.empty() ? std::string() : ask.months.back();
    ask.months.erase(ask.months.begin(), ask.months.begin() + static_cast<std::ptrdiff_t>(add.next));
    ask.asked            = {};
    twic_done_->chesscom = std::move(ask);
    twic_add_.reset();
}

void App::chesscomMonthIn() {
    auto& add = *twic_add_;
    auto& ask = *add.chesscom;
    ask.left += ask.answer.month.left;
    if (!ask.follow) return;
    if (auto* f = chesscomFollowed(ask.player)) {
        f->add(ask.months[add.next], ask.answer.etag, ask.answer.month.last);
        saveChesscom();
    }
}

void App::pollChesscom() {
    // A followed player's list of months, then what changed.
    if (chesscom_new_ && isReady(chesscom_new_->months) && shelf_) {
        const auto player = chesscom_new_->player;
        auto got          = chesscom_new_->months.get();
        chesscom_new_.reset();
        const auto* f   = chesscomFollowed(player);
        const int index = f ? databaseAt(f->database) : -1;
        if (index >= 0 && !twic_add_) {
            ChesscomAsk ask;
            ask.player    = player;
            ask.choice    = f->choice;
            ask.follow    = true;
            ask.news      = true;
            ask.list_etag = got.etag;
            if (got.failure.kind == NetFailure::Kind::None) {
                ask.months = chesscom::monthsToAsk(
                    got.unchanged ? std::vector<std::string>(f->months.begin(), f->months.end()) : got.months,
                    f->months);
                startChesscomAdd(std::move(ask), index, nullptr);
            } else {
                TwicDone done;
                done.title     = baseName(player);
                done.index     = static_cast<std::size_t>(index);
                done.cancelled = got.failure.cancelled();
                if (!done.cancelled) done.download = std::move(got.failure);
                done.chesscom = std::move(ask);
                twic_done_    = std::move(done);
            }
        }
    }
    if (!twic_add_ || !twic_add_->chesscom || !shelf_) return;
    auto& add = *twic_add_;
    auto& ask = *add.chesscom;
    if (add.importing || shelf_->import()) return;
    if (ask.asked.valid()) {
        if (!isReady(ask.asked)) return;
        ask.answer = ask.asked.get();
        if (ask.answer.failure.kind != NetFailure::Kind::None) {
            const bool cancelled = ask.answer.failure.cancelled() || add.cancel->load();
            endChesscomAdd(cancelled ? NetFailure{} : std::move(ask.answer.failure), cancelled);
            return;
        }
        if (add.cancel->load()) {
            endChesscomAdd({}, true);
            return;
        }
        if (ask.answer.month.pgn.empty()) {  // not changed, or none of its games wanted
            if (ask.answer.unchanged) ++ask.unchanged;
            chesscomMonthIn();
            ++add.next;
            return;
        }
        auto name = ask.months[add.next];
        std::replace(name.begin(), name.end(), '/', '-');
        const auto file = storage_.root() / "sources" / "chesscom" / fmt::format("{}-{}.pgn", ask.player, name);
        try {
            fs::create_directories(file.parent_path());
            tour::replaceFile(file, ask.answer.month.pgn);
        } catch (const std::exception& e) {
            Console::instance().add(e.what(), true);
            NetFailure failure;
            failure.kind = NetFailure::Kind::Unwritable;
            failure.path = file;
            endChesscomAdd(std::move(failure), false);
            return;
        }
        ask.answer.month.pgn.clear();
        add.files.resize(add.next);
        add.files.push_back(file);
        importIntoDatabase(static_cast<int>(add.index), file, false);
        add.importing = shelf_->import() != nullptr;
        if (!add.importing) twic_add_.reset();  // refused (read-only…): said by the page
        return;
    }
    if (add.cancel->load() || add.next >= ask.months.size()) {
        endChesscomAdd({}, add.cancel->load());
        return;
    }
    // The next month: the newest added before only if it changed, its games left out counted once.
    const auto& month = ask.months[add.next];
    std::string etag;
    int64_t since = 0;
    if (const auto* f = ask.follow ? chesscomFollowed(ask.player) : nullptr; f && f->months.contains(month)) {
        since = f->seen;
        if (month == *f->months.rbegin()) etag = f->etag;
    }
    ask.asked = std::async(std::launch::async,
                           [player = ask.player, month, choice = ask.choice, since, etag, cancel = add.cancel] {
                               return chesscom::fetchMonth(player, month, choice, since, etag, cancel.get());
                           });
}

// ---------------------------------------------------------------------------
// The sheet

void App::drawChesscomSheet() {
    auto& s = shelf();
    loadChesscom();
    if (chesscom_job_ && isReady(*chesscom_job_)) {
        chesscom_months_ = chesscom_job_->get();
        chesscom_job_.reset();
        chesscom_asked_ = true;
    }
    ui::beginCard("chesscom_sheet");
    ImGui::TextUnformatted("chess.com");
    ImGui::SameLine(0, px(10));
    ImGui::TextDisabled("%s", TR("a player's games, from its public API, without an account"));
    ui::topic(guide::topics::ChessCom);
    ImGui::SetNextItemWidth(px(260));
    const bool enter =
        ImGui::InputTextWithHint("##chesscom_name", TR("The player's name on chess.com"), chesscom_name_.data(),
                                 chesscom_name_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const auto key = chesscom::playerKey(chesscom_name_.data());
    ImGui::BeginDisabled(key.empty() || chesscom_job_.has_value());
    if (ImGui::Button(TR("Look up")) || (enter && !key.empty())) startChesscomLookup(key);
    ImGui::EndDisabled();
    const auto& listed = chesscom_months_.months;
    if (chesscom_job_) {
        ImGui::TextDisabled("%s", TR("Asking chess.com for the player's months…"));
    } else if (chesscom_months_.failure.failed()) {
        // A 404 (no such player) has nothing to try again; an outage or the pause, the same lookup (#141).
        const auto& failure = chesscom_months_.failure;
        ImGui::PushTextWrapPos();
        drawRepairNotice(
            netNotice(failure, chesscom::monthsSaid(failure), retryState(Retry::ChesscomMonths, failure.host),
                      failure.kind == NetFailure::Kind::NotFound ? Notice::Level::Warning : Notice::Level::Error),
            "chesscom_months");
        ImGui::PopTextWrapPos();
    } else if (chesscom_asked_ && listed.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", TR("This player has no game on chess.com."));
    } else if (!listed.empty()) {
        ImGui::TextUnformatted(trn("{}: {} month of games, from {} to {}", "{}: {} months of games, from {} to {}",
                                   static_cast<int>(listed.size()), chesscom_player_, listed.size(), listed.front(),
                                   listed.back())
                                   .c_str());
        // The user's own account: the same setting as Settings › Your names (#235).
        bool mine = chesscomMine(chesscom_player_);
        if (ImGui::Checkbox(TR("It is me: these games count as mine (reviews, exercises, repertoire)"), &mine))
            setChesscomMine(chesscom_player_, mine);
        // The games wanted.
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Time controls"));
        static const char* speeds[] = {N_("Bullet"), N_("Blitz"), N_("Rapid"), N_("Daily")};
        for (std::size_t i = 0; i < chesscom_choice_.speeds.size(); ++i) {
            ImGui::SameLine(0, px(14));
            ImGui::Checkbox(fmt::format("{}##chesscom_speed", TR(speeds[i])).c_str(), &chesscom_choice_.speeds[i]);
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Daily: the games played at days a move."));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Variants"));
        ImGui::SameLine(0, px(14));
        ImGui::Checkbox(TR("Chess960, crazyhouse, king of the hill, three-check"), &chesscom_choice_.variants);
        // Into which database: the followed player's, or one of their name.
        auto* followed      = chesscomFollowed(chesscom_player_);
        const auto& entries = s.entries();
        const auto new_name = baseName(chesscom_player_);
        if (chesscom_target_ == -2 || chesscom_target_ >= static_cast<int>(entries.size())) {
            chesscom_target_ = followed ? databaseAt(followed->database) : -1;
            for (std::size_t i = 0; i < entries.size() && chesscom_target_ < 0; ++i)
                if (!entries[i].source && entries[i].name == new_name) chesscom_target_ = static_cast<int>(i);
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Into"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(360));
        const auto offer   = trf("A new database, “{}”", new_name);
        const auto current = chesscom_target_ >= 0 ? entries[static_cast<std::size_t>(chesscom_target_)].name : offer;
        if (ImGui::BeginCombo("##chesscom_into", current.c_str())) {
            if (ImGui::Selectable(offer.c_str(), chesscom_target_ < 0)) chesscom_target_ = -1;
            for (std::size_t i = 0; i < entries.size(); ++i) {
                if (entries[i].source) continue;
                if (ImGui::Selectable(fmt::format("{}##chesscom_db{}", entries[i].name, i).c_str(),
                                      chesscom_target_ == static_cast<int>(i)))
                    chesscom_target_ = static_cast<int>(i);
            }
            ImGui::EndCombo();
        }
        // The months not there yet, for these games into this database.
        const auto folder =
            chesscom_target_ >= 0 ? entries[static_cast<std::size_t>(chesscom_target_)].folder.string() : std::string();
        const bool holds  = followed && followed->holds(chesscom_choice_, folder);
        const auto added  = holds ? followed->months : std::set<std::string>{};
        const auto wanted = chesscom::monthsToAsk(listed, added);
        if (!added.empty())
            ImGui::TextDisabled("%s", trn("{} month added before; the newest is asked for again, it may have grown.",
                                          "{} months added before; the newest is asked for again, it may have grown.",
                                          static_cast<int>(added.size()), added.size())
                                          .c_str());
        else if (followed && !followed->months.empty())
            ImGui::TextDisabled("%s", TR("Every month is asked for again; a game already there is not added twice."));
        // Followed: unticked, the player leaves the followed sources; their games stay.
        bool follow = followed || chesscom_follow_;
        if (ImGui::Checkbox(
                trf("Follow {}: under the list of databases, to look for their new games", chesscom_player_).c_str(),
                &follow)) {
            chesscom_follow_ = follow;
            if (!follow && followed) {
                std::erase_if(chesscom_followed_, [&](const auto& f) { return f.name == chesscom_player_; });
                saveChesscom();
            }
        }
        if (!chesscom_choice_.any()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", TR("Tick a time control at least."));
        } else {
            ImGui::BeginDisabled(wanted.empty() || twic_add_.has_value() || chesscom_new_.has_value() ||
                                 s.import() != nullptr);
            if (ImGui::Button(trn("Download and add {} month", "Download and add {} months",
                                  static_cast<int>(wanted.size()), wanted.size())
                                  .c_str())) {
                ChesscomAsk ask;
                ask.player    = chesscom_player_;
                ask.choice    = chesscom_choice_;
                ask.months    = wanted;
                ask.follow    = follow;
                ask.list_etag = chesscom_months_.etag;
                startChesscomAdd(std::move(ask), chesscom_target_, &chesscom_target_);
                chesscom_sheet_ = !twic_add_.has_value();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Close##chesscom"))) chesscom_sheet_ = false;
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("What leaves the machine: the player's name and the requests for their months, to "
                                 "api.chess.com, one at a time; no account, nothing of you."));
    ImGui::PopTextWrapPos();
    ui::endCard();
}

// ---------------------------------------------------------------------------
// The games coming in, the report

bool App::drawChesscomWork(const std::string& player, bool words) {
    std::shared_ptr<std::atomic<bool>> cancel;
    std::string doing;
    if (chesscom_new_ && (player.empty() || chesscom_new_->player == player)) {
        doing  = TR("Asking chess.com…");
        cancel = chesscom_new_->cancel;
    } else if (twic_add_ && twic_add_->chesscom && (player.empty() || twic_add_->chesscom->player == player)) {
        const auto& ask = *twic_add_->chesscom;
        const auto at   = std::min(twic_add_->next + 1, ask.months.size());
        doing           = words ? trf("Downloading: month {} of {}. The games go into the database as they come.", at,
                                      ask.months.size())
                                : trf("Month {} of {}…", at, ask.months.size());
        cancel          = twic_add_->cancel;
    }
    if (!cancel) return false;
    ImGui::TextDisabled("%s", doing.c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Cancel"))) {
        cancel->store(true);
        if (twic_add_ && twic_add_->importing) shelf().cancelImport();
    }
    return true;
}

void App::drawChesscomReport() {
    const auto& d   = *twic_done_;
    const auto& ask = *d.chesscom;
    // Said last, kept now: a Try again takes the report away.
    const auto left = ask.left.total() > 0 ? trf("Left out: {}.", leftOutSaid(ask.left)) : std::string();
    ImGui::TextUnformatted(d.title.c_str());
    ImGui::PushTextWrapPos();
    if (d.download.failed()) {
        auto said = siteSentence(d.download, "chess.com");
        if (said.empty()) said = trf("The games could not be added: {}.", describe(d.download));
        drawRepairNotice(netNotice(d.download, said + " " + TR("The games already added are untouched."),
                                   retryState(Retry::FileAdd, d.download.host)),
                         "chesscom_report");
    } else if (!d.error.empty()) {
        auto said = d.error;
        said.said = trf("The games could not be added: {}", d.error.said);
        drawRepairNotice(storeNotice(said, static_cast<int>(d.index),
                                     d.index < shelf().entries().size() ? shelf().entries()[d.index].folder
                                                                        : std::filesystem::path()),
                         "chesscom_report");
    } else {
        if (d.cancelled)
            ImGui::TextUnformatted(TR("Cancelled: the games that came stay in the database."));
        else if (ask.news && d.added == 0 && ask.unchanged > 0 && ask.months.empty() && ask.left.total() == 0)
            ImGui::TextUnformatted(trf("Nothing new: {} has not changed.", ask.newest).c_str());
        else if (ask.news && d.added == 0)
            ImGui::TextUnformatted(TR("Nothing new: the database has these games already."));
        if (d.added > 0 || (!ask.news && !d.cancelled)) {
            ui::inlineIcon(ui::Icon::Check, ui::GOOD);
            ImGui::SameLine();
            auto added = ask.news
                             ? trn("{} new game added.", "{} new games added.", many(d.added), ui::exactCount(d.added))
                             : trn("{} game added.", "{} games added.", many(d.added), ui::exactCount(d.added));
            if (!ask.news && d.duplicates > 0)
                added += " " + trn("{} was there already.", "{} were there already.", many(d.duplicates),
                                   ui::exactCount(d.duplicates));
            ImGui::TextUnformatted(added.c_str());
        }
    }
    if (!left.empty()) ImGui::TextDisabled("%s", left.c_str());
    if (twic_done_ && !d.failed() && d.added > 0 && chesscomMine(ask.player)) {
        ImGui::TextUnformatted(TR("These are your games: once reviewed, their mistakes become exercises."));
        ui::sameLineOrWrap(TR("My mistakes as exercises ›"));
        if (ImGui::SmallButton(TR("My mistakes as exercises ›"))) training_->showTrainingPage(TrainingPart::Mistakes);
    }
    ImGui::PopTextWrapPos();
}

}  // namespace fcg
