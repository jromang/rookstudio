// A picture in a comment (#186, mockup M24, board "Lesson"): Ctrl+L in a comment, "A picture…" (beside a game and a web
// page, #185), its caption, then the system's file dialog; the JPEG or PNG file is copied into the game's media folder
// ("pictures/"), the game named [Media] if it was not, and the comment gets a command naming it, which other programs
// drop: [%rs picture "pictures/round3.jpg" "caption"]. Under the comment, a thumbnail about 96 pixels high, decoded in
// the background (stb_image) and kept; a click enlarges it over the notation (Escape or a click closes it, never a
// window of its own); a file missing says its name and "Find it…".

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#include <imgui.h>

#include <stb_image.h>  // compiled in engine_logos.cpp: PNG and JPEG, from memory

#include <fmt/include/fmt/format.h>

#include <study/comment_links.hpp>
#include <study/game_media.hpp>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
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

constexpr int LARGEST = 1600;  // the longest side kept: enlarged in the page, never wider than a screen's column

std::string readAll(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return {};
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// A name a folder of every system takes: letters, figures, '-', '_' and '.', the extension lowercase.
std::string folderName(const fs::path& file) {
    auto stem = pathText(file.stem());
    std::string out;
    for (const char c : stem) {
        const auto u = static_cast<unsigned char>(c);
        out += (std::isalnum(u) && u < 128) || c == '-' || c == '_' ? c : '-';
    }
    if (out.empty()) out = "picture";
    if (out.size() > 60) out.resize(60);
    auto ext = pathText(file.extension());
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext == ".jpeg") ext = ".jpg";
    return out + ext;
}

// The picture decoded and made at most LARGEST on its longest side (each pixel the mean of those it covers).
struct Decoded {
    std::vector<uint8_t> rgba;
    int width = 0, height = 0;
    std::string error;
};
Decoded decodePicture(const fs::path& file) {
    Decoded out;
    const auto bytes = readAll(file);
    if (bytes.empty()) {
        out.error = TR("it cannot be read");
        return out;
    }
    int w = 0, h = 0, channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()),
                                            static_cast<int>(bytes.size()), &w, &h, &channels, 4);
    if (!pixels) {
        out.error = TR("not a JPEG or PNG picture");
        return out;
    }
    const int factor = std::max(1, (std::max(w, h) + LARGEST - 1) / LARGEST);
    out.width        = std::max(1, w / factor);
    out.height       = std::max(1, h / factor);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height * 4, 0);
    for (int y = 0; y < out.height; ++y)
        for (int x = 0; x < out.width; ++x) {
            unsigned sum[4] = {0, 0, 0, 0};
            for (int dy = 0; dy < factor; ++dy)
                for (int dx = 0; dx < factor; ++dx) {
                    const auto* p = pixels + (static_cast<std::size_t>(y * factor + dy) * w + (x * factor + dx)) * 4;
                    for (int k = 0; k < 4; ++k) sum[k] += p[k];
                }
            auto* q = out.rgba.data() + (static_cast<std::size_t>(y) * out.width + x) * 4;
            for (int k = 0; k < 4; ++k) q[k] = static_cast<uint8_t>(sum[k] / static_cast<unsigned>(factor * factor));
        }
    stbi_image_free(pixels);
    return out;
}

}  // namespace

const App::PictureView& App::pictureView(const fs::path& file) {
    const auto key = pathText(file);
    auto& v        = picture_views_[key];
    std::error_code ec;
    if (v.texture == ImTextureID_Invalid && !v.job && v.error.empty()) {
        v.missing = !fs::is_regular_file(file, ec);
        if (!v.missing)
            v.job = std::make_shared<std::future<PictureDecoded>>(std::async(std::launch::async, [file] {
                auto d = decodePicture(file);
                return PictureDecoded{std::move(d.rgba), d.width, d.height, std::move(d.error)};
            }));
    }
    if (v.job && v.job->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto decoded = v.job->get();
        v.job.reset();
        if (decoded.error.empty()) {
            v.texture = render::createTexture(decoded.width, decoded.height, decoded.rgba.data());
            v.width   = decoded.width;
            v.height  = decoded.height;
        } else {
            v.error = decoded.error;
        }
    }
    return v;
}

void App::askCommentPicture() {
    dialogs_.openFile(
        [this](const std::string& path) { insertCommentPicture(fs::path(std::u8string(path.begin(), path.end()))); },
        {{TR("Pictures (JPEG, PNG)"), "jpg;jpeg;png"}, {TR("All files"), "*"}});
}

