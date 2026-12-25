#include "publish_video.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <optional>
#include <thread>

#include <fmt/include/fmt/format.h>

#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>

#include "board_text.hpp"
#include "board_view.hpp"
#include "i18n.hpp"
#include "publish_doc.hpp"
#include "publish_text.hpp"
#include "video_writer.hpp"

namespace fcg::publish {

namespace {

constexpr Rgba GROUND{27, 32, 40, 255};
constexpr Rgba BRIGHT{240, 243, 247, 255};
constexpr Rgba QUIET{178, 187, 200, 255};
constexpr double READING_SPEED  = 15;   // letters a second
constexpr double REAL_TIME_MOST = 300;  // seconds: the whole game, at its clocks' rhythm

int lastPly(const VideoGame& g, const VideoOptions& o) {
    const int count = static_cast<int>(g.game.moves.size());
    return o.to < 0 ? count : std::clamp(o.to, 0, count);
}

std::string commentOf(const VideoGame& g, int ply) {
    if (ply == 0) return study::shownText(g.game.pre_comment, g.game.pre_langs, g.lang);
    const auto& n = g.game.moves[static_cast<std::size_t>(ply - 1)].notes;
    return study::shownText(n.after, n.after_langs, g.lang);
}

// A text on lines `width` wide, `most` of them, the last ending with "…" when there is more.
std::vector<std::string> wrapped(const std::string& text, FontId font, float em, float width, int most) {
    std::vector<std::string> lines;
    std::string line;
    const auto fits  = [&](const std::string& s) { return textWidth(printable(s), font, em) <= width; };
    std::size_t at   = 0;
    const auto words = [&]() -> std::optional<std::string> {
        while (at < text.size() && (text[at] == ' ' || text[at] == '\n')) ++at;
        if (at >= text.size()) return std::nullopt;
        // Chinese has no spaces: a character is a word there.
        const auto end  = std::min(text.find_first_of(" \n", at), text.size());
        auto word       = text.substr(at, end - at);
        const auto wide = utf32(word);
        if (std::any_of(wide.begin(), wide.end(), wideChar)) word = utf8(std::u32string_view(wide).substr(0, 1));
        at += word.size();
        return word;
    };
    bool glued = false;
    while (const auto word = words()) {
        const bool space = !line.empty() && !glued;
        const auto next  = line + (space ? " " : "") + *word;
        if (line.empty() || fits(next)) {
            line = next;
        } else {
            lines.push_back(line);
            line = *word;
        }
        const auto wide = utf32(*word);
        glued           = !wide.empty() && wideChar(wide.back());
    }
    if (!line.empty()) lines.push_back(line);
    if (static_cast<int>(lines.size()) > most) {
        lines.resize(static_cast<std::size_t>(std::max(1, most)));
        auto last = utf32(lines.back());
        while (!last.empty() && !fits(utf8(last) + "…")) last.pop_back();
        lines.back() = utf8(last) + "…";
    }
    return lines;
}

std::string moveName(const VideoGame& g, int ply) {
    const auto before = boardAt(g.game, g.chess960, ply - 1);
    const auto& m     = g.game.moves[static_cast<std::size_t>(ply - 1)];
    std::string name =
        fmt::format("{}{}{}", before.fullMoveNumber(), m.mover == chess::Color::WHITE ? "." : "…", localSan(m.san));
    for (const auto nag : m.notes.nags)
        if (nag <= 9) name += nagSign(nag);
    return name;
}

// White's share of the bar, from the evaluation of the last move that has one.
double whiteShare(const ReplayGame& game, int ply) {
    for (int p = ply; p > 0; --p) {
        const auto& m = game.moves[static_cast<std::size_t>(p - 1)];
        if (!m.score) continue;
        const bool white = m.mover == chess::Color::WHITE;
        if (m.score->type == fastchess::ScoreType::MATE)
            return static_cast<double>(evalBarFraction(0, true, (m.score->value > 0) == white ? 1 : -1));
        if (m.score->type != fastchess::ScoreType::CP) continue;
        return static_cast<double>(
            evalBarFraction(static_cast<int>(white ? m.score->value : -m.score->value), false, 0));
    }
    return 0.5;
}

}  // namespace

std::array<int, 2> videoSize(const VideoOptions& o) {
    const int h = std::clamp(o.height, 240, 2160) / 2 * 2;
    switch (o.frame) {
        case VideoFrame::Square:
            return {h, h};
        case VideoFrame::Tall:
            return {h, h * 16 / 9 / 2 * 2};
        default:
            return {h * 16 / 9 / 2 * 2, h};
    }
}

bool hasClocks(const ReplayGame& game) {
    std::size_t n = 0;
    for (const auto& m : game.moves) n += m.clock_ms.has_value();
    return n > 4 && n * 10 >= game.moves.size() * 9;
}

std::vector<VideoStep> videoSteps(const VideoGame& g, const VideoOptions& o, const std::vector<double>& heard) {
    std::vector<VideoStep> steps;
    if (o.titles) steps.push_back({-1, TITLE_SECONDS});
    const int to = lastPly(g, o), from = std::clamp(o.from, 0, to);
    // The time each move took, by its side's clock.
    std::vector<double> took(static_cast<std::size_t>(to) + 1, 0);
    double all = 0;
    if (o.real_time && hasClocks(g.game)) {
        for (int p = std::max(from + 1, 3); p <= to; ++p) {
            const auto& now  = g.game.moves[static_cast<std::size_t>(p - 1)].clock_ms;
            const auto& then = g.game.moves[static_cast<std::size_t>(p - 3)].clock_ms;
            if (now && then)
                took[static_cast<std::size_t>(p)] = std::max(0.0, static_cast<double>(*then - *now) / 1000);
            all += took[static_cast<std::size_t>(p)];
        }
    }
    const double pace = all > REAL_TIME_MOST ? REAL_TIME_MOST / all : 1;
    for (int p = from; p <= to; ++p) {
        // The position stays until the next move is played.
        double s = p == to ? o.last : o.move;
        if (all > 0 && p < to) s = std::max(0.4, took[static_cast<std::size_t>(p) + 1] * pace);
        if (o.comments && o.reading)
            if (const auto text = commentOf(g, p); !text.empty())
                s = std::max(s, 1.0 + static_cast<double>(utf32(text).size()) / READING_SPEED);
        if (static_cast<std::size_t>(p) < heard.size()) s = std::max(s, heard[static_cast<std::size_t>(p)] + 0.25);
        steps.push_back({p, s});
    }
    return steps;
}

double videoSeconds(const std::vector<VideoStep>& steps) {
    double s = 0;
    for (const auto& step : steps) s += step.seconds;
    return s;
}

struct VideoPainter::Impl {
    VideoGame g;
    VideoOptions o;
    int w = 0, h = 0;
    float u  = 1;                  // pixels to a unit: 1080 of them make the short side
    int side = 0, bx = 0, by = 0;  // the board
    // The step drawn last: the ground without what moves, the pieces that move, what is over them.
    int shown = -2;
    Image ground, over, out;
    struct Moving {
        Image tile;
        float x0, y0, x1, y1;
    };
    std::vector<Moving> moving;
    std::optional<Image> taken;  // a captured piece, there until the other arrives
    int taken_x = 0, taken_y = 0;
    bool still = false;  // `out` holds the step at rest

