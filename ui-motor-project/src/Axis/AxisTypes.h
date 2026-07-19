#pragma once

namespace AxisControl {

// To add a new axis (e.g. Slider), add its enumerator here and its string
// in axisIdToString() below - those two co-located edits are the only
// change needed in this file. AxisManager, CommandRouter's telemetry and
// the other core modules iterate axes generically and need no change.
enum class AxisId {
    Pan,
    Tilt,
};

inline const char *axisIdToString(AxisId id) {
    switch (id) {
        case AxisId::Pan:
            return "pan";
        case AxisId::Tilt:
            return "tilt";
    }
    // No default: with -Wall this makes a newly added AxisId a compile
    // warning here until its string is provided.
    return "unknown";
}

// Snapshot of an axis' state, used by the WebServer layer to build the
// telemetry JSON and by the UI to render Dashboard/Calibration pages.
struct AxisStatus {
    AxisId id;
    long currentPositionSteps = 0;
    long targetPositionSteps = 0;
    float currentSpeedStepsPerSec = 0.0f; // signed: sign is direction of travel
    bool enabled = false;
    bool moving = false;
    bool homing = false;  // true while executing a home() move specifically
    bool jogging = false; // true while a joystick/jog command is actively driving this axis
    bool calibrated = false;
    bool calibrating = false;
    bool calibrationMinSet = false;
    bool calibrationMaxSet = false;
    long minLimitSteps = 0;
    long maxLimitSteps = 0;
    long homePositionSteps = 0;
    bool atMinLimit = false;
    bool atMaxLimit = false;
};

} // namespace AxisControl
