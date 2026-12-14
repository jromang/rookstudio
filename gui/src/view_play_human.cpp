// The human-like opponent (#129, mockup M28; Maia-3 in place of Maia 1 since #252, mockup M31, Main and Picker): the
// opponent's way of playing on the Play page (its chips and what each does), Maia-3's rating card in place of the
// strength (a slider from 600 to 2600 by 50, ← → by 50, "At your level"), its thinking time, Maia-3 offered in place
// while the profile has none (Enter downloads the 5M, then the same Enter plays), the practical chances' weighting,
// and Maia-3's card in the engine picker of the Engines page (its models, Maia 1's networks no longer used and moved to
// the trash once shown). The files and their download are maia_play.hpp's; what leaves the machine: the file asked of
// huggingface.co, at the click (R16), nothing else.

#include <algorithm>
#include <cmath>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "endgames.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "maia_play.hpp"
#include "play_rules.hpp"
#include "tablebases.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::chip;
using ui::wrapped;

// "21 MB", "11.6 MB": decimal megabytes, the language's decimal mark.
std::string megabytes(uint64_t bytes, int decimals) {
    return trf("{} MB", i18n::decimalText(static_cast<double>(bytes) / 1e6, decimals));
}

// A thinking time as the card says it: "0.4 s", "4.5 s", "1 min 05 s".
std::string thinkText(int64_t ms) {
    if (ms < 10000) return trf("{} s", i18n::decimalText(static_cast<double>(ms) / 1000.0, 1));
    return ui::formatDuration(static_cast<double>(ms) / 1000.0);
}

void progressBar(float fraction, float width) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float h   = px(6);
    const float y   = at.y + (ImGui::GetFrameHeight() - h) / 2;
    auto* dl        = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + width, y + h), ImGui::GetColorU32(ImGuiCol_FrameBg), h / 2);
    if (fraction > 0)
        dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + width * std::min(1.0f, fraction), y + h), ui::ACCENT, h / 2);
    ImGui::Dummy(ImVec2(width, ImGui::GetFrameHeight()));
}

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void title(const char* text, float scale = 1.0f) {
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * scale);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

// What a model of Maia-3 gives, as the picker's card says it (measured: #252's study and its first part, one core of
// a release build); empty for a model this program does not describe.
std::string modelText(const std::string& model) {
    if (model == "5M")
        return TR(
            "The default model, a move in about 13 ms on one core: it predicts the move players chose 2 to 4.5 "
            "percentage points more often than Maia 1.");
    if (model == "23M")
        return TR(
            "A little closer to players still (it predicts their move 0.5 to 2 percentage points more often than the "
            "5M), a move in about 50 ms.");
    return {};
}

}  // namespace

// ---------------------------------------------------------------------------
// The rating

std::optional<int> App::lichessRapidRating() const {
    if (!lichess_account_ || !lichess_profile_.value) return std::nullopt;
    for (const auto& speed : lichess_profile_.value->speeds)
        if (speed.key == "rapid" && speed.games > 0 && speed.rating > 0) return speed.rating;
    return std::nullopt;
}

int App::humanRating() { return playMaiaRating(playSettings().band, ratingAgainstEngines(), lichessRapidRating()); }

int App::humanOpponentRating() {
    return maiaOpponentRating(ratingAgainstEngines(), lichessRapidRating(), humanRating());
}

// ---------------------------------------------------------------------------
// The models in the profile, and their download

const catalogue::NetworkSet* App::maia3Catalogue() {
    readPickerCatalogue(false);
    return maia3Set(picker_.catalogue);
}

bool App::maia3Present() {
    auto& m = maia_;
    if (!m.used) {
        m.used = maia3Used(storage_.root()).value_or(std::filesystem::path());
        m.models.reset();
    }
    return !m.used->empty();
}

