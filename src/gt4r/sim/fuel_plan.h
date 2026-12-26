#pragma once

// Ours: the computer drivers' fuel planning under our fuel rules (docs/specs/fuel.md). Pure arithmetic: the start load
// before any lap is driven (session.cpp), and the pit stop's target from what the car has burnt (sim/ai/pit_stops.cpp).

#include "gt4r/base/types.h"

namespace gt4r::sim {

// Litres a metre before anything is measured: the engine's peak power (PS) and the spec's fuel rate (+0x112, grams per
// PS-hour) over petrol's 740 g/L and the seconds in an hour, times the full-power seconds a metre takes.
float fuel_per_metre_estimate(float ps, u8 rate_byte, float multiplier);

// The metres of race left: `crossings` of the line so far (0 on the grid), `d` along the lap. A race of a time limit
// (`minutes`): what `speed` (m/s) covers in the time left, and the lap running then. Negative: unknown (no end).
float fuel_distance_left(int laps, u32 minutes, int crossings, float d, float lap, float seconds, float speed);

// The litres for `metres` at `per_metre`, with `margin` (1.1: a tenth over) and a litre in hand.
float fuel_for(float metres, float per_metre, float margin);

} // namespace gt4r::sim
