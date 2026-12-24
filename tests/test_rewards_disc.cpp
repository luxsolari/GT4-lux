#include "menu_run_flow.h"
#include "gt4r/menu/game_internal.h"
#include "gt4r/menu/game_bspec.h"
#include "gt4r/race/rewards.h"

namespace {

std::array<s64, 6> prizes_of(ByteSpan row) {
    std::array<s64, 6> values{};
    for (size_t i = 0; i < 6 && row.size() >= 0x2C; ++i)
        values[i] = s64(row[0x20 + 2 * i] | row[0x21 + 2 * i] << 8) * 100;
    return values;
}

menu::RaceResult field_result(const std::string& code, int count, int place) {
    menu::RaceResult r;
    r.race = code, r.course = "tsukuba", r.finished = true, r.place = place, r.score = place == 0 ? 139 : 0;
    r.time_ms = 123000, r.best_lap_ms = 60000;
    for (int i = 0, other = 1; i < count; ++i)
        r.order.push_back({i == place ? 0 : other++, "ka_01", 0, true, u32(120000 + i * 1000)});
    return r;
}

menu::RaceResult result32(const std::string& code, int place) { return field_result(code, 32, place); }

}

TEST(field_rewards_prize_page_actual_place_disc) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    struct Finish { int count, place; const char* ordinal; };
    for (bool championship : {false, true})
    for (const Finish finish : {Finish{6, 0, "1st"}, {6, 5, "6th"}, {7, 6, "7th"}, {22, 12, "13th"},
                                {32, 10, "11th"}, {32, 11, "12th"}, {32, 20, "21st"}, {32, 21, "22nd"},
                                {32, 22, "23rd"}, {32, 30, "31st"}, {32, 31, "32nd"}}) {
        Flow f(*disc);
        f.rt->boot();
        auto& g = f.rt->game();
        auto& db = menu::natives_of(*f.rt)->db();
        menu::RaceRequest request;
        request.sequence = championship ? "championship" : "solo_event";
        request.race = championship ? "pr_tuning_0500" : "am_sunday_0001";
        request.course = "mini", request.car = "ka_01", request.laps = 2;
        g.race = request;
        menu::start_quick_work(*f.rt, request);
        Sequence q(f, request);
        q.fill(finish.count);
        g.during_quick_menu = true;
        auto result = field_result(championship ? "pr_tuning_0501" : request.race, finish.count, finish.place);
        result.course = request.course;
        if (championship) result.kind = menu::RaceResult::Kind::Championship, result.series = request.race;
        const auto row = db.row("RACE", result.race);
        const s64 expected = race::field_prize(prizes_of(row), finish.count, race::original_reward_field(row), finish.place);
        const s64 money = g.money, total = g.total_prize_money;
        CHECK(q.ran(result) == expected);
        CHECK(q.work().get("playerGridNumber") == finish.place);
        f.rt->start_project(q.project);
        f.rt->settle();
        CHECK(f.page() == "PrizeRoot");
        const auto page = f.rt->current_page();
        const auto info = page && page->child("Info") ? page->child("Info")->child("label") : nullptr;
        const std::string label = info ? info->data.text("text") : "";
        if (f.rt->region() == "us") CHECK(label.find(finish.ordinal) != std::string::npos);
        if (test::spec_ii(*disc)) CHECK(f.text_of("rank") == std::to_string(finish.place + 1));
        auto& vm = f.rt->vm();
        const auto work = vm.call(vm.lookup("main::menu::MQuickWork"), {});
        CHECK(vm.attribute(work, "playerGridNumber").i == finish.place);
        CHECK(page && vm.lookup(page->path() + "::prize_amount").i == expected);
        for (int i = 0; i < 8000 && f.page() == "PrizeRoot" && f.focus() != "OK"; ++i) f.rt->update();
        std::printf("  %s P%d/%d: %s; wallet +%lld; career +%lld\n", request.sequence.c_str(),
                    finish.place + 1, finish.count, label.c_str(),
                    static_cast<long long>(g.money - money), static_cast<long long>(g.total_prize_money - total));
        CHECK(f.focus() == "OK" && g.money == money + expected && g.total_prize_money == total + expected);
        f.frames(120);
        CHECK(f.page() == "PrizeRoot" && g.money == money + expected);
        f.press({menu::Key::Accept});
        CHECK(f.page() != "PrizeRoot" && g.money == money + expected);
        CHECK(vm.attribute(work, "playerGridNumber").i == std::min(finish.place, 5));
        CHECK(f.clean());
    }
}

