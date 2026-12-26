#pragma once

// Ours: fuel tank capacities. The game builds nearly every car with one 80-liter default; from
// sim::kFuelRulesTanks on, a car listed here races with its sourced figure and any other with an
// ESTIMATE by its class (not a figure of the real car). A race record keeps each car's tank, so editing
// either leaves old replays as they ran.

#include "gt4r/base/types.h"

#include <span>
#include <string>
#include <string_view>

namespace gt4r::db {
class SpecDb;
}

namespace gt4r::race {

struct FuelTank {
    std::string_view label; // the car's label in the database
    u8 litres;
    std::string_view source; // where the figure was read
};

std::span<const FuelTank> fuel_tanks();
// The car's sourced tank (liters); 0: not listed.
u8 fuel_tank_litres(std::string_view label);
// The estimate (liters) for a car of GENERIC_CAR's category and catalog weight; 0: weight unknown.
u8 fuel_tank_estimate(int category, int weight_kg);
// The sourced figure, else the estimate (`estimated` set); 0: neither, the disc's tank stays.
u8 fuel_tank_for(db::SpecDb& db, const std::string& label, bool* estimated = nullptr);

} // namespace gt4r::race
