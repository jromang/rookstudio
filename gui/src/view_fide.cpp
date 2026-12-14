// FIDE cards for the players of the databases (#57, mockup M8, board "Prep"): asked of Lichess on demand only (a right
// click on a name of the list, or a button in the game's preview), by the game's FIDE id or by the name, the user
// confirming the match among namesakes; shown under the mouse once known, kept in the profile.
//
// Their photo and their rating month by month (#225, mockup M32, board "Players"): on the card, "Show the photo"
// asks Lichess for it (one request, or two for a card of FIDE's list, whose photo's address Lichess's card gives),
// the setting "Players' photos: on request · always · never" beside it (R1); the curve asked the first time a card
// shows it ("Ask Lichess · Enter"), then completed by each FIDE list downloaded. Both kept in the profile; nothing
// asked during a game on Lichess (R17).

#include <algorithm>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <future>
#include <iterator>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <fmt/include/fmt/format.h>
#include <tour/files.hpp>
#include <tour/util.hpp>

#include "app.hpp"
#include "fide_rating_list.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "picture_decode.hpp"
#include "renderer.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

ImU32 alpha(ImU32 colour, int a) { return (colour & 0x00FFFFFF) | (static_cast<ImU32>(a) << 24); }

std::string dayOf(int64_t seconds) {
    char day[32]           = "";
    const std::time_t when = static_cast<std::time_t>(seconds);
    if (const auto tm = localTimeOf(when)) std::strftime(day, sizeof day, "%Y-%m-%d", &*tm);
    return day;
}

std::string monthKey(int month) { return fmt::format("{:04}-{:02}", month / 100, month % 100); }

// Why a request about the card gave nothing, and its gesture: a line in the card.
bool failureLine(const lichess::Failure& f, const char* id) {
    ui::inlineIcon(ui::Icon::WifiOff, ui::WARN);
    ImGui::SameLine();
    const auto words = f.net == lichess::NetError::Offline || f.net == lichess::NetError::Server
                           ? std::string(TR("Lichess did not answer"))
                       : f.net == lichess::NetError::RateLimited ? std::string(TR("Lichess asks to wait a minute"))
                                                                 : lichess::gaveNothing(f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", words.c_str());
    ImGui::SameLine();
    return ImGui::SmallButton(fmt::format("{}##{}", TR("Try again"), id).c_str());
}

}  // namespace

lichess::FideCards& App::fideCards() {
    if (!fide_cards_)
        fide_cards_ = std::make_unique<lichess::FideCards>(storage_.root() / "lichess-cache" / "fide.json");
    return *fide_cards_;
}

study::FideHistories& App::fideHistories() {
    if (!fide_histories_)
        fide_histories_ =
            std::make_unique<study::FideHistories>(storage_.root() / "lichess-cache" / "fide-history.json");
    return *fide_histories_;
}

std::filesystem::path App::fidePhotoFolder() const { return storage_.root() / "lichess-cache" / "fide-photos"; }

App::FidePhotos App::fidePhotos() {
    if (!fide_photos_) {
        const auto s = storage_.fidePhotos();
        fide_photos_ = s == "always" ? FidePhotos::Always : s == "never" ? FidePhotos::Never : FidePhotos::OnRequest;
    }
    return *fide_photos_;
}

void App::setFidePhotos(FidePhotos photos) {
    fide_photos_ = photos;
    if (!options_.scripted)
        storage_.setFidePhotos(photos == FidePhotos::Always ? "always" : photos == FidePhotos::Never ? "never" : "ask");
}