TEST(field_rewards_native_results_disc) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    Flow f(*disc);
    f.rt->boot();
    auto& g = f.rt->game();
    auto& db = menu::natives_of(*f.rt)->db();
    menu::RaceRequest request;
    request.sequence = "solo_event", request.race = "am_sunday_0001", request.course = "tsukuba", request.car = "ka_01", request.laps = 2;
    g.race = request;
    menu::start_quick_work(*f.rt, request);
    Sequence q(f, request);
    q.fill(32);
    const ByteSpan row = db.row("RACE", request.race);
    CHECK(!row.empty());
    const auto prizes = prizes_of(row);
    for (int position : {0, 15, 16, 31}) {
        const s64 total = g.total_prize_money;
        const auto r = result32(request.race, position);
        const s64 expected = race::field_prize(prizes, 32, race::original_reward_field(row), position);
        CHECK(q.ran(r) == expected);
        CHECK(q.work().get("prize") == expected && g.total_prize_money == total + expected);
        CHECK(q.work().rows.size() == 32 && q.work().get("playerGridNumber") == position);
    }
    // Prospective prizes use the event's category field, not the preceding expanded race.
    g.during_quick_menu = false;
    auto& vm = f.rt->vm();
    const script::Value arg[] = {script::Value::string(request.race)};
    const auto event = vm.call(vm.lookup("main::menu::MRaceData"), arg);
    for (int p : {0, 5, 15, 31}) {
        const script::Value place[] = {script::Value::integer(p)};
        const int original = race::original_reward_field(row);
        const int field = db.db->event_field(request.race, original);
        CHECK(vm.call(vm.attribute(event, "getPrize"), place).i == race::field_prize(prizes, field, original, p));
    }
    // The actual native prize animation pays the enlarged winning prize into the wallet.
    q.fill(32);
    const s64 money = g.money;
    const s64 prize = q.ran(result32(request.race, 0));
    f.rt->start_project(q.project);
    f.rt->settle();
    CHECK(f.page() == "PrizeRoot");
    for (int i = 0; i < 8000 && f.page() == "PrizeRoot" && f.focus() != "OK"; ++i) f.rt->update();
    CHECK(g.money == money + prize && f.clean());
}

TEST(field_rewards_championship_and_bspec_disc) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    Flow f(*disc);
    f.rt->boot();
    auto& g = f.rt->game();
    auto& db = menu::natives_of(*f.rt)->db();
    menu::RaceRequest q;
    q.sequence = "championship", q.race = "pr_tuning_0500", q.course = "tsukuba", q.car = "ka_01", q.max_entry = 32;
    g.race = q;
    menu::start_quick_work(*f.rt, q);
    std::vector<menu::FieldEntry> entries(32, {"ka_01", 0, ""});
    menu::record_championship_field(*f.rt, entries);
    auto& work = menu::quick_work(g);
    work.rows.assign(32, {});
    auto r = result32("pr_tuning_0501", 15);
    r.kind = menu::RaceResult::Kind::Championship, r.series = q.race;
    g.bspec_book[2] = 500;
    r.bspec_start = g.bspec_book;
    auto record = menu::bspec::race_record(g.bspec_book, 2, nullptr);
    record[0] = 254, record[1] = 1;
    r.bspec_record = record, r.bspec_class = 2;
    const auto row = db.row("RACE", r.race);
    const double multiplier = race::field_reward_multiplier(32, race::original_reward_field(row));
    f.rt->race_finished(r);
    CHECK(g.series.entrants[0].points == 1);
    CHECK(g.series.entrants[1].points == 25 && work.rows[15].weight == 1 && work.rows[16].weight == 0 && work.rows[31].weight == 0);
    CHECK(g.bspec_book[2] == 500 + s64(std::llround(10 * multiplier)));
    CHECK(f.rt->points_for_place(15) == 1 && f.rt->points_for_place(16) == 0);
    // Race two: last place does not receive P16's points or P16's cash.
    r = result32("pr_tuning_0502", 31);
    r.kind = menu::RaceResult::Kind::Championship, r.series = q.race;
    const auto row2 = db.row("RACE", r.race);
    const s64 prize = f.rt->race_finished(r);
    CHECK(g.series.entrants[0].points == 1);
    CHECK(prize == race::field_prize(prizes_of(row2), 32, race::original_reward_field(row2), 31));
    CHECK(f.clean());
}
