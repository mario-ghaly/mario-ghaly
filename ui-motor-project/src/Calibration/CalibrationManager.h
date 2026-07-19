#pragma once

#include <string>

#include "Axis/AxisManager.h"

// Coordinates the manual calibration workflow described in the spec: the
// user jogs an axis by hand (via the existing jog command - calibration
// doesn't need a special motion mode), then presses Set Minimum, Set
// Maximum and Save Calibration. CalibrationManager is a thin layer over
// Axis's own calibration state machine (Axis/Axis.h) that adds
// precondition checks and human-readable results for the UI; it holds no
// calibration state of its own.
//
// Persisting a saved calibration to flash is wired in Phase 6 once
// Storage exists - CommandRouter calls into StorageManager after a
// successful save() here.
namespace Calibration {

struct CalibrationResult {
    bool success;
    std::string message;
};

class CalibrationManager {
public:
    explicit CalibrationManager(AxisControl::AxisManager &axisManager);

    CalibrationResult begin(AxisControl::AxisId axisId);
    CalibrationResult setMinimum(AxisControl::AxisId axisId);
    CalibrationResult setMaximum(AxisControl::AxisId axisId);
    CalibrationResult save(AxisControl::AxisId axisId);
    CalibrationResult cancel(AxisControl::AxisId axisId);

private:
    AxisControl::AxisManager &axisManager_;
};

} // namespace Calibration
