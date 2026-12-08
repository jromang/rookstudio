// A video made elsewhere, attached to the Board's game and synced to its moves (#186, mockup M24, board "Lesson",
// points 16 and 17). "Attach a video…" (Ctrl+K, the notation's menu) opens the system's file dialog, then a card in the
// page says the file's name, size and length, and offers to copy it beside the database (Enter) or to leave it where it
// is; the game's media folder (study/game_media.hpp) then holds media.json, and the game a [Media] tag. The panel sits
// above the column's tabs, 16:9 at the column's width, about 40 % of the window high at most, folded by its title; the
// controls are under the board (−10 s, play and the time, +10 s, 1× · 1.5×, the timeline with a tick at each mark),
// Space playing and pausing while it is there, Shift+← Shift+→ ten seconds. "Sync to the moves" on, a click on a move
// or → marks it at the video's time ("▶ 6:40" before it in the notation, a right click takes it off); off and playing,
// the board goes to the latest mark passed, and a click on a marked move goes to its time. Closed during the user's own
// online game (R17), paused when the Board is not shown.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/game_media.hpp>
#include <study/game_tree.hpp>
#include <tour/files.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "game_compare.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "renderer.hpp"
#include "ui.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::string pathText(const fs::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

// A path from UTF-8 text (a file dialog's, media.json's).
fs::path utf8Path(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }

// A command's key as the controls write it: "Shift+←" rather than ImGui's "Shift+LeftArrow".
std::string keyText(const char* id) {
    auto text = keys::name(id);
    for (const auto& [from, to] : {std::pair<std::string_view, std::string_view>{"LeftArrow", "←"},
                                   {"RightArrow", "→"},
                                   {"UpArrow", "↑"},
                                   {"DownArrow", "↓"}})
        if (const auto at = text.find(from); at != std::string::npos) text.replace(at, from.size(), to);
    return text;
}

// media/known.json of the profile, once.
void loadKnownMedia(std::map<std::string, fs::path>& known, bool& loaded, const fs::path& profile) {
    if (loaded) return;
    loaded = true;
    std::ifstream in(profile / "media" / "known.json", std::ios::binary);
    if (!in) return;
    const auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_object())
        for (const auto& [key, value] : j.items())
            if (value.is_string()) known[key] = utf8Path(value.get<std::string>());
}

// "512 MB", "3.4 GB", "820 KB".
std::string sizeText(uint64_t bytes) {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 1024.0) return fmt::format("{:.1f} GB", mb / 1024.0);
    if (mb >= 10.0) return fmt::format("{:.0f} MB", mb);
    if (mb >= 1.0) return fmt::format("{:.1f} MB", mb);
    return fmt::format("{} KB", std::max<uint64_t>(1, bytes / 1024));
}

// The controls' time: "06:40", "1:02:05".
std::string controlTime(double seconds) {
    const auto s = static_cast<long long>(std::max(0.0, std::floor(seconds + 1e-6)));
    if (s >= 3600) return fmt::format("{}:{:02}:{:02}", s / 3600, s / 60 % 60, s % 60);
    return fmt::format("{:02}:{:02}", s / 60, s % 60);
}

// What the panel's marks are found in: the game's moves, its lines and where they start.
std::size_t treeKey(const GameTree& tree) {
    std::size_t h   = 1469598103934665603ULL;
    const auto mix  = [&](std::size_t v) { h = (h ^ v) * 1099511628211ULL; };
    const auto line = [&](const std::vector<ReplayMove>& moves) {
        mix(moves.size());
        for (const auto& m : moves) mix(std::hash<std::string>{}(m.san));
    };
    line(tree.main.moves);
    for (const auto& v : tree.variations) {
        mix(static_cast<std::size_t>(v.parent + 2) * 31 + static_cast<std::size_t>(v.from));
        line(v.moves);
    }
    return h;
}

// The move leading to position `ply` of `line`, numbered: "12…h6".
std::string moveLabel(const GameTree& tree, bool chess960, int line, int ply) {
    if (ply <= 0) return {};
    return numberedPly(lineOf(tree, line), chess960, static_cast<std::size_t>(ply));
}

