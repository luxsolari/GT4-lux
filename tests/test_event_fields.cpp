#include "menu_run_flow.h"
#include "gt4r/formats/db/event_fields.h"
#include "gt4r/formats/db/race_events.h"
#include "gt4r/menu/game_internal.h"
#include "gt4r/race/rewards.h"
#include "gt4r/sim/ai/grid.h"

TEST(event_category_field_ranges) {
    using C = db::EventCategory;
    CHECK(db::category_field(C::Beginner, 0, 85) == 8);
    CHECK(db::category_field(C::Beginner, 0, 90) == 9);
    CHECK(db::category_field(C::Beginner, 0, 95) == 10);
    CHECK(db::category_field(C::Beginner, 1, 85) == 9);
    CHECK(db::category_field(C::National, 0, 95) == 10);
    CHECK(db::category_field(C::National, 1, 95) == 12);
    CHECK(db::category_field(C::National, 2, 99) == 15);
    CHECK(db::category_field(C::National, 3, 100) == 18);
    CHECK(db::category_field(C::National, 4, 100) == 20);
    for (int license = 0; license <= 5; ++license)
    for (int corner : {70, 85, 90, 95, 99, 100, 110}) {
        CHECK(db::category_field(C::Beginner, license, corner) >= 8 && db::category_field(C::Beginner, license, corner) <= 10);
        CHECK(db::category_field(C::Professional, license, corner) == 16);
        CHECK(db::category_field(C::Extreme, license, corner) == 24);
        CHECK(db::category_field(C::Endurance, license, corner) == 32);
        CHECK(db::category_field(C::National, license, corner) >= 10 && db::category_field(C::National, license, corner) <= 20);
        CHECK(db::category_field(C::OneMake, license, corner) == 10);
        CHECK(db::category_field(C::Other, license, corner) == 0);
    }
}

