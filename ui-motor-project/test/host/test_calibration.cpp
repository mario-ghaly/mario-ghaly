#include "Axis/AxisManager.h"
#include "Calibration/CalibrationManager.h"
#include "test/host/FakeClock.h"
#include "test/host/FakeStepperMotor.h"
#include "test/host/TestFramework.h"

using AxisControl::AxisId;
using AxisControl::AxisManager;
using Calibration::CalibrationManager;

namespace {

void runFor(AxisManager &mgr, FakeClock &clock, uint32_t totalMicros, uint32_t sliceMicros = 100) {
    for (uint32_t elapsed = 0; elapsed < totalMicros; elapsed += sliceMicros) {
        clock.advanceMicros(sliceMicros);
        mgr.update();
    }
}

} // namespace

TEST_CASE(calibration_requires_enabled_axis) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;
    AxisManager mgr(panMotor, tiltMotor, clock);
    mgr.begin();

    const auto result = CalibrationManager(mgr).begin(AxisId::Pan);
    CHECK(!result.success);
    return true;
}

TEST_CASE(full_calibration_workflow_produces_expected_limits) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;
    AxisManager mgr(panMotor, tiltMotor, clock);
    mgr.begin();
    mgr.setEnabledAll(true);
    mgr.pan().setMaxSpeed(1000.0f);
    mgr.pan().setAcceleration(3000.0f);

    CalibrationManager calibration(mgr);

    CHECK(calibration.begin(AxisId::Pan).success);

    mgr.pan().setTargetPosition(800);
    runFor(mgr, clock, 3'000'000);
    CHECK(calibration.setMaximum(AxisId::Pan).success);

    mgr.pan().setTargetPosition(-200);
    runFor(mgr, clock, 3'000'000);
    CHECK(calibration.setMinimum(AxisId::Pan).success);

    const auto saveResult = calibration.save(AxisId::Pan);
    CHECK(saveResult.success);
    CHECK(mgr.pan().isCalibrated());
    CHECK(mgr.pan().status().minLimitSteps == -200);
    CHECK(mgr.pan().status().maxLimitSteps == 800);
    CHECK(mgr.pan().status().homePositionSteps == 300);

    // Tilt axis is untouched by pan's calibration - each axis is independent.
    CHECK(!mgr.tilt().isCalibrated());
    return true;
}

TEST_CASE(save_fails_without_both_min_and_max) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;
    AxisManager mgr(panMotor, tiltMotor, clock);
    mgr.begin();
    mgr.setEnabledAll(true);

    CalibrationManager calibration(mgr);
    calibration.begin(AxisId::Tilt);
    calibration.setMaximum(AxisId::Tilt); // only max, no min

    const auto result = calibration.save(AxisId::Tilt);
    CHECK(!result.success);
    CHECK(!mgr.tilt().isCalibrated());
    return true;
}

TEST_CASE(cancel_clears_in_progress_calibration) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;
    AxisManager mgr(panMotor, tiltMotor, clock);
    mgr.begin();
    mgr.setEnabledAll(true);

    CalibrationManager calibration(mgr);
    calibration.begin(AxisId::Pan);
    calibration.setMaximum(AxisId::Pan);
    CHECK(calibration.cancel(AxisId::Pan).success);

    // A save attempt after cancel must fail: the captured max was discarded.
    CHECK(!calibration.save(AxisId::Pan).success);
    return true;
}

int main() { return testfw::runAll(); }