// A file copied in blocks, its progress told and its cancel heard: into `to` + ".part", renamed once whole.
std::string copyFile(const fs::path& from, const fs::path& to, const std::atomic<bool>& cancel,
                     std::atomic<uint64_t>& done) {
    std::ifstream in(from, std::ios::binary);
    if (!in) return trf("“{}” cannot be read.", pathText(from));
    auto part = to;
    part += ".part";
    std::ofstream out(part, std::ios::binary | std::ios::trunc);
    if (!out) return trf("“{}” cannot be written.", pathText(part));
    std::vector<char> block(1 << 20);
    while (in) {
        if (cancel) {
            out.close();
            std::error_code ec;
            fs::remove(part, ec);
            return TR("Cancelled.");
        }
        in.read(block.data(), static_cast<std::streamsize>(block.size()));
        const auto n = in.gcount();
        if (n <= 0) break;
        out.write(block.data(), n);
        if (!out) break;
        done += static_cast<uint64_t>(n);
    }
    out.close();
    std::error_code ec;
    if (!out || in.bad()) {
        fs::remove(part, ec);
        return trf("“{}” could not be written whole: the disk may be full.", pathText(to));
    }
    fs::rename(part, to, ec);
    if (ec) {
        fs::remove(part, ec);
        return trf("“{}” cannot be written.", pathText(to));
    }
    return {};
}

}  // namespace

// ---------------------------------------------------------------------------
// Where the game's media is

fs::path App::boardMediaRoot() const {
    if (board_origin_ && !board_origin_->linked && !board_origin_->folder.empty())
        return study::mediaRoot(board_origin_->folder);
    if (board_.pgn && !board_.pgn->file.empty() && board_.pgn->selected >= 0) return study::mediaRoot(board_.pgn->file);
    return storage_.root() / "media" / "unsaved";
}

fs::path App::boardMediaFolder() {
    const auto id = study::mediaId(board_.tree.main);
    if (id.empty()) return {};
    auto folder = study::mediaFolder(boardMediaRoot(), id);
    std::error_code ec;
    if (fs::is_directory(folder, ec)) return folder;
    // Not where the game's origin says (a PGN file's game reopened in another session): where it was seen last.
    auto& v = video_;
    loadKnownMedia(v.known, v.known_loaded, storage_.root());
    if (const auto it = v.known.find(id); it != v.known.end() && fs::is_directory(it->second, ec)) return it->second;
    return folder;
}

void App::rememberMediaFolder(const std::string& id, const fs::path& folder) {
    auto& v = video_;
    if (id.empty() || (v.known_loaded && v.known.count(id) && v.known[id] == folder)) return;
    loadKnownMedia(v.known, v.known_loaded, storage_.root());  // read first
    v.known[id] = folder;
    // Those whose folder is gone are forgotten.
    std::error_code ec;
    nlohmann::json j = nlohmann::json::object();
    for (auto it = v.known.begin(); it != v.known.end();) {
        if (!fs::is_directory(it->second, ec)) {
            it = v.known.erase(it);
            continue;
        }
        j[it->first] = pathText(it->second);
        ++it;
    }
    fs::create_directories(storage_.root() / "media", ec);
    try {
        tour::replaceFile(storage_.root() / "media" / "known.json", j.dump(1) + "\n");
    } catch (const std::exception&) {
        // A convenience: the game's origin still finds its folder.
    }
}

bool App::videoAllowed() const {
    return chessBoard() && liveGameOn() == nullptr && !onlineShown() && !botShown() && !board_.editor;
}

bool App::videoShown() const {
    return videoAllowed() && !video_.key.empty() && !video_.closed && video_.player && video_.player->isOpen();
}