std::string App::maia3Model() {
    const auto* set = maia3Catalogue();
    if (!maia3Present()) {
        const auto* first = set ? maia3Default(*set) : nullptr;
        return first ? first->model : std::string(MAIA3_COUNTED_DEFAULT);
    }
    const auto file = maia_.used->filename().string();
    if (set)
        for (const auto& f : set->files)
            if (f.asset == file) return f.model;
    // A file the catalogue does not name: the network's own size, as a game says it.
    const auto net = maia3Network(storage_.root());
    return net ? net->size() : std::string();
}

void App::downloadMaia3Model(const catalogue::NetworkFile& file) {
    auto& m = maia_;
    if (m.job.valid()) return;
    const auto* set = maia3Catalogue();
    if (!set) {
        m.result       = TR("The catalogue has no Maia-3 models: try again once RookStudio has read it.");
        m.result_error = true;
        return;
    }
    m.result.clear();
    m.result_error = false;
    m.result_file.clear();
    m.downloading = file.model;
    m.progress    = std::make_shared<DownloadProgress>();
    m.cancel      = std::make_shared<std::atomic<bool>>(false);
    m.job         = std::async(std::launch::async,
                               [profile = storage_.root(), set = *set, file, progress = m.progress, cancel = m.cancel] {
                           return downloadMaia3(profile, set, file, progress.get(), cancel.get());
                               });
}

void App::pollMaiaDownload() {
    auto& m = maia_;
    if (!isReady(m.job)) return;
    const auto r = m.job.get();
    m.used.reset();  // what is in the profile now
    m.models.reset();
    if (r.cancelled) {
        m.result       = TR("Stopped: what came is kept, the next try goes on from there.");
        m.result_error = false;
    } else if (!r.ok) {
        m.result       = trf("The download stopped: {}", r.error);
        m.result_error = true;
        m.result_file  = r.net.path;
    } else {
        m.result       = trf("Maia-3 {} is in your profile: its SHA-256 checked.", r.model);
        m.result_error = false;
    }
}

void App::drawMaia3Download(const catalogue::NetworkFile* file, bool enter) {
    auto& m         = maia_;
    const auto* set = maia3Catalogue();
    if (!set) return;
    pollMaiaDownload();
    if (m.job.valid()) {
        if (ImGui::Button(TR("Cancel##maia"))) *m.cancel = true;
        ImGui::SameLine();
        const auto size = m.progress->size.load();
        const float fraction =
            size > 0 ? static_cast<float>(static_cast<double>(m.progress->bytes.load()) / static_cast<double>(size))
                     : 0.0f;
        progressBar(fraction, std::max(px(80), ImGui::GetContentRegionAvail().x * 0.3f));
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", trf("Maia-3 {} · downloaded at {} %, checked on arrival", m.downloading,
                                      static_cast<int>(fraction * 100))
                                      .c_str());
    } else if (file && !std::filesystem::is_regular_file(maia3File(storage_.root(), *file))) {
        const bool pressed = enter && keyboard::plain() && keyboard::enterPressed();
        const auto label   = enter ? fmt::format("{} · {}", TR("Download"), TR("Enter"))
                                   : trf("Download · {}", megabytes(file->size, 0));
        if (ui::primaryButton(fmt::format("{}###maia_download", label).c_str()) || pressed) downloadMaia3Model(*file);
        if (enter) {
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", TR("then Play, with the same Enter"));
        }
        ImGui::PushTextWrapPos();
        wrapped(trf("From {}, nothing else is sent.", set->source()), true);
        ImGui::PopTextWrapPos();
    }
    if (!m.job.valid() && !m.result.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::PushStyleColor(ImGuiCol_Text, m.result_error ? ui::BAD : ui::GOOD);
        wrapped(m.result);
        ImGui::PopStyleColor();
        if (m.result_error) ui::pathTooltip(m.result_file);
        ImGui::PopTextWrapPos();
    }
}

