# Journal

## 2026-12-26 — Body panels now reflect (`sky-cycle`)

- Engine change (see its journal) closes the open item below: the large body panels take the paint path, so they show highlights and the new reflection law.
- Verified: before/after stills; disc suite 970 run, 11 failed checks in the two simulated-input tests.
- Open: a few warm specks along the car's rear edge at 19:12 and 22:00 in stills; not checked in motion.

## 2026-12-26 — Car paint and window reflections (`sky-cycle`)

- Engine change (see its journal): paint and windows follow one reflection law; windows now pick up the sky.
- Verified: chase stills at 12:00, 19:12, 22:00 (ray traced), 12:00 and 19:12 without, Hong Kong both ways; disc suite 970 run, 11 failed checks in the two simulated-input tests.
- Open: the paint barely changes on screen. The car's large upper panels are classed matte by the frame-alpha rule in `cinema_aux.frag` (alpha under 0.10 or over 0.98) and skip paint lighting. Changing that needs a reliable paint/trim test; not attempted.

## 2026-12-26 — Both lamp paths checked; lighting work committed (`sky-cycle`)

- With ray tracing on (`lighting_shading=full`, `ray_tracing=standard`) the strength meant for the other path blew the road out. It now has its own, `kTodThrowRayTraced` 3.5 (`kTodThrow` 22 without ray tracing).
- This replaces the previous entry's "ray-traced path not seen running": six ray-traced stills (night, dusk, noon, cockpit and chase) and Hong Kong were checked. That entry's earlier config lacked `lighting_shading=full`.
- Verified: disc suite 970 run, 11 failed checks in the two simulated-input tests; engine `gt3r_tests` without a disc, 0 failures, 373 skipped.
- Open: shimmer in motion, frame rate, rain, split screen, other courses; time of day is not wired to events yet; car paint reflections not reworked.

## 2026-12-26 — One pair of headlamps; fuel-load branch merged (`sky-cycle`, lighting uncommitted)

- `sky-cycle` fast-forwarded to `e63bf79c` (fuel load). Only `JOURNAL.md` conflicted; both sets of entries kept. Pre-merge work also kept in `git stash` ("before fuel-load merge").
- Removed the two added beams. The cars' own lamps now carry the distance: in the path that renders here (ray tracing off) range 36 -> 130 m, dip 0.08 -> 0.02, falloff no longer inverse square, road grazing floor, wider cone. `kTodThrow` 22.
- Correction: earlier headlight tuning on the ray-traced constants did nothing in these stills. A "full ray tracing forced for dark races" setting does not reach the GPU when the user's setting is off.
- Verified: 970 tests after the merge, 11 failed checks in the two simulated-input tests (same as before the merge; run before the last headlight changes, see next line of the log if rerun). Stills: Nurburgring 22:00, Hong Kong.
- Open: ray-traced path not seen running (a `ray_tracing=shadows` config gave a still identical to off); shimmer, frame rate, rain, split screen unchecked.

## 2026-12-26 — Grey surfaces under lamps and the double headlight pool (`sky-cycle`, uncommitted)

- Cause of the flat grey: `cinema_lighting.frag` floored albedo at 0.03 linear (0.008 ray traced) and blended scenery albedo with the darkened picture. Floor now 0.002, blend removed.
- Scenery albedo includes vertex colours (`CinemaSettings::albedo_vertex_color`) on all courses but native night ones, whose vertex colours hold baked night light. Night courses get the floor and blend fix.
- Double pool: the followed car's two added beams used the clipped box beam pattern. They are now round, edgeless fill beams, marked by `cos_inner = 2` (not negative: the GI and reflection shaders `smoothstep` with it, and a reversed pair lit outside the cone by screen tile). Real lamps' pattern edge widened.
- Headlamp throw 6 -> 11, fill gains 16/48 -> 60/180.
- Verified: cockpit stills at Nurburgring 22:00 (two spots) and 12:00; Hong Kong before/after the albedo change (same to the eye, taken before the beam change).
- Open: distant road still dim; shimmer in motion, frame rate, rain, other courses, split screen unchecked; the albedo view was read on one scene only.

## 2026-12-26 — Hour's sky in car reflections, relief under lamps (`sky-cycle`, uncommitted)

- spirv-opt built from SPIRV-Tools/Headers `vulkan-sdk-1.4.363.0` in `../gt4-benchmarks/shader-tools`. All 68 generated shader headers reproduced identical to the committed ones before editing.
- Cars' reflection picture draws the time-of-day sky (dome shrunk to fit the reflection camera's 300 m far plane).
- `cinema_lighting.frag`: lamp light tilts normals from albedo brightness (not cars, fades out 20-45 m). Affects every lamp with full lighting, native night courses included.
- Ruled out: the brightness ceiling as the cause of flat walls. Changing it left three night stills identical.
- Open: GPU cost unmeasured; shimmer in motion, native night courses, rain, the user's concrete wall spot not checked.

## 2026-12-26 — Second far beam, shader tools (`sky-cycle`, uncommitted)

- Followed car gets a second long beam (55 m ahead, 120 m range). Checked by one still (cockpit, 22:00).
- glslangValidator and spirv-cross built from the sources already in `build/_deps` into `../gt4-benchmarks/shader-tools`; their output matches the committed MSL of three cinema shaders. spirv-opt (SPIRV-Tools) still missing, so no shader has been regenerated.
- Car lighting, from reading the code: the cars' reflection picture uses the course's own daytime sky darkened, not the hour's sky.

## 2026-12-26 — Headlights: lower boost, one long beam (`sky-cycle`, uncommitted)

