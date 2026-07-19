// Virtual joystick: reports normalized [-1, 1] x/y while dragged, and
// snaps back to center + reports (0, 0) on release. Pointer Events cover
// both mouse and touch without separate handlers.
function initJoystick(baseEl, knobEl, onChange) {
    let dragging = false;

    function setKnob(x, y) {
        const r = baseEl.clientWidth / 2 - knobEl.clientWidth / 2;
        knobEl.style.transform = `translate(${x * r}px, ${y * r}px)`;
    }

    function update(clientX, clientY) {
        const rect = baseEl.getBoundingClientRect();
        const cx = rect.left + rect.width / 2;
        const cy = rect.top + rect.height / 2;

        let dx = (clientX - cx) / (rect.width / 2);
        let dy = (clientY - cy) / (rect.height / 2);
        const mag = Math.hypot(dx, dy);
        if (mag > 1) {
            dx /= mag;
            dy /= mag;
        }

        setKnob(dx, dy);
        // Up on screen (negative dy) should be positive tilt.
        onChange(dx, -dy);
    }

    function start(e) {
        dragging = true;
        baseEl.setPointerCapture(e.pointerId);
        update(e.clientX, e.clientY);
    }

    function move(e) {
        if (dragging) update(e.clientX, e.clientY);
    }

    function end() {
        if (!dragging) return;
        dragging = false;
        setKnob(0, 0);
        onChange(0, 0);
    }

    baseEl.addEventListener("pointerdown", start);
    baseEl.addEventListener("pointermove", move);
    baseEl.addEventListener("pointerup", end);
    baseEl.addEventListener("pointercancel", end);
    baseEl.addEventListener("lostpointercapture", end);
}