void App::insertCommentPicture(const fs::path& file) {
    auto& b = board_;
    if (!chessBoard()) return;
    const auto bytes = readAll(file);
    int w = 0, h = 0, channels = 0;
    if (bytes.empty() || !stbi_info_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()),
                                                static_cast<int>(bytes.size()), &w, &h, &channels)) {
        boardToast(trf("“{}” is not a JPEG or PNG picture.", pathText(file.filename())));
        return;
    }
    // The game's media folder: its own, else a new one, which the game then names.
    auto id     = study::mediaId(b.tree.main);
    auto folder = boardMediaFolder();
    if (id.empty()) {
        id     = study::newMediaId(boardMediaRoot());
        folder = study::mediaFolder(boardMediaRoot(), id);
    }
    std::error_code ec;
    const auto pictures = folder / study::PICTURES;
    fs::create_directories(pictures, ec);
    // Its name there: its own, another beside it when one of that name is another picture.
    auto name = folderName(file);
    auto to   = pictures / fs::path(std::u8string(name.begin(), name.end()));
    for (int n = 2; fs::exists(to, ec) && !fs::equivalent(to, file, ec) && readAll(to) != bytes; ++n) {
        const auto stem = fs::path(name).stem().string(), ext = fs::path(name).extension().string();
        const auto next = fmt::format("{}-{}{}", stem, n, ext);
        to              = pictures / fs::path(std::u8string(next.begin(), next.end()));
    }
    if (!fs::exists(to, ec) && !fs::copy_file(file, to, ec)) {
        boardToast(trf("The picture could not be copied into {}.", pathText(pictures)));
        return;
    }
    if (!fs::exists(folder / study::MEDIA_FILE, ec)) (void)study::writeMedia(folder, study::GameMedia{});
    if (id != study::mediaId(b.tree.main)) {
        auto before = boardSnapshot();
        study::setMediaId(b.tree.main, id);
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, b.line);
    }
    rememberMediaFolder(id, folder);
    picture_views_.erase(pathText(to));  // read again
    const auto relative = std::string(study::PICTURES) + "/" + pathText(to.filename());
    const auto command  = study::pictureCommand({relative, std::string(b.link_text.data())});
    b.link_text.fill(0);
    // Into the comment being written; when none is open any more, with the move's commands at once.
    if (b.comment_edit) {
        auto& buffer    = b.comment_edit->text;
        std::string now = buffer.data();
        now += (now.empty() || now.back() == ' ' ? "" : " ") + command;
        if (now.size() < buffer.size()) {
            buffer.fill(0);
            std::copy(now.begin(), now.end(), buffer.begin());
        }
        b.comment_edit->focus = b.comment_edit->end = true;
        b.comment_edit->reload                      = true;
        boardToast(TR("Picture copied into the game's media folder · Enter keeps the comment with it"));
    } else if (MoveNotes* notes = notesAt(b.tree, b.line, b.ply)) {
        auto before = boardSnapshot();
        notes->commands.push_back(command);
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, b.line);
        boardToast(TR("Picture added under the move's comment"));
    }
}

void App::findCommentPicture(const fs::path& wanted) {
    dialogs_.openFile(
        [this, wanted](const std::string& path) {
            const fs::path chosen(std::u8string(path.begin(), path.end()));
            std::error_code ec;
            fs::create_directories(wanted.parent_path(), ec);
            if (!fs::copy_file(chosen, wanted, fs::copy_options::overwrite_existing, ec)) {
                boardToast(trf("The picture could not be copied into {}.", pathText(wanted.parent_path())));
                return;
            }
            picture_views_.erase(pathText(wanted));
            boardToast(trf("“{}” is in the game's media folder again", pathText(wanted.filename())));
        },
        {{TR("Pictures (JPEG, PNG)"), "jpg;jpeg;png"}, {TR("All files"), "*"}}, pathText(wanted.filename()));
}

bool App::drawPictureZoom() {
    if (!picture_zoom_) return false;
    const auto& view = pictureView(picture_zoom_->file);
    // Escape, or a click anywhere on it, closes it.
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && keyboard::available()) {
        picture_zoom_.reset();
        return false;
    }
    const ui::TopicRegion topic(guide::topics::CommentPicture);
    const ImVec2 avail  = ImGui::GetContentRegionAvail();
    const float caption = (picture_zoom_->caption.empty() ? 0.0f : ImGui::GetTextLineHeightWithSpacing()) +
                          ImGui::GetTextLineHeightWithSpacing();
    const ImVec2 at     = ImGui::GetCursorScreenPos();
    auto* dl            = ImGui::GetWindowDrawList();
    const float room_h  = std::max(px(60), avail.y - caption);
    if (view.texture != ImTextureID_Invalid && view.width > 0 && view.height > 0) {
        const float s = std::min({avail.x / view.width, room_h / view.height, 2.0f});
        const float w = view.width * s, h = view.height * s;
        const ImVec2 p0(at.x + (avail.x - w) / 2, at.y);
        dl->AddImageRounded(ImTextureRef(view.texture), p0, ImVec2(p0.x + w, p0.y + h), ImVec2(0, 0), ImVec2(1, 1),
                            IM_COL32_WHITE, px(6));
        ImGui::InvisibleButton("##zoom", ImVec2(avail.x, h));
    } else {
        ImGui::InvisibleButton("##zoom", ImVec2(avail.x, px(60)));
        dl->AddText(ImVec2(at.x + px(8), at.y + px(8)), ui::MUTED,
                    view.error.empty() ? TR("Reading the picture…") : view.error.c_str());
    }
    const bool clicked = ImGui::IsItemClicked();
    ImGui::SetItemTooltip("%s", TR("A click or Escape: back to the moves"));
    ImGui::PushTextWrapPos();
    if (!picture_zoom_->caption.empty()) ImGui::TextUnformatted(picture_zoom_->caption.c_str());
    ImGui::TextDisabled(
        "%s", trf("{} · a click or Escape: back to the moves", pathText(picture_zoom_->file.filename())).c_str());
    ImGui::PopTextWrapPos();
    if (clicked) picture_zoom_.reset();
    return true;
}

}  // namespace fcg
