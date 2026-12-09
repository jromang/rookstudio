#pragma once

// The game on the screen following an electronic board (#132, mockup M25). Each frame the interface gives it the
// board's snapshot and the game's position; it says what to do: nothing, moves to play, moves to go back, or the last
// move replaced. The rules of M25:
// - a move is taken once the pieces have stood still for a short while (0.3 s by default): a piece slid across the
//   board or held over a square makes no move;
// - no move is taken while the two boards differ: once the game on the screen changes by other means (a click, a
//   move gone back to, a new game), the board must be set as the screen is before it is followed again;
// - which way round the board lies is read from the start position or the game's position, or set by hand.

#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "dgt_board.hpp"
#include "position_match.hpp"

namespace fcg::eboard {

enum class OrientationChoice { Auto, Normal, Rotated };

class Follower {
   public:
    using Clock = std::chrono::steady_clock;

    struct Step {
        enum class Kind { None, Moves, TakeBack, Replaced };
        Kind kind = Kind::None;
        std::vector<chess::Move> moves;  // Moves, Replaced: to play, in order, after going back
        int take_back = 0;               // TakeBack, Replaced: how many moves to go back first
    };

    struct State {
        bool known   = false;  // the board has sent its squares
        bool in_step = false;  // its pieces stand as the game's position
        bool settled = false;  // they have stood still for the delay: differences are worth showing
        bool waiting = false;  // they differ, and no move will be taken until they stand as the screen's position
        Orientation orientation = Orientation::Normal;
        bool orientation_known  = false;
        Squares found{};
        std::vector<SquareDifference> differences;  // what the screen has where the board has something else
        std::optional<ImpossibleMove> impossible;   // the differences are a move the rules forbid
    };

    void setDelay(std::chrono::milliseconds delay) { delay_ = delay; }
    void setOrientation(OrientationChoice choice);
    // Turns the board round: its orientation is then the one said, until the next connection.
    void flip();
    // A new connection: the orientation read again (unless set by hand), nothing followed until in step.
    void reset();

    // `board` is the game's position on the screen, `before` the pieces of the positions that led to it (the start
    // first), `previous` the position before its last move (null at the start).
    Step update(const BoardSnapshot& snapshot, const chess::Board& board, std::span<const Squares> before,
                const chess::Board* previous, Clock::time_point now);

    [[nodiscard]] const State& state() const { return state_; }

   private:
    std::chrono::milliseconds delay_{300};
    OrientationChoice choice_ = OrientationChoice::Auto;
    std::optional<Orientation> orientation_;
    bool armed_              = false;  // in step since the game last changed by other means
    bool stepped_            = false;  // a step was given at the last update
    std::uint64_t last_hash_ = 0;
    bool have_hash_          = false;
    // What the last reading was made of, so that it is made again only when that changes.
    std::array<std::uint8_t, 64> read_codes_{};
    std::uint64_t read_hash_      = 0;
    std::size_t read_before_      = 0;
    bool read_valid_              = false;
    Orientation read_orientation_ = Orientation::Normal;
    Reading reading_;
    State state_;
};

}  // namespace fcg::eboard
