# Design notes

This document explains *why* the car is built the way it is. For *how* to build it, see the
[steering assembly guide](assembly-guide.html) and the [wiring guide](wiring-guide.html).

All dimensions are in mm. Axes follow the CAD model: x points to the nose, z is up, heights are measured from the ground.

## Goals

- Small RC car for indoor floors and smooth pavement, driven from a phone browser over WiFi. No app and no router needed.
- Real **Ackermann steering** on the front axle (servo, tie rods, knuckles, kingpins), not skid steering.
- **Two independently driven rear wheels**, so the firmware can act as an electronic differential.
- Off-the-shelf hobby parts (ESP32, L298N, SG90, TT motors, 18650 cells) plus a fully 3D-printed frame.
- Safe by design: a lost link, a hung task or a flat battery must never leave the motors running.

## Key figures

| Parameter | Value |
|---|---|
| Wheelbase | 150 mm |
| Kingpin spacing | 95 mm |
| Track (front / rear, tyre centres) | 142.2 / 141.0 mm |
| Wheels | Ø65 mm, axle height 32.5 mm |
| Ground clearance | 18 mm under the plate; lowest point is the bumper at 16 mm, on purpose |
| Steering | inner wheel ±30°, outer 25.0° (ideal 22.9°): **~71 % Ackermann** |
| Servo travel | ±36.4° from centre |
| Turning radius | ≈ 29.1 cm (rear-axle centre) |
| Mass / balance | ≈ 460 g, ~60 % rear / 40 % front (estimated) |
| Top speed | ≈ 0.6 m/s (estimated) |
| Battery | 2S Li-ion 18650, 7.4 V nominal, 8.4 V full, cut-off 7.0 V |

## System architecture

```mermaid
flowchart LR
    phone["Phone browser<br/>touch gamepad"] -- "WebSocket, 25 Hz" --> esp["ESP32 NodeMCU-32S<br/>WiFi AP + HTTP server"]
    esp -- "PWM + direction<br/>GPIO25/26/27, 13/32/33" --> l298["L298N<br/>dual H-bridge"]
    l298 --> mR["Right TT motor"]
    l298 --> mL["Left TT motor"]
    esp -- "50 Hz PWM, GPIO18" --> servo["SG90 servo"]
    servo --> link["Servo saver, tie rods,<br/>knuckles, kingpins"]
    batt["2S 18650"] -- "100k/33k divider<br/>GPIO34 (ADC1)" --> esp
```

## Power

```mermaid
flowchart LR
    B["2S 18650<br/>7.0–8.4 V"] --> F["3 A slow-blow fuse"] --> S["Rocker switch"] --> V(("VSW"))
    V --> L["L298N +12V<br/>→ 2 TT motors"]
    V --> M["Mini 560 buck<br/>→ 5 V"]
    V --> D["100k / 33k divider<br/>→ GPIO34"]
    M --> SV["SG90 + 1000 µF"]
    M --> DI["1N5819 Schottky"] --> E["ESP32 5V pin"]
```

Every block shares one ground. The decisions behind this:

- **A separate 5 V buck (Mini 560, up to ~5 A) for the servo and the ESP32.** The 7805 on the L298N module only gives
  ~0.5 A. Powering the servo from it makes the ESP32 brown out and reset whenever the car steers. The L298N keeps
  its own 7805 for its logic only. Its +5V terminal is left unconnected, so the two 5 V sources never fight.
- **A 1000 µF capacitor next to the servo header.** Servo current peaks come from the capacitor instead of the ESP32 rail.
- **A Schottky diode (1N5819) in series with the ESP32 5 V feed.** Without it, plugging in USB to flash pushes 5 V
  backwards into the servo, the capacitor and the buck output. The ESP32 still sees ~4.6 V, plenty for its AMS1117-3.3.
- **A 3 A slow-blow fuse right after the battery.** Start-up and stall current of two TT motors plus the servo reaches
  2.5–3 A for a few hundred ms, which would blow a 2 A fast fuse. A short on Li-ion cells can deliver tens of amps.
- **20 AWG silicone wire for power and motors, Dupont jumpers for signals only.** There is a 100 nF capacitor across
  each motor, and each motor pair is twisted to keep brush noise away from the ESP32.

### Battery protection without a BMS

The pack has no BMS, so the firmware protects the cells:

- The battery is measured through a 100 kΩ / 33 kΩ divider (8.4 V → 2.08 V) on **GPIO34, ADC1**. ADC2 cannot be read
  while WiFi is on. A 100 nF capacitor filters the input, and the ratio is calibrated against a multimeter.
