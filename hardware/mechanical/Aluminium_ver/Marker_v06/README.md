# SmartQC chalk-marker arm v0.6: no springs to buy

10 Dec 2026. Built on v0.5 (9 Dec). Team axes: X along the machine (+ = cloth travel), Y across (0 = outer face of the drive-side rail), Z up from the table.

## Why v0.6

No shop in Bangladesh sells either v0.5 spring. We checked Robotics BD, bdtronics, TechShopBD, electronics.com.bd and Daraz:
- **Pen spring:** soft compression spring, inside Ø22.4 or more, outside Ø24.8 or less.
- **Lift spring:** 0.5 mm wire, Ø5 extension spring.

3D-printer bed springs (8 × 25 mm) are too stiff for either job. There is also no room for two of them beside the pen: the biggest free circle on F is 10.1 mm across.

## What changed

| Part | v0.6 | Reprint? |
|---|---|---|
| **F pen clamp** | The coil pen spring is replaced by **two printed leaf springs** on F's top face. Each leaf grows from a pillar at F's downstream end and runs upstream, 7 mm above F's top. A bump at its free end presses on the cap's underside. When the pen group has risen 4.0 mm in the carriage, the pillars meet the cap and stop it. The V, bands and window are unchanged. **M6 change:** the M3 nut slot is filled and the bolt hole is now a printed M6 × 1.0 thread (see below). | **Yes** (needs a new STL, see below) |
| **E carriage cap** | The 0.6 mm groove for the coil spring is removed, because the upper leaf's bump would catch on it. Otherwise identical. | **Yes** (E_carriage_cap_v06.stl) |
| **Lift spring** | **Left out.** The crank pin runs in a closed 3.3 mm yoke slot, so the servo lifts the carriage as well as pushing it down. | — |
| **D pen carriage** | **M6 change:** the clamp-screw slot is widened from 3.9 to 6.6 mm. Otherwise as v0.5. | **Yes** (needs a new STL, see below) |
| **Knob-screw (new, replaces K + M3 bolt + M3 nut)** | **M6 change:** one printed PETG part: the v0.5 knob K with an M6 × 1.0 × 30 screw grown out of it. | **Yes** (needs a new STL, see below) |
| A, B, C, C2, H | Unchanged. B's spring post and D's spring tab stay but are not used. | No (use the v0.5 STLs, copied here) |

**Not bought any more:** pen spring, lift spring, M3 × 18 anchor screw, M3 nylock nut, and (M6 change) the M3 × 30 clamp bolt and its M3 nut. The buying list is updated for the springs, but not yet for the M6 change.

## M6 printed knob-screw (10 Dec 2026, later the same day)

The M3 × 30 clamp bolt, its nut and the knob K are replaced by **one printed M6 knob-screw** that threads straight into F. There's no metal hardware left in the pen clamp. Printed M3 threads are too fine to print well; M6 × 1.0 is about the smallest size that prints reliably.

| Part | Change (SolidWorks, on the imported v0.6 bodies) |
|---|---|
| **F pen clamp** (`MK6_F_pen_clamp.SLDPRT`) | Nut slot filled solid. Bolt hole bored Ø5.1 and cut with an M6 × 1.0 tap thread through F's whole outer wall (X −247.6 to −240.5, about 7 mm, so about 7 threads engage). The thread starts 1.5 mm outside the face, so the first turn is complete right at the entry (no uncut lip). |
| **D pen carriage** (`MK6_D_pen_carriage.SLDPRT`) | Clamp-screw slot widened from 3.9 to 6.6 mm, same centres and travel (7.5 mm). D keeps at least 5 mm of wall around it. |
| **Knob-screw** (`MK6_M6x30_knob_screw.SLDPRT`, new) | Knob K's shape (Ø16, 8 mm) with its head pocket and the Ø9 outer recess filled, so the outer face is flat for the bed. Shank Ø5.9 × 30 mm with an R1 fillet at the knob. M6 × 1.0 die thread from the tip back to 5 mm from the knob; the first 5 mm is a plain neck that runs in D's slot. |

