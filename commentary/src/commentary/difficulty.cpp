#include "difficulty.hpp"

#include <algorithm>
#include <cstdlib>

namespace fcg::commentary {

bool holds(int best, int score) {
    if (best - score <= HOLD_MARGIN) return true;
    return best >= WINNING && score >= WINNING;
}

Difficulty difficulty(const DifficultyInput& in) {
    Difficulty d;
    d.forced = in.legal == 1;
    if (!in.scores.empty()) {
        const int best      = in.scores.front();
        const bool verdicts = in.verdicts.size() == in.scores.size();
        for (std::size_t i = 0; i < in.scores.size(); ++i) {
            const bool held = verdicts ? in.verdicts[i] == in.verdicts.front() : holds(best, in.scores[i]);
            ++d.counted;
            if (held) {
                ++d.holding;
            } else if (d.next < 0) {
                d.next      = static_cast<int>(i);
                d.next_loss = std::max(0, best - in.scores[i]);
            }
        }
        d.more = !in.every && d.holding == d.counted;
    }
    // The swing: the best evaluation's range from SWING_FROM_DEPTH on, clamped.
    int low = 0, high = 0;
    bool any = false;
    for (const auto& [depth, cp] : in.depths) {
        if (depth < SWING_FROM_DEPTH) continue;
        const int v = std::clamp(cp, -SWING_CLAMP, SWING_CLAMP);
        if (!any) {
            low = high   = v;
            d.swing_from = depth;
            any          = true;
        }
        low        = std::min(low, v);
        high       = std::max(high, v);
        d.swing_to = depth;
    }
    d.swing = high - low;

    const bool swinging = d.swing >= SWING_SHARP;
    if (d.forced) {
        d.level = swinging ? Sharpness::Sharp : Sharpness::Calm;
        return d;
    }
    const bool counts  = d.counted >= 2 || in.every;
    const bool one     = counts && d.holding <= 1 && !d.more;
    const bool several = counts && (d.holding >= 4 || (d.more && d.holding >= 3));
    if (one && swinging)
        d.level = Sharpness::VerySharp;
    else if (one || swinging)
        d.level = Sharpness::Sharp;
    else if (counts && !several)
        d.level = Sharpness::Technical;
    else
        d.level = Sharpness::Calm;
    return d;
}

}  // namespace fcg::commentary