- **Cut-off at 7.0 V (3.5 V/cell)** because the 5 V buck needs ≥ ~7 V in. Below that the ESP32 would reset anyway.
  The reading is averaged and must stay below the threshold for 1.5 s, so a short dip under acceleration does not
  stop the car. There is hysteresis: driving resumes only above 7.3 V.
- **Critical level at 6.8 V:** WiFi and servo pulses are switched off. With motors off, the ESP32, the L298N logic
  and the servo still draw ~130–170 mA, enough to destroy the cells within hours if the car is forgotten switched on.

## Steering geometry

![Steering assembly](images/steer_01_iso_wheels.png)

The servo turns a PLA **servo saver**. Both tie rods share **one pin** on the saver arm (r = 10 mm). Each rod pulls a
14 mm steering arm on a **knuckle**, and each knuckle pivots on a split **kingpin**.

**Choosing the arm angle by simulation, not by the textbook rule.** The classic rule aims the steering arms at the
rear-axle centre, θ = atan(47.5 / 150) ≈ 17.6°. That rule assumes a single one-piece tie rod. With two rods on a
shared pin at the servo, a kinematic simulation of the full servo → rod → arm linkage gives:

| Arm angle | Ackermann (outer wheel vs ideal) |
|---|---|
| 17.6° (textbook) | ~55 % |
| 20° (v2) | ~57 % |
| **24° (v3)** | **~71 %**, consistent from 10° to 30° of steering |

The simulation was first checked against the v2 geometry (108 mm kingpins, 20° arms, 58.8 mm rods), where it
reproduced the measured result. Then it was used to pick 24°. Splitting the shared pin into two offset holes
would make the outer wheel steer *more* than the inner one (anti-Ackermann), so the shared pin is deliberate.

The [interactive 3D viewer](viewer/) has a live steering slider. It shows both wheel angles, the ideal Ackermann
angle, the turning radius and the differential speed of the rear wheels.

### Split kingpin on ball bearings

The wheel-axle bore passes straight through the middle of the knuckle, so one long kingpin screw is impossible.
Each kingpin is two short steel halves fixed to the yoke:

- top: M3×8 screw into a 3 mm heat-set insert in the upper ear, with threadlocker;
- bottom: M3×8 set screw (DIN 913) into an insert in the lower ear, flush with its underside, so nothing scrapes the ground;
- each shank runs in an **MR63ZZ** bearing pressed into the knuckle.

The inner race is stationary on the screw and the outer race turns with the knuckle, so threads never rub on
plastic. The screws only tighten into their own ear and never pull the ears together. The axial stack is
designed with clearance: 24.5 mm gap − (23.2 mm knuckle + 2 × 0.5 mm PTFE washers) = **0.3 mm** of play.
Tightening the screws therefore cannot bind the steering.

### Front axle

Each front wheel turns on an M3×45 through-screw with two **623ZZ** bearings in the knuckle. The clamp load goes
only through the inner races (Ø3 × Ø5 shims, never a Ø7 washer on the shields). Screw, inner races, printed
D-adapter and wheel turn as one unit, and the steel screw carries the bending load instead of the printed part.

### Servo protection

The stock servo horn is cut down to a ~5 mm stub. A 3 mm PLA arm fits over it. Two slender beams around a
window in that arm act as a **mechanical fuse**: in a hard crash they break before the SG90's plastic gears do.

## Chassis and printed parts

![Print plate](images/print_plate_iso.png)

- **16 printed parts** fit on a single 256 × 256 mm plate (`hardware/print/Plate_All_PLA-PETG.3mf`).
- **PETG for the frame.** PLA softens at ~55–60 °C and warps in a car left in the sun. **PLA** is used for the bumper
  and the servo saver, which are meant to break first and be reprinted.
- **No heat-set inserts in the 3.5 mm floor**, because it is thinner than an insert. Every module is bolted from
  above into **M3 nuts captured in 5.6 mm hex pockets** on the underside. All floor screws are sized so that no
  thread or screw head sticks out below the chassis.
- **Drop-in motor trays.** The TT gearbox sits 0.25 mm below the floor surface, so the motor mounts are trays that
  drop through cut-outs in the plate. In v2 the shaft and boss slots were opened to the top edge so the motor can
  be lowered in from above.
- **Print orientation is part of the design.** The steering yoke prints lying on its side so the kingpin ears follow
  the layer lines. The knuckles print on their inner face so the Ø10 bearing bore is round. The D-adapters print upright.
- **Tolerance coupons come first:** screw clearance (+0.2–0.3 mm), hex pockets, Ø4.0 insert holes, the 623ZZ press fit,
  the Ø6.0 MR63ZZ pocket (parameter `kp_brg_od`) and the 5.2 × 3.6 D-tip.