**Thread fit (measured on the models):** F's thread is about Ø5.1 at the crests and Ø6.2 at the roots, with a pitch diameter about Ø5.55. The screw is Ø5.9 major and about Ø4.8 minor. That leaves about 0.3 mm on the pitch diameter, about 0.17 mm axial play, and 0.15 mm a side at the crests, a normal fit for FDM threads. In a sweep of the screw through one pitch, there is a 0.15 mm wide window with zero overlap.

**Strength (estimate):** the clamp needs about 20 N (2.5 N leaf push plus chalk drag, ×5). A finger on the Ø16 knob gives about 0.1 N·m, which is about 80 N of clamp force. About 7 mm of printed PETG thread strips at roughly 500 N. The screw core (Ø4.8) printed upright breaks at roughly 0.35 N·m of twist across the layers. That's 2–3× finger torque, so don't use pliers on the knob.

**Printing:**
- **Knob-screw:** print upright, knob face on the bed, no supports, in **PETG** (PLA creeps under the constant clamp load and the pen would loosen). Use 4 or more perimeters, or 100 % infill. Printed upright, the threads come out round and the screw is loaded in compression, which layer lines handle well.
- **F:** as before (upright, support under the leaves only). The thread hole is then horizontal; if the top of it droops, run the screw in and out a few times to clean it up.
- If the screw is too tight, reprint it with a smaller shank (Ø5.8); too loose, Ø6.0.
- A steel M6 bolt also fits F's printed thread, if the printed screw wears out.

**Assembly:** F goes into D's pocket with no nut. Thread the knob-screw in from outside D, through D's slot, into F.

**Not done yet:**
- **STLs are not exported.** `STL_print_ready/` still holds the M3 versions: `F_pen_clamp_v06.stl`, `D_pen_carriage.stl` and `K_clamp_knob.stl`. Don't print those for the M6 build; export F, D and the knob-screw from SolidWorks first.
- The Python source (`source/marker_v06.py`), the STEP files and the visual assembly guide still show the M3 bolt and nut.
- `MK6_M3x30_clamp_bolt.SLDPRT`, `MK6_M3_clamp_nut.SLDPRT` and `MK6_K_clamp_knob.SLDPRT` are no longer used by the assembly. They're kept unchanged for reference.
- Nothing has been printed.

## Leaf springs

| | Lower leaf (−Y side of the pen) | Upper leaf (+Y side) |
|---|---|---|
| Plan | Y 35.3–39.1 (3.8 wide), X 515.1–541.2 | Y 60.85–63.2 (2.35 wide), X 516.1–540.2 |
| Thickness / height | 1.2 mm (6 layers of 0.2), underside 7.0 mm above F's top | same |
| Bump | Ø3.0 at X 517.0 | Ø2.2 at X 517.6 |
| Lever (pillar to bump) | 21.2 mm | 19.6 mm |
| Stiffness (PETG E ≈ 1.7 GPa) | 0.29 N/mm | 0.23 N/mm |

| | Pen push on the cloth | Peak PETG strain (lower / upper) |
|---|---|---|
| Fitted (0.8 mm preload), pen up | 0.42 N | 0.32 % / 0.37 % |
| **PENB (1.5 mm give)** | **1.2 N** (v0.5 coil spring: 1.36 N) | 0.92 % / 1.08 % |
| End stop (4.0 mm rise, crank 10.4° past PENB) | 2.5 N | 1.92 % / 2.25 % |

- The PETG stiffness of prints varies by about ±30 %, so the PENB force could be about 0.85–1.6 N. To change it, reprint F: the force goes with the cube of the leaf thickness. In `marker_v06.py`, `LEAF_T` = 1.0 gives about 0.6× the force and 1.4 gives about 1.6×.
- The point where the leaves push sits 2.1–3.7 mm from the axis of Ø6–Ø14 pens and 7.0 mm from a Ø20 pen. For the v0.5 coil spring these were 0.5–7.5 mm, so the clamp is pushed about as evenly as before.
- The strain stays near 1 % in normal use, which PETG handles. If the leaves take a set over time (the pen pushes less), reprint F.

