#include "Axis/Axis.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "Config/Defaults.h"

namespace AxisControl {

namespace {
constexpr float kMicrosecondsPerSecond = 1000000.0f;
}

Axis::Axis(AxisId id, Motor::IStepperMotor &motor, Core::IClock &clock)
    : id_(id),
      motor_(motor),
      clock_(clock),
      maxSpeedStepsPerSec_(Config::kDefaultMaxSpeedStepsPerSec),
      accelerationStepsPerSec2_(Config::kDefaultAccelerationStepsPerSec2),
      minLimitSteps_(-Config::kDefaultSoftLimitRangeSteps),
      maxLimitSteps_(Config::kDefaultSoftLimitRangeSteps) {}

void Axis::begin() {
    lastUpdateUs_ = clock_.micros();
    nextStepDueUs_ = lastUpdateUs_;
}

void Axis::setMaxSpeed(float stepsPerSec) {
    maxSpeedStepsPerSec_ = std::max(Config::kMinSpeedStepsPerSec, stepsPerSec);
}

void Axis::setAcceleration(float stepsPerSec2) {
    accelerationStepsPerSec2_ = std::max(1.0f, stepsPerSec2);
}

void Axis::setInvertDirection(bool invert) { motor_.setInvertDirection(invert); }

void Axis::setEnabled(bool enabled) {
    motor_.setEnabled(enabled);
    if (!enabled) {
        // A disabled driver can't be trusted to hold or reach a position.
        currentSpeedStepsPerSec_ = 0.0f;
        targetPositionSteps_ = currentPositionSteps_;
        jogActive_ = false;
        homing_ = false;
    }
}

long Axis::clampToLimits(long steps) const {
    if (!calibrated_) return steps;
    return std::min(maxLimitSteps_, std::max(minLimitSteps_, steps));
}

void Axis::setTargetPosition(long steps) {
    jogActive_ = false;
    homing_ = false;
    targetPositionSteps_ = clampToLimits(steps);
}

void Axis::jog(float normalizedVelocity) {
    normalizedVelocity = std::min(1.0f, std::max(-1.0f, normalizedVelocity));
    lastJogCommandMs_ = clock_.millis();
    homing_ = false;

    if (std::fabs(normalizedVelocity) <= Config::kJogDeadZone) {
        jogActive_ = false;
        targetPositionSteps_ = currentPositionSteps_;
        return;
    }

    jogVelocity_ = normalizedVelocity;
    jogActive_ = true;
}

void Axis::stopImmediate() {
    jogActive_ = false;
    homing_ = false;
    currentSpeedStepsPerSec_ = 0.0f;
    targetPositionSteps_ = currentPositionSteps_;
}

bool Axis::home() {
    if (!calibrated_) return false;
    setTargetPosition(homePositionSteps_);
    homing_ = true; // setTargetPosition() just cleared this - this move IS a home
    return true;
}

bool Axis::isMoving() const {
    return jogActive_ || std::fabs(currentSpeedStepsPerSec_) >= Config::kMinSpeedStepsPerSec ||
           targetPositionSteps_ != currentPositionSteps_;
}

void Axis::beginCalibration() {
    calibrating_ = true;
    calibrationMinSet_ = false;
    calibrationMaxSet_ = false;
}

void Axis::setCalibrationMinHere() {
    pendingMinSteps_ = currentPositionSteps_;
    calibrationMinSet_ = true;
}

void Axis::setCalibrationMaxHere() {
    pendingMaxSteps_ = currentPositionSteps_;
    calibrationMaxSet_ = true;
}

bool Axis::saveCalibration() {
    if (!calibrationMinSet_ || !calibrationMaxSet_) return false;
    const long lo = std::min(pendingMinSteps_, pendingMaxSteps_);
    const long hi = std::max(pendingMinSteps_, pendingMaxSteps_);
    if (lo == hi) return false; // degenerate range, user didn't actually move the axis

    minLimitSteps_ = lo;
    maxLimitSteps_ = hi;
    homePositionSteps_ = (lo + hi) / 2;
    calibrated_ = true;
    calibrating_ = false;
    targetPositionSteps_ = clampToLimits(targetPositionSteps_);
    return true;
}

void Axis::cancelCalibration() {
    calibrating_ = false;
    calibrationMinSet_ = false;
    calibrationMaxSet_ = false;
}

void Axis::clearCalibration() {
    calibrated_ = false;
    calibrating_ = false;
    calibrationMinSet_ = false;
    calibrationMaxSet_ = false;
    minLimitSteps_ = -Config::kDefaultSoftLimitRangeSteps;
    maxLimitSteps_ = Config::kDefaultSoftLimitRangeSteps;
    homePositionSteps_ = 0;
}

void Axis::applyStoredCalibration(long minSteps, long maxSteps, bool calibrated) {
    minLimitSteps_ = minSteps;
    maxLimitSteps_ = maxSteps;
    homePositionSteps_ = (minSteps + maxSteps) / 2;
    calibrated_ = calibrated;
}

void Axis::update() {
    const uint32_t nowUs = clock_.micros();
    const uint32_t nowMs = clock_.millis();

    // Dead-man switch: a stalled/dropped joystick stream stops the axis.
    if (jogActive_ && (nowMs - lastJogCommandMs_) > Config::kJogCommandTimeoutMs) {
        jogActive_ = false;
        targetPositionSteps_ = currentPositionSteps_;
    }

    if (!motor_.isEnabled()) {
        currentSpeedStepsPerSec_ = 0.0f;
        lastUpdateUs_ = nowUs;
        return;
    }

    float effectiveMaxSpeed = maxSpeedStepsPerSec_;
    if (jogActive_) {
        const float direction = jogVelocity_ > 0.0f ? 1.0f : -1.0f;
        long lookahead = currentPositionSteps_ +
                          static_cast<long>(direction * static_cast<float>(Config::kJogLookaheadSteps));
        targetPositionSteps_ = clampToLimits(lookahead);
        effectiveMaxSpeed = maxSpeedStepsPerSec_ * std::fabs(jogVelocity_);
    }

    // --- Integrate the speed profile -------------------------------
    const float dtSec = static_cast<float>(nowUs - lastUpdateUs_) / kMicrosecondsPerSecond;
    lastUpdateUs_ = nowUs;
    if (dtSec > 0.0f) {
        const long distanceToGo = targetPositionSteps_ - currentPositionSteps_;
        const float desiredSign = distanceToGo > 0 ? 1.0f : (distanceToGo < 0 ? -1.0f : 0.0f);
        const float speedMag = std::fabs(currentSpeedStepsPerSec_);
        const float decelDistance = (speedMag * speedMag) / (2.0f * accelerationStepsPerSec2_);

        float targetSpeed;
        if (desiredSign == 0.0f) {
            targetSpeed = 0.0f;
        } else if (static_cast<float>(std::labs(distanceToGo)) <= decelDistance) {
            targetSpeed = 0.0f; // begin braking so we land on target
        } else {
            targetSpeed = desiredSign * effectiveMaxSpeed;
        }

        const float maxDelta = accelerationStepsPerSec2_ * dtSec;
        if (currentSpeedStepsPerSec_ < targetSpeed) {
            currentSpeedStepsPerSec_ = std::min(currentSpeedStepsPerSec_ + maxDelta, targetSpeed);
        } else if (currentSpeedStepsPerSec_ > targetSpeed) {
            currentSpeedStepsPerSec_ = std::max(currentSpeedStepsPerSec_ - maxDelta, targetSpeed);
        }

        if (distanceToGo == 0 && std::fabs(currentSpeedStepsPerSec_) < Config::kMinSpeedStepsPerSec) {
            currentSpeedStepsPerSec_ = 0.0f;
        }
    }

    // --- Emit a step if one is due -----------------------------------
    if (std::fabs(currentSpeedStepsPerSec_) < Config::kMinSpeedStepsPerSec) {
        return;
    }

    if (static_cast<int32_t>(nowUs - nextStepDueUs_) >= 0) {
        const bool forward = currentSpeedStepsPerSec_ > 0.0f;

        if (calibrated_) {
            if (forward && currentPositionSteps_ >= maxLimitSteps_) {
                currentSpeedStepsPerSec_ = 0.0f;
                return;
            }
            if (!forward && currentPositionSteps_ <= minLimitSteps_) {
                currentSpeedStepsPerSec_ = 0.0f;
                return;
            }
        }

        motor_.setDirection(forward);
        motor_.step();
        currentPositionSteps_ += forward ? 1 : -1;

        // Land exactly on target: stop the instant we arrive rather than
        // relying on the speed ramp to decay below the minimum threshold,
        // which - because the decel-distance estimate is derived from a
        // continuously changing speed - can otherwise let the axis coast
        // one or two steps past the target and have to correct back.
        if (!jogActive_ && currentPositionSteps_ == targetPositionSteps_) {
            currentSpeedStepsPerSec_ = 0.0f;
            return;
        }

        const uint32_t intervalUs =
            static_cast<uint32_t>(kMicrosecondsPerSecond / std::fabs(currentSpeedStepsPerSec_));
        nextStepDueUs_ += intervalUs;

        // If update() wasn't called for a while, don't try to "catch up"
        // with a burst of steps - just resume pacing from now.
        if (static_cast<int32_t>(nowUs - nextStepDueUs_) > 0) {
            nextStepDueUs_ = nowUs + intervalUs;
        }
    }
}

AxisStatus Axis::status() const {
    AxisStatus s;
    s.id = id_;
    s.currentPositionSteps = currentPositionSteps_;
    s.targetPositionSteps = targetPositionSteps_;
    s.currentSpeedStepsPerSec = currentSpeedStepsPerSec_;
    s.enabled = motor_.isEnabled();
    s.moving = isMoving();
    s.homing = homing_ && isMoving();
    s.jogging = jogActive_;
    s.calibrated = calibrated_;
    s.calibrating = calibrating_;
    s.calibrationMinSet = calibrationMinSet_;
    s.calibrationMaxSet = calibrationMaxSet_;
    s.minLimitSteps = minLimitSteps_;
    s.maxLimitSteps = maxLimitSteps_;
    s.homePositionSteps = homePositionSteps_;
    s.atMinLimit = calibrated_ && currentPositionSteps_ <= minLimitSteps_;
    s.atMaxLimit = calibrated_ && currentPositionSteps_ >= maxLimitSteps_;
    return s;
}

} // namespace AxisControl
