#pragma once

// Live race telemetry: fuel burned per lap, the laps the remaining fuel will last, and the
// tire wear per lap. The calculations take plain samples so the HUD and tests share them.

#include "gt4r/base/types.h"

#include <string>

namespace gt4r::sim {
class Session;
}

namespace gt4r::race {

struct TelemetrySample {
    bool fuel_counted = false, wears_tires = false;
    bool tread_on = false, second_on = false;
    float fuel_used = 0;     // liters since the start (or the last fill)
    float distance = 0;      // metres since the start
    float lap_length = 0;    // metres
    float fuel_left = 0;     // liters
    float tread_progress = 0;  // 0 .. 1 of the tread curve, average of the four wheels
    float second_progress = 0; // 0 .. 1 of the second wear curve, average of the four wheels
};

struct Telemetry {
    bool fuel_rate_known = false, range_known = false, tire_rate_known = false;
    float liters_per_lap = 0, laps_left = 0, tire_percent_per_lap = 0;

    bool any_known() const { return fuel_rate_known || range_known || tire_rate_known; }
};

// Whether enough of the race has run for a stable average.
bool telemetry_ready(const TelemetrySample& sample);
Telemetry compute_telemetry(const TelemetrySample& sample);
// The same from the live session's car: its fuel used, distance, fuel left and wear curves.
Telemetry telemetry_from_session(const sim::Session& session, size_t car, float lap_length, bool fuel_counted);

// HUD strings. Unknown values show "--".
std::string telemetry_fuel_text(const Telemetry& t);
std::string telemetry_range_text(const Telemetry& t);
std::string telemetry_tire_text(const Telemetry& t);

} // namespace gt4r::race