std::optional<std::size_t> App::videoMarkAt(int line, int ply) const {
    if (video_.key.empty() || video_.closed) return std::nullopt;
    for (std::size_t i = 0; i < video_.places.size() && i < video_.media.marks.size(); ++i)
        if (video_.places[i] && video_.places[i]->first == line && video_.places[i]->second == ply) return i;
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// Attaching a video

void App::askAttachVideo() {
    if (!videoAllowed()) {
        boardToast(chessBoard() ? TR("Not while one of your games is played on Lichess.")
                                : TR("Videos are attached to games on the Chess space's Board."));
        return;
    }
    page_ = Page::Board;
    dialogs_.openFile(
        [this](const std::string& path) { attachVideoFile(utf8Path(path)); },
        {{TR("Videos (MP4, MOV, MKV, WebM, Ogg)"), "mp4;m4v;mov;mkv;webm;ogv;ogg"}, {TR("All files"), "*"}});
}

void App::attachVideoFile(const fs::path& file) {
    if (!videoAllowed()) return;
    VideoAttach card;
    card.file = file;
    std::error_code ec;
    card.bytes    = fs::file_size(file, ec);
    video_attach_ = std::move(card);
    page_         = Page::Board;
    video_probe_.start([file] {
        VideoProbe answer;
        answer.info = video::probe(file, answer.error);
        return answer;
    });
}

void App::drawVideoAttachCard() {
    if (!video_attach_) return;
    auto& c = *video_attach_;
    if (video_probe_.ready()) {
        auto answer = video_probe_.take();
        c.info      = answer.info;
        c.error     = answer.error;
    }
    // The copy over: the video attached, or why not.
    if (c.copying && video_copy_.ready()) {
        const auto error = video_copy_.take();
        c.copying        = false;
        if (!error.empty()) {
            c.error = error;
        } else {
            attachVideo();
            return;
        }
    }
    const bool reading = !c.info && c.error.empty();
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    ImGui::BeginChild("##video_attach", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleColor();
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("Attach a video"));
    ImGui::PopFont();
    std::string facts = fmt::format("“{}” · {}", pathText(c.file.filename()), sizeText(c.bytes));
    if (c.info) {
        if (c.info->duration > 0) facts += " · " + video::clockText(c.info->duration);
        if (!c.info->video_codec.empty())
            facts += fmt::format(" · {} {}×{}", c.info->video_codec, c.info->width, c.info->height);
        if (!c.info->audio_codec.empty()) facts += " · " + c.info->audio_codec;
    }
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(facts.c_str());
    if (reading) ImGui::TextDisabled("%s", TR("Reading the file…"));
    if (!c.error.empty()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", c.error.c_str());
    ImGui::PopTextWrapPos();

    const bool can = c.info.has_value() && c.error.empty() && !c.copying;
    if (c.copying) {
        const auto& st      = video_copy_.state();
        const float part    = st.total > 0 ? static_cast<float>(static_cast<double>(st.done) / st.total) : 0.0f;
        const auto progress = trf("Copying… {} of {}", sizeText(st.done), sizeText(st.total));
        ImGui::ProgressBar(part, ImVec2(-1, 0), progress.c_str());
    } else if (c.info) {
        // Where it is kept: beside the database, the PGN file, or in the profile until the game is saved.
        const bool database = board_origin_ && !board_origin_->linked;
        const bool file     = !database && board_.pgn && !board_.pgn->file.empty() && board_.pgn->selected >= 0;
        const auto copy = database ? trf("Copy it beside the database ({})", sizeText(c.bytes))
                          : file
                              ? trf("Copy it beside the PGN file ({})", sizeText(c.bytes))
                              : trf("Copy it with the game, in your profile until it is saved ({})", sizeText(c.bytes));
        ImGui::BeginDisabled(!can);
        if (ImGui::RadioButton(copy.c_str(), c.copy)) c.copy = true;
        ImGui::SetItemTooltip("%s", TR("The game's media folder keeps its own copy: the video stays with the game "
                                       "when the folder moves with the database."));
        if (ImGui::RadioButton(TR("Leave it where it is (the link breaks if it moves)"), !c.copy)) c.copy = false;
        ImGui::SetItemTooltip("%s", TR("Nothing is copied: media.json names the file where it is now."));
        ImGui::EndDisabled();
        if (const auto& old = video_.media.video; old && !video_.key.empty())
            ImGui::TextDisabled(
                "%s", trf("It replaces “{}”; the marks on the moves stay.", pathText(utf8Path(old->file).filename()))
                          .c_str());
    }
    bool go = false, cancel = false;
    ImGui::BeginDisabled(!can);
    go = ImGui::Button(fmt::format("{} · {}", TR("Attach"), TR("Enter")).c_str());
    ImGui::EndDisabled();
    ImGui::SameLine();
    cancel = ImGui::Button(fmt::format("{} · Esc", c.copying ? TR("Stop the copy") : TR("Cancel")).c_str());
    ImGui::TextDisabled("%s", TR("Other programs call this attaching media to a game."));
    ImGui::EndChild();
    if (keyboard::available() && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup)) {
        if (can && keyboard::enterPressed()) go = true;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) cancel = true;
    }
    if (cancel) {
        if (c.copying) {
            video_copy_.cancel();  // its .part removed by the task
            c.copying = false;
            c.error   = TR("Cancelled: nothing was attached.");
            video_copy_.drop();
            return;
        }
        video_probe_.drop();
        video_attach_.reset();
        return;
    }
    if (!go || !can) return;
    // Its folder: the game's own when it has one here, else a new one.
    auto id         = study::mediaId(board_.tree.main);
    const auto root = boardMediaRoot();
    if (id.empty()) id = study::newMediaId(root);
    c.id     = id;
    c.folder = study::mediaFolder(root, id);
    c.game   = attachKey();
    if (!c.copy) {
        attachVideo();
        return;
    }
    std::error_code ec;
    fs::create_directories(c.folder, ec);
    const auto to = c.folder / c.file.filename();
    if (fs::exists(to, ec) && fs::equivalent(to, c.file, ec)) {  // already there: nothing to copy
        attachVideo();
        return;
    }
    c.copying = true;
    auto& st  = video_copy_.start(
        [from = c.file, to](TaskState<VideoCopying>& job) { return copyFile(from, to, job.cancel, job.done); });
    st.total = c.bytes;
}

