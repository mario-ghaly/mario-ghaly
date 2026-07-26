#pragma once

#include <cstdint>

// Hardware pin map for the ESP32-S3-N16R8 target (16MB flash, 8MB octal
// PSRAM), matching the project's wiring diagram.
// Centralising pins here means every other module stays board-agnostic;
// retargeting another board only requires a new pin map in this file.
//
// RESERVED PINS ON THIS MODULE - do not reuse for anything below:
//   GPIO 26-32  SPI flash
//   GPIO 33-37  octal PSRAM (the "R8" in N16R8) + flash
//   GPIO 19/20  native USB D-/D+
//   GPIO 43/44  UART0 (serial monitor)
//   GPIO 3/45/46  strapping pins
// Free and unused by this project: 9-14, 18, 21, 38-42, 47, 48.

namespace Config {

struct MotorPins {
    uint8_t step;
    uint8_t dir;
    uint8_t enable;
};

// A4988 MS1/MS2/MS3 microstepping pins are shared between both drivers:
// both axes are always configured to the same microstep resolution.
struct MicrostepPins {
    uint8_t ms1;
    uint8_t ms2;
    uint8_t ms3;
};

// Pan axis A4988 driver.
inline constexpr MotorPins kPanMotorPins{
    .step = 4,
    .dir = 5,
    .enable = 6,
};

// Tilt axis A4988 driver.
inline constexpr MotorPins kTiltMotorPins{
    .step = 7,
    .dir = 15,
    .enable = 16,
};

// NOTE: the wiring diagram does not show MS1/MS2/MS3, so these are assigned
// to free pins rather than measured from it. Two valid setups:
//   - Wire these three to the A4988s and the Settings page's Microstepping
//     control works as intended.
//   - Leave them unwired and set microstepping with the driver board's own
//     jumpers; the Settings control then has no effect (the driver ignores
//     pins that aren't connected to it).
// Either way the firmware behaves correctly - only change these numbers if
// the drivers are actually wired to different pins.
inline constexpr MicrostepPins kMicrostepPins{
    .ms1 = 9,
    .ms2 = 10,
    .ms3 = 11,
};

inline constexpr uint8_t kStatusLedPin = 2; // external status LED

// External hardware trigger input (the physical start button) that starts
// Timeline playback in any connected browser tab - see main.cpp's loop() and
// data/js/timeline.js.
//
// IMPORTANT - ESP32-S3 GPIOs are 3.3V logic and are NOT 5V tolerant. Do not
// wire a 5V signal directly into this pin - it can damage or destroy the
// pin/chip. If the external button/device truly drives 5V, step it down
// first (a resistor voltage divider to ~3.3V, or an optocoupler for full
// isolation).
//
// Unlike the previous board's input-only pin, GPIO 8 has an internal pull
// resistor, so main.cpp configures it as INPUT_PULLDOWN: an unwired pin
// reads a clean LOW instead of floating and firing on electrical noise.
// The external circuit therefore only needs to drive it HIGH to trigger.
inline constexpr uint8_t kExternalTriggerPin = 8;

// --- Front-panel buttons ------------------------------------------------
// All three are wired active-low (the button shorts the pin to GND) and use
// the internal pull-up, so they idle HIGH and read LOW while pressed.

// Starts the saved Timeline sequence, exactly like the web UI's Play button
// and the external trigger input above.
inline constexpr uint8_t kButtonPlayPin = 1;

// Physical emergency stop: halts both axes immediately and latches until
// the operator clears it by enabling the motors again.
inline constexpr uint8_t kButtonStopPin = 17;

// GPIO 0 is the module's BOOT strapping pin. It is safe to read as an
// ordinary button while the firmware is running, but it must NOT be held
// low across a reset - that puts the chip into USB download mode instead of
// running the firmware. So a pin-based factory reset would have to be "hold
// for a few seconds while running", never "hold at boot". No firmware reads
// it yet; factory reset is currently a Settings-page action only.
inline constexpr uint8_t kFactoryResetPin = 0;

} // namespace Config