TEST(event_category_fields_native_catalog_disc) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    Flow f(*disc);
    f.rt->boot();
    f.rt->start_project("gtmode");
    f.rt->settle();
    auto& vm = f.rt->vm();
    auto& d = menu::natives_of(*f.rt)->db();
    const auto* file = disc->volume().find("projects/gtmode/gtmode.adc");
    CHECK(file && d.db);
    if (!file || !d.db) return;
    const auto catalog = db::EventFields::read(disc->volume().read(*file), *d.db->table("RACE"), *d.db->labels("RACE"));
    const db::RaceEvents events(*d.db, f.rt->reader());
    const auto* lists = vm.lookup("GTmodeProject::EventData::AllEvents").items();
    CHECK(lists);
    if (!lists) return;
    int checked = 0;
    std::map<std::string, int> counts;
    for (const auto& list : *lists) {
        const auto* items = list.items();
        if (!items || items->empty()) continue;
        const std::string hall = (*items)[0].as_string();
        using C = db::EventCategory;
        const C category = hall == "BeginnerHall" ? C::Beginner : hall == "ProfessionalHall" ? C::Professional :
                           hall == "ExtremeHall" ? C::Extreme : hall == "EnduranceHall" ? C::Endurance :
                           hall == "RaceJapanese" || hall == "RaceAmerican" || hall == "RaceEuropean" ? C::National :
                           hall.starts_with("Race_") ? C::OneMake : C::Other;
        for (size_t i = 1; i < items->size(); ++i) {
            const auto code = vm.attribute((*items)[i], "race_code");
            CHECK(catalog.category(code.as_string()) == category);
            const auto subs = vm.call(vm.lookup("GTmodeProject::extractSubRaceCode"), std::vector<script::Value>{code});
            const auto* races = subs.items();
            CHECK(races);
            if (!races) continue;
            const int field = d.db->event_field(code.as_string(), 6);
            if (category == C::Beginner) CHECK(field >= 8 && field <= 10);
            if (category == C::Professional) CHECK(field == 16);
            if (category == C::Extreme) CHECK(field == 24);
            if (category == C::Endurance) CHECK(field == 32);
            if (category == C::National) CHECK(field >= 10 && field <= 20);
            if (category == C::OneMake) CHECK(field == 10);
            for (const auto& race_code : *races) {
                const std::string label = race_code.as_string();
                const auto e = events.event(label);
                CHECK(e);
                if (!e) continue;
                CHECK(catalog.category(label) == category);
                const auto raw = d.row("RACE", label);
                CHECK(e->bytes.size() == raw.size() && std::equal(raw.begin(), raw.end(), e->bytes.begin()));
                CHECK(e->grid == (category == C::Other ? raw[0x3E] : field));
                menu::RaceRequest request;
                request.race = label, request.car = "ka_01", request.sequence = "solo_event";
                const int wanted = race::selected_field(e->grid, events.course_cars(e->course));
                CHECK(sim::ai::grid_for(events, request, 123).size() == size_t(wanted));
                request.sequence = "championship";
                CHECK(sim::ai::grid_for(events, request, 123).size() == size_t(wanted));
                const auto native = vm.call(vm.lookup("main::menu::MRaceData"), std::vector<script::Value>{race_code});
                CHECK(vm.attribute(native, "entry_num").i == e->grid);
                if (category != C::Other) {
                    const s64 first = s64(raw[0x20] | raw[0x21] << 8) * 100;
                    CHECK(vm.call(vm.attribute(native, "getPrize"), std::vector<script::Value>{script::Value::integer(0)}).i ==
                          race::scaled_reward(first, wanted, race::original_reward_field(raw)));
                    CHECK(vm.call(vm.attribute(native, "getAdditionalDriversPoints"), std::vector<script::Value>{script::Value::integer(0)}).i ==
                          race::field_championship_points(wanted, 0));
                    ++checked;
                }
            }
            if (category != C::Other) {
                ++counts[hall];
                std::printf("  %-20s %-32s %2d cars (%zu rounds)\n", hall.c_str(), code.as_string().c_str(), field, races->size());
            }
        }
    }
    CHECK(checked > 200 && counts["BeginnerHall"] > 5 && counts["ProfessionalHall"] > 5 && counts["ExtremeHall"] > 5 && counts["EnduranceHall"] > 5);
    if (test::spec_ii(*disc)) {
        CHECK(d.db->event_field("am_sunday_0001", 6) == 8);
        CHECK(d.db->event_field("am_ff_0001", 6) == 9);
        CHECK(d.db->event_field("am_mr_0001", 6) == 10);
        CHECK(d.db->event_field("pr_gtworld_1001", 6) == 24); // moved to Extreme in Spec II
        CHECK(d.db->event_field("ex_premium_0001", 6) == 16); // moved to Professional
        CHECK(d.db->event_field("jp_jgtc500_0801", 6) == 20); // national, despite the one-make-style code
    }
    for (const char* label : {"sample_entry_6", "usl0b0001", "usl0m0001", "rh_assisi_e_0001", "am_x_custom_0001"})
        CHECK(d.db->event_field(label, 2) == 2);
    // A new Professional series uses 16; an already-kept series keeps its actual entrants.
    auto& g = f.rt->game();
    for (int count : {6, 22, 32}) {
        g.series = {"pr_tuning_0500", 1, 5, {}};
        g.suspended = true, g.suspended_racecode = g.series.label;
        menu::record_championship_field(*f.rt, std::vector<menu::FieldEntry>(size_t(count), {"ka_01", 0, ""}));
        menu::RaceRequest request;
        request.race = "pr_tuning_0502", request.sequence = "championship", request.car = "ka_01";
        CHECK(menu::resumed_championship_field(*f.rt, request));
        CHECK(request.field_size == count && sim::ai::grid_for(events, request, 123).size() == size_t(count));
    }
    std::printf("  verified %d categorized race rounds against the running menu's event lists\n", checked);
    CHECK(f.clean());
}
