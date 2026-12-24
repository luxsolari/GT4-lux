#pragma once

#include "gt4r/formats/db/race_events.h"
#include "gt4r/menu/runtime.h"
#include "gt4r/menu/race_natives.h"
#include "gt4r/race/arcade_options.h"
#include "gt4r/race/consumption.h"
#include "gt4r/app/native_option_row.h"

#include <functional>
#include <tuple>

namespace gt4r {

// Extend Arcade's Driving Options with copies of its own controls. Their native popup/focus
// behavior stays in the menu runtime; only the new values and their labels belong to the host.
class ArcadeOptions {
    using V = script::Value;
    using W = std::shared_ptr<menu::LiveWidget>;

public:
    void tidy(menu::Runtime& rt, db::SpecDb& db, gt3r::IniDocument& config, const std::function<void()>& save) {
        menu::LiveWidget* page = rt.current_page();
        if (rt.is_prologue() || !rt.project() || rt.project()->name() != "arcade" ||
            !page || page->name != "SettingPopup") {
            active_.reset();
            return;
        }
        const W pane = page->child("Pane");
        if (!pane) return;
        const bool single = rt.vm().attribute(rt.vm().attribute(rt.project_value(), "GameRoot"), "current_game").as_string() == "SingleRace";
        if (!single) {
            for (const char* name : {"FieldSize", "Qualifying", "StartPosition", "TireWearRate", "FuelRate"})
                if (const W row = pane->child(name)) row->set_property("visible", V::integer(0));
            active_.reset();
            return;
        }
        const int capacity = race::field_capacity(db::RaceEvents(db, {}).course_cars(menu::chosen_course(rt)));
        if (active_.lock().get() != page) {
            if (!pane->child("FieldSize")) {
                const W source = pane->child("Laps") ? pane->child("Laps") : pane->child("Difficulty");
                const W options = pane->child("Assist"), hidden = page->child("hidden");
                const W item = hidden ? hidden->child("Item") : nullptr;
                if (!source || !source->child("slider") || !options || !item || !pane->child("Button")) return;
                copy_row(pane, source, "FieldSize", "Field size");
                make_options(pane, options, item, "TireWearRate", "Tire wear", {std::begin(race::Consumption::labels), std::end(race::Consumption::labels)});
                make_options(pane, options, item, "FuelRate", "Fuel consumption", {std::begin(race::Consumption::labels), std::end(race::Consumption::labels)});
                make_options(pane, options, item, "Qualifying", "Qualifying", {"Off", "On"});
                make_options(pane, options, item, "StartPosition", "Start position", {"Last", "Pole", "Random"});
            }
            for (const char* name : {"FieldSize", "Qualifying", "StartPosition", "TireWearRate", "FuelRate"})
                pane->child(name)->set_property("visible", V::integer(1));
            const race::ArcadeOptions options = race::ArcadeOptions::load(config);
            const W field = pane->child("FieldSize")->child("slider");
            field->set_property("bar_ready", V::integer(0));
            field->set_property("range", V::array({V::integer(1), V::integer(capacity)}));
            field->set("index", V::integer(std::min(options.field_size, capacity)));
            field->set_state(menu::kInsensitive, capacity == 1);
            const std::weak_ptr<menu::LiveWidget> field_ref = field;
            field->define("onValueChanged", script::Vm::native("Arcade.FieldSize",
                [&config, save, field_ref](script::Vm&, const V&, script::Args) {
                    if (const auto w = field_ref.lock()) {
                        slider_label(w);
                        config.set("arcade", "field_size", std::to_string(w->index()));
                        save();
                    }
                    return V{};
                }));
            slider_label(field);
            const W popup = field->child("popup");
            if (popup) {
                if (const W min = popup->child("min")) min->set_property("text", V::string("1"));
                if (const W max = popup->child("max")) max->set_property("text", V::string(std::to_string(capacity)));
            }
            bind_option(pane->child("Qualifying")->child("OptionMenu"), config, save, "qualifying", {"off", "on"});
            bind_option(pane->child("StartPosition")->child("OptionMenu"), config, save, "place", {"last", "pole", "random"});
            const race::Consumption consumption = race::Consumption::load(config, "arcade");
            for (const auto& [name, key, rate] : {std::tuple{"TireWearRate", "tire_wear_rate", consumption.tires},
                                                 std::tuple{"FuelRate", "fuel_consumption_rate", consumption.fuel}}) {
                const W control = pane->child(name)->child("OptionMenu");
                bind_option(control, config, save, key, {std::begin(race::Consumption::values), std::end(race::Consumption::values)});
                control->set("index", V::integer(race::Consumption::index(rate)));
            }
            active_ = page->self();
        }
        const race::ArcadeOptions options = race::ArcadeOptions::load(config);
        const bool alone = pane->child("FieldSize")->child("slider")->index() == 1;
        const W qualify = pane->child("Qualifying")->child("OptionMenu");
        const W place = pane->child("StartPosition")->child("OptionMenu");
        qualify->set_state(menu::kInsensitive, alone);
        place->set_state(menu::kInsensitive, alone || options.qualifying);
        // Do not reset a dropdown's tentative selection while it is open (Cancel restores it).
        if (!qualify->data.number("is_popuped")) qualify->set("index", V::integer(!alone && options.qualifying ? 1 : 0));
        if (!place->data.number("is_popuped")) {
            const int index = alone ? 1 : options.place < 0 ? 2 : options.place;
            const W list = place->child("popup")->child("vbox");
            const char* labels[] = {"Last", "Pole", "Random"};
            for (int i = 0; i < 3; ++i)
                list->child("Choice" + std::to_string(i))->child("label")->set_property("text",
                    V::string(!alone && options.qualifying && i == index ? "By qualifying" : labels[i]));
            place->set("index", V::integer(index));
        }
        // The optional open-roof row can make this eleven rows tall. Keep the whole popup above
        // the car's information line, using the height the native VBox packing calculated.
        if (const auto bounds = pane->data.rect("geometry"))
            pane->set_property("y", V::number(std::max(12.0f, (440.0f - bounds->h) / 2)));
    }

private:
    static W copy_row(const W& pane, const W& source, const char* name, const char* title) {
        W row = source->copy();
        row->parent.reset();
        row->rename(name);
        row->set_property("visible", V::integer(1));
        row->child("label")->set_property("text", V::string(title));
        pane->append(row, pane->child("Button").get());
        return row;
    }

