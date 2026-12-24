# Journal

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
