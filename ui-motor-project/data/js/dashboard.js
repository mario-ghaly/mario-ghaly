(() => {
    const connBadge = document.getElementById("connBadge");
    const motorBadge = document.getElementById("motorBadge");
    const emergencyBadge = document.getElementById("emergencyBadge");

    const motionStatusBar = document.getElementById("motionStatusBar");
    const motionStatusValue = document.getElementById("motionStatusValue");
    const btnEnable = document.getElementById("btnEnable");
    const btnHome = document.getElementById("btnHome");
    const btnStop = document.getElementById("btnStop");
    const btnEnablePan = document.getElementById("btnEnablePan");
    const btnDisablePan = document.getElementById("btnDisablePan");
    const btnEnableTilt = document.getElementById("btnEnableTilt");
    const btnDisableTilt = document.getElementById("btnDisableTilt");

    const panCurrent = document.getElementById("panCurrent");
    const panTarget = document.getElementById("panTarget");
    const panCalibrated = document.getElementById("panCalibrated");
    const panDir = document.getElementById("panDir");
    const tiltCurrent = document.getElementById("tiltCurrent");
    const tiltTarget = document.getElementById("tiltTarget");
    const tiltCalibrated = document.getElementById("tiltCalibrated");
    const tiltDir = document.getElementById("tiltDir");

    PanTiltSocket.onConnectionChange((connected) => {
        if (connected) {
            setBadge(connBadge, "Connected", "ok");
        } else {
            setBadge(connBadge, "Disconnected", "danger");
            setBadge(motorBadge, "Unknown", "muted");
            // Lost the link to the device - stop showing a state we can no
            // longer vouch for.
            motionStatusBar.className = "status-bar";
            motionStatusValue.textContent = "Unknown";
            btnEnable.classList.remove("state-on");
            btnEnablePan.classList.remove("state-on");
            btnEnableTilt.classList.remove("state-on");
            btnHome.classList.remove("state-active");
            btnStop.classList.remove("state-active");
        }
    });

    const presetList = document.getElementById("presetList");
    const presetEmpty = document.getElementById("presetEmpty");

    function renderPresets(presets) {
        presetList.innerHTML = "";
        presetEmpty.style.display = presets.length === 0 ? "block" : "none";

        for (const preset of presets) {
            const row = document.createElement("div");
            row.className = "preset-row";

            const name = document.createElement("span");
            name.className = "preset-name";
            name.textContent = preset.name;

            const actions = document.createElement("div");
            actions.className = "btn-row";

            const moveBtn = document.createElement("button");
            moveBtn.className = "primary";
            moveBtn.textContent = "Move To";
            moveBtn.addEventListener("click", () => PanTiltSocket.send({ cmd: "presetMoveTo", id: preset.id }));

            const renameBtn = document.createElement("button");
            renameBtn.textContent = "Rename";
            renameBtn.addEventListener("click", () => {
                const newName = prompt("Rename preset", preset.name);
                if (newName && newName.trim()) {
                    PanTiltSocket.send({ cmd: "presetRename", id: preset.id, name: newName.trim() });
                }
            });

            const deleteBtn = document.createElement("button");
            deleteBtn.className = "danger";
            deleteBtn.textContent = "Delete";
            deleteBtn.addEventListener("click", () => {
                if (confirm(`Delete preset "${preset.name}"?`)) {
                    PanTiltSocket.send({ cmd: "presetDelete", id: preset.id });
                }
            });

            actions.append(moveBtn, renameBtn, deleteBtn);
            row.append(name, actions);
            presetList.appendChild(row);
        }
    }

    document.getElementById("btnSavePreset").addEventListener("click", () => {
        const nameInput = document.getElementById("presetName");
        const name = nameInput.value.trim() || "Preset";
        PanTiltSocket.send({ cmd: "presetSave", name });
        nameInput.value = "";
    });

    let lastPresetsJson = "";

    PanTiltSocket.onState((state) => {
        if (state.type === "ack") {
            showToast(state.message);
            return;
        }
        if (state.type !== "state") return;

        // Presets rarely change - avoid rebuilding the list DOM on every
        // ~100ms state broadcast.
        const presetsJson = JSON.stringify(state.presets || []);
        if (presetsJson !== lastPresetsJson) {
            lastPresetsJson = presetsJson;
            renderPresets(state.presets || []);
        }

        const { pan, tilt } = state.axes;
        renderRig("", pan, tilt);
        applyRigCardState("", state);
        panCurrent.textContent = pan.position;
        panTarget.textContent = pan.target;
        panCalibrated.textContent = pan.calibrated ? "Yes" : "No";
        panDir.textContent = directionArrow(pan.speed);
        tiltCurrent.textContent = tilt.position;
        tiltTarget.textContent = tilt.target;
        tiltCalibrated.textContent = tilt.calibrated ? "Yes" : "No";
        tiltDir.textContent = directionArrow(tilt.speed);

        const anyEnabled = pan.enabled || tilt.enabled;
        if (anyEnabled) {
            setBadge(motorBadge, pan.moving || tilt.moving ? "Moving" : "Enabled", pan.moving || tilt.moving ? "warn" : "ok");
        } else {
            setBadge(motorBadge, "Disabled", "muted");
        }

        if (state.safety.emergency) {
            setBadge(emergencyBadge, "STOPPED", "danger");
        } else {
            setBadge(emergencyBadge, "Clear", "ok");
        }

        // Motion Status bar: always visible, one line of truth for machine state.
        const status = motionStatusFor(state);
        motionStatusBar.className = "status-bar" + (status.cls ? " " + status.cls : "");
        motionStatusValue.textContent = status.label;

        // Buttons carry their own state too, so the operator reads it off
        // the control itself, not just the status line.
        btnEnable.classList.toggle("state-on", anyEnabled);
        btnEnablePan.classList.toggle("state-on", pan.enabled);
        btnEnableTilt.classList.toggle("state-on", tilt.enabled);
        btnHome.classList.toggle("state-active", pan.homing || tilt.homing);
        btnStop.classList.toggle("state-active", state.safety.emergency);
    });

    document.getElementById("btnEnable").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "enable" });
    });
    document.getElementById("btnDisable").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "disable" });
    });
    btnEnablePan.addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "enable", axis: "pan" });
    });
    btnDisablePan.addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "disable", axis: "pan" });
    });
    btnEnableTilt.addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "enable", axis: "tilt" });
    });
    btnDisableTilt.addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "disable", axis: "tilt" });
    });
    document.getElementById("btnHome").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "home" });
    });
    document.getElementById("btnStop").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "stop" });
        showToast("Emergency stop triggered");
    });

    document.getElementById("btnMoveTo").addEventListener("click", () => {
        const pan = parseInt(document.getElementById("moveToPan").value, 10);
        const tilt = parseInt(document.getElementById("moveToTilt").value, 10);
        PanTiltSocket.send({
            cmd: "moveTo",
            pan: Number.isFinite(pan) ? pan : 0,
            tilt: Number.isFinite(tilt) ? tilt : 0,
        });
    });

    // --- Joystick: sends jog commands at a fixed cadence while dragging so
    // the firmware's dead-man timeout never trips mid-motion, and an
    // immediate zero on release so it decelerates smoothly to a stop.
    let jogVector = { pan: 0, tilt: 0 };
    let jogActive = false;

    initJoystick(document.getElementById("joystickBase"), document.getElementById("joystickKnob"), (x, y) => {
        jogVector = { pan: x, tilt: y };
        jogActive = x !== 0 || y !== 0;
        if (!jogActive) {
            PanTiltSocket.send({ cmd: "jog", pan: 0, tilt: 0 });
        }
    });

    setInterval(() => {
        if (jogActive) {
            PanTiltSocket.send({ cmd: "jog", pan: jogVector.pan, tilt: jogVector.tilt });
        }
    }, 80);
})();
