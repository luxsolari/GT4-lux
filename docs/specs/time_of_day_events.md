# Day/night cycle: design

Status: proposal, 2026-12-25. No code written. From reading the code, listing the Spec II v1.10 disc's events and
single-frame stills. Initiatives 1 and 4 of [CONTENT_EXPANSION.md](../CONTENT_EXPANSION.md), taken together.

## Goal

As race time passes, the sky and the light change gradually, day to night and back. Night stays realistically dark.
Light sources on the tracks, as the real circuits have, are a later piece of work.

## What exists

- `race::time_look(hour)` and `race::clock_hour(start, speed, seconds)` (`src/gt4r/race/time_of_day.h`): a grade of the
  picture, the cars' lamps and shadows, by hour. The clock runs on `Session::time()`.
- The sky does not change. Each course has its own dome, drawn first as a background item.
- Only Quick race's custom race sets a start hour and speed. Saved replays store both.

## The cycle

Three layers follow the same clock.

| Layer | What changes | How |
|---|---|---|
| Sky | dome and backdrop | draw the two nearest sky keyframes, the second with the blend weight as its alpha |
| Light | grade, fog colour, car lighting and reflections, shadows, lamps | interpolate between the same keyframes |
| Scenery | only through the grade | baked colours and lit windows stay as the disc has them |

**Sky source.** The disc already has skies at several times on other courses. A keyframe borrows one:

| Keyframe | Candidate course |
|---|---|
| day | `sarthe24` |
| overcast | `nurburgring` |
| evening | `seattle` |
| twilight | `motegi` |
| night | `route5` |

Dawn has no candidate yet. Nothing new is shipped: all of it is read from the player's disc.

**Why blending looks possible.** An item with alpha under 1 switches an opaque pipeline to alpha blending
(`engine/gt3r/src/render/view3d.cpp`), and background items go through that path. Not tried. Cut-out and additive parts
of a dome may fade unevenly. A borrowed dome may also sit wrong: horizon height, size, sun position, distant hills.

**Also needs the sky.** The mirror, the cars' reflection picture and the wet road's reflection each draw their own sky.

