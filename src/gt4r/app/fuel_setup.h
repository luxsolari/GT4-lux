#pragma once

// The start fuel in the car's settings (docs/specs/fuel.md): ours, a "Fuel" row under Weight Balance with a dialog of its
// own, both copies of the game's widgets (the Weight Balance row and its dialog), so that they look and behave as the
// rest. The litres are kept per car in the configuration ([start_fuel], by the car's label; 0 or nothing: full).

#include "gt4r/app/app.h"
#include "gt4r/menu/game.h"
#include "gt4r/menu/runtime.h"
#include "gt4r/race/fuel_tanks.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace gt4r {

class FuelSetup {
    using V = script::Value;
    using W = std::shared_ptr<menu::LiveWidget>;

public:
    static constexpr const char* kSection = "start_fuel";

    // The litres chosen for a car (0: full).
    static int saved(const gt3r::IniDocument& config, const std::string& car) {
        return std::clamp(std::atoi(config.get(kSection, car).value_or("0").c_str()), 0, 255);
    }

    // Each picture the menus show: `slot` is the garage car they set up.
    void tidy(App& app, menu::Runtime& rt, int slot) {
        menu::LiveWidget* page = rt.current_page();
        if (rt.is_prologue() || !rt.project() || rt.project()->name() != "setting" || !page) return;
        if (const W dialog = dialog_.lock()) {
            if (page == dialog.get()) {
                if (std::exchange(fresh_, false)) fill(*dialog);
                show(*dialog);
                if (const int answer = std::exchange(answer_, 0)) {
                    if (answer > 0) save(app, litres_ == tank_ ? 0 : litres_);
                    rt.close_page(dialog);
                    dialog_.reset();
                }
                return;
            }
            dialog_.reset();
        }
        if (page->name != "SettingRoot") return;
        const W column = find(page->self(), {"ScrollWindow", "clip", "space", "VBox3"});
        const W ballast = column ? column->child("Ballast") : nullptr;
        if (!ballast) return;
        if (!column->child("Fuel")) add_row(*column, *ballast);
        const menu::GameState& g = rt.game();
        const bool garage = slot >= 0 && size_t(slot) < g.garage.size() && g.garage[size_t(slot)].used;
        if (const W row = column->child("Fuel")) row->set_property("visible", V::integer(garage)); // (a garage car's alone)
        if (std::exchange(open_, false) && garage) open(app, rt, slot);
    }

private:
    static W find(W w, std::initializer_list<const char*> path) {
        for (const char* name : path)
            if (w) w = w->child(name);
        return w;
    }
    static void text(const W& w, const std::string& s) {
        if (w) w->set_property("text", V::string(s));
    }
    // The line under the page while the widget has the cursor.
    static void help(const W& w, const std::string& s) {
        if (w) w->set_property("tooltip_key", V::string({})), w->set_property("tooltip_text", V::string(s));
    }
    // A function of ours in a script's place; `stop`: no parent hears of the event.
    static void on(const W& w, const char* name, std::function<void()> call) {
        if (!w) return;
        w->define(name, script::Vm::native("HostFuel", [call = std::move(call)](script::Vm&, const V&, script::Args) {
            if (call) call();
            return V::integer(1);
        }));
    }

    void add_row(menu::LiveWidget& column, const menu::LiveWidget& ballast) {
        const W row = ballast.copy();
        row->parent.reset();
        row->rename("Fuel");
        column.append(row);
        draw_cell(*row);
        // (the settings page places its rows itself: ours goes one row under Weight Balance)
        if (const auto r = ballast.data.rect("geometry")) row->set_property("y", V::number(r->y + r->h));
        text(row->child("label"), "Fuel");
        const W wrench = row->child("Wrench");
        on(wrench, "onActivate", [this] { open_ = true; });
        help(wrench, "The fuel the car starts a race with.");
    }

    // A flat rectangle of the row's, under its own widgets; `rgb`: one colour, or the four corners'.
    static void block(menu::LiveWidget& row, const menu::LiveWidget* before, float x, float y, float w, float h,
                      std::initializer_list<u32> rgb) {
        const W face = std::make_shared<menu::LiveWidget>();
        face->data.type = "ColorFace", face->runtime = row.runtime;
        const auto number = [](auto v) { return std::to_string(int(v)); };
        menu::Property geometry;
        geometry.name = "geometry", geometry.type = "rectangle", geometry.values = {number(x), number(y), number(w), number(h)};
        menu::Property color;
        color.name = "color", color.is_list = true;
        for (const u32 c : rgb) {
            menu::Property one;
            one.type = "RGBA", one.values = {number(c >> 16 & 255), number(c >> 8 & 255), number(c & 255), "255"};
            color.items.push_back(std::move(one));
        }
        face->data.properties = {std::move(geometry), std::move(color)};
        row.append(face, before);
    }

