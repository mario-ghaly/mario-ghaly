#include <Arduino.h>

#include "Axis/AxisManager.h"
#include "Calibration/CalibrationManager.h"
#include "Config/Defaults.h"
#include "Config/Pins.h"
#include "Core/ArduinoClock.h"
#include "Core/CommandRouter.h"
#include "Motor/StepperMotor.h"
#include "Network/NetworkManager.h"
#include "Safety/SafetyManager.h"
#include "Storage/StorageManager.h"
#include "Storage/WiFiCredentialsStore.h"
#include "WebServer/WebServerManager.h"
#include "WebServer/WebSocketManager.h"

// Phase 6 bring-up: all subsystems now exist and are wired together -
// Storage (Settings/Calibration/Presets, on top of the WiFi credentials
// store from Phase 3) plus Factory Reset. Settings and calibration saved
// in a previous session are restored on boot before WiFi/WebSocket come up.

Core::ArduinoClock clock;
Motor::StepperMotor panMotor(Config::kPanMotorPins, Config::kMicrostepPins);
Motor::StepperMotor tiltMotor(Config::kTiltMotorPins, Config::kMicrostepPins);
AxisControl::AxisManager axisManager(panMotor, tiltMotor, clock);

Storage::WiFiCredentialsStore wifiCredentials;
Network::NetworkManager networkManager(wifiCredentials);

Storage::StorageManager storageManager;
Safety::SafetyManager safetyManager(axisManager, storageManager, networkManager);
Calibration::CalibrationManager calibrationManager(axisManager);

WebUI::WebServerManager webServerManager;
WebUI::WebSocketManager webSocketManager;
Core::CommandRouter commandRouter(axisManager, networkManager, safetyManager, calibrationManager, storageManager);

uint32_t lastBroadcastMs = 0;

// External hardware trigger input (Config::kExternalTriggerPin) - see the
// safety note in Config/Pins.h before wiring anything to this pin.
bool lastTriggerPinState = LOW;
uint32_t lastTriggerFireMs = 0;
constexpr uint32_t kTriggerDebounceMs = 300;

// Blinks the onboard LED on every detected trigger edge, armed or not, so
// wiring can be verified (a physical, no-laptop-needed confirmation) before
// arming it to actually move anything.
uint32_t ledOffAtMs = 0;
constexpr uint32_t kTriggerLedMs = 200;

// Debounced press detector for the active-low front-panel buttons: they idle
// HIGH on the internal pull-up, so a press is a HIGH->LOW edge.
struct PanelButton {
    uint8_t pin;
    int lastState = HIGH;
    uint32_t lastPressMs = 0;

    bool pressed(uint32_t now) {
        const int state = digitalRead(pin);
        const bool isPress = state == LOW && lastState == HIGH && (now - lastPressMs) > kTriggerDebounceMs;
        if (isPress) lastPressMs = now;
        lastState = state;
        return isPress;
    }
};

PanelButton playButton{Config::kButtonPlayPin};
PanelButton stopButton{Config::kButtonStopPin};

// Emits the same {"type":"trigger"} broadcast for both the external trigger
// input and the panel Play button, so connected browsers can't tell them
// apart. The LED blinks either way, which is what makes it possible to
// verify wiring before arming anything.
//
// "armed" differs by source on purpose: the arm switch exists to stop a
// floating or noisy external wire from starting the rig, which simply
// doesn't apply to a button physically mounted on the panel - so a panel
// press is always authorised.
void fireTriggerSignal(uint32_t now, bool armed) {
    digitalWrite(Config::kStatusLedPin, HIGH);
    ledOffAtMs = now + kTriggerLedMs;
    webSocketManager.broadcast(String("{\"type\":\"trigger\",\"armed\":") + (armed ? "true" : "false") + "}");
}

