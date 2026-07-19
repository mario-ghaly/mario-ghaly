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

} // namespace Config
