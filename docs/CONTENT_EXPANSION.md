# Content expansion: feasibility

Written 2026-12-25 on branch `32car-ui`. Based on reading the docs and code; no mod was built and nothing was run for it.
Effort ratings are judgement, not measurement. Each initiative is to be taken on separately: check its facts again before
designing it.

"Content" means assets and data, through mods that exist today. "Engine" means C++ work.

| Initiative | Today | Missing | Effort |
|---|---|---|---|
| New makers, dealers, cars | Works as mods | 3D models and data | Content |
| Variants of existing cars | Works: liveries, or a mod car over a donor | Nothing major | Low |
| More used cars | No mod support | A mod key, the weekly lists, sold tracking | Low to medium, engine |
| Track variants | Works: course recipes | Nothing major | Low |
| New tracks and venues | Works: Blender and `.glb` | Own course map and replay cameras; venues on the map | High, mostly content |
| More events in existing halls | Works: mod events, Event creator | Nothing major | Content |
| New halls | No | Map icon, cursor navigation, hall page | Medium, engine |
| Time of day in events | Quick race's custom race only | Connecting it to events | Low to medium, engine |
| Full day/night cycle | No | Skies, lighting and scenery that change | Very high |

## Makers, dealers, cars and variants

Format and limits: [PLAYING.md](PLAYING.md) "Mods"; [formats/database.md](formats/database.md) "Mod cars".

- Mod cars are added, never replacing the donor. The donor supplies whatever the file leaves out: stats, parts, and the
  body and sounds unless the mod brings its own.
- `makers/<key>.ini` adds a maker with its own dealer, on an existing country's page.
- A variant is either a livery (`liveries/<name>/`) or a new car with the original as donor.
- Limits: no pure electric cars; Gran Turismo 4 Prologue takes no mod cars.

## Used cars

- `[dealer] list` of a mod car takes `new`, `legendary` or `both`, not used.
- The disc's weekly lists are `usedcar/*.adc` scripts. No tool to write them was found in the repo, so the likely route is
  adding entries while the script runs, as `src/gt4r/menu/mod_car_lists.cpp` does for dealers.
- The save marks sold used cars in 256 bits for the week (`used_sold`, [formats/save.md](formats/save.md)). Added
  listings must fit in those or be recorded beside the save. Work out how an id is assigned before designing.

## Tracks and venues

Format: [PLAYING.md](PLAYING.md) "Mod courses"; [formats/course.md](formats/course.md) "Course recipes" and "A course of
one's own".

- Recipes swap sky, environment, road conditions, weather and other parts between courses.
- A new track is a road, walls, grid, checkpoints, AI lines and scenery made in Blender, over a base course.
- It keeps the base's course map, replay cameras and AI driver settings. Own scenery is unlit, has no lamp glows or road
  sheen, and does not move.
- Mod courses show in Quick race and can be used by mod events.
- The docs limit a mod course to `cars = 6`, but `race::field_capacity` (`src/gt4r/race/field_size.h`) expands a course
  of 6 or more to 32. Not run on a mod course.
- Assets taken from the disc are not for redistribution. A shareable mod carries its own models and textures, and may
  refer to disc courses as bases.

## Events and halls

- Mod events join existing halls (`league =` in the event's file) and do not count toward completion or unlocks.
- A new hall or map place has no mod format. The Gran Turismo mode map is data run by the engine (layouts and scripts of
  the disc), and Spec II adds its Event Synthesizer by changing that data.
- Two routes: replace those files through a mod's `files/` (needs writers for the formats, ties the mod to one disc,
  two map mods collide), or a new mod type such as `halls/<name>.ini` that the engine adds while the scripts run. The
  second is preferred: it reuses `src/gt4r/menu/mod_event_lists.cpp` and lets several mods coexist.
- Unknown: how Spec II lays out its new place (its map files were not opened), and how to give a place its 3D icon
  (`image/gtmode/map/panel_*.mdl`); borrowing an existing one is the simple start.

## Time of day and day/night

What exists (`src/gt4r/race/time_of_day.h`): a custom race can start at a chosen hour and run the clock up to x480. It
grades the picture, lights the cars' lamps, fades shadows and drops the sun after dusk. The sky and scenery do not change
and no street lights come on. Courses with the night flag keep their own look.

What a full transition needs:

- Skies and lighting (`Env0`, [formats/course.md](formats/course.md)) blended between day, dusk, night and dawn during a
  race. A recipe can only swap them for a whole race.
- Scenery lighting for both states. It is painted into the models, so most courses have one version.
- Night courses, the Sarthe layouts among them, need a daytime version of their scenery before Le Mans can reach dawn.

The Nürburgring 24h is the better first test: a daytime course, where the existing effect should apply once events can
use it.

## Suggested order

1. Time of day in events: the most visible result for the least work.
2. Added used cars.
3. New halls.
4. Full day/night cycle, prototyped on one track first.

Makers, cars, variants, tracks and events need no engine work to start.
