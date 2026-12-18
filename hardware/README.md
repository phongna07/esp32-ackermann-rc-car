# Hardware

All mechanical files for the ESP32 Ackermann RC car, exported from the Autodesk Fusion designs
`overview` (full assembly, v12) and `for-printing` (print plate, v7) on 2026-12-18.

![Assembly](../docs/images/hero.png)

Explore the assembly in the browser: [interactive 3D model](https://phongna07.github.io/esp32-ackermann-rc-car/viewer/).
GitHub also previews every STL in [`print/stl`](print/stl) in 3D.

## Folder layout

| Path | Content | Open with |
|---|---|---|
| `cad/fusion/rc-car_overview.f3d` | Full assembly with complete design history (timeline) | Autodesk Fusion |
| `cad/fusion/rc-car_for-printing.f3d` | All printed parts laid out on a 256 × 256 mm plate | Autodesk Fusion |
| `cad/step/rc-car_assembly.step` | Full assembly (printed parts + electronics + fasteners) | Any CAD (FreeCAD, SolidWorks, Onshape…) |
| `cad/step/rc-car_print-plate.step` | Print plate as one STEP | Any CAD |
| `cad/step/parts/P1-xx_*.step` | One STEP per printed part | Any CAD |
| `cad/vendor.md` | Sources and licences of the third-party component models | – |
| `print/stl/P1-xx_*.stl` | One STL per printed part, already in print orientation (flat side on Z = 0) | Any slicer, GitHub 3D viewer |
| `print/Plate_All_PLA-PETG.3mf` | All 16 parts arranged on one 256 × 256 mm plate (geometry only, no slicer settings) | Bambu Studio, PrusaSlicer, Orca… |

> Fusion writes a `.f3d` instead of a `.f3z` when a design has no external
> (linked) components. Both designs use internal components only, so `.f3d` is the complete archive.

## Printed parts

| ID | Part | Qty | Bounding box (mm) | Volume (cm³) |
|---|---|---|---|---|
| P1-01 | Chassis Plate | 1 | 245.4 × 100.1 × 7.0 | 65.33 |
| P1-02 | Steering Mount | 1 | 104.0 × 32.5 × 12.0 | 7.95 |
| P1-03 | Motor Mount R | 1 | 56.0 × 29.5 × 27.0 | 6.97 |
| P1-04 | Motor Mount L | 1 | 56.0 × 29.5 × 27.0 | 6.97 |
| P1-05 | ESP32 Tray | 1 | 52.0 × 31.0 × 29.0 | 8.17 |
| P1-06 | Servo Mount | 1 | 36.8 × 17.6 × 14.5 | 1.73 |
| P1-07 | Knuckle R | 1 | 23.2 × 22.8 × 14.2 | 2.34 |
| P1-08 | Knuckle L | 1 | 23.2 × 22.8 × 14.2 | 2.34 |
| P1-09 | Servo Board Carrier | 1 | 20.0 × 15.8 × 1.0 | 0.29 |
| P1-10 | D Adapter R | 1 | 10.6 × 10.0 × 10.0 | 0.22 |
| P1-11 | D Adapter L | 1 | 10.6 × 10.0 × 10.0 | 0.22 |
| P1-12 | Arm Spacer 2.5 mm | 1 | 6.0 × 6.0 × 2.5 | 0.05 |
| P1-13 | Tie Rod R | 1 | 59.2 × 6.8 × 2.5 | 0.58 |
| P1-14 | Tie Rod L | 1 | 59.2 × 6.8 × 2.5 | 0.58 |
| P1-15 | Bumper | 1 | 51.0 × 29.1 × 16.0 | 5.23 |
| P1-16 | Servo Saver | 1 | 18.3 × 11.3 × 3.0 | 0.31 |

Total part volume ≈ 109.3 cm³. Every STL was checked to be a closed (watertight) mesh,
and every printed part in `for-printing` matches the same part in `overview` by volume.

**Materials:** PETG for every frame part; PLA for the bumper (P1-15) and the servo saver (P1-16), which are
designed to break first in a crash and be reprinted. (Their Fusion components are still named *Bumper TPU* /
*Servo Saver TPU* from an earlier revision that used TPU.)

## Images

Renders and viewport captures are in [`docs/images`](../docs/images):
`hero.png`, `cad_iso.png`, `cad_iso_rear.png`, `cad_front.png`, `cad_side.png`, `cad_top.png`,
`cad_bottom.png`, `print_plate_iso.png`, plus the `steer_*` close-ups of the steering assembly.
