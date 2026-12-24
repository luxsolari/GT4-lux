#include "menu_run_flow.h"
#include "gt4r/app/arcade_options.h"
#include "gt4r/menu/game_internal.h"
#include "gt4r/menu/pointer.h"

#include <set>

TEST(arcade_grid_options) {
    gt3r::IniDocument config = gt3r::IniDocument::parse("[races]\nfield_size = 32\n");
    auto options = race::ArcadeOptions::load(config);
    CHECK(options.field_size == 6); // the GT Mode default does not choose Arcade's field
    config.set("arcade", "field_size", "26");
    for (const char* position : {"last", "pole", "random"}) {
        config.set("arcade", "place", position);
        for (bool qualifying : {false, true}) {
            config.set("arcade", "qualifying", qualifying ? "on" : "off");
            options = race::ArcadeOptions::load(gt3r::IniDocument::parse(config.serialize()));
            CHECK(options.field_size == 26 && options.qualifying == qualifying);
            for (int count : {1, 2, 6, 26, 32}) {
                std::set<int> starts;
                for (unsigned draw = 0; draw < unsigned(count); ++draw) {
                    const auto grid = options.grid(count, draw);
                    CHECK(int(grid.size()) == count && int(std::set<int>(grid.begin(), grid.end()).size()) == count);
                    CHECK(*std::min_element(grid.begin(), grid.end()) == 0 && *std::max_element(grid.begin(), grid.end()) == count - 1);
                    if (qualifying || options.place == 0) CHECK(grid[0] == count - 1);
                    else if (options.place == 1) CHECK(grid[0] == 0);
                    starts.insert(grid[0]);
                }
                if (!qualifying && options.place < 0) CHECK(int(starts.size()) == count);
            }
        }
    }
    CHECK(config.get("races", "field_size").value_or("") == "32");
}

