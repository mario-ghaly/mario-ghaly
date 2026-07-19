// Shared WebSocket client. Single connection reused by every page; the
// realtime state stream and command sending both go through here so the
// UI never falls back to HTTP polling.
const PanTiltSocket = (() => {
    let socket = null;
    let reconnectTimer = null;
    const listeners = new Set();
    const connectionListeners = new Set();

    function connect() {
        const proto = location.protocol === "https:" ? "wss" : "ws";
        socket = new WebSocket(`${proto}://${location.host}/ws`);

        socket.addEventListener("open", () => {
            connectionListeners.forEach((fn) => fn(true));
        });

        socket.addEventListener("close", () => {
            connectionListeners.forEach((fn) => fn(false));
            reconnectTimer = setTimeout(connect, 1000);
        });

        socket.addEventListener("error", () => socket.close());

        socket.addEventListener("message", (event) => {
            let data;
            try {
                data = JSON.parse(event.data);
            } catch (err) {
                return;
            }
            listeners.forEach((fn) => fn(data));
        });
    }

    function send(command) {
        if (socket && socket.readyState === WebSocket.OPEN) {
            socket.send(JSON.stringify(command));
        }
    }

    function onState(fn) {
        listeners.add(fn);
        return () => listeners.delete(fn);
    }

    function onConnectionChange(fn) {
        connectionListeners.add(fn);
        return () => connectionListeners.delete(fn);
    }

    connect();

    return { send, onState, onConnectionChange };
})();
