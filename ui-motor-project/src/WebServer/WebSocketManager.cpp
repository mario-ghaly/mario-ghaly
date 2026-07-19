#include "WebServer/WebSocketManager.h"

namespace WebUI {

void WebSocketManager::begin(AsyncWebServer &server) {
    ws_.onEvent([this](AsyncWebSocket *server_, AsyncWebSocketClient *client, AwsEventType type, void *arg,
                        uint8_t *data, size_t len) { handleEvent(server_, client, type, arg, data, len); });
    server.addHandler(&ws_);
}

void WebSocketManager::broadcast(const String &payload) { ws_.textAll(payload); }

void WebSocketManager::update() { ws_.cleanupClients(); }

void WebSocketManager::handleEvent(AsyncWebSocket * /*server*/, AsyncWebSocketClient * /*client*/, AwsEventType type,
                                    void *arg, uint8_t *data, size_t len) {
    if (type != WS_EVT_DATA) return;

    auto *info = static_cast<AwsFrameInfo *>(arg);
    // Commands are small single-frame JSON objects; anything fragmented or
    // spanning multiple frames is outside the protocol and is dropped.
    if (!(info->final && info->index == 0 && info->len == len) || info->opcode != WS_TEXT) {
        return;
    }

    if (messageHandler_) {
        messageHandler_(String(reinterpret_cast<char *>(data), len));
    }
}

} // namespace WebUI