std::string App::attachKey() const {
    const auto& main = board_.tree.main;
    return pathText(boardMediaRoot()) + "|" + main.header("White") + "|" + main.header("Black") + "|" +
           main.header("Event") + "|" + main.header("Round") + "|" + main.header("Date");
}

void App::attachVideo() {
    if (!video_attach_ || !video_attach_->info) return;
    auto c = std::move(*video_attach_);
    video_attach_.reset();
    if (c.game != attachKey()) {  // another game came on the Board during the copy
        if (c.copy) {
            std::error_code ec;
            fs::remove(c.folder / c.file.filename(), ec);
            if (fs::is_empty(c.folder, ec)) fs::remove(c.folder, ec);
        }
        boardToast(TR("Another game came on the Board meanwhile: the video was not attached."));
        return;
    }
    std::string error;
    auto media     = study::readMedia(c.folder).value_or(study::GameMedia{});
    const auto old = media.video;
    study::MediaVideo v;
    v.duration = c.info->duration;
    if (c.copy) {
        v.file = pathText(c.file.filename());
    } else {
        std::error_code ec;
        v.file   = pathText(fs::absolute(c.file, ec));
        v.linked = true;
    }
    media.video = v;
    if (!study::writeMedia(c.folder, media, &error)) {
        boardToast(trf("The video could not be attached: {}.", error));
        return;
    }
    // The video it replaces, copied into the folder under another name, goes (the card said so).
    if (old && !old->linked && (!v.linked ? old->file != v.file : true)) {
        std::error_code ec;
        fs::remove(study::videoPath(c.folder, *old), ec);
    }
    if (study::mediaId(board_.tree.main) != c.id) {
        auto before = boardSnapshot();
        study::setMediaId(board_.tree.main, c.id);
        boardChanged(std::move(before));
        board_.game = lineOf(board_.tree, board_.line);
    }
    video_.key.clear();  // read again: the panel opens on it
    video_.closed = false;
    video_.folded = false;
    boardToast(board_.changes.any() ? TR("Video attached · Ctrl+S saves the game with it") : TR("Video attached"));
}

// ---------------------------------------------------------------------------
// The panel's state, each frame

void App::openVideoPanel(bool reopen) {
    auto& v = video_;
    if (reopen) v.closed = false;
    if (v.player) v.player->close();
    v.player.reset();
    v.error.clear();
    v.missing  = false;
    v.serial   = 0;
    v.frame    = {};
    v.followed = -1;
    if (v.key.empty() || v.closed || !v.media.video) return;
    v.file = study::videoPath(v.folder, *v.media.video);
    std::error_code ec;
    if (!fs::is_regular_file(v.file, ec)) {
        v.missing = true;
        v.error = v.media.video->linked
                      ? trf("The video is no longer at {}: it was moved or deleted.", pathText(v.file))
                      : trf("The video “{}” is no longer in the game's media folder ({}).", pathText(v.file.filename()),
                            pathText(v.folder));
        return;
    }
    v.player = std::make_unique<video::Player>();
    if (!v.player->open(v.file, v.error)) v.player.reset();
}

void App::closeVideoPanel() {
    auto& v = video_;
    if (v.player) v.player->close();
    v.player.reset();
    if (v.texture != ImTextureID_Invalid) {
        stale_textures_.push_back(v.texture);  // freed once this frame is drawn
        v.texture = ImTextureID_Invalid;
    }
    v.tex_w = v.tex_h = 0;
    v.frame           = {};
    v.serial          = 0;
    v.sync            = false;
}