The Fusion design is fully parametric. Kingpin spacing (`kp_half_track`), spacer length (`d_spacer_len`), bearing
pockets (`kp_brg_od`, `kp_brg_w`, `kp_brg_recess`), motor slot (`motor_gap`) and servo mount (`servo_tab_h`,
`servo_flange_t`) are named user parameters. The v3 steering change was mostly a matter of editing them.

## Layout

From nose to tail: PLA bumper → SG90 servo (base flush with the floor underside) with the 5 V board and 1000 µF
capacitor beside it → front axle with knuckles and kingpins → Mini 560 → ESP32 on a raised tray (left) and
L298N (right), with a wiring lane between them → battery holder between the two TT motors, right over the rear axle.
The switch and fuse sit in the two rear corners.

Putting the battery over the rear axle gives the ~60/40 rear-biased weight split that a rear-wheel-drive car needs for traction.

## ESP32 pin map

| Function | GPIO | Notes |
|---|---|---|
| Servo PWM | 18 | Outer pin row |
| L298N ENA (right motor PWM) | 25 | |
| L298N IN1 / IN2 | 26 / 27 | |
| L298N ENB (left motor PWM) | **13** | Moved from GPIO14, which outputs PWM during boot and twitched the motor |
| L298N IN3 / IN4 | 32 / 33 | |
| Battery voltage | 34 | ADC1, input-only |
| Status LED | 2 | On-board LED |

Avoided for external wiring: strapping pins 0, 2, 5, 12, 15 (GPIO2 only drives the on-board LED); GPIO 6–11 (flash);
ADC2 for anything analog (unusable with WiFi on).

## Firmware

See [`firmware/README.md`](../firmware/README.md) for the full list. In short:

- Motor pins go LOW before anything else at boot. WiFi starts last.
- **Failsafe** after 400 ms without a command. Driving resumes only after the throttle has returned to neutral.
- **Throttle ramping** and a 200 ms pause on direction change keep current peaks below the fuse rating.
- **Dead-zone compensation** (TT motors do not turn below ~35–45 % duty) and a left/right balance factor.
- **Electronic differential:** the inner rear wheel slows by the turning-radius ratio (~0.61 at full lock),
  computed from wheelbase, rear track and the actual steering angle.
- 100 Hz control loop on its own FreeRTOS task, guarded by the task watchdog (2 s).
- Every pin, calibration value and threshold is a `menuconfig` option (`Kconfig.projbuild`).

## Design iterations

The car went through three CAD revisions. Each one fixed problems found on the bench or in the CAD model.

**v1 → v2 (kingpin and motor mounts).**
- The first kingpin was a printed Ø4 pin in a Ø4.2 hole plus an M3 thread turning in plastic. It bound and squeaked:
  printed holes come out 0.1–0.2 mm small, slanted inserts misaligned the two halves, and the axial stack had zero
  clearance. It was replaced by the split steel kingpin on MR63ZZ bearings with 0.3 mm designed clearance.
- The motors could not be inserted into the first motor mounts, because the TT shaft sticks out on both sides of a closed
  Ø8 hole. The shaft and boss slots were opened to the top so the motor drops in from above.
- Raised the servo so its base is flush with the floor. Added a printed servo mount and a cable slot.
  Raised the ESP32 tray so female Dupont plugs fit underneath.

**v2 → v3 (steering geometry).**
- The front wheels were mounted backwards (hub outward), which forced the D-tip into the solid side of the hub. They were flipped to match the rears.
- After flipping, the front track was ~13 mm wider per side than the rear. The kingpin spacing went from 108 to 95 mm
  and the D-adapter spacer from 7.9 to 2 mm, so the front and rear tracks now match within 1 mm.
- Steering arms changed from 20° to 24° and tie rods from 58.8 to 53.2 mm, taking Ackermann from ~57 % to ~71 %. The axle screw became M3×45.
- Collision check in Fusion at 0°, ~15° and 30° both ways: tie rods ≥ 3.1 mm from the wheels, tyres 4.5 mm from
  the floor at full lock, axle screw heads ≥ 2.6 mm from the yoke.

**Electrical changes along the way:** added the reverse-current diode and the slow-blow fuse, moved ENB to GPIO13,
added ADC filtering with cut-off hysteresis and the deep-discharge warning, and moved the design to the 38-pin NodeMCU-32S board that was on hand.

## Possible next steps

- A small PCB to replace the perfboard and the Dupont wiring.
- A bent Ø1.5 steel-wire tie rod for zero steering slop.
- A per-cell balance lead or a 2S BMS instead of only total-pack monitoring.
- Encoders on the TT motors for closed-loop speed control.
