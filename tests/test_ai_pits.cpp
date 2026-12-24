// The pit stops (sim/ai/pit_flow.h, pit_stops.h): the program's pit pass and stop timing against ours at every call in
// the program's own race (gt4r_diff, a car sent in by its pit request), and a stop on our session.

#include "test_framework.h"

#include "diff.h"
#include "gt4r/formats/course/course_file.h"
#include "gt4r/formats/db/race_events.h"
#include "gt4r/race/race_start.h"
#include "gt4r/sim/ai/pit_stops.h"
#include "gt4r/sim/ai/run.h"
#include "gt4r/sim/program.h"
#include "gt4r/sim/session.h"
#include "gt4r/sim/suspend_snapshot.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace gt4r;

namespace {

Disc* gt4_disc() {
    for (Disc* d : test::reference_discs())
        if (d->info().game == Game::GT4 && sim::Program::load(*d).known()) return d;
    return nullptr;
}

} // namespace

TEST(ai_pits_pure) {
    // The service of a computer's car: tires (and fuel when counted); a stop's last steps.
    sim::ai::PitCar c;
    sim::ai::ServiceInputs s;
    s.pits_on = true, s.control = 2;
    CHECK(sim::ai::service_of(c, s) == 0xC0);
    s.fuel_on = true;
    CHECK(sim::ai::service_of(c, s) == 0x1C0);
    c.hold = 61, c.service = 0xC0;
    std::vector<gt3r::s8> axle{1, 1, -1, -1};
    sim::ai::HoldEvents e = sim::ai::pit_hold_step(c, axle);
    CHECK(c.hold == 60 && e.new_tires.size() == 4 && c.service == 0);
    e = sim::ai::pit_hold_step(c, axle);
    CHECK(c.hold == 59 && c.service == 0x200);
    // Refuelling holds the count at 90 until the tank is full.
    c.hold = 90, c.service = 0x100;
    sim::ai::pit_hold_step(c, axle);
    CHECK(c.hold == 90);
    gt3r::ee::F fuel(59.99f); // (2 a second: a step puts 0.033 in)
    sim::ai::pit_refuel(c, fuel, gt3r::ee::F(60.0f), gt3r::ee::F(1.0f / 60.0f), 20);
    CHECK(fuel.host() == 60.0f && c.service == 0 && c.hold == 90);
    // 0x343C20: laps done past half the lap: over (1); before half: the line just crossed (2); a backward crossing still to
    // take back (F +0x4B0): racing (0), the time limit passed or not.
    sim::ai::LapStateInputs ls;
    ls.laps = 3, ls.lap = 3, ls.lap_length = gt3r::ee::F(1000.0f), ls.d = gt3r::ee::F(800.0f);
    CHECK(sim::ai::lap_state(ls) == 1);
    ls.d = gt3r::ee::F(200.0f);
    CHECK(sim::ai::lap_state(ls) == 2);
    ls.back = 1;
    CHECK(sim::ai::lap_state(ls) == 0);
    ls.limit_minutes = 1, ls.clock_ms = 70000;
    CHECK(sim::ai::lap_state(ls) == 0);
    ls.back = 0;
    CHECK(sim::ai::lap_state(ls) == 1);
    // A timed pit message (9: the pit lane passed without service) holds for its time, a step at a time (0x35ACB0), then the
    // pass's message 0 takes it off the display; 0xFF holds.
    sim::ai::PitFlow flow;
    flow.message_time[9] = 120;
    sim::ai::PitCar m;
    flow.message(m, 9);
    sim::ai::PitInputs in; // (off the line, no driver lines: the pass's message 0 alone)
    sim::ai::PitLine line;
    std::vector<sim::ai::PitAction> out;
    const auto none = [] { return u16(0); };
    int shown = 0;
    for (int k = 0; k < 200; ++k) {
        sim::ai::PitFlow::count_down(m);
        flow.step(m, in, line, out, none);
        shown += m.status == 9;
    }
    CHECK(shown == 119 && m.status == 0 && m.status_time == 0);
    m.status_time = 0xFF, m.status = 13;
    sim::ai::PitFlow::count_down(m);
    flow.step(m, in, line, out, none);
    CHECK(m.status == 13 && m.status_time == 0xFF);
}

