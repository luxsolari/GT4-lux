#pragma once

#include <algorithm>

namespace gt4r::race {

inline constexpr int kMaxField = 32;
// Full circuit grids may expand; one-car and two-car layouts retain their course-specific limits.
inline int field_capacity(int original) {
    return original >= 6 ? kMaxField : std::clamp(original, 1, kMaxField);
}
inline int selected_field(int selected, int original) {
    return std::clamp(selected, 1, field_capacity(original));
}
// UI values: 0 last, 1 pole, -1 random. Qualifying starts from the neutral grid, ignoring this choice.
inline int starting_place(int choice, int count, unsigned random, bool qualifying) {
    count = std::clamp(count, 1, kMaxField);
    if (qualifying) return count - 1;
    return choice < 0 ? int(random % unsigned(count)) : choice == 1 ? 0 : count - 1;
}

} // namespace gt4r::race
