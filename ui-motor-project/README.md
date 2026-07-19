# UI Motor Project - Pan & Tilt Head (v1.0)

Firmware and Web UI for a dual-axis Pan & Tilt Head: an ESP32 driving two
NEMA17 steppers through two A4988 drivers, controlled from a dark,
responsive Web UI over WebSocket - no HTTP polling.

## Hardware

| | |
|---|---|
| MCU | ESP32 DevKit V1 (DOIT). ESP32-S3 build target reserved for the future, no S3-specific code yet. |
| Drivers | 2 x A4988 |
| Motors | 2 x NEMA17 |
| Power | 12V DC (motors) |
| Comms | USB (flashing/serial) + WiFi (control) |

### Pinout (`src/Config/Pins.h`)

| Signal | Pan | Tilt |
|---|---|---|
| STEP | GPIO25 | GPIO32 |
| DIR | GPIO26 | GPIO33 |
| ENABLE | GPIO27 | GPIO14 |

MS1/MS2/MS3 (shared by both drivers - microstepping is a single global
setting): GPIO18 / GPIO19 / GPIO21.

Adjust `src/Config/Pins.h` to match your wiring before flashing.

## Building

This is a standard [PlatformIO](https://platformio.org/) project.

```
pio run -e esp32dev          # build
pio run -e esp32dev -t upload -t monitor   # flash + serial monitor
pio run -e esp32dev -t uploadfs            # upload the Web UI (data/) to LittleFS
```

Both firmware and the LittleFS filesystem image need to be uploaded - the
Web UI is served from LittleFS, not compiled into the binary.

> **Note on this repository's build environment:** the sandbox this project
> was developed in has no network access to the PlatformIO package
> registry, so `pio run` could not be executed here to verify the ESP32
> build. The architecture was written for correctness under manual review,
> and `.github/workflows/ui-motor-project-build.yml` runs the real
> `pio run` (both `esp32dev` and `esp32-s3-devkitc-1`) plus the host test
> suite on every push - check that workflow's status for build
> verification, or run `pio run` locally/in CI with normal network access.

## Testing

Pure motion/calibration logic (`Axis`, `AxisManager`, `CalibrationManager`)
depends only on injectable `Core::IClock` and `Motor::IStepperMotor`
interfaces, not on Arduino/ESP32 APIs, so it's covered by host-side unit
tests that build and run with a plain `g++` - no ESP32 toolchain needed:

```
./test/run_host_tests.sh
```

This is the fastest way to verify a change to the motion profile,
calibration workflow, or safety limits didn't break anything, and it's
what caught (and let us fix) a target-arrival overshoot bug during
development - see `test/host/test_axis.cpp`.

Everything touching real hardware or flash (`StepperMotor`, `NetworkManager`,
`StorageManager`, `WebServer*`, `CommandRouter`) is reviewed by hand and
exercised via the PlatformIO build in CI; it isn't part of the host suite
since it needs Arduino/ESP32 headers.

## Architecture

```
Config       pins.h / defaults.h - no logic, just constants
Core         Clock abstraction, ArduinoClock, CommandRouter (WebSocket <-> domain), main.cpp wiring
Motor        StepperMotor (A4988 GPIO driver) behind IStepperMotor
Axis         Axis (accel-limited motion profile + calibration state), AxisManager (owns Pan/Tilt)
Calibration  CalibrationManager - coordinates the manual calibration workflow
Safety       SafetyManager - emergency stop latch, Factory Reset
Storage      StorageManager (Settings/Calibration/Presets), WiFiCredentialsStore - both Preferences/NVS-backed
Network      NetworkManager - AP/STA state machine
WebServer    WebServerManager (LittleFS static files), WebSocketManager (transport)
data/        The Web UI itself: Dashboard, Calibration, Settings, About (vanilla HTML/CSS/JS, no build step)
```

Each axis (Pan, Tilt) is a fully independent `Axis` instance: its own
position/target/speed/acceleration/limits/enabled/calibration state, and
its own `StepperMotor`. `AxisManager` only fans out whole-system commands
(enable both, home both, stop both) - it never couples their motion.

### WebSocket protocol

Single endpoint, `/ws`, JSON both ways.

**Client -> server commands** (`{"cmd": "...", ...}`):
`enable`, `disable`, `home`, `stop`, `jog {pan, tilt}` (normalized -1..1,
call repeatedly while held - a 400ms dead-man timeout auto-stops a
dropped joystick stream), `moveTo {pan, tilt}` (absolute steps),
`wifiConnect {ssid, password}`, `settingsSet {...}`,
`calBegin/calSetMin/calSetMax/calSave/calCancel {axis: "pan"|"tilt"}`,
`presetSave {name}` / `presetRename {id, name}` / `presetDelete {id}` /
`presetMoveTo {id}`, `factoryReset`.

**Server -> client:**
- A `{"type":"state", ...}` snapshot broadcast to all clients roughly
  every 100ms: network status, emergency status, both axes' full
  `AxisStatus`, live settings, and the presets list.
- A `{"type":"ack","ok":bool,"message":"..."}` reply for commands that can
  fail for reasons the UI should explain (calibration, presets).

## Known limitation: calibration survives reboot only if the mechanism didn't move

Version 1.0 has no limit switches or absolute position encoder (by design -
see "Future Features" below). `currentPositionSteps` always starts at 0 on
boot, counted only from wherever the mechanism physically is when powered
on. A calibration saved in a previous session is only physically accurate
if the pan/tilt head is powered back on in the same position it was in
when you last calibrated it. If it was moved by hand while powered off,
re-run Calibration. This is explained on the Web UI's About page.

## Explicitly not implemented in v1.0

Per spec, these are intentionally deferred to keep v1.0 scoped, but the
module boundaries above were chosen so they can be added without a
rewrite: limit switches, timeline motion / keyframes, camera trigger
output, Bluetooth, OTA updates, ESP32-S3-specific features, display
brightness control.

## Development phases

Built and committed incrementally, each phase reviewed/tested before the
next started:

1. Project structure & build skeleton
2. Motor control & Axis motion system (accel-limited, no `delay()`)
3. WiFi (AP first-boot / STA / automatic fallback)
4. Web UI & WebSocket protocol (Dashboard, Settings, About)
5. Manual Calibration workflow (+ Calibration page)
6. Storage persistence (Settings/Calibration/Presets), Presets UI, Factory Reset
7. Host-side test suite, documentation, CI build workflow
