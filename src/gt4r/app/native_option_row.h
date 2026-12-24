#pragma once

#include "gt4r/menu/runtime.h"

namespace gt4r {

inline std::shared_ptr<menu::LiveWidget> native_option_row(
    const std::shared_ptr<menu::LiveWidget>& pane, const std::shared_ptr<menu::LiveWidget>& source,
    const std::shared_ptr<menu::LiveWidget>& item, const char* name, const char* title,
    const std::vector<std::string>& choices, const menu::LiveWidget* before) {
    using V = script::Value;
    auto row = source->copy();
    row->parent.reset();
    row->rename(name);
    row->set_property("visible", V::integer(1));
    row->child("label")->set_property("text", V::string(title));
    const auto control = row->child("OptionMenu"), list = control->child("popup")->child("vbox");
    const auto children = list->children;
    for (const auto& child : children)
        if (child->is_composite()) list->remove(child);
    for (size_t i = 0; i < choices.size(); ++i) {
        auto choice = item->copy();
        choice->parent.reset();
        choice->rename("Choice" + std::to_string(i));
        choice->child("label")->set_property("text", V::string(choices[i]));
        list->append(choice);
    }
    // The cloned row's change handler belongs to the original setting.
    control->define("onValueChanged", script::Vm::native("HostOption.changed", [](script::Vm&, const V&, script::Args) { return V{}; }));
    control->set_property("is_popuped", V::integer(0));
    control->set_state(menu::kInsensitive, false);
    control->set("index", V::integer(0));
    pane->append(row, before);
    return control;
}

} // namespace gt4r
