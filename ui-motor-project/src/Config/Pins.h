#pragma once

// Hardware pin map for the ESP32 DevKit V1 (DOIT) target.
// Centralising pins here means every other module stays board-agnostic;
// porting to ESP32-S3 in the future only requires a new pin map here.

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
    .step = 25,
    .dir = 26,
    .enable = 27,
};

// Tilt axis A4988 driver.
inline constexpr MotorPins kTiltMotorPins{
    .step = 32,
    .dir = 33,
    .enable = 14,
};

inline constexpr MicrostepPins kMicrostepPins{
    .ms1 = 18,
    .ms2 = 19,
    .ms3 = 21,
};

inline constexpr uint8_t kStatusLedPin = 2;   // onboard LED on most DevKit V1 boards
inline constexpr uint8_t kFactoryResetPin = 4; // hold low at boot to force factory reset

// External hardware trigger input (e.g. a physical start button) that starts
// Timeline playback in any connected browser tab - see main.cpp's loop() and
// data/js/timeline.js. GPIO 35 is input-only and free on the DevKit V1.
//
// IMPORTANT - ESP32 GPIOs are 3.3V logic and are NOT 5V tolerant. Do not
// wire a 5V signal directly into this pin - it can damage or destroy the
// pin/chip. If the external button/device truly drives 5V, step it down
// first (a simple resistor voltage divider to ~3.3V, or an optocoupler for
// full isolation). GPIO 34-39 have no internal pull resistor, so the
// external circuit must drive a clean HIGH/LOW level itself.
inline constexpr uint8_t kExternalTriggerPin = 35;

} // namespace Config
