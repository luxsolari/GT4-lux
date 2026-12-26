#include "net_machines.h"

#include "gt4r/formats/db/car_parts.h"
#include "gt4r/menu/game.h"
#include "gt4r/menu/project.h"
#include "gt4r/menu/runtime.h"
#include "gt4r/menu/save_editor.h"
#include "gt4r/net/lobby.h"
#include "gt4r/race/fuel_tanks.h"
#include "gt4r/sim/ai/drivers.h"
#include "gt4r/sim/ai/pit_stops.h"
#include "gt4r/sim/car_spec.h"
#include "gt4r/sim/fuel_balance.h"
#include "gt4r/sim/fuel_plan.h"

#include <algorithm>
#include <set>
#include <string>

using namespace gt4r;

TEST(fuel_tank_table) {
    std::set<std::string_view> seen;
    for (const race::FuelTank& t : race::fuel_tanks()) {
        CHECK(seen.insert(t.label).second);
        CHECK(t.litres > 0 && !t.source.empty());
        CHECK(race::fuel_tank_litres(t.label) == t.litres);
    }
    CHECK(race::fuel_tank_litres("no_such_car") == 0);
}

TEST(fuel_tank_estimates) {
    CHECK(race::fuel_tank_estimate(0, 0) == 0);
    CHECK(race::fuel_tank_estimate(0, 700) == 35 && race::fuel_tank_estimate(0, 1100) == 50);
    CHECK(race::fuel_tank_estimate(0, 2390) == 85 && race::fuel_tank_estimate(1, 900) == 100);
    u8 last = 0;
    for (int kg = 500; kg <= 2500; kg += 10) {
        CHECK(race::fuel_tank_estimate(0, kg) >= last);
        last = race::fuel_tank_estimate(0, kg);
    }
}

TEST(fuel_rules_lobby_member) {
    net::Member m;
    m.consumption_rates = true, m.fuel_rules = sim::kFuelRulesCurrent, m.start_litres = 35;
    const auto now = net::decode_member(net::encode_member(m, false));
    CHECK(now && now->fuel_rules == sim::kFuelRulesCurrent && now->start_litres == 35);
    m.fuel_rules = 0;
    const auto old = net::decode_member(net::encode_member(m, false));
    CHECK(old && old->fuel_rules == 0);
}

TEST(fuel_tanks_session_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    for (const race::FuelTank& t : race::fuel_tanks()) {
        const std::vector<std::string> labels{std::string(t.label)};
        auto entries = w.entries(labels); // (throws for a label the database has not)
        entries[0].fuel = true, entries[0].tank_litres = t.litres;
        sim::Session::Options o;
        o.hold_steps = 0;
        sim::Session original(w.db, w.program, w.road, entries, w.row, &o);
        o.fuel_rules = sim::kFuelRulesTanks;
        sim::Session real(w.db, w.program, w.road, entries, w.row, &o);
        CHECK(original.tank(0) == 80.0f && real.tank(0) == float(t.litres));
        CHECK(real.fuel(0) <= real.tank(0) && real.fuel(0) > 0);
        CHECK(real.gt4_record(0).chassis.mass.host() < original.gt4_record(0).chassis.mass.host() || t.litres >= 80);
    }
}

TEST(fuel_tank_estimates_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    int sourced = 0, estimated = 0, neither = 0;
    for (const auto& c : w.db.cars()) {
        bool guess = false;
        const u8 litres = race::fuel_tank_for(w.db, c.label, &guess);
        if (!litres) ++neither;
        else if (guess) ++estimated;
        else ++sourced;
    }
    std::printf("tanks: %d sourced, %d estimated, %d without (the disc's)\n", sourced, estimated, neither);
    CHECK(sourced == int(race::fuel_tanks().size()) && estimated > sourced);
    // (how far the estimate is from the sourced figures)
    int off = 0, worst = 0;
    for (const race::FuelTank& t : race::fuel_tanks()) {
        const auto car = db::car_parts(w.db, std::string(t.label));
        CHECK(car.has_value());
        if (!car) continue;
        const auto chassis = db::Chassis::read(db::part_row(w.db, car->part(db::PartTable::Chassis)));
        CHECK(chassis.has_value());
        if (!chassis) continue;
        const int d = std::abs(int(race::fuel_tank_estimate(car->car_row[0x11] % 100, chassis->weight_kg)) - int(t.litres));
        off += d, worst = std::max(worst, d);
    }
    std::printf("tanks: the estimate is %.1f L from the sourced figures on average, %d L at worst\n", double(off) / double(race::fuel_tanks().size()), worst);
}