## Checks (cloud model, build123d + manifold3d)

| Check | Result |
|---|---|
| Moving-parts sweep: 29 positions from the end stop (Z 286.46) through PENB (288.96) to STOP (300.46), pens Ø6 / Ø10 / Ø14 / Ø20 | **0 clashes** (116 positions). F touches E only at the two bumps. The overlap stays within bump area × (preload + give), because the model draws the leaves undeflected. |
| Leaf gaps at PENA | Leaf to Ø20 pen 0.85 mm, to Ø14 pen 3.85 mm; to D's pocket wall 0.3 mm (F's normal fit); to the cap screws and inserts 2.9 mm |
| Over-travel | The pillars stop the pen group at 4.0 mm (crank −28.9°, 10.4° past PENB; the `servo_test` sketch overshoots about 8°). The bolt is then 3.5 mm from the end of its slot in D (M6 knob-screw in the 6.6 mm slot: 3.4 mm), so the pillars take the load, not the bolt. |
| Masses (solid PETG) | F 10.0 g (v0.5: 9.5), E 4.5 g. Moving carriage without the pen 49.6 g. |
| Servo | Torque at PENB 0.011 N·m; lifting the carriage with a 30 g pen 0.016 N·m (MG996R stall ≈ 0.9 N·m) |

Reports: `check_reports/rep_v06_a.json`, `rep_v06_b.json`.

## Printing

- **F:** print upright (bottom face on the bed). Use support **under the two leaves only**: in the slicer, paint (enforce) supports under the leaves and block them everywhere else. "Support on build plate only" won't work, because the leaves sit above F's own top face. Set the Z gap for PETG to 0.2 mm so the support comes off cleanly. Print the leaves solid: 1.2 mm is only perimeters anyway.
- **E:** upside down (top face on the bed), as in v0.5.
- Print the leaves in **PETG** like the rest. PLA creeps and would lose its preload.

## Assembly changes (these use the v0.5 step numbers; the v0.6 guide is renumbered)

- **Step 7–9:** there is no pen spring to fit. Put F (leaves up; with the M6 knob-screw there is no nut) into D's pocket, then screw on the cap. The cap presses the two bumps down 0.8 mm, so you feel a light push while tightening the two M3 × 8.
- **Step 10 (lift spring):** skipped. Don't fit the M3 × 18 anchor or the nylock.
- **Check after fitting the cap:** push the pen up with a finger. It should rise about 4 mm against a light, even push and stop firmly. Let go and F should drop back onto the lip.
- **Power-off:** without the lift spring, an unpowered servo may let the carriage sink until the pen wheel rests on the cloth. The firmware rule stays the same: send PENA before cutting the servo power.

## SolidWorks: v0.6 in the team's main assembly

The model is built in `Smart-QC_github_copy`, a copy of GitHub `main` at `ad06005` (v0.5 merged), checked against GitHub by md5. Open `Smart-QC_github_copy\hardware\mechanical\Aluminium_ver\Assembly\ASSEMBLY_main#.SLDASM`, or the marker alone in `...\Aluminium_ver\Marker_v06\SmartQC_Marker_v06.SLDASM`.

- **Moving the model:** it moves like v0.5 (crank, pen give, pen configurations D6/D10/D14/D20, knob screw, now M6 × 1.0, HEAD HEIGHT / HEAD ACROSS / PAD HEIGHT). Two limits are new:
  - **Carriage travel (stop .. leaf end stop):** 0–14.0 mm.
  - **Pen give in carriage (0 .. leaf end stop):** 0–4.0 mm.
- **No springs in the model:** the pen spring, lift spring and M3 × 18 anchor are gone.
- **The leaves:** the leaves are drawn at their printed (free) shape, so their bumps overlap the cap by the compression. That is 0.8 mm at rest and 2.3 mm at PENB.

