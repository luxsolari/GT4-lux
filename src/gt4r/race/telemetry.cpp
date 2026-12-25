#include "gt4r/race/telemetry.h"

#include "gt4r/sim/session.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace gt4r::race {

bool telemetry_ready(const TelemetrySample& s) {
    if (!(s.lap_length > 1.0f) || !(s.distance > 0)) return false;
    return s.distance >= std::min(200.0f, s.lap_length * 0.1f);
}

Telemetry compute_telemetry(const TelemetrySample& s) {
    Telemetry t;
    if (!telemetry_ready(s)) return t;
    if (s.fuel_counted && s.fuel_used > 0) {
        t.liters_per_lap = s.fuel_used * s.lap_length / s.distance;
        t.fuel_rate_known = std::isfinite(t.liters_per_lap) && t.liters_per_lap > 0;
        if (t.fuel_rate_known && s.fuel_left >= 0) {
            t.laps_left = s.fuel_left / t.liters_per_lap;
            t.range_known = std::isfinite(t.laps_left);
        }
    }
    if (s.wears_tires) {
        const float tread = s.tread_on ? std::clamp(s.tread_progress, 0.0f, 1.0f) : 0.0f;
        const float second = s.second_on ? std::clamp(s.second_progress, 0.0f, 1.0f) : 0.0f;
        // Both wears running multiply the remaining tire life.
        const float used = 1.0f - (1.0f - tread) * (1.0f - second);
        t.tire_percent_per_lap = used * 100.0f * s.lap_length / s.distance;
        t.tire_rate_known = std::isfinite(t.tire_percent_per_lap);
    }
    return t;
}

Telemetry telemetry_from_session(const sim::Session& session, size_t car, float lap_length, bool fuel_counted) {
    if (car >= session.cars().size()) return {};
    TelemetrySample s;
    s.fuel_counted = fuel_counted;
    s.fuel_used = session.fuel_burnt(car);
    s.distance = session.distance_total(car);
    s.lap_length = lap_length;
    s.fuel_left = session.fuel(car);
    const sim::rules::WearRules& w = session.wear_rules();
    s.tread_on = w.tread_on != 0 && session.gt4_record(car).wear.category != 4;
    s.second_on = w.second_on != 0 && session.gt4_record(car).wear.category != 4;
    s.wears_tires = s.tread_on || s.second_on;
    if (s.tread_on) {
        const float neg = w.tread_neg.host(), span = w.tread_max.host() - neg;
        if (span > 0) {
            float sum = 0;
            for (int k = 0; k < 4; ++k) sum += std::clamp((session.tread(car, k) - neg) / span, 0.0f, 1.0f);
            s.tread_progress = sum * 0.25f;
        }
    }
    if (s.second_on) {
        const float neg = w.second_neg.host(), span = w.second_max.host() - neg;
        if (span > 0) {
            float sum = 0;
            for (int k = 0; k < 4; ++k) sum += std::clamp((session.second_wear(car, k) - neg) / span, 0.0f, 1.0f);
            s.second_progress = sum * 0.25f;
        }
    }
    return compute_telemetry(s);
}

std::string telemetry_fuel_text(const Telemetry& t) {
    if (!t.fuel_rate_known) return "--";
    char b[32];
    std::snprintf(b, sizeof b, "%.2f L/lap", double(t.liters_per_lap));
    return b;
}

std::string telemetry_range_text(const Telemetry& t) {
    if (!t.range_known) return "--";
    char b[32];
    if (t.laps_left > 999.0f) std::snprintf(b, sizeof b, ">999 laps");
    else std::snprintf(b, sizeof b, "%.1f laps", double(t.laps_left));
    return b;
}

std::string telemetry_tire_text(const Telemetry& t) {
    if (!t.tire_rate_known) return "--";
    char b[32];
    std::snprintf(b, sizeof b, "%.2f %%/lap", double(t.tire_percent_per_lap));
    return b;
}

} // namespace gt4r::race
