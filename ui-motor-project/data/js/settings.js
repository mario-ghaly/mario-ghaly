(() => {
    const el = (id) => document.getElementById(id);
    let formInitialized = false;

    function signalBars(rssi) {
        const level = rssi >= -55 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : 1;
        return `<span class="signal-bars s${level}"><i></i><i></i><i></i><i></i></span>`;
    }

    let lastScanJson = "";
    function renderScanList(results) {
        const list = el("wifiScanList");
        if (results.length === 0) {
            list.innerHTML = '<div class="wifi-scan-empty">No networks found</div>';
            return;
        }
        list.innerHTML = "";
        results
            .slice()
            .sort((a, b) => b.rssi - a.rssi)
            .forEach((net) => {
                const row = document.createElement("div");
                row.className = "wifi-scan-item";
                row.innerHTML = `${signalBars(net.rssi)}<span class="ssid"></span><span class="lock">${net.open ? "🔓" : "🔒"}</span>`;
                row.querySelector(".ssid").textContent = net.ssid;
                row.addEventListener("click", () => {
                    el("wifiSsid").value = net.ssid;
                    el("wifiPassword").focus();
                });
                list.appendChild(row);
            });
    }

    PanTiltSocket.onState((state) => {
        if (state.type !== "state") return;

        // WiFi status readouts always stay live.
        const modeLabels = { connected: "Connected (Station)", connecting: "Connecting…", ap: "Access Point (Setup)" };
        el("wifiMode").textContent = `${modeLabels[state.network.mode] || state.network.mode} - ${state.network.ssid || ""}`;
        el("wifiIp").textContent = state.network.ip || "-";

        // Scan results rarely change - avoid rebuilding the list DOM on
        // every ~100ms state broadcast.
        const scanJson = JSON.stringify(state.wifiScan || []);
        if (scanJson !== lastScanJson) {
            lastScanJson = scanJson;
            if (state.wifiScan && state.wifiScan.length > 0) {
                el("wifiScanList").style.display = "block";
                renderScanList(state.wifiScan);
            }
        }
        el("btnWifiScan").disabled = !!state.network.scanning;
        el("btnWifiScan").textContent = state.network.scanning ? "Scanning…" : "🔍 Scan for Networks";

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
            el("externalTriggerEnabled").checked = !!state.settings.externalTriggerEnabled;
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

    // Arm/disarm applies immediately - it's a safety toggle, not something
    // that should wait for "Apply Settings".
    el("externalTriggerEnabled").addEventListener("change", () => {
        const enabled = el("externalTriggerEnabled").checked;
        PanTiltSocket.send({ cmd: "settingsSet", externalTriggerEnabled: enabled });
        showToast(enabled ? "External trigger armed" : "External trigger disarmed");
    });

    el("btnTestTrigger").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "triggerTest" });
    });

    // common.js dispatches this whenever any trigger signal is detected
    // (real GPIO edge or Test Trigger), armed or not, so this indicator
    // works even before the user arms anything.
    document.addEventListener("externalTriggerSignal", (e) => {
        const now = new Date().toLocaleTimeString();
        if (e.detail.armed) {
            setBadge(el("triggerLastSignal"), `Detected at ${now} - started playback`, "ok");
        } else {
            setBadge(el("triggerLastSignal"), `Detected at ${now} - not armed`, "warn");
        }
    });

    el("btnWifiScan").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "wifiScan" });
    });

    el("ipMode").addEventListener("change", () => {
        el("staticIpFields").style.display = el("ipMode").value === "static" ? "block" : "none";
    });

    el("btnWifiConnect").addEventListener("click", () => {
        const ssid = el("wifiSsid").value.trim();
        if (!ssid) {
            showToast("Enter a network name first");
            return;
        }
        const useStaticIp = el("ipMode").value === "static";
        if (useStaticIp && !el("staticIp").value.trim()) {
            showToast("Enter a static IP first");
            return;
        }
        PanTiltSocket.send({
            cmd: "wifiConnect",
            ssid,
            password: el("wifiPassword").value,
            useStaticIp,
            staticIp: el("staticIp").value.trim(),
            gateway: el("staticGateway").value.trim(),
            subnet: el("staticSubnet").value.trim(),
        });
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
