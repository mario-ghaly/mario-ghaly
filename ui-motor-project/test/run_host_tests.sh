#!/usr/bin/env bash
# Compiles and runs the host-side unit tests for the pure-logic modules
# (Axis motion, Calibration, Storage). These do not touch Arduino/ESP32
# APIs at all - they exercise the real production .cpp files against
# FakeClock/FakeStepperMotor test doubles, so they build and run with a
# plain host g++ and don't need the PlatformIO/ESP32 toolchain.
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."
BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

status=0
for test_src in test/host/test_*.cpp; do
    name="$(basename "$test_src" .cpp)"
    sources=("$test_src")

    case "$name" in
        test_axis)
            sources+=(src/Axis/Axis.cpp)
            ;;
        test_axis_manager)
            sources+=(src/Axis/Axis.cpp src/Axis/AxisManager.cpp)
            ;;
        test_calibration)
            sources+=(src/Axis/Axis.cpp src/Axis/AxisManager.cpp src/Calibration/CalibrationManager.cpp)
            ;;
        test_storage)
            sources+=(src/Storage/StorageManager.cpp)
            ;;
    esac

    echo "=== $name ==="
    g++ -std=c++17 -Wall -Wextra -I . -I src -o "$BUILD_DIR/$name" "${sources[@]}"
    "$BUILD_DIR/$name" || status=1
    echo
done

exit $status