void App::pollVideo() {
    auto& v = video_;
    // The game's media folder: another game, the folder moved by a save, a [Media] tag added or removed.
    const auto folder = videoAllowed() || !v.key.empty() ? boardMediaFolder() : fs::path();
    const auto key    = pathText(folder);
    if (key != v.key) {
        closeVideoPanel();
        v.key    = key;
        v.folder = folder;
        v.media  = {};
        v.closed = false;
        v.places.clear();
        v.places_key = 0;
        v.error.clear();
        v.missing = false;
        v.forced  = false;
        if (!key.empty()) {
            if (auto read = study::readMedia(folder)) {
                v.media = std::move(*read);
                rememberMediaFolder(study::mediaId(board_.tree.main), folder);
                openVideoPanel(false);
            } else {
                v.error = trf("The game's media folder is not here: {}.", key);
            }
        }
    }
    if (v.key.empty()) return;
    // R17: closed during the user's own online game, open again after it.
    if (!videoAllowed()) {
        if (v.player) closeVideoPanel();
        return;
    }
    if (!v.player && !v.closed && !v.missing && v.media.video && v.error.empty()) openVideoPanel(false);
    // The marks' moves, found again when the game's moves changed.
    if (const auto k = treeKey(board_.tree) ^ (v.media.marks.size() * 0x9E3779B97F4A7C15ULL); k != v.places_key) {
        v.places     = study::markPlaces(board_.tree, v.media.marks);
        v.places_key = k;
    }
    if (!v.player) return;
    // Paused when the panel is not drawn (another page, a training session).
    if (ImGui::GetFrameCount() - v.drawn > 2 && v.player->playing()) v.player->pause();
    // A scripted run's options (--focus board-video-…=FILE), once the video is open.
    if (!v.asked.empty() && !v.player->seeking()) {
        for (const auto& option : std::exchange(v.asked, {})) {
            if (option == "sync") v.sync = true;
            if (option == "fold") v.folded = true;
            if (option == "play") v.player->play();
            if (option.rfind("at", 0) == 0) videoSeek(std::atof(option.c_str() + 2));
        }
    }
    // Played, not syncing: the board at the latest mark passed.
    if (!v.sync && (v.player->playing() || v.followed < -1)) {
        const auto at = study::markBefore(v.media, v.places, v.player->time());
        const int i   = at ? static_cast<int>(*at) : -1;
        if (i != v.followed) {
            v.followed = i;
            if (at && v.places[*at]) {
                const auto [line, ply] = *v.places[*at];
                if (line != board_.line || ply != board_.ply) {
                    showBoardLine(line, ply);
                    board_.preview.reset();
                }
            }
        }
    }
}

void App::videoSeek(double seconds) {
    if (!video_.player) return;
    video_.player->seek(seconds);
    video_.followed = -2;  // the board goes to the mark before, played or not
}

void App::saveVideoMedia() {
    std::string error;
    if (!study::writeMedia(video_.folder, video_.media, &error))
        boardToast(trf("The marks were not saved: {}.", error));
    video_.places_key = 0;  // found again
}

void App::setVideoSync(bool on) {
    video_.sync = on && videoShown();
    if (video_.sync) boardToast(TR("Syncing: a click on a move, or →, marks it at the video's time"));
}

void App::videoMarkMove(int line, int ply) {
    if (!videoShown() || ply <= 0) return;
    auto path = study::movePath(board_.tree, line, ply);
    if (path.empty()) return;
    const double t = video_.player->time();
    study::setMark(video_.media, std::move(path), t);
    saveVideoMedia();
    boardToast(trf("{} marked at {}", moveLabel(board_.tree, board_.chess960, line, ply), video::clockText(t)));
}

bool App::videoMoveClicked(int line, int ply) {
    if (!videoShown()) return false;
    if (video_.sync) {
        videoMarkMove(line, ply);
        return true;
    }
    if (const auto mark = videoMarkAt(line, ply)) {
        videoSeek(video_.media.marks[*mark].time);
        video_.followed = static_cast<int>(*mark);  // the board is there already
        return true;
    }
    return false;
}

void App::findVideoFile() {
    const auto old = video_.media.video ? utf8Path(video_.media.video->file).filename() : fs::path();
    dialogs_.openFile(
        [this](const std::string& path) {
            auto& v = video_;
            if (v.key.empty() || !v.media.video) return;
            std::error_code ec;
            const auto file = fs::absolute(utf8Path(path), ec);
            std::string error;
            if (!video::probe(file, error)) {
                boardToast(error);
                return;
            }
            v.media.video->file   = pathText(file);
            v.media.video->linked = true;
            saveVideoMedia();
            openVideoPanel(true);
        },
        {{TR("Videos (MP4, MOV, MKV, WebM, Ogg)"), "mp4;m4v;mov;mkv;webm;ogv;ogg"}, {TR("All files"), "*"}},
        pathText(old));
}

// ---------------------------------------------------------------------------
// The panel, above the column's tabs