void App::drawMaiaOffer(bool enter) {
    const auto* set = maia3Catalogue();
    if (!set) return;
    const auto* file = maia3Default(*set);
    if (!file) return;
    ui::beginTinted("##maia_offer", ui::ACCENT);
    ImGui::PushTextWrapPos();
    if (!maia3Present() || maia_.job.valid()) {
        title(TR("Maia-3 needs a single download"));
        wrapped(trf("The {} model: {}, {}, from its authors' page ({}) on Hugging Face, checked on arrival; never "
                    "shipped with the program. No graphics card needed.",
                    file->model, megabytes(file->size, 0), set->licence, set->authors),
                true);
    }
    ImGui::PopTextWrapPos();
    drawMaia3Download(file, enter);
    ImGui::PushTextWrapPos();
    if (set->files.size() > 1) {
        const auto& larger = set->files.back();
        wrapped(trf("A larger model ({}, {}, a little closer to the players) is in Engines › Popular engines.",
                    larger.model, megabytes(larger.size, 0)),
                true);
    }
    ImGui::PopTextWrapPos();
    ui::endTinted();
}

// ---------------------------------------------------------------------------
// The Play page

void App::drawPlayWay(PlaySettings& s, bool& changed) {
    // F1: the section of the way chosen, and over each chip its own.
    const auto way_topic = [](PlayWay way) {
        switch (way) {
            case PlayWay::Human:
                return guide::topics::HumanLike;
            case PlayWay::Practical:
                return guide::topics::PracticalChances;
            case PlayWay::Tactics:
                return guide::topics::TacticsLeft;
            case PlayWay::Engine:
                break;
        }
        return guide::topics::PlayEngine;
    };
    const ui::TopicRegion topic(way_topic(s.way));
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Its way of playing"));
    ImGui::PopFont();
    bool first = true;
    for (const auto& w : playWays()) {
        const char* label = TR(w.label);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label).x + px(24), px(4));
        first = false;
        // The rules (#215): a way of chess's own greyed in a variant (Maia in Chess960 too), with why.
        const auto off = wayOff(s.rules, w.way);
        ImGui::BeginDisabled(!off.empty());
        if (chip(label, s.way == w.way && off.empty(), fmt::format("play_way{}", static_cast<int>(w.way)).c_str()) &&
            s.way != w.way) {
            s.way   = w.way;
            changed = true;
        }
        ImGui::EndDisabled();
        if (!off.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", off.c_str());
        ui::topic(way_topic(w.way));  // after its tooltip, which it ends with "F1: more in the guide"
    }
    ImGui::PushTextWrapPos();
    wrapped(TR(playWayInfo(s.way).text));
    ImGui::PopTextWrapPos();
    if (s.way == PlayWay::Tactics) drawPlayTactics(s, changed);  // the kind and how many (#216)
}

void App::drawPlayHumanRating(PlaySettings& s, bool& changed) {
    const ui::TopicRegion topic(guide::topics::HumanLike);
    ui::beginCard("##play_strength");
    const int rating = humanRating();
    // Its rating, large, and what it is.
    ImGui::AlignTextToFramePadding();
    title(TR("Its rating"));
    ImGui::SameLine(0, px(10));
    ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
    title(std::to_string(rating).c_str(), 1.5f);
    ImGui::PopStyleColor();
    ImGui::SameLine(0, px(10));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", trf("a Lichess blitz rating, from {} to {}", MAIA_RATING_LOW, MAIA_RATING_HIGH).c_str());
    // The slider, by 50; ← and → by 50 too, unless a field is typed in.
    int value = rating;
    ImGui::SetNextItemWidth(-1);
    const bool moved   = ImGui::SliderInt("##maia_rating", &value, MAIA_RATING_LOW, MAIA_RATING_HIGH, "");
    const bool focused = ImGui::IsItemFocused();
    tip(trf("The rating, by {}: ← and → move it by {} too.", MAIA_RATING_STEP, MAIA_RATING_STEP));
    const auto& io = ImGui::GetIO();
    int step       = 0;
    if (!io.WantTextInput && keyboard::plain() && (focused || !ImGui::IsAnyItemActive())) {
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) step = -1;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) step = 1;
    }
    if (step != 0) {
        s.band  = maiaRating(rating + step * MAIA_RATING_STEP);
        changed = true;
    } else if (moved && maiaRating(value) != rating) {
        s.band  = maiaRating(value);
        changed = true;
    }
    // At your level (#217, point 17): the rating proposed, which follows the user's.
    drawPlayHumanLevelChip(s, changed);
    ImGui::SameLine(0, px(8));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", trf("or the slider; ← → by {} on the keyboard", MAIA_RATING_STEP).c_str());
    ImGui::PushTextWrapPos();
    // Its opponent's rating (point 5).
    const auto engines = ratingAgainstEngines();
    const auto rapid   = lichessRapidRating();
    wrapped(engines ? trf("It knows yours too: your rating against engines ({}) is given to it as its opponent's.",
                          *engines)
            : rapid ? trf("It knows yours too: your Lichess rapid rating ({}) is given to it as its opponent's, until "
                          "you have a rating against engines.",
                          *rapid)
                    : trf("It knows yours too: it is given your rating against engines as its opponent's (else your "
                          "Lichess rapid rating); while you have neither, its own ({}).",
                          rating),
            true);
    ImGui::PopTextWrapPos();
    ui::endCard();
}

