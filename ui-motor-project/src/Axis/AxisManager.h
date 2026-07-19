#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "Axis/Axis.h"
#include "Core/Clock.h"
#include "Motor/IStepperMotor.h"

// Owns an arbitrary set of independent Axis instances and coordinates
// whole-system motion operations (enable/disable all, home all, emergency
// stop all). Each Axis stays completely independent - AxisManager never
// couples their motion profiles, it only fans commands out to each.
//
// Axes are registered up front (before begin()) via the two-axis
// convenience constructor or addAxis(). Adding a brand-new axis type
// (e.g. a Slider) therefore needs only: a new AxisId (+ its string in
// AxisTypes.h), its pins in Config, and one addAxis() call in the
// composition root - no change to this class or the other core modules.
namespace AxisControl {

class AxisManager {
public:
    // Convenience constructor: registers Pan then Tilt, in that order.
    // Kept for backward compatibility (existing callers and tests).
    AxisManager(Motor::IStepperMotor &panMotor, Motor::IStepperMotor &tiltMotor, Core::IClock &clock);

    // General constructor: starts empty; call addAxis() for each axis.
    AxisManager() = default;

    // Registers an axis. Call before begin(). A duplicate AxisId is ignored
    // and the already-registered axis is returned instead.
    Axis &addAxis(AxisId id, Motor::IStepperMotor &motor, Core::IClock &clock);

    void begin();
    void update();

    // Named convenience accessors, preserved for existing callers/tests.
    Axis &pan() { return axis(AxisId::Pan); }
    Axis &tilt() { return axis(AxisId::Tilt); }
    const Axis &pan() const { return axis(AxisId::Pan); }
    const Axis &tilt() const { return axis(AxisId::Tilt); }

    // Looks up a registered axis. Precondition: at least one axis exists.
    // Returns the match, or the first axis as a defensive fallback if the id
    // was never registered (never a dangling reference). Use hasAxis() to
    // check first when the id might be absent.
    Axis &axis(AxisId id);
    const Axis &axis(AxisId id) const;
    bool hasAxis(AxisId id) const;

    // Read-only iteration over every registered axis, in registration order.
    // Lets the telemetry builder stay axis-count-agnostic.
    const std::vector<std::unique_ptr<Axis>> &axes() const { return axes_; }
    std::size_t axisCount() const { return axes_.size(); }

    void setEnabledAll(bool enabled);
    bool isAnyEnabled() const;
    void stopAllImmediate();
    void homeAll();

private:
    std::vector<std::unique_ptr<Axis>> axes_;

    Axis *find(AxisId id) const;
};

} // namespace AxisControl
