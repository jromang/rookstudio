// The Export sheet's video (#222, mockup M34, board 6): a game's board with its players, moves and comments, as an MP4;
// its settings, its preview, and the video made in the background: it goes on when the sheet closes, and waits while a
// tournament plays on this computer. The 3D board is drawn by the window's graphics card, a little at each frame. The
// pictures and the sound are publish_video.hpp's, the rest of the sheet view_export.cpp's.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <filesystem>
#include <future>
#include <map>
#include <mutex>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/game_tree.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "console.hpp"
#include "i18n.hpp"
#include "publish_text.hpp"
#include "renderer.hpp"
#include "sound.hpp"
#include "ui.hpp"
#include "video_writer.hpp"
#include "voice.hpp"
#include "voice_pack.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr int STILL_SAMPLES  = 128;   // of a 3D picture that stays
constexpr int MOVING_SAMPLES = 16;    // of one among thirty a second
constexpr float CAMERA_TURN  = 0.7f;  // radians, from one end of the video to the other

std::string pathText(const fs::path& path) {
    const auto u8 = path.u8string();
    return std::string(u8.begin(), u8.end());
}

// What a move sounds like: the strongest of what it does.
sound::Kind soundOf(const ReplayGame& game, bool chess960, int ply) {
    const auto after = boardAt(game, chess960, ply);
    if (after.isGameOver().second != chess::GameResult::NONE) return sound::Kind::End;
    if (after.inCheck()) return sound::Kind::Check;
    const auto before = boardAt(game, chess960, ply - 1);
    return before.isCapture(game.moves[static_cast<std::size_t>(ply - 1)].move) ? sound::Kind::Capture
                                                                                : sound::Kind::Move;
}

std::string clockText(double seconds) {
    const auto s = static_cast<int>(std::lround(seconds));
    return fmt::format("{}:{:02}", s / 60, s % 60);
}

}  // namespace

struct App::VideoExport {
    fs::path file;
    std::string title;
    publish::VideoProgress progress;
    std::atomic<bool> cancel{false};
    std::atomic<bool> waits{false};  // while a tournament plays here
    std::future<std::string> job;
    std::string error;
    bool ended                                  = false;
    std::chrono::steady_clock::time_point begun = std::chrono::steady_clock::now();
    // The 3D board: the video's thread asks for a picture, the window's thread makes it.
    std::mutex mutex;
    std::condition_variable ready;
    std::optional<Board3dPictures::Shot> asked;
    bool given_out = false;  // `asked` is being made
    std::optional<std::vector<std::uint8_t>> made;
    std::unique_ptr<Board3dPictures> pictures;

    // From the video's thread: waits for the picture, an empty one once cancelled.
    publish::Image picture(const Board3dPictures::Shot& shot) {
        std::unique_lock lock(mutex);
        asked = shot;
        made.reset();
        given_out = false;
        while (!made && !cancel) ready.wait_for(lock, std::chrono::milliseconds(100));
        publish::Image image;
        if (!made) return image;
        image.width = image.height = shot.side;
        image.rgba                 = std::move(*made);
        for (std::size_t i = 3; i < image.rgba.size(); i += 4) image.rgba[i] = 255;
        return image;
    }
    // From the window's thread, once a frame.
    void draw(double budget_ms) {
        std::unique_lock lock(mutex);
        if (!asked) return;
        if (!pictures) pictures = std::make_unique<Board3dPictures>();
        if (!given_out) {
            pictures->ask(*asked);
            given_out = true;
        }
        if (!pictures->available()) {
            error  = pictures->why();
            cancel = true;
            ready.notify_all();
            return;
        }
        if (auto pixels = pictures->step(budget_ms)) {
            made = std::move(*pixels);
            asked.reset();
            ready.notify_all();
        }
    }

    ~VideoExport() {
        cancel = true;
        ready.notify_all();
        if (job.valid()) job.wait();
    }
};

publish::VideoGame App::videoGame() {
    const auto& e = *export_;
    publish::VideoGame g;
    g.game        = lineOf(e.game.tree, e.game.line);
    g.chess960    = e.game.chess960;
    g.start_notes = e.game.start_notes;
    g.white       = e.game.white.empty() ? g.game.header("White") : e.game.white;
    g.black       = e.game.black.empty() ? g.game.header("Black") : e.game.black;
    // The event, or its place, and the year: a line read in passing.
    const auto known = [](const std::string& v) { return !v.empty() && v.find('?') == std::string::npos && v != "-"; };
    const auto event = g.game.header("Event"), site = g.game.header("Site");
    const auto year = g.game.header("Date").substr(0, 4);
    g.event         = known(event) ? event : known(site) ? site : std::string();
    if (known(year) && g.event.find(year) == std::string::npos)
        g.event = g.event.empty() ? year : trf("{}, {}", g.event, year);
    g.result  = publish::resultText(g.game.result);
    g.lang    = i18n::info(i18n::language()).code;
    g.colours = appearance::boardColours();
    g.pieces  = exportPieces();
    return g;
}

