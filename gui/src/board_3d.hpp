#pragma once

// The 3D board (board3d/renderer.hpp) where a 2D board would be: an image of the same size, the eval bar left of it,
// the BoardDecor laid over its squares as drawBoard() lays it. A left click picks a square as on the 2D board, and a
// piece dragged (BoardDecor::lifted) has a ghost under the pointer; the right button held turns round the board, the
// wheel comes closer, a click of the wheel brings the view back.
// Flipping the board turns the camera half way round.
//
// The image refines while nothing changes, a few milliseconds of the graphics card each frame, then rests. It is drawn
// only where the window is drawn with OpenGL 3.3 or later (renderer.hpp): elsewhere available() is false, why() says
// why, and the caller draws in 2D.

#include <array>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>

#include "appearance.hpp"
#include "board3d/renderer.hpp"
#include "board_view.hpp"

namespace fcg {

class Board3d {
   public:
    Board3d();
    Board3d(const Board3d&)            = delete;
    Board3d& operator=(const Board3d&) = delete;
    ~Board3d();  // with the OpenGL context still current

    // Whether it can be drawn: the renderer is made at the first call (the shaders compiled, the pieces read).
    [[nodiscard]] bool available();
    [[nodiscard]] const std::string& why() const { return why_; }

    struct Input {
        std::optional<chess::Square> clicked;  // a left click on a square, a piece's or the board's
        std::optional<chess::Square> hovered;  // the square under the pointer, a piece's or the board's
        bool right_click = false;              // a right click that did not turn the board
        // Marks (setMarks): the right button held since it pressed this square, and once released over a square,
        // where it went (the same square for a square's mark).
        std::optional<chess::Square> marking;
        std::optional<std::pair<chess::Square, chess::Square>> marked;
    };
    // What the right button does: turn round the board (Off, the Engines space's); A (the Chess space's, mockup M2),
    // mark the square it presses, turning round when it presses beside the board; B, mark wherever it presses, the
    // middle button turning round. Where it marks, the middle button held turns round too, and its click brings the
    // view back.
    enum class Marks { Off, A, B };
    void setMarks(Marks marks) { marks_ = marks; }
    // Draws the position at the cursor and reserves `size` x `size`, plus the eval bar if shown, as drawBoard().
    Input draw(const chess::Board& board, float size, const BoardDecor& decor);
    Input draw(const std::array<chess::Piece, 64>& pieces, float size, const BoardDecor& decor,
               std::optional<chess::Square> check = std::nullopt);

    // Turned `yaw` radians round the board from the side at the bottom, seen `pitch` radians above it: the right
    // button's drag, for screenshots (--focus board-3d=YAW,PITCH).
    void setView(float yaw, float pitch);

    // The view as it is turned now, for pictures of it made elsewhere: the turn from the side at the bottom, the
    // height, the closeness.
    struct Angle {
        float yaw = 0, pitch = 0, zoom = 1;
    };
    [[nodiscard]] Angle angle() const { return {yaw_offset_, pitch_, zoom_}; }

    // While the camera moves: frames wanted at a steadier pace.
    [[nodiscard]] bool moving() const;
    // The graphics card's memory given back while the 3D board is not wanted; made again when drawn.
    void release();

   private:
    std::unique_ptr<board3d::Renderer> renderer_;
    std::string why_;
    bool tried_ = false;

    // The view: half turns for flipping, animated; the user's turn, height and closeness on top.
    float yaw_      = 0;  // the half turns' angle shown
    float yaw_from_ = 0, yaw_to_ = 0;
    std::chrono::steady_clock::time_point turn_start_{};
    bool flipped_     = false;
    bool placed_      = false;  // the first draw sets the yaw without turning
    Marks marks_      = Marks::Off;
    std::optional<chess::Square> mark_from_;  // the right button pressed on this square, marking
    bool middle_down_ = false, middle_dragged_ = false;
    float yaw_offset_ = 0;
    float pitch_      = 0;
    float zoom_       = 1;
    bool right_down_ = false, dragged_ = false;
    board3d::Camera shown_{};
    std::chrono::steady_clock::time_point last_move_{};
    int last_pixels_  = 0;
    double full_pass_ = 0;  // ms of a whole sample at full size, measured while still
};

// Pictures of the 3D board made one after the other out of the window (#222: a video's), a few milliseconds of the
// graphics card at a time, from the window's thread; with a renderer of their own.
class Board3dPictures {
   public:
    ~Board3dPictures();  // with the OpenGL context still current
    [[nodiscard]] bool available();
    [[nodiscard]] const std::string& why() const { return why_; }
    struct Shot {
        std::array<chess::Piece, 64> pieces{};
        BoardDecor decor;
        std::optional<chess::Square> check;
        Board3d::Angle angle;
        int side    = 960;  // pixels
        int samples = 96;
    };
    void ask(const Shot& shot);
    // About `budget_ms` of work on what was asked; its RGBA rows from the top once it is ready.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> step(double budget_ms);

   private:
    std::unique_ptr<board3d::Renderer> renderer_;
    std::string why_;
    bool tried_ = false;
    std::optional<Shot> shot_;
};

// The lightings (board3d::studios()), by the id the settings keep; the first for an unknown one.
[[nodiscard]] int studioIndex(std::string_view id);
// A lighting's name, translated.
[[nodiscard]] const char* studioName(int index);

// The board's finish for the settings' varnish and gloss.
[[nodiscard]] board3d::Finish finishOf(const appearance::Board3d& settings);
// The pieces of a position as the renderer places them.
[[nodiscard]] std::vector<board3d::PlacedPiece> placedPieces(const std::array<chess::Piece, 64>& pieces);
// What a BoardDecor lays over the 3D board, as drawBoard() lays it over the 2D one.
[[nodiscard]] board3d::Overlay overlayOf(const BoardDecor& decor, const std::array<chess::Piece, 64>& pieces,
                                         std::optional<chess::Square> check, const appearance::BoardColours& colours);

}  // namespace fcg