    void text(Drawing& d, const std::string& s, FontId font, float em, float x, float baseline, Rgba c) const {
        d.text(printable(s), font, em * u, x * u, baseline * u, c);
    }

    Image tileOf(chess::Piece piece) const {
        const int sq     = side / 8;
        const auto tiles = pieceTiles(*g.pieces, sq);
        Image t;
        t.width = t.height = sq;
        t.rgba.resize(static_cast<std::size_t>(sq) * sq * 4);
        if (tiles->empty()) return t;
        const auto index = static_cast<std::size_t>(pieceIndex(piece));
        for (int y = 0; y < sq; ++y)
            std::memcpy(&t.rgba[static_cast<std::size_t>(y) * sq * 4],
                        &(*tiles)[(static_cast<std::size_t>(y) * sq * 12 + index * static_cast<std::size_t>(sq)) * 4],
                        static_cast<std::size_t>(sq) * 4);
        return t;
    }
    [[nodiscard]] std::array<float, 2> cornerOf(chess::Square s) const {
        const int file = static_cast<int>(s.file()), rank = static_cast<int>(s.rank());
        const auto sq = static_cast<float>(side) / 8;
        return {static_cast<float>(bx) + sq * static_cast<float>(o.flipped ? 7 - file : file),
                static_cast<float>(by) + sq * static_cast<float>(o.flipped ? rank : 7 - rank)};
    }

