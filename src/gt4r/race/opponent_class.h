#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace gt4r::db { class SpecDb; }
namespace gt4r::sim { class Program; }

namespace gt4r::race {

struct RatedOpponent {
    std::string label;
    float evaluation = 0;
    bool racing = false;
};

// Shared by Custom race and Event Creator: same road/racing category, within .02 of the
// reference's showroom evaluation, or the twelve closest when that band is smaller.
inline std::vector<std::string> opponent_class(const RatedOpponent& reference, const std::vector<RatedOpponent>& cars) {
    if (reference.evaluation <= 0.05f) return {};
    std::vector<std::pair<float, std::string>> near;
    for (const auto& car : cars)
        if (car.label != reference.label && car.racing == reference.racing && car.evaluation > 0.05f)
            near.emplace_back(std::abs(car.evaluation - reference.evaluation), car.label);
    std::stable_sort(near.begin(), near.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::string> out;
    for (const auto& [distance, label] : near)
        if (distance <= 0.02f || out.size() < 12) out.push_back(label);
    return out;
}

std::vector<std::string> event_opponent_pool(db::SpecDb& db, const sim::Program& program,
                                           const std::string& player, int mode);

} // namespace gt4r::race