void App::drawVideoPanel() {
    auto& v = video_;
    if (v.key.empty() || v.closed || !videoAllowed()) return;
    if (!v.media.video && v.error.empty()) return;  // a folder without a video (a lesson's, later)
    v.drawn           = ImGui::GetFrameCount();
    const float width = ImGui::GetContentRegionAvail().x;
    // The title: folded or not, the file, the sync toggle, ×.
    const auto name = v.media.video ? pathText(utf8Path(v.media.video->file).filename()) : std::string();
    ImGui::PushID("##video_panel");
    const bool shut = v.folded || v.auto_folded;
    if (ImGui::ArrowButton("##fold", shut ? ImGuiDir_Right : ImGuiDir_Down)) {
        if (v.auto_folded && !v.folded) {
            v.forced = true;  // at its smallest, the moves' room given up
        } else {
            v.folded = !v.folded;
            v.forced = false;
        }
    }
    ImGui::SetItemTooltip("%s", shut ? TR("Show the video") : TR("Fold the video: its sound plays on"));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Video"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", name.c_str());
    if (!name.empty() && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", (pathText(v.file) + "\n" +
                                 (v.media.video->linked ? std::string(TR("Linked where it is"))
                                                        : std::string(TR("Copied into the game's media folder"))))
                                    .c_str());
    const char* sync_label = TR("Sync to the moves");
    const float right      = ImGui::GetFrameHeight() + ImGui::CalcTextSize(sync_label).x + px(40);
    ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(8), width - right));
    ImGui::BeginDisabled(!videoShown());
    bool sync = v.sync;
    if (sync) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    if (ImGui::Button(sync_label)) setVideoSync(!v.sync);
    if (sync) ImGui::PopStyleColor();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26);
        ImGui::TextUnformatted(
            TR("On: a click on a move, or →, marks it at the video's time; the board then follows "
               "the video, and a click on a marked move goes to its moment. Other programs call "
               "this video sync."));
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("×")) {
        closeVideoPanel();
        v.closed = true;
        ImGui::PopID();
        return;
    }
    ImGui::SetItemTooltip("%s", TR("Close the video; Ctrl+K, “Show the video”, opens it again"));
    if (v.sync)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                           trf("Syncing · a click on a move, or →, marks it at {}",
                               video::clockText(v.player ? v.player->time() : 0.0))
                               .c_str());
    layoutVideo(width, ImGui::GetContentRegionAvail().y);
    if (!v.folded && v.auto_folded) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", TR("Folded: the window leaves the moves no room for it. The arrow shows it small."));
        ImGui::PopTextWrapPos();
    }

    if (!v.folded && !v.auto_folded) {
        const float height = v.height;
        const ImVec2 at    = ImGui::GetCursorScreenPos();
        auto* dl           = ImGui::GetWindowDrawList();
        dl->AddRectFilled(at, ImVec2(at.x + width, at.y + height), IM_COL32(0, 0, 0, 255), px(4));
        if (v.player) {
            const float scale = ImGui::GetIO().DisplayFramebufferScale.x;
            v.player->setMaxWidth(static_cast<int>(width * std::max(1.0f, scale)));
            if (v.player->frame(v.frame, v.serial) && !v.frame.rgba.empty()) {
                if (v.texture == ImTextureID_Invalid || v.tex_w != v.frame.width || v.tex_h != v.frame.height) {
                    if (v.texture != ImTextureID_Invalid) stale_textures_.push_back(v.texture);
                    v.texture = render::createStreamTexture(v.frame.width, v.frame.height);
                    v.tex_w   = v.frame.width;
                    v.tex_h   = v.frame.height;
                }
                render::updateTexture(v.texture, v.tex_w, v.tex_h, v.frame.rgba.data());
            }
            if (v.texture != ImTextureID_Invalid && v.tex_w > 0 && v.tex_h > 0) {
                // Letterboxed in the 16:9 box.
                const float s = std::min(width / v.tex_w, height / v.tex_h);
                const float w = v.tex_w * s, h = v.tex_h * s;
                const ImVec2 p0(at.x + (width - w) / 2, at.y + (height - h) / 2);
                dl->AddImage(ImTextureRef(v.texture), p0, ImVec2(p0.x + w, p0.y + h));
            }
            ImGui::InvisibleButton("##picture", ImVec2(width, height));
            if (ImGui::IsItemClicked()) {
                if (v.player->playing())
                    v.player->pause();
                else
                    v.player->play();
            }
            ImGui::SetItemTooltip("%s", trf("A click plays or pauses · {}", keys::name("replay")).c_str());
            if (!v.player->problem().empty()) {
                ImGui::PushTextWrapPos();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", v.player->problem().c_str());
                ImGui::PopTextWrapPos();
            }
        } else {
            ImGui::Dummy(ImVec2(width, height));
            // Why it does not play, over the black box.
            ImGui::SetCursorScreenPos(ImVec2(at.x + px(12), at.y + px(12)));
            ImGui::BeginGroup();
            ImGui::PushTextWrapPos(at.x + width - px(12) - ImGui::GetWindowPos().x);
            ImGui::TextColored(ImVec4(0.95f, 0.75f, 0.7f, 1.0f), "%s", v.error.c_str());
            ImGui::PopTextWrapPos();
            if (v.missing && ImGui::Button(TR("Find it…"))) findVideoFile();
            if (v.missing) ImGui::SetItemTooltip("%s", TR("The file where it is now: the game links to it there."));
            if (!v.missing && ImGui::Button(TR("Attach a video…"))) askAttachVideo();
            ImGui::EndGroup();
            ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + height + ImGui::GetStyle().ItemSpacing.y));
        }
    } else if (v.player) {
        // Folded: the sound goes on, the pictures are taken so that none waits.
        v.player->frame(v.frame, v.serial);
    }
    v.below = ImGui::GetContentRegionAvail().y;
    ImGui::PopID();
}