TEST(fuel_start_litres_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    const std::vector<std::string> labels{"nsx_r_02"};
    auto entries = w.entries(labels);
    entries[0].fuel = true, entries[0].tank_litres = 70;
    sim::Session::Options o;
    o.hold_steps = 0, o.fuel_rules = sim::kFuelRulesTanks;
    sim::Session full(w.db, w.program, w.road, entries, w.row, &o);
    entries[0].start_litres = 20;
    sim::Session light(w.db, w.program, w.road, entries, w.row, &o);
    CHECK(light.fuel(0) == 20.0f && light.tank(0) == 70.0f && full.fuel(0) > 20.0f);
    CHECK(light.gt4_record(0).chassis.mass.host() < full.gt4_record(0).chassis.mass.host());
    entries[0].start_litres = 200; // (over the tank: a full one)
    sim::Session over(w.db, w.program, w.road, entries, w.row, &o);
    CHECK(over.fuel(0) == full.fuel(0));
    entries[0].start_litres = 20, o.fuel_rules = sim::kFuelRulesOriginal;
    sim::Session original(w.db, w.program, w.road, entries, w.row, &o);
    CHECK(original.fuel(0) > 20.0f);
}

// The weight the start fuel box shows: the garage car's own, the ballast in it.
TEST(fuel_garage_car_weight_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    const menu::FileReader read = [disc](const std::string& path) -> std::optional<Bytes> {
        const gt3r::Volume::Entry* e = disc->volume().find(path);
        return e ? std::optional<Bytes>(disc->volume().read(*e)) : std::nullopt;
    };
    menu::RuntimeConfig c;
    c.list = [disc](const std::string& folder) { // (the names in a folder, its folders with their slash)
        std::vector<std::string> out;
        const std::string f = !folder.empty() && folder.back() == '/' ? folder : folder + "/";
        for (const gt3r::Volume::Entry& e : disc->volume().entries()) {
            if (e.path.compare(0, f.size(), f) != 0) continue;
            const size_t slash = e.path.find('/', f.size());
            std::string name = e.path.substr(f.size(), slash == std::string::npos ? slash : slash + 1 - f.size());
            if (std::find(out.begin(), out.end(), name) == out.end()) out.push_back(std::move(name));
        }
        return out;
    };
    c.program = [disc] { return disc->read_program(); };
    c.region = disc->info().region, c.product = disc->info().product;
    menu::SaveEditor editor(read, c);
    editor.start(menu::GameState{});
    const int slot = editor.add_car("nsx_r_02", 0);
    CHECK(slot >= 0);
    if (slot < 0) return;
    std::vector<u8> sheet = editor.sheet_bytes(slot);
    const int plain = menu::garage_car_weight(editor.runtime(), slot);
    CHECK(plain > 1000 && plain < 1500);
    sheet[sim::Equipment::Ballast] = 100;
    editor.set_sheet_bytes(slot, sheet);
    CHECK(menu::garage_car_weight(editor.runtime(), slot) == plain + 100);
}

TEST(fuel_plan) {
    CHECK(sim::fuel_distance_left(5, 0, 0, 1900, 2000, 0, 0) == 10100.0f); // (on the grid behind the line)
    CHECK(sim::fuel_distance_left(5, 0, 3, 500, 2000, 0, 0) == 5500.0f);
    CHECK(sim::fuel_distance_left(5, 0, 6, 500, 2000, 0, 0) == 0.0f);
    CHECK(sim::fuel_distance_left(0, 0, 1, 500, 2000, 60, 40) < 0);          // (no end)
    CHECK(sim::fuel_distance_left(0, 2, 1, 500, 2000, 60, 40) == 4400.0f);   // (60 s left at 40 m/s, and the lap running)
    CHECK(sim::fuel_for(1000, 0.001f, 1.5f) == 2.5f);
    CHECK(sim::fuel_per_metre_estimate(300, 250, 2) == 2 * sim::fuel_per_metre_estimate(300, 250, 1));
}

