(() => {
    const connBadge = document.getElementById("connBadge");
    const motorBadge = document.getElementById("motorBadge");
    const emergencyBadge = document.getElementById("emergencyBadge");

    const panCurrent = document.getElementById("panCurrent");
    const panTarget = document.getElementById("panTarget");
    const panCalibrated = document.getElementById("panCalibrated");
    const tiltCurrent = document.getElementById("tiltCurrent");
    const tiltTarget = document.getElementById("tiltTarget");
    const tiltCalibrated = document.getElementById("tiltCalibrated");

    PanTiltSocket.onConnectionChange((connected) => {
        if (connected) {
            setBadge(connBadge, "Connected", "ok");
        } else {
            setBadge(connBadge, "Disconnected", "danger");
            setBadge(motorBadge, "Unknown", "muted");
        }
    });

    PanTiltSocket.onState((state) => {
        if (state.type !== "state") return;

        const { pan, tilt } = state.axes;
        panCurrent.textContent = pan.position;
        panTarget.textContent = pan.target;
        panCalibrated.textContent = pan.calibrated ? "Yes" : "No";
        tiltCurrent.textContent = tilt.position;
        tiltTarget.textContent = tilt.target;
        tiltCalibrated.textContent = tilt.calibrated ? "Yes" : "No";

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
    });

    document.getElementById("btnEnable").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "enable" });
    });
    document.getElementById("btnDisable").addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "disable" });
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