// The race display gets v1.01's message codes on every disc, whatever the disc's program stores.
TEST(ai_disc_pit_messages_for_the_display) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const sim::ai::PitFlow flow(sim::Program::load(*disc));
    for (int code = 0; code <= 12; ++code) {
        sim::ai::PitCar car;
        flow.message(car, code);
        CHECK(flow.shown(car) == code);
        CHECK(int(car.status) == code + (test::online_test(*disc) && code ? 1 : 0));
        CHECK((car.status_time == 120) == ((code >= 6 && code <= 9) || code == 12));
    }
}

TEST(ai_pits_equal_to_the_program) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // Car 0 asks for the pits at 20 s (as B-spec's command does): the program's whole stop and ours, call by call.
    setenv("GT4R_AI_PITCHECK", "1", 1);
    setenv("GT4R_AI_PIT", "0,20", 1);
    diff::AiRunOptions opt;
    opt.seconds = 190;
    const diff::AiRunResult r = diff::run_ai(*disc, false, "tsukuba", {"s500_63", "ka_01"}, 3, opt);
    unsetenv("GT4R_AI_PITCHECK");
    unsetenv("GT4R_AI_PIT");
    CHECK(r.ran);
    CHECK(r.pit_calls > 20000);
    CHECK(r.pit_equal == r.pit_calls);
    CHECK(r.pit_stops == 1);
    CHECK(r.hold_calls >= 721 && r.hold_equal == r.hold_calls);
}

TEST(ai_pits_asked_by_the_wear) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // The race's tire wear on with a limit above a new tire's tread: the wear phase asks the cars in, call by call as ours.
    setenv("GT4R_AI_PITCHECK", "1", 1);
    setenv("GT4R_AI_WEAR", "1.5", 1);
    diff::AiRunOptions opt;
    opt.seconds = 200;
    const diff::AiRunResult r = diff::run_ai(*disc, false, "tsukuba", {"s500_63", "ka_01"}, 3, opt);
    unsetenv("GT4R_AI_PITCHECK");
    unsetenv("GT4R_AI_WEAR");
    CHECK(r.ran);
    CHECK(r.request_calls > 20000 && r.request_equal == r.request_calls);
    CHECK(r.requests >= 2);
    CHECK(r.pit_equal == r.pit_calls && r.pit_stops >= 2);
    CHECK(r.hold_equal == r.hold_calls);
}

TEST(ai_pits_on_our_session) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // Two cars at Tsukuba, car 0 sent in at 20 s: down the pit lane, the stop line, 12 s standing, back to racing.
    const std::vector<std::string> labels{"s500_63", "ka_01"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops pits(*field, program, 2, sim::ai::session_pit_hooks(*session));
    std::vector<race::CarInput> in(2);
    for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session->hold_once(in);
    bool lane = false, stop_line = false, out = false;
    int held = 0, stood = 0;
    for (int step = 0; step < 60 * 200; ++step) {
        if (step == 20 * 60) pits.request(0);
        field->drive(in);
        pits.before(*field, in);
        session->step_once(in);
        pits.after(*session, *field);
        const int kind = field->kind(0);
        lane = lane || kind == 2, stop_line = stop_line || kind == 3;
        if (pits.car(0).hold > 0) ++held;
        if (pits.car(0).hold > 0 && std::fabs(session->cars()[0].speed) < 0.1f) ++stood;
        if (stop_line && kind == 0 && held > 0) out = true;
    }
    std::printf("  pit lane %d, stop line %d, held %d steps (%d standing), back out %d, stops %d\n", int(lane), int(stop_line), held, stood, int(out), pits.stops(0));
    CHECK(lane && stop_line && out);
    CHECK(pits.stops(0) == 1);
    CHECK(held >= 700 && held <= 730);
    CHECK(stood > 600);
}

