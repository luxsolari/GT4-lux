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

menu::RaceResult result32(const std::string& code, int place) {
    menu::RaceResult r;
    r.race = code, r.course = "tsukuba", r.finished = true, r.place = place, r.score = place == 0 ? 139 : 0;
    r.time_ms = 123000, r.best_lap_ms = 60000;
    for (int i = 0, other = 1; i < 32; ++i)
        r.order.push_back({i == place ? 0 : other++, "ka_01", 0, true, u32(120000 + i * 1000)});
    return r;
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
    // Prospective event prizes reflect the configured field, even before the race has been created.
    g.during_quick_menu = false, g.default_race_field_size = 32;
    auto& vm = f.rt->vm();
    const script::Value arg[] = {script::Value::string(request.race)};
    const auto event = vm.call(vm.lookup("main::menu::MRaceData"), arg);
    for (int p : {0, 15, 31}) {
        const script::Value place[] = {script::Value::integer(p)};
        CHECK(vm.call(vm.attribute(event, "getPrize"), place).i == race::field_prize(prizes, 32, race::original_reward_field(row), p));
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
