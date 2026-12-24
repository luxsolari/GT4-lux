#include "menu_run_flow.h"
#include "gt4r/app/qualifying_button.h"
#include "gt4r/menu/pointer.h"

TEST(native_qualifying_button_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    bool ran = false;
    for (const auto& disc : test::discs()) {
        if (disc->info().game != Game::GT4) continue;
        ran = true;
        for (const char* sequence : {"single_race", "solo_event"})
        for (bool qualifying : {false, true}) {
            Flow f(*disc);
            f.rt->boot();
            menu::hold_every_license(*f.rt);
            menu::RaceRequest q;
            q.sequence = sequence, q.course = "tsukuba", q.car = "ka_01";
            q.race = q.sequence == "single_race" ? "sample_entry_6" : "am_sunday_0001";
            q.laps = 3, q.max_entry = 6;
            f.rt->game().race = q;
            menu::start_quick_work(*f.rt, q);
            auto& work = menu::quick_work(f.rt->game());
            work.rows.assign(6, {});
            for (auto& row : work.rows) row.car = "ka_01";
            work.set("numberOfEntries", 6), work.set("playerGridNumber", 5);
            QualifyingButton button;
            f.rt->start_project(menu::quick_project(sequence));
            for (int i = 0; i < 240; ++i) f.rt->update(), button.tidy(*f.rt, true);
            CHECK(!f.rt->open_pages().empty());
            if (f.rt->open_pages().empty()) continue;
            const auto page = f.rt->open_pages().back();
            const auto buttons = page->child("Buttons");
            const auto qualify = buttons ? buttons->child("FreeQualify") : nullptr;
            CHECK(qualify && qualify->can_focus());
            if (!qualify) continue;
            CHECK(!f.rt->finished() && work.command == "COMMAND_NOTHING");
            CHECK(qualify->child("Normal")->data.text("image_path") == "image/quick/quick_practice.png");
            const auto chosen = qualifying ? qualify : buttons->child("Start");
            CHECK(chosen && chosen->can_focus());
            if (!chosen) continue;
            const auto box = chosen->screen_rect();
            CHECK(box.x >= 0 && box.x + box.w <= 640);
            const std::vector<menu::DrawnBox> drawn{{chosen.get(), box, chosen}};
            const float x = box.x + box.w / 2, y = box.y + box.h / 2;
            CHECK(menu::pointer_tap(*f.rt, drawn, x, y)); // focus
            for (int i = 0; i < 15; ++i) f.rt->update(), button.tidy(*f.rt, true);
            CHECK(f.rt->focused() == chosen.get());
            CHECK(menu::pointer_tap(*f.rt, drawn, x, y)); // activate through the original handler
            for (int i = 0; i < 300 && !f.rt->finished(); ++i) f.rt->update();
            CHECK(f.rt->finished());
            CHECK(work.command == (qualifying ? "COMMAND_FREE_QUALIFY" : "COMMAND_START"));
        }
    }
    if (!ran) SKIP("no GT4 disc");
}
