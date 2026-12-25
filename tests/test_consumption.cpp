#include "net_machines.h"
#include "gt4r/race/consumption.h"
#include "gt4r/race/telemetry.h"
#include "gt4r/net/lan_rules.h"
#include "gt4r/sim/rules_fuel.h"
#include "gt4r/sim/rules_wear.h"
#include "gt4r/sim/suspend_snapshot.h"

using namespace gt4r;

TEST(consumption_physics_rates) {
    using gt3r::ee::F;
    gt3r::sim::exact::Car car{};
    car.dt = F(0.125f), car.omega = F(400.0f);
    sim::rules::FuelState initial;
    initial.rate = F(2500.0f), initial.capacity = initial.fuel = F(80.0f);
    initial.nitrous_steps = 2, initial.nitrous_share = F(0.5f), initial.nitrous_left = F(10000.0f);
    auto normal = initial;
    sim::rules::fuel_use(car, normal, 0, F(500.0f));
    CHECK(normal.used.host() > 0);
    for (float multiplier : {0.0f, 0.5f, 1.0f, 2.0f, 3.0f, 5.0f, 10.0f}) {
        auto fuel = initial;
        fuel.consumption_multiplier = F(multiplier);
        sim::rules::fuel_use(car, fuel, 0, F(500.0f));
        CHECK(std::fabs(fuel.used.host() - normal.used.host() * multiplier) < 0.00001f);
        CHECK(std::fabs(fuel.fuel.host() - (80.0f - fuel.used.host())) < 0.00001f);
        CHECK(fuel.nitrous_left.bits == normal.nitrous_left.bits); // nitrous is not multiplied
        if (multiplier == 1) CHECK(fuel.used.bits == normal.used.bits && fuel.fuel.bits == normal.fuel.bits);
    }
    sim::rules::WheelLayout layout;
    layout.count = 4, layout.axle = {0, 0, 1, 1};
    sim::rules::TireExtra tires;
    for (auto& tire : tires.tire) tire.wear_rate = F(1.0f);
    sim::rules::WearRules rules;
    rules.tread_on = 1, rules.tread_cap = F(1.0f);
    for (auto& w : car.w) w.slip_intensity = F(0.5f), w.load = F(1.0f);
    car.p.wear_load_offset = {F(4.0f), F(4.0f)};
    for (float multiplier : {0.0f, 0.5f, 1.0f, 2.0f, 3.0f, 5.0f, 10.0f}) {
        auto c = car;
        sim::rules::WearExtra extra;
        sim::rules::tire_wear(c, extra, tires, layout, rules, false, F(multiplier));
        for (const auto& wheel : c.w) CHECK(wheel.wear.host() == 0.25f * multiplier);
        c.x535 |= 0x10; // pitting must not keep accumulating tread wear
        sim::rules::tire_wear(c, extra, tires, layout, rules, false, F(multiplier));
        for (const auto& wheel : c.w) CHECK(wheel.wear.host() == 0.25f * multiplier);
    }
}

TEST(consumption_config_snapshot_options) {
    auto config = gt3r::IniDocument::parse("[arcade]\ntire_wear_rate=3\nfuel_consumption_rate=off\n[races]\ntire_wear_rate=0.5\nfuel_consumption_rate=10\n");
    const auto arcade = race::Consumption::load(config, "arcade"), gt = race::Consumption::load(config, "races");
    CHECK(arcade.tires == 6 && arcade.fuel == 0 && gt.tires == 1 && gt.fuel == 20);
    std::map<std::string, menu::OptionValue> saved;
    arcade.store(saved);
    config.set("arcade", "fuel_consumption_rate", "10");
    CHECK(race::Consumption::from(saved) == arcade);
    race::Consumption{}.store(saved);
    CHECK(saved.empty());
}

TEST(consumption_legacy_wear_migration) {
    CHECK(race::Consumption::legacy_tire_wear("off") == 0 && race::Consumption::legacy_tire_wear("on") == 2 &&
          race::Consumption::legacy_tire_wear("heavy") == 4 && race::Consumption::legacy_tire_wear("1") == 2 &&
          race::Consumption::legacy_tire_wear("2") == 4 && race::Consumption::legacy_tire_wear("original") == -1);
    auto config = gt3r::IniDocument::parse("[quickrace_custom]\ntire_wear=on\n[online]\ntire_wear=1\n[races]\ntire_wear_rate=3\ntire_wear=on\n");
    CHECK((race::Consumption::load_migrating(config, "quickrace_custom") == race::Consumption{2, -1}));
    CHECK((race::Consumption::load_migrating(config, "online") == race::Consumption{2, -1}));
    CHECK((race::Consumption::load_migrating(config, "races") == race::Consumption{6, -1})); // explicit rate wins
    auto legacy = gt3r::IniDocument::parse("[quickrace_custom]\ntire_wear=heavy\nfuel_consumption_rate=0.5\n");
    const auto migrated = race::Consumption::load_migrating(legacy, "quickrace_custom");
    CHECK((migrated == race::Consumption{4, 1}));
    migrated.store(legacy, "quickrace_custom");
    CHECK(legacy.get("quickrace_custom", "tire_wear_rate").value_or("") == "2");
    CHECK(legacy.get("quickrace_custom", "fuel_consumption_rate").value_or("") == "0.5");
}

