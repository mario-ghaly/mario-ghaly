#pragma once

#include <cstdint>

#include "Axis/AxisTypes.h"
#include "Core/Clock.h"
#include "Motor/IStepperMotor.h"

// One independent motion axis (Pan or Tilt).
//
// Axis owns the full trapezoidal (accel-limited) motion profile: it turns a
// target position, a max speed and an acceleration into individually timed
// STEP pulses sent to its motor, with no blocking delay() anywhere. update()
// must be called as often as possible (every main-loop iteration) - it is
// cheap and self-paced against the injected clock.
//
// NOTE on position after power loss: the system has no limit switches or
// absolute encoders (by design for Version 1.0). currentPositionSteps
// always starts at 0 on boot. A calibration saved in a previous session is
// only physically correct if the mechanism is powered back on in the same
// physical position it was in when calibration was saved - otherwise the
// user should recalibrate. This is documented for the user in the Web UI.
namespace AxisControl {

class Axis {
public:
    Axis(AxisId id, Motor::IStepperMotor &motor, Core::IClock &clock);

    // Configures the motor driver GPIO. Call once during startup.
    void begin();

    // Advances the motion profile and emits at most one STEP pulse. Call
    // every loop iteration.
    void update();

    // --- Configuration (Settings page) -------------------------------
    void setMaxSpeed(float stepsPerSec);
    float maxSpeed() const { return maxSpeedStepsPerSec_; }

    void setAcceleration(float stepsPerSec2);
    float acceleration() const { return accelerationStepsPerSec2_; }

    void setInvertDirection(bool invert);
    bool invertDirection() const { return motor_.invertDirection(); }

    void setMicrostepMode(Motor::MicrostepMode mode) { motor_.setMicrostepMode(mode); }
    Motor::MicrostepMode microstepMode() const { return motor_.microstepMode(); }

    // --- Enable / disable driver ---------------------------------------
    void setEnabled(bool enabled);
    bool isEnabled() const { return motor_.isEnabled(); }

    // --- Motion commands -------------------------------------------------
    // Absolute move, clamped to the calibrated soft limits if calibrated.
    void setTargetPosition(long steps);

    // Continuous velocity-mode motion for the joystick. normalizedVelocity
    // is in [-1, 1]; magnitudes below the dead zone are treated as a
    // release. Must be called repeatedly while the joystick is held - a
    // dead-man timeout (Config::kJogCommandTimeoutMs) automatically stops
    // the axis if no jog() call arrives, so a dropped WebSocket can't leave
    // a motor running.
    void jog(float normalizedVelocity);

    // Emergency/hard stop: zeroes speed and target immediately, no ramp.
    void stopImmediate();

    // Moves to the calibrated home position (midpoint of min/max). Returns
    // false if the axis has not been calibrated yet.
    bool home();

    bool isMoving() const;

    // --- Calibration workflow (see Calibration::CalibrationManager) ----
    void beginCalibration();
    void setCalibrationMinHere();
    void setCalibrationMaxHere();
    bool saveCalibration(); // false if min/max were not both set, or degenerate
    void cancelCalibration();
    void clearCalibration();
    bool isCalibrated() const { return calibrated_; }

    // Restores a previously saved calibration (called by StorageManager on boot).
    void applyStoredCalibration(long minSteps, long maxSteps, bool calibrated);

    AxisStatus status() const;
    AxisId id() const { return id_; }

private:
    AxisId id_;
    Motor::IStepperMotor &motor_;
    Core::IClock &clock_;

    float maxSpeedStepsPerSec_;
    float accelerationStepsPerSec2_;

    long currentPositionSteps_ = 0;
    long targetPositionSteps_ = 0;
    float currentSpeedStepsPerSec_ = 0.0f;

    uint32_t lastUpdateUs_ = 0;
    uint32_t nextStepDueUs_ = 0;

    bool jogActive_ = false;
    float jogVelocity_ = 0.0f;
    uint32_t lastJogCommandMs_ = 0;
    bool homing_ = false; // set by home(), cleared by any other motion command

    bool calibrated_ = false;
    bool calibrating_ = false;
    bool calibrationMinSet_ = false;
    bool calibrationMaxSet_ = false;
    long pendingMinSteps_ = 0;
    long pendingMaxSteps_ = 0;

    long minLimitSteps_;
    long maxLimitSteps_;
    long homePositionSteps_ = 0;

    long clampToLimits(long steps) const;
};

} // namespace AxisControl
