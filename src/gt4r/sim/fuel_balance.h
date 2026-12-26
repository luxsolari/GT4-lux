#pragma once

// Ours: where the fuel sits, under our fuel rules (docs/specs/fuel.md). The car's balance with fuel aboard, always
// derived from the dry parameters and the litres now in the tank: the centre of gravity moved toward the tank by the
// ballast's own arithmetic (convert.cpp), and what hangs on it with it. No fuel: the dry values, bit for bit.

#include "base/ee_float.h"
#include "sim/exact/car_record.h"

namespace gt4r::sim {

using F = gt3r::ee::F;

struct FuelBalance {
    bool on = false;
    F tank_front;      // the front axle's share of the fuel's weight
    F pitch_static;    // the pitch gain's constant (the static block's byte +0x07 x 0.01)
    F body_front, body_rear, dist_front, dist_rear, x54, rear_weight, track, yaw_inertia, inv_yaw_inertia;
    F half_track[2], pitch_lever[2], pitch_tire[2];
    F mass; // the dry mass (the ballast in it)
};

// The front share of the fuel's weight by the drivetrain (the spec's byte +0x128: 0 FR, 1 FF, 2 4WD, 3 MR, 4 RR).
float fuel_tank_front_share(int drivetrain);

FuelBalance fuel_balance_of(const gt3r::sim::exact::Params& dry, int drivetrain, F pitch_static);

// The balance with `litres` aboard, into the car's parameters and the body's front share.
void apply_fuel_balance(const FuelBalance& b, F litres, gt3r::sim::exact::Params& p, F& front_share);

} // namespace gt4r::sim
