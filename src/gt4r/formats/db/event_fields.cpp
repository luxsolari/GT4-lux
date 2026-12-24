#include "gt4r/formats/db/event_fields.h"
#include "gt4r/script/adc.h"

#include <algorithm>

namespace gt4r::db {

namespace {

std::string_view stem(std::string_view label) {
    if (label.size() < 6 || label[label.size() - 5] != '_') return {};
    for (char c : label.substr(label.size() - 4))
        if (c < '0' || c > '9') return {};
    return label.substr(0, label.size() - 5);
}

EventCategory hall(std::string_view name) {
    if (name == "BeginnerHall") return EventCategory::Beginner;
    if (name == "ProfessionalHall") return EventCategory::Professional;
    if (name == "ExtremeHall") return EventCategory::Extreme;
    if (name == "EnduranceHall") return EventCategory::Endurance;
    if (name == "RaceJapanese" || name == "RaceAmerican" || name == "RaceEuropean") return EventCategory::National;
    if (name.starts_with("Race_")) return EventCategory::OneMake;
    return EventCategory::Other;
}

} // namespace

int category_field(EventCategory category, int license, int corner) {
    license = std::clamp(license, 0, 5);
    switch (category) {
    case EventCategory::Beginner: return 8 + std::max(std::min(license, 2), corner >= 95 ? 2 : corner >= 90 ? 1 : 0);
    case EventCategory::Professional: return 16;
    case EventCategory::Extreme: return 24;
    case EventCategory::Endurance: return 32;
    case EventCategory::National: return std::min(20, 10 + 2 * license + (corner >= 100 ? 2 : corner > 95 ? 1 : 0));
    case EventCategory::OneMake: return 10;
    default: return 0;
    }
}

EventFields EventFields::read(ByteSpan adc, const Table& races, const Labels& labels) {
    const auto script = script::Script::parse(adc);
    EventFields out;
    std::vector<std::string> scopes;
    bool list = false, heading = false;
    EventCategory category = EventCategory::Other;
    // As DealerLists does, inspect literal top-level data without executing any menu code.
    // Event lists are [hall name, EventInfo(race code), ...]; nested function bodies are not data.
    for (const auto& in : script.code.instructions) {
        using script::Op;
        if (in.op == Op::ModuleDefine) scopes.push_back(in.symbols.empty() ? std::string() : in.symbols.back()), list = false;
        else if (in.op == Op::ClassDefine) scopes.push_back(in.text), list = false;
        else if (in.op == Op::SetState && in.value == 0) {
            if (!scopes.empty()) scopes.pop_back();
            list = false;
        } else if (in.op == Op::StaticDefine) {
            list = !scopes.empty() && scopes.back() == "EventData" && in.text.ends_with("Events") && in.text != "AllEvents";
            heading = list, category = EventCategory::Other;
        } else if (in.op == Op::Assign) list = false;
        else if (list && in.op == Op::StringConst) {
            if (heading) category = hall(in.text), heading = false;
            else if (const auto key = stem(in.text); category != EventCategory::Other && !key.empty())
                out.rules_[std::string(key)].category = category;
        }
    }
    for (const auto& [label, id] : labels.entries) {
        auto it = out.rules_.find(stem(label));
        if (it == out.rules_.end() || label.ends_with("00")) continue; // series headers may contain placeholder pace values
        const auto row = races.row(id);
        if (row.size() <= 0x5A) continue;
        auto& rule = it->second;
        rule.license = std::max(rule.license, int(row[0x45]));
        for (size_t i = 0x57; i <= 0x5A; ++i)
            rule.corner = std::max(rule.corner, row[i] ? int(row[i]) : 100);
    }
    return out;
}

int EventFields::field(std::string_view label, int original) const {
    const auto it = rules_.find(stem(label));
    if (it == rules_.end()) return original;
    const auto& r = it->second;
    return category_field(r.category, r.license, r.corner);
}

EventCategory EventFields::category(std::string_view label) const {
    const auto it = rules_.find(stem(label));
    return it == rules_.end() ? EventCategory::Other : it->second.category;
}

} // namespace gt4r::db
