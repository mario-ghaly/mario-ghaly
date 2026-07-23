// Small helpers shared by every page's script.
function showToast(message, durationMs = 2200) {
    const el = document.getElementById("toast");
    if (!el) return;
    el.textContent = message;
    el.classList.add("show");
    clearTimeout(showToast._timer);
    showToast._timer = setTimeout(() => el.classList.remove("show"), durationMs);
}

function setBadge(el, text, kind) {
    el.textContent = text;
    // Only touch the "badge"/state classes, not the whole className - some
    // callers (Calibration) re-select this element by another class (e.g.
    // "calBadge") on every render tick, so overwriting className outright
    // would strip that marker class and break the very next lookup.
    el.classList.remove("ok", "warn", "danger", "muted");
    el.classList.add("badge", kind);
}

// Single source of truth for "what is the machine doing right now",
// shared by the Dashboard (status bar + button states) and the
// Calibration page (subtle rig-card feedback). One priority order means
// every page that uses it can never disagree about the current state.
function motionStatusFor(state) {
    const { pan, tilt } = state.axes;
    if (state.safety.emergency) return { cls: "estop", label: "Emergency Stop" };
    if (pan.calibrating || tilt.calibrating) return { cls: "calibrating", label: "Calibration" };
    if (pan.homing || tilt.homing) return { cls: "homing", label: "Homing" };
    if (pan.jogging || tilt.jogging) return { cls: "busy", label: "Jogging" };
    if (pan.moving || tilt.moving) return { cls: "busy", label: "Moving" };
    if (pan.enabled || tilt.enabled) return { cls: "", label: "Idle" };
    return { cls: "", label: "Disabled" };
}

// Applies the current motion status as a class on the rig-card wrapper
// (id "rigCard" + suffix), for a subtle, non-distracting state cue behind
// the illustration itself. Silently does nothing if this page doesn't
// have that element.
function applyRigCardState(suffix, state) {
    const card = document.getElementById("rigCard" + suffix);
    if (!card) return;
    const status = motionStatusFor(state);
    card.className = "card rig-card" + (status.cls ? " " + status.cls : "");
}

// Tiny "which way is it moving" arrow, driven by the sign of the axis's
// current speed (already part of the existing state broadcast). Returns
// "" when essentially stationary so the arrow only appears while moving.
function directionArrow(speed) {
    if (speed > 1) return "▲";
    if (speed < -1) return "▼";
    return "";
}

// Maps a raw step position to a visual rotation in degrees for the rig
// illustration. Once an axis is calibrated, the full visual sweep
// (-maxVisualDeg..+maxVisualDeg) always corresponds to its full calibrated
// soft-limit range, so the illustration doubles as a range indicator.
// Before calibration there's no meaningful range yet, so a fixed small
// scale just shows which way it's turning.
function visualAngle(axisState, maxVisualDeg) {
    if (axisState.calibrated && axisState.max > axisState.min) {
        const mid = (axisState.min + axisState.max) / 2;
        const halfSpan = (axisState.max - axisState.min) / 2;
        const norm = Math.max(-1, Math.min(1, (axisState.position - mid) / halfSpan));
        return norm * maxVisualDeg;
    }
    return Math.max(-maxVisualDeg, Math.min(maxVisualDeg, axisState.position * 0.05));
}

// Live vector Pan/Tilt rig visualization, shared by the Dashboard and
// Calibration pages. `suffix` distinguishes multiple instances on the same
// page (Dashboard uses "", Calibration uses "Cal"); a page missing an
// instance is a silent no-op.
function renderRig(suffix, panState, tiltState) {
    const pole = document.getElementById("rigPole" + suffix);
    if (!pole) return;

    const panDeg = visualAngle(panState, 100);
    const tiltDeg = visualAngle(tiltState, 45);

    const panRad = (panDeg * Math.PI) / 180;
    const px = 110 + Math.sin(panRad) * 18;

    const tiltRad = ((-tiltDeg * 0.9 - 20) * Math.PI) / 180;
    const armLen = 44;
    const ax = px + Math.cos(tiltRad) * armLen;
    const ay = 92 + Math.sin(tiltRad) * armLen;

    pole.setAttribute("x2", px.toFixed(1));
    document.getElementById("rigHub" + suffix).setAttribute("cx", px.toFixed(1));
    const arm = document.getElementById("rigArm" + suffix);
    arm.setAttribute("x1", px.toFixed(1));
    arm.setAttribute("x2", ax.toFixed(1));
    arm.setAttribute("y2", ay.toFixed(1));
    document.getElementById("rigHead" + suffix).setAttribute("x", (ax - 11).toFixed(1));
    document.getElementById("rigHead" + suffix).setAttribute("y", (ay - 9).toFixed(1));
    document.getElementById("rigLens" + suffix).setAttribute("cx", (ax + 11).toFixed(1));
    document.getElementById("rigLens" + suffix).setAttribute("cy", ay.toFixed(1));
}