TEST(ai_pits_bspec_stop_as_the_reference) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // The reference's Family Car Cup stop (26-endurance, fc_pitwindow): the B-spec car asked in, the pit menu's choice waited
    // for 300 steps at the hold's 721, then made for it (both tires, fuel), 721 steps more; out on the pit lane.
    const std::vector<std::string> labels{"ka_01", "s500_63"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    field->set_bspec(0);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops pits(*field, program, 2, sim::ai::session_pit_hooks(*session));
    std::vector<race::CarInput> in(2);
    for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session->hold_once(in);
    int held = 0, at_721 = 0;
    u16 served = 0;
    bool asked_menu = false, out = false;
    for (int step = 0; step < 60 * 200; ++step) {
        if (step == 20 * 60) pits.request(0);
        field->drive(in);
        pits.before(*field, in);
        session->step_once(in);
        pits.after(*session, *field);
        const sim::ai::PitCar& c = pits.car(0);
        asked_menu = asked_menu || (c.service & 0x10);
        if (c.hold > 0) ++held;
        if (c.hold == 721) ++at_721;
        served |= c.service;
        if (held > 0 && field->kind(0) == 4) out = true;
    }
    std::printf("  asked %d, held %d steps (%d at 721), service bits %04X, out %d\n", int(asked_menu), held, at_721, served, int(out));
    CHECK(asked_menu);
    CHECK(at_721 >= 300 && at_721 <= 302);
    CHECK(held >= 1020 && held <= 1023);
    CHECK((served & 0xC0) == 0xC0);
    CHECK(out);
}

// The pit notice (event 1) is for every car. START (event 6) follows the driver leaving the pits, including
// a switch from B-spec to A-spec in the pit menu.
TEST(ai_pits_exit_start) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const sim::Program program = sim::Program::load(*disc);
    const std::vector<std::string> labels{"ka_01"};
    const std::vector<size_t> computer{0};
    for (int control : {0, 1, 2}) {
        auto session = sim::Session::open(*disc, "tsukuba", labels);
        auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
        if (control != 2) field->set_bspec(0);
        std::vector<int> events;
        sim::ai::PitHooks hooks = sim::ai::session_pit_hooks(*session);
        hooks.display_event = [&](size_t, int event) { events.push_back(event); };
        sim::ai::PitStops pits(*field, program, 1, hooks);
        std::vector<race::CarInput> in(1);
        bool left = false;
        for (int step = 0; step < 60 * 200 && !left; ++step) {
            if (step == 20 * 60) pits.request(0);
            if (pits.car(0).service & 0x10) {
                field->set_control(0, control);
                pits.choose(0, 0xFE, 0xFE, 0xFE);
            }
            const bool leaving = field->kind(0) == 4;
            pits.before(*field, in);
            field->step(*session, in);
            pits.after(*session, *field);
            left = leaving && field->kind(0) == 0;
        }
        CHECK(left && pits.stops(0) == 1);
        CHECK(field->control(0) == control);
        if (control == 0) CHECK((events == std::vector<int>{1, 6}));
        else CHECK(events == std::vector<int>{1});
    }
}

TEST(ai_pits_online_boxes) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // Two machines of an online race at Tsukuba: each its own car 0, the other car 1. By their number both own cars would
    // take one box; by their places on the race's grid each machine gives each car the same box, and the two differ.
    const std::vector<std::string> labels{"s500_63", "ka_01"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops by_number(*field, program, 2);
    sim::ai::PitRace first, second;
    first.box_places = {0, 1}, second.box_places = {1, 0}; // (the pole's machine, the second's)
    sim::ai::PitStops pole(*field, program, 2, {}, first), behind(*field, program, 2, {}, second);
    std::printf("  boxes by number %d / %d; the pole's machine %d / %d, the second's %d / %d\n", int(by_number.car(0).box), int(by_number.car(1).box),
                int(pole.car(0).box), int(pole.car(1).box), int(behind.car(0).box), int(behind.car(1).box));
    CHECK(by_number.car(0).box == 8 && by_number.car(1).box == 7);
    CHECK(pole.car(0).box == behind.car(1).box && pole.car(1).box == behind.car(0).box);
    CHECK(pole.car(0).box != behind.car(0).box);
}

TEST(expanded_pit_boxes_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = gt4_disc();
    if (!disc) SKIP("needs GT4R_DISC");
    const sim::Program program = sim::Program::load(*disc);
    const std::vector<std::string> labels(32, "ka_01");
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer;
    for (size_t i = 0; i < labels.size(); ++i) computer.push_back(i);
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    sim::ai::PitStops pits(*field, program, labels.size());
    const auto& line = field->lines().line(sim::ai::CourseLines::kPitStop);
    std::set<int> boxes;
    for (size_t i = 0; i < labels.size(); ++i) {
        const int box = pits.car(i).box;
        boxes.insert(box);
        std::printf("  car %zu: box %d of %zu line points\n", i, box, line.size());
        CHECK(box >= 3 && size_t(box + 3) < line.size());
    }
    CHECK(boxes.size() == (labels.size() + 1) / 2);
    CHECK(pits.box_count() == 16);
}

