#pragma once

#include "base/config.h"
#include "gt4r/race/field_size.h"

#include <cstdlib>
#include <vector>

namespace gt4r::race {

// Arcade's choices are independent of GT events' authored fields and of a Custom race's explicit grid.
struct ArcadeOptions {
    int field_size = 6;
    bool qualifying = false;
    int place = 0; // starting_place: last, pole, random

    static ArcadeOptions load(const gt3r::IniDocument& config) {
        ArcadeOptions out;
        out.field_size = std::clamp(std::atoi(config.get("arcade", "field_size").value_or("6").c_str()), 1, kMaxField);
        out.qualifying = config.get("arcade", "qualifying").value_or("off") == "on";
        const std::string place = config.get("arcade", "place").value_or("last");
        out.place = place == "random" ? -1 : place == "pole" ? 1 : 0;
        return out;
    }

    // Entry zero is the player; keep the opponents' order around the chosen position.
    std::vector<int> grid(int count, unsigned draw) const {
        count = std::clamp(count, 1, kMaxField);
        std::vector<int> slots(size_t(count), 0);
        slots[0] = starting_place(place, count, draw, qualifying);
        for (int i = 1; i < count; ++i) slots[size_t(i)] = i - 1 + (i - 1 >= slots[0] ? 1 : 0);
        return slots;
    }
};

} // namespace gt4r::race
