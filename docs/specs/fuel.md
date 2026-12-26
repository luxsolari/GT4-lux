# Fuel load: design

Status (2026-12-26): steps 1 to 5 of the order below are implemented. Step 6, the play test, is not done.

Goal: fuel is a decision the driver makes and feels, with no mode or toggle, close to Gran Turismo 4.

## What already exists

- Fuel weighs 0.74 kg a litre and is added to the mass and sprung mass (`sim/rules_fuel.cpp`).
- Manual refuelling: the pit menu's fuel choice fills the tank while the crew works; Cross or Circle stops it, and a bar shows litres / tank (`app/screen_race.cpp`, `app/race_hud.cpp`, `sim/ai/pit_flow.cpp`). Read in code, not play-tested. No work needed beyond a play test.
- 740 of the 744 stock cars are built with the same 80 L default; 4 have no tank (surveyed on Spec II 1.10).

## 1. Weight and tank size

Keep 0.74 kg/L: petrol is about 0.72 to 0.77. A racing car swings more because it carries more litres in a lighter car.

`race/fuel_tanks.cpp` lists tank sizes from published figures, each with its source. Every other car gets an **estimate by class**, which is not a figure of the real car: racing category 100 L; road, tuned and concept cars by catalog weight (under 800 kg 35 L, 900: 40, 1100: 45, 1250: 50, 1400: 60, 1600: 65, 1800: 75, else 85). Against the 17 sourced cars the weight bands are 6.1 L off on average, 23 L at worst (SLR). The estimate is coarse for rally cars, which count as racing. The four cars without a tank keep none. A sourced figure replaces the estimate by adding a row.

Consequence: a full tank stays the default, but weight and range differ from today for any car whose capacity changes.

## 2. Starting fuel

- A "Fuel" row under Weight Balance in the car's settings, opening its own dialog (`app/fuel_setup.h`): both are copies of the game's widgets. The row's icon cell is drawn from flat rectangles, since the column's icons are one picture.
- The dialog: a litres bar (1 L to the tank) and the car's weight with that fuel. OK saves, Cancel does not. Default full, remembered per car in `config.ini [start_fuel]`.
- Carried as `sim::Entry::start_litres` (0: full) in the world record (tag 3), the online lobby (tag `U`) and so in suspended races.
- Only garage cars have the row; Arcade and quick races start full.
- No front/rear split is shown in the dialog, though the sim now moves it (section 3).

## 3. Balance shift

Front share of the fuel's weight by drivetrain (our starting values; the game's data has no tank position): FR, FF and 4WD 0.2, mid-engined 0.45, rear-engined 0.85.

`sim/fuel_balance.cpp` derives the fuelled values each step from the dry ones and the litres in the tank, with the ballast's arithmetic: axle distances, rear weight share, the body's extent and drawn offset about the centre of gravity, track blend, yaw inertia and its inverse, pitch lever and pitch gain. No fuel gives the dry values bit for bit.

Left dry: centre-of-gravity height, load-transfer constants, spring preloads and static axle loads, and the collision body built at the start.

Full tank, front share dry to full: S2000 50.0 to 49.2 %, Civic 60.0 to 58.8 %, Lancer 62.0 to 60.9 %, NSX 45.0 to 45.0 % (its share equals the mid-engined value), Alpine A110 40.0 to 41.4 %. The shift is about one point. Lap times under the computer driver, 1 L against full, were too scattered to separate its effect from the weight's; the play test has to judge it.

## 4. Computer drivers

- Same capacity, weight and refuel rate as the player. Only computer-driven cars; the player's car under B-spec follows the player's choices.
- Start load (`sim/fuel_plan.cpp`): the race plus a lap, a tenth over and a litre, capped at the tank. Only on a course with a pit stop line.
- Before a lap is driven, litres a metre come from peak power and the spec's fuel rate, times 0.025 full-power seconds a metre. Over six cars on four paved courses the load always covered what was burnt; the estimate ran from 0.86 to 2.2 times the real use, so some cars start heavier than they need.
- A time limit assumes 70 m/s at the start, then the car's own average.
- At a stop: what the rest of the race takes at the car's measured rate, a tenth over, never draining what is in it. The pit need no longer asks for fuel the race will not use.
- Rules revision 1 only; nothing of it is kept in the suspend data, being derived from the session's own state.

## 5. Old recordings and the original-program checks

New tank sizes and balance change the simulation, and replays re-run it. The race record keeps a fuel-rules revision and each entry's tank (tag 3): older replays, the disc's demonstrations and `gt4r_diff` use the original rules. Online, the rules apply only when every member's game has the same revision, so a change to the table takes a new one. This is internal, not a player option.

Known limit: a replay saved only in the card format (`RPLD`) replays by the original rules, and older builds reading a new record ignore the tag and diverge.

Bumping `WorldRecord::kVersion` alone would refuse old replays instead.

## Order

1. Fuel-rules revision (so nothing later breaks replays).
2. Tank table.
3. Start load and weight readout.
4. Computer drivers.
5. Balance shift.
6. Play test, including the existing manual refuel.

## Not included

A separate fuel term in tyre wear (wheel load already carries it). Fuel weight in the Prologue step.
