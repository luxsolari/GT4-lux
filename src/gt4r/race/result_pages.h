#pragma once

#include "gt4r/race/strobe.h"

#include <algorithm>

namespace gt4r::race {

// A viewport over the result board. Row numbers in the disc movie are local to its six slots.
struct ResultPage {
    static constexpr int kRows = 6;
    int count = 0, first = 0;

    void reset(int cars, int player) {
        count = std::clamp(cars, 0, 32);
        first = std::clamp(player, 0, std::max(0, count - 1)) / kRows * kRows;
    }
    bool turn(int direction) {
        const int old = first;
        first = std::clamp(first + direction * kRows, 0, std::max(0, (count - 1) / kRows * kRows));
        return old != first;
    }
    int row(int slot) const {
        return slot >= 0 && slot < kRows && first + slot < count ? first + slot : -1;
    }
    int player_slot(int player) const {
        return player >= first && player < std::min(count, first + kRows) ? player - first : -1;
    }
};

// Adapt a host-owned copy of result.strb: remove invisible timeout companions to confirmation
// buttons (retain the opening wait and all visible animation). For a large field, replace only
// the RANK sprites' baked digits with writable text in their original animated transforms.
void prepare_result_pages(StrobeMovie& movie, bool numbered);
// After advancing the movie, rebind ranks and hide unused slots on the last page.
void refresh_result_page(StrobePlayer& player, const ResultPage& page, bool points = false);

} // namespace gt4r::race