| SolidWorks check | Result |
|---|---|
| Parts and groups | 24 parts imported. Clamp group: knob screw right-hand M3 × 0.5 (0.125 mm back = −90.0°); pens D6/D10/D14/D20 each at their place (bolt +8.619 / +4.309 / 0 / −6.464 mm). **M6 change:** clamp group is now F, the knob-screw and the pens (K and the nut removed). Mate "Knob screw M6 x 1.0" (1 rev per mm) replaces the M3 screw mate. All four pen configurations rebuild with no mate or feature errors, and the screw tip is at +8.619 / +4.309 / 0 / −6.464 mm, as before. |
| M6 knob-screw fit (10 Dec) | Screw against F, by body intersection, in all four pen configurations of the marker: **0 mm³** (threads in phase). Screw against D, the cap and the pens: no interference. SolidWorks' screw mate only couples motion while dragging; it doesn't re-solve the absolute screw angle per configuration. So the screw angle was set by hand in each marker configuration so the modelled threads mesh. If you drag the knob, the threads may show a small overlap until the configuration is re-applied. Other interferences are as before: the leaf bumps against the cap, the servo horn screw, the crank screws and the pin. |
| Marker | 11/11 components at their design place, no mate errors |
| Positions (`check_reports/SW_mechanism_check.json`) | STOP, PENA, wheel contact, PENB and the leaf end stop are all exactly at the expected carriage height, pen give and crank angle, and inside every limit. **MECHANISM CHECK: ALL OK** |
| Interference, marker alone | PENA and PENB: 7 overlaps each, all designed (threads drawn solid, press-fit pin, the two bumps: 5.1 + 2.6 mm³ at PENA, 15.7 + 8.3 mm³ at PENB, the same as bump area × compression); 0 to review |
| Main assembly (`check_reports/SW_main_check.json`) | v0.5 instance removed, v0.6 placed on the drive-side rail with the same 3 mates, flexible. Slide test at web X 490, 520 and 493: 0 to review. The only counted overlaps are T-nuts and keys in the CAD rail slot (known CAD slot asymmetry), threads, the pin and the bumps. Idle roller 2: no new pairs. Saved, reopened: 107 components, all from the copy, no mate errors |

Pictures are in `images/`: `SW_main_inside_view`, `SW_main_marker_iso`, `SW_marker_*`. `SW_marker_spring_solid_side` is the leaf end stop. The file name kept the v0.5 position tag.

To push to GitHub, copy into the Smart-QC repo:
- `Aluminium_ver/Marker_v06/` (new)
- `Aluminium_ver/Assembly/ASSEMBLY_main#.SLDASM`

`Marker_v05/` can stay for reference or be deleted.

## Visual assembly guide

`SmartQC_marker_v0.6_visual_assembly_guide.pdf` (26 pages, 17 steps plus the pen-change page) is made from the v0.5 guide. The pen spring, lift spring, M3 × 18 anchor and nylock are gone from the kit pages, the tools table, the order list and the hardware chart. v0.5 step 10 is gone, so every later step number is one lower (bracket A is step 10, the servo and DMARK are steps 15 and 16, final checks is step 17). Step 6 now has the leaf-spring check and a finger test, step 16 and the troubleshooting use the leaf end stop (about 10° past PENB), and the part-printing notes (F upright with support under the leaves only, PETG) are on the parts page. The pictures are redrawn from the v0.6 model. The guide's scripts are in `source/guide/`.

Not checked: nothing has been printed yet, so the finger-test force (about 1.2 N at 1.5 mm) is the calculated value, ±30 %.

## Files

- `source/marker_v06.py`: v0.6 geometry. It imports v0.5 and changes F, E and the build.
- `source/check_v06.py`, `export_v06.py`, `render_v06.py`
- `STL_print_ready/`: `F_pen_clamp_v06.stl` and `E_carriage_cap_v06.stl` (new), plus the unchanged v0.5 STLs
- `STEP_team_axes/`, `STEP_for_SolidWorks/`: F and E v0.6
- `F_v06_leaf_springs.png`: render and section
- `SmartQC_marker_v0.6_visual_assembly_guide.pdf`: the build guide for v0.6; `source/guide/`: its scripts
