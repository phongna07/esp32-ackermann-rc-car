# Firmware (ESP32 NodeMCU-32S, ESP-IDF 6.1)

Native ESP-IDF firmware in C with FreeRTOS. No Arduino layer. The ESP32 runs its own WiFi access point and serves a
touch gamepad web page. Commands come back over a WebSocket 25 times a second.

## Driving

1. Switch the car on. The ESP32 opens the WiFi network **`RC-Car`** (default password `rccar1234`; change it in menuconfig).
2. Connect your phone and open **http://192.168.4.1**.
3. Turn the phone to landscape. It now works as a gamepad:

| Control | Action |
|---|---|
| Left stick (vertical) | Throttle / reverse |
| Right stick (horizontal) | Steering |
| Slow / Medium / Fast | Speed limit 40 / 70 / 100 % |
| **STOP** | Latching emergency stop. Tap again to resume |
| ⛶ | Full screen (Android also locks landscape) |
| W A S D / arrows, Space | Keyboard control for testing from a laptop |

The page also shows the battery voltage, the round-trip latency (ms) and the actual duty of each motor.

> If Android reports "WiFi has no Internet", choose **Stay connected**. If the page still does not open, turn mobile data off.

## Build and flash

Open a terminal with the ESP-IDF 6.1 environment (on Windows: *ESP-IDF PowerShell*), then from this folder:

```powershell
idf.py build
```
```powershell
idf.py -p COM5 flash monitor
```

Replace `COM5` with your board's port. **Switch the battery off while flashing.**

## Safety features

| Feature | Behaviour |
|---|---|
| Safe boot | The first thing `app_main` does is drive IN1–IN4 and ENA/ENB LOW and centre the servo. WiFi starts only after that |
| Failsafe | No command for 400 ms (WiFi lost, tab closed, screen off, app switched): motors stop at once and the servo centres |
| Throttle must return to neutral | After connecting, after a failsafe or after STOP, the motors only run once the throttle stick has been back to centre. The car never takes off because a finger was still on the stick when the link came back |
| Single driver | Only one device drives. A second device can watch and takes over when the first disconnects or stays silent for 400 ms |
| Throttle ramp | Accelerate at 250 %/s, decelerate at 500 %/s. On direction change the car ramps to 0, waits 200 ms, then reverses. This limits current peaks so the fuse does not blow |
| Watchdog | If the 100 Hz control task hangs for 2 s, the ESP32 resets, and motors are off at boot |
| Low battery | Below 7.0 V for 1.5 s the motors are cut; they are re-enabled only above 7.3 V for 1.5 s (hysteresis) |
| Empty battery | Below 6.8 V for 3 s: WiFi off, servo pulses off, LED short blink every 2 s. Latched until power-off, so a forgotten car does not drain the cells (there is no BMS) |
| Divider not fitted | In *Auto* mode, a reading below 3 V on GPIO34 means no divider is fitted: the page shows `N/A` and the cut-off is disabled |
| Brownout detector | Kept enabled in `sdkconfig.defaults` |

Status LED (GPIO2): slow blink while waiting for a phone · solid while driving · fast blink when connected but stopped
(STOP, waiting for neutral, low battery) · short blink every 2 s when the battery is empty.

## Calibration (menuconfig)

```powershell
idf.py menuconfig
```

Open the **RC Car** menu, then run `idf.py -p COM5 flash` again. For the first run, **put the car on a stand so the wheels are off the ground**, then:

1. **Motor direction** (`Drive motors`): push the throttle forward. If a wheel turns backwards, enable `Reverse right motor` or `Reverse left motor`. The two motors are mounted mirrored, so one side usually needs it.
2. **Steering direction** (`Steering servo`): push the right stick to the right. If the wheels turn left, enable `Reverse steering direction`.
3. **Centre trim**: release the stick. If the wheels are not straight, adjust `Center pulse width` (default 1500 µs; ~11 µs per degree).
4. **Maximum angle**: default ±36.4° (steering geometry v3). If the tie rods bind or the servo buzzes at full lock, lower `Max servo angle`.
5. **Dead zone** (`Minimum duty`): default 40 %. If a motor hums without turning at low throttle, raise it; if the car jumps as soon as you touch the throttle, lower it.
6. **Left/right balance**: drive straight on the floor. If the car drifts left, the right motor is faster: lower `Right motor scale` (for example 92 %). Drifts right: do the opposite.
7. **Divider ratio**: measure the battery with a multimeter and compare with the page. New `Divider ratio` = old × (meter / page).

Other parameters: motor PWM frequency (1 kHz), ramp rates, failsafe timeout, battery thresholds, pin assignment, WiFi
SSID/password/channel, and the electronic differential (on by default: at full lock the inner rear wheel turns at ~0.61× the outer one).

## Code layout

| File | Responsibility |
|---|---|
| `main/main.c` | Boot order |
| `main/motor.c` | L298N driver: LEDC PWM 10-bit, direction, dead-zone compensation, left/right scale |
| `main/servo.c` | SG90: LEDC 50 Hz 14-bit, trim, angle limit |
| `main/control.c` | 100 Hz control loop: failsafe, neutral interlock, ramping, electronic differential, driver arbitration, watchdog feed |
| `main/battery.c` | ADC1 channel 6 (GPIO34) with the ESP-IDF calibration API, filtering, cut-off with hysteresis, divider detection |
| `main/web.c` | WiFi AP, HTTP server, WebSocket `/ws`, status push 5 times a second |
| `main/status_led.c` | Status LED patterns |
| `main/web/index.html` | Gamepad page, embedded into the firmware image at build time |
| `main/Kconfig.projbuild` | Every pin, calibration value and threshold as a menuconfig option |

**WebSocket protocol.** The phone sends `C <throttle> <steer> <gear%> <stop> <seq>` (throttle and steer from −1000 to 1000)
every 40 ms. The ESP32 answers with a JSON status 5 times a second and echoes `seq`, which the page uses to measure latency.

## Hardware notes

- Between ESP32 reset and `motor_init()` (~0.3 s) the GPIOs float. If a motor twitches at power-on, add 10 kΩ pull-downs on ENA and ENB.
- The ESP32 antenna faces the battery. To find the range limit, walk away with the page open and watch the latency:
  above ~150 ms, or when the failsafe starts to trigger, you have reached it.
