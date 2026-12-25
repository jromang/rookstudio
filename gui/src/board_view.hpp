#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include <imgui.h>

#include <chess.hpp>

#include "appearance.hpp"

namespace fcg {

// The twelve piece images, rasterized once into a texture atlas: mipmapped with OpenGL; with SDL's renderer, which has
// no mipmaps, also rasterized at half, a quarter and an eighth of the size, so that small boards stay smooth.
class PieceAtlas {
   public:
    PieceAtlas()                             = default;
    PieceAtlas(const PieceAtlas&)            = delete;
    PieceAtlas& operator=(const PieceAtlas&) = delete;
    ~PieceAtlas();

    // Needs the window's renderer (render::open). Returns false if the SVGs could not be rendered. Made again, from
    // other pieces, it frees the textures it had: between frames, since the last frame's drawing may use them.
    bool create(int pixels_per_piece, const appearance::PieceSvgs& svgs);
    bool create(int pixels_per_piece) { return create(pixels_per_piece, appearance::builtInPieces({})); }
    void clear();

    [[nodiscard]] bool ready() const noexcept { return !levels_.empty(); }
    // The atlas for pieces drawn `pixels` wide on the screen: the smallest image at least that large.
    [[nodiscard]] ImTextureID texture(float pixels) const noexcept;

    // UV rectangle of a piece in the atlas.
    void uv(chess::Piece piece, ImVec2& uv0, ImVec2& uv1) const;

