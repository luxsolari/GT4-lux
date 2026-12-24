# Journal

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
