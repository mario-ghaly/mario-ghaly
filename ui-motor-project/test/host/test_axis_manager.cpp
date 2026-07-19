#include "Axis/AxisManager.h"
#include "test/host/FakeClock.h"
#include "test/host/FakeStepperMotor.h"
#include "test/host/TestFramework.h"

// Covers the collection-based AxisManager: it verifies the generalized
// registration/iteration mechanics that make adding a new axis a
// composition-root-only change, plus the backward-compatible surface the
// rest of the system relies on. (A genuinely new axis type would need a new
// AxisId enumerator, which is a product change, not a test fixture - so
// these tests exercise the mechanics using the existing Pan/Tilt ids.)

using AxisControl::AxisId;
using AxisControl::AxisManager;

TEST_CASE(convenience_ctor_registers_pan_then_tilt) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;
    AxisManager mgr(panMotor, tiltMotor, clock);

    CHECK(mgr.axisCount() == 2);
    CHECK(mgr.hasAxis(AxisId::Pan));
    CHECK(mgr.hasAxis(AxisId::Tilt));

    // Registration order (Pan then Tilt) drives telemetry key order.
    CHECK(mgr.axes()[0]->id() == AxisId::Pan);
    CHECK(mgr.axes()[1]->id() == AxisId::Tilt);
    return true;
}

TEST_CASE(default_ctor_plus_addAxis_matches_convenience_ctor) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;

    AxisManager mgr; // empty
    CHECK(mgr.axisCount() == 0);

    AxisControl::Axis &pan = mgr.addAxis(AxisId::Pan, panMotor, clock);
    mgr.addAxis(AxisId::Tilt, tiltMotor, clock);

    CHECK(mgr.axisCount() == 2);
    // addAxis returns the same instance the manager stores and looks up.
    CHECK(&pan == &mgr.pan());
    CHECK(&pan == &mgr.axis(AxisId::Pan));
    return true;
}

TEST_CASE(duplicate_addAxis_is_ignored) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor, secondPanMotor;

    AxisManager mgr(panMotor, tiltMotor, clock);
    AxisControl::Axis &again = mgr.addAxis(AxisId::Pan, secondPanMotor, clock);

    // Count unchanged, and the original Pan axis is returned - not a new one
    // bound to secondPanMotor.
    CHECK(mgr.axisCount() == 2);
    CHECK(&again == &mgr.pan());
    return true;
}

TEST_CASE(group_ops_fan_out_to_every_axis) {
    FakeClock clock;
    FakeStepperMotor panMotor, tiltMotor;
    AxisManager mgr(panMotor, tiltMotor, clock);
    mgr.begin();

    CHECK(!mgr.isAnyEnabled());
    mgr.setEnabledAll(true);
    CHECK(mgr.pan().isEnabled());
    CHECK(mgr.tilt().isEnabled());
    CHECK(mgr.isAnyEnabled());

    // Command both axes toward a target, then stop-all: both must hold.
    mgr.pan().setMaxSpeed(1000.0f);
    mgr.tilt().setMaxSpeed(1000.0f);
    mgr.pan().setTargetPosition(500);
    mgr.tilt().setTargetPosition(500);
    for (int i = 0; i < 2000; ++i) {
        clock.advanceMicros(100);
        mgr.update();
    }
    mgr.stopAllImmediate();
    CHECK(mgr.pan().status().currentSpeedStepsPerSec == 0.0f);
    CHECK(mgr.tilt().status().currentSpeedStepsPerSec == 0.0f);

    mgr.setEnabledAll(false);
    CHECK(!mgr.isAnyEnabled());
    return true;
}

int main() { return testfw::runAll(); }