publish::VideoOptions App::videoOptions() {
    const auto& st = exportSettings();
    publish::VideoOptions o;
    o.frame     = static_cast<publish::VideoFrame>(std::clamp(st.video_frame, 0, 2));
    o.height    = st.video_height;
    o.fps       = st.video_fps == 60 ? 60 : 30;
    o.move      = st.video_move;
    o.last      = st.video_last;
    o.reading   = st.video_reading;
    o.real_time = st.video_real_time;
    o.from      = export_->gif_from;
    o.to        = export_->gif_to;
    o.comments  = st.video_comments;
    o.marks     = st.video_marks;
    o.last_move = st.video_last_move;
    o.eval_bar  = st.video_eval_bar;
    o.titles    = st.video_titles;
    o.flipped   = export_->subject == ExportSheet::Subject::Board && board_.flip;
    return o;
}

void App::startVideo(const fs::path& chosen) {
    if (!export_) return;
    auto& e        = *export_;
    const auto& st = exportSettings();
    if (video_making_ && !video_making_->ended) return;
    auto making     = std::make_shared<VideoExport>();
    making->file    = chosen;
    making->title   = e.subject_text;
    const auto game = videoGame();
    auto options    = videoOptions();
    options.paused  = &making->waits;
    if (st.video_sound == 1) {
        options.sound = [game = game.game, chess960 = game.chess960](int ply) {
            return sound::synthesize(soundOf(game, chess960, ply), video::SOUND_RATE);
        };
    } else if (st.video_sound == 2) {
        const auto language = voice::packLanguage(i18n::languageCode());
        const auto pack_of  = voice::builtIn(language, appearance::current().voice.voice());
        // Decoded at the first move said, on the video's thread.
        auto pack     = std::make_shared<std::optional<voice::Pack>>();
        options.sound = [game = game.game, chess960 = game.chess960, pack_of, pack](int ply) {
            std::vector<float> out;
            if (!pack_of) return out;
            std::string error;
            if (!*pack) *pack = voice::decode(pack_of->opus, pack_of->index, error);
            if (!*pack) return out;
            const auto before = boardAt(game, chess960, ply - 1);
            std::string missing;
            const auto said = voice::sentence(
                **pack, voice::moveClips(before, game.moves[static_cast<std::size_t>(ply - 1)].move), missing);
            // From the pack's rate to the video's, twice as many samples.
            static_assert(video::SOUND_RATE == 2 * voice::RATE);
            out.reserve(said.size() * 2);
            for (std::size_t i = 0; i < said.size(); ++i) {
                out.push_back(said[i]);
                out.push_back(i + 1 < said.size() ? (said[i] + said[i + 1]) / 2 : said[i]);
            }
            return out;
        };
    }
    if (st.video_3d) {
        auto angle = board3d_.angle();
        if (angle.pitch < 0.25f) angle = {};
        if (angle.pitch < 0.25f) angle.pitch = 0.72f;
        const bool camera   = st.video_camera;
        options.board_moves = camera;
        auto shown          = std::make_shared<std::map<int, publish::Image>>();
        options.board = [raw = making.get(), game, options, angle, camera, shown](int ply, double seconds, double along,
                                                                                  int side) {
            const auto shot = [&](int at) {
                auto spec = publish::diagramAt(game.game, game.chess960, at, &game.start_notes, game.colours);
                Board3dPictures::Shot s;
                s.pieces           = spec.pieces;
                s.check            = spec.check;
                s.side             = side;
                s.samples          = camera ? MOVING_SAMPLES : STILL_SAMPLES;
                s.angle            = angle;
                s.decor.eval_white = -1;
                s.decor.flipped    = options.flipped;
                s.decor.colours    = game.colours;
                if (options.last_move) s.decor.last_move = spec.last_move;
                if (options.marks) {
                    for (const auto& q : spec.squares)
                        if (q.from >= 0) s.decor.tints.push_back({chess::Square(q.from), markColour(q.colour, true)});
                    for (const auto& a : spec.arrows)
                        if (a.from >= 0 && a.to >= 0)
                            s.decor.arrows.push_back(
                                {chess::Move::make<chess::Move::NORMAL>(chess::Square(a.from), chess::Square(a.to)),
                                 markColour(a.colour, false)});
                }
                return s;
            };
            if (camera) {
                auto s = shot(ply > 0 && seconds < publish::SLIDE_SECONDS / 2 ? ply - 1 : ply);
                s.angle.yaw += static_cast<float>(along - 0.5) * CAMERA_TURN;
                return raw->picture(s);
            }
            // A still camera: a picture a position, one passing into the next.
            const auto of = [&](int at) -> const publish::Image& {
                if (const auto it = shown->find(at); it != shown->end()) return it->second;
                while (shown->size() > 1) shown->erase(shown->begin());
                return (*shown)[at] = raw->picture(shot(at));
            };
            if (ply <= options.from || seconds >= publish::SLIDE_SECONDS) return of(ply);
            auto image     = of(ply - 1);
            const auto now = of(ply);
            if (image.rgba.size() != now.rgba.size()) return now;
            const auto t = static_cast<int>(256 * seconds / publish::SLIDE_SECONDS);
            for (std::size_t i = 0; i < image.rgba.size(); ++i)
                image.rgba[i] = static_cast<uint8_t>((image.rgba[i] * (256 - t) + now.rgba[i] * t) >> 8);
            return image;
        };
    }
    auto* raw   = making.get();  // the job ends before what it writes to
    making->job = std::async(std::launch::async, [raw, game, options] {
        return publish::makeVideo(raw->file, game, options, &raw->progress, &raw->cancel);
    });
    e.said.clear();
    e.error.clear();
    video_making_ = std::move(making);
}