// A computer driver starts with a race's load, not a full tank, and the estimate it is made from covers what it burns.
TEST(fuel_estimate_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    for (const char* course : {"tsukuba", "highspeedring", "grandvalley_east", "new_fisco_gt"}) {
        test::net::World w(*disc, course);
        for (const char* car : {"_106_s16_03","ford_gt_05","opel_speedster_00","s2000_typev_03","s2000_us_01","vauxhall_vx220_00"}) {
            if (!db::car_parts(w.db, car)) continue;
            auto entries = w.entries(std::vector<std::string>{car});
            entries[0].fuel = true, entries[0].control = 2, entries[0].driver = 3;
            entries[0].tank_litres = race::fuel_tank_for(w.db, car);
            sim::Session::Options o;
            o.hold_steps = 0, o.fuel_rules = sim::kFuelRulesTanks, o.plan_laps = 3;
            sim::Session full(w.db, w.program, w.road, entries, w.row, &o);
            entries[0].plan_fuel = true;
            auto session = std::make_unique<sim::Session>(w.db, w.program, w.road, entries, w.row, &o);
            CHECK(session->fuel(0) < full.fuel(0) && session->fuel(0) >= 1.0f);
            std::vector<size_t> computer{0};
            auto field = sim::ai::Field::open(*disc, course, *session, computer);
            std::vector<race::CarInput> in(1);
            const float load = session->fuel(0), lap = field->lines().lap();
            int step = 0;
            while (step++ < 60 * 600 && session->crossings(0) < 4) field->step(*session, in);
            const float burnt = session->fuel_burnt(0), driven = session->fuel_distance(0);
            const float ps = sim::spec_figures(session->spec(0)).ps;
            const float estimate = sim::fuel_per_metre_estimate(ps, session->spec(0).b(0x112), 1.0f);
            std::printf("fuel: %s %s: lap %.0f m, load %.0f L, burnt %.2f L over %.0f m, estimate / burnt %.2f, %d crossings\n",
                        course, car, lap, load, burnt, driven, estimate * driven / burnt, session->crossings(0));
            CHECK(burnt > 0 && load >= burnt); // (the load errs on the generous side) // (the estimate errs on the generous side)
            CHECK(session->fuel(0) > 0 && estimate > 0);
        }
    }
}

// A computer driver short of fuel stops and takes on what the race still needs, not a full tank, and finishes.
TEST(fuel_computer_stop_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    const sim::Program program = sim::Program::load(*disc);
    const int laps = 10;
    float filled[2] = {};
    for (const bool planned : {false, true}) {
        auto entries = w.entries(std::vector<std::string>{"nsx_r_02"});
        entries[0].fuel = true, entries[0].control = 2, entries[0].driver = 3;
        entries[0].tank_litres = 70, entries[0].start_litres = 15;
        sim::Session::Options o;
        o.hold_steps = 0, o.fuel_rules = sim::kFuelRulesTanks, o.plan_laps = laps;
        auto session = std::make_unique<sim::Session>(w.db, w.program, w.road, entries, w.row, &o);
        session->set_consumption_rates(-1, 10); // (five times: 15 L are about three laps)
        std::vector<size_t> computer{0};
        auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
        sim::ai::PitRace race;
        race.laps = laps, race.plan_fuel = planned;
        sim::ai::PitStops pits(*field, program, 1, sim::ai::session_pit_hooks(*session), race);
        std::vector<race::CarInput> in(1);
        float lowest = 1000, highest = 0;
        for (int step = 0; step < 60 * 1200 && session->crossings(0) <= laps; ++step) {
            field->drive(in);
            pits.before(*field, in);
            session->step_once(in);
            pits.after(*session, *field);
            lowest = std::min(lowest, session->fuel(0));
            highest = std::max(highest, session->fuel(0));
        }
        filled[planned] = highest;
        std::printf("fuel: %s: %d stops, filled to %.1f L, lowest %.1f L, %.1f L at the end, %d crossings\n",
                    planned ? "planned" : "program's", pits.stops(0), highest, lowest, session->fuel(0), session->crossings(0));
        CHECK(session->crossings(0) == laps + 1);
        CHECK(pits.stops(0) == 1 && lowest > 0);
    }
    CHECK(filled[0] > 69.0f && filled[1] < 65.0f);
}

