#include "WebServer/WebServerManager.h"

#include <LittleFS.h>

namespace WebUI {

void WebServerManager::begin() {
    LittleFS.begin(/*formatOnFail=*/true);

    server_.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
    server_.onNotFound([](AsyncWebServerRequest *request) { request->send(404, "text/plain", "Not found"); });

    server_.begin();
}

} // namespace WebUI
