#pragma once

// A game as a video (#222, mockup M34, board 6): the board and, beside or under it, the players, the move, its comment
// and the last moves, drawn from the same shapes as the diagrams (publish_draw.hpp); a piece slides to its square, each
// move stays the time asked, longer when there is a comment to read. The moves' sounds, or the moves said, when asked.
// Written by video_writer.hpp, in the background; nothing is sent.

#include <array>
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <study/game.hpp>

#include "publish_draw.hpp"

namespace fcg::publish {

struct VideoGame {
    ReplayGame game;
    bool chess960 = false;
    MoveNotes start_notes;
    std::string white, black, event, result;  // as shown; the event's line, "Paris, 1858"
    std::string lang = "en";                  // of the comments written in several languages
    appearance::BoardColours colours;
    std::shared_ptr<const PieceShapes> pieces;
};

enum class VideoFrame : int { Wide = 0, Square, Tall };
struct VideoOptions {
    VideoFrame frame = VideoFrame::Wide;
    int height       = 1080;  // of a wide or a square picture; the width of a tall one
    int fps          = 30;
    float move       = 1.5f;  // seconds a move, and the last
    float last       = 4;
    bool reading     = true;   // longer when there is a comment: the time to read it
    bool real_time   = false;  // the clocks' own rhythm, the whole game in five minutes
    int from = 0, to = -1;     // plies; -1 the last
    bool comments = true, marks = true, last_move = true, eval_bar = false, titles = false, flipped = false;
    // The sound of a move as it lands, mono at video::SOUND_RATE; none: a video without sound.
    std::function<std::vector<float>(int ply)> sound;
    // The board as another draws it, `side` pixels a side, in place of ours (the 3D one): after `ply` moves, `seconds`
    // since that move was played, `along` the video from 0 to 1. An empty picture: it stops.
    std::function<Image(int ply, double seconds, double along, int side)> board;
    bool board_moves                = false;    // it changes at every picture: its camera turns
    const std::atomic<bool>* paused = nullptr;  // the work waits while it is true
};
[[nodiscard]] std::array<int, 2> videoSize(const VideoOptions& options);
// Whether the game's clocks can give the rhythm.
[[nodiscard]] bool hasClocks(const ReplayGame& game);

inline constexpr double SLIDE_SECONDS = 0.22;
inline constexpr double TITLE_SECONDS = 2.5;
struct VideoStep {
    int ply        = 0;  // the position shown; -1: the title
    double seconds = 0;
};
// What the video shows one after the other; `heard`, the length of each move's sound: a move said is heard whole.
[[nodiscard]] std::vector<VideoStep> videoSteps(const VideoGame& game, const VideoOptions& options,
                                                const std::vector<double>& heard = {});
[[nodiscard]] double videoSeconds(const std::vector<VideoStep>& steps);

// A picture of the video: a step's, `seconds` after it began.
class VideoPainter {
   public:
    VideoPainter(const VideoGame& game, const VideoOptions& options);
    ~VideoPainter();
    [[nodiscard]] const Image& paint(const VideoStep& step, double seconds, double along);

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

struct VideoProgress {
    std::atomic<int> done{0}, total{0};  // moves
};
// The video written; what went wrong, empty when it is there. Cancelled, nothing is left of it.
[[nodiscard]] std::string makeVideo(const std::filesystem::path& file, const VideoGame& game,
                                    const VideoOptions& options, VideoProgress* progress = nullptr,
                                    const std::atomic<bool>* cancel = nullptr);

}  // namespace fcg::publish