    // The words, in units: the players, the move, its comment, the moves before it.
    void words(Drawing& d, int ply) const {
        const auto bigger = [&](float em, const std::string& s, FontId f, float room) {
            const float width = textWidth(printable(s), f, em);
            return width > room ? em * room / width : em;
        };
        const auto player = [&](chess::Color c, float x, float base, float em, float room) {
            const auto& name = c == chess::Color::WHITE ? g.white : g.black;
            d.circle((x + em * 0.35f) * u, (base - em * 0.34f) * u, em * 0.3f * u,
                     c == chess::Color::WHITE ? Rgba{250, 250, 250, 255} : Rgba{12, 14, 17, 255}, QUIET,
                     em * 0.05f * u);
            const float fit = bigger(em, name, FontId::SemiBold, room - em);
            text(d, name, FontId::SemiBold, fit, x + em, base, BRIGHT);
        };
        const bool last         = ply == lastPly(g, o);
        const auto move         = ply > 0 ? moveName(g, ply) : std::string();
        const auto said         = o.comments ? commentOf(g, ply) : std::string();
        const std::string shown = o.titles && last && !g.result.empty() && g.result != "*"
                                      ? (move.empty() ? g.result : move + "   " + g.result)
                                      : move;
        // The moves that led there, the last ones.
        const auto before = [&](float em, float room) {
            std::string line;
            for (int p = ply - 1; p > 0; --p) {
                const auto n    = moveName(g, p);
                const bool dark = g.game.moves[static_cast<std::size_t>(p - 1)].mover == chess::Color::BLACK;
                // Black's number only at the head of the line.
                const auto bare = dark ? n.substr(n.find("…") + 3) : n;
                const auto next = bare + (line.empty() ? "" : " ") + line;
                if (textWidth(printable(next), FontId::Regular, em) > room) break;
                line = next;
            }
            return line;
        };
        const auto top    = o.flipped ? chess::Color::WHITE : chess::Color::BLACK;
        const auto bottom = o.flipped ? chess::Color::BLACK : chess::Color::WHITE;
        if (o.frame == VideoFrame::Wide) {
            const float x = 1080 + (o.eval_bar ? 24.0f : 0.0f), room = 1920 - x - 60;
            player(top, x, 98, 38, room);
            player(bottom, x, 152, 38, room);
            text(d,
                 wrapped(g.event, FontId::Regular, 27, room, 1).empty()
                     ? ""
                     : wrapped(g.event, FontId::Regular, 27, room, 1)[0],
                 FontId::Regular, 27, x, 206, QUIET);
            text(d, shown, FontId::SemiBold, bigger(80, shown, FontId::SemiBold, room), x, 356, BRIGHT);
            float y = 430;
            for (const auto& line : wrapped(said, FontId::Regular, 36, room, 9)) {
                text(d, line, FontId::Regular, 36, x, y, BRIGHT);
                y += 52;
            }
            text(d, before(30, room), FontId::Regular, 30, x, 1012, QUIET);
        } else if (o.frame == VideoFrame::Square) {
            const float x = 60, room = 960;
            player(top, x, 58, 30, room / 2 - 20);
            player(bottom, x + room / 2, 58, 30, room / 2);
            const float base = 984;
            text(d, shown, FontId::SemiBold, 46, x, base, BRIGHT);
            const float after = x + textWidth(printable(shown), FontId::SemiBold, 46) + 28;
            const auto lines =
                wrapped(said.empty() ? before(26, x + room - after) : said, FontId::Regular, 27, x + room - after, 3);
            float y = lines.size() > 1 ? base - 18 : base - 4;
            for (const auto& line : lines) {
                text(d, line, FontId::Regular, 27, after, y, said.empty() ? QUIET : BRIGHT);
                y += 36;
            }
        } else {
            const float x = 48, room = 984;
            player(top, x, 150, 44, room);
            player(bottom, x, 1324, 44, room);
            text(d, shown, FontId::SemiBold, bigger(84, shown, FontId::SemiBold, room), x, 1452, BRIGHT);
            float y = 1528;
            for (const auto& line : wrapped(said, FontId::Regular, 40, room, 5)) {
                text(d, line, FontId::Regular, 40, x, y, BRIGHT);
                y += 56;
            }
            text(d, before(32, room), FontId::Regular, 32, x, 1838, QUIET);
        }
    }