TEST(expanded_pit_layout_geometry_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = gt4_disc();
    if (!disc) SKIP("needs GT4R_DISC");
    const auto program = sim::Program::load(*disc);
    const auto tables = sim::ai::Tables::load(program);
    for (const char* name : {"tsukuba", "mini", "laguna", "suzuka", "fisco", "midfield", "r_mini", "r_midfield"}) {
        const auto* file = disc->volume().find(std::string("crs/") + name);
        const auto data = sim::ai::Field::read(*disc, name);
        CHECK(file && data);
        if (!file || !data) continue;
        const Bytes bytes = disc->volume().read(*file);
        const auto course = course::CourseFile::parse(bytes);
        const auto raw = course.section(bytes, course::kSlotRunway);
        const auto road = course::Runway::parse(raw);
        const sim::RoadGround ground(road);
        const sim::ai::CourseLines native(*data, ground, tables);
        const auto& original = native.line(sim::ai::CourseLines::kPitStop);
        if (!native.pit_box_count()) continue;
        for (size_t count : {size_t(6), size_t(7), size_t(8), size_t(9), size_t(12), size_t(13), size_t(26), size_t(31), size_t(32)}) {
            try {
                const sim::ai::CourseLines lines(*data, ground, tables, count);
                const int wanted = count > 6 ? int((count + 1) / 2) : native.pit_box_count();
                CHECK(lines.pit_box_count() == wanted);
                const auto& stop = lines.line(sim::ai::CourseLines::kPitStop);
                const size_t tail = original.size() - 3 - size_t(native.pit_box_count());
                CHECK(stop.size() == size_t(wanted) + 3 + tail);
                // The merge point may advance along the pit lane; later exit controls stay intact.
                for (size_t k = 1; k < tail; ++k)
                    CHECK(stop[stop.size() - k].dist == original[original.size() - k].dist &&
                          stop[stop.size() - k].x == original[original.size() - k].x &&
                          stop[stop.size() - k].y == original[original.size() - k].y);
                std::set<int> used;
                for (size_t i = 0; i < count; ++i) used.insert(lines.box_for_place(int(i)));
                CHECK(used.size() == size_t(wanted));
                for (int i = 0; i < wanted; ++i) {
                    const auto& p = stop[size_t(3 + i)];
                    sim::GroundHit hit;
                    CHECK(ground.at_place({p.x, p.height, -p.y}, hit) && (hit.flags & 1));
                    for (int j = 0; j < i; ++j) {
                        const auto& q = stop[size_t(3 + j)];
                        CHECK(std::hypot(p.x - q.x, p.y - q.y) >= 7.5f);
                    }
                }
                race::StartCourse start(road, raw, 0);
                start.set_race(race::Conductor::Other, {}, -1);
                start.add_lines(*data, tables, 6);
                start.add_lines(*data, tables, count);
                CHECK(start.has_lines(count) && start.race().lines->pit_box_count() == wanted);
                if (count == 32) {
                    const auto* kept = start.race().lines;
                    bool rejected = false;
                    try { start.add_lines(*data, tables, 100); }
                    catch (const std::exception&) { rejected = true; }
                    CHECK(rejected && start.race().lines == kept && start.has_lines(count));
                }
                race::CarStart pit;
                pit.kind = 6;
                const auto planned = race::plan_start(start.race(), count - 1, int(count - 1), pit);
                const auto& box = stop[size_t(lines.box_for_place(int(count - 1)))];
                CHECK(planned.line && std::fabs(planned.line->x.host() - box.x) < 0.01f &&
                      std::fabs(planned.line->y.host() - box.y) < 0.01f);
                std::printf("  %s: %zu cars, %d grounded service slots\n", name, count, lines.pit_box_count());
            } catch (const std::exception& e) {
                std::printf("  %s: %zu cars: %s\n", name, count, e.what());
                CHECK(false);
            }
        }
    }
}