    static void make_options(const W& pane, const W& source, const W& item, const char* name, const char* title,
                             const std::vector<std::string>& choices) {
        native_option_row(pane, source, item, name, title, choices, pane->child("Button").get());
    }

    static void bind_option(const W& control, gt3r::IniDocument& config, const std::function<void()>& save,
                            const std::string& key, const std::vector<std::string>& values) {
        const std::weak_ptr<menu::LiveWidget> control_ref = control;
        control->define("onValueChanged", script::Vm::native("Arcade." + key,
            [&config, save, key, values, control_ref](script::Vm&, const V&, script::Args) {
                const auto w = control_ref.lock();
                if (w && w->index() >= 0 && size_t(w->index()) < values.size()) {
                    config.set("arcade", key, values[size_t(w->index())]);
                    save();
                }
                return V{};
            }));
    }

    static void slider_label(const W& slider) {
        const V text = V::string(std::to_string(slider->index()));
        if (const W label = slider->child("label")) label->set_property("text", text);
        const W popup = slider->child("popup"), pinch = popup ? popup->child("pinch") : nullptr;
        if (const W value = pinch ? pinch->child("value") : nullptr) value->set_property("text", text);
    }

    std::weak_ptr<menu::LiveWidget> active_;
};

} // namespace gt4r