void App::drawPlayHumanTime(const PlaySettings& s) {
    const ui::TopicRegion topic(guide::topics::HumanLike);
    ui::beginCard("##play_think");
    title(TR("Its thinking time"));
    ImGui::PushTextWrapPos();
    wrapped(
        TR("Like a player: quickly when its move goes without saying, longer when it hesitates between several, "
           "from its share of its clock (the time left divided by the moves to go, 30 when they are not counted, "
           "plus most of its increment); less in the first six moves, and varied from one move to the next."));
    // What that gives at the time control chosen, its clock full, past the first moves.
    const auto clock  = playClocks(s, true)[1];
    const auto full   = clockStartMs(clock);
    const auto sure   = humanThinkMs(clock, 0, full, 1.0, HUMAN_THINK_OPENING + 1, 1.0);
    const auto unsure = humanThinkMs(clock, 0, full, 0.0, HUMAN_THINK_OPENING + 1, 1.0);
    wrapped(trf("At {}: about {} for a move it is sure of, up to {} when it hesitates.", timeControlText(clock),
                thinkText(sure), thinkText(unsure)),
            true);
    wrapped(TR("Never more than a quarter of its clock; “Move now” (Alt+M) has it play at once."), true);
    ImGui::PopTextWrapPos();
    ui::endCard();
}

// ---------------------------------------------------------------------------
// An engine playing for practical chances (#129, point 5)

void App::drawPlayChances(const EngineEntry& engine, bool enter) {
    const ui::TopicRegion topic(guide::topics::PracticalChances);
    ui::beginCard("##play_strength");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Its strength"));
    ImGui::PopFont();
    ImGui::PushTextWrapPos();
    wrapped(
        TR("Full strength: it does not try to play worse, only to choose, among the moves that are as good, the "
           "hardest one for you."));
    const int rating  = humanRating();
    const bool weighs = maia3Present();
    if (weighs)
        wrapped(trf("Your replies are weighed by Maia-3 at {}: each by the share of the players of {} who would play "
                    "it.",
                    rating, rating),
                true);
    wrapped(TR("Its time: what it would take for the move anyway, a third to find the moves as good as its best (10 "
               "lines at most), the rest to weigh your replies to 8 of them at most; with 5 pieces or fewer and the "
               "tables on your disk, an instant. It does not think on your time."),
            true);
    const bool lines = std::any_of(engine.uci_options.begin(), engine.uci_options.end(), [](const UciOptionInfo& o) {
        return o.name == "MultiPV" && o.type == "spin" && o.max != "1";
    });
    if (!lines) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        wrapped(
            trf("{} has no MultiPV setting: it cannot list the moves as good as its best, and plays its best "
                "move. An engine of the picker has one (Gaia, Stockfish…).",
                engine.name));
        ImGui::PopStyleColor();
    }
    ImGui::PopTextWrapPos();
    // Without Maia-3 each reply counts one, and a direct threat weighs too much (a pawn attacking a knight: 39 replies
    // of 42 "losing"): Maia-3 offered in place, as the human-like opponent offers it (R7, R13). Nothing is downloaded
    // before that gesture.
    const auto* set = maia3Catalogue();
    if (!weighs && set && maia3Default(*set)) {
        ImGui::Dummy(ImVec2(0, px(2)));
        ui::beginTinted("##chances_maia", ui::ACCENT);
        ImGui::PushTextWrapPos();
        wrapped(
            trf("Weighed by Maia-3 at your rating ({}), your replies count by how often players of your level play "
                "them; without it each counts one, and a direct threat weighs too much.",
                rating));
        ImGui::PopTextWrapPos();
        drawMaia3Download(maia3Default(*set), enter);
        ui::endTinted();
    } else if (!maia_.result.empty() || maia_.job.valid()) {
        drawMaia3Download(nullptr, false);  // how the download ended
    }
    ui::endCard();
}

