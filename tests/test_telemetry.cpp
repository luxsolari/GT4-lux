// Live race telemetry (race/telemetry.*): fuel per lap, the laps left on the tank and tire wear per lap.
#include "test_framework.h"

#include "gt4r/race/telemetry.h"

#include <cmath>

using namespace gt4r;

TEST(telemetry_computes_rates_and_ranges) {
    race::TelemetrySample s;
    s.fuel_counted = true, s.wears_tires = true, s.tread_on = true;
    s.fuel_used = 1.0f, s.distance = 2000.0f, s.lap_length = 1000.0f, s.fuel_left = 20.0f, s.tread_progress = 0.10f;
    const race::Telemetry t = race::compute_telemetry(s);
    CHECK(t.fuel_rate_known && t.range_known && t.tire_rate_known);
    CHECK(std::fabs(t.liters_per_lap - 0.5f) < 1e-5f);
    CHECK(std::fabs(t.laps_left - 40.0f) < 1e-4f);
    CHECK(std::fabs(t.tire_percent_per_lap - 5.0f) < 1e-4f);
    CHECK(race::telemetry_fuel_text(t) == "0.50 L/lap");
    CHECK(race::telemetry_range_text(t) == "40.0 laps");
    CHECK(race::telemetry_tire_text(t) == "5.00 %/lap");
    // Both wear curves running multiply the remaining tire life.
    s.second_on = true, s.second_progress = 0.20f;
    const race::Telemetry both = race::compute_telemetry(s);
    CHECK(std::fabs(both.tire_percent_per_lap - 14.0f) < 1e-4f); // 1 - 0.9 * 0.8 = 0.28 over 2 laps
    // Insufficient distance and disabled systems show "--".
    race::TelemetrySample early = s;
    early.distance = 10.0f;
    const race::Telemetry e = race::compute_telemetry(early);
    CHECK(!e.any_known());
    CHECK(race::telemetry_fuel_text(e) == "--" && race::telemetry_range_text(e) == "--" && race::telemetry_tire_text(e) == "--");
    race::TelemetrySample off;
    off.distance = 5000.0f, off.lap_length = 1000.0f;
    CHECK(!race::compute_telemetry(off).any_known());
    race::TelemetrySample no_fuel = s;
    no_fuel.fuel_counted = false, no_fuel.wears_tires = false;
    const race::Telemetry n = race::compute_telemetry(no_fuel);
    CHECK(!n.fuel_rate_known && !n.range_known && !n.tire_rate_known);
}