const App::FidePicture* App::fidePicture(int64_t id) {
    if (const auto it = fide_pictures_.find(id); it != fide_pictures_.end()) return &it->second;
    const auto file = lichess::keptFidePhoto(fidePhotoFolder(), id);
    if (!file) return nullptr;
    FidePicture p;
    std::ifstream in(*file, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (const auto rgba = picture::decode(bytes)) {
        p.texture = render::createTexture(rgba->width, rgba->height, rgba->pixels.data());
        p.width   = rgba->width;
        p.height  = rgba->height;
    }
    p.unreadable = p.texture == ImTextureID_Invalid;
    return &fide_pictures_.emplace(id, p).first->second;
}

void App::askFideCard(std::string name, int64_t id) {
    if (name.empty() || (fide_ask_ && (fide_ask_->card.valid() || fide_ask_->search.valid()))) return;
    fide_popup_       = true;
    fide_ask_         = FideAsk{};
    auto& a           = *fide_ask_;
    a.name            = std::move(name);
    a.id              = id;
    const auto* known = id > 0 ? fideCards().byId(id) : fideCards().byName(a.name);
    if (known) {
        a.shown = *known;
        return;
    }
    if (id > 0)
        a.card = std::async(std::launch::async,
                            [id, stop = jobs_.cancelFlag()] { return lichess::fidePlayer(id, stop.get()); });
    else
        a.search = std::async(std::launch::async, [name = a.name, stop = jobs_.cancelFlag()] {
            return lichess::fideSearch(name, stop.get());
        });
}

void App::showFideCard(lichess::FideCard card, std::string name) {
    fide_popup_ = true;
    fide_ask_   = FideAsk{};
    auto& a     = *fide_ask_;
    a.name      = std::move(name);
    a.id        = card.id;
    // Lichess's card when one is kept: its photo's address, the day it was asked.
    if (const auto* kept = fideCards().byId(card.id)) {
        a.shown = *kept;
    } else {
        a.shown     = std::move(card);
        a.from_list = true;
    }
}

void App::askFidePhoto() {
    if (!fide_ask_ || !fide_ask_->shown || liveGameOn()) return;
    auto& a = *fide_ask_;
    if (a.photo.valid() || a.photo_card.valid()) return;
    a.photo_error = {};
    a.photo_none  = false;
    const auto& c = *a.shown;
    if (!c.photo_small.empty()) {
        a.photo = std::async(std::launch::async, [url = c.photo_small, stop = jobs_.cancelFlag()] {
            return lichess::fidePhoto(url, stop.get());
        });
    } else if (a.from_list || c.asked == 0 || c.photo_unknown) {
        // The card of FIDE's list, or one kept before the photos: Lichess's card first, for the photo's address.
        a.photo_card = std::async(
            std::launch::async, [id = c.id, stop = jobs_.cancelFlag()] { return lichess::fidePlayer(id, stop.get()); });
    } else {
        a.photo_none = true;
    }
}

void App::askFideHistory() {
    if (!fide_ask_ || !fide_ask_->shown || liveGameOn() || fide_ask_->history.valid()) return;
    auto& a         = *fide_ask_;
    a.history_error = {};
    a.history       = std::async(std::launch::async, [id = a.shown->id, stop = jobs_.cancelFlag()] {
        return lichess::fideRatings(id, stop.get());
    });
}

void App::pollFideCards() {
    using namespace std::chrono_literals;
    if (!fide_ask_) return;
    auto& a = *fide_ask_;
    if (isReady(a.card)) {
        auto got = a.card.get();
        if (got.value) {
            fideCards().keep(*got.value, a.name);  // the game gave its id: the card of that name there
            fideCards().save();
            a.shown = std::move(got.value);
        } else {
            a.error = got;
        }
    }
    if (isReady(a.search)) {
        auto got = a.search.get();
        if (!got.value) {
            a.error = got;
        } else if (auto match = lichess::fideMatch(*got.value, a.name)) {
            fideCards().keep(*match, a.name);
            fideCards().save();
            a.shown = std::move(match);
        } else if (got.value->empty()) {
            a.error = lichess::Failure::own(trf("No player called “{}” on FIDE's list.", a.name));
        } else {
            if (got.value->size() > 12) got.value->resize(12);
            a.choices = std::move(got.value);  // the user chooses
        }
    }
    // The photo: Lichess's card first when its address was not known, then the picture, kept with its credit.
    if (isReady(a.photo_card)) {
        auto got = a.photo_card.get();
        if (!got.value) {
            a.photo_error = got;
        } else {
            fideCards().keep(*got.value);
            fideCards().save();
            if (a.shown && a.shown->id == got.value->id) {
                a.shown     = *got.value;
                a.from_list = false;
            }
            if (got.value->photo_small.empty())
                a.photo_none = true;
            else
                a.photo = std::async(std::launch::async, [url = got.value->photo_small, stop = jobs_.cancelFlag()] {
                    return lichess::fidePhoto(url, stop.get());
                });
        }
    }
    if (isReady(a.photo)) {
        auto got = a.photo.get();
        if (!got.value) {
            a.photo_error = got;
        } else if (a.shown) {
            const auto file = lichess::fidePhotoFile(fidePhotoFolder(), a.shown->id, *got.value);
            std::error_code ec;
            std::filesystem::create_directories(file.parent_path(), ec);
            try {
                tour::replaceFile(file, *got.value);
            } catch (const std::exception& e) {
                a.photo_error = lichess::Failure::own(trf("The photo could not be kept: {}.", e.what()));
            }
            if (const auto it = fide_pictures_.find(a.shown->id); it != fide_pictures_.end()) {
                if (it->second.texture != ImTextureID_Invalid) render::destroyTexture(it->second.texture);
                fide_pictures_.erase(it);
            }
        }
    }
    if (isReady(a.history)) {
        auto got = a.history.get();
        if (!got.value) {
            a.history_error = got;
        } else {
            fideHistories().keep(std::move(*got.value));
            fideHistories().save();
        }
    }
}

std::array<study::FideMonths, study::FIDE_SPEEDS> App::fideCurve(int64_t id) {
    std::array<study::FideMonths, study::FIDE_SPEEDS> out;
    const auto* h = fideHistories().byId(id);
    for (int s = 0; s < study::FIDE_SPEEDS; ++s)
        if (h) out[static_cast<std::size_t>(s)] = h->merged(s);
    // The list kept now and its month before, where neither Lichess nor a list kept since gave the month.
    const auto add = [&](int month, const std::array<uint16_t, 3>& ratings) {
        for (std::size_t s = 0; s < study::FIDE_SPEEDS; ++s)
            if (ratings[s] > 0) out[s].emplace(month, ratings[s]);
    };
    if (id > 0 && id <= UINT32_MAX) {
        if (const auto list = fideList())
            if (const auto i = list->byId(static_cast<uint32_t>(id)))
                add(study::fideMonthOf(list->info().month), list->row(*i).ratings);
        if (const auto previous = fidePrevious())
            if (const auto r = previous->ratings(static_cast<uint32_t>(id)))
                add(study::fideMonthOf(previous->month()), *r);
    }
    return out;
}

void App::drawFideCard(const lichess::FideCard& c) {
    ImGui::TextUnformatted((c.title.empty() ? c.name : fmt::format("{} {}", c.title, c.name)).c_str());
    std::string line = c.federation.empty() ? std::string() : c.federation;
    if (c.year > 0) line += (line.empty() ? "" : " · ") + trf("born {}", c.year);
    line += (line.empty() ? "" : " · ") + fmt::format("FIDE {}", c.id);
    if (c.inactive) line += std::string(" · ") + TR("inactive");
    ImGui::TextDisabled("%s", line.c_str());
    const auto rating = [](int r) { return r > 0 ? std::to_string(r) : std::string("–"); };
    ImGui::TextUnformatted(
        trf("Standard {} · Rapid {} · Blitz {}", rating(c.standard), rating(c.rapid), rating(c.blitz)).c_str());
}

void App::drawFidePhoto(FideAsk& a) {
    const auto& c    = *a.shown;
    const float side = px(100);
    const auto* pic  = fidePicture(c.id);
    // The setting "always": asked once by itself, never during a game on Lichess.
    if (!pic && fidePhotos() == FidePhotos::Always && !a.photo_tried && !liveGameOn()) {
        a.photo_tried = true;
        askFidePhoto();
    }
    const auto at = ImGui::GetCursorScreenPos();
    auto* dl      = ImGui::GetWindowDrawList();
    if (pic && pic->texture != ImTextureID_Invalid) {
        const float scale = std::min(side / static_cast<float>(pic->width), side / static_cast<float>(pic->height));
        const ImVec2 size(static_cast<float>(pic->width) * scale, static_cast<float>(pic->height) * scale);
        ImGui::Image(ImTextureRef(pic->texture), size);
        ui::topic(guide::topics::FidePhotoHistory);
        // Its credit under it, as Lichess gives it.
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + side);
        ImGui::TextDisabled("%s",
                            c.photo_credit.empty() ? TR("Photo: Lichess") : trf("Photo: {}", c.photo_credit).c_str());
        ImGui::PopTextWrapPos();
        return;
    }
    const bool asking = a.photo.valid() || a.photo_card.valid();
    const bool locked = liveGameOn() != nullptr;
    const bool can    = !asking && !locked && !(pic && pic->unreadable) && !a.photo_none;
    ImGui::PushID("fide_photo");
    const bool clicked = ImGui::InvisibleButton("##photo", ImVec2(side, side)) && can;
    const bool hovered = ImGui::IsItemHovered();
    ui::topic(guide::topics::FidePhotoHistory);
    ImGui::PopID();
    dl->AddRectFilled(at, ImVec2(at.x + side, at.y + side), alpha(ui::ACCENT, hovered && can ? 48 : 26), px(6));
    // Its dashed border.
    const ImU32 border = alpha(ui::ACCENT, 200);
    for (float t = 0; t < side; t += px(8)) {
        const float e = std::min(t + px(4), side);
        dl->AddLine(ImVec2(at.x + t, at.y), ImVec2(at.x + e, at.y), border);
        dl->AddLine(ImVec2(at.x + t, at.y + side), ImVec2(at.x + e, at.y + side), border);
        dl->AddLine(ImVec2(at.x, at.y + t), ImVec2(at.x, at.y + e), border);
        dl->AddLine(ImVec2(at.x + side, at.y + t), ImVec2(at.x + side, at.y + e), border);
    }
    // What the place says, each line centred, a little smaller than the text. Each is one message with its line
    // break, so that a translation may put the break where its words allow (or leave it out).
    const char* says = asking                   ? TR("Asking Lichess…")
                       : a.photo_none           ? TR("No photo\non Lichess")
                       : pic && pic->unreadable ? TR("This build\ncannot show it")
                       : locked                 ? TR("Not during\na game")
                                                : TR("Show the photo\nLichess, ~5 KB");
    std::vector<std::string> lines;
    for (std::string_view rest = says;;) {
        const auto cut = rest.find('\n');
        lines.emplace_back(rest.substr(0, cut));
        if (cut == std::string_view::npos) break;
        rest.remove_prefix(cut + 1);
    }
    {
        const float size  = ImGui::GetFontSize() * 0.82f;
        const float line  = size * 1.25f;
        float y           = at.y + (side - line * static_cast<float>(lines.size())) / 2;
        const ImU32 color = can ? ui::ACCENT : ImGui::GetColorU32(ImGuiCol_TextDisabled);
        for (std::size_t k = 0; k < lines.size(); ++k, y += line) {
            const auto w = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, lines[k].c_str()).x;
            dl->AddText(ImGui::GetFont(), size, ImVec2(at.x + (side - w) / 2, y), k == 0 ? color : alpha(color, 170),
                        lines[k].c_str());
        }
    }
    if (hovered && can)
        ImGui::SetTooltip("%s", a.from_list || c.photo_unknown || c.photo_small.empty()
                                    ? TR("Two requests to Lichess, without an account: this player's card (FIDE id), "
                                         "for its photo's address, then the photo. Kept in your profile, never sent "
                                         "anywhere.")
                                    : TR("One request to Lichess, without an account: this player's photo. Kept in "
                                         "your profile, never sent anywhere."));
    if (clicked) askFidePhoto();
    if (a.photo_error.failed()) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + side);
        if (failureLine(a.photo_error, "photo")) askFidePhoto();
        ImGui::PopTextWrapPos();
    }
}

