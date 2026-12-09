#include "follower.hpp"

namespace fcg::eboard {

void Follower::setOrientation(OrientationChoice choice) {
    choice_ = choice;
    if (choice == OrientationChoice::Normal) orientation_ = Orientation::Normal;
    if (choice == OrientationChoice::Rotated) orientation_ = Orientation::Rotated;
    if (choice == OrientationChoice::Auto) orientation_.reset();
    read_valid_ = false;
}

void Follower::flip() {
    const auto now = orientation_.value_or(Orientation::Normal);
    orientation_   = now == Orientation::Normal ? Orientation::Rotated : Orientation::Normal;
    read_valid_    = false;
}

void Follower::reset() {
    setOrientation(choice_);
    armed_   = false;
    stepped_ = false;
    state_   = {};
}

Follower::Step Follower::update(const BoardSnapshot& snapshot, const chess::Board& board,
                                std::span<const Squares> before, const chess::Board* previous, Clock::time_point now) {
    const std::uint64_t hash = board.hash();
    // The game changed since the last update, and not by the step given then: the board has to be set again.
    // A step the screen did not take (the game would not have it) leaves the board waiting too.
    if (have_hash_ && hash != last_hash_ && !stepped_) armed_ = false;
    if (stepped_ && have_hash_ && hash == last_hash_) armed_ = false;
    last_hash_ = hash;
    have_hash_ = true;
    stepped_   = false;

    if (!snapshot.squares_known) {
        state_.known = false;
        return {};
    }
    state_.known = true;
    if (!orientation_) {
        orientation_ = orientationOf(snapshot.codes, squaresOf(chess::Board()));
        if (!orientation_) orientation_ = orientationOf(snapshot.codes, squaresOf(board));
        if (orientation_) read_valid_ = false;
    }
    state_.orientation_known      = orientation_.has_value();
    const Orientation orientation = orientation_.value_or(Orientation::Normal);
    state_.orientation            = orientation;

    if (!read_valid_ || read_codes_ != snapshot.codes || read_hash_ != hash || read_before_ != before.size() ||
        read_orientation_ != orientation) {
        state_.found       = fromBoard(snapshot.codes, orientation);
        reading_           = read(board, before, previous, state_.found);
        state_.differences = differences(squaresOf(board), state_.found);
        state_.impossible.reset();
        if (reading_.kind == Reading::Kind::Unknown) state_.impossible = impossibleMove(board, state_.differences);
        read_codes_       = snapshot.codes;
        read_hash_        = hash;
        read_before_      = before.size();
        read_orientation_ = orientation;
        read_valid_       = true;
    }

    state_.in_step = reading_.kind == Reading::Kind::InStep;
    if (state_.in_step) {
        armed_         = true;
        state_.settled = true;
        state_.waiting = false;
        return {};
    }
    state_.settled = now - snapshot.changed >= delay_;
    state_.waiting = !armed_;
    if (!state_.settled || !armed_ || reading_.kind == Reading::Kind::Unknown) return {};

    Step step;
    step.moves     = reading_.moves;
    step.take_back = reading_.take_back;
    switch (reading_.kind) {
        case Reading::Kind::Moves:
            step.kind = Step::Kind::Moves;
            break;
        case Reading::Kind::TakeBack:
            step.kind = Step::Kind::TakeBack;
            break;
        case Reading::Kind::Replaced:
            step.kind = Step::Kind::Replaced;
            break;
        default:
            return {};
    }
    stepped_ = true;
    return step;
}

}  // namespace fcg::eboard