TEST(expanded_pit_layout_all_circuits_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = gt4_disc();
    if (!disc) SKIP("needs GT4R_DISC");
    auto db = sim::ai::open_specdb(*disc);
    const auto tables = sim::ai::Tables::load(sim::Program::load(*disc));
    const db::RaceEvents events(db, [&](const std::string& path) -> std::optional<Bytes> {
        const auto* file = disc->volume().find(path);
        return file ? std::optional<Bytes>(disc->volume().read(*file)) : std::nullopt;
    });
    int checked = 0;
    for (const auto& course : db.courses()) {
        if (events.course_cars(course.label) < 6) continue;
        const auto* file = disc->volume().find("crs/" + course.label);
        const auto data = sim::ai::Field::read(*disc, course.label);
        if (!file || !data) continue;
        const Bytes bytes = disc->volume().read(*file);
        const auto parsed = course::CourseFile::parse(bytes);
        const auto road = course::Runway::parse(parsed.section(bytes, course::kSlotRunway));
        const sim::RoadGround ground(road);
        const sim::ai::CourseLines native(*data, ground, tables);
        if (native.pit_box_count() == 0) continue;
        ++checked;
        try {
            const sim::ai::CourseLines expanded(*data, ground, tables, 32);
            CHECK(expanded.pit_box_count() == 16);
        } catch (const std::exception& e) {
            std::printf("  %s: %s\n", course.label.c_str(), e.what());
            CHECK(false);
        }
    }
    std::printf("  checked 32-car service layouts on %d full-size circuits\n", checked);
    CHECK(checked >= 8);
}