    void title() {
        ground.width  = w;
        ground.height = h;
        ground.fill(GROUND);
        Drawing d;
        d.width        = static_cast<float>(w);
        d.height       = static_cast<float>(h);
        const float cx = static_cast<float>(w) / u / 2, cy = static_cast<float>(h) / u / 2, room = cx * 2 - 160;
        const auto centred = [&](const std::string& s, FontId f, float em, float base, Rgba c) {
            const float width = textWidth(printable(s), f, em);
            const float fit   = width > room ? em * room / width : em;
            text(d, s, f, fit, cx - textWidth(printable(s), f, fit) / 2, base, c);
        };
        centred(g.white, FontId::SemiBold, 76, cy - 70, BRIGHT);
        centred("–", FontId::Regular, 50, cy - 5, QUIET);
        centred(g.black, FontId::SemiBold, 76, cy + 80, BRIGHT);
        centred(g.event, FontId::Regular, 36, cy + 170, QUIET);
        ground.blend(rasterize(d));
        out = ground;
    }

    void step(int ply) {
        shown = ply;
        still = false;
        moving.clear();
        taken.reset();
        if (ply < 0) return title();
        ground.width  = w;
        ground.height = h;
        ground.fill(GROUND);
        // The words and the bar.
        Drawing d;
        d.width  = static_cast<float>(w);
        d.height = static_cast<float>(h);
        words(d, ply);
        if (o.eval_bar) {
            const float x = static_cast<float>(bx) - 24 * u, wide = 14 * u, high = static_cast<float>(side);
            const auto white = static_cast<float>(whiteShare(g.game, ply)) * high;
            const auto y     = static_cast<float>(by);
            d.rect(x, y, wide, high, {70, 78, 90, 255});
            if (o.flipped)
                d.rect(x, y, wide, white, BRIGHT);
            else
                d.rect(x, y + high - white, wide, white, BRIGHT);
        }
        ground.blend(rasterize(d));
        over = {};
        if (o.board) {
            out = ground;
            return;
        }
        // The board: its squares, the pieces that stay; those that move apart.
        auto spec        = diagramAt(g.game, g.chess960, ply, &g.start_notes, g.colours);
        spec.flipped     = o.flipped;
        spec.coordinates = true;
        spec.caption.clear();
        if (!o.last_move) spec.last_move.reset();
        if (!o.marks) {
            spec.arrows.clear();
            spec.squares.clear();
        }
        std::vector<std::pair<chess::Square, chess::Square>> slides;
        if (ply > 0) {
            const auto before = boardAt(g.game, g.chess960, ply - 1);
            const auto move   = g.game.moves[static_cast<std::size_t>(ply - 1)].move;
            slides.emplace_back(move.from(), displayedTarget(move));
            if (move.typeOf() == chess::Move::CASTLING) {
                const bool king_side = move.to().index() > move.from().index();
                slides.emplace_back(move.to(), chess::Square(chess::File(king_side ? 5 : 3), move.from().rank()));
            } else if (const auto piece = before.at(move.to()); piece != chess::Piece::NONE) {
                taken             = tileOf(piece);
                const auto [x, y] = cornerOf(move.to());
                taken_x           = static_cast<int>(std::lround(x));
                taken_y           = static_cast<int>(std::lround(y));
            }
            for (const auto& [from, to] : slides) {
                // A promoted piece arrives as the pawn it was.
                const auto piece = before.at(from);
                const auto a = cornerOf(from), b = cornerOf(to);
                if (piece != chess::Piece::NONE) moving.push_back({tileOf(piece), a[0], a[1], b[0], b[1]});
                spec.pieces[static_cast<std::size_t>(to.index())] = chess::Piece::NONE;
            }
        }
        const auto layers = diagramLayers(spec, static_cast<float>(side));
        ground.blend(rasterize(layers.under), bx, by);
        for (const auto& p : layers.pieces)
            ground.blend(tileOf(p.piece), bx + static_cast<int>(std::lround(p.x)),
                         by + static_cast<int>(std::lround(p.y)));
        over = rasterize(layers.over);
    }

