#include "gt4r/race/fuel_tanks.h"

#include "gt4r/formats/db/car_parts.h"

namespace gt4r::race {

namespace {
// Manufacturer figures as published by spec databases (read 2026-12-26); liters, rounded to whole.
constexpr FuelTank kTanks[] = {
    {"_106_s16_03", 45, "auto-data.net, cararac.com: Peugeot 106 S16"},
    {"civic_r_98", 45, "auto-data.net, j-pn.co.uk: Civic Type R EK9"},
    {"clio_sport_v6_00", 61, "auto-data.net: Clio V6 phase 1"},
    {"ford_gt_05", 66, "kbb.com, auto-data.net: 17.5 US gal"},
    {"lancer_evo8_gsr_03", 55, "parkers.co.uk, auto-data.net: Evo VIII GSR"},
    {"nsx_r_02", 70, "j-pn.co.uk, encycarpedia.com: NSX-R NA2"},
    {"opel_speedster_00", 36, "auto-data.net: Speedster 2.2"},
    {"punto_hgt_abarth_00", 47, "encycarpedia.com: Punto 1.8 HGT"},
    {"s2000_a_99", 50, "auto-data.net: S2000 AP1"},
    {"s2000_typev_03", 50, "auto-data.net: S2000 AP1"},
    {"s2000_typev_us_00", 50, "auto-data.net: S2000 AP1"},
    {"s2000_typev_us_01", 50, "auto-data.net: S2000 AP1"},
    {"s2000_us_01", 50, "auto-data.net: S2000 AP1"},
    {"s2000_us_04", 50, "auto-data.net: S2000 AP1"},
    {"slr_mclaren_03", 98, "mercedes-benz-publicarchive.com: 97.6 L"},
    {"vauxhall_vx220_00", 36, "the Opel Speedster 2.2's body and tank"},
    {"viper_gts_99", 72, "kbb.com, edmunds.com: 19 US gal"},
};

constexpr int kRacingCategory = 1;
// ESTIMATES, not real cars' figures. Racing cars: about the 100 L of GT and Group C rules.
constexpr u8 kRacingLitres = 100;
// Road, tuned and concept cars by catalog weight: under `kg`, `litres`.
struct Band {
    int kg;
    u8 litres;
};
constexpr Band kBands[] = {{800, 35}, {900, 40}, {1100, 45}, {1250, 50}, {1400, 60}, {1600, 65}, {1800, 75}};
constexpr u8 kHeaviestLitres = 85;
} // namespace

std::span<const FuelTank> fuel_tanks() { return kTanks; }

u8 fuel_tank_litres(std::string_view label) {
    for (const FuelTank& t : kTanks)
        if (t.label == label) return t.litres;
    return 0;
}

u8 fuel_tank_estimate(int category, int weight_kg) {
    if (weight_kg <= 0) return 0;
    if (category == kRacingCategory) return kRacingLitres;
    for (const Band& b : kBands)
        if (weight_kg < b.kg) return b.litres;
    return kHeaviestLitres;
}

u8 fuel_tank_for(db::SpecDb& db, const std::string& label, bool* estimated) {
    if (estimated) *estimated = false;
    if (const u8 listed = fuel_tank_litres(label)) return listed;
    const std::optional<db::CarParts> car = db::car_parts(db, label);
    if (!car || car->car_row.size() <= 0x11) return 0;
    const std::optional<db::Chassis> chassis = db::Chassis::read(db::part_row(db, car->part(db::PartTable::Chassis)));
    const u8 litres = chassis ? fuel_tank_estimate(car->car_row[0x11] % 100, chassis->weight_kg) : 0;
    if (estimated) *estimated = litres != 0;
    return litres;
}

} // namespace gt4r::race