void App::pollVideoExport() {
    if (!video_making_ || video_making_->ended) return;
    auto& v = *video_making_;
    // A tournament on this computer has its processors to itself.
    bool playing = false;
    for (const auto& r : runs_)
        if (r.machine_id.empty() && r.run->running() && !r.run->paused()) playing = true;
    if (run_ && run_->running() && !run_->paused()) playing = playing || runs_.empty();
    v.waits = playing;
    if (!playing) v.draw(26);
    if (!isReady(v.job)) return;
    v.ended = true;
    if (const auto error = v.job.get(); v.error.empty()) v.error = error;
    v.pictures.reset();  // the graphics card's memory given back
    const auto name = pathText(v.file.filename());
    if (v.error.empty()) {
        if (export_) {
            export_->saved = v.file;
            export_->said  = trf("The video is ready: {}", name);
        } else {
            boardToast(trf("The video is ready: {}", name));
        }
        Console::instance().add(trf("The video is ready: {}", pathText(v.file)));
    } else if (export_) {
        export_->error = v.error;
    } else {
        boardToast(v.error);
    }
}

void App::drawVideoPreview(float width) {
    auto& e         = *export_;
    const auto game = videoGame();
    auto o          = videoOptions();
    const int count = static_cast<int>(game.game.moves.size());
    const int to    = o.to < 0 ? count : std::min(o.to, count);
    const int ply   = std::clamp(e.game.ply, std::clamp(o.from, 0, to), to);
    o.height        = 540;
    const auto& st  = exportSettings();
    const auto key =
        fmt::format("video|{}|{}|{}{}{}{}{}|{}|{}|{}", ply, st.video_frame, o.comments, o.marks, o.last_move,
                    o.eval_bar, o.titles, o.flipped, appearance::current().pieces, i18n::info(i18n::language()).code);
    if (e.texture_of != key || e.texture == ImTextureID_Invalid) {
        publish::VideoPainter painter(game, o);
        const auto image = painter.paint({ply, 1}, 1, 0);
        if (e.texture != ImTextureID_Invalid) export_old_textures_.push_back(e.texture);
        e.texture    = render::createTexture(image.width, image.height, image.rgba.data());
        e.texture_w  = image.width;
        e.texture_h  = image.height;
        e.texture_of = key;
    }
    ImGui::TextDisabled("%s", trf("Preview · {}", exportFileName(ExportFormat::Gif)).c_str());
    const float w = st.video_frame == 2   ? std::min(width, px(300))
                    : st.video_frame == 1 ? std::min(width, px(420))
                                          : width;
    ImGui::Image(ImTextureRef(e.texture),
                 ImVec2(w, w * static_cast<float>(e.texture_h) / static_cast<float>(std::max(1, e.texture_w))));
    // Through the moves, as it will show them.
    int shown = ply;
    ImGui::SetNextItemWidth(w);
    if (ImGui::SliderInt("##video_ply", &shown, std::clamp(o.from, 0, to), to, "")) e.game.ply = shown;
    if (st.video_3d) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + w);
        ImGui::TextDisabled("%s",
                            TR("The video has the 3D board in place of this one, seen as the Board page shows it."));
        ImGui::PopTextWrapPos();
    }
}