Storage::MotionSettings restoreSavedState() {
    const Storage::MotionSettings settings = storageManager.loadSettings();
    axisManager.pan().setMaxSpeed(settings.maxSpeedPan);
    axisManager.tilt().setMaxSpeed(settings.maxSpeedTilt);
    axisManager.pan().setAcceleration(settings.accelPan);
    axisManager.tilt().setAcceleration(settings.accelTilt);
    axisManager.pan().setInvertDirection(settings.invertPan);
    axisManager.tilt().setInvertDirection(settings.invertTilt);
    const auto microstepMode = static_cast<Motor::MicrostepMode>(settings.microstep);
    axisManager.pan().setMicrostepMode(microstepMode);
    axisManager.tilt().setMicrostepMode(microstepMode);

    // NOTE: a saved calibration is only physically valid if the mechanism
    // is powered back on in the same position it was in when calibration
    // was last saved - there is no absolute encoder to verify this. See
    // the About page for the full explanation shown to the user.
    for (const AxisControl::AxisId id : {AxisControl::AxisId::Pan, AxisControl::AxisId::Tilt}) {
        const Storage::AxisCalibrationData cal = storageManager.loadCalibration(id);
        axisManager.axis(id).applyStoredCalibration(cal.minSteps, cal.maxSteps, cal.calibrated);
    }

    commandRouter.setExternalTriggerEnabled(settings.externalTriggerEnabled);

    return settings;
}

void setup() {
    Serial.begin(115200);

    panMotor.begin();
    tiltMotor.begin();
    axisManager.begin();
    // Pulled down so an unwired trigger pin reads a clean LOW and can't fire
    // on floating-pin noise - the external circuit only has to drive it HIGH.
    pinMode(Config::kExternalTriggerPin, INPUT_PULLDOWN);
    pinMode(Config::kStatusLedPin, OUTPUT);
    pinMode(Config::kButtonPlayPin, INPUT_PULLUP);
    pinMode(Config::kButtonStopPin, INPUT_PULLUP);

    const Storage::MotionSettings settings = restoreSavedState();
    networkManager.begin(settings.deviceName);

    webSocketManager.begin(webServerManager.server());
    webSocketManager.onMessage([](String message) {
        const String ack = commandRouter.handleCommand(message);
        if (ack.length() > 0) {
            webSocketManager.broadcast(ack);
        }
    });
    webServerManager.begin();
}

void loop() {
    axisManager.update();
    networkManager.update();
    webSocketManager.update();

    const uint32_t now = millis();

    // External trigger input: a rising edge always blinks the onboard LED
    // and tells connected browsers a signal was detected (so wiring can be
    // verified with no risk of movement), and - only while armed via the
    // Settings page - also starts Timeline playback in any connected
    // browser tab (see data/js/timeline.js), same as pressing Play.
    // Disarmed by default so a device with nothing wired to the pin can't
    // be started by noise.
    const bool triggerPinState = digitalRead(Config::kExternalTriggerPin);
    if (triggerPinState == HIGH && lastTriggerPinState == LOW && (now - lastTriggerFireMs) > kTriggerDebounceMs) {
        lastTriggerFireMs = now;
        fireTriggerSignal(now, commandRouter.externalTriggerEnabled());
    }
    lastTriggerPinState = triggerPinState;

    // Panel buttons. Stop goes straight to the same latch the web UI's Stop
    // uses; Play raises the same trigger signal as the input above.
    if (stopButton.pressed(now)) {
        safetyManager.triggerEmergencyStop();
    }
    if (playButton.pressed(now)) {
        fireTriggerSignal(now, /*armed=*/true);
    }

    if (ledOffAtMs != 0 && static_cast<int32_t>(now - ledOffAtMs) >= 0) {
        digitalWrite(Config::kStatusLedPin, LOW);
        ledOffAtMs = 0;
    }

    if (now - lastBroadcastMs >= Config::kStateBroadcastIntervalMs) {
        lastBroadcastMs = now;
        if (webSocketManager.hasClients()) {
            webSocketManager.broadcast(commandRouter.buildStateJson());
        }
    }
}