void App::drawFideHistory(FideAsk& a) {
    const auto& c     = *a.shown;
    const auto curve  = fideCurve(c.id);
    const auto* kept  = fideHistories().byId(c.id);
    const bool asking = a.history.valid();
    const bool locked = liveGameOn() != nullptr;
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::TextUnformatted(TR("Their FIDE rating, month by month"));

    // The curve: the months of all speeds on one axis, the ratings on the other.
    int first = 0, last = 0, low = 99999, high = 0;
    for (const auto& months : curve)
        for (const auto& [month, rating] : months) {
            first = first == 0 ? month : std::min(first, month);
            last  = std::max(last, month);
            low   = std::min(low, rating);
            high  = std::max(high, rating);
        }
    const float w  = std::max(px(300), ImGui::GetContentRegionAvail().x);
    const float h  = px(150);
    const auto at  = ImGui::GetCursorScreenPos();
    auto* dl       = ImGui::GetWindowDrawList();
    const float lm = px(40), bm = px(18), tm = px(8), rm = px(8);
    const ImU32 bg  = alpha(ui::ACCENT, 14);
    const ImU32 ink = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    dl->AddRectFilled(at, ImVec2(at.x + w, at.y + h), bg, px(6));
    ImGui::InvisibleButton("##fide_curve", ImVec2(w, h));
    const bool hovered = ImGui::IsItemHovered();
    if (first > 0 && last >= first) {
        // Rounded to 50 points, at least 100 apart.
        low  = (low / 50) * 50;
        high = ((high + 49) / 50) * 50;
        if (high - low < 100) {
            low -= 50;
            high = low + 100;
        }
        const auto index = [](int month) { return (month / 100) * 12 + (month % 100 - 1); };
        const int i0 = index(first), i1 = std::max(index(last), i0 + 1);
        const auto X = [&](int month) {
            return at.x + lm + (w - lm - rm) * static_cast<float>(index(month) - i0) / static_cast<float>(i1 - i0);
        };
        const auto Y = [&](int rating) {
            return at.y + tm +
                   (h - tm - bm) * (1.0f - static_cast<float>(rating - low) / static_cast<float>(high - low));
        };
        // Three lines of ratings, the years under the axis.
        for (int k = 0; k < 3; ++k) {
            const int r = low + (high - low) * k / 2;
            dl->AddLine(ImVec2(at.x + lm, Y(r)), ImVec2(at.x + w - rm, Y(r)), alpha(ink, 60));
            const auto label = std::to_string(r);
            dl->AddText(ImVec2(at.x + px(4), Y(r) - ImGui::GetFontSize() * 0.5f), ink, label.c_str());
        }
        // The years, each at its January, as many as fit without touching; the last one always.
        const int y0 = first / 100, y1 = last / 100;
        const float year_w = ImGui::CalcTextSize("0000").x + px(8);
        const auto year_x  = [&](int y) {
            return std::min(X(std::max(first, y * 100 + 1)), at.x + w - rm - year_w + px(8));
        };
        const float last_x = year_x(y1);
        float next_free    = at.x + lm;
        for (int y = y0; y <= y1; ++y) {
            const float x = year_x(y);
            if (x < next_free || (y < y1 && x + year_w > last_x)) continue;
            dl->AddText(ImVec2(x, at.y + h - bm + px(2)), ink, std::to_string(y).c_str());
            next_free = x + year_w;
        }
        // Rapid and blitz lighter, standard over them in the accent; a gap where a list month lacks.
        const ImU32 colours[study::FIDE_SPEEDS] = {ui::ACCENT, alpha(ui::ACCENT, 120), alpha(ui::ACCENT, 70)};
        for (int s = study::FIDE_SPEEDS - 1; s >= 0; --s) {
            const auto colour = colours[s];
            for (const auto& line : study::fideCurveLines(curve[static_cast<std::size_t>(s)])) {
                if (line.size() == 1) {
                    dl->AddCircleFilled(ImVec2(X(line[0].first), Y(line[0].second)), px(s == 0 ? 2.2f : 1.6f), colour);
                    continue;
                }
                std::vector<ImVec2> points;
                points.reserve(line.size());
                for (const auto& [month, rating] : line) points.emplace_back(X(month), Y(rating));
                dl->AddPolyline(points.data(), static_cast<int>(points.size()), colour, ImDrawFlags_None,
                                px(s == 0 ? 2.0f : 1.4f));
            }
        }
        // Under the mouse: the month and its ratings.
        if (hovered) {
            const float mx    = ImGui::GetIO().MousePos.x;
            const float share = std::clamp((mx - at.x - lm) / std::max(1.0f, w - lm - rm), 0.0f, 1.0f);
            const int i       = i0 + static_cast<int>(std::lround(share * static_cast<float>(i1 - i0)));
            const int month   = (i / 12) * 100 + i % 12 + 1;
            dl->AddLine(ImVec2(X(month), at.y + tm), ImVec2(X(month), at.y + h - bm), alpha(ink, 120));
            std::string said                      = fide::monthText(monthKey(month));
            const char* names[study::FIDE_SPEEDS] = {TR("standard"), TR("rapid"), TR("blitz")};
            bool any                              = false;
            for (std::size_t s = 0; s < study::FIDE_SPEEDS; ++s)
                if (const auto it = curve[s].find(month); it != curve[s].end()) {
                    said += fmt::format("{}{} {}", any ? " · " : ": ", names[s], it->second);
                    any = true;
                }
            if (!any) said += std::string(" · ") + TR("no rating that month");
            ImGui::SetTooltip("%s", said.c_str());
        }
    }
    // Nothing of Lichess yet: under the curve, the gesture and what it sends.
    if (!kept) {
        if (first == 0) {
            const char* none = TR("No month yet");
            const auto size  = ImGui::CalcTextSize(none);
            dl->AddText(ImVec2(at.x + (w - size.x) / 2, at.y + (h - size.y) / 2), ink, none);
        }
        ImGui::BeginDisabled(asking || locked);
        if (ui::primaryButton(asking ? TR("Asking Lichess…") : TR("Ask Lichess · Enter")) ||
            (!asking && !locked && keyboard::enterPressed() && !ImGui::GetIO().WantTextInput))
            askFideHistory();
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", locked ? TR("Not during a game on Lichess (fair play).")
                                  : first > 0
                                      ? TR("One request with the FIDE id, without an account; until then, the months "
                                           "of the FIDE lists in your profile.")
                                      : TR("One request with the FIDE id, without an account."));
    }
    if (a.history_error.failed() && failureLine(a.history_error, "history")) askFideHistory();
    // Its legend, and where it comes from.
    {
        const char* names[study::FIDE_SPEEDS]   = {TR("Standard rating"), TR("Rapid rating"), TR("Blitz rating")};
        const ImU32 colours[study::FIDE_SPEEDS] = {ui::ACCENT, alpha(ui::ACCENT, 120), alpha(ui::ACCENT, 70)};
        for (std::size_t s = 0; s < study::FIDE_SPEEDS; ++s) {
            if (s > 0) ImGui::SameLine(0, px(12));
            const auto p  = ImGui::GetCursorScreenPos();
            const float y = p.y + ImGui::GetTextLineHeight() / 2;
            dl->AddLine(ImVec2(p.x, y), ImVec2(p.x + px(14), y), colours[s], px(s == 0 ? 2.0f : 1.4f));
            ImGui::Dummy(ImVec2(px(16), ImGui::GetTextLineHeight()));
            ImGui::SameLine(0, px(4));
            ImGui::TextDisabled("%s", names[s]);
        }
        if (kept) {
            ImGui::PushTextWrapPos(0);
            ImGui::TextDisabled("%s", trf("From Lichess, asked on {}; completed by the FIDE lists you download. A gap: "
                                          "a list without them.",
                                          dayOf(kept->asked))
                                          .c_str());
            ImGui::PopTextWrapPos();
        }
    }
}