TEST(arcade_driving_options_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    bool ran = false;
    for (const auto& disc : test::discs()) {
        if (disc->info().game != Game::GT4) continue;
        Flow f(*disc);
        CHECK(f.boot_to_title(true));
        if (f.page() != "TopRoot") continue;
        ran = true;
        using K = menu::Key;
        f.press({K::Accept, K::Accept, K::Accept, K::Right, K::Accept});
        if (f.page() == "CourseRoot") f.press({K::Accept});
        CHECK(f.page() == "MakerRoot");
        f.press({K::Accept, K::Accept, K::Right, K::Accept, K::Accept});
        CHECK(f.page() == "SettingPopup");
        if (f.page() != "SettingPopup") continue;
        gt3r::IniDocument config = gt3r::IniDocument::parse("[races]\nfield_size = 12\n");
        ArcadeOptions options;
        int saved = 0;
        auto tidy = [&] { options.tidy(*f.rt, *menu::natives_of(*f.rt)->db().db, config, [&] { ++saved; }); };
        tidy();
        for (int i = 0; i < 30; ++i) f.rt->update(), tidy();
        const auto page = f.rt->current_page()->self(), pane = page->child("Pane");
        const auto field_row = pane->child("FieldSize");
        CHECK(field_row);
        if (!field_row) continue;
        const auto field = field_row->child("slider");
        const auto qualify = pane->child("Qualifying")->child("OptionMenu");
        const auto place = pane->child("StartPosition")->child("OptionMenu");
        CHECK(field->index() == 6 && field->data.number("max") == 32);
        const int laps = f.rt->game().option_int("race_laps");
        // Navigate the native controls from OK, including the slider's open/move/accept.
        f.press({K::Up});
        CHECK(f.rt->focused() == place.get());
        f.press({K::Up, K::Up, K::Up, K::Up});
        CHECK(f.rt->focused() == field.get());
        f.press({K::Accept});
        for (int i = 0; i < 26; ++i) f.press({K::Right});
        f.press({K::Accept});
        tidy();
        CHECK(field->index() == 32 && race::ArcadeOptions::load(config).field_size == 32);
        CHECK(f.rt->game().option_int("race_laps") == laps);
        f.press({K::Down, K::Down, K::Down, K::Accept, K::Down, K::Accept});
        tidy();
        CHECK(race::ArcadeOptions::load(config).qualifying);
        CHECK(place->insensitive() &&
              place->child("popup")->child("vbox")->child("Choice0")->child("label")->data.text("text") == "By qualifying");
        f.press({K::Down});
        CHECK(f.focus() == "OK"); // disabled position is skipped by the native focus search
        f.press({K::Up, K::Accept, K::Up, K::Accept});
        tidy();
        CHECK(!race::ArcadeOptions::load(config).qualifying && !place->insensitive());
        // A pointer reaches the same dropdown; cancelling a tentative choice keeps Last.
        const auto box = place->screen_rect();
        const std::vector<menu::DrawnBox> drawn{{place.get(), box, place}};
        CHECK(menu::pointer_tap(*f.rt, drawn, box.x + box.w / 2, box.y + box.h / 2));
        f.rt->settle();
        CHECK(f.rt->focused() == place.get());
        f.press({K::Accept, K::Down, K::Down, K::Cancel});
        tidy();
        CHECK(race::ArcadeOptions::load(config).place == 0);
        f.press({K::Accept, K::Down, K::Down, K::Down, K::Accept}); // only three choices; Random is the last
        tidy();
        CHECK(race::ArcadeOptions::load(config).place == -1);
        CHECK(saved > 0 && config.get("races", "field_size").value_or("") == "12");
        // Cancel/reopen retains the choices without duplicating any rows.
        const size_t rows = pane->children.size();
        f.press({K::Cancel});
        tidy();
        f.press({K::Accept});
        tidy();
        for (int i = 0; i < 30; ++i) f.rt->update(), tidy();
        CHECK(f.page() == "SettingPopup" && pane->children.size() == rows);
        CHECK(field->index() == 32 && place->index() == 2);
        const auto bounds = pane->screen_rect();
        std::printf("  Driving Options bounds: %.1f, %.1f, %.1f, %.1f\n", bounds.x, bounds.y, bounds.w, bounds.h);
        CHECK(bounds.y >= 0 && bounds.y + bounds.h <= 480);
        f.rt->set_focus(*page, field);
        f.press({K::Accept});
        for (int i = 0; i < 31; ++i) f.press({K::Left});
        f.press({K::Accept});
        tidy();
        CHECK(field->index() == 1 && qualify->insensitive() && place->insensitive() && place->index() == 1);
        f.press({K::Accept});
        for (int i = 0; i < 31; ++i) f.press({K::Right});
        f.press({K::Accept});
        tidy();
        CHECK(field->index() == 32 && !qualify->insensitive() && !place->insensitive() && place->index() == 2);
        const auto wear = pane->child("TireWearRate")->child("OptionMenu");
        const auto fuel = pane->child("FuelRate")->child("OptionMenu");
        f.rt->set_focus(*page, wear);
        f.press({K::Accept, K::Down, K::Down, K::Down, K::Down, K::Down, K::Accept});
        f.rt->set_focus(*page, fuel);
        f.press({K::Accept, K::Down, K::Accept});
        const auto consumption = race::Consumption::load(config, "arcade");
        CHECK(consumption.tires == 6 && consumption.fuel == 0);
        // This popup is shared with time trial, split screen and LAN; these rows are single-race only.
        auto& vm = f.rt->vm();
        const auto mode = vm.member(vm.attribute(f.rt->project_value(), "GameRoot"), "current_game");
        for (const char* name : {"TimeTrial", "SplitBattle", "LANBattle"}) {
            mode->set(vm, script::Value::string(name));
            tidy();
            CHECK(!field_row->visible() && !pane->child("Qualifying")->visible() && !pane->child("StartPosition")->visible() &&
                  !pane->child("TireWearRate")->visible() && !pane->child("FuelRate")->visible());
        }
        mode->set(vm, script::Value::string("SingleRace"));
        tidy();
        CHECK(field_row->visible() && field->index() == 32 && place->index() == 2);
        CHECK(f.focus_on("OK"));
        f.press({K::Accept});
        CHECK(f.rt->finished() && f.clean());
    }
    if (!ran) SKIP("no GT4 disc");
}
