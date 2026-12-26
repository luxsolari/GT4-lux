#pragma once

// The skies of a time of day (docs/specs/time_of_day_events.md, ours): a panorama for each of thirteen hours, painted
// onto a course's own sky dome, and the two around the clock's hour blended. The panoramas are not part of the game:
// they are read from <data folder>/skies/<name>.bmp (equirectangular, 2:1); without all of them the course keeps its sky.

#include "scene/model.h"

#include <string>

namespace gt4r::race {

struct TimeSky {
    const char* name;
    float hour;
    float gain[3]; // the picture darkened to its hour, by channel
    float saturation;
};
inline constexpr int kTimeSkyCount = 13;
extern const TimeSky kTimeSkies[kTimeSkyCount]; // in the order of the clock from dawn

// The two skies around `hour`, `weight` of the second over the first.
struct SkyBlend {
    int a, b;
    float weight;
};
SkyBlend sky_blend(float hour);

// `dome`'s textures replaced by the panorama at `folder`, seen from the dome's middle. False: no panorama there.
bool paint_sky(gt3r::scene::Model& dome, const std::string& folder, const TimeSky& sky);

} // namespace gt4r::race
