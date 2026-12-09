#pragma once

// What the program keeps of an electronic board (#132, mockup M25; view_eboard.cpp): the board connected, the game
// following it, the ports looked at while none is, and what the notices and the banner have said.

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <eboard/dgt_board.hpp>
#include <eboard/follower.hpp>
#include <eboard/simulated_board.hpp>
#include <study/held_board.hpp>

namespace fcg {

struct EboardState {
    std::unique_ptr<eboard::DgtBoard> board;
    std::string port;  // the port of `board`
    eboard::Follower follower;
    bool ever_connected = false;  // `board` has answered once since it was made: a loss is then "reconnecting"

    // While no board is connected: the serial ports, looked at every few seconds.
    std::vector<eboard::PortInfo> ports;
    double scanned_at = -1e9;
    std::string offered;             // a DGT board's port, offered in the corner notice
    std::set<std::string> declined;  // ports offered and declined, for this session
    bool stopped = false;            // disconnected by the user: not connected again by itself this session

    bool editor_open   = false;  // the position editor was open at the last frame
    bool editor_follow = true;   // the editor follows the board's pieces (M25, board 4), until the mouse edits
    bool panel         = false;  // its detail open in the column
    bool banner_hidden = false;  // the differences' banner put away in the pill (Esc), until the boards agree
    bool differed      = false;  // the differences were shown: their end is said (green, a sound)
    double agreed_at   = -1e9;   // when the boards agreed after differing
    int battery_warned = 101;    // the last level warned about (20, 10), so each is said once
    std::string battery_notice;  // a battery warning waiting in the corner
    std::string unplugged_at;    // the time it was unplugged during a game, while the notice shows

    // The game's positions before the one shown, the board's pieces for each: made again when the game changes.
    std::vector<eboard::Squares> before;
    std::uint64_t before_key = 0;
    HeldBoard previous;

    // The DGT clock plugged into the board (M25, boards 5 and 7): what it was last told, so that it is told again only
    // when that changes; the clock's arrival it was told for (it forgets on each).
    int clock_generation = 0;
    std::string clock_key;   // the game's state its times were set for; empty: they are not the game's
    std::string clock_text;  // the text it shows over its times ("" none)
    struct ClockSent {
        int left_s = 0, right_s = 0;
        eboard::dgt::ClockRun run = eboard::dgt::ClockRun::None;
        double at                 = 0;  // ImGui's time
    };
    ClockSent clock_sent;
    // A game entered on the board, the clock counting by itself: the side whose time ran at the last readings (0 its
    // left, 1 its right, -1 not known), the lever pressed and the time of the side it stopped, waiting for the move it
    // ends, and the last move the board put into the game.
    int clock_running = -1;
    std::optional<eboard::dgt::ClockReading> clock_last;
    struct LeverPress {
        double at;
        int left_s, right_s;
        int side;  // the side it stopped, -1 not known
    };
    std::optional<LeverPress> lever;
    struct BoardMove {
        double at = -1e9;
        int line = 0, ply = 0;
    };
    BoardMove board_move;

    // A simulated board for the scripted captures (--focus eboard…).
    std::shared_ptr<eboard::SimulatedDgt> simulated;
    struct HandMove {
        double at;  // ImGui's time
        std::string from, to;
    };
    std::vector<HandMove> hands;  // moves the simulated board makes by itself (eboard=play)
    bool open_editor = false;     // the position editor to open once the Board shows (eboard=editor)
    bool start_game  = false;     // a game against an engine to start then (eboard=game)
};

}  // namespace fcg