**Base hour.** Each course has the hour its own lighting shows, whatever its night flag says (the flag only lights the
cars' lamps): Sarthe 24h is day, Motegi twilight, Seattle evening, Route 5 night. At its base hour a course looks as the
disc draws it, and the grade is `look(hour)` against `look(base)`.

**Limits.** Scenery cannot be relit. A night course will not turn into a convincing day, and daytime shade painted into
the scenery stays at night.

## Sky test (2026-12-25, branch `sky-cycle`)

`GT4R_SKY=<course>[:<weight>]` draws another course's dome in the race view. Stills on the Nürburgring, one camera spot.

- At weight 1 the domes of `sarthe24`, `seattle`, `motegi` and `route5` all sit correctly on the horizon.
- Each dome brings its own distant landscape (`seattle`'s hills are plain to see).
- Halfway blends of `seattle` and `route5` look clean.
- `sarthe24` blended shows a blocky strip along the horizon, also at weight 0.99 and not at 1. Probably how its textures
  draw once translucent; not confirmed. Needs solving before the cycle can use it.
- Not tried: other tracks and camera directions, motion, the mirror and reflections, frame cost.

## Chosen direction: our own skies, each course's skyline (2026-12-25)

Replaces borrowing whole skies, and the sky-source table above. Swapping a whole sky changed the Nürburgring's distant
land.

- **Skies:** one good sky per time of day, shared by all courses, with a licence that allows shipping it (CC0, for
  example).
- **Times:** dawn, daybreak, morning, noon, afternoon, evening, dusk, twilight, night.
- **Sources to compare:** CC0 photographic skies, and generated ones (Venice.ai, the maintainer's API access). Generated
  skies need a seamless 360° wrap and one consistent look across the nine times; check the service's and model's terms
  before shipping any.
- **Skyline:** no cutting needed. A course's sky set holds the dome (opaque) and, apart from it, the distant land as
  an alpha-blended ring (Nürburgring and `sarthe24`: two dome halves and two ring halves, `gt4tool course-glb`). Draw the
  shared dome, then the course's own ring, graded for the hour. Tested on the Nürburgring with the `sarthe24` and
  `seattle` domes: its own skyline stays, and a halfway blend of the `sarthe24` dome is clean.
- **Other courses differ:** `seattle`, `motegi`, `tsukuba`, `suzuka` and `newyork` use more pieces, some blended layers
  are clouds, and `route5` and `infineon` showed no blended ring. Each course needs a rule or a short list of which parts
  are skyline.
- **Photographic candidates:** Poly Haven's `qwantani_*_puresky` series (CC0, one place): dawn, sunrise, morning, noon,
  afternoon, late_afternoon, sunset, dusk_2, night.
- **Photo test (2026-12-25):** `qwantani_noon` and `qwantani_sunset` projected onto the Nürburgring dome (2048 x 1024
  per half) sit well behind its skyline, and blend halfway. Texels must be at half brightness, as the game doubles the
  finished picture. Test override: `GT4R_SKY=nurburgring:<weight>` with `GT4R_SKY_A` and `GT4R_SKY_B` naming folders of
  raw dome textures, made by a throwaway script that is not in the repository.
- **Seam, fixed:** it came from the throwaway resize of the photos (edges blended with blank); mirrored-edge sampling
  removes it. The dome textures are also clamped at their edges.
- **Tint off the sky:** with a borrowed or photo sky, the hour colours each item but the sky (`DrawItem::color_tint`,
  engine branch `gt4r-sky-tint`), in place of the grade over the finished picture, so it follows a moving clock. It is a
  gain per channel: the grade's curve shape and saturation are not followed. Not yet applied to the mirror, the
  reflections or the screen-drawn particles.
- **Open:** matching the sky's azimuth and sun to the game's sun, cloudy variants, texture memory on low-end hardware.

## The Qwantani set (Poly Haven, pure sky)

One place, August 2024, so the nine times can share a source. Capture times as the site lists them, taken to be local.

| Our time | Sky (`qwantani_*_puresky`) | Taken |
|---|---|---|
| dawn | dawn | 06:28 |
| daybreak | sunrise | 06:43 |
| morning | morning, mid_morning | 08:09, 10:05 |
| noon | noon | 12:18 |
| afternoon | afternoon, late_afternoon | 14:04, 16:04 |
| evening | sunset | 17:09 |
| dusk | dusk_1 | 17:47 |
| twilight | dusk_2 | 18:06 |
| night | night, moonrise, moon_noon | 18:43, 19:41, 21:06 |

Every time has at least one. All thirteen are downloaded (scratchpad only) and shot on the Nürburgring (`set-sheet.png`): day and twilight ones
sit well; the three night ones are too bright over the dark track (moonrise and moon noon read as blue day).
All are clear or partly cloudy skies, so overcast or rain needs another source.
The night one has an orange glow on the horizon and is not darkened to match the track (still `night-photo.png`).

## Overcast and rain skies (idea, not tried)

Edit the Qwantani skies with an image model (Venice.ai) into overcast and rain variants, one per time of day, keeping
horizon and sun position. To check on one test image first: the model keeps the 2:1 panorama, the left and right edges
still meet, no distortion at the top, the output size is enough (the dome fit reads 4096x2048), and the service's terms
allow shipping the result. No credits spent without the user's OK; the API key goes in an environment variable.

## Race clock on screen

A clock on the HUD showing the hour of the day, from the same `clock_hour` as the light, so it keeps step with the speed
multiplier, pauses and B-spec.
Done: under Last Lap (B-spec: under Total Time); the pre-race page shows the start time.

## Lamps and headlights

Tail lamps are full at dawn (06:18, was half). The disc's headlight is a strip under 1.5 m long at about 11% strength,
hidden from the chase camera. Time-of-day races draw our own instead (`beam_model`): a 45 m additive fan ahead (and a red one a quarter as long behind) of vertex
colours per car. It does not light the road's texture, is flat (rising to 0.55 m), and night courses keep the disc's strip.
It is strongest in the dark; the lamp glows are 1.8 times Route 5's.
Glows are drawn after the grade (`DrawOptions::lights`); day courses have no tail halo of their own, so we give one.

## Full lighting

The engine's full-lighting path applied only an exposure from the grade, held to 0.7 or more, so night stayed day.
Time-of-day races now set `DrawOptions::grade_after_cinema` (engine) to draw the whole grade over its picture, and keep
our beams.

## Darkness

Dawn to 07:30 and 20:00 to 05:30 have a higher correction white level (higher is darker). The darkened sky copies are
scratch test files; a real build needs the same levels applied to its skies.

## Later: day versions of night courses

- **Night courses** (Route 5, Hong Kong): make day versions, then blend them with the disc's night ones. The likely work
  is new textures and baked colours over the disc's own geometry, so the road and collision stay as they are. Whether a
  course can be exported to Blender and brought back is not checked. Models found online need a licence that allows use,
  and would not match the road.

## Events and clock

Mod events, in `[race1]` to `[race10]`:

```ini
time_of_day = 16:00     ; or a keyframe name; absent: the course's own
time_speed = 1          ; in-game seconds per race second, 0 to 480
```

- Default speed: 1 for a timed race (24 hours covers one day), 0 for a lap race, whose duration is not known.
- The disc's endurance races come after, behind a setting that is off by default: speed 1, 24 h starting 15:00, 4 h
  starting 16:00.
- The keys go into the engine fork (`ModEventRace`), so the Event creator does not drop them on save.
- One function, race label to `{hour, speed}`, called where `screen_race.cpp` builds the setup, on launch and resume.
- Out of scope: Prologue and online races.

## Risks and gaps

- Night on the Nürburgring (22:00) is nearly unreadable: faint road edges, no headlight pool. Accepted until the tracks
  have light sources.
- Drawing two skies costs more, mostly on the low-end OpenGL ES path. Not measured.
- A moving clock lights the lamps' build for the whole race, so a mod car uses its night model from the start.
- `sim::suspend::LaunchShell` has no time of day, so a suspended custom race appears to lose it on resume. Not tried.
- Not checked: the event parser's handling of unknown keys, `infineon`'s race duration, whether car lighting can change
  mid-race without reloading.

## Steps

1. **Sky test.** On the Nürburgring, draw another course's sky, then two blended halfway. Stills. This decides whether
   the approach holds.
2. Keyframes: sky, fog, car light and grade per time, including a dawn. Compare stills at each.
3. Blend them on the clock, with mirror and reflections.
4. Event keys, launch and resume, Event creator, `PLAYING.md`.
5. The disc endurance setting.
6. Later, separately designed: track light sources.

## Headlights and benchmark

Beams multiply the surface (`Illuminate`) in place of adding white. The benchmark is the thirteen Qwantani skies at their hours; judge lighting against those, not the course's own sky.

## Skies in the game

Thirteen panoramas in `<data folder>/skies/` (`dawn` ... `moon_noon`, equirectangular BMP), painted on the course's
dome and blended by the hour (`race/time_sky.cpp`). They are not part of the repository.

## Headlights

Replaces the generated beam pictures: a time of day runs full lighting with ray-traced shadows, and the cars'
headlamps are its spotlights, times `kTodThrow`.

## Lighting on the clock

Every race uses full lighting. In timed races its sun, sky and ambient are scaled by the hour, auto exposure is off, the sun's direction follows the clock (a fixed moon outside 06:00 to 19:00), and car lamps (beams, glows, lenses) switch at the hour's lamp level. Shadows baked into the course do not move.

## Lamps and surfaces

Each car lights the road with its own two headlamps. The strength follows the hour and is set apart for the two lamp paths (`kTodThrow`, `kTodThrowRayTraced`). Scenery albedo includes vertex colours except on native night courses, whose vertex colours hold baked night light; those courses need their textures and models reworked later.