TEST(expanded_field_pit_service_and_ground_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = gt4_disc();
    if (!disc) SKIP("needs GT4R_DISC");
    auto db = sim::ai::open_specdb(*disc);
    const auto program = sim::Program::load(*disc);
    for (const char* course_name : {"tsukuba", "mini"})
    for (size_t count : {size_t(6), size_t(32)}) {
        const auto* file = disc->volume().find(std::string("crs/") + course_name);
        CHECK(file);
        if (!file) return;
        const Bytes bytes = disc->volume().read(*file);
        const auto course = course::CourseFile::parse(bytes);
        const auto road = std::make_shared<const course::Runway>(course::Runway::parse(course.section(bytes, course::kSlotRunway)));
        const auto data = sim::ai::Field::read(*disc, course_name);
        CHECK(data.has_value());
        if (!data) return;
        const sim::RoadGround grid_ground(*road);
        const sim::ai::CourseLines grid_lines(*data, grid_ground, sim::ai::Tables::load(program), count);
        std::vector<sim::Entry> entries(count);
        std::vector<size_t> computer;
        for (size_t i = 0; i < count; ++i) {
            CHECK(sim::stock_car(db, program, "ka_01", entries[i].equipment));
            entries[i].fuel = true, entries[i].control = 2;
            computer.push_back(i);
        }
        sim::Session::Options options;
        options.grid_lines = &grid_lines;
        sim::Session session(db, program, road, entries, sim::course_row(db, course_name), &options);
        auto field = sim::ai::Field::open(*disc, course_name, session, computer);
        auto hooks = sim::ai::session_pit_hooks(session);
        std::vector<int> tires(count), held(count), no_ground(count);
        std::vector<bool> returned(count), lost(count);
        std::vector<float> fuel_high(count);
        const auto change = hooks.new_tire;
        hooks.new_tire = [&](size_t i, int wheel) { ++tires[i]; change(i, wheel); };
        sim::ai::PitStops pits(*field, program, count, hooks);
        std::vector<race::CarInput> inputs(count);
        race::FlowSetup setup;
        setup.start = race::StartType::None, setup.lap_length = road->length;
        race::RaceFlow flow(setup, session.cars());
        const auto step = [&] {
            pits.before(*field, inputs);
            field->step(session, inputs);
            pits.after(session, *field);
            flow.step(session.cars());
        };
        for (size_t i = 0; i < count; ++i) session.set_fuel(i, gt3r::ee::F(10.0f));
        int queued = 0, steps = 0, peak_service = 0;
        bool resumed_pits = false;
        for (; steps < 360 * 60; ++steps) {
            if (steps == 20 * 60)
                for (size_t i = 0; i < count; ++i) pits.request(i);
            step();
            std::set<int> servicing;
            for (size_t i = 0; i < count; ++i) {
                const auto& pit = pits.car(i);
                if (pit.hold > 0) {
                    CHECK(pit.box >= 3 && servicing.insert(pit.box).second);
                }
                queued += pit.box < 0 && session.record(i).hold != 0;
                if (pit.hold > 0 && std::fabs(session.cars()[i].speed) < 0.1f) ++held[i];
                if (held[i] > 0) fuel_high[i] = std::max(fuel_high[i], session.fuel(i));
                returned[i] = returned[i] || (held[i] > 0 && field->kind(i) == 0);
                if (steps % 60 == 0) {
                    const auto& car = session.cars()[i];
                    sim::GroundHit ground;
                    const bool found = session.ground().at_place(car.position, ground);
                    no_ground[i] = found ? 0 : no_ground[i] + 1;
                    lost[i] = lost[i] || !std::isfinite(car.position.y) || no_ground[i] >= 5 ||
                              (found && car.position.y < ground.point.y - 2.0f);
                }
            }
            peak_service = std::max(peak_service, int(servicing.size()));
            if (count == 32 && !resumed_pits) {
                bool waiting = false;
                for (size_t i = 0; i < count; ++i)
                    waiting = waiting || (pits.car(i).box < 0 && session.record(i).hold > 0) ||
                              (pits.car(i).box >= 9 && pits.car(i).hold > 0);
                if (waiting) {
                    namespace ss = sim::suspend;
                    const auto snap = ss::capture_snapshot(session, field.get(), &pits, flow);
                    const auto package = ss::parse_snapshot(ss::encode_snapshot(snap, u64(steps), ss::snapshot_hash(snap), 0));
                    const auto before = tires;
                    for (int k = 0; k < 120; ++k) step();
                    const auto expected = ss::capture_snapshot(session, field.get(), &pits, flow);
                    ss::install_snapshot(session, field.get(), &pits, flow, package.state);
                    tires = before; // rewind the test's observation along with the simulation
                    for (int k = 0; k < 120; ++k) step();
                    CHECK(ss::snapshot_hash(ss::capture_snapshot(session, field.get(), &pits, flow)) == ss::snapshot_hash(expected));
                    resumed_pits = true, steps += 120;
                    std::printf("  occupied-pit checkpoint: 120-step continuation checked\n");
                }
            }
            if (std::all_of(returned.begin(), returned.end(), [](bool v) { return v; })) break;
        }
        std::printf("  %s: %zu cars, %d boxes, %.1f s, %d braking/queued car-steps, peak simultaneous service %d\n",
                    course_name, count, pits.box_count(), steps / 60.0, queued, peak_service);
        for (size_t i = 0; i < count; ++i) {
            std::printf("    car %zu: held %d, tires %d, fuel %.2f/%.2f, returned %d, lost %d, kind %d, box %d\n",
                        i, held[i], tires[i], fuel_high[i], session.tank(i), int(returned[i]), int(lost[i]), field->kind(i), int(pits.car(i).box));
            CHECK(held[i] >= 600 && tires[i] == 4 && fuel_high[i] >= session.tank(i) - 0.1f && returned[i]);
            CHECK(!lost[i]);
        }
        if (count == 32) CHECK(pits.box_count() == 16 && peak_service > 6 && peak_service <= 16 && resumed_pits);
    }
}

TEST(expanded_start_keeps_main_track_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = gt4_disc();
    if (!disc) SKIP("needs GT4R_DISC");
    const auto program = sim::Program::load(*disc);
    for (size_t count : {size_t(6), size_t(32)}) {
        auto session = sim::Session::open(*disc, "tsukuba", std::vector<std::string>(count, "ka_01"));
        std::vector<size_t> computer;
        for (size_t i = 0; i < count; ++i) computer.push_back(i);
        auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
        sim::ai::PitStops pits(*field, program, count, sim::ai::session_pit_hooks(*session));
        std::vector<race::CarInput> inputs(count);
        std::vector<bool> entered(count);
        for (int step = 0; step < 60 * 60; ++step) {
            pits.before(*field, inputs);
            field->step(*session, inputs);
            pits.after(*session, *field);
            for (size_t i = 0; i < count; ++i)
                if (!entered[i] && field->kind(i) >= 2 && field->kind(i) <= 4) {
                    entered[i] = true;
                    std::printf("  %zu-car start: car %zu entered the pits unasked at %.2f s\n", count, i, step / 60.0);
                }
        }
        CHECK(std::none_of(entered.begin(), entered.end(), [](bool v) { return v; }));
    }
}
