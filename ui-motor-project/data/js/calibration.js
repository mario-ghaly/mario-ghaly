(() => {
    const cards = {
        pan: document.querySelector('.card[data-axis="pan"]'),
        tilt: document.querySelector('.card[data-axis="tilt"]'),
    };

    function fieldsFor(axis) {
        const card = cards[axis];
        return {
            curPos: card.querySelector(".curPos"),
            calBadge: card.querySelector(".calBadge"),
            minVal: card.querySelector(".minVal"),
            maxVal: card.querySelector(".maxVal"),
        };
    }

    PanTiltSocket.onState((state) => {
        if (state.type === "ack") {
            showToast(state.message);
            return;
        }
        if (state.type !== "state") return;

        renderRig("Cal", state.axes.pan, state.axes.tilt);

        for (const axis of ["pan", "tilt"]) {
            const a = state.axes[axis];
            const f = fieldsFor(axis);
            f.curPos.textContent = a.position;
            f.minVal.textContent = a.calMinSet ? a.min : "not set";
            f.maxVal.textContent = a.calMaxSet ? a.max : "not set";

            if (a.calibrated) {
                setBadge(f.calBadge, "Calibrated", "ok");
            } else if (a.calibrating) {
                setBadge(f.calBadge, "Calibrating…", "warn");
            } else {
                setBadge(f.calBadge, "Not calibrated", "muted");
            }
        }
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
            PanTiltSocket.send({ cmd: "calSave", axis });
        });
        card.querySelector(".btnCancel").addEventListener("click", () => {
            PanTiltSocket.send({ cmd: "calCancel", axis });
        });
    }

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
