#pragma once

#include "base/config.h"
#include "gt4r/menu/game.h"

namespace gt4r::race {

// Half-units on the wire: -1 original rules, 0 off, 2 normal. No locale-dependent floats.
struct Consumption {
    int tires = -1, fuel = -1;
    static constexpr int rates[] = {-1, 0, 1, 2, 4, 6, 10, 20};
    static constexpr const char* values[] = {"original", "off", "0.5", "1", "2", "3", "5", "10"};
    static constexpr const char* labels[] = {"Original", "Off", "0.5x", "1x", "2x", "3x", "5x", "10x"};
    static constexpr const char* tire_key = "gt4r_tire_wear_rate";
    static constexpr const char* fuel_key = "gt4r_fuel_consumption_rate";

    static int index(int rate) {
        for (int i = 0; i < 8; ++i) if (rates[i] == rate) return i;
        return 0;
    }
    static bool valid(int rate) { return rates[index(rate)] == rate; }
    static int parse(const std::string& value) {
        for (int i = 0; i < 8; ++i) if (values[i] == value) return rates[i];
        return -1;
    }
    static Consumption load(const gt3r::IniDocument& config, const char* section) {
        return {parse(config.get(section, "tire_wear_rate").value_or("original")),
                parse(config.get(section, "fuel_consumption_rate").value_or("original"))};
    }
    static Consumption from(const std::map<std::string, menu::OptionValue>& options) {
        const auto read = [&](const char* key) {
            const auto it = options.find(key);
            const s32* v = it == options.end() ? nullptr : std::get_if<s32>(&it->second);
            return v && valid(*v) ? int(*v) : -1;
        };
        return {read(tire_key), read(fuel_key)};
    }
    void store(std::map<std::string, menu::OptionValue>& options) const {
        // Missing keys preserve the old record representation for ordinary, unmodified races.
        if (tires < 0) options.erase(tire_key); else options[tire_key] = s32(tires);
        if (fuel < 0) options.erase(fuel_key); else options[fuel_key] = s32(fuel);
    }
    bool operator==(const Consumption&) const = default;
};

} // namespace gt4r::race