   private:
    struct Level {
        int pixels = 0;  // per piece
        ImTextureID texture{};
    };
    std::vector<Level> levels_;  // largest first
};

// The twelve pieces side by side, `pixels` x `pixels` each, RGBA rows from the top: the atlas' image. Empty if an SVG
// could not be rendered. Without `svgs`, the default set.
[[nodiscard]] std::vector<unsigned char> rasterizePieces(int pixels, const appearance::PieceSvgs& svgs);
[[nodiscard]] inline std::vector<unsigned char> rasterizePieces(int pixels) {
    return rasterizePieces(pixels, appearance::builtInPieces({}));
}

// An arrow over the board, for a move (castling drawn to the king's square).
struct BoardArrow {
    chess::Move move;
    ImU32 colour = 0;
    bool dashed  = false;  // a move expected rather than found: a shaft in dashes
    std::string count = {};  // a disc of its colour beside its start, with this in it: the engines that play it (#78)
};

// An arrow's polygons as the board draws them, from the centre `a` of its first square to the centre `b` of its
// second, on squares `square` wide: its shaft (a quad, or one per dash) and its head; nullopt when the two centres are
// less than a unit apart. The exports draw their arrows with them too (publish_draw.hpp).
struct ArrowPolygons {
    std::vector<std::array<ImVec2, 4>> shaft;
    std::array<ImVec2, 3> head{};
};
[[nodiscard]] std::optional<ArrowPolygons> arrowPolygons(ImVec2 a, ImVec2 b, float square, bool dashed);

// Where an arrow's count goes: beside its start square's centre `from`, off the shaft going to `to`, `square` the
// size of a square.
[[nodiscard]] ImVec2 arrowCountCentre(ImVec2 from, ImVec2 to, float square);
// The disc of an arrow's count, `radius` wide.
void drawArrowCount(ImDrawList* dl, ImVec2 centre, float radius, const BoardArrow& arrow);

// A square coloured over the board, as a person marks one ([%csl]).
struct BoardTint {
    chess::Square square;
    ImU32 colour = 0;
};

// The colour of a person's mark ([%cal], [%csl]): G green, R red, Y yellow, B blue, as Lichess draws them; a square's
// lighter than an arrow's.
[[nodiscard]] ImU32 markColour(char colour, bool square);

// A mark on a square's corner: a move's judgement (?!, ?, ??) on the square it went to.
struct BoardBadge {
    chess::Square square;
    std::string text;
    ImU32 colour = 0;
};

struct BoardDecor {
    bool flipped = false;
    std::optional<chess::Move> last_move;
    // A frame this many pixels thick around the two squares of the last move, in last_move_colour (the big screen,
    // read from afar); 0: none.
    float last_move_frame  = 0.0f;
    ImU32 last_move_colour = IM_COL32(255, 210, 70, 255);
    float eval_white       = 0.5f;   // fraction of the eval bar that is white, < 0 hides the bar
    std::vector<BoardArrow> arrows;  // drawn in order, over the pieces
    std::vector<BoardTint> tints;    // squares a person marked, over the last move's
    std::optional<BoardBadge> badge;        // over everything, at the square's top right corner
    std::optional<ImU32> frame;             // a frame around the board: a line shown on it rather than the game
    std::optional<chess::Square> selected;  // a piece picked up, to move it
    std::vector<chess::Square> targets;     // where it may go, a dot on each
    // A piece dragged with the mouse from this square: not drawn there on the 2D board (it follows the pointer, see
    // drawDraggedPiece()); on the 3D board a ghost of it follows the pointer, the piece staying on its square.
    std::optional<chess::Square> lifted;
    std::optional<chess::Square> drop;  // the square under the piece dragged, where it would land: tinted
    // The squares' colours; by default those of the theme in use (appearance::boardColours()), as on every board.
    std::optional<appearance::BoardColours> colours;
    bool coordinates = true;  // the letters and figures along the edges (board vision hides them, #82)
    // Those letters and figures around the board rather than in its squares (#192): the board then takes
    // coordinatesMargin() more on its left and below.
    bool coordinates_outside = false;
    // A move sliding (#192): the piece on `to` drawn from `from`'s centre towards its own, `t` of the way (0 to 1),
    // over the other pieces.
    struct Slide {
        chess::Square from, to;
        float t = 1.0f;
    };
    std::optional<Slide> slide;
    // The overlays (#194): squares tinted under the pieces (`tints` are over the last move's), a small disc in a
    // square's lower right corner, a number in its upper left.
    std::vector<BoardTint> under;
    std::vector<BoardTint> dots;
    std::vector<std::pair<chess::Square, int>> counts;
    // An electronic board that differs from the game (#132, mockup M25): a ring around each square to set right
    // (green, dashed: the piece shown to put down; red: one to take away; orange: another piece than the one there).
    // With `frame`, the square's own edge drawn inside it instead (#215: the king of the hill's centre).
    struct Ring {
        chess::Square square;
        ImU32 colour = 0;
        bool dashed  = false;
        bool frame   = false;
    };
    std::vector<Ring> rings;
};

// The room the letters and figures take around a board `size` wide, when they are outside it.
[[nodiscard]] float coordinatesMargin(float size);

// A move's judgement as a disc with its mark, centred on `centre`, `radius` wide; the 2D board puts it on the corner
// of the square, the 3D board over it.
void drawBoardBadge(ImDrawList* dl, ImVec2 centre, float radius, const BoardBadge& badge);

// The room the eval bar takes left of a board `size` high, the gap after it included.
[[nodiscard]] float evalBarSpace(float size);

// The room the Board page gives its board (#262): `width` shared with the panels beside it, `height`, the board at
// least `least` wide; its evaluation bar shown, its letters and figures outside it.
struct BoardRoom {
    float width  = 0.0f;
    float height = 0.0f;
    float least  = 0.0f;
    bool bar     = true;
    bool outside = false;
};
// The board's size with the panels `side` wide, and the width it then takes with its bar and its letters.
[[nodiscard]] float boardSize(const BoardRoom& room, float side);
[[nodiscard]] float boardColumnWidth(const BoardRoom& room, float side);
// The panels' width, from `least` to `most`, that makes the board's column `column` wide: the widest one when several
// do, since the height may be what limits the board.
[[nodiscard]] float panelsForColumn(const BoardRoom& room, float column, float least, float most);
// The row of each button of a bar `room` wide, their widths given, `gap` between two: the bar goes on under itself.
[[nodiscard]] std::vector<int> wrappedRows(const std::vector<float>& widths, float gap, float room);
// The bar at `top`, `size` high, `eval_white` of it White's: from the bottom, or from the top when flipped.
void drawEvalBar(ImDrawList* dl, ImVec2 top, float size, float eval_white, bool flipped);

// The colours of the marks drawBoard() lays over the squares, for a board drawn otherwise (board_3d.hpp).
inline constexpr ImU32 BOARD_CHECK    = IM_COL32(220, 40, 40, 150);
inline constexpr ImU32 BOARD_SELECTED = IM_COL32(20, 85, 30, 110);
inline constexpr ImU32 BOARD_TARGET   = IM_COL32(20, 85, 30, 90);
inline constexpr ImU32 BOARD_DROP     = IM_COL32(20, 85, 30, 70);

// The square a move visibly lands on: castling is stored as king takes rook.
[[nodiscard]] chess::Square displayedTarget(const chess::Move& move);

// Draws the position at the cursor and reserves `size` x `size` (plus the eval bar if shown).
void drawBoard(const PieceAtlas& atlas, const chess::Board& board, float size, const BoardDecor& decor);
// The same for any placement of pieces (a1 = 0 ... h8 = 63), even one without kings, as the position editor has;
// `check`: a king's square to mark.
void drawBoard(const PieceAtlas& atlas, const std::array<chess::Piece, 64>& pieces, float size,
               const BoardDecor& decor, std::optional<chess::Square> check = std::nullopt);

// The piece dragged with the mouse on a board `size` wide, drawn over everything at the pointer.
void drawDraggedPiece(const PieceAtlas& atlas, chess::Piece piece, float size);

// The square under `point` of a board drawBoard() drew with its top left corner (its eval bar's, if shown) at `top`;
// nullopt off the squares.
[[nodiscard]] std::optional<chess::Square> boardSquareAt(ImVec2 point, ImVec2 top, float size, const BoardDecor& decor);

// The centre of `square` on a board whose a8 corner (h1 when flipped) is at `origin`, `size` wide.
[[nodiscard]] ImVec2 squareCentre(chess::Square square, ImVec2 origin, float size, bool flipped);

// The first `max_moves` moves of a PV in UCI notation, played from `board`; it stops at the first move that is not
// legal there.
[[nodiscard]] std::vector<chess::Move> legalPrefix(chess::Board board, const std::vector<std::string>& pv,
                                                   std::size_t max_moves);

// What one looks for near an adjudication: the 50-move counter, the material, the pieces left.
struct BoardInfo {
    int halfmoves = 0;             // plies since the last capture or pawn move; drawn at 100
    int pieces    = 0;             // kings included
    int balance   = 0;             // material in pawns (1, 3, 3, 5, 9), White's point of view
    std::array<int, 5> surplus{};  // pawns, knights, bishops, rooks, queens: White's count minus Black's
};
[[nodiscard]] BoardInfo boardInfo(const chess::Board& board);

// Where drawBoardInfo puts the pieces one side has more of, from x = 0 and in pixels for pieces `icon` wide: queens
// first, those of a kind overlapping a little. `backed` puts them on a backing of the colour of the board's dark
// squares, where pieces of both colours show: the dark theme's card hides black pieces.
struct MaterialRow {
    struct Placed {
        chess::Piece piece;
        float x = 0;
    };
    std::vector<Placed> pieces;
    float backing = 0;  // the backing's width; 0 for none
    float width   = 0;  // the row's, the gap before the balance included; 0 without pieces
};
[[nodiscard]] MaterialRow materialRow(const BoardInfo& info, float icon, bool backed);

// A line under a board, `width` wide: the BoardInfo, the pieces marked when they are few enough for the tablebase
// adjudication (tb_pieces > 0). A narrow line leaves out the labels.
void drawBoardInfo(const PieceAtlas& atlas, const chess::Board& board, float width, int tb_pieces);

// Win expectancy shown by the eval bar, from White's point of view.
[[nodiscard]] float evalBarFraction(int cp_white, bool mate, int mate_white);

}  // namespace fcg
