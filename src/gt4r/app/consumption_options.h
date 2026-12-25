#pragma once

#include "gt4r/app/native_option_row.h"
#include "gt4r/race/consumption.h"

#include <functional>

namespace gt4r {

// Native Options -> Race (GT) and Arcade. These pages have Cancel/OK, so commit only on OK.
class ConsumptionOptions {
public:
    void tidy(menu::Runtime& rt, gt3r::IniDocument& config, const std::function<void()>& save, bool online = false) {
        using V = script::Value;
        const auto page = rt.current_page();
        if (online || rt.is_prologue() || !rt.project() || rt.project()->name() != "option" ||
            !page || (page->name != "RaceRoot" && page->name != "ArcadeRoot")) {
            active_.reset();
            return;
        }
        const auto pane = page->child("Pane");
        if (!pane) return;
        const std::string section = page->name == "ArcadeRoot" ? "arcade" : "races";
        if (active_.lock().get() != page) {
            if (!pane->child("TireWearRate")) {
                const auto source = pane->child("Transmission") ? pane->child("Transmission") : pane->child("TireDamage");
                const auto buttons = pane->child("Buttons");
                if (!source || !source->child("OptionMenu") || !buttons || !buttons->child("OK")) return;
                const auto list = source->child("OptionMenu")->child("popup")->child("vbox");
                std::shared_ptr<menu::LiveWidget> item;
                for (const auto& c : list->children) if (c->is_composite()) { item = c; break; }
                if (!item) return;
                const std::vector<std::string> labels(std::begin(race::Consumption::labels), std::end(race::Consumption::labels));
                native_option_row(pane, source, item, "TireWearRate", "Tire wear", labels, buttons.get());
                native_option_row(pane, source, item, "FuelRate", "Fuel consumption", labels, buttons.get());
                // The old Arcade tire-damage row is superseded by the rate row; hide it where the page has one.
                if (const auto legacy = pane->child("TireDamage")) legacy->set_property("visible", V::integer(0));
                const auto ok = buttons->child("OK");
                const V accept = ok->handler("onActivate");
                const std::weak_ptr<menu::LiveWidget> weak = pane;
                ok->define("onActivate", script::Vm::native("ConsumptionOptions.OK",
                    [weak, &config, save, section, accept](script::Vm& vm, const V&, script::Args args) {
                        if (const auto p = weak.lock()) {
                            config.set(section, "tire_wear_rate", race::Consumption::values[std::clamp(p->child("TireWearRate")->child("OptionMenu")->index(), 0, 7)]);
                            config.set(section, "fuel_consumption_rate", race::Consumption::values[std::clamp(p->child("FuelRate")->child("OptionMenu")->index(), 0, 7)]);
                            save();
                        }
                        vm.then_call(accept, std::vector<V>(args.begin(), args.end()), [](script::Vm&, const V& result) { return result; });
                        return V{};
                    }));
            }
            const auto values = race::Consumption::load(config, section.c_str());
            pane->child("TireWearRate")->child("OptionMenu")->set("index", V::integer(race::Consumption::index(values.tires)));
            pane->child("FuelRate")->child("OptionMenu")->set("index", V::integer(race::Consumption::index(values.fuel)));
            active_ = page->self();
        }
        if (const auto bounds = pane->data.rect("geometry"))
            pane->set_property("y", V::number(std::max(12.0f, (430.0f - bounds->h) / 2)));
        const auto focus = rt.focused();
        if (focus && focus->parent_widget() &&
            (focus->parent_widget()->name == "TireWearRate" || focus->parent_widget()->name == "FuelRate")) {
            const auto tooltip = page->child("ToolTip");
            if (const auto tip = tooltip ? tooltip->child("tip") : nullptr)
                tip->set_property("value", V::string(
                    "Tire wear and fuel consumption. Original keeps the race's rules; Off disables a rate; a positive rate enables or scales it for the next race."));
        }
    }

private:
    std::weak_ptr<menu::LiveWidget> active_;
};

} // namespace gt4r
