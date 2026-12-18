# ESP32 Ackermann RC Car

**A 3D-printed RC car with real Ackermann steering, driven from a phone over WiFi.**
I designed it from scratch in Autodesk Fusion and wrote the firmware in C on ESP-IDF and FreeRTOS.

![The finished car](docs/images/car_photo.jpg)

<p align="center">
  <a href="https://phongna07.github.io/esp32-ackermann-rc-car/viewer/"><b>Interactive 3D model</b></a> ·
  <a href="docs/design.md"><b>Design notes</b></a> ·
  <a href="https://phongna07.github.io/esp32-ackermann-rc-car/assembly-guide.html"><b>Steering assembly guide</b></a> ·
  <a href="https://phongna07.github.io/esp32-ackermann-rc-car/wiring-guide.html"><b>Wiring guide</b></a> ·
  <a href="firmware/"><b>Firmware</b></a> ·
  <a href="hardware/"><b>CAD & print files</b></a>
</p>

## At a glance

| | |
|---|---|
| **Steering** | Servo-driven Ackermann linkage: split steel kingpins on MR63ZZ bearings, 623ZZ wheel bearings, **~71 % Ackermann** (inner 30° / outer 25°) |
| **Drive** | Two TT gear motors, one per rear wheel, with an **electronic differential** in firmware |
| **Control** | ESP32 runs its own WiFi access point and serves a touch gamepad page. Commands arrive over a WebSocket at 25 Hz, with ~400 ms failsafe |
| **Power** | 2S 18650 (7.4 V), 3 A slow-blow fuse, separate 5 V buck for servo + ESP32, reverse-current diode, battery monitoring with low-voltage cut-off |
| **Frame** | 16 PETG/PLA parts on one 256 × 256 mm print plate; captive nuts instead of inserts in the 3.5 mm floor |
| **Size** | 150 mm wheelbase, ~141 mm track, Ø65 mm wheels, ≈ 460 g |

## Engineering highlights