    // The step at rest: its pieces on their squares.
    void rest(int ply) {
        out = ground;
        if (ply > 0) {
            const auto board = boardAt(g.game, g.chess960, ply);
            const auto put   = [&](chess::Square s) {
                const auto piece = board.at(s);
                if (piece == chess::Piece::NONE) return;
                const auto [x, y] = cornerOf(s);
                out.blend(tileOf(piece), static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)));
            };
            const auto move = g.game.moves[static_cast<std::size_t>(ply - 1)].move;
            put(displayedTarget(move));
            if (move.typeOf() == chess::Move::CASTLING)
                put(chess::Square(chess::File(move.to().index() > move.from().index() ? 5 : 3), move.from().rank()));
        }
        if (!over.rgba.empty()) out.blend(over, bx, by);
        still = true;
    }
};

VideoPainter::VideoPainter(const VideoGame& game, const VideoOptions& options) : impl_(std::make_unique<Impl>()) {
    auto& m           = *impl_;
    m.g               = game;
    m.o               = options;
    const auto [w, h] = videoSize(options);
    m.w               = w;
    m.h               = h;
    m.u               = static_cast<float>(std::min(w, h)) / 1080.0f;
    const auto place  = [&](float x, float y, float side) {
        m.side = static_cast<int>(side * m.u) / 8 * 8;  // whole squares: the pieces' images land on pixels
        m.bx   = static_cast<int>(std::lround(x * m.u));
        m.by   = static_cast<int>(std::lround(y * m.u));
    };
    if (options.frame == VideoFrame::Wide)
        place(60 + (options.eval_bar ? 24.0f : 0.0f), 60, 960);
    else if (options.frame == VideoFrame::Square)
        place(112, 82, 856);
    else
        place(options.eval_bar ? 48.0f : 36.0f, 200, 1008);
}
VideoPainter::~VideoPainter() = default;

const Image& VideoPainter::paint(const VideoStep& step, double seconds, double along) {
    auto& m = *impl_;
    if (step.ply != m.shown) m.step(step.ply);
    if (step.ply < 0) return m.out;
    if (m.o.board) {
        const auto board = m.o.board(step.ply, seconds, along, m.side);
        m.out            = m.ground;
        if (!board.rgba.empty()) m.out.blend(board, m.bx, m.by);
        return m.out;
    }
    if (seconds >= SLIDE_SECONDS || m.moving.empty()) {
        if (!m.still) m.rest(step.ply);
        return m.out;
    }
    // Slowing down as it arrives.
    const double t = std::clamp(seconds / SLIDE_SECONDS, 0.0, 1.0);
    const auto e   = static_cast<float>(1 - (1 - t) * (1 - t) * (1 - t));
    m.out          = m.ground;
    m.still        = false;
    if (m.taken) m.out.blend(*m.taken, m.taken_x, m.taken_y);
    for (auto it = m.moving.rbegin(); it != m.moving.rend(); ++it)
        m.out.blend(it->tile, static_cast<int>(std::lround(it->x0 + (it->x1 - it->x0) * e)),
                    static_cast<int>(std::lround(it->y0 + (it->y1 - it->y0) * e)));
    return m.out;
}

