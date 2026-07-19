#pragma once

// Default runtime values used the very first time the device boots (before
// any Settings/Calibration have been saved to flash) and general system-wide
// constants. Keeping these in one place avoids magic numbers scattered
// through the motion, storage and network modules.

namespace Config {

// --- Motion -----------------------------------------------------------
inline constexpr float kDefaultMaxSpeedStepsPerSec = 800.0f;
inline constexpr float kDefaultAccelerationStepsPerSec2 = 1500.0f;
inline constexpr long kDefaultSoftLimitRangeSteps = 100000; // generous, pre-calibration range
inline constexpr uint8_t kDefaultMicrostepMode = 4; // 1/16 microstepping, see Motor::MicrostepMode
inline constexpr float kMinSpeedStepsPerSec = 2.0f; // below this, treat the axis as stopped
inline constexpr long kJogLookaheadSteps = 100000; // "infinite" target used while jogging
inline constexpr float kJogDeadZone = 0.03f; // normalized joystick magnitude below which jog is a release

// --- Networking ---------------------------------------------------------
inline constexpr const char *kDefaultDeviceName = "PanTilt-Head";
inline constexpr const char *kApSsidPrefix = "PanTilt-Setup-";
inline constexpr const char *kApPassword = "pantilt123"; // WPA2 min length 8
inline constexpr uint32_t kStaConnectTimeoutMs = 15000;
inline constexpr uint32_t kApIp0 = 192, kApIp1 = 168, kApIp2 = 4, kApIp3 = 1;

// --- WebSocket ------------------------------------------------------------
inline constexpr uint32_t kStateBroadcastIntervalMs = 100; // 10 Hz telemetry
inline constexpr uint32_t kJogCommandTimeoutMs = 400; // joystick "dead man" timeout

// --- Storage --------------------------------------------------------------
inline constexpr uint8_t kMaxPresets = 20;
inline constexpr const char *kNamespaceSettings = "uim-settings";
inline constexpr const char *kNamespaceCalibration = "uim-calib";
inline constexpr const char *kNamespaceWiFi = "uim-wifi";
inline constexpr const char *kNamespacePresets = "uim-presets";

} // namespace Config
