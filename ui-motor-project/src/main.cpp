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
#include "Storage/WiFiCredentialsStore.h"
#include "WebServer/WebServerManager.h"
#include "WebServer/WebSocketManager.h"

// Phase 5 bring-up: adds the manual Calibration workflow on top of the Web
// UI/WebSocket protocol, motor/axis control and WiFi. Storage/Presets/
// Settings persistence and Factory Reset (Phase 6) are added next; this
// will become Core::Application once every subsystem exists.

Core::ArduinoClock clock;
Motor::StepperMotor panMotor(Config::kPanMotorPins, Config::kMicrostepPins);
Motor::StepperMotor tiltMotor(Config::kTiltMotorPins, Config::kMicrostepPins);
AxisControl::AxisManager axisManager(panMotor, tiltMotor, clock);

Storage::WiFiCredentialsStore wifiCredentials;
Network::NetworkManager networkManager(wifiCredentials);

Safety::SafetyManager safetyManager(axisManager);
Calibration::CalibrationManager calibrationManager(axisManager);

WebUI::WebServerManager webServerManager;
WebUI::WebSocketManager webSocketManager;
Core::CommandRouter commandRouter(axisManager, networkManager, safetyManager, calibrationManager);

uint32_t lastBroadcastMs = 0;

void setup() {
    Serial.begin(115200);

    panMotor.begin();
    tiltMotor.begin();
    axisManager.begin();

    networkManager.begin(Config::kDefaultDeviceName);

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
    if (now - lastBroadcastMs >= Config::kStateBroadcastIntervalMs) {
        lastBroadcastMs = now;
        if (webSocketManager.hasClients()) {
            webSocketManager.broadcast(commandRouter.buildStateJson());
        }
    }
}
