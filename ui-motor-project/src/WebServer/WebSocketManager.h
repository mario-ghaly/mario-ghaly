#pragma once

#include <ESPAsyncWebServer.h>
#include <functional>

// Thin wrapper around AsyncWebSocket providing the project's realtime,
// no-HTTP-polling transport. WebSocketManager knows nothing about motors,
// axes or storage - it only moves text frames. Core::CommandRouter is the
// layer that understands what those frames mean.
namespace WebUI {

class WebSocketManager {
public:
    using MessageHandler = std::function<void(String)>;

    // Attaches the "/ws" handler to the given server. Call before
    // WebServerManager::begin() starts the server.
    void begin(AsyncWebServer &server);

    // Invoked with the raw JSON text of every complete client message.
    void onMessage(MessageHandler handler) { messageHandler_ = std::move(handler); }

    // Sends a text frame to every connected client (used for periodic state
    // broadcasts and immediate post-command updates).
    void broadcast(const String &payload);

    bool hasClients() const { return ws_.count() > 0; }

    // Frees resources for clients that disconnected uncleanly. Call every
    // loop iteration (cheap no-op when there's nothing to clean up).
    void update();

private:
    AsyncWebSocket ws_{"/ws"};
    MessageHandler messageHandler_;

    void handleEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg,
                      uint8_t *data, size_t len);
};

} // namespace WebUI
