#pragma once

#include "gt4r/menu/runtime.h"
#include "gt4r/menu/race_natives.h"
#include <algorithm>

namespace gt4r {

// Extend GT4's action row with the championship's qualifying artwork. The page's Start handler
// supplies its own license checks, sound and transition, then its command becomes Free Qualify.
class QualifyingButton {
public:
    void tidy(menu::Runtime& rt, bool allowed) {
        if (!rt.project() || rt.open_pages().empty()) return;
        const auto page = rt.open_pages().back();
        const auto buttons = page->child("Buttons");
        const auto start = buttons ? buttons->child("Start") : nullptr;
        if (!start || !page->child("Grid1")) return;
        auto qualify = buttons->child("FreeQualify");
        if (qualify && qualify != inserted_.lock()) return; // championship's own button
        using V = script::Value;
        if (!qualify) {
            if (!allowed) return;
            const auto activate = start->handler("onActivate");
            if (activate.kind != script::Kind::Function) return;
            if (!rt.project()->load_pack("projects/quick-championship", "ChampionshipRoot")) return;
            if (!rt.project()->image(page->name, "image/quick/quick_practice.png")) return;
            qualify = start->copy();
            qualify->parent.reset();
            qualify->rename("FreeQualify");
            const auto normal = qualify->child("Normal");
            if (!normal) return;
            normal->set_property("image_path", V::string("image/quick/quick_practice.png"));
            menu::Runtime* runtime = &rt;
            qualify->define("onActivate", script::Vm::native("FreeQualify.onActivate",
                [runtime, activate](script::Vm& vm, const V&, script::Args args) {
                    vm.then_call(activate, std::vector<V>(args.begin(), args.end()),
                        [runtime](script::Vm&, const V& result) {
                            auto& work = menu::quick_work(runtime->game());
                            if (work.command == "COMMAND_START") work.command = "COMMAND_FREE_QUALIFY";
                            return result;
                        });
                    return V{};
                }));
            const auto before = buttons->child("Replay") ? buttons->child("Replay") :
                                buttons->child("QuickTune") ? buttons->child("QuickTune") : buttons->child("Setting");
            buttons->append(qualify, before.get());
            auto& vm = rt.vm();
            const V names = vm.attribute(menu::widget_value(page), "icon_name_tbl");
            if (const auto* items = names.items()) {
                std::vector<V> list = *items;
                list.insert(list.begin() + std::min<size_t>(2, list.size()), V::string("FreeQualify"));
                if (auto member = vm.member(menu::widget_value(page), "icon_name_tbl")) member->set(vm, V::array(std::move(list)));
            }
            inserted_ = qualify;
            layout_key_.clear();
        }
        qualify->set_property("visible", V::integer(allowed));
        qualify->set_state(menu::kInsensitive, !allowed || start->insensitive());
        std::vector<std::shared_ptr<menu::LiveWidget>> visible;
        std::string layout_key;
        for (const auto& child : buttons->children)
            if (child->visible() && child->is_composite()) visible.push_back(child), layout_key += "/" + child->name;
        if (layout_key != layout_key_) {
            layout_key_ = std::move(layout_key);
            const auto geometry = start->data.rect("geometry");
            const float y = geometry ? geometry->y : 0;
            const float left = (640 - float(visible.size()) * 80) / 2 + 4;
            for (size_t i = 0; i < visible.size(); ++i) {
                visible[i]->set_property("x", V::number(left + float(i) * 80));
                visible[i]->set_property("y", V::number(y));
            }
        }
        if (rt.focused() == qualify.get()) {
            const auto tooltip = page->child("ToolTip");
            if (const auto tip = tooltip ? tooltip->child("tip") : nullptr)
                tip->set_property("value", V::string("Qualifying: set the starting grid by best lap times"));
        }
    }

private:
    std::weak_ptr<menu::LiveWidget> inserted_;
    std::string layout_key_;
};

} // namespace gt4r
