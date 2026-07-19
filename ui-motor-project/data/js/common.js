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
    el.className = `badge ${kind}`;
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