void App::drawVideoOptions() {
    auto& st        = exportSettings();
    const auto keep = [&](bool changed) {
        if (changed) keepExportSettings();
    };
    const auto choice = [&](const char* id, const char* label, int& value,
                            const std::vector<std::pair<std::string, int>>& of) {
        const ui::Id scope(id);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        for (const auto& [name, v] : of) {
            ui::sameLineOrWrap(name.c_str());
            if (ui::chip(name.c_str(), value == v, name.c_str()) && value != v) {
                value = v;
                keepExportSettings();
            }
        }
    };
    const auto game = videoGame();
    choice("frame", TR("Frame:"), st.video_frame,
           {{TR("wide, 16:9"), 0}, {TR("square"), 1}, {TR("tall, for a phone"), 2}});
    choice("height", TR("Size:"), st.video_height, {{"720p", 720}, {"1080p", 1080}, {"2160p", 2160}});
    choice("fps", TR("Pictures a second:"), st.video_fps, {{"30", 30}, {"60", 60}});
    // The pace.
    const bool clocks = publish::hasClocks(game.game);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("A move:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(120));
    {
        const ui::Disabled off(st.video_real_time && clocks);
        ImGui::SliderFloat("##video_move", &st.video_move, 0.5f, 6.0f, TR("%.1f s"));
        if (ImGui::IsItemDeactivatedAfterEdit()) keepExportSettings();
    }
    ImGui::SameLine();
    ImGui::TextUnformatted(TR("the last:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(120));
    ImGui::SliderFloat("##video_last", &st.video_last, 1.0f, 12.0f, TR("%.1f s"));
    if (ImGui::IsItemDeactivatedAfterEdit()) keepExportSettings();
    keep(ImGui::Checkbox(TR("Longer when there is a comment, the time to read it"), &st.video_reading));
    if (clocks)
        keep(ImGui::Checkbox(TR("The game's own rhythm, by its clocks, in five minutes at most"), &st.video_real_time));
    ImGui::TextUnformatted(TR("What it shows"));
    keep(ImGui::Checkbox(TR("The comments"), &st.video_comments));
    keep(ImGui::Checkbox(TR("The arrows and squares"), &st.video_marks));
    keep(ImGui::Checkbox(TR("The last move marked"), &st.video_last_move));
    if (std::any_of(game.game.moves.begin(), game.game.moves.end(), [](const auto& m) { return m.score.has_value(); }))
        keep(ImGui::Checkbox(TR("The evaluation bar"), &st.video_eval_bar));
    keep(ImGui::Checkbox(TR("The players on a title, the result at the end"), &st.video_titles));
    const auto language = voice::packLanguage(i18n::languageCode());
    std::vector<std::pair<std::string, int>> sounds{{TR("nothing"), 0}, {TR("the moves' sounds"), 1}};
    if (voice::builtIn(language, appearance::current().voice.voice()))
        sounds.emplace_back(TR("the moves said aloud"), 2);
    choice("sound", TR("Heard:"), st.video_sound, sounds);
    int flat = st.video_3d ? 1 : 0;
    choice("board", TR("The board:"), flat, {{TR("flat"), 0}, {TR("in 3D"), 1}});
    if ((flat == 1) != st.video_3d) {
        st.video_3d = flat == 1;
        keepExportSettings();
    }
    if (st.video_3d) {
        if (!board3d_.available()) {
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", board3d_.why().c_str());
            ImGui::PopTextWrapPos();
            st.video_3d = false;
        } else {
            keep(ImGui::Checkbox(TR("The camera turns slowly round the board"), &st.video_camera));
            if (st.video_camera) {
                ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
                ImGui::TextDisabled("%s", TR("Every picture is drawn anew by the graphics card: count many minutes."));
                ImGui::PopTextWrapPos();
            }
        }
    }
    const double seconds = publish::videoSeconds(publish::videoSteps(game, videoOptions()));
    ImGui::TextDisabled("%s", trf("Length: {}", clockText(seconds)).c_str());
    ImGui::Dummy(ImVec2(0, px(4)));
    if (video_making_ && !video_making_->ended) {
        auto& v         = *video_making_;
        const int total = std::max(1, v.progress.total.load()), done = v.progress.done.load();
        ImGui::TextUnformatted(v.waits ? TR("Waiting while a tournament plays on this computer")
                                       : trf("Being made: position {} of {}", done, total).c_str());
        ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total), ImVec2(px(260), px(6)), "");
        if (ImGui::SmallButton(TR("Cancel"))) v.cancel = true;
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("You can close this sheet: it goes on."));
        return;
    }
    const ui::Disabled none(!video::canWrite() || game.game.moves.empty());
    if (ui::primaryButton(TR("Save the video…"), true, 0, ui::PrimaryHover::Translucent)) exportSave();
    ImGui::SameLine();
    ImGui::TextDisabled("%s", video::canWrite() ? TR("Enter") : TR("This build writes no video."));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
    ImGui::TextDisabled("%s", TR("An MP4 every player and site reads. Made here, in the background: nothing is sent "
                                 "anywhere."));
    ImGui::PopTextWrapPos();
}

}  // namespace fcg
