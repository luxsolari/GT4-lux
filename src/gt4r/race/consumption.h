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
    // The older on/off/heavy tire-wear setting (quick races, online lobbies) as a rate:
    // Off is Off, On is 1x, Heavy is 2x; anything else stays Original.
    static int legacy_tire_wear(const std::string& value) {
        if (value == "off" || value == "0") return 0;
        if (value == "on" || value == "1" || value == "true") return 2;
        if (value == "heavy" || value == "2") return 4;
        return -1;
    }
    // Reads the independent rates, migrating a section that only has the legacy `tire_wear`
    // key to `tire_wear_rate`. The next write stores only the rate keys.
    static Consumption load_migrating(const gt3r::IniDocument& config, const char* section) {
        Consumption c = load(config, section);
        if (!config.get(section, "tire_wear_rate"))
            if (const auto legacy = config.get(section, "tire_wear")) c.tires = legacy_tire_wear(*legacy);
        return c;
    }
    // Online has no rules of its own to keep: Original is no wear there. A lobby saved while the
    // rates still sat beside the `tire_wear` flag (flag on, rate "original") keeps its wear as 1x.
    // Online saves remove the flag, so this applies once.
    static Consumption load_online(const gt3r::IniDocument& config) {
        Consumption c = load_migrating(config, "online");
        if (c.tires < 0 && config.get("online", "tire_wear").value_or("0") == "1") c.tires = 2;
        return c;
    }
    void store(gt3r::IniDocument& config, const char* section) const {
        config.set(section, "tire_wear_rate", values[index(tires)]);
        config.set(section, "fuel_consumption_rate", values[index(fuel)]);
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
