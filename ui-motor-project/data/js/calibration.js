(() => {
    const cards = {
        pan: document.querySelector('.card[data-axis="pan"]'),
        tilt: document.querySelector('.card[data-axis="tilt"]'),
    };

    function fieldsFor(axis) {
        const card = cards[axis];
        return {
            curPos: card.querySelector(".curPos"),
            dirArrow: card.querySelector(".dirArrow"),
            calBadge: card.querySelector(".calBadge"),
            minVal: card.querySelector(".minVal"),
            maxVal: card.querySelector(".maxVal"),
            atZeroBadge: card.querySelector(".atZeroBadge"),
            gauge: card.querySelector(".limit-gauge"),
            gaugeRange: card.querySelector(".limit-gauge-range"),
            gaugeZero: card.querySelector(".limit-gauge-marker.zero"),
            gaugeCenter: card.querySelector(".limit-gauge-marker.center"),
            gaugeNow: card.querySelector(".limit-gauge-now"),
            gaugeLegend: card.querySelector(".limit-gauge-legend"),
            gaugeEndLabels: card.querySelector(".limit-gauge-endlabels"),
            gaugeMinLbl: card.querySelector(".gaugeMinLbl"),
            gaugeMaxLbl: card.querySelector(".gaugeMaxLbl"),
        };
    }

    // Percent-of-range helper for placing a marker on the gauge bar; only
    // meaningful once the axis is calibrated (min < max is guaranteed by
    // Axis::saveCalibration()).
    function pctInRange(value, min, max) {
        return Math.max(0, Math.min(100, ((value - min) / (max - min)) * 100));
    }

    function renderGauge(axis, a) {
        const f = fieldsFor(axis);

        if (!a.calibrated) {
            f.gauge.style.display = "none";
            f.gaugeLegend.style.display = "none";
            f.gaugeEndLabels.style.display = "none";
            return;
        }
        f.gauge.style.display = "block";
        f.gaugeLegend.style.display = "flex";
        f.gaugeEndLabels.style.display = "flex";
        f.gaugeRange.style.display = "block";
        f.gaugeRange.style.width = "100%";

        f.gaugeMinLbl.textContent = "Min: " + a.min;
        f.gaugeMaxLbl.textContent = "Max: " + a.max;

        f.gaugeZero.style.display = "block";
        f.gaugeZero.style.left = pctInRange(0, a.min, a.max) + "%";

        f.gaugeCenter.style.display = "block";
        f.gaugeCenter.style.left = pctInRange(a.home, a.min, a.max) + "%";

        f.gaugeNow.style.left = pctInRange(a.position, a.min, a.max) + "%";
    }

    // The device most recently reported for each axis - Quick Navigation
    // buttons read min/max/home from here at click time.
    let latest = { pan: null, tilt: null };

    // Tracks which axis's calSave we're waiting to hear back on, so a
    // successful save can auto-return that axis to Zero. This needs no
    // backend change: the ack for calSave is always the very next message
    // after we send it (single WebSocket connection, in-order delivery).
    let pendingZeroReturn = null;

    PanTiltSocket.onState((state) => {
        if (state.type === "ack") {
            showToast(state.message);
            if (state.ok && pendingZeroReturn) {
                PanTiltSocket.send({ cmd: "moveTo", [pendingZeroReturn]: 0 });
                showToast("Calibration saved - returning to Zero");
            }
            pendingZeroReturn = null;
            return;
        }
        if (state.type !== "state") return;

        renderRig("Cal", state.axes.pan, state.axes.tilt);
        applyRigCardState("Cal", state);

        for (const axis of ["pan", "tilt"]) {
            const a = state.axes[axis];
            latest[axis] = a;
            const f = fieldsFor(axis);
            f.curPos.textContent = a.position;
            f.dirArrow.textContent = directionArrow(a.speed);
            f.minVal.textContent = a.calMinSet ? a.min : "not set";
            f.maxVal.textContent = a.calMaxSet ? a.max : "not set";

            if (a.calibrated) {
                setBadge(f.calBadge, "Calibrated", "ok");
            } else if (a.calibrating) {
                setBadge(f.calBadge, "Calibrating…", "warn");
            } else {
                setBadge(f.calBadge, "Not calibrated", "muted");
            }

            const atZero = a.position === 0;
            setBadge(f.atZeroBadge, atZero ? "At Zero" : `Off by ${Math.abs(a.position)}`, atZero ? "ok" : "muted");

            renderGauge(axis, a);

            const card = cards[axis];
            card.querySelector(".btnGoMin").disabled = !a.calibrated;
            card.querySelector(".btnGoMax").disabled = !a.calibrated;
            card.querySelector(".btnGoCenter").disabled = !a.calibrated;
        }

        document.getElementById("btnExportCal").disabled = !(state.axes.pan.calibrated || state.axes.tilt.calibrated);
    });

    for (const axis of ["pan", "tilt"]) {
        const card = cards[axis];
        card.querySelector(".btnBegin").addEventListener("click", () => {
            PanTiltSocket.send({ cmd: "calBegin", axis });
        });
        card.querySelector(".btnSetMin").addEventListener("click", () => {
            PanTiltSocket.send({ cmd: "calSetMin", axis });
        });
        card.querySelector(".btnSetMax").addEventListener("click", () => {
            PanTiltSocket.send({ cmd: "calSetMax", axis });
        });
        card.querySelector(".btnSave").addEventListener("click", () => {
            pendingZeroReturn = axis;
            PanTiltSocket.send({ cmd: "calSave", axis });
        });
        card.querySelector(".btnCancel").addEventListener("click", () => {
            PanTiltSocket.send({ cmd: "calCancel", axis });
        });

        // Quick Navigation: one-click moves that only touch this axis,
        // built entirely from data already in the state broadcast - no
        // new commands needed, just the existing "moveTo".
        card.querySelector(".btnGoMin").addEventListener("click", () => {
            if (latest[axis]) PanTiltSocket.send({ cmd: "moveTo", [axis]: latest[axis].min });
        });
        card.querySelector(".btnGoMax").addEventListener("click", () => {
            if (latest[axis]) PanTiltSocket.send({ cmd: "moveTo", [axis]: latest[axis].max });
        });
        card.querySelector(".btnGoZero").addEventListener("click", () => {
            PanTiltSocket.send({ cmd: "moveTo", [axis]: 0 });
        });
        card.querySelector(".btnGoCenter").addEventListener("click", () => {
            if (latest[axis]) PanTiltSocket.send({ cmd: "moveTo", [axis]: latest[axis].home });
        });
    }

    // Export/Import calibration for both axes together, in a single file -
    // a plain backup/restore of the current min/max, not a named
    // multi-profile system.
    document.getElementById("btnExportCal").addEventListener("click", () => {
        const data = {};
        for (const axis of ["pan", "tilt"]) {
            const a = latest[axis];
            if (a && a.calibrated) data[axis] = { min: a.min, max: a.max };
        }
        if (Object.keys(data).length === 0) {
            showToast("Calibrate at least one axis first");
            return;
        }
        const blob = new Blob([JSON.stringify(data, null, 2)], { type: "application/json" });
        const link = document.createElement("a");
        link.href = URL.createObjectURL(blob);
        link.download = "pantilt-calibration.json";
        link.click();
        URL.revokeObjectURL(link.href);
        showToast("Calibration exported");
    });
    document.getElementById("btnImportCal").addEventListener("click", () => {
        document.getElementById("fileImportCal").click();
    });
    document.getElementById("fileImportCal").addEventListener("change", (e) => {
        const file = e.target.files[0];
        if (!file) return;
        const reader = new FileReader();
        reader.onload = () => {
            try {
                const data = JSON.parse(reader.result);
                let imported = 0;
                for (const axis of ["pan", "tilt"]) {
                    const entry = data[axis];
                    if (entry && typeof entry.min === "number" && typeof entry.max === "number") {
                        PanTiltSocket.send({ cmd: "calImport", axis, min: entry.min, max: entry.max });
                        imported++;
                    }
                }
                if (imported === 0) throw new Error("no valid axes in file");
            } catch (err) {
                showToast("Invalid calibration file");
            }
        };
        reader.readAsText(file);
        e.target.value = "";
    });

    // Same jogging behaviour as the Dashboard joystick.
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
