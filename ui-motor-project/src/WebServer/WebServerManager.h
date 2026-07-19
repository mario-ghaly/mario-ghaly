#pragma once

#include <ESPAsyncWebServer.h>

// Serves the Web UI (Dashboard/Calibration/Settings/About - static
// HTML/CSS/JS) from LittleFS. All *data* communication is over
// WebSocketManager; this class only ever serves static files, so the UI
// never falls back to HTTP polling.
namespace WebUI {

class WebServerManager {
public:
    // Mounts LittleFS and starts serving static files. Call once from setup(),
    // after WebSocketManager::begin() has attached its handler to the same server.
    void begin();

    AsyncWebServer &server() { return server_; }

private:
    AsyncWebServer server_{80};
};

} // namespace WebUI