**Mechanical design**
- **Ackermann geometry tuned by simulation.** The textbook rule (arms aimed at the rear-axle centre, 17.6°) assumes a one-piece tie rod. This car uses two rods on one shared servo pin, so I simulated the full servo → tie rod → steering arm linkage. The textbook angle gives only ~55 % Ackermann; the simulation picked **24° arms for ~71 %**, consistent from 10° to 30° of steering. → [design notes](docs/design.md#steering-geometry)
- **Split kingpin on ball bearings.** The wheel-axle bore runs through the knuckle, so each kingpin is two short steel screws in brass heat-set inserts, each running in an MR63ZZ bearing. A designed **0.3 mm axial clearance** means tightening the screws can never bind the steering, which was the failure of the first version.
- **A load path that keeps printed parts out of bending.** Each front wheel turns on an M3×45 through-screw with two 623ZZ bearings, clamped only through the inner races. A PLA **servo saver** acts as a mechanical fuse that breaks before the SG90 gears in a crash.
- **Designed for printing and assembly.** Captive hex nuts in a 3.5 mm floor (too thin for inserts), drop-in motor trays, print orientation chosen per part for strength and round bores, tolerance coupons before the real parts, and no screw head below the chassis.
- **Three CAD revisions driven by testing:** v2 fixed a binding kingpin and motor mounts the motors could not be inserted into; v3 matched front/rear track and raised Ackermann from 57 % to 71 %. Each version was collision-checked in Fusion at 0°, 15° and 30° in both directions. → [iterations](docs/design.md#design-iterations)

**Electronics**
- **Power architecture built around brownouts.** The servo and the ESP32 run from a dedicated 5 A buck converter with a 1000 µF reservoir instead of the L298N's 0.5 A regulator. A Schottky diode blocks USB back-feed while flashing, and the slow-blow fuse is sized for motor stall current.
- **Battery protection without a BMS:** a divider on ADC1 (ADC2 is unusable with WiFi on), calibrated readings, a filtered 7.0 V cut-off with hysteresis, and a 6.8 V latch that shuts down WiFi so a forgotten car cannot over-discharge the cells.
- Careful pin choice: the strapping pins are avoided, and ENB moved off GPIO14, which outputs PWM during boot and made a motor twitch.

**Firmware (C, ESP-IDF 6.1, FreeRTOS)**
- **Safety first:** motor pins are driven low before anything else at boot. There is a 400 ms link failsafe, a neutral-throttle interlock after any stop, single-driver arbitration, and a task watchdog on the 100 Hz control loop.
- **Vehicle dynamics in software:** throttle ramping with a reverse dwell, dead-zone compensation for the TT motors, left/right trim, and an **electronic differential** computed from wheelbase, track and the actual steering angle.
- **Phone-as-gamepad web app** embedded in the firmware image: multi-touch dual sticks (Pointer Events), fullscreen + landscape lock, latency display, keyboard fallback.
- **Every pin, calibration value and threshold is a `menuconfig` option** (Kconfig), so the car can be retuned without editing code.

**Documentation and visualisation**
- An **interactive three.js model** of the whole car: exploded view, every part annotated with specs and mounting notes, a modelled wiring harness, centre-of-gravity estimate, and a live steering/throttle simulation showing wheel angles, Ackermann error, turning radius and differential wheel speeds.
- Illustrated **assembly and wiring guides** with section drawings, a full wire list and a step-by-step electrical bring-up.

## Tools and technologies

| Area | Used |
|---|---|
| CAD | **Autodesk Fusion**: parametric design with named user parameters, multi-body assembly with fasteners and bearings, interference checks at several steering angles, rendering; STEP / STL / 3MF export |
| Manufacturing | FDM 3D printing in **PETG** and **PLA**, heat-set inserts, captive nuts, print-orientation and tolerance testing |
| Embedded | **ESP32** (NodeMCU-32S), **ESP-IDF 6.1**, **FreeRTOS**, LEDC PWM, ADC oneshot + calibration, WiFi SoftAP, `esp_http_server` with WebSocket, task watchdog, brownout detector, Kconfig/menuconfig |
| Electronics | L298N H-bridge, Mini 560 buck converter, SG90 servo, TT gear motors, 2S Li-ion 18650, Schottky protection, fuse sizing, decoupling, ADC voltage divider |
| Web | HTML / CSS / JavaScript, WebSocket, Pointer Events, Fullscreen and Screen Orientation APIs, **three.js** |
| Engineering | Ackermann kinematics, linkage simulation, bearing stack-up and axial clearance design, mass and CG estimation |

## Gallery

| | | |
|---|---|---|
| ![CAD assembly](docs/images/cad_iso.png) | ![CAD assembly, rear](docs/images/cad_iso_rear.png) | ![Bottom view](docs/images/cad_bottom.png) |
| Full assembly | Rear three-quarter | Bottom: captive nuts, no protruding screws |
| ![Steering assembly](docs/images/steer_02_iso_nowheels.png) | ![Steering, top view](docs/images/steer_03_top_numbered.png) | ![Front right corner](docs/images/steer_05_right_corner.png) |
| Steering linkage | Steering, top view | Knuckle, kingpin and axle |
| ![Top view](docs/images/cad_top.png) | ![Side view](docs/images/cad_side.png) | ![Print plate](docs/images/print_plate_iso.png) |
| Layout, top view | Side view | All 16 parts on one print plate |

## Repository layout

```
├── firmware/                 ESP-IDF project (C, FreeRTOS)
│   └── main/                 motor, servo, control loop, battery, web server, gamepad page
├── hardware/
│   ├── cad/fusion/           Fusion source files (.f3d) with full design history
│   ├── cad/step/             full assembly + one STEP per printed part
│   ├── cad/vendor.md         sources of the third-party component models
│   └── print/                STL per part (previewable on GitHub) + 3MF print plate
└── docs/
    ├── design.md             design rationale, geometry, power, iterations
    ├── assembly-guide.html   front steering assembly guide
    ├── wiring-guide.html     wiring diagrams and bring-up procedure
    ├── viewer/               interactive three.js model
    └── images/               photos and renders
```

The HTML pages in `docs/` are published with GitHub Pages; the links at the top of this page open them directly.

## Build your own

1. **Print** the 16 parts in [`hardware/print`](hardware/print): PETG for the frame, PLA for the bumper (P1-15) and the servo saver (P1-16). Print the tolerance tests first (see [design notes](docs/design.md#chassis-and-printed-parts)).
2. **Buy the parts:** ESP32 NodeMCU-32S, L298N module, Mini 560 (5 V), SG90, 2 × TT motor with Ø65 wheels, 2 × 18650 + holder, rocker switch, 3 A slow-blow fuse, 1N5819, 1000 µF capacitor, 4 × 623ZZ, 4 × MR63ZZ, M3 hardware. The full fastener list with sizes is in the [assembly guide](https://phongna07.github.io/esp32-ackermann-rc-car/assembly-guide.html#bom).
3. **Assemble** the steering using the [assembly guide](https://phongna07.github.io/esp32-ackermann-rc-car/assembly-guide.html).
4. **Wire** it one block at a time with the [wiring guide](https://phongna07.github.io/esp32-ackermann-rc-car/wiring-guide.html).
5. **Flash** the [firmware](firmware/), calibrate it in `menuconfig`, connect your phone to the `RC-Car` WiFi and open `http://192.168.4.1`.

## License

Firmware, documentation and the original CAD/print files are released under the [MIT License](LICENSE).
Third-party component models in the assembly belong to their authors; see [`hardware/cad/vendor.md`](hardware/cad/vendor.md).
