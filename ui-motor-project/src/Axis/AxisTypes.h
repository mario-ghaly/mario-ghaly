#pragma once

namespace AxisControl {

enum class AxisId {
    Pan,
    Tilt,
};

inline const char *axisIdToString(AxisId id) {
    return id == AxisId::Pan ? "pan" : "tilt";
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