TEST(consumption_online_wear_flag_beside_original_rate) {
    auto on = gt3r::IniDocument::parse("[online]\ntire_wear=1\ntire_wear_rate=original\n");
    CHECK((race::Consumption::load_online(on) == race::Consumption{2, -1}));
    auto off = gt3r::IniDocument::parse("[online]\ntire_wear=0\ntire_wear_rate=original\n");
    CHECK((race::Consumption::load_online(off) == race::Consumption{-1, -1}));
    auto chosen = gt3r::IniDocument::parse("[online]\ntire_wear=1\ntire_wear_rate=off\n");
    CHECK((race::Consumption::load_online(chosen) == race::Consumption{0, -1}));
    auto older = gt3r::IniDocument::parse("[online]\ntire_wear=1\n");
    CHECK((race::Consumption::load_online(older) == race::Consumption{2, -1}));
}

TEST(consumption_session_and_restore_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    const std::vector<std::string> labels{"nsx_r_02", "prius_g_02"};
    auto entries = w.entries(labels);
    for (auto& e : entries) e.fuel = true;
    const auto wear = net::lan_wear(w.program, 1);
    u8 block[0x80]{};
    std::copy(wear.begin(), wear.end(), block + 0x2C);
    auto run = [&](int rate) {
        auto session = w.session(entries);
        session->set_wear_rules(block, false, w.program);
        session->set_consumption_rates(rate, rate);
        return session;
    };
    auto off = run(0), normal = run(2), fast = run(4);
    std::vector<race::CarInput> inputs(2);
    for (auto& in : inputs) in.throttle = 1;
    inputs[1].computer = true; // offline field: one player's pad, the other car's computer controls
    for (int tick = 0; tick < 900; ++tick)
        for (auto* s : {off.get(), normal.get(), fast.get()}) s->step_once(inputs);
    for (size_t i = 0; i < 2; ++i) {
        const auto& a = off->gt4_record(i).drive.fuel;
        const auto& b = normal->gt4_record(i).drive.fuel;
        const auto& c = fast->gt4_record(i).drive.fuel;
        CHECK(a.used.host() == 0 && b.used.host() > 0 && c.used.host() > b.used.host() * 1.5f);
        CHECK(c.fuel.host() < b.fuel.host()); // includes the hybrid's tank
        CHECK(normal->fuel_burnt(i) == b.used.host() && normal->distance_total(i) > 0);
        fast->new_tire(i, 0);
        CHECK(fast->gt4_record(i).drive.fuel.consumption_multiplier.host() == 2.0f);
    }
    // Online remote prediction runs a solo clone; it must retain the host's rates too.
    auto predicted = fast->solo(0), reference = fast->solo(0);
    reference->set_consumption_rates(4, 4);
    for (int tick = 0; tick < 120; ++tick) {
        predicted->step_once({inputs.data(), 1});
        reference->step_once({inputs.data(), 1});
    }
    for (int wheel = 0; wheel < 4; ++wheel) CHECK(predicted->tread(0, wheel) == reference->tread(0, wheel));
    CHECK(predicted->gt4_record(0).drive.fuel.used.bits == reference->gt4_record(0).drive.fuel.used.bits);
    race::FlowSetup fs;
    fs.start = race::StartType::None, fs.laps = 2, fs.lap_length = w.road->length;
    race::RaceFlow flow(fs, fast->cars());
    const auto snapshot = sim::suspend::capture_snapshot(*fast, nullptr, nullptr, flow);
    const auto encoded = sim::suspend::encode_snapshot(snapshot, 900, sim::suspend::snapshot_hash(snapshot), 0);
    const auto decoded = sim::suspend::parse_snapshot(encoded);
    auto resumed = run(4);
    race::RaceFlow restored(fs, resumed->cars());
    sim::suspend::install_snapshot(*resumed, nullptr, nullptr, restored, decoded.state);
    CHECK(sim::suspend::snapshot_hash(snapshot) == sim::suspend::snapshot_hash(sim::suspend::capture_snapshot(*resumed, nullptr, nullptr, restored)));
    for (int i = 0; i < 120; ++i) {
        fast->step_once(inputs), flow.step(fast->cars());
        resumed->step_once(inputs), restored.step(resumed->cars());
    }
    CHECK(sim::suspend::snapshot_hash(sim::suspend::capture_snapshot(*fast, nullptr, nullptr, flow)) ==
          sim::suspend::snapshot_hash(sim::suspend::capture_snapshot(*resumed, nullptr, nullptr, restored)));
}
