#include "Calibration/CalibrationManager.h"

namespace Calibration {

CalibrationManager::CalibrationManager(AxisControl::AxisManager &axisManager) : axisManager_(axisManager) {}

CalibrationResult CalibrationManager::begin(AxisControl::AxisId axisId) {
    AxisControl::Axis &axis = axisManager_.axis(axisId);
    if (!axis.isEnabled()) {
        return {false, "Enable motors before starting calibration"};
    }
    axis.beginCalibration();
    return {true, "Calibration started - jog to a limit, then press Set Minimum or Set Maximum"};
}

CalibrationResult CalibrationManager::setMinimum(AxisControl::AxisId axisId) {
    axisManager_.axis(axisId).setCalibrationMinHere();
    return {true, "Minimum position captured"};
}

CalibrationResult CalibrationManager::setMaximum(AxisControl::AxisId axisId) {
    axisManager_.axis(axisId).setCalibrationMaxHere();
    return {true, "Maximum position captured"};
}

CalibrationResult CalibrationManager::save(AxisControl::AxisId axisId) {
    if (axisManager_.axis(axisId).saveCalibration()) {
        return {true, "Calibration saved"};
    }
    return {false, "Set both Minimum and Maximum at different positions before saving"};
}

CalibrationResult CalibrationManager::cancel(AxisControl::AxisId axisId) {
    axisManager_.axis(axisId).cancelCalibration();
    return {true, "Calibration cancelled"};
}

} // namespace Calibration
