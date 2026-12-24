#pragma once

// Ours (Quick race's custom race): a time of day on a daytime course, and a clock that may move through the day. Gran Turismo 4
// draws each course at one time of its own; this changes how the race's picture looks, not what is drawn:
//   - the race picture's last pass (its correction, race/picture_settings.h) darker and tinted by the hour: a white level above 1
//     dims every color alike, a gamma per channel below 1 dims the dark ones most (the sky and the lit lamps stay brighter
//     than the scenery) and tints them, and a saturation;
//   - the cars' lamps (their glows and the headlamps' light on the road) and the shadow's strength, as the game's night
//     courses have them (Special Stage Route 5's: lights 1, tail and brake 0.6, headlamp light 0.75), faded in by the hour;
//   - the sun's flare only between sunrise and sunset.
// The course's own night courses (their Env0 night flag) keep their own look.

#include <array>

namespace gt4r::race {

struct TimeLook {
    float white = 1;                    // the correction's white level (more than 1: darker)
    std::array<float, 3> gamma{1, 1, 1}; // on the correction's gammas, per channel (less than 1: that channel darker)
    float saturation = 1;               // on the correction's saturation
    float lamps = 0;                    // the cars' lamps, 0 off .. 1 as a night course has them
    float shadow = 1;                   // on the cars' shadows' alpha
    bool sun = true;                    // the sun's flare drawn
};

// The look at an hour of the clock (0 .. 24, wrapping): keyframes through the day, eased between.
TimeLook time_look(float hour);

// The custom race's choices: the starting time (0 the course's own, then dawn .. night) and the clock's speed (0 standing;
// else race seconds to the clock's: x10 .. x480).
constexpr int kTimeCount = 9;
const char* time_name(int i);
const char* time_key(int i);
float time_hour(int i); // -1 for 0 (the course's own)
constexpr int kSpeedCount = 7;
const char* speed_name(int i);
float speed_value(int i);

// The hour of a clock that started at `hour` and runs `speed` times as fast as `seconds` of the race.
inline float clock_hour(float hour, float speed, double seconds) {
    double h = double(hour) + double(speed) * seconds / 3600.0;
    h -= 24.0 * double(long(h / 24.0));
    return float(h < 0 ? h + 24 : h);
}

} // namespace gt4r::race
