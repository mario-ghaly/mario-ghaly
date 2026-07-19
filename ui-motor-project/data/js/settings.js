(() => {
    const el = (id) => document.getElementById(id);
    let formInitialized = false;

    PanTiltSocket.onState((state) => {
        if (state.type !== "state") return;

        // WiFi status readouts always stay live.
        const modeLabels = { connected: "Connected (Station)", connecting: "Connecting…", ap: "Access Point (Setup)" };
        el("wifiMode").textContent = `${modeLabels[state.network.mode] || state.network.mode} - ${state.network.ssid || ""}`;
        el("wifiIp").textContent = state.network.ip || "-";

        // Only pre-fill the settings form once, so the broadcast every
        // ~100ms doesn't overwrite values the user is currently editing.
        if (!formInitialized && state.settings) {
            el("maxSpeedPan").value = state.settings.maxSpeedPan;
            el("maxSpeedTilt").value = state.settings.maxSpeedTilt;
            el("accelPan").value = state.settings.accelPan;
            el("accelTilt").value = state.settings.accelTilt;
            el("microstep").value = state.settings.microstep;
            el("invertPan").checked = !!state.settings.invertPan;
            el("invertTilt").checked = !!state.settings.invertTilt;
            el("deviceName").value = state.settings.deviceName || "";
            formInitialized = true;
        }
    });

    el("btnSaveSettings").addEventListener("click", () => {
        PanTiltSocket.send({
            cmd: "settingsSet",
            maxSpeedPan: parseFloat(el("maxSpeedPan").value),
            maxSpeedTilt: parseFloat(el("maxSpeedTilt").value),
            accelPan: parseFloat(el("accelPan").value),
            accelTilt: parseFloat(el("accelTilt").value),
            microstep: parseInt(el("microstep").value, 10),
            invertPan: el("invertPan").checked,
            invertTilt: el("invertTilt").checked,
            deviceName: el("deviceName").value,
        });
        showToast("Settings applied");
    });

    el("btnWifiConnect").addEventListener("click", () => {
        const ssid = el("wifiSsid").value.trim();
        if (!ssid) {
            showToast("Enter a network name first");
            return;
        }
        PanTiltSocket.send({ cmd: "wifiConnect", ssid, password: el("wifiPassword").value });
        showToast("Connecting to " + ssid + "…");
    });

    el("btnFactoryReset").addEventListener("click", () => {
        if (!confirm("This erases all calibration, presets, settings and WiFi credentials, and restarts the device. Continue?")) {
            return;
        }
        PanTiltSocket.send({ cmd: "factoryReset" });
        showToast("Factory reset - device is restarting…");
    });
})();
