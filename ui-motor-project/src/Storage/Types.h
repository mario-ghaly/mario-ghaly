#pragma once

#include <Arduino.h>

#include "Config/Defaults.h"

// Plain value types persisted by StorageManager. Kept separate from the
// StorageManager class itself so other modules (CommandRouter) can build
// these without depending on the Preferences-backed implementation.
namespace Storage {

struct MotionSettings {
    float maxSpeedPan = Config::kDefaultMaxSpeedStepsPerSec;
    float maxSpeedTilt = Config::kDefaultMaxSpeedStepsPerSec;
    float accelPan = Config::kDefaultAccelerationStepsPerSec2;
    float accelTilt = Config::kDefaultAccelerationStepsPerSec2;
    uint8_t microstep = Config::kDefaultMicrostepMode;
    bool invertPan = false;
    bool invertTilt = false;
    String deviceName = Config::kDefaultDeviceName;
    // Arms/disarms the external hardware trigger input (Config::kExternalTriggerPin).
    // Off by default so a device with nothing wired to that pin can't be
    // started by electrical noise.
    bool externalTriggerEnabled = false;
};

struct AxisCalibrationData {
    long minSteps = 0;
    long maxSteps = 0;
    bool calibrated = false;
};

struct Preset {
    uint8_t id = 0;
    String name;
    long panSteps = 0;
    long tiltSteps = 0;
};

} // namespace Storage