void App::chancesSetup(BoardMatchSetup& setup) {
    auto& c = setup.chances;
    c.on    = true;
    // The user's replies weighed by Maia-3 at their rating, when it is in the profile; nothing is downloaded for it.
    if (maia3Present()) {
        c.maia        = maia3Network(storage_.root());
        c.maia_rating = humanRating();
    }
    // The disk's tables, from the game's thread under their lock: not while a tournament of this process holds them.
    const auto paths = endgameTablesPaths();
    if (!paths.empty() && diskTablesPieces() >= 3) {
        c.tables_off = chances_tables_off_;
        c.tables_off->store(diskTablesLocked());
        c.tables = [paths](const chess::Board& board) -> std::optional<lichess::Tablebase> {
            const auto lock = lockSyzygy();
            return probeDiskTables(board, paths, false);
        };
    }
}

// ---------------------------------------------------------------------------
// The engine picker's card

void App::drawMaiaPickerCard() {
    const ui::TopicRegion topic(guide::topics::HumanLike);
    const auto* set = maia3Catalogue();
    if (!set) return;
    auto& m = maia_;
    pollMaiaDownload();
    (void)maia3Present();
    if (!m.models) {
        m.models.emplace();
        for (const auto* f : maia3Models(storage_.root(), *set)) m.models->push_back(f->model);
    }
    if (!m.maia1) m.maia1 = maia1Networks(storage_.root());
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(ui::CARD_BG));
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(14), px(12)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(10));
    if (m.scroll > 0) {
        ImGui::SetScrollHereY(0.0f);  // a few frames: the engines' cards above it take their height first
        --m.scroll;
    }
    ImGui::BeginChild("##maia_card", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY,
                      ImGuiWindowFlags_NoScrollbar);
    // Its name, its authors and licence, what it is.
    title(set->name.c_str(), 1.08f);
    ImGui::SameLine();
    ImGui::TextColored(ui::MUTED4, "%s",
                       trf("{} · {} · an opponent that plays as Lichess players do, from {} to {}", set->authors,
                           set->licence, MAIA_RATING_LOW, MAIA_RATING_HIGH)
                           .c_str());
    // Its models: their size, what each gives, downloaded and used, or their download.
    const auto used = m.used && !m.used->empty() ? m.used->filename().string() : std::string();
    if (ImGui::BeginTable("##maia_models", 4, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn(TR("Model"), ImGuiTableColumnFlags_WidthFixed, px(64));
        ImGui::TableSetupColumn(TR("Size"), ImGuiTableColumnFlags_WidthFixed, px(64));
        ImGui::TableSetupColumn(TR("What it gives"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("##maia_state", ImGuiTableColumnFlags_WidthFixed, px(170));
        ImGui::TableHeadersRow();
        for (const auto& f : set->files) {
            ImGui::PushID(f.asset.c_str());
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            title(f.model.c_str());
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(megabytes(f.size, 0).c_str());
            ImGui::TableNextColumn();
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted(modelText(f.model).c_str());
            ImGui::PopTextWrapPos();
            ImGui::TableNextColumn();
            const bool have = std::find(m.models->begin(), m.models->end(), f.model) != m.models->end();
            if (have) {
                ImGui::AlignTextToFramePadding();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::GOOD), "%s",
                                   used == f.asset ? TR("Downloaded · used") : TR("Downloaded"));
                if (used != f.asset) tip(TR("Not used: the larger model in your profile plays."));
            } else if (m.job.valid() && m.downloading == f.model) {
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("%s", TR("Downloading…"));
            } else {
                ImGui::BeginDisabled(m.job.valid());
                if (ImGui::Button(TR("Download##maia_model"))) downloadMaia3Model(f);
                ImGui::EndDisabled();
                tip(trf("From {}, at the revision RookStudio names, checked by its SHA-256; nothing else is sent.",
                        set->source()));
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos(0);
    ImGui::TextColored(ui::MUTED4, "%s",
                       TR("The model used: the largest downloaded. The weights come from their authors' page on "
                          "Hugging Face, at a fixed revision, checked by their SHA-256; they are not shipped with "
                          "RookStudio, which computes the network with its own code. No graphics card needed."));
    ImGui::PopTextWrapPos();
    // A download under way, or how it (or the removal of Maia 1's networks) ended.
    if (m.job.valid() || !m.result.empty()) drawMaia3Download(nullptr, false);
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
    // Maia 1's networks, no longer used (point 7).
    if (!m.maia1->empty()) {
        ImGui::Dummy(ImVec2(0, px(6)));
        drawMaia1Removal();
        if (m.show_remove > 0) {
            ImGui::SetScrollHereY(1.0f);  // the picker's: the card's end in view
            --m.show_remove;
        }
    }
}

void App::drawMaia1Removal() {
    auto& m = maia_;
    ui::beginCard("##maia1_card");
    ImGui::PushTextWrapPos(0);
    ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
    title(TR("Maia 1's networks, which are no longer used"));
    ImGui::PopStyleColor();
    uint64_t bytes = 0;
    for (const auto& n : *m.maia1) bytes += n.bytes;
    wrapped(
        trn("{} network of Maia 1 ({}), downloaded before Maia-3: RookStudio no longer uses it. Your games against "
            "“Maia 1500” stay as they are in your databases.",
            "{} networks of Maia 1 ({}), downloaded before Maia-3: RookStudio no longer uses them. Your games "
            "against “Maia 1500” stay as they are in your databases.",
            m.maia1->size(), m.maia1->size(), megabytes(bytes, 1)));
    if (!m.removing) {
        if (ImGui::Button(TR("Remove them…##maia1"))) {
            m.removing    = true;
            m.show_remove = 10;  // the files and the buttons brought into view once drawn
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("shows the files and their size before moving them to the trash"));
    } else {
        // What goes, said before it goes (R5): each file and its size, then the trash.
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        wrapped(TR("To the trash, the folder networks/maia of your profile and its files:"));
        ImGui::PopStyleColor();
        ui::pathTooltip(maia1Folder(storage_.root()));
        for (const auto& n : *m.maia1)
            ImGui::TextDisabled("%s",
                                fmt::format("{} · {}", n.file.filename().string(), megabytes(n.bytes, 2)).c_str());
        if (ImGui::Button(TR("Move them to the trash##maia1"))) {
            std::string error;
            if (!removeMaia1Networks(storage_.root(), error)) {
                m.result       = trf("Maia 1's networks stay where they are: {}", error);
                m.result_error = true;
            } else {
                m.result       = TR("Maia 1's networks are in the trash, where they can be put back from.");
                m.result_error = false;
            }
            m.maia1.reset();
            m.removing = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(TR("Keep them##maia1")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) m.removing = false;
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
}

}  // namespace fcg