TEST(fuel_balance) {
    gt3r::sim::exact::Params p{};
    const auto f = [](float v) { return gt3r::ee::F(v); };
    p.mass = f(1000), p.rear_weight = f(0.6f), p.dist_front = f(1.5f), p.dist_rear = f(1.0f);
    p.body_front = f(2), p.body_rear = f(2), p.x54 = f(0.25f), p.yaw_inertia = f(1500), p.inv_yaw_inertia = f(1.0f / 1500);
    p.half_track[0] = p.half_track[1] = f(0.75f), p.track = f(1.5f);
    for (int a = 0; a < 2; ++a) p.pitch_lever[a] = f(0.001f), p.pitch_tire[a] = f(0.01f / 3000);
    const auto dry = p;
    const sim::FuelBalance b = sim::fuel_balance_of(p, 3, f(0.01f));
    gt3r::ee::F share = f(0);
    sim::apply_fuel_balance(b, f(100), p, share); // (74 kg at 0.45 into 1,000 kg at 0.4)
    const float front = (1000 * 0.4f + 74 * 0.45f) / 1074;
    CHECK(std::fabs(share.host() - front) < 1e-5f && std::fabs(p.rear_weight.host() - (1 - front)) < 1e-5f);
    CHECK(std::fabs(p.dist_front.host() + p.dist_rear.host() - 2.5f) < 1e-5f);
    CHECK(p.dist_front.host() < dry.dist_front.host() && p.yaw_inertia.host() > dry.yaw_inertia.host());
    CHECK(p.inv_yaw_inertia.host() < dry.inv_yaw_inertia.host() && p.track.host() == dry.track.host());
    sim::apply_fuel_balance(b, f(0), p, share);
    CHECK(p.dist_front.bits == dry.dist_front.bits && p.x54.bits == dry.x54.bits && p.yaw_inertia.bits == dry.yaw_inertia.bits &&
          p.inv_yaw_inertia.bits == dry.inv_yaw_inertia.bits && p.pitch_tire[0].bits == dry.pitch_tire[0].bits && p.body_front.bits == dry.body_front.bits);
    CHECK(sim::fuel_tank_front_share(0) == 0.2f && sim::fuel_tank_front_share(4) == 0.85f);
}

// Each drivetrain's car: an empty tank is the dry car bit for bit, a full one has the computed front share.
TEST(fuel_balance_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    std::string by_drive[5] = {"s2000_us_01", "civic_r_98", "lancer_evo8_gsr_03", "nsx_r_02", ""};
    for (const auto& c : w.db.cars()) { // (a rear-engined one)
        if (!by_drive[4].empty()) break;
        sim::Equipment e;
        if (!sim::stock_car(w.db, w.program, c.label, e)) continue;
        sim::Spec spec;
        sim::build_spec(w.db, w.program, e, 0, spec);
        if (spec.drive() == 4 && spec.weight_kg() > 0 && spec.b(0xBF) != 0 && spec.b(0x11C) != 0) by_drive[4] = c.label;
    }
    for (int d = 0; d < 5; ++d) {
        if (by_drive[d].empty()) continue;
        auto entries = w.entries(std::vector<std::string>{by_drive[d]});
        sim::Session::Options o;
        o.hold_steps = 0, o.fuel_rules = sim::kFuelRulesTanks;
        sim::Session dry(w.db, w.program, w.road, entries, w.row, &o);
        entries[0].fuel = true, entries[0].tank_litres = race::fuel_tank_for(w.db, by_drive[d]);
        auto full = std::make_unique<sim::Session>(w.db, w.program, w.road, entries, w.row, &o);
        CHECK(dry.spec(0).drive() == d);
        const auto &a = dry.record(0).p, &b = full->record(0).p;
        const float kg = full->fuel(0) * 0.74f, m = a.mass.host();
        const float want = (m * (1 - a.rear_weight.host()) + kg * sim::fuel_tank_front_share(d)) / (m + kg);
        std::printf("fuel: %-22s drive %d: front %.1f%% dry, %.1f%% with %.0f L; yaw inertia %.0f -> %.0f\n", by_drive[d].c_str(), d,
                    100 * (1 - a.rear_weight.host()), 100 * (1 - b.rear_weight.host()), full->fuel(0), a.yaw_inertia.host(), b.yaw_inertia.host());
        CHECK(std::fabs((1 - b.rear_weight.host()) - want) < 1e-4f);
        std::vector<race::CarInput> in(1);
        full->set_fuel(0, gt3r::ee::F(0.0f));
        full->step_once(in);
        const auto& c = full->record(0).p;
        CHECK(c.rear_weight.bits == a.rear_weight.bits && c.dist_front.bits == a.dist_front.bits && c.dist_rear.bits == a.dist_rear.bits);
        CHECK(c.yaw_inertia.bits == a.yaw_inertia.bits && c.inv_yaw_inertia.bits == a.inv_yaw_inertia.bits && c.x54.bits == a.x54.bits);
        CHECK(c.pitch_tire[0].bits == a.pitch_tire[0].bits && c.pitch_lever[1].bits == a.pitch_lever[1].bits && c.body_front.bits == a.body_front.bits);
    }
}
