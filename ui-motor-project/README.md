# UI Motor Project — Pan & Tilt Head (v1.0)

Firmware and Web UI for a dual-axis Pan & Tilt Head: an **ESP32** driving two
**NEMA17** steppers through two **A4988** drivers, controlled from a dark,
responsive Web UI over **WebSocket** — no HTTP polling.

- Production-quality, modular, object-oriented embedded C++ (C++17).
- Non-blocking motion (accel-limited trapezoidal profile, no `delay()` in the control path).
- Two fully independent axes; hardware isolated behind interfaces so core logic is host-unit-tested.

---

## Table of Contents
1. [Hardware](#hardware)
2. [Build Instructions](#build-instructions)
3. [Flash Instructions](#flash-instructions)
4. [Configuration](#configuration)
5. [Folder Overview](#folder-overview)
6. [Testing](#testing)
7. [WebSocket Protocol](#websocket-protocol)
8. [Known Limitation: Calibration & Reboot](#known-limitation-calibration--reboot)
9. [Future Roadmap](#future-roadmap)

---

## Hardware

| | |
|---|---|
| MCU | ESP32-S3-N16R8 (16 MB QIO flash, 8 MB octal PSRAM) |
| Drivers | 2 × A4988 |
| Motors | 2 × NEMA17 |
| Power | 12 V DC (motors) |
| Comms | USB (flashing / serial) + WiFi (control) |
| Panel I/O | Play + Stop buttons, status LED, external trigger input |

### Pin map

Defined in `src/Config/Pins.h`, which is the single place to change if the
wiring moves.

| Signal | GPIO | |
|---|---|---|
| Pan STEP / DIR / EN | 4 / 5 / 6 | |
| Tilt STEP / DIR / EN | 7 / 15 / 16 | |
| Microstep MS1 / MS2 / MS3 | 9 / 10 / 11 | not in the wiring diagram — see the note in `Pins.h` |
| Status LED | 2 | |
| External trigger in | 8 | `INPUT_PULLDOWN`; drive HIGH to fire |
| Play button | 1 | active-low |
| Stop button | 17 | active-low |
| BOOT button | 0 | strapping pin; unused by firmware |

**GPIO 26–37 are unavailable on this module** — 26–32 are the SPI flash and
33–37 the octal PSRAM (the "R8"). 19/20 are native USB and 43/44 are the
serial monitor's UART.

**The GPIOs are 3.3 V and are not 5 V tolerant.** A 5 V trigger source must
be dropped to 3.3 V first (resistor divider, or an optocoupler for full
isolation) — wiring 5 V straight in can destroy the pin or the chip. The
A4988s themselves accept the S3's 3.3 V logic directly; tie their VDD to
3.3 V so the logic thresholds match.

### Pinout (`src/Config/Pins.h`)

| Signal | Pan | Tilt |
|---|---|---|
| STEP | GPIO25 | GPIO32 |
| DIR | GPIO26 | GPIO33 |
| ENABLE | GPIO27 | GPIO14 |

MS1 / MS2 / MS3 (shared by both drivers — microstepping is a single global
setting): **GPIO18 / GPIO19 / GPIO21**.

Onboard status LED: GPIO2. Factory-reset strap (reserved): GPIO4.

> Edit `src/Config/Pins.h` to match your wiring before flashing. It is the
> only file that needs to change for a different board layout.

---

## Build Instructions

This is a standard [PlatformIO](https://platformio.org/) project.

```bash
# from the ui-motor-project/ directory:
pio run                  # build firmware for the ESP32-S3-N16R8
pio run -t upload        # flash it
pio run -t uploadfs      # flash the web UI (data/) into LittleFS
```

Requirements: PlatformIO Core (`pip install platformio`) or the PlatformIO
IDE extension. The espressif32 platform, Arduino framework and the three
libraries below are fetched automatically on the first build.

> **Note on this repository's sandbox:** the environment this was developed
> in has no network access to the PlatformIO package registry, so `pio run`
> could not be executed here. `.github/workflows/ui-motor-project-build.yml`
> runs the real `pio run` plus the host test suite on every push — that
> workflow is the build-verification source of truth. Locally, any machine
> with normal network access builds it directly.

---

## Flash Instructions

### First flash, step by step

Assumes a fresh Windows machine and the VS Code route, which is the easier
one. Everything after step 4 is identical on macOS and Linux.

1. **Install VS Code**, then its **PlatformIO IDE** extension (Extensions
   sidebar → search `PlatformIO IDE` → Install). The first launch downloads
   its toolchain and takes a few minutes.

2. **Get the code.**
   ```bash
   git clone https://github.com/mario-ghaly/mario-ghaly.git
   cd mario-ghaly
   git checkout claude/ui-motor-project-dn4efi
   ```

3. **Open the right folder.** In VS Code use *File → Open Folder* and pick
   **`ui-motor-project/`** — not the repository root. PlatformIO only
   recognises a project by the `platformio.ini` sitting directly inside the
   folder you opened.

4. **Plug the board into the USB socket labelled `UART`,** not the one
   labelled `USB`. If Windows shows no new COM port, install the bridge
   driver — CH340 or CP210x depending on the board — then replug.

5. **Build.** PlatformIO toolbar (bottom bar) → **✓ Build**, or:
   ```bash
   pio run
   ```
   The very first build also downloads the espressif32 platform, so give it
   time. It should end with `SUCCESS`.

6. **Upload the firmware.** Toolbar → **→ Upload**, or:
   ```bash
   pio run -t upload
   ```

7. **Upload the web UI** — a *separate* step, and the one people miss.
   In the PlatformIO sidebar: *Project Tasks → esp32-s3-devkitc-1 →
   Platform → **Upload Filesystem Image***, or:
   ```bash
   pio run -t uploadfs
   ```

8. **Watch it boot.** Toolbar → **🔌 Monitor**, or `pio device monitor`.
   Confirm it reports 16 MB flash and 8 MB PSRAM, and prints its AP details.

9. **Connect.** On your phone or laptop join the WiFi network
   `PanTilt-Setup-XXXXXX` (password `pantilt123`), then open
   **http://192.168.4.1**. Set your real WiFi under *Settings → WiFi*; from
   then on it joins your network automatically at boot.

**If upload fails to start:** hold **BOOT**, tap **RESET**, release **BOOT**,
and retry — some S3 boards have no auto-reset circuit.

### What gets uploaded

Two artifacts must be uploaded: the **firmware** and the **LittleFS
filesystem image** (the Web UI in `data/` is served from flash, not compiled
into the binary).

```bash
pio run -t upload            # 1. flash firmware over USB
pio run -t uploadfs          # 2. upload data/ (Web UI) to the LittleFS partition
pio device monitor           # optional: serial console @ 115200 baud
```

Step 2 is easy to forget, and skipping it is the single most common way to
end up with a device that connects but serves a blank page: the firmware
boots fine, but there is no `index.html` in flash for it to serve.

First-boot flow after flashing:

1. Device finds no saved WiFi credentials → starts an Access Point
   `PanTilt-Setup-XXXXXX` (password `pantilt123`), static IP **192.168.4.1**.
2. Join that AP, browse to `http://192.168.4.1`, open **Settings → WiFi**, and
   submit your network credentials.
3. The device reconnects to your WiFi automatically on subsequent boots, and
   falls back to the Access Point if it can't.

### ESP32-S3 specifics

**Use the right USB port.** S3 dev boards have two USB-C sockets. The one
labelled **UART** (the CH340/CP210x bridge) is the reliable choice for
flashing. The one labelled **USB** is the chip's native port — it works, but
it disappears from the host every time the chip resets, which makes uploads
and the serial monitor flakier.

**If upload fails to start**, put the board in download mode by hand: hold
**BOOT**, tap **RESET**, release **BOOT**, then run the upload again. Some S3
boards need this because they lack the auto-reset circuit.

**Confirm the module really is an N16R8.** `platformio.ini` sets
`board_build.arduino.memory_type = qio_opi`, which is specific to octal
PSRAM. On a board with a different memory type the firmware still boots but
misbehaves around PSRAM. The serial monitor prints the detected flash and
PSRAM size at boot — check it says 16 MB flash and 8 MB PSRAM.

**A first flash of a board that has run other firmware** can inherit a stale
partition layout. `pio run -t erase` wipes it, after which re-run both the
firmware and filesystem uploads.

---

## Configuration

All tunables live under `src/Config/` — no magic numbers elsewhere.

| File | Purpose | Typical edits |
|---|---|---|
| `Config/Pins.h` | GPIO pin map for both A4988 drivers + shared microstep pins, status LED, factory-reset strap. | Match your wiring / board. |
| `Config/Defaults.h` | First-boot defaults and system-wide constants. | Speed/accel defaults, microstep default, AP SSID prefix & password, static-IP octets, STA connect timeout, state-broadcast rate (10 Hz), jog dead-man timeout (400 ms), max presets, NVS namespace names. |

Runtime-adjustable settings (speed, acceleration, microstepping, direction
invert, device name, WiFi) are changed from the **Settings** page and
persisted to flash — no rebuild needed. `Config/Defaults.h` only supplies the
values used before anything has been saved.

---

## Folder Overview

```
ui-motor-project/
├── platformio.ini          # build config: esp32-s3-devkitc-1 (N16R8), LittleFS
├── README.md               # this file
├── src/                     # firmware (C++17)
│   ├── main.cpp             # composition root: constructs & wires modules, owns loop()
│   ├── Config/              # pins + defaults (constants only, no logic)
│   ├── Core/                # Clock abstraction, ArduinoClock, CommandRouter (protocol)
│   ├── Motor/               # A4988 driver (StepperMotor) behind IStepperMotor + microstepping
│   ├── Axis/                # Axis (motion profile + calibration state), AxisManager
│   ├── Calibration/         # CalibrationManager (manual set-min/max/save workflow)
│   ├── Safety/              # SafetyManager (emergency stop latch, factory reset)
│   ├── Storage/             # StorageManager + WiFiCredentialsStore (Preferences/NVS)
│   ├── Network/             # NetworkManager (AP / STA / auto-fallback state machine)
│   └── WebServer/           # WebServerManager (LittleFS static) + WebSocketManager (transport)
├── data/                    # Web UI → LittleFS (vanilla HTML/CSS/JS, no build step)
│   ├── index.html           # Dashboard
│   ├── calibration.html     # Calibration
│   ├── settings.html        # Settings + WiFi + Factory Reset
│   ├── about.html           # About + calibration/homing caveat
│   ├── css/style.css        # dark responsive theme
│   └── js/                  # ws, joystick, common, dashboard, calibration, settings
└── test/                    # host-side unit tests (plain g++, no ESP32 toolchain)
    ├── run_host_tests.sh
    └── host/                # TestFramework, FakeClock, FakeStepperMotor, test_axis, test_calibration
```

---

## Testing

Pure motion/calibration logic (`Axis`, `AxisManager`, `CalibrationManager`)
depends only on the injectable `Core::IClock` and `Motor::IStepperMotor`
interfaces — never on Arduino/ESP32 APIs — so it is covered by host-side
unit tests that build and run with a plain `g++`:

```bash
./test/run_host_tests.sh      # 13 tests: 9 motion-profile + 4 calibration
```

This is the fastest way to confirm a change to the motion profile,
calibration workflow, or soft limits didn't regress; it is what caught and
let us fix a target-arrival overshoot bug during development
(`test/host/test_axis.cpp`). Hardware/flash-coupled code (`StepperMotor`,
`NetworkManager`, `StorageManager`, `WebServer*`, `CommandRouter`) is
verified by the CI `pio run`.

---

## WebSocket Protocol

Single endpoint `/ws`, JSON both directions.

**Client → server** (`{"cmd": "...", ...}`):
`enable`, `disable`, `home`, `stop`,
`jog {pan, tilt}` (normalized −1..1, send repeatedly while held; a 400 ms
dead-man timeout auto-stops a dropped stream),
`moveTo {pan, tilt}` (absolute steps),
`wifiConnect {ssid, password}`, `settingsSet {...}`,
`calBegin|calSetMin|calSetMax|calSave|calCancel {axis:"pan"|"tilt"}`,
`presetSave {name}` / `presetRename {id, name}` / `presetDelete {id}` /
`presetMoveTo {id}`, `factoryReset`.

**Server → client:**
- `{"type":"state", ...}` broadcast to all clients ~every 100 ms: network
  status, emergency status, both axes' full status, live settings, presets list.
- `{"type":"ack","ok":<bool>,"message":"..."}` for commands that can fail in a
  way the UI should explain (calibration, presets).

---

## Known Limitation: Calibration & Reboot

Version 1.0 has no limit switches or absolute position encoder (by design —
see the roadmap). `currentPositionSteps` always starts at 0 on boot, counted
only from wherever the mechanism physically is at power-on. A calibration
saved in a previous session is therefore only physically accurate if the head
is powered back on in the same position it was in when last calibrated. If it
was moved by hand while powered off, re-run Calibration. This is surfaced to
the user on the **About** page.

---

## Future Roadmap

Intentionally **not** implemented in v1.0 (per spec), but the module
boundaries were chosen so each can be added without a rewrite:

| Feature | Enabled by / where it slots in |
|---|---|
| Limit switches / homing | New `Homing` module + `Axis` gains a hardware-endstop input; `Safety` consulted. |
| Timeline motion / keyframes | New `Sequencer` module driving `AxisManager` targets over time. |
| Camera trigger output | New `Trigger` module + GPIO; a `CommandRouter` command. |
| Additional axes (e.g. Slider) | Reuse `Axis`/`StepperMotor` as-is; extend `AxisManager` aggregation + composition root (see handover §7). |
| Bluetooth control | Alternative transport alongside `WebSocketManager`, feeding the same `CommandRouter`. |
| OTA updates | New `OTA` module in `setup()`; no motion-path changes. |
| More panel buttons | Reuse `PanelButton` in `main.cpp`; add the pin to `Config/Pins.h`. |
| Display brightness | `settingsSet` field + a `Display` module. |

---

*Built incrementally in 7 reviewed phases: structure → motor/axis → WiFi →
Web UI/WebSocket → calibration → storage/safety → tests/docs.*
