# SmartQC chalk-marker arm v0.5: rechecked and fixed, working SolidWorks model, fitted into the main assembly

9 Dec 2026. Replaces v0.4 (8 Dec). Positions are in team axes: X along the machine (+ = cloth travel), Y across (0 = outer face of the drive-side rail), Z up from the table.

> **Read before printing**
> 1. **Heights now follow the team's CAD on GitHub (4 Dec).** The cloth line is Z 270.46, not 267.0. The pen head, carriage, crank, servo and pad sit 3.46 mm higher on bracket A, and A's head slot and web are 3.46 mm taller.
> 2. **Idle roller 2 must move to X 571.6** (+62.33 mm). Where the 4 Dec CAD has it (X 509.27), pad C sits on idle shaft 2. In the GitHub copy's `ASSEMBLY_main#` this move is done and held by a mate (section 6).
> 3. **DMARK depends on the pen size** (as in v0.4): the pen centre moves 0.577 mm along the cloth per 1 mm of diameter.
> 4. **Firmware rules:** never drive past PENB; always send PENA before cutting the servo power; never use the `servo_test` sketch's `[` `]` `w` keys with the horn fitted.

## 1. What the recheck found, and the fixes

| # | Found in v0.4 | Fixed in v0.5 |
|---|---|---|
| 1 | **Wrong cloth height.** v0.4 was drawn for the 22 Nov layout (cloth Z 267.0). The team's 4 Dec CAD on GitHub has it at Z 270.46. | Everything above the cloth moved up 3.46 mm. B, E and the crank keep their shapes (solid difference 0.00 mm³ after the move). A's head slot is 3.46 mm longer and its web 3.46 mm taller; C's slot is re-centred on A's inserts. |
| 2 | **Servo over-travel jammed the clamp bolt.** D's wall slot let the pen group rise only 2.45 mm. The team's `servo_test` sketch (1000–2000 µs) goes about 8° past PENB, so the bolt hit the slot end and the servo pushed the pen into the pad. | The bolt slot allows 7 mm. Going past PENB, the pen spring is now squeezed solid first (5.1 mm of give, 15.4° past PENB), with the bolt still 2.4 mm from the slot end. |
| 3 | **The same sketch drives about 37° above PENA** into the stop finger, stalling the servo against printed parts. | The guide forbids the `[` `]` `w` keys once the horn is fitted, says to find "down" with one 50 µs step, and never more than 2 × 50 µs above PENA. |
| 4 | **Fits too tight for FDM:** nut slot 0.1 mm per side, knob hex pocket 0 mm. | Nut slot 0.2 mm per side; knob pocket 0.1 mm bigger across the flats (the head is glued). |
| 5 | **Pen change relied on the carriage resting on its stop** with a 10 mm drill bit under the wheel. A limp servo's gearbox can hold the arm anywhere. | Gauge H is now a U, open at its upstream end. On the machine it slides in under the carriage from the knob end, at any carriage height from PENA to the stop. No drill bit. |
| 6 | **The guide promised the lift spring lifts the pen at power-off.** An unpowered MG996R's gearbox can hold the crank. | Reworded: the spring keeps the carriage on the crank pin with no play; the firmware must send PENA before cutting the servo power. |
| 7 | **B's print orientation** stood it on its 12 × 10 mm spring post (87 mm² on the bed, about 4400 mm² of overhang). | B prints flange-down: 7134 mm² on the bed, about 2200 mm² of overhang. |
| 8 | **SolidWorks: bolt and nut were one part**, so the knob could not screw anything, and the pen group was rigid. | Rebuilt as a working model (section 4). |
| 9 | **SolidWorks: three distance mates had landed on the wrong side.** HEAD ACROSS put the pen head 46 mm off (mirrored about A's back face), PAD HEIGHT put the pad 16.9 mm low. The pictures hid it because the servo and head are hidden in the side views. | Every distance mate is now checked to leave its part where it was drawn, and tried on the other side if not. A final check confirms all 13 components sit at their design place. |
| 10 | The model's notes mentioned a "calibration step G5" that does not exist. | Removed. |

F (pen clamp) is also solid now (its lightening pockets made the SolidWorks model slow): 9.5 g instead of 6.2 g.

## 2. How the clamp works (unchanged from v0.4)

The bolt pushes the pen into a 120° V that faces along the cloth. Every pen sits at Y 50.0; along the cloth its centre is at X = 512.417 + 1.1547 × d/2, so it moves 0.577 mm per 1 mm of diameter.

| Pen Ø | Pen centre X | DMARK change vs Ø14 | In steps (23.15/mm) | Knob turns, 'open' → clamped (M3 × 0.5) |
|---|---|---|---|---|
| 6 | 515.88 | −4.62 | −107 | 32.8 |
| 10 | 518.19 | −2.31 | −53 | 24.2 |
| 14 | 520.50 | 0 | 0 | 15.6 |
| 20 | 523.96 | +3.46 | +80 | 2.7 |

'Open' is the bolt end 1 mm inside the clamp's wall (X 535.29): every pen size goes in or out there.

**Pen change on the machine** (last page of the guide): send the pen up, press the E-stop, turn the knob to 'open', lift the old pen out, slide gauge H in under the carriage from the knob end until it stops on the pen head's flange, drop the new pen onto the gauge floor, tighten the knob, take the gauge out, change DMARK if the diameter changed.

## 3. Checks (cloud model, after every fix)

| Check | Result |
|---|---|
| Moving-parts sweep, 31 positions from spring solid (Z 285.36) through PENB (288.96) to STOP (300.46), pens Ø6 / Ø10 / Ø14 / Ø20 | **0 clashes** at every pen size. Only the 5 intended overlaps: horn screw in the servo spline 9.5 mm³ and crank screws in the horn 8.6 mm³ (threads modelled solid), bolt in the nut 4.7 mm³, the press-fit pin 0.9 mm³, horn on the spline 0.02 mm³. |
| Smallest gaps at PENA | Pen to cap 0.40; bolt to D's slot 0.45; pen to D 0.60; pen to pen spring 0.66 (Ø6, Ø20), 1.28 (Ø14); pen spring to D 1.3; knob to carriage 1.88 (Ø6); clamp to head 2.30; nut to D 2.36. F sits on D's ledge by design. |
| Over-travel | Pen spring solid at 5.1 mm of give, 15.4° past PENB; the bolt is then 2.4 mm from its slot end (v0.4: the bolt stopped it 3.9° past PENB). |
| Gauge H on the machine | Slides in from 70 mm out at PENA and at the stop, with Ø6, Ø14 and Ø20 pens; stops on the head 2.0 mm short; wheel on the floor (gap 0.001 mm); gauge bottom 5.0 mm (PENA) or 7.0 mm (stop) above the cloth. |
| Assembly order | Nut into F (gap 0.05), clamp into D, bolt + knob from 60 mm out, Ø14 and Ø20 pens from 158 mm above with the bolt at 'open', carriage up the key with the crank at −62.2°, crank turned to STOP (+26.1°). All clear. |
| Knob against the machine | No clashes; nearest is idle shaft 2 at 21.7 mm. |
| Forces | Moving carriage 51.9 g without the pen. Lift spring (0.35 N initial tension) 1.05 N at STOP, 1.35 N at PENA, 2.78 N at PENB; 1.1× the weight + friction with a 15 g pen, 0.96× with a 30 g pen at STOP (a 0.5 N spring gives about 1.25× and 1.1×). Pen spring 1.20 N fitted, 1.36 N at PENB. Servo torque at PENB 0.058 N·m (MG996R stall ≈ 0.9). |

## 4. The SolidWorks model: it moves like the real arm

Open `Smart-QC_github_copy/hardware/mechanical/Aluminium_ver/Marker_v05/SmartQC_Marker_v05.SLDASM` (SolidWorks 2023). It is built from the STEP files by `source/sw_build_v05.py`. Three groups move: the crank group (servo horn, crank, pin and their screws), the carriage group (D, E, pen spring) and the clamp group (F, nut, bolt, knob, pen). The mates copy the real joints.

| To do this | In SolidWorks |
|---|---|
| Raise or lower the pen | Drag the servo horn or the crank. The crank pin lifts or lowers the carriage on B's key. The travel ends at the stop finger at the top and where the pen spring goes solid at the bottom (limit mate **Carriage travel (stop .. pen spring solid)**). |
| See the pen give on the cloth | Drag the crank down past the point where the wheel meets the pad. The pen group slides up in the carriage by up to 5.1 mm (limits **Pen give in carriage (0 .. spring solid)** and **Pen wheel on cloth (pad top)**). |
| Change the pen size | Configurations **Pen D6**, **Pen D10**, **Pen D14** (default) and **Pen D20**. Each puts that pen in the V with the bolt at its clamped place. |
| Turn the knob | Suppress **CLAMPED pen Dxx (suppress to turn the knob)**, then drag the knob round. The bolt screws in or out 0.5 mm per turn (screw mate **Knob screw M3 x 0.5**, right-hand), between touching the pen and 'open' (limit **Bolt travel pen Dxx (touching .. open)**). Unsuppress the mate to clamp again. |
| Use the slot adjustments | Edit **HEAD HEIGHT** (21.46 mm; slot 12.0 to 27.46), **HEAD ACROSS** (23.0; slots 13.0 to 33.0) or **PAD HEIGHT** (8.46; slot 3.46 to 13.46). The carriage, crank and servo follow the head. |

SolidWorks turns a screw mate only while you drag (or in a motion study). A move made by a rebuild, such as a configuration change, slides the bolt without turning the knob.

The two springs are drawn at one length each. At PENB the pen spring (drawn at its free length) overlaps F by 24 mm³; the real spring is compressed there.

## 5. SolidWorks checks

Report: `check_reports/SW_mechanism_check.json`. Result: **all OK**.

| Check | Result |
|---|---|
| Positions | **STOP:** crank 26.1° above horizontal, carriage 2.0 mm above PENA, wheel 10.0 mm above the cloth. **PENA:** 17.9°, wheel 8.0 mm up. **Wheel touching:** −13.1°, carriage 8.0 mm down. **PENB:** −19.1°, carriage 9.5 mm down, pen gives 1.5 mm. **Spring solid:** −34.5°, carriage 13.1 mm down, pen gives 5.1 mm. At every position the pin sits on the yoke, the slides run straight, the crank stays on the shaft, every mate solves and each travel limit is inside its range. |
| Crank angles vs the cloud model | 0.6° lower everywhere (cloud: 18.5° at PENA, −18.5° at PENB). In SolidWorks the pin bears on the bottom of its 3.3 mm slot, as on the real arm (the lift spring pulls the carriage up onto it). The cloud model put it in the middle of the slot. PENA and PENB are set on the machine (guide step 17), so nothing changes. |
| Pen sizes | Clamp configurations Ø6 / Ø10 / Ø14 / Ø20: bolt end at +8.619 / +4.309 / 0 / −6.464 mm from its Ø14 place, as designed. Each pen sits exactly at its design place. No mate errors. |
| Knob | The screw mate was measured when it was made: 0.125 mm of bolt travel turned the knob 90° (0.5 mm per turn, right-hand). With CLAMPED suppressed, the bolt backs off 0.125, 0.3, 1.25 and 5 mm (0.25 to 10 turns on the real thread) and comes back to clamped exactly. |
| Interference | At PENA with each of the four pens, and at PENB with the Ø14 pen: **nothing to review**. Only the intended overlaps: horn screw in the servo spline 9.5 mm³, bolt in the nut 4.7 mm³, crank screws in the horn 2 × 4.3 mm³ (threads modelled solid), press-fit pin 0.9 mm³, and at PENB the pen spring in F (24.1 mm³, see above). |
| Slot adjustments | Head 3 mm up and 4 mm across, pad 2 mm up: the carriage followed the head exactly (3.0 mm). Afterwards every part was back at its place (0.0 mm). |
| Placement | All 13 components sit at their design place (0.0 mm) after the build, and again after the position and adjustment tests. |

## 6. Fitted into the team's main assembly

File: `Smart-QC_github_copy/hardware/mechanical/Aluminium_ver/Assembly/ASSEMBLY_main#.SLDASM`. It is a copy of GitHub `c6413ed` (5 Dec); the team last changed this file in `6a2ed5b` (4 Dec). Report: `check_reports/SW_main_check.json`.

1. **Idle roller 2 moved +62.33 mm**, to X 571.6. A new mate, **Idle roller 2 position (X 571.6, moved for the marker)**, holds shaft 2 at 374.83 mm from shaft 1 (axis to axis). The roller's two existing mates (across and height) are unchanged.
2. **Marker added** on the drive-side rail, as a flexible sub-assembly in the Ø14 configuration, with three mates:
   * **Marker on rail face**: bracket A on the rail's inner face.
   * **Marker height on rail**: A's underside 2 mm above the rail's underside.
   * **Marker slide (web X 490-520)**: a limit. Drag the marker along the rail between X 490 (touching the booth holders) and X 520 (pad 0.1 mm before idle shaft 2). It sits at X 493, exactly where it was designed: SolidWorks' box for it matches the cloud model's to 0.01 mm.
3. **Checked:**
   * Slid to X 490, 520 and back to 493 with no mate errors.
   * At each place, SolidWorks' interference check finds only the expected overlaps. A's T-key and the T-nuts sit in the CAD V-slot, which is 0.4 mm narrower on one side than a real extrusion (2.2 mm³ and 0.6 mm³). Inside the marker are the threads modelled solid and the press-fit pin.
   * Idle roller 2 touches nothing, before or after the move.
   * The file was saved, closed and reopened: 110 components, all from the copy, no mate errors, nothing left needing a save.
   * Apart from this file, the copy is byte-for-byte the same as GitHub: all 72 other files match. The five `~$` lock files that were on GitHub were left out.

Pictures: `images/SW_main_inside_view.png` (marker, rail and idle shaft 2), `SW_main_marker_iso.png`, `SW_main_top.png` and `SW_main_whole_iso.png`.

## 7. Print list

| Part | Print? | g (solid PETG) |
|---|---|---|
| A rail bracket | **New** (taller web and head slot) | 54.9 |
| B pen head | Same shape as v0.4 (it only sits 3.46 mm higher): keep a v0.4 print. New prints go flange-down. | 114.0 |
| C support pad | **New** (slot re-centred on A's inserts) | 28.3 |
| C2 crank | Same as v0.2 – v0.4 | 1.7 |
| D pen carriage | **New** (7 mm bolt slot) | 28.0 |
| E carriage cap | Same as v0.4 | 4.4 |
| F pen clamp | **New** (nut slot 0.2 per side, solid) | 9.5 |
| K clamp knob | **New** (hex pocket 0.1 bigger) | 1.6 |
| H height gauge (tool) | **New** (U shape) | 21.1 |

The STLs in `STL_print_ready` are already turned to their print orientation. v0.4's B, E and C2 can be kept; its A, C, D, F, K and H do not fit v0.5.

## 8. Buy list: changes from v0.4

| Item | v0.5 |
|---|---|
| 10 mm drill bit | **Not needed any more** (gauge H does the pen change) |
| Lift spring | 0.35 N initial tension is enough for pens up to about 25 g (at the top stop 1.1× with a 15 g pen, 0.96× with 30 g); **0.5 N advised** (about 1.25× and 1.1×). Extension, wire 0.5, outside Ø5, about 33 mm hook to hook, about 0.15 N/mm, must stretch 17 mm |
| Superglue | Needed (bolt head in the knob) |
| Everything else | As v0.4 (M3 × 30 hex bolt fully threaded, 5 M3 nuts, 2 M3 + 2 M4 inserts, ...) |

## 9. Open items

1. **Idle roller 2 at X 571.6.** Done in the GitHub copy; the team has to agree it (the climb from idle shaft 2 to the nip becomes 24.7°) and make the same change in their own main assembly.
2. **DMARK per pen size.** The firmware has no pen-size setting; change DMARK by the table when the diameter changes.
3. **Firmware:** MARK should draw a short dash (pen down, about 10 mm of cloth, pen up); never drive past PENB; send PENA before cutting servo power.
4. **Captive rail keys.** Bracket A slides in from the drive end of the rail; fit it during the frame build.
5. **Not pushed.** Nothing was committed or pushed. Your own Smart-QC clone on this PC was not opened or changed; it was 16 commits behind GitHub when checked on 9 Dec, so pull before you work in it.

## 10. Files

Everything is in `G:\Capstone QC 2027\SmartQC_marker_v0.5`:

| Item | What it is |
|---|---|
| `README.md` | This file |
| `SmartQC_marker_v0.5_visual_assembly_guide.pdf` | The build guide (27 pages): kit, 17 steps, troubleshooting, pen change |
| `STL_print_ready/` | The 9 printed parts (A, B, C, C2, D, E, F, K and gauge H), already turned to their print orientation, plus `print_orientation.json` |
| `STEP_team_axes/` | Every part in team axes, plus the complete marker with Ø6, Ø14 and Ø20 pens |
| `STEP_for_SolidWorks/` | The parts as imported into SolidWorks (`ASSEMBLY_main` axes), plus `assembly_plan.json` |
| `Smart-QC_github_copy/` | The team's `hardware/mechanical` from GitHub: `Marker_v05/` (the SolidWorks marker) and the changed `ASSEMBLY_main#` (section 6). `README_this_copy.md` says what changed |
| `check_reports/` | `SW_mechanism_check.json` and `SW_main_check.json` (SolidWorks); `cloud_check_pens_6_10.json` and `cloud_check_pens_14_20.json` (`check_v05.py`: sweep, gaps, assembly order, knob, forces, over-travel, gauge); `github_main_clash_v05.json` (`gh_clash_v05.py`: marker against the GitHub main assembly) |
| `images/` | SolidWorks pictures (`SW_marker_*`, `SW_main_*`) |
| `source/` | `marker_v05.py` (the parametric model), `check_v05.py`, `gh_clash_v05.py` and `gh_layout.py`, `export_sw_v05.py`, `sw_build_v05.py` with `run_sw.bat` (in SolidWorks: `run_sw.bat parts groups marker verify`, then `run_sw.bat close main`). The `sw_*debug*` and `sw_probe*` scripts are the experiments that worked out the screw mate; they are kept for the record. |
| `logs/` | SolidWorks run logs |