void App::layoutVideo(float width, float rest) {
    auto& v           = video_;
    const float H     = ImGui::GetIO().DisplaySize.y;
    const float ideal = std::floor(std::min(width * 9.0f / 16.0f, H * 0.4f));
    const float least = px(120);  // below, a board filmed in it can no longer be read
    v.height          = ideal;
    v.compact         = false;
    v.auto_folded     = false;
    // The notation beside the board (the Middle layout) is not under the panel; nothing measured yet: its ideal size.
    if (v.folded || board_layout_shown_ == views::BoardLayout::Middle || v.card_h <= 0 ||
        (v.chrome[0] <= 0 && v.chrome[1] <= 0))
        return;
    // The moves' room: about 8 lines, a quarter of the window on a larger one.
    const float need = std::max(8.0f * ImGui::GetTextLineHeightWithSpacing() * 1.15f, H * 0.25f);
    // The notation card follows what is left under the panel (all of it, or the Stack layout's share), as measured: its
    // list is the card less what surrounds it, in each mode (the other mode's estimated from its symbol bar).
    const float k =
        board_layout_shown_ == views::BoardLayout::Stack ? std::clamp(view().board_split, 0.1f, 0.9f) : 1.0f;
    const float bar_full = v.bar_h[0] > 0 ? v.bar_h[0] : 3 * ImGui::GetFrameHeightWithSpacing();
    const float bar_one  = v.bar_h[1] > 0 ? v.bar_h[1] : ImGui::GetFrameHeightWithSpacing();
    const float full     = v.chrome[0] > 0 ? v.chrome[0] : v.chrome[1] - bar_one + bar_full;
    const float compact  = v.chrome[1] > 0 ? v.chrome[1] : v.chrome[0] - bar_full + bar_one;
    const auto room      = [&](float chrome) { return rest - v.card_below + (v.card_h - chrome - need) / k; };
    if (const float h = std::min(ideal, std::floor(room(full))); h >= least) {
        v.height = h;
        return;
    }
    // The help and the symbol bars give way, then the picture folds to its title (unless shown small all the same).
    v.compact = true;
    if (const float h = std::min(ideal, std::floor(room(compact))); h >= least) {
        v.height = h;
        return;
    }
    if (v.forced) {
        v.height = std::min(ideal, least);
        return;
    }
    v.auto_folded = true;
}

bool App::videoCompact() const { return video_.compact && video_.drawn == ImGui::GetFrameCount(); }

// ---------------------------------------------------------------------------
// The controls, under the board

float App::videoControlsHeight() const {
    if (!videoShown()) return 0.0f;
    // The buttons, the timeline, and the keys' line (two when the board is narrow).
    return ImGui::GetFrameHeightWithSpacing() + std::floor(ImGui::GetFontSize() * 1.4f) +
           ImGui::GetStyle().ItemSpacing.y + 2 * ImGui::GetTextLineHeightWithSpacing();
}

