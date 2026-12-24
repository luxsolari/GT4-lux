#pragma once

#include "gt4r/base/types.h"
#include "gt4r/race/field_size.h"

#include <array>
#include <cmath>

namespace gt4r::race {

inline int reward_field(int count) { return std::clamp(count, 1, kMaxField); }
inline int original_reward_field(ByteSpan row) { return row.size() > 0x3E && row[0x3E] ? reward_field(row[0x3E]) : 6; }
inline double field_reward_multiplier(int count, int original) {
    return std::sqrt(double(reward_field(count)) / reward_field(original));
}
inline s64 scaled_reward(s64 value, int count, int original) {
    return value <= 0 ? 0 : s64(std::llround(double(value) * field_reward_multiplier(count, original)));
}

// The upper half scores, rounded up. One-point steps plus front-of-field bonuses; the last
// scoring place is always one. At 32 cars: 25,20,18,16,14,12,10,9,8,7,6,5,4,3,2,1.
inline int field_championship_points(int count, int place) {
    const int paid = (reward_field(count) + 1) / 2;
    if (place < 0 || place >= paid) return 0;
    if (place == paid - 1) return 1;
    constexpr int bonus[] = {9, 5, 4, 3, 2, 1};
    return paid - place + (place < 6 ? bonus[place] : 0);
}

// Stretch the original prize ladder across the actual finishers, then apply the field bonus.
// The native table has six slots; a small original field uses only its own slots.
inline s64 field_prize(const std::array<s64, 6>& prizes, int count, int original, int place) {
    count = reward_field(count);
    if (place < 0 || place >= count) return 0;
    const int knots = std::clamp(original, 1, 6);
    if (count == 1) return scaled_reward(prizes[0], count, original);
    const int position = place * (knots - 1);
    const int lo = position / (count - 1), fraction = position % (count - 1);
    const int hi = std::min(lo + 1, knots - 1);
    const double base = (double(prizes[size_t(lo)]) * (count - 1 - fraction) + double(prizes[size_t(hi)]) * fraction) / (count - 1);
    return s64(std::llround(std::max(0.0, base) * field_reward_multiplier(count, original)));
}
inline int field_aspec_points(int base, int count, int original, bool mission) {
    if (count <= 1) return 0;
    if (mission) return base;
    return int(std::clamp<s64>(scaled_reward(base, count, original), 0, 200));
}

} // namespace gt4r::race