- Boost 12x -> 6x; the followed car gets a raised, down-angled beam (not a real car's lamp) so the road stays lit further out. Aim tilt alone barely moved the near patch.
- Checked by stills: cockpit 22:00 (two spots), 19:12, chase 22:00. Frame rate and test suite not re-run after this.
- Open: lit walls and foliage look flat (the lighting shader's brightness ceiling and flat normals); the long beam's edge shows as a band.

## 2026-12-26 — Full lighting everywhere, lamps and sun on the clock (`sky-cycle`, uncommitted)

- Every race forces full lighting (not split screen: its views skip these passes); ray-traced shadows too where lamps may be lit.
- Timed races: full lighting's sun, sky and ambient are scaled by the hour (new `CinemaSettings::sun_scale`/`sky_scale`, engine), auto exposure off, sun direction from the clock, course sun glare off under a time's sky.
- Lamp beams and glows go on and off with the clock; headlight strength scales with darkness.
- Lamp lenses follow too: timed races build each car body with lamps on and off (not the pace car, not mod bodies). Checked by a crop before and after daybreak.
- Open: near-road hot spot and dim far road at night, flat lit foliage (both need a shader change: no compiler installed); baked course shadows do not move; frame rate, split screen, rain, native night courses not checked; tests not re-run.

## 2026-12-26 — Real headlights, HUD placement (`sky-cycle`, uncommitted)

- A time of day forces full lighting and at least ray-traced shadows; headlights are its spotlights at x12 (`kTodThrow`). Without ray tracing the plain spot path barely lights a flat road (grazing angle); no shader compiler here to change that.
- Removed the textured beams (ahead and the red cone behind): `car_visual.{cpp,h}` back to HEAD, patch kept at `gt4-benchmarks/time-of-day/textured-beams.patch`. The earlier thirteen-still lighting benchmark no longer applies.
- Clock at top middle over the mirror; best and last laps small at bottom left (A-spec, timed races).
- Seen: Nürburgring, one spot, 12:00, 19:12, 20:00, 22:00, 01:00. Open: lit foliage looks flat and blotchy, near road pool bright at dusk, frame rate not measured, B-spec and split not re-shot, game tests not re-run.

## 2026-12-26 — The thirteen skies wired in (`sky-cycle`, uncommitted)

- New `race/time_sky.{h,cpp}`: each panorama is painted onto the course's own dome at load (replaces the offline projection and the `GT4R_SKY*` test switch), darkened to its hour, and the two skies around the clock are blended. Past 01:00 the last night sky holds until 05:18, then blends to dawn.
- Panoramas are read from `<data folder>/skies/<name>.bmp`, not shipped. Missing any needed one: the course keeps its own sky. A still clock loads two, a moving clock all thirteen.
- The mirror keeps the course's sky but now takes the hour's colour.
- Seen: all thirteen hours at one Nürburgring spot, 18:30 between two skies, a x480 clock into the night. Not checked: mirror, other courses (their dome UVs may differ), rain, memory on small GPUs, OpenGL ES.

## 2026-12-26 — Race clock and start time (`sky-cycle`, uncommitted)

- HUD clock (HH:MM, from `clock_hour`, so it follows the speed multiplier): under Last Lap; in B-spec under Total Time. Hidden without a time of day, in license tests and with the time display off.
- Pre-race page: "Start time HH:MM" plate at the top, before the first run.
- Stills: A-spec 22:00, a x60 clock past midnight, B-spec, a race without a time of day, a custom race's pre-race page. Not checked: split screen, replays, Prologue (its own HUD: no clock), narrow and touch screens.

## 2026-12-26 — Lighting benchmark accepted (`sky-cycle`, uncommitted)

- Lux looked at the thirteen stills (06:18 to 01:00, Nurburgring) and took them as the benchmark; lighting stays as it is.
- Kept outside the repo in `../gt4-benchmarks/time-of-day/` (stills, sheet, sky textures, shoot scripts). The scripts still point at the old scratchpad paths.

## 2026-12-26 — White car at night; straight-edged haze (`sky-cycle`, uncommitted)

- Car: the reflection picture was not tinted under a borrowed sky, so it showed daylight. Its items now get the hour's colour.
- Haze: the white wash, not the lamp glows (checked by switching each off). Its sides fell off too fast; now a cubed falloff, strength 0.3. Dimmer at the sides than before.
- Checked by stills at one spot. Road reflection in the wet, mirrors, full lighting and motion not checked.

## 2026-12-26 — Headlights light the surface; thirteen-sky gallery (`sky-cycle`, uncommitted)

- Additive beams at full strength read as milky blotches. New engine blend `Illuminate` (surface x light + surface, flag `kIlluminate`) keeps road markings. A vertex colour saturates at 128.
- Final: two Illuminate layers plus a faint additive white (strength x0.34), matched by pixel values to the 20:00 still the user picked (lit road about 100-150, slightly cool). Warm, blue and five-layer tries rejected.
- Benchmark gallery: the thirteen Qwantani skies at their hours, Nurburgring, one camera spot (scratchpad, not in the repo). Dusk skies darkened.
- Also: sky of a plain time-of-day race darkened in full night; night ground white 1.85.
- Open: the car looks near white at night under a borrowed sky (hypothesis, untested: its reflection is still the day sky). Not checked: motion, hills, other courses, OpenGL ES, performance.

## 2026-12-26 — Wider headlight cones (`sky-cycle`, uncommitted)

- Far end half-width about 11 m (was about 5.5), flatter across. One 22:00 still: covers the road and part of the verges. Hills and barriers not checked.

## 2026-12-26 — Lamp glows after the night grade (`sky-cycle`, uncommitted)

- Engine: `DrawOptions::lights`, screen draws over the graded picture. Time-of-day car glows go there, also under full lighting.
- Real cause of the missing tail glows: the day course's lamp halo size and gain are 0 (not the grade). Time-of-day races set 0.3 / 0.28; brighter-strength change alone had done nothing.
- Stills at 22:00 (both lighting modes) and 06:18 show tail glows. Occlusion behind walls now by rays; not checked, nor motion, braking, mirror, performance.

## 2026-12-25 — Brighter night lights (`sky-cycle`, uncommitted)

- In full dark: beam x1.8, lamp glows x2, rear red fan stronger and longer. One night still.
- Seen: headlights and the red behind the car ahead are clearly brighter; the tail lamp dots are not. Likely cause (not tested): the night grade also dims the lamp glows, capping red near 30%.

## 2026-12-25 — Full lighting follows the hour, stronger lights, sync with master (`sky-cycle`, uncommitted)

- Fast-forwarded `sky-cycle` to `master` (90d4cb4a, large grid). Only `JOURNAL.md` conflicted; both sides kept. Release build passed.
- Engine: `DrawOptions::grade_after_cinema`. Game: headlight fan 45 m, red rear fan, lamp glows x1.8.
- Seen in Nürburgring stills (night and dawn, original and full lighting). Motion, other courses, hills, mirror, performance not checked.
- Patch of the pre-sync changes: scratchpad `sky-before-sync.patch`.

## 2026-12-25 — Darker dawn and night, headlights (`sky-cycle`, uncommitted)

- Darkened: keyframe white level raised (dawn, sunrise, twilight, night), dawn and night sky copies dimmed. Stills only.
- Mistake caught: first pass edited saturation, not the white level; reverted to the original saturation values.
- Headlights: disc strip is too short to see. Added a generated 30 m fan for time-of-day races; seen in night and dawn stills. Motion, hills, walls, mirror, performance not checked.
- Found: full lighting mode ignores the time of day (22:00 looks like midday). Open.

## 2026-12-25 — Full Qwantani set on the Nürburgring (`sky-cycle`, uncommitted)

- Downloaded the other ten (approved), size and MD5 matched. Fitted all to the dome, one still per hour (scratchpad `sky/set-sheet.png`).
- Seen: day and twilight skies sit well; night, moonrise and moon noon are too bright for the track. One camera spot; motion, seams per sky and sun position not checked.
- Idea (user): overcast/rain variants by AI edit of these (Venice.ai); in the design doc, untried.

## 2026-12-25 — Qwantani night sky and set survey (`sky-cycle`, uncommitted)

- Downloaded `qwantani_night_puresky` (approved) to the scratchpad and shot 22:00 with it: stars show; orange horizon glow, brighter than the track.
- Poly Haven's set covers all nine times (table in the design doc). Ten not downloaded, 202.5 MB, awaiting OK.

## 2026-12-25 — Hour tint off the sky, dawn lamps (game `sky-cycle`, engine `gt4r-sky-tint`, uncommitted)

- Ruled out: skipping the sky in the grade pass (no mask for sky pixels; shader tools not installed).
- Instead: `DrawItem::color_tint` in the engine, set on all but the sky when a test sky is in use. Stills at 18:24 and 22:00 keep the sky.
- Dawn key lamps 0.5 -> 1.0 (also changes the custom race). Headlight beam still not visible.
- Added to design (user): HUD race clock.
- Engine tests with `color_tint`, no disc: 0 failures, 373 skipped. They do not exercise the tint itself.
- Headlight beam still not visible. Log showed it loaded, strength 0.75, not skipped. Exempting it from the per-item tint changed nothing visible (reverted).
- The 22:00 stills with a forced sunset dome read as ~20:00 (user). The course's own sky at 22:00 gives a proper dark sky.

## 2026-12-25 — Sky seam and double tint (branch `sky-cycle`, uncommitted)

- Seam: cause was GDI+ resizing without `TileFlipXY`; gone in stills. Clamping the textures alone changed nothing visible.
- Tint: counter-grade on the replacement textures at load (`race/course_scene.cpp`), stopped clock only. Upper blue still short at 18:24.
- Open: grade must skip the sky (engine) for a moving clock; no tests run.

## 2026-12-25 — Photographic skies on the Nürburgring dome (branch `sky-cycle`, uncommitted)

- Downloaded (user approved) Poly Haven `qwantani_noon_puresky` and `qwantani_sunset_puresky` (CC0) into the session scratchpad; not in the repo.
- Stills: both, and a halfway blend, work behind the course's skyline once the texels are halved. Release build only; no tests run.
- Open: vertical seam; the hour grade tints the photo sky twice; other courses, motion, mirror and reflections untried.

## 2026-12-25 — The skyline is already a separate layer (branch `sky-cycle`, uncommitted)

- A course sky = opaque dome + alpha-blended skyline ring (checked with `gt4tool course-glb`; layout varies by course).
- `GT4R_SKY` now swaps only the dome and keeps the course's ring. Nürburgring stills with sarthe24 (full, half) and seattle domes are clean; the earlier horizon strip does not appear.
- Sky sources to try: Poly Haven `qwantani_*_puresky` (CC0), generated skies via Venice.ai. Nothing downloaded or generated.

## 2026-12-25 — Review of upstream PRs 818 and 429 for our own fork (no code)

- User decided: no upstream PR; we continue as our own version.
- 429 is already fully in HEAD. From 818, worth taking: adaptive start grid (`sim/start_grid.*`), 8-entry replay guard, `gt4tool sweep grid` to 32. Keep our consumption, paging and career code.
- Found by code reading, not reproduced: our `recordable()` has no entry cap and `Demonstration::encode` writes the full count over 8 slots, so such a recording should fail to parse; `extended_grid_place` throws where no safe place exists.
- Local ref `pr-818` = `de76c89d`; `git merge-tree` reports conflicts, so port by file, keeping author credit.

## 2026-12-25 — Sky direction chosen (no code)

- User: own quality skies per time of day, blended with each course's skyline. Borrowed disc domes ruled out: the distant landscape changes with them.
- Recorded in `docs/specs/time_of_day_events.md`. Next: cut the Nürburgring's skyline and test it over a new sky.

## 2026-12-25 — Upstream contribution check (no code, nothing pushed or opened)

- Upstream `ecdaa204` is fully merged here; the diff is 115 files, +6036/-325, and repoints `engine/gt3r` to the fork.
- Upstream closed PR 429 (our base) as unwanted extras; PR 818 (open) covers 32 cars and wear/fuel rates.
- Recommended: no monolithic PR; first candidate is the replay camera gap fix, not yet reproduced on stock upstream. Scope is the user's call.

## 2026-12-25 — Sky test on the Nürburgring (branch `sky-cycle`, uncommitted)

- Added test-only `GT4R_SKY=<course>[:<weight>]` (`race/course_scene.*`, `app/race_world.cpp`). Release `gt4r` built; test suites not run.
- Borrowed domes work at full weight; blends clean for seattle and route5.
- Open: blocky horizon strip when sarthe24's dome is translucent. Ruled out: depth fighting between the domes (clearing depth changed nothing visible).
- Stills were in the session scratchpad (temporary).

## 2026-12-25 — Design widened to a full day/night cycle (no code)

- Decided (user): night stays realistic, track light sources come later; sky and lighting change gradually with race time. Ruled out: brightening the night keyframes.
- `docs/specs/time_of_day_events.md` rewritten: blend two sky domes borrowed from other courses, interpolate light on the same keyframes. Scenery stays baked.
- Code reading only: background items with alpha < 1 appear to alpha-blend. Next: sky test on the Nürburgring.

## 2026-12-25 — Time of day: Nürburgring stills and base hours (no code)

- Captured with `gt4r <iso> --screen race --shot` and `GT4R_RACE=...,tod=<h>` (without `--screen race` it stops at the language menu).
- Night at 22:00 is too dark to read; dusk and dawn are fine. Night keyframes need brightening first.
- The night flag only lights lamps: Sarthe 24h is day, Motegi twilight (user), Seattle evening, Route 5 real night. Design now uses a base hour per course.

## 2026-12-25 — Design: time of day in events (no code)

- `master` fast-forwarded to `32car-ui` (`056f32ef`), not pushed.
- Proposal in `docs/specs/time_of_day_events.md`: mod events first, then disc endurance races behind a setting; `time_speed` multiplier, default 1 for timed races.
- Open: scope approval, night readability check on the Nürburgring. Code-reading only; suspend/resume seems to drop a custom race's time of day (not tried).

## 2026-12-26 — Fuel: computer drivers plan loads; fuel weight moves the balance

- Changed: computer cars start with a race's fuel and refuel to what is left (`sim/fuel_plan.*`, `sim/ai/pit_stops.cpp`); fuel weight shifts the centre of gravity by drivetrain (`sim/fuel_balance.*`, `sim/session.cpp`). Both under fuel rules revision 1, not yet shipped. Details in `docs/specs/fuel.md`.
- Found by the headless run: the pit-line test read lines loaded only for rolling starts, so no computer car was planned in a standing start. Now read from the course file.
- Verified on Spec II 1.10: fuel tests (13); a 10-lap computer stop fills to 42 L instead of 70; headless Tsukuba replay equal in every bit over 6001 steps; suspend check PASS over 1200 steps.
- Full suites: no disc 569 run, Spec II 970 run, only the 11 known simulated-input failed checks. A first disc run crashed: `Session::solo` (online, ghost) did not copy the new per-car list; fixed.
- Ruled out: judging the balance shift from computer lap times (too scattered).
- Open: play test (handling feel, manual refuel, a timed race, online); tank positions are invented values; the shift is about one point of front share and none for the NSX.

## 2026-12-26 — Starting fuel: its own entry and dialog in the car settings

- Added `Entry::start_litres` through sim, record (tag 3), online lobby and `config.ini [start_fuel]`, and a "Fuel" row with its own dialog in the settings project (`app/fuel_setup.h`, `menu::garage_car_weight`). A first version (an overlay box on Weight Balance) was rejected: it should be its own menu in the game's style.
- Fixed on the way: the chosen litres were dropped when the computer drove the player's car; a never-driven car read 0 kg.
- Verified: `gt4r_tests fuel` (start litres and garage weight). Headless race with 20 L: log shows it, replay check equal over 4000 steps, saved file plays to the end with the config reset. Screenshots in the menu viewer with a temporary hook adding a garage car (removed): row, dialog, bar, OK saves, Cancel and circle do not.
- Not verified: the row inside an in-race settings menu, a real GT-mode save, mouse/touch, online, suspend/resume.
- Ruled out: the overlay box; a front/rear split readout while the sim has no balance shift.
- Open: computer drivers' loads; balance shift; play test. The header weight on the settings page stays the dry figure.

## 2026-12-26 — Estimated tanks by class for the unlisted cars

- Unlisted cars now get an estimate (racing category 100 L, else bands of catalog weight, `race/fuel_tanks.cpp`), marked in code, spec and the race log ("estimated by class"). The 17 sourced figures are unchanged. Supersedes "all other cars keep 80 L" below.
- Verified on Spec II 1.10: 17 sourced + 727 estimated cars; estimate 6.1 L from the sourced figures on average, 23 L at worst. Full suites (no disc 567 run, Spec II 963 run): only the 11 known input check failures. Headless 4-car Tsukuba race with estimated tanks, fuel 5x: replay check equal over 6000 steps, saved file played to the same end.
- Revision stays 1: it has not shipped. Once it has, any change to the table or bands needs revision 2.
- Open: rally cars get the racing 100 L, likely high; bands are judgement, not fitted or sourced.

## 2026-12-26 — Real tank sizes, behind a fuel-rules revision

- Added `sim::kFuelRules*`: the race record (tag 3, with each entry's tank), the online lobby (tag `U`) and `Session::Options` carry it. Default original, so tests, `gt4diff`, demonstrations and old replays are unchanged. Online uses the new rules only when all members match.
- Added `race/fuel_tanks.cpp`: 17 cars (11 models) with sourced capacities, 36 to 98 L. All other cars keep 80 L.
- Verified: `gt4r_tests fuel` passes on Spec II 1.10 (every listed label builds; tank and mass change only under the new rules). Headless Tsukuba, nsx_r_02, 3 cars, fuel 5x: in-session replay check equal in every bit over 6000 steps, and the saved file played to the same end. Full suites: no disc 566 run, Spec II 961 run, only the 11 known simulated-input failed checks in each.
- Not verified: an online race, an old replay file from before this change, suspend/resume, play feel.
- Ruled out: bumping `WorldRecord::kVersion` (refuses old replays); adding the Prius and MR2 GT-S (sources disagree or do not name the trim); class-based estimates without a decision.
- Open: table coverage; start load and weight readout; computer drivers; balance shift.

## 2026-12-25 — Does fuel load affect tyre wear and handling? (read-only, no code changes)

- GT4 step: yes. `rules::masses` adds 0.74 kg/L to chassis and sprung mass (`sim/rules_fuel.cpp`), updated in phase 4. Heavier car changes acceleration, braking, cornering and wheel loads; wear reads wheel load (`sim/rules_wear.cpp`).
- Still on dry mass: yaw inertia, pitch terms, collisions, slope force. Prologue step ignores fuel mass (`sim/rules_prologue.cpp`).
- Only when the race counts fuel (`app/race_world.cpp`, event row or consumption option).
- Verified by reading code only; not run or measured. Open: size of the effect on lap times and wear.
- Decided (2026-12-26): no opt-in mode; improvements are integrated and stay true to GT4. Ruled out: a separate fuel term in wear (load already carries it).
- Measured (Spec II 1.10, Tsukuba, computer driver, 3 laps, nsx_r_02 / civic_r_98 / lancer_evo8_gsr_03 / ford_gt_05, 80 L vs 1 L held constant): flying lap +0.04 to +0.29 s; 0-100 +0.12 to +0.15 s; braking 100-20 within 0.15 m; total tread wear -1.6 to +3.7 %. Harness was a temporary test, not committed.
- Agreed: starting load with weight shown, manual refuel stop (already in code), full default, computer drivers planning, balance shift. Design in `docs/specs/fuel.md` (proposed, not implemented).
- Found: 740 of 744 stock cars get the same 80 L default. Open: the user wants more weight per litre; recommended keeping 0.74 kg/L and giving cars real tank sizes.

## 2026-12-25 — Full 32 on long courses; large-field replays checked (branch `large-grid`)

- `build_start_grid` gave up at the first unusable stretch; it now steps back over up to 250 m (`kGridMaxGap`). Sweep: 88 of 111 courses take 32 (was 79); the other 23 stay at 1, 2 or 6.
- Replays above 8 cars already work: the port's `WREC` record has no 8-car limit. Only the card-format `RPLD` copy is skipped. 32-car trialmt: scripted save, file playback to its end, and `replay=1500,check=1` equal in every bit. Not tried through the Save Replay menu or Replay Theater.
- Verified: no-disc 564 run and Spec II 958 run, only the 11 known input check failures; a temporary 32-car e2e sweep drove all 111 courses.
- Open: tails far behind the line (hongkong about 1.1 km); replays saved by the earlier playtest build may not reproduce, as grid places changed.
- Playtest build: `gt4r-large-grid-2.exe` (the first one was running). Fixes uncommitted.

## 2026-12-25 — Port PR 818's adaptive start grid and replay guard (branch `large-grid`, worktree `../gt4-revisited-grid`)

- Cherry-picked 19WAS85's replay guard and grid commits with authorship (`-x`). Not taken: tire wear/fuel, GT Mode settings. PR 429 (classes included) was already in HEAD.
- Kept from ours: the rolling-start maths (now `rules::rolling_start_offset`), the driving-line heading on extended places (theirs was up to 20 degrees off on tsukuba/mini/laguna), `extended_grid_place` for non-GT4 rules only.
- `replay_camera_covers_expanded_grid_disc` now checks distances behind the line: `ss_brooklyn` holds 1 car under the new rule.
- Verified: Release build; no-disc 564 run and Spec II disc 957 run, only the 11 known input check failures. `gt4tool sweep grid cars=32`, 111 courses: 0 errors, 79 full, 32 trimmed (before: 28 errors, 83 full; includes courses menus never expand).
- Open: play-testing; trimmed fields with championship points/prizes not checked; trims such as trialmt 32 to 18 need a look.
- Playtest build: `E:/Console games/GT4-Revisited/gt4r-large-grid.exe`. The last fixes are uncommitted.

## 2026-12-25 — Merge upstream GT4 and GT3 Revisited

- Merged upstream `ecdaa204` (35 commits); engine at upstream `628077a` merged into the fork.
- Conflicts: `screen_menu_viewer.cpp` keeps upstream's car zoom pad and the expanded/consumption layout tidy; `screen_quick_race.cpp` keeps `enemy_field` around upstream's `draw_arcade_opponents`.
- Verified: Release build; no-disc suite 560 run, 713 skipped, 11 failed checks; Spec II disc suite 952 run, 321 skipped, 11 failed checks. The only failures are the two known simulated-input tests.
- Not verified: play-testing, the expanded grid on upstream's rolling-start mod courses. Not pushed.
- Rollback: `backup/*-before-merge-20261225` in both repos. Upstream's moved `nightly` tag was not taken.

## 2026-12-25 — Feasibility map for content expansion (read-only, no code changes)

- Already moddable: cars, makers/dealers, liveries, courses by recipe or Blender `.glb`, events in existing halls.
- Needs engine work: added used-car listings (no mod key; sold flags are 256 bits in the save), new map places/halls, time of day in events.
- Time of day exists only in Quick race's custom race (`race/time_of_day.h`): picture grade and car lamps, no sky or scenery change, night-flagged courses (incl. Sarthe) excluded.
- `race::field_capacity` expands courses with 6+ cars to 32, so the documented 6-car mod course limit is probably outdated here; not run on a mod course.
- Verified by reading docs and code only.
- Full analysis and suggested order: `docs/CONTENT_EXPANSION.md`. Each initiative is to be tackled separately.

## 2026-12-25 — Fix the two failing Spec II disc menu tests

- `disc_menu_race_results`: real bug from `d77742ab`. `QuickWork::fit_page` lost its "six rows or fewer" early return, so a retired player's `playerGridNumber` became the road position. `race_finished` no longer calls it for unfinished events.
- `disc_menu_gt_mode_places`: stale expectation. The Sunday Cup's category field is 8, so its 3,000 win shows 3,464 (square-root scaling). The non-Spec II value (693) is calculated, not run.
- Verified: Release build; no-disc suite 555 run, 708 skipped, 11 failed checks; Spec II disc suite 943 run, 320 skipped, 11 failed checks. The only failures in both are the two simulated-input tests.
- Open: other discs; the simulated-input tests.
- Files: `src/gt4r/menu/game_race.cpp`, `tests/test_menu_run.cpp`.

## 2026-12-25 — Online "Original" tire wear: label and migration

- A saved `[online] tire_wear=1` beside `tire_wear_rate=original` now loads as 1x (`Consumption::load_online`); saves already remove the flag. The lobby subtitle reads "Original: no wear"; `docs/specs/net.md` and `docs/PLAYING.md` say the same.
- Verified: Release build; `consumption_` and `lobby` filters, 28 run, 0 failed (includes the new `consumption_online_wear_flag_beside_original_rate`). Full suite not rerun; lobby screen not inspected.
- Tradeoff: a migrated 1x is an explicit override, so the host now needs every member on a consumption-rate capable build (`net/lobby.cpp:633`).
- Open: the two disc tests that already fail at `3166a554`.
- Files: `src/gt4r/race/consumption.h`, `src/gt4r/app/screen_online_lobby.cpp`, `tests/test_consumption.cpp`, `docs/{PLAYING.md,specs/net.md}`.

## 2026-12-25 — Verification pass on the consumption/telemetry changes (no code changes)

- Release build passed. No-disc suite: 554 run, 708 skipped, 11 failed checks (the two known input tests). Spec II v1.10 disc suite (`-j 4`, scratch data dir): 942 run, 320 skipped, 13 failed checks: the 11 input checks plus `disc_menu_gt_mode_places` (`test_menu_run.cpp:1200`, Sunday Cup prize dialog) and `disc_menu_race_results` (`:1566`, expects 6 result rows). Both fail the same way on a build of `3166a554`, so they predate this work.
- Online, read from code: lobby "Original" sends `tire_wear=false`, so `lan_wear = 0` (no wear). That matches the previous default, but the "Original: the game's rules" subtitle and `docs/specs/net.md` ("uses the legacy on/off flag") are wrong. A config holding `tire_wear=1` and `tire_wear_rate=original` (written by `3166a554`) now loses wear, since migration only runs when the rate key is absent.
- Quick race `tire_wear=off` -> explicit Off: no behavior change on Spec II, as `sample_entry_6` has no wear values (RACE row bytes 0x6B..0x73 all zero). Other discs not checked.
- Open: the online label/migration fix and the two stale disc tests.

## 2026-12-25 — Replay camera coverage, consumption controls and live telemetry

- Fixed replay/B-spec camera availability: positions before a REP4 script's first record or in a gap now take the script's periodic equivalent record when available (else the nearest shot), while covered positions still use the original `choose(d)`/`within` record. No change to covered shot selection.
- Consolidated consumption controls: Quick race's custom Tires page now has independent **Tire wear** and **Fuel consumption** rate rows (Original/Off/0.5x..10x) stored as `tire_wear_rate`/`fuel_consumption_rate`, with legacy `tire_wear` off/on/heavy migrated to Off/1x/2x. Online migrates legacy `[online] tire_wear` to `tire_wear_rate`, derives the wire on/off flag from a positive rate, and drops the old wear on/off subtitle and config key. Native Options -> Arcade hides the redundant TireDamage row; Event Creator's legacy Tire wear row is removed (files still parse). Quick race custom rates pass through `RaceStart::consumption`; quick non-custom events read `[arcade]`/`[races]`, and scripted races read `[arcade]`.
- Added the live GT4-style telemetry strip in the race HUD and B-spec Race Monitor: fuel per lap, estimated laps left on the tank, and tire wear per lap, computed from live `Session` fuel/distance/wear progress (`race/telemetry.*`, `Session::{fuel_burnt,distance_total,second_wear}`, `RaceWorld::telemetry`). Rows show `--` when a system is off or before enough distance has run.
- Verified Release `gt4r`, `gt4tool` and `gt4r_tests` builds. Focused checks all passed: `telemetry_` (1), `consumption_` (6), `replay_camera_covers` (3, including 111 circuits with 0 uncovered positions and the `ss_brooklyn` 32-car grid with 0 cars lacking a camera), `replay_view` (5), `arcade_driving_options` (1), `consumption_native_options` (1), `expanded_` (12), `qualifying_button` (1), `mod_event_opponents` (2), `net_lobby` (16), `online_lobby` (6), `menu_option` (8), `quick` (3 run, 1 skipped). Full no-disc suite: **554 run, 708 skipped, the same 11 known failures** in `input_two_simulated_devices` / `input_simulated_devices`.
- Isolated `GT4R_DATA_DIR` runtime checks under `%LOCALAPPDATA%/Temp/opencode/refinement-runtime` and `migration-runtime` (live install/saves untouched): custom race with 2x/2x showed the telemetry strip (`FUEL 0.23 L/lap`, `RANGE 349.1 laps`, `TYRE 0.25 %/lap`), a scripted race showed `1.18 L/lap / 67.9 laps / 0.64 %/lap`, the B-spec Race Monitor showed the strip, the Tires page showed Tire wear 2x / Fuel consumption Off, legacy `tire_wear = heavy` migrated to `tire_wear_rate = 2` with `fuel_consumption_rate = original`, and the 32-car `ss_brooklyn` B-spec TV run showed a trackside shot after selecting a rear-grid car. Screenshots and logs: `telemetry*.png`, `monitor2.png`, `tires.png`, `camera_p7.png`, `gt4r.log`.
- Ruled out changing covered REP4 shots, keeping the legacy Off/On/Heavy UI, or treating telemetry as recorded replay data (hidden in replays). Open: other discs/locales, long endurance/pit-refill telemetry behavior, and wider track/vehicle runtime checks; the monitor strip overlays the top-right movie panel slightly. Changes remain local/uncommitted; no engine, PS2 ISO or live save edits.
- Files: `src/gt4r/race/{replay_script.cpp,telemetry.h,telemetry.cpp,consumption.h}`, `src/gt4r/sim/session.h`, `src/gt4r/app/{app.h,screen_race.cpp,screen_quick_race.cpp,screen_online_lobby.cpp,screen_online.cpp,screen_event_creator.cpp,consumption_options.h,race_world.h,race_world.cpp,race_hud.h,race_hud.cpp}`, `tests/{test_replay_view.cpp,test_consumption.cpp,test_consumption_options.cpp,test_telemetry.cpp}`, docs and this journal.

## 2026-12-24 — Checkpoint the expanded-event refinements for publication

- User requested stopping feature work and committing/pushing the accumulated refinements to `luxsolari/GT4-lux`, branch `32car-ui`.
- Checkpoint includes the category-sized career fields, removal of the global GT field override, actual-place award displays, grounded/aligned expanded grids, optional qualifying, field-sized pit capacity/queue fixes, and created-event identity/opponent previews described below.
- Verification retained from the preceding entries: Release app/tool/tests built; **49 targeted tests passed**, **446 career race rounds** checked, six category launches inspected, prior 64-circuit pit-layout survey and Tsukuba/Mini pit-service/checkpoint checks passed. Full no-disc suite retains the **11 known input failures**. Publication checks: fetched `origin`, confirmed local/remote branch tips matched before committing, inspected the changed-file list, and passed `git diff --check`.
- Publication target is `origin/32car-ui` (`https://github.com/luxsolari/GT4-lux.git`). The engine remains clean at the already-published `d7f45ad6`; no engine commit is needed.
- Open: other-disc coverage, full-duration endurance and broader vehicle/track/network playtesting, plus the existing input/snapshot gaps recorded below. Files: `src/gt4r/{app,formats/db,menu,race,sim}/`, the corresponding regression tests, `docs/PLAYING.md`, and this journal.

## 2026-12-24 — Category-sized GT career fields

- User requested total fields of Beginner 8–10, Professional 16, Extreme 24, Endurance 32, National 10–20 by difficulty/license, and One-make 10.
- Read the disc's actual `EventData` lists from `projects/gtmode/gtmode.adc`, following the existing read-only `DealerLists` bytecode-inspection pattern. Ruled out race-code prefixes: Spec II puts `ex_premium` in Professional, `pr_gtworld` in Extreme, and `jp_jgtc300/500` in National. No third-party script source was copied into the repository.
- `EventFields` assigns one count to each event/series. Beginner: start at 8, +1 for B/90% corner pace, +2 for A-or-higher/95%-or-higher (take the larger increment). National: 10 + two per license tier, +1 above 95% corner pace or +2 at/above 100%, capped at 20. Use the strongest license/AI corner setting across the event's race rows; skip placeholder series-header settings. Fixed categories use their requested counts.
- The lazy `SpecDb::event_field` catalogue feeds race setup/preview grids and native entry-count/reward previews. Raw RACE bytes remain intact, preserving the original field as the square-root reward baseline. Created events retain their explicit fields; existing championship entrants and explicit requests take precedence. Unclassified events retain their original rules.
- Spec II catalogue verification: **446 categorized race rounds** checked against the running menu's own event lists, including each category, consistent round counts, drawn entrants, native `entry_num`, raw-row preservation and winning-prize previews. Initial **2 tests passed** (`category-fields-catalog.log`). The first build regenerated the Visual Studio project list but ran a stale test binary (**0 tests**); a second build compiled the newly discovered files and ran the actual checks (`category-fields-{build,catalog-build}.log`).
- Assigned examples: Sunday Cup 8; FF/FR/4WD 9; MR/K-Car/Spider/Wagon 10; 1000 Miles! 10; Japan Championship 15; GT300 18; GT500/DTM 20. Whole-event counts also cover mixed-course championships.
- Updated original-machine grid-reference fixtures to request six cars explicitly, keeping their original draw/paint/random-state assertions. The all-event survey checks authored slots against the authored grid and category fields against expandable course capacity. Added kept-championship checks for existing 6/22/32-car series and updated reward previews to the new category field.
- Built Release app/tool/tests (`category-fields-final-build.log`). Isolated rebuilt-app launches for all six categories produced **8/16/24/32/20/10 cars** and **4/8/12/16/10/5 pit boxes**, each exit 0. Logs/images: `category-fields-{beginner8,professional16,extreme24,endurance32,national20,onemake10}.{log,png}` under the OpenCode temporary folder. Inspected all six pre-race screenshots. Reused only the isolated `award-rank-runtime` data; stale GT field=22 remained inert.
- The first broader run had one outdated fixture: a custom-points test assumed an implicit six-car Sunday Cup preview. It now explicitly tests a six-car result, preserving its custom-table-versus-default-curve assertion, while the catalogue test checks category-sized native points previews across all 446 rounds. Failed pass retained in `category-fields-regression.log`.
- Final targeted Spec II suite: **49 run, 0 skipped, 0 failed checks** (`category-fields-final-regression.log`, build `category-fields-final-check-build.log`). Includes all-event equipment/grid validation, native grid-reference draws, expanded results/rewards, custom events, qualifying/consumption, and kept championships. Full no-disc suite: **551 run, 706 skipped, the same 11 known simulated-input failures** (`category-fields-full-tests.log`); only the two disc-backed test assertions above changed afterward.
- Open: other-disc catalogue coverage and full-duration endurance playtesting. `git diff --check` passed; engine worktree remains clean. No live save/config edits or publication; all refinements remain local/uncommitted.
- Files: `formats/db/{event_fields.*,specdb.*,race_events.*}`, `menu/game_race.cpp`, `tests/{test_event_fields,test_rewards_disc,test_ai_grid,test_events_disc,test_mod_events}.cpp`, `docs/PLAYING.md`.

## 2026-12-24 — Remove the global GT field override and correct expanded-field award positions

- User requested removal of the confusing field-size setting and reported a P6 award after finishing P13 in a 22-car Sunday Cup race. Clarified that this was the only global GT field control; user chose **event-defined fields**, rather than moving the control or always expanding stock events.
- Removed the Views & replays row, the `[races] field_size` launch override, and its preview-only `GameState` field/config reads. Old config values are inert. Ordinary GT entries and reward previews now follow their event's count/course capacity; Arcade, explicit custom grids, created events and kept championships retain their existing field sources. Updated `docs/PLAYING.md`.
- Reproduced the reported award with the actual Spec II prize-page scripts and an injected P13/22 Sunday Cup result. The page said **6th** and showed rank **6**, but both the wallet and career prize total increased by the calculated P13 amount, **1,422 credits** (`award-rank-repro.log`, two failed display assertions). Ruled out a P6 credit deposit in this reproduced case; the six-widget `MQuickWork` adapter was truncating the award's position.
- Event/championship PrizeRoot pages now read the full finishing position. Before initialization, their existing ordinal/model lookup tables are extended through P32; authored translations are retained, missing English ordinals supplied, and retail non-podium model entries reused. Other native six-row pages retain their adapter. The credit formula is unchanged.
- Added 22 real-script award cases across ordinary events and championships: six-car P1/P6, seven-car P7, P13/22, and expanded P11/P12/P21/P22/P23/P31/P32. Checked rank text/ordinal, the animation's prize amount, exact wallet/career increments, waiting for explicit confirmation, no duplicate payment, and return to the ordinary grid adapter. Updated prospective-prize checks to reject a previous expanded race's count.
- Release app/tool/tests built (`award-rank-app-build.log`, `award-rank-final-tests-build.log`). Final targeted Spec II suite: **45 run, 0 skipped, 0 failed checks**, covering rewards, native result paging, Arcade options, custom events, qualifying, consumption, expanded/kept championships and the native Synthesizer prize formula (`award-rank-regression.log`). Full no-disc suite: **550 run, 705 skipped, the same 11 failures in `input_two_simulated_devices` / `input_simulated_devices`** (`award-rank-full-tests.log`).
- User closed the running game for replacement of `build/Release/gt4r.exe`. Isolated rebuilt-app checks under `%LOCALAPPDATA%/Temp/opencode/award-rank-runtime` retained stale `[races] field_size=22` and selected `[arcade] field_size=32`: Sunday Cup opened with **6 cars / 6 boxes**, Arcade with **32 cars / 16 boxes**. Inspected `award-rank-settings.png` (removed row), `award-rank-native-field.png` and `award-rank-arcade-field.png`; each run exited 0 with matching `.log` evidence. Source search finds no remaining global GT-field reader; `git diff --check` passed.
- Open: other-disc/localized award rendering and wider full-race playtesting. No live save/config edits or publication; changes remain local/uncommitted alongside preceding refinements. Files: `app/{screen_settings,screen_menu_viewer,screen_race}.cpp`, `menu/{game.h,game_race.cpp,race_natives.*,runtime.cpp}`, `race/arcade_options.h`, `tests/{test_rewards_disc,test_mod_events}.cpp`, `docs/PLAYING.md`.

## 2026-12-24 — Field-sized pit-service capacity

- User requested exactly `ceil(field_size / 2)` service slots whenever the field exceeds six cars. This supersedes the shared-six-box design above: 7–8 entrants use four slots, 26 use thirteen, and 31–32 use sixteen; six or fewer retain the native layout.
- Reproduced the old capacity limit by checking the distinct assigned boxes in a 32-car field: only six, rather than sixteen (`pit-capacity-repro.log`).
- `CourseLines` now prepares a field-sized service layout after reading the native lines. It preserves entry routing and the final exit controls, fits grounded pit-slot centres along/around the existing service corridor, samples a 6 m x 2.5 m footprint, and requires at least 7.5 m between centres. A short service strip may use more of the existing departure lane by moving its merge point. Explicit box-count metadata avoids treating extra exit-control points as service slots (e.g. Laguna's thirteen-point line).
- Shared the field size across `Field`, `StartCourse`, `Session::open` and the headless runner. Pit starts, service assignment and crew/gantry placement use the same generated slots. Capacity remains setup-derived for checkpoint reconstruction.
- Field-size cache replacement is exception-safe: a failed replacement retains its previous ground and lines. The final geometry check exercises six-to-expanded resizing and a rejected unsupported size before using the retained layout. Focused cache/count/layout checks: **3 run, 0 failures**, including the 64-circuit survey (`pit-capacity-cache-check.log`).
- Initial layouts passed the eight-course/count matrix but failed on nine of 64 full-size circuits with pit data. Following only the parallel pit-lane arc introduced additional failures, so the fitter now tries authored routing, service-strip tangents/curvature and the parallel lane, with the same geometry checks. Departure-lane extension resolved the tight New York/Kashiwa layouts; a 7.75 m nominal pitch and adequate approach margin resolved reverse Paris/Beginner Course. Final geometry survey: **all 64 produce sixteen slots for 32 cars** (`pit-capacity-layout-spacing.log`); counts 6/7/8/9/12/13/26/31/32 also passed on eight layouts.
- First functional stress passed: all 32 cars completed tires/fuel/exit in **207.0 simulated seconds**, with **15 simultaneously in service**, compared with the prior six-box run's 300.2 s (`pit-capacity-stress-first.log`). Reservations now begin at pit entry, allowing a queue upstream of a short service stretch. This refinement initially exposed sixteen missed services at Tsukuba: cars with pending reservations were incorrectly preserving an off-lane contact flag while still driving. Contact flags now remain held only during an actual physical hold (`pit-capacity-queue-stress.log` records the failed pass).
- Final focused checks after that correction: **3 run, 0 skipped, 0 failures** (`pit-capacity-final-stress.log`). All 32 cars received four tires, reached full fuel and returned to racing without lost-ground failures: **Tsukuba 207.0 s / peak 15 simultaneous services; Mini 169.8 s / peak 16**. Six-car comparisons passed at 141.4 / 119.1 s. Occupied-pit checkpoint continuation matched **120 steps exactly on both courses**, including the new high-numbered slots.
- Isolated app runs reported **16 boxes / 32 cars** and **13 boxes / 26 cars**; both passed their 120-step capture/install checks (`pit-capacity-runtime{32,26}.log`). Final Release app/tool/test build: `pit-capacity-final-build.log`. Broader regression suite: **35 run, 0 skipped, 0 failures**; no-disc suite: **550 run, 704 skipped, the same 11 input failures** (`pit-capacity-final-{regression,full-tests}.log`). The final one-line contact-flag correction was then rechecked by the focused three-test run above.
- Open: wider vehicle/track driving coverage and WAN pit congestion. No live installation/save edits or publication; changes remain uncommitted. Files: `sim/ai/{course_lines,drivers,pit_stops}.*`, `sim/{session.cpp,ai/run.cpp}`, `race/race_start.*`, `app/race_world.cpp`, `tests/test_ai_pits.cpp`, `docs/PLAYING.md`.

## 2026-12-24 — Grid-heading alignment and optional qualifying

- User reported some cars facing outward on standing grids and requested that Entry open the pre-race screen instead of immediately starting qualifying.
- Added a real-disc heading check against the authored driving line. The previous road-support checks had not checked direction: extra-grid errors reached 35.28 degrees at Mini, 24.59 at Laguna and 30.95 at reverse Mini (`grid-heading-repro.log`, 15 failed checks with the initial 15-degree tolerance).
- Ruled out heading inferred from checkpoint normals, sampled paved-width centres and checkpoint middle chords. These still missed tight bends (21–34 degrees); paved-centre sampling also jumped at a junction, producing a 72.89-degree error and a surface-check failure. These experimental heading sources were removed.
- Overflow slots now use the course's authored driving arcs at the candidate's actual road distance. Setup-only `Session::Options::grid_lines` is supplied by `Session::open`, the headless field runner and `RaceWorld`/`StartCourse`; the session does not retain the pointer. Native grid places retain their authored poses; missing driving-line data falls back to the gate normal.
- Found a second mismatch: native standing-grid coordinates anchor the nose, but the generated footprint described the body centre. Returning a nose anchor ahead of the validated centre removes the backward displacement and its residual heading error. The eight-layout check now prints **0.00 degrees** for every maximum (rounded), with a **0.1-degree** assertion and all wheel/road/pit-surface checks passing (`grid-heading-anchor-check.log`).
- Removed automatic qualifying on initial Entry and subsequent championship rounds. The native pre-race page now opens first for GT events, Custom race and Arcade; Start uses the displayed grid, while Free Qualify runs only when selected. Updated the related help/documentation and added a log of explicit selection.
- Extended the native button test to activate Start and Qualifying separately in Arcade and GT pages. Its first assertion incorrectly expected an empty idle command; the native sentinel is `COMMAND_NOTHING`. Corrected that fixture and reran it: **1 run, 0 failures** (`heading-qualify-button-final.log`). The earlier 33-test run had only those four fixture checks failing; its full no-disc run retained the same 11 input failures.
- Isolated copy of the user's 26-car event/save: Entry held on the pre-race page, Start skipped qualifying and began the three-lap race, and the timing-board button explicitly entered Free Qualify. Inspected `qualify-choice-{prerace,skip,button,explicit}.png`; logs `qualify-choice-{skip,explicit}.log`. Some fast scripted navigation attempts landed on the title's credits page; these were not race evidence. Normal-paced navigation verified the explicit qualifying path.
- Built Release `gt4r`, `gt4tool`, `gt4r_tests` (`heading-qualify-final-anchor-build.log`). Inspected the 32-car Mini grid through countdown and launch (`grid-heading-mini32.png`, `grid-heading-mini-running.png`); its app capture/install matched the next 120 steps exactly (`grid-heading-mini-runtime.log`). Final post-anchor regressions: **35 run, 0 skipped, 0 failed checks**. Full no-disc suite: **550 run, 702 skipped, the same 11 known input failures** (`heading-qualify-final-{regression,full-tests}.log`). All 32 cars completed the pit-service stress in 300.2 simulated seconds, including queued checkpoint continuation.
- Open: other discs, circuit/car combinations and WAN cases retain the previous entries' coverage gaps. Changes remain local/uncommitted alongside the earlier refinements. Runtime copies stayed under the OpenCode temporary directory; live installation and saves were not edited. The user's next request is to size service boxes to half the expanded field, rounded up.
- Files: `sim/session.*`, `sim/ai/run.cpp`, `race/race_start.cpp`, `app/{race_world,screen_race,screen_quick_race}.cpp`, `app/app.h`, `tests/{test_sim_start,test_ai_pits,test_qualifying_button}.cpp`, `docs/PLAYING.md`.

## 2026-12-24 — Expanded-grid road placement, launch steering and pit service

- Investigated off-track standing starts, pit-lane drive-throughs instead of service, and rear cars disappearing below the road. Prior event/UI changes remain local alongside this work.
- Reproduced count-dependent defects on Spec II: straight-line grid extrapolation put Tsukuba cars 21–32 and Autumn Ring Mini cars 23–32 over no road; `8 - car_index` assigned entry markers and then negative pit-box indices beyond the original six cars. Initial disc-backed regression reported 52 failed checks before a mistaken raw course name stopped it. The fixtures initially skipped Spec II through reference-disc-only helpers, then used two incorrect raw Fuji names (`fuji`, `fuji_90s`); explicitly selecting Spec II and listing its `crs/` directory resolved those fixture errors (`fisco`).
- Overflow standing places now follow the road's gates backward from the native grid, alternate sides, and check the vehicle footprint/height before use. Paved pit lanes are excluded from the road-width query. Invalid geometry is rejected instead of placing a car above no road. The first attempt fixed Tsukuba's missing floor but selected Mini's adjacent pit lane; the added surface exclusion and pit-wheel assertions caught that distinction.
- Expanded entrants share the six valid service points. Reservations, queued-car braking and front-of-queue allocation let cars wait before the boxes without advancing tire/fuel service. The queue sits down the entry lane, away from its entry bend; drivers keep lane steering while braking. The queue sentinel and reservations use existing serialized pit-car fields.
- Stress iterations exposed real follow-on failures: native pit idle opens the clutch without braking, stopping a queue at the entry bend causes aborted visits, and releasing by car index can send a rear car into a stopped rival. Missed-service counts fell from 12/11 through 5/4 as these were corrected. The remaining four cars (indices 19/21/23/25) entered the pit exit unasked 4.38–4.90 s after launch, independently reproduced in a no-pit-request run.
- Native launch AI adds up to 200 m of look-ahead assuming a short, straight grid. Expanded fields can start in the preceding bend; they now use ordinary corner look-ahead there. This removed the four unintended early pit entries. One compile check caught an explicit host-float-to-EE-float conversion needed by `mode_at`; corrected before running the final checks.
- Final physical stress: **2 run, 0 skipped, 0 failures** (`field-physics-final-stress.log`). All six cars completed tires/fuel/exit in 141.4 simulated seconds; all 32 in **300.4 seconds**. Each car received four new tires, reached its 80-litre tank capacity and returned to racing; every car's below-road/lost-ground check stayed clear. Capturing, encoding, restoring and continuing an occupied pit queue matched the next **120 steps bit for bit**.
- Grid coverage: six and 32 entrants on **Tsukuba, Autumn Ring Mini, Laguna Seca, Suzuka, Fuji (`fisco`), Mid-Field, reverse Mini and reverse Mid-Field**. All wheels found paved non-pit ground. Broader final disc suite: **34 run, 1 skipped, 0 failed checks**, including these layouts, valid pit boxes, original pit-flow logic, consumption, native results/qualifying, custom events and live snapshot restoration (`field-physics-final-regression.log`). Full no-disc suite: **550 run, 701 skipped, the same 11 baseline failures in the two simulated-input tests** (`field-physics-final-full-tests.log`).
- Built Release `gt4r`, `gt4tool`, `gt4r_tests` (`field-physics-final-build.log`). Isolated mixed-car 32-entry standing-start smoke with 2x tires / 5x fuel exited normally and passed a separate 120-step app capture/install check. Inspected `field-physics-standing32.png` and `field-physics-launch32.png`; log `field-physics-standing-runtime.log`. An earlier scripted smoke inherited a rolling start; the final run explicitly used `start=10`, and only that run is the standing-start evidence.
- Ruled out simply raising grid/box indices or inventing extra physical pit stalls. The six-entry collision-pair cache already has a bounds-checked computed fallback for additional cars; no evidence justified changing its snapshot layout. Open: other circuit/car combinations, long races on other layouts, other disc releases and multi-machine pit congestion. Runtime files stayed under `%LOCALAPPDATA%/Temp/opencode/field-physics-runtime`; live installation/saves/mods were not edited. Changes are local, uncommitted and unpublished.
- Files: `sim/session.cpp`, `sim/ground.*`, `sim/ai/{course_lines,drivers,pit_flow,pit_stops}.*`, `race/race_start.cpp`, `tests/test_sim_start.cpp`, `tests/test_ai_pits.cpp`, `docs/PLAYING.md`.

## 2026-12-24 — Clarify created-event identity and restore Spec II opponent previews

- Investigated the user's `my_events/my_event_1.ini` through the native Beginner Events route. Initially it declared five opponents despite a 25-model pool; during this session the user changed it to 25 opponents, standing starts, qualifying On and description `test`. Copied the newer event, mods and career into `%LOCALAPPDATA%/Temp/opencode/event-polish-runtime` for visual/runtime checks.
- The menu handoff selects the custom race, not Sunday Cup. The loader intentionally borrowed its base race's flyer, and an empty description fell through to the untranslated series ID. Added a neutral title banner drawn with native fonts for events without an authored picture, retaining the base image's layout dimensions. Empty descriptions now display `Custom event.`.
- Spec II's Typical Opponents button requests a static disc text file; created events had none. The runtime reader now supplies that file from the selected race's resolved opponent pool, with player-relative Same car/Same class rules evaluated against the entering car. Duplicate models appear once; a solo race and a missing entering car receive explanatory text. Authored/disc text files retain precedence.
- Event Creator distinguishes **Opponent pool** candidates from **Racing you** opponents, shows **Total field** including the player, and includes the field count in each race's summary. Updated existing playing documentation, including stale five-opponent/default-points descriptions.
- Added native-menu regressions for single created races with six and 32 cars, title/description, opponent popup, course/laps/prize row and the custom race request. Added per-race pool, duplicate-model, Same car, Same class, changed entering car and zero-opponent popup checks. The original Spec II event-window check also passes.
- Broader disc-backed checks exposed an older championship fixture mismatch: `cars = 5` declares six total, while it supplied five result rows and expected unscaled rewards. Changed that fixture to four opponents, asserted both native rows contain five entrants, and kept the unused Grid6/re-entry/resume coverage. No reward formula changed.
- Verified Release `gt4r`, `gt4tool`, `gt4r_tests` builds. Final targeted Spec II suite: **30 run, 0 skipped, 0 failed checks** (`event-polish-final-regression.log`). Full no-disc suite: **550 run, 697 skipped, the same 11 failures in the two simulated-input tests** (`event-polish-full-tests.log`). `git diff --check` passed.
- Isolated runtime: inspected the named banner, the popup containing the user's 25 candidate models, and editor controls showing 25 opponents / 26 total / Standing / Qualifying On. Normal hall navigation launched `am_x_my_events_my_event_1_0001`, logged the 25 selected opponents, `player 26 of 26` and `a Free Qualify first`, and exited normally. Evidence: `event-polish-career-launch.log`, `event-polish-banner-final.png`, `event-polish-opponents-final.png`, `event-polish-qualifying.png`, `event-polish-editor-{summary,field}.png`. An earlier popup-close/navigation attempt did not launch; the later separate hall-to-race run is the launch evidence.
- Ruled out a Sunday Cup race-code substitution and pool length as a field-size setting. Open: broader/full-race playtesting and other-disc/localized banner coverage; the generic native hall ticket remains when no ticket image is supplied. Changes and rebuilt executable are local, not committed or published. Live install/save/mod files were read/copied, not edited; no PS2 work in this pass.
- Files: `app/menu_page_drawer.h`, `app/screen_event_creator.cpp`, `menu/{mod_event_lists,game_natives}.cpp`, `menu/game_internal.h`, `tests/test_mod_events.cpp`, `tests/test_menu_run_loop.cpp`, `docs/PLAYING.md`.

## 2026-12-24 — Refresh both upstreams, rebuild and reassess PS2 scope

- Committed the pending PS2 investigation log as `4399a1f9`, then saved `backup/32car-ui-before-upstream-refresh-20261224`. Synced GT4-lux/master and local master to upstream `88dc9376` (23 new commits). Synced GT3-lux/master and its local master to upstream `2a80d9a`.
- Merged current GT3 upstream into `gt4r-expanded-event-rules` as `428b29c`, retaining its event-rule extensions; backup is `backup/gt4r-expanded-event-rules-before-refresh-20261224` at `d493bd6`. Unlike the earlier pin-only integration, this refresh includes current engine master, including clipping/Android fixes beyond GT4 upstream's `6607931` pin.
- Merged GT4 upstream as `1331124a`. Git could not automatically resolve the submodule history; verified the selected engine contains both `6607931` and the old custom `d493bd6`, then staged it explicitly. Resolved the Event Creator prize-description conflict by keeping both the adaptive cash-ladder explanation and upstream's new prize-roulette behavior. Reviewed the remaining custom event, qualifying and reward deltas.
- Imports: mouse steering and mouse-pedal handling, resolution pixel labels, prize-car roulette, mod-maker dealer pictures and four-wheel GLB rims; engine imports include the voice mixer, per-player rumble, guard-band clipping and platform fixes. No custom gameplay feature was intentionally removed.
- Built Release `gt4r`, `gt4tool`, and `gt4r_tests`. GT4 targeted Spec II suite: **28 run, 0 skipped, 0 failed checks**, including new roulette/maker/wheel/input/resolution checks and existing expanded fields, qualifying, consumption and rewards. Full no-disc suite: **550 run, 695 skipped, 11 baseline input failures**, still the same two simulated-device tests. Logs: `upstream-refresh-build.log`, `upstream-refresh-targeted-tests.log`, `upstream-refresh-full-tests.log`.
- Independently built the engine's official `gt3r_tests` target in `%LOCALAPPDATA%/Temp/opencode/gt3-lux-upstream-build`, using separate build outputs and the existing dependency source checkouts. Mixer, clipping, rumble, mouse settings and event-format checks: **19 passed, 12 GT3-disc tests skipped, 0 failures** (`engine-refresh-targeted-tests.log`). A standalone GT3 game playthrough was not run.
- Isolated 32-car Sunday Cup smoke with 0.5x tires / 5x fuel exited normally; capture/install matched the following 120 steps bit for bit. Inspected `upstream-refresh-grid32.png` and `upstream-refresh-race32.png`. Runtime files stayed in `upstream-refresh-runtime`; native ISO files were not involved.
- Published the engine with its verification log at `d7f45ad6`, then pinned/published it from GT4 in `08bfdde1`. Updated the independent remote verification checkout by fast-forward and recursive submodule update: it fetched the new engine directly from GT3-lux and was clean at the same parent/engine commits. Both working branches contain their synchronized upstream master; ordinary pushes preserved history.
- Reassessment: the updated CMake targets/platform documentation still describe the modern-host C++20/SDL application. These updates supply no PS2-native build target or native 32-entry conversion. A separate six-car Spec II backport remains the practical initial scope; original-hardware 32-car work and native testing remain open. The separate baseline ISO is still not a modified build.
- Files: the upstream changes across 37 GT4 paths and 17 engine paths, engine pin, `app/screen_event_creator.cpp` conflict resolution, both journals. Existing licensing/attribution is retained.

## 2026-12-24 — Investigate a separate PS2 Spec II image

- User requested the offline fork changes, including 32 cars, in a separate image for original PS2 hardware. This is blocked at the native-engine backport; no modified/32-car ISO was produced.
- Prepared the public GPL-3.0 Spec II script source at `%LOCALAPPDATA%/Temp/opencode/gt4-ps2-native-work/OpenAdhoc-GT4SpecII`, commit `a0f6fde67e7a341e687aa74aae46ed234f849bf4`, with a separate research journal. Source-to-1.10 binary matching remains unverified.
- Checked actual script/native boundaries: native course limits and entry setters, six grid widgets in championship pages, six-entry original championship saves. Public retail decompilation confirms six-entry championship initialization and six-element ranking buffers; its addresses were not treated as Spec II patch addresses. The host C++ expansion and PC companion-save mechanism cannot simply be included in an ISO.
- Created `E:\Console games\GT4-lux-PS2\GT4 Spec II 1.10 - BASELINE UNMODIFIED.iso`, 3,683,418,112 bytes. Source hash before copying, copy hash, and source hash afterward all matched SHA-256 `6A3484B9672C10A92154ECEE6FAA5BBCFD4ED8CD538D8283E429C3FE6E1704B2`. The original ISO was not changed.
- Reviewed native script/hook and ISO/volume tooling documentation. No executable decryption or rebuilding was performed. No online changes were ported. No PS2 boot/performance test was possible with the current setup.
- Open: an implemented native 32-entry engine, UI, replay and save conversion, matched to Spec II 1.10, followed by PS2 testing. Ruled out a count-only patch or labeling the baseline as a modified build. PC gameplay code is untouched; this log is the only change in the PC repository.

## 2026-12-24 — Move development to GT4-lux and synchronize upstream

- Repointed local `origin` to `https://github.com/luxsolari/GT4-lux.git`; retained `https://github.com/matt-pulsipher/GT4-revisited.git` as `upstream`. Local push default and GitHub CLI default now use the fork. `32car-ui` tracks `origin/32car-ui`; local `master` tracks `origin/master`.
- Saved `backup/32car-ui-before-fork-sync-20261224` at `8f399411`. Synced the fork's master and fast-forwarded local master. Upstream advanced during the operation: merged the Spec II online camera/assist fixes through `3dd29251` as `da287df7`, then the Android/Quest SDL Vulkan synchronization fix through `4f30e226` as `6b0beed2`. Both master refs and upstream/master were verified at `4f30e226`; the development branch contains that head.
- Resolved two conflicting hunks in `app/screen_online_lobby.cpp`: retained the fuel-consumption row in both lobby layouts and added upstream's Spec II Driving assists row. Reviewed the merged online launch path, which now copies the player's options and Spec II switches via `RaceStart::online_game`, alongside the fork's host consumption rules and expanded fields.
- The custom engine commit was local-only. With user approval, created `luxsolari/GT3-lux`, retained its original remote as upstream, and published `gt4r-expanded-event-rules` at `d493bd6` (the existing event-format changes plus its fork-routing journal entry). Updated `.gitmodules` and the parent pin in `40777cb5`, and synchronized the local submodule URL. Kept the engine code on GT4 upstream's tested `31db4682` baseline rather than substituting GT3's independently newer master.
- Pushed `32car-ui` to GT4-lux at `40777cb5` and verified the remote ref. A fresh shallow recursive checkout fetched the parent and pinned engine directly from the two GitHub forks, with no local object references: `%LOCALAPPDATA%/Temp/opencode/gt4-lux-remote-check-20261224`. The checkout was clean; engine HEAD was exactly `d493bd62a1966debe62f08102a9011920f9a511a`. Log: `fork-sync-remote-clone.log`.
- Verification: Release `gt4r`, `gt4tool`, and `gt4r_tests` builds; targeted Spec II suite **28 run, 0 skipped, 0 failed checks**, covering upstream online settings/assists plus expanded grids, consumption, event rules, qualifying, rewards and result paging. Full no-disc suite **547 run, 691 skipped, 11 known input failures**, still only the two simulated-device tests. Logs: `fork-sync-build.log`, `fork-sync-targeted-tests.log`, `fork-sync-full-tests.log`.
- Isolated Online lobby smoke exited 0. Inspected `fork-sync-online-controls.png`: tire wear 2x, fuel 3x and the merged Driving assists control (ASM Off/On, TCS On) are visible together. Data stayed under `fork-sync-runtime`; the live installation and save folder were not used.
- Open: Android/Quest changes were reviewed but not built on this Windows host; existing broader playtesting and input-test gaps remain below. Used normal merges and fast-forward master synchronization to preserve history. Files: `.gitmodules`, engine pin/journal, upstream's 14 changed paths, particularly `app/screen_online_lobby.cpp`, `app/screen_race.cpp`, `net/car_choice.*`, `menu/game_network.*`, and `android/fetch-sdl.sh`.

## 2026-12-24 — Field-sized championship points and career rewards

- User chose podium-weighted championship points, moderate square-root reward scaling relative to the event's original field, and the existing 200-point ordinary A-spec ceiling. Automatic championship scoring now covers `ceil(field / 2)` places, ending at one point. A 32-car field scores 25/20/18/16/14/12/10/9/8/7/6/5/4/3/2/1, then zero. Smaller fields use descending one-point steps plus the same front bonuses (9/5/4/3/2/1), except the final scoring place is always one; six cars score 12/7/1. Explicit custom championship tables still take precedence.
- Credits stretch the original prize ladder across the actual finishing positions and apply `sqrt(actual/original)`; the championship winner's cash bonus uses the same multiplier. A 5,000-credit six-car win becomes 11,547 at 32 cars; the final 100-credit slot becomes 231. Native previews receive the configured GT field, and active result/prize pages use the actual field. Fixed license/mission rewards keep their rules. Created events use their authored grid as the baseline and their six-slot ladder for expanded payouts.
- Cash calculation now receives the actual finish position, removing the old P16 clamp from awards to P17–P32. The legacy diary/record representation is still separate. Championship winner comparison uses actual entrants rather than padding a small field with six phantom scores.
- A-spec keeps the existing strength calculation and win requirements, then scales the offered score within 200 (60 → 139 for six-to-32). The native best-score record remains within its existing byte; mission scores retain their fixed rule. B-spec scales only positive new book/track-mark gains after the native win doubling, preserving accumulated experience and storage bounds; track aggregates follow the scaled marks. Tests distinguish 500 + 10 → 523 from multiplying the whole 510, and verify the doubled gain → 546.
- Event Creator calls the adaptive scheme Automatic (top half), previews the first race's actual capacity, and labels prize inputs as the base ladder. `docs/PLAYING.md` records the formulas and authored-event behavior.
- Verification: Release builds; 5 new reward tests passed, then 13 real-disc regressions passed (multi-round championships, retirement, kept fields, custom point overrides, B-spec guards, expanded saves and result confirmation). After the paging correction, the final targeted set ran **8, 0 skipped, 0 failed checks**, including the new movie paging test. Final no-disc suite: **546 run, 689 skipped, 11 baseline input failures**, in the same two simulated-device tests. Logs: `rewards-first-tests.log`, `rewards-disc-regression.log`, `rewards-final-targeted.log`, `rewards-full-suite-final.log` under the OpenCode temporary directory.
- Isolated Spec II runtime: native Drivers Point shows P1–P6 as 25/20/18/16/14/12, P13–P18 as 4/3/2/1/0/0, and P25–P30 all zero after paging. Inspected `rewards-top-fixed.png`, `rewards-cutoff-fixed.png`, `rewards-bottom-fixed.png`. The final attempted cash screenshot caught a transition; actual credit deposits are verified by the native PrizeRoot animation test, which checks the wallet change. Initial scripted Tuning GP launch stopped at its license requirement; switched to a disposable beginner championship fixture instead.
- Visual testing found a pre-existing cached `BAR.TIME.POINT` binding: changing pages refreshed names/ranks but retained the previous page's points. `refresh_result_page` now asks `getPoint` again while retaining the movie's animation; final standings request the current ranking order. The new real-disc test covers the cutoff, lower pages, returning to P1 and the short last page.
- Open: broader economy playtesting, localized/other-disc visual coverage, and full multi-round 32-car driving. Prior totals are not recalculated. Ruled out proportional 5.33x rewards and raising the A-spec cap per the user's choices; no new score save extension is required.
- Files: `race/rewards.h`, `menu/game_race.cpp`, `menu/game_bspec.*`, `menu/game.h`, `menu/game_internal.h`, `app/race_world.cpp`, `app/screen_menu_viewer.cpp`, `app/screen_event_creator.cpp`, `app/screen_race.cpp`, `race/result_pages.*`, reward/result/menu/mod tests, `docs/PLAYING.md`, `docs/formats/strobe.md`. Runtime fixtures stayed under `%LOCALAPPDATA%/Temp/opencode/rewards-runtime`; live installation and saves were not edited.

## 2026-12-24 — Independent tire-wear and fuel-consumption rates

- Added Original, Off, 0.5x, 1x, 2x, 3x, 5x and 10x independently for tires and fuel. Native Arcade Driving Options contains both rows; native Options → Arcade and Options → Race expose Arcade and GT defaults respectively. The latter pages commit only with OK and discard edits with Cancel. Online lobby Race Rules shows both rates, editable by the host and visible to guests.
- Preferences use `tire_wear_rate` / `fuel_consumption_rate` under `[arcade]`, `[races]` and `[online]`. Original keeps existing event/Arcade/online behavior. Explicit positive rates enable consumption; tire wear scales the existing event curve or uses GT4's normal LAN curve when absent. Off disables the selected consumption. Fuel scaling includes hybrids and leaves nitrous alone; pit-service speed is independent. New rate values live in the existing world-record options map for replay/checkpoint reconstruction.
- Added exact-arithmetic rate application to the simulation and copied tire multipliers into online solo predictions. Session reconstruction supplies fuel-rate constants; decoded SCAR state now preserves those constants on install. `set_run_options` recognizes rate changes and rebuilds the next run. Existing console-field/snapshot schema remains unchanged.
- Added member capability/tag `W` with validated half-unit rates. The host waits for rate support on every member when either override is explicit. Loopback test rejects an older capability, then hands identical 3x tire / 5x fuel rules and 32 entrants to both clients.
- Verified Release builds; final targeted suite **9 run, 0 skipped, 0 failed checks** (`consumption-final-tests.log`). Covers rate arithmetic and independent nitrous, native Arcade/GT controls and Cancel/OK, hybrid tank use, solo prediction copies, encoded/decoded snapshot continuation, schema stability and 32-car lobby compatibility/handoff. Final no-disc suite **543 run, 686 skipped, 11 failed checks**, solely the existing `input_two_simulated_devices` / `input_simulated_devices` failures (`consumption-full-suite-final.log`). Two optional retail reference-program comparisons skipped on Spec II in the earlier targeted run.
- Isolated UI/runtime checks: Arcade shows 32 cars with 3x tire wear and fuel Off, and launch logs both rules for 32 cars; GT native Race Settings shows 0.5x / 5x; local Online lobby shows 2x / 3x. Inspected `consumption-arcade-ui.png`, `consumption-gt-native.png`, `consumption-online-rates.png`. GT 32-car capture/install matches the next 120 steps bit for bit (`consumption-gt-check-fixed.log`). A separate Arcade save/fresh-process resume retains recorded 2x / 3x after its next-race config is changed to Off/Off; inspected `consumption-resumed32.png` and its log.
- Checks caught the taller popup being repositioned by the original script after host layout (host layout now runs before cursor placement), a namespace error in test scaffolding, and fuel constants resetting during checkpoint decoding (first post-install step diverged before the preservation fix). Initial Online navigation selected Event Creator, then the relay-entry form; corrected to local Host by address. All these UI runs used disposable `consumption-*` data folders.
- Open: WAN/full-grid driving stress, other-disc/localized layout coverage, and a separate two-pad Spec II snapshot diagnostic that diverges in steering after a codec round trip (`consumption-restore-diagnostic.log`; `InputExtra::follow_value` is not serialized and warrants investigation). The committed continuation fixture uses the supported offline field shape, one player plus a computer car; the 32-car in-app check also passes. Broader steering snapshot changes were kept out of this rate-settings task rather than changing the save format here.
- Files: `race/consumption.h`, `app/{arcade_options,consumption_options,native_option_row}.h`, `app/{screen_race,screen_menu_viewer,screen_online,screen_online_lobby,race_world}.*`, `net/{online_race,lobby}.*`, `sim/{rules_fuel,rules_hybrid,rules_wear,session,suspend_snapshot}.*`, consumption/Arcade/lobby tests, `docs/PLAYING.md`, `docs/specs/net.md`. Shared engine pin and licensing files are unchanged.

## 2026-12-24 — Native Arcade Driving Options for expanded grids

- Added Field size, Qualifying and Start position beneath the existing Driving Options controls after car/paint selection. Reused the disc's slider, dropdowns, fonts and packing; centered the taller popup above the car information line. The user identified this popup and also allowed Arcade Options; chose Driving Options because the choices belong with the current race's laps and difficulty.
- Arcade now remembers `[arcade] field_size` (total including player, default 6), `qualifying = off | on` and `place = last | pole | random` independently. The previous host setting is labeled GT Mode field size and applies to ordinary GT events/championships/practice. Existing created events and Custom race choices keep their launch rules.
- Qualifying On starts Free Qualify and enables its native action-row button afterward. Start position is disabled and shows By qualifying; with one car both controls are disabled. The original race laps stay intact. These added rows appear only for Single Race, not the shared time-trial, split-screen or LAN popup.
- Kept Arcade's qualifying choice in the race's options/world record and restored it on checkpoint resume, so changing next-race preferences does not alter a suspended run's qualifying availability.
- Verified Release `gt4r`/`gt4r_tests` builds and **12 targeted tests, 0 skipped, 0 failed checks**, including native controller traversal, slider bounds, pointer dropdown focus, cancel/reopen persistence, one-car disabling, mode scoping, random-grid permutations, qualifying precedence, existing native qualifying buttons, expanded event/ordinary grids, championship saves, network handoff and native result confirmation. Log: `%LOCALAPPDATA%/Temp/opencode/arcade-options-regression.log`. Full suite was not rerun; prior baseline input failures remain recorded below.
- Isolated end-to-end Spec II run selected 32/Random in the native popup, persisted both values, and launched at position 16/32 with the qualifying button absent. A fresh process retained the choices, enabled qualifying through the popup, ran 32 cars at Laguna Seca, and returned a lap-ranked grid (player 140.725 s, position 10). Inspected `arcade-driving-options32.png`, `arcade-driving-options-qualifying.png`, `arcade-random32-grid.png`, `arcade-qualifying32-grid.png`. Separate 32-car qualifying save/fresh-process resume retained its native button even after the isolated config was changed to qualifying Off (`arcade-qualifying32-resumed-grid.png`).
- Checks caught missing header/test fixture types and native callbacks lacking a bound receiver; corrected the callbacks to weak widget captures. The first test/runtime route selected Ford's Model T, which the disc rejects for Single Race; switched to the next car. Removed a display-only fourth dropdown choice so Off offers exactly Last/Pole/Random.
- Open: other-disc/language visual coverage. Files: `app/arcade_options.h`, `race/arcade_options.h`, `app/screen_menu_viewer.cpp`, `app/screen_race.cpp`, `app/screen_settings.cpp`, `tests/test_arcade_options.cpp`, `docs/PLAYING.md`. Runtime data stayed in isolated `arcade-options-*` folders under the OpenCode temporary directory.

## 2026-12-24 — Expanded modes, event rules, persistence and native qualifying

- Extended ordinary Arcade/GT/championship/practice field selection through Settings → Views & replays → Default field size (`[races] field_size`, 0 original, 1–32 total). Explicit Custom race grids, created events and kept championships retain their own fields. Six-car circuits expand; one/two-car course limits remain. Created-event loader and editor now accept 31 opponents and up to 32 championship point positions.
- User's live `my_event_1.ini` contained 25 pool candidates but `cars = 5`. Read it without changing it. An isolated copy with `cars = 25` launched all 25 opponents plus the player; inspected `allmode-created25-direct.png`. Initial attempts to select mod events through Quick race's catalog found no matching entries; tested the normal event launch path with `GT4R_RACE`/`solo_event` instead.
- Event Creator saves player-relative rules (`opponent_cars = model | class | listed`) instead of an editor reference car. Same class shares Custom race's showroom evaluation / road-racing selector. Actual entering car, race count and event driving rules feed launch; championships retain the generated entrants. Isolated Ford GT same-car 32-entry and Ka same-class 26-entry launches verified in logs/screenshots. Editor keyboard interaction persisted `cars = 31` and `opponent_cars = model`; fixed the side panel to describe the rule rather than misleadingly list the dormant pool.
- Extended championship entrants/paints/points survive save/load via generation-specific `series-*.gt4r` files inside the save folder, bound to the original save's key, serial, series/session and six legacy entrant records. Original payload's unused championship header marks the required extension; missing/mismatched files are refused instead of silently loading six entrants. Winner comparisons now include every entrant, and host result rows retain actual positions beyond the legacy record range.
- Online supports the shared engine's 16 human connections and 32 total cars. CPU room accounts for humans; a member capability flag blocks expanded races with older clients. Loopback test delivered the same 32-entry roster to two clients (2 humans + 30 CPUs); full-suite test filled 16 connections, rejected the 17th, then checked removal. Legacy six-seat assertions in lobby/presence tests initially failed and were updated to the new intended boundary. WAN latency/full-grid online driving has not been stress-tested.
- Removed the resume screen's 16-entry clamp. A 32-car capture/install check matched the following 120 simulation steps bit for bit. Save-and-exit of a real Custom race then resume in a fresh process displayed position 32 and all cars; inspected `custom32-resumed.png`. A preliminary empty-sequence diagnostic save was rejected by the normal resume menu as unsupported, so the real Custom race path was used. Spec II standing-start overflow now extends the grid rather than modulo-wrapping onto six slots; 32 distinct positions tested on Fuji.
- Added qualifying for created single events and a random initial place. Qualifying disables/overrides place presets; Custom race likewise supports Random and “By qualifying”. A 26-car single event ran qualifying and returned a grid ordered by measured laps (player 68.264 s → pole); random event launch logged position 17/26. Qualifying save/resume reconstructs the next race's lap/start settings; a 32-car qualifying save resumed and returned to its race grid.
- User explicitly rejected shortcut-only qualifying. Replaced L2-only access with GT4's timing-board button inside the original Arcade/GT action row. It reuses the current page's Start license checks/sound/transition, changes only the resulting command, loads the championship artwork, and supports native focus and pointer activation. Spec II test exercised both Arcade and event button pointer focus/activation; in-app keyboard activation entered Free Qualify. Moved paging hint above the grid so the native tooltip is fully visible (`qualify-native-final.png`).
- Shared engine change is confined to optional event-format metadata (`opponent_cars`, `qualifying`, `place=random`) on local branch `gt4r-expanded-event-rules`, based on upstream `31db4682`. Parent project will pin that commit. GT3 standalone behavior for these extension rules is not claimed.
- Verification: Release builds; final no-disc suite **539 run, 683 skipped, 11 baseline input failures**. Targeted Spec II/network/save tests passed (17-test capacity/persistence set, then qualification/rule tests, including `native_qualifying_button_disc` on Arcade and GT pages). Snapshots/results tests retain no-timeout confirmation behavior. Initial build caught a missing ByteReader/Writer include; corrected to `race/race_log.h`.
- Open: extended full multi-round career playthrough and WAN stress testing, other-disc visual/locale coverage, and legacy career statistics/diary encodings beyond their original place ranges. Original cash-prize tables still have six slots; custom championship points support 32. No claim that every original statistic format has been expanded.
- Files: `race/field_size.h`, `race/opponent_class.*`, `save/expanded_series.*`, `save/game_data.cpp`, `save/memory_card.cpp`, `sim/ai/grid.cpp`, `sim/session.cpp`, `menu/game*.{h,cpp}`, `net/lobby.*`, `app/qualifying_button.h`, event/race/settings/online screens and associated tests. Test data/screenshots/logs under `%LOCALAPPDATA%/Temp/opencode/`; live saves/mods left as supplied.

## 2026-12-23 — Merge current upstream master into `32car-ui`

- User authorized integration after the upstream comparison. Saved the pre-merge branch as `backup/32car-ui-before-master-20261223` at `03df6184`; merged fetched `origin/master` `367b8fb5`. Git reported no textual conflicts. Reviewed overlapping race screen, world, HUD and app changes against both parents; custom feature diff remains on top of upstream.
- Updated the clean engine submodule to upstream's pin `31db46825f39106b91b435466708c1e72323256f`. Imports include replay pit scenes/cameras, HUD/fade/icon fixes, pre-race option refresh and thermal pacing alongside our 32-car/UI changes.
- Release compilation succeeded. Initial app link failed because the user's previous `gt4r.exe` was running; user closed it, then the standard executable linked with the normal metadata check. `gt4tool` and `gt4r_tests` also built; no alternate app filename created.
- Full no-disc suite: 535 run, 680 skipped, 11 failed checks, all the same baseline failures in `input_two_simulated_devices` and `input_simulated_devices`. Targeted Spec II suite: 15 run, 3 skipped, 0 failed, covering full-field native adapter, result paging/confirmation, upstream fades/icons, Dive pit views, pit camera, lighting, thermal pacing and touch clearance. Three retail-US-specific pit tests skipped on Spec II.
- Isolated runtime checks exited 0: custom grid with 31 expert opponents, catch-up, wear and moving sunset clock; native 32-car finish results through player/last/first pages, another 20 seconds held without dismissal, explicit continue; B-spec monitor and follow change; stock six-car menu. Log confirms engine `31db4682` and car index 31 in the simulation. Visually inspected `master-grid32.png`, `master-finish-player.png`, `master-finish-wait.png`, `master-monitor32.png` and `master-grid6.png` under `%LOCALAPPDATA%/Temp/opencode/`.
- Open: existing broader 32-car mode/persistence backlog and baseline input-test failures. Retail-US-only test coverage and full pit-stop replay playthrough not claimed. No merge repair was needed based on these checks; no new features added during integration.
- Files: upstream changes across 54 paths, particularly `engine/gt3r`, `src/gt4r/app/{screen_race,race_world,race_hud}.cpp`; merge/test evidence in `master-merge-*.log` under the temporary OpenCode folder.

## 2026-12-23 — Compare the custom branch with current upstream master

- Fetched `origin/master` without merging or updating submodules; it advanced from `e260d7c8` to `367b8fb5`.
- Verified with `git rev-list --left-right --count HEAD...origin/master`: `32car-ui` at `f7f66629` has 15 unique commits; upstream has 29 unique commits (including merges). Merge base is still v0.3.0 `a4b5c70e`.
- Upstream-only changes span 54 files, including pit-stop replays, HUD/fade/render fixes and thermal pacing. Engine pins differ: ours `cf948df1`, upstream `31db4682`.
- Open: integration of current upstream and subsequent build/test verification. No integration performed: the request was a branch comparison. Relevant paths: `engine/gt3r`, `src/gt4r/app/screen_race.cpp`, `src/gt4r/app/race_world.*`, `src/gt4r/app/race_hud.cpp`.

## 2026-12-23 — Native finish results with paging and no timeout

- User playtest confirmed integrated race menus; requested replacing the separate immediate finish viewer with native GT4 results, retaining explicit dismissal rather than automatic transition after ~15 seconds.
- Removed the expanded-field full-screen viewer path. `screen_race.cpp` now runs the disc's `result.strb` for expanded fields too. Its original animated rows, car pictures, times/gaps and championship points stages use a shared six-slot page offset; player page opens first, L1/R1 or wheel pages, Cross continues through the normal native transition.
- Added `race/result_pages.*`: modifies a host-owned movie copy, replacing baked rank glyphs with two-digit-capable text in their original transforms and removing invisible timeout sprites paired with confirmation buttons. Opening wait, visible animation and buttons remain. Repeated preparation is idempotent. Missing-movie fallback is bounded to six rows.
- Verified normal Release builds of `gt4r` and `gt4r_tests`. Targeted tests with Spec II: 4 run, 0 failed (page boundaries, 6/7/32-car native movie paging, original results movie, championship first/later race confirmations). Each adapted native screen/stage held for 40 seconds without exiting; explicit confirmation advanced/exited. Short last pages restore all six slots when paging back.
- Full no-disc suite: 526 run, 679 skipped, the same 11 baseline checks failing in the two input simulation tests.
- Isolated 32-car finish smoke exited 0. Visually checked `finish-final-player.png` (player eighth highlighted), `finish-final-last.png` (31/32 with matching cars and times), `finish-final-first.png` (1–6) and `finish-final-continued.png` (normal replay transition after confirmation), under `%LOCALAPPDATA%/Temp/opencode/`. Earlier long-hold screenshot `finish-native-wait.png` verified another 20 seconds on the results page. Final run logged no camera changes from paging buttons.
- Checks caught reversed rank-frame colors (original movie uses second frame for the player) and R1 paging leaking to the underlying view controls; both corrected and verified. Initial highlight test assumed the wrong movie frame; replaced with actual drawn text/color verification.
- Open: other-disc visual checks and full end-to-end expanded championship persistence remain in the prior backlog. Native championship movie timing/confirmations tested with the real asset and synthetic board callbacks; an actual expanded multi-race campaign is not claimed.
- Files: `src/gt4r/race/result_pages.*`, `src/gt4r/app/screen_race.cpp`, `tests/test_result_pages.cpp`, `docs/PLAYING.md`, `docs/formats/strobe.md`. Ruled out restarting the whole movie to change page because it would replay the finish delay and row entrance; only displayed row bindings are refreshed. Disc assets read locally into temporary storage, not added to the repository.

## 2026-12-23 — Integrated grid paging and expanded B-spec monitor

- Standing goal confirmed by user: in-game surfaces must support up to 32 cars across racing modes, not a separate Quick race viewer.
- Replaced the automatic full-screen pre-race viewer with paging of the actual disc `Grid1`..`Grid6` widgets. L1/R1 and mouse wheel change pages while original Start/tuning/replay actions stay available. Car names, true rank, paint chips, stats, times and championship Point/Total fields are rebound. Uses the same adapter on Arcade, event and championship pages with these widgets.
- QuickWork now retains all rows and actual player index. Native script-facing counts remain six, with the legacy last-slot player mapping retained for tuning/catalog scripts. A second native row-method argument permits absolute full-field access from the host. Regression test covers all 32 row values, player at 32/8, repeated fitting and six-car behavior.
- B-spec monitor pages by the followed car's current rank, with consistent chip/sector/icon mapping. Original baked 1..6 labels are covered by true numeric positions; car identity uses starting-position numbers. All cars remain on the map, only the followed one is labelled to avoid stacked numbers.
- Added results/points/standings toggle for expanded championship finish tables (Square); compilation checked, finish-screen interaction not yet verified. An attempted scripted championship finish check stayed at the start menu; its screenshots are not evidence of points-table behavior.
- Verified standard Release `gt4r.exe` build and normal metadata check. Suite: 525 run, 677 skipped, 11 baseline input failures; new full-field native-adapter regression passes. Initial bare-runtime test failed because natives were not installed; fixed fixture to explicitly install them.
- Isolated Spec II screenshot runs exited 0: Arcade grid pages 1–6 and 31–32; injected 32-car Sunday Cup and Tuning Car GP grids displayed positions 31/32, correct player highlight, championship points column; B-spec monitor showed positions 7–12 with player #32 in position 10 and matching page icons. Inspected `event-last.png`, `championship-last.png`, `monitor32-clean.png` in `%LOCALAPPDATA%/Temp/opencode/`. These event/championship runs use explicit scripted opponents, not evidence of ordinary career field-size selection or a persisted expanded series.
- Visual checks caught an invalid font lookup string (blank labels) and overlapping map labels; corrected to the font helper's separate scale parameter and numbered only the followed marker. Initial TextFace color update used the wrong property; corrected to `text_color` and verified orange player row.
- Open next: ordinary event/Arcade field-size selection, expanded championship entrant persistence (still six in the save bridge), original finish-movie integration/points validation, suspend/resume caps, online capacity and other disc/language/touch layouts. Quick menu paging currently uses shoulder buttons or wheel, no on-screen paging buttons. No claim of all-mode end-to-end completion.
- Files: `src/gt4r/app/screen_race.cpp`, `src/gt4r/app/race_hud.*`, `src/gt4r/menu/race_natives.*`, `tests/test_menu_run.cpp`, `docs/PLAYING.md`. Ruled out repeated script onInitialize calls to refresh rows: they also restart streams and reset button focus; host widget rebinding avoids those side effects.

## 2026-12-23 — Clean rebuild with the standard executable name

- Deleted `build/` at the user's request, configured Visual Studio 2022 x64 from scratch, and built Release targets `gt4r`, `gt4tool`, and `gt4r_tests`.
- Verified `build/Release/gt4r.exe` reports revision `21c689ea`, branch `32car-ui`. Isolated Spec II 32-car grid smoke exited 0; visually inspected `clean-grid32.png` showing positions 21–32 and the highlighted player at 32. No alternate `gt4r-ui.exe` or old-running binary remains in the recreated build.
- Tests: 524 run, 677 skipped, 11 failed checks, in the same two baseline input tests (`input_two_simulated_devices`, `input_simulated_devices`).
- Open: UI work listed below remains. Ruled out stale binary ambiguity by replacing the entire build directory and checking the executable's metadata and rendered screen.
- Files: generated `build/Release/gt4r.exe`; configure/build/test logs and screenshot under `%LOCALAPPDATA%/Temp/opencode/`.

## 2026-12-23 — First full-field UI pass on `32car-ui`

- Branched from `32car` at `baeeaa83`. User confirmed the corrected 32-car Quick race runs in their manual test.
- Added a full-field pre/post-race viewer and native finish table in `src/gt4r/app/screen_race.cpp`. Twelve visible rows, true positions, player highlight, Up/Down and L1/R1 navigation, mouse wheel. The viewer opens automatically and returns to the original action menu; Select reopens it. Results use the race result board's formatted times/gaps where available.
- Verified Release compilation/link to `build/Release/gt4r-ui.exe`. Standard link was blocked by the user's running `gt4r.exe`. MSBuild alternate TargetName linked; its original post-build command checked the old filename and failed, so reran `CheckBuildInfo.cmake` explicitly against `gt4r-ui.exe` with the generated metadata and both original notice hashes; passed. Final alternate link disabled only the misdirected post-build invocation and repeated that explicit check successfully.
- Spec II isolated headless runs exited 0: 32-car grid, first/last page navigation, return to action menu and reopen; 32-car timed race advanced 10,000 steps to finish and displayed player eighth with gaps; six-car comparison displayed original GT4 menu. Screenshots under `%LOCALAPPDATA%/Temp/opencode/`: `grid32.png`, `grid-first.png`, `grid-last.png`, `legacy-menu.png`, `grid-reopen.png`, `results32.png`, `grid6-ui.png`. Visually inspected grid, first page, results and six-car comparison. Final build also hides the original menu underneath the full-field viewer.
- Open: B-spec monitor still has six rows/letters; visual styling is a native prototype, not a reconstruction of GT4's animated rows. Original action menu still uses its six-row summary. Mouse-wheel behavior compiled but not interactively exercised; mouse/touch row buttons and localization remain. Extended championships/save layout are not implemented.
- Ruled out expanding the disc movie row count alone: fixed sprites and menu scripts need navigation and rank remapping too. This pass reads the full race data instead of the truncated QuickWork projection.
- Files: `src/gt4r/app/screen_race.cpp`, `docs/PLAYING.md`.

## 2026-12-23 — Custom race 32-car grid cap fix

- Fix: `sim::ai::grid_places` for `single_race`/`practice` now uses `request.max_entry` when set instead of `min(e.grid, request.max_entry)`. The custom race's event row is `sample_entry_6` (grid 6), so the cap truncated the 31 scripted opponents to 5; the race showed only 6 cars.
- Verified: rebuilt `gt4r`; headless 32-car smoke now logs 31 `Drive: opponent` entries and `Drive: car 31's skill` (32 entries). Tests still `524 run, 677 skipped, 11 failed checks` (same input tests).
- Note: Custom race still defaults to 5 opponents (6 cars), like Arcade; Opponents must be raised to 31 in the custom race page.
- Open: in-game visual check of the 32-car grid not done.

## 2026-12-23 — Merge PR #429 (32-car custom races)

- Branch `32car` off `custom` (tag `v0.3.0`, `a4b5c70`); merged PR #429 (`e5960a18`) and resolved conflicts.
- Kept v0.3.0 features alongside PR #429: `quick_race` flag, per-event `opponents=none`, `chosen` custom-race defaults, `TextField` name entry, custom-race `None` opponent count, `arcade_paint_name`, `can_show`, mod courses, host-file options/playlist resume, HUD two-digit place with v0.3.0 opacity, `way` + skill arrays, `any_category` + `field` opponent picker, and race-record rate/tag encoding.
- Dropped PR #429's `sun_visibility` sun-overlay call; v0.3.0 already draws the sun through the occlusion-history path (`m.sun.add(... visibility(...))`), now gated on the time-of-day sun flag.
- Verified: Release build of `gt4r`, `gt4tool`, `gt4r_tests` succeeds. Tests: `524 run, 677 skipped, 11 failed checks`, all 11 in `tests/test_input.cpp` (same failures as the stock v0.3.0 build). Headless smoke against Spec II ISO started a 32-car custom race at Tsukuba (31 opponents, player 32nd) and opened the custom-race page with mixed skills, grid order, catch-up, class pool, tires/wear, and time of day; both runs exited normally.
- Open: 32-car race not yet driven to completion; no in-game UI/screenshot check; 11 pre-existing input test failures not investigated.
- Files: `src/gt4r/app/{race_hud,race_world,screen_quick_race,screen_race,world_record}.cpp`, `src/gt4r/app/{app,race_world}.h`, `src/gt4r/menu/game_opponents.cpp`, `src/gt4r/sim/ai/drivers.h`, `docs/PLAYING.md`; PR-added `src/gt4r/app/piece_pictures.*`, `src/gt4r/race/time_of_day.*`.