void App::drawVideoControls(float width) {
    if (!videoShown()) return;
    auto& v        = video_;
    auto& p        = *v.player;
    const double t = v.dragging >= 0 ? v.dragging : p.time();
    const double d = p.duration();
    ImGui::PushID("##video_controls");
    if (ImGui::Button("−10 s")) videoSeek(std::max(0.0, t - 10));
    ImGui::SetItemTooltip("%s", trf("Ten seconds back · {}", keyText("video_back")).c_str());
    ImGui::SameLine(0, px(4));
    const auto play = fmt::format("{} {} / {}###play", p.playing() ? "❚❚" : "▶", controlTime(t), controlTime(d));
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 255));
    if (ImGui::Button(play.c_str())) p.playing() ? p.pause() : p.play();
    ImGui::PopStyleColor(2);
    ImGui::SetItemTooltip("%s", trf("Play or pause · {}", keys::name("replay")).c_str());
    ImGui::SameLine(0, px(4));
    if (ImGui::Button("+10 s")) videoSeek(std::min(d, t + 10));
    ImGui::SetItemTooltip("%s", trf("Ten seconds on · {}", keyText("video_forward")).c_str());
    ImGui::SameLine(0, px(10));
    for (const double rate : {1.0, 1.5}) {
        const bool on = std::abs(p.rate() - rate) < 1e-3;
        if (rate > 1) {
            ImGui::SameLine(0, px(4));
            ImGui::TextDisabled("·");
            ImGui::SameLine(0, px(4));
        }
        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleColor(ImGuiCol_Text, on ? ui::ACCENT : ImGui::GetColorU32(ImGuiCol_TextDisabled));
        ImGui::TextUnformatted(rate > 1 ? "1.5×" : "1×");
        ImGui::PopStyleColor();
        if (ImGui::IsItemClicked()) p.setRate(rate);
        ImGui::SetItemTooltip("%s",
                              rate > 1 ? TR("Half as fast again, the voice at its pitch") : TR("At its own speed"));
    }

    // The timeline: what is played, a tick at each mark; a click or a drag goes there.
    const float h   = std::floor(ImGui::GetFontSize() * 1.4f);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##timeline", ImVec2(width, h));
    const bool hover  = ImGui::IsItemHovered();
    const auto toTime = [&](float x) { return d > 0 ? std::clamp((x - at.x) / width, 0.0f, 1.0f) * d : 0.0; };
    if (ImGui::IsItemActive()) {
        v.dragging = toTime(ImGui::GetIO().MousePos.x);
    } else if (v.dragging >= 0) {
        videoSeek(v.dragging);
        v.dragging = -1;
    }
    auto* dl          = ImGui::GetWindowDrawList();
    const float mid   = at.y + h / 2;
    const float track = std::max(4.0f, std::floor(px(6)));
    dl->AddRectFilled(ImVec2(at.x, mid - track / 2), ImVec2(at.x + width, mid + track / 2),
                      ImGui::GetColorU32(ImGuiCol_FrameBg), track / 2);
    const float done = d > 0 ? static_cast<float>(std::clamp(t / d, 0.0, 1.0)) * width : 0.0f;
    dl->AddRectFilled(ImVec2(at.x, mid - track / 2), ImVec2(at.x + done, mid + track / 2), ui::ACCENT, track / 2);
    for (std::size_t i = 0; i < v.media.marks.size(); ++i) {
        if (d <= 0) break;
        const float x    = at.x + static_cast<float>(std::clamp(v.media.marks[i].time / d, 0.0, 1.0)) * width;
        const bool found = i < v.places.size() && v.places[i];
        dl->AddRectFilled(ImVec2(x - 1, at.y + px(2)), ImVec2(x + 1, at.y + h - px(2)),
                          found ? ImGui::GetColorU32(ImGuiCol_Text) : ImGui::GetColorU32(ImGuiCol_TextDisabled));
    }
    if (hover) {
        const double at_mouse = toTime(ImGui::GetIO().MousePos.x);
        std::string tip       = controlTime(at_mouse);
        for (std::size_t i = 0; i < v.media.marks.size() && i < v.places.size(); ++i) {
            const float x = at.x + static_cast<float>(v.media.marks[i].time / std::max(1e-6, d)) * width;
            if (std::abs(ImGui::GetIO().MousePos.x - x) <= px(4) && v.places[i])
                tip = trf("{} · marked at {}",
                          moveLabel(board_.tree, board_.chess960, v.places[i]->first, v.places[i]->second),
                          video::clockText(v.media.marks[i].time));
        }
        ImGui::SetTooltip("%s", tip.c_str());
    }
    // Wrapped at the board's width: the column is the board's.
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextDisabled("%s",
                        trf("{}: play and pause · {} {}: ten seconds · a click on a marked move goes to its moment",
                            keys::name("replay"), keyText("video_back"), keyText("video_forward"))
                            .c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopID();
}

void App::videoKeys() {
    if (!videoShown() || !keyboard::available()) return;
    auto& p = *video_.player;
    if (keys::pressed("video_back")) videoSeek(std::max(0.0, p.time() - 10));
    if (keys::pressed("video_forward")) videoSeek(std::min(p.duration(), p.time() + 10));
}

// ---------------------------------------------------------------------------
// Saving the game: its media taken along

std::string App::carryBoardMedia(const fs::path& root, bool move) {
    const auto id = study::mediaId(board_.tree.main);
    if (id.empty()) return id;
    const auto from = boardMediaFolder();
    std::error_code ec;
    if (from.empty() || !fs::is_directory(from, ec)) return id;  // nothing here to take along: the tag stays
    if (move && from.parent_path() != root && video_.player) closeVideoPanel();  // its file goes from under it
    std::string error;
    const auto carried = study::carryMedia(from, root, move, &error);
    if (!carried) {
        boardToast(move ? trf("The game's media stays where it was: {}.", error)
                        : trf("The game's media was not copied: {}.", error));
        return id;
    }
    if (move) video_.key.clear();  // followed to its new place
    return *carried;
}

bool App::boardMediaUnsaved() const { return boardMediaRoot() == storage_.root() / "media" / "unsaved"; }

}  // namespace fcg