std::string makeVideo(const std::filesystem::path& file, const VideoGame& game, const VideoOptions& options,
                      VideoProgress* progress, const std::atomic<bool>* cancel) {
    const auto stopped = [&] { return cancel && *cancel; };
    // Every move's sound first: a move said is heard to its end before the next.
    std::vector<std::vector<float>> sounds;
    std::vector<double> heard;
    if (options.sound) {
        const int to = lastPly(game, options);
        for (int p = 0; p <= to; ++p) {
            sounds.push_back(p > options.from ? options.sound(p) : std::vector<float>());
            heard.push_back(sounds.back().empty()
                                ? 0
                                : SLIDE_SECONDS + static_cast<double>(sounds.back().size()) / video::SOUND_RATE);
        }
    }
    const auto steps   = videoSteps(game, options, heard);
    const double total = std::max(0.1, videoSeconds(steps));
    if (progress) progress->total = static_cast<int>(steps.size());
    video::Writer writer;
    video::WriteFormat format;
    const auto [w, h] = videoSize(options);
    format.width      = w;
    format.height     = h;
    format.fps        = options.fps;
    format.sound      = static_cast<bool>(options.sound);
    if (auto error = writer.open(file, format); !error.empty()) return error;
    VideoPainter painter(game, options);
    double begun  = 0;
    int64_t frame = 0, sample = 0;
    std::vector<float> tail;  // sound of the steps before, not written yet
    for (const auto& step : steps) {
        const double end  = begun + step.seconds;
        const auto end_at = static_cast<int64_t>(std::llround(end * options.fps));
        const auto at     = [&](int64_t f) { return static_cast<double>(f) / options.fps - begun; };
        while (frame < end_at) {
            if (stopped()) return TR("Cancelled.");
            if (options.paused && *options.paused) {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                continue;
            }
            const double s    = std::max(0.0, at(frame));
            const auto& image = painter.paint(step, s, (begun + s) / total);
            if (image.rgba.empty()) return TR("Cancelled.");
            // Nothing moves any more: the same picture until the next move.
            int count = 1;
            if (step.ply < 0 || (!options.board_moves && s >= SLIDE_SECONDS)) count = static_cast<int>(end_at - frame);
            // A few at a time, so that a stop is not waited for.
            count = std::min(count, options.fps);
            if (auto error = writer.picture(image.rgba.data(), count); !error.empty()) return error;
            frame += count;
        }
        if (options.sound) {
            const auto length = static_cast<int64_t>(std::llround(end * video::SOUND_RATE)) - sample;
            std::vector<float> mix(static_cast<std::size_t>(std::max<int64_t>(0, length)), 0.0f);
            if (tail.size() > mix.size()) mix.resize(tail.size(), 0.0f);
            std::copy(tail.begin(), tail.end(), mix.begin());
            if (step.ply >= 0 && static_cast<std::size_t>(step.ply) < sounds.size()) {
                const auto& one = sounds[static_cast<std::size_t>(step.ply)];
                const auto from = static_cast<std::size_t>(SLIDE_SECONDS * video::SOUND_RATE);
                if (mix.size() < from + one.size()) mix.resize(from + one.size(), 0.0f);
                for (std::size_t i = 0; i < one.size(); ++i)
                    mix[from + i] = std::clamp(mix[from + i] + one[i], -1.0f, 1.0f);
            }
            const auto now = static_cast<std::size_t>(std::max<int64_t>(0, length));
            if (auto error = writer.sound(std::span(mix).first(now)); !error.empty()) return error;
            sample += static_cast<int64_t>(now);
            tail.assign(mix.begin() + static_cast<std::ptrdiff_t>(now), mix.end());
        }
        begun = end;
        if (progress) ++progress->done;
    }
    return writer.close();
}

}  // namespace fcg::publish