    // The column's icons and grey band are one picture that ends at Weight Balance: our row draws its own cell of them,
    // with a pump for its icon.
    static void draw_cell(menu::LiveWidget& row) {
        const W first = row.child("label");
        const menu::LiveWidget* before = first.get();
        block(row, before, 0, 0, 47, 47, {0x1a1a1b, 0x1a1a1b, 0x040404, 0x040404});
        block(row, before, 47, 0, 216, 47, {0x78787c, 0x464646, 0x717174, 0x444444});
        constexpr u32 ink = 0xd8d8dc, hole = 0x101010;
        block(row, before, 13, 11, 16, 26, {ink});  // the pump
        block(row, before, 16, 14, 10, 8, {hole});  // its window
        block(row, before, 11, 37, 20, 3, {ink});   // its foot
        block(row, before, 29, 30, 6, 3, {ink});    // the hose
        block(row, before, 33, 18, 3, 15, {ink});
        block(row, before, 30, 14, 6, 5, {ink});    // the nozzle
    }

    void open(App& app, menu::Runtime& rt, int slot) {
        const menu::GameState& g = rt.game();
        const std::string car = g.garage[size_t(slot)].car;
        if (car != car_) {
            if (!app.db()) return;
            car_ = car, tank_ = race::fuel_tank_for(*app.db(), car, &estimated_);
        }
        const menu::LiveWidget* project = rt.current_page()->project();
        const W source = project ? project->child("BallastRoot") : nullptr;
        if (!source || tank_ <= 0) return;
        const W dialog = source->copy();
        // (its name kept: a page's pictures are found by it)
        const W pane = dialog->child("Pane");
        if (!pane || !pane->child("Weight") || !pane->child("Position") || !pane->child("Buttons")) return;
        for (const char* name : {"onInitialize", "onFinalize"}) on(dialog, name, {});
        on(dialog, "onCancel", [this] { answer_ = -1; });
        on(pane->child("Buttons")->child("Cancel"), "onActivate", [this] { answer_ = -1; });
        on(pane->child("Buttons")->child("OK"), "onActivate", [this] { answer_ = 1; });
        text(find(pane, {"Title", "title"}), "Fuel");
        text(find(pane, {"Weight", "Name", "label"}), estimated_ ? "Start fuel (tank estimated)" : "Start fuel");
        text(find(pane, {"Position", "Name", "label"}), "Weight with fuel");

        const int chosen = saved(app.config(), car);
        litres_ = chosen > 0 ? std::min(chosen, tank_) : tank_;
        kg_ = menu::garage_car_weight(rt, slot);
        const W slider = find(pane, {"Weight", "slider"});
        if (!slider) return;
        on(slider, "onValueChanged", {});
        on(slider, "onStepChanged", {});
        help(slider, "The litres the car starts a race with. A lighter car is quicker, and stops sooner for fuel.");
        text(find(slider, {"popup", "min"}), "1 L");
        text(find(slider, {"popup", "max"}), std::to_string(tank_) + " L");
        const W total = find(pane, {"Position", "slider"});
        if (total) {
            total->set_state(menu::kInsensitive, true);
            help(total, "The car's weight with this fuel in the tank.");
            on(total, "onStepChanged", {});
            on(total, "onValueChanged", {});
        }
        dialog_ = dialog, answer_ = 0, fresh_ = true;
        rt.open_page(dialog, false);
    }

    // The slider's range and value, once the page is open.
    void fill(const menu::LiveWidget& dialog) const {
        const W slider = find(dialog.child("Pane"), {"Weight", "slider"});
        if (!slider) return;
        // (a bar as the game's own sets one up, its ends the tank's: menu/widget_classes.cpp bar_init)
        for (const auto& [name, v] : {std::pair{"bar_ready", 1}, std::pair{"horizontal", 1}, std::pair{"step", 1},
                                      std::pair{"min", 1}, std::pair{"max", tank_}, std::pair{"display_min", 1},
                                      std::pair{"display_max", tank_}, std::pair{"value", litres_},
                                      std::pair{"current_value", litres_}, std::pair{"repeat_start", litres_}})
            slider->set_property(name, V::number(float(v)));
        if (const W popup = slider->child("popup")) popup->set_property("visible", V::integer(0));
    }

    void show(const menu::LiveWidget& dialog) {
        const W pane = dialog.child("Pane");
        const W slider = find(pane, {"Weight", "slider"}), total = find(pane, {"Position", "slider"});
        if (!slider) return;
        litres_ = std::clamp(int(std::lround(slider->data.number("value"))), 1, std::max(tank_, 1));
        const std::string litres = std::to_string(litres_) + " L";
        const int fuel = int(std::lround(float(litres_) * 0.74f)); // (the sim's kilograms a litre)
        const std::string all = std::to_string(kg_ + fuel) + " kg";
        text(slider->child("label"), litres);
        text(find(slider, {"popup", "pinch", "value"}), litres);
        if (total) text(total->child("label"), all);
    }

    void save(App& app, int litres) const {
        app.config().set(kSection, car_, std::to_string(litres));
        app.save_config();
    }

    std::weak_ptr<menu::LiveWidget> dialog_;
    std::string car_;
    bool open_ = false, fresh_ = false, estimated_ = false;
    int answer_ = 0; // the dialog's: 1 OK, -1 Cancel
    int tank_ = 0, litres_ = 0, kg_ = 0;
};

} // namespace gt4r
