#include <cmath>

#include "Axis/Axis.h"
#include "test/host/FakeClock.h"
#include "test/host/FakeStepperMotor.h"
#include "test/host/TestFramework.h"

using AxisControl::Axis;
using AxisControl::AxisId;

namespace {

// Drives update() forward in small fixed time slices, simulating the main
// loop calling Axis::update() as fast as possible.
void runFor(Axis &axis, FakeClock &clock, uint32_t totalMicros, uint32_t sliceMicros = 100) {
    for (uint32_t elapsed = 0; elapsed < totalMicros; elapsed += sliceMicros) {
        clock.advanceMicros(sliceMicros);
        axis.update();
    }
}

} // namespace

TEST_CASE(disabled_axis_does_not_move) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();

    axis.setTargetPosition(500);
    runFor(axis, clock, 2'000'000);

    CHECK(motor.stepCount_ == 0);
    CHECK(axis.status().currentPositionSteps == 0);
    return true;
}

TEST_CASE(enabled_axis_reaches_target_and_stops) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(800.0f);
    axis.setAcceleration(1500.0f);

    axis.setTargetPosition(500);
    runFor(axis, clock, 3'000'000);

    const auto status = axis.status();
    CHECK(status.currentPositionSteps == 500);
    CHECK(status.targetPositionSteps == 500);
    CHECK(!status.moving);
    CHECK(status.currentSpeedStepsPerSec == 0.0f);
    CHECK(motor.forwardSteps_ == 500);
    CHECK(motor.backwardSteps_ == 0);
    return true;
}

TEST_CASE(negative_target_moves_backward) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1000.0f);
    axis.setAcceleration(3000.0f);

    axis.setTargetPosition(-300);
    runFor(axis, clock, 3'000'000);

    CHECK(axis.status().currentPositionSteps == -300);
    CHECK(motor.backwardSteps_ == 300);
    return true;
}

TEST_CASE(calibration_clamps_target_and_stops_at_limits) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1000.0f);
    axis.setAcceleration(3000.0f);

    // Move to +1000 first so we have real physical range to calibrate against.
    axis.setTargetPosition(1000);
    runFor(axis, clock, 3'000'000);
    axis.beginCalibration();
    axis.setCalibrationMaxHere(); // max = 1000

    axis.setTargetPosition(0);
    runFor(axis, clock, 3'000'000);
    axis.setCalibrationMinHere(); // min = 0

    CHECK(axis.saveCalibration());
    CHECK(axis.isCalibrated());
    CHECK(axis.status().minLimitSteps == 0);
    CHECK(axis.status().maxLimitSteps == 1000);
    CHECK(axis.status().homePositionSteps == 500);

    // Requesting far beyond the calibrated max must clamp, not overshoot.
    axis.setTargetPosition(50000);
    runFor(axis, clock, 5'000'000);
    CHECK(axis.status().currentPositionSteps == 1000);
    CHECK(!axis.status().moving);
    return true;
}

TEST_CASE(home_moves_to_calibrated_midpoint) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1200.0f);
    axis.setAcceleration(4000.0f);

    axis.applyStoredCalibration(-200, 400, true);
    CHECK(axis.home());
    runFor(axis, clock, 3'000'000);

    CHECK(axis.status().currentPositionSteps == 100); // (-200+400)/2
    CHECK(!axis.status().moving);
    return true;
}

TEST_CASE(home_fails_when_not_calibrated) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);

    CHECK(!axis.home());
    return true;
}

TEST_CASE(status_reports_homing_only_while_a_home_move_is_in_flight) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1200.0f);
    axis.setAcceleration(4000.0f);
    axis.applyStoredCalibration(-200, 400, true);

    CHECK(!axis.status().homing); // idle before any home() call

    CHECK(axis.home());
    runFor(axis, clock, 50'000); // a little underway, not yet arrived
    CHECK(axis.status().homing);
    CHECK(axis.status().moving);

    runFor(axis, clock, 3'000'000); // let it arrive
    CHECK(!axis.status().moving);
    CHECK(!axis.status().homing); // homing clears once arrived, even though home() was never re-called
    return true;
}

TEST_CASE(setTargetPosition_and_stopImmediate_cancel_the_homing_flag) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1200.0f);
    axis.setAcceleration(4000.0f);
    axis.applyStoredCalibration(-200, 400, true);

    axis.home();
    runFor(axis, clock, 50'000);
    CHECK(axis.status().homing);

    axis.setTargetPosition(300); // an ordinary move-to should no longer read as "homing"
    CHECK(!axis.status().homing);

    axis.home();
    runFor(axis, clock, 50'000);
    CHECK(axis.status().homing);
    axis.stopImmediate();
    CHECK(!axis.status().homing);
    return true;
}

TEST_CASE(status_reports_jogging_only_while_jog_is_actively_driving) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1000.0f);
    axis.setAcceleration(2000.0f);

    CHECK(!axis.status().jogging);
    axis.jog(0.6f);
    CHECK(axis.status().jogging);

    axis.jog(0.0f); // release, below the dead zone
    CHECK(!axis.status().jogging);
    return true;
}

TEST_CASE(jog_dead_man_timeout_stops_axis) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1000.0f);
    axis.setAcceleration(2000.0f);

    axis.jog(1.0f);
    runFor(axis, clock, 300'000); // 300ms of continuous jogging
    const long positionAfterJogging = axis.status().currentPositionSteps;
    CHECK(positionAfterJogging > 0);
    CHECK(axis.status().moving);

    // Stop sending jog() (simulates a dropped WebSocket / released joystick)
    // and let more time pass than the dead-man timeout.
    runFor(axis, clock, 1'000'000);

    CHECK(!axis.status().moving);
    const long positionAfterTimeout = axis.status().currentPositionSteps;
    CHECK(positionAfterTimeout >= positionAfterJogging); // may coast a little further while decelerating

    // No further motion should occur even after a long time.
    runFor(axis, clock, 2'000'000);
    CHECK(axis.status().currentPositionSteps == positionAfterTimeout);
    return true;
}

TEST_CASE(disable_immediately_holds_position) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1000.0f);
    axis.setAcceleration(2000.0f);

    axis.setTargetPosition(10000);
    runFor(axis, clock, 100'000); // let it get moving

    axis.setEnabled(false);
    const long positionAtDisable = axis.status().currentPositionSteps;
    runFor(axis, clock, 500'000);

    CHECK(axis.status().currentPositionSteps == positionAtDisable);
    CHECK(!axis.status().moving);
    return true;
}

TEST_CASE(stop_immediate_halts_without_ramp) {
    FakeClock clock;
    FakeStepperMotor motor;
    Axis axis(AxisId::Pan, motor, clock);
    axis.begin();
    axis.setEnabled(true);
    axis.setMaxSpeed(1000.0f);
    axis.setAcceleration(2000.0f);

    axis.setTargetPosition(10000);
    runFor(axis, clock, 500'000); // now at speed

    axis.stopImmediate();
    CHECK(axis.status().currentSpeedStepsPerSec == 0.0f);
    CHECK(axis.status().targetPositionSteps == axis.status().currentPositionSteps);
    return true;
}

int main() { return testfw::runAll(); }
