#include "gt4r/race/time_of_day.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace gt4r::race {

namespace {

struct Key {
    float hour;
    TimeLook look;
};
// The day's keyframes (ours, chosen by eye on the daytime courses): night until dawn, a warm low sun at either end of the day.
const Key kKeys[] = {
    {0.0f, {1.85f, {0.42f, 0.46f, 0.58f}, 0.60f, 1.0f, 0.20f, false}},
    {4.5f, {1.85f, {0.42f, 0.46f, 0.58f}, 0.60f, 1.0f, 0.20f, false}},
    {5.5f, {1.55f, {0.56f, 0.57f, 0.68f}, 0.68f, 1.0f, 0.30f, false}},
    {6.3f, {1.55f, {0.86f, 0.76f, 0.74f}, 0.85f, 1.0f, 0.60f, true}},
    {7.5f, {1.3f, {1.04f, 0.98f, 0.92f}, 0.95f, 0.0f, 0.90f, true}},
    {9.5f, {1.0f, {1.0f, 1.0f, 1.0f}, 1.0f, 0.0f, 1.0f, true}},
    {15.5f, {1.0f, {1.0f, 1.0f, 1.0f}, 1.0f, 0.0f, 1.0f, true}},
    {17.2f, {1.06f, {1.08f, 0.99f, 0.86f}, 1.05f, 0.0f, 0.95f, true}},
    {18.4f, {1.35f, {1.16f, 0.90f, 0.70f}, 1.10f, 0.3f, 0.70f, true}},
    {19.2f, {1.35f, {0.74f, 0.65f, 0.70f}, 0.82f, 0.8f, 0.40f, false}},
    {20.0f, {1.45f, {0.52f, 0.55f, 0.68f}, 0.66f, 1.0f, 0.25f, false}},
    {21.5f, {1.85f, {0.42f, 0.46f, 0.58f}, 0.60f, 1.0f, 0.20f, false}},
    {24.0f, {1.85f, {0.42f, 0.46f, 0.58f}, 0.60f, 1.0f, 0.20f, false}},
};

float mix(float a, float b, float t) { return a + (b - a) * t; }

const char* const kTimeNames[kTimeCount] = {"Course's own", "Dawn", "Morning", "Midday", "Evening", "Sunset", "Dusk", "Twilight", "Night"};
const char* const kTimeKeys[kTimeCount] = {"track", "dawn", "morning", "midday", "evening", "sunset", "dusk", "twilight", "night"};
const float kTimeHours[kTimeCount] = {-1, 6.3f, 8.5f, 12.0f, 17.0f, 18.4f, 19.2f, 20.0f, 22.0f};
const char* const kSpeedNames[kSpeedCount] = {"Off", "x10", "x30", "x60", "x120", "x240", "x480"};
const float kSpeeds[kSpeedCount] = {0, 10, 30, 60, 120, 240, 480};

} // namespace

TimeLook time_look(float hour) {
    hour = std::fmod(hour, 24.0f);
    if (hour < 0) hour += 24;
    for (size_t i = 0; i + 1 < std::size(kKeys); ++i) {
        const Key &a = kKeys[i], &b = kKeys[i + 1];
        if (hour < a.hour || hour > b.hour) continue;
        float t = b.hour > a.hour ? (hour - a.hour) / (b.hour - a.hour) : 0;
        t = t * t * (3 - 2 * t); // (eased)
        TimeLook l;
        l.white = mix(a.look.white, b.look.white, t);
        for (int c = 0; c < 3; ++c) l.gamma[size_t(c)] = mix(a.look.gamma[size_t(c)], b.look.gamma[size_t(c)], t);
        l.saturation = mix(a.look.saturation, b.look.saturation, t);
        l.lamps = mix(a.look.lamps, b.look.lamps, t);
        l.shadow = mix(a.look.shadow, b.look.shadow, t);
        l.sun = t < 0.5f ? a.look.sun : b.look.sun;
        return l;
    }
    return kKeys[0].look;
}

const char* time_name(int i) { return kTimeNames[std::clamp(i, 0, kTimeCount - 1)]; }
const char* time_key(int i) { return kTimeKeys[std::clamp(i, 0, kTimeCount - 1)]; }
float time_hour(int i) { return kTimeHours[std::clamp(i, 0, kTimeCount - 1)]; }
const char* speed_name(int i) { return kSpeedNames[std::clamp(i, 0, kSpeedCount - 1)]; }
float speed_value(int i) { return kSpeeds[std::clamp(i, 0, kSpeedCount - 1)]; }

} // namespace gt4r::race
