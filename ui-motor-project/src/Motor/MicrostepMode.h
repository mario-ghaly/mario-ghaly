#pragma once

#include <cstdint>

// A4988 microstep resolution, selected via the MS1/MS2/MS3 pins.
// https://www.pololu.com/product/1182 truth table.
namespace Motor {

enum class MicrostepMode : uint8_t {
    Full = 0,
    Half = 1,
    Quarter = 2,
    Eighth = 3,
    Sixteenth = 4,
};

struct MicrostepPinState {
    bool ms1;
    bool ms2;
    bool ms3;
};

inline MicrostepPinState microstepPinState(MicrostepMode mode) {
    switch (mode) {
        case MicrostepMode::Full:      return {false, false, false};
        case MicrostepMode::Half:      return {true,  false, false};
        case MicrostepMode::Quarter:   return {false, true,  false};
        case MicrostepMode::Eighth:    return {true,  true,  false};
        case MicrostepMode::Sixteenth: return {true,  true,  true};
    }
    return {true, true, true};
}

// Multiplier applied to a "full step" motion value to get microsteps,
// e.g. 1 full step == 16 microsteps in Sixteenth mode.
inline uint16_t microstepMultiplier(MicrostepMode mode) {
    switch (mode) {
        case MicrostepMode::Full:      return 1;
        case MicrostepMode::Half:      return 2;
        case MicrostepMode::Quarter:   return 4;
        case MicrostepMode::Eighth:    return 8;
        case MicrostepMode::Sixteenth: return 16;
    }
    return 16;
}

} // namespace Motor
