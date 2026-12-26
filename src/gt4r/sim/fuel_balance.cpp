// The balance with fuel aboard (fuel_balance.h).

#include "gt4r/sim/fuel_balance.h"

namespace gt4r::sim {

float fuel_tank_front_share(int drivetrain) {
    // (our starting values: the game's data gives no tank position. A tank ahead of the rear axle, nearer the middle in a
    // mid-engined car, and at the front of a rear-engined one.)
    return drivetrain == 3 ? 0.45f : drivetrain == 4 ? 0.85f : 0.2f;
}

FuelBalance fuel_balance_of(const gt3r::sim::exact::Params& p, int drivetrain, F pitch_static) {
    FuelBalance b;
    b.on = true;
    b.tank_front = F(fuel_tank_front_share(drivetrain)), b.pitch_static = pitch_static;
    b.body_front = p.body_front, b.body_rear = p.body_rear, b.dist_front = p.dist_front, b.dist_rear = p.dist_rear;
    b.x54 = p.x54, b.rear_weight = p.rear_weight, b.track = p.track, b.mass = p.mass;
    b.yaw_inertia = p.yaw_inertia, b.inv_yaw_inertia = p.inv_yaw_inertia;
    for (int a = 0; a < 2; ++a) b.half_track[a] = p.half_track[a], b.pitch_lever[a] = p.pitch_lever[a], b.pitch_tire[a] = p.pitch_tire[a];
    return b;
}

void apply_fuel_balance(const FuelBalance& b, F litres, gt3r::sim::exact::Params& p, F& front_share) {
    if (!b.on) return;
    const F one = F::raw(0x3F800000), zero = F();
    const F dry_front = one - b.rear_weight;
    if (!(zero < litres)) {
        p.body_front = b.body_front, p.body_rear = b.body_rear, p.dist_front = b.dist_front, p.dist_rear = b.dist_rear;
        p.x54 = b.x54, p.rear_weight = b.rear_weight, p.track = b.track;
        p.yaw_inertia = b.yaw_inertia, p.inv_yaw_inertia = b.inv_yaw_inertia;
        for (int a = 0; a < 2; ++a) p.pitch_lever[a] = b.pitch_lever[a], p.pitch_tire[a] = b.pitch_tire[a];
        front_share = dry_front;
        return;
    }
    const F kg = litres * F::raw(0x3F3D70A3); // (0.74 a liter, as masses())
    const F total = b.mass + kg;
    const F front = ((b.mass * dry_front) + (kg * b.tank_front)) / total;
    const F wb = b.dist_front + b.dist_rear;
    const F moved = wb * (front - dry_front); // (the centre of gravity's move forward, m)
    p.dist_front = b.dist_front - moved, p.dist_rear = b.dist_rear + moved;
    p.body_front = b.body_front - moved, p.body_rear = b.body_rear + moved;
    p.x54 = b.x54 + moved;
    p.rear_weight = one - front;
    front_share = front;
    const F track = b.half_track[0] * front + b.half_track[1] * (one - front);
    const F dry_track = b.half_track[0] * dry_front + b.half_track[1] * (one - dry_front);
    p.track = b.track + ((track - dry_track) + (track - dry_track));
    // (the ballast's yaw inertia: the car about the new centre, and the fuel at its distance from it)
    const F dc = wb * (dry_front - front), db = wb * (b.tank_front - front);
    const F extra = ((b.mass * dc) * dc) + ((kg * db) * db);
    p.yaw_inertia = b.yaw_inertia + extra;
    p.inv_yaw_inertia = one / (one / b.inv_yaw_inertia + extra);
    const F dist[2] = {p.dist_front, p.dist_rear}, dry[2] = {b.dist_front, b.dist_rear};
    for (int a = 0; a < 2; ++a) {
        p.pitch_lever[a] = b.pitch_lever[a] * (dist[a] / dry[a]);
        // (the pitch gain t / (I + m d^2), its inertia taken from the dry value)
        const F sum = b.pitch_static / b.pitch_tire[a] - (b.mass * dry[a]) * dry[a] + (total * dist[a]) * dist[a];
        p.pitch_tire[a] = b.pitch_static / sum;
    }
}

} // namespace gt4r::sim