void App::drawFidePopup() {
    if (std::exchange(fide_popup_, false)) ImGui::OpenPopup("##fide_card");
    const bool card = fide_ask_ && fide_ask_->shown;
    ImGui::SetNextWindowSizeConstraints(ImVec2(ImGui::GetFontSize() * (card ? 30 : 18), 0),
                                        ImVec2(ImGui::GetFontSize() * (card ? 38 : 30), FLT_MAX));
    const ui::Popup popup("##fide_card");
    if (!popup) return;
    if (!fide_ask_) {
        ImGui::CloseCurrentPopup();
        return;
    }
    auto& a = *fide_ask_;
    drawFideAsk(a);
}

void App::drawFideAsk(FideAsk& a) {
    const ui::TopicRegion topic(guide::topics::FideCards);  // its group closed before the popup
    ImGui::PushTextWrapPos(0);
    if (a.card.valid() || a.search.valid()) {
        ImGui::TextUnformatted(trf("Asking Lichess for {}'s FIDE card…", a.name).c_str());
        ImGui::TextDisabled("%s", a.id > 0 ? TR("Sent: the FIDE id the game gives, without an account.")
                                           : TR("Sent: the name, without an account."));
    } else if (a.error.failed()) {  // asked without an account: a notice, nothing to repair here (#141)
        drawRepairNotice(lichessNotice(a.error, lichess::describe(a.error), lichessAccess(), {}), "fide_ask");
    } else if (a.choices) {
        ImGui::TextUnformatted(trf("Players called like “{}” on FIDE's list: which one is it?", a.name).c_str());
        std::optional<lichess::FideCard> chosen;
        for (const auto& c : *a.choices) {
            std::string line = c.title.empty() ? c.name : fmt::format("{} {}", c.title, c.name);
            if (!c.federation.empty()) line += " · " + c.federation;
            if (c.year > 0) line += " · " + trf("born {}", c.year);
            if (c.standard > 0) line += fmt::format(" · {}", c.standard);
            if (ImGui::Selectable(fmt::format("{}##fide{}", line, c.id).c_str(), false,
                                  ImGuiSelectableFlags_DontClosePopups))
                chosen = c;
        }
        ImGui::TextDisabled("%s", TR("The one chosen is kept for this name, in your profile."));
        if (chosen) {
            fideCards().keep(*chosen, a.name);
            fideCards().save();
            a.shown = std::move(chosen);
            a.choices.reset();
        }
    } else if (a.shown) {
        // The photo (#225) beside the card's lines, unless the setting says never.
        const bool photos = fidePhotos() != FidePhotos::Never;
        if (photos) {
            ImGui::BeginGroup();
            drawFidePhoto(a);
            ImGui::EndGroup();
            ImGui::SameLine(0, px(14));
        }
        ImGui::BeginGroup();
        drawFideCard(*a.shown);
        if (ImGui::SmallButton(TR("On lichess.org"))) SDL_OpenURL(lichess::fideUrl(*a.shown).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(trf("Dossier of {}", a.name).c_str())) {  // #90
            study::DossierSubject subject;
            subject.name = a.name;
            subject.fide = a.shown->id;
            subject.born = a.shown->year;
            ImGui::CloseCurrentPopup();
            openDossier(std::move(subject));
        }
        if (a.from_list)
            ImGui::TextDisabled("%s", TR("From FIDE's list in your profile."));
        else if (a.shown->asked > 0)
            ImGui::TextDisabled("%s", trf("From Lichess, which keeps FIDE's list; asked on {}, kept in your profile.",
                                          dayOf(a.shown->asked))
                                          .c_str());
        ImGui::EndGroup();
        // Its rating month by month (#225), and the photos' setting.
        const ui::TopicRegion photo_topic(guide::topics::FidePhotoHistory);
        drawFideHistory(a);
        // The photos' setting, on the card itself (R1).
        ImGui::TextDisabled("%s", TR("Players' photos:"));
        const auto setting = fidePhotos();
        ImGui::SameLine();
        if (ui::chip(TR("on request"), setting == FidePhotos::OnRequest, "photos_ask"))
            setFidePhotos(FidePhotos::OnRequest);
        ImGui::SameLine();
        if (ui::chip(TR("always"), setting == FidePhotos::Always, "photos_always")) setFidePhotos(FidePhotos::Always);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Each card shown asks Lichess for its photo by itself: one request a player, "
                                       "never during a game on Lichess."));
        ImGui::SameLine();
        if (ui::chip(TR("never"), setting == FidePhotos::Never, "photos_never")) setFidePhotos(FidePhotos::Never);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("No photo shown nor asked; those kept stay in your profile."));
    }
    ImGui::PopTextWrapPos();
}

}  // namespace fcg
