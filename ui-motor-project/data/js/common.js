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

// Single shared Timeline playback engine, used by the Timeline page's own
// transport controls, the global toolbar's Play button (every page) and
// the external hardware trigger - so "Play" always means exactly the same
// thing wherever it's triggered from, with exactly one "is it playing"
// state. The sequence itself is mirrored to localStorage so a page other
// than Timeline can play it back without ever having loaded the editor.
const SequencePlayer = (() => {
    const STORAGE_KEY = "pantiltTimelineSequence";
    let moves = null;
    let loop = false;
    let playing = false;
    let scrubT = 0;
    let rafId = null;
    let lastFrame = 0;
    let lastMoveSendMs = 0;
    let latestPos = { pan: 0, tilt: 0 };
    const listeners = new Set();

    function notify() {
        listeners.forEach((fn) => fn());
    }

    function ease(t) {
        return 1 - Math.pow(1 - t, 3);
    }

    function duration() {
        if (!moves || moves.length < 2) return 0;
        return Math.max(4, moves[moves.length - 1].t + 1);
    }

    function interpAt(time) {
        if (!moves || moves.length === 0) return { pan: 0, tilt: 0 };
        if (time <= moves[0].t) return { pan: moves[0].pan, tilt: moves[0].tilt };
        for (let i = 0; i < moves.length - 1; i++) {
            const a = moves[i], b = moves[i + 1];
            if (time >= a.t && time <= b.t) {
                const f = b.t === a.t ? 1 : ease((time - a.t) / (b.t - a.t));
                return { pan: a.pan + (b.pan - a.pan) * f, tilt: a.tilt + (b.tilt - a.tilt) * f };
            }
        }
        const last = moves[moves.length - 1];
        return { pan: last.pan, tilt: last.tilt };
    }

    // Loads the last-saved sequence from localStorage into memory. Returns
    // whether a usable sequence was found.
    function load() {
        try {
            const raw = localStorage.getItem(STORAGE_KEY);
            if (!raw) return false;
            const data = JSON.parse(raw);
            if (!Array.isArray(data.moves) || data.moves.length < 2) return false;
            moves = data.moves;
            loop = !!data.loop;
            return true;
        } catch (err) {
            return false;
        }
    }

    // Called by the Timeline editor after every edit (add/drag/delete/load)
    // so any other page's Play button and the external trigger always see
    // the current sequence, not a stale one.
    function save(newMoves, newLoop) {
        moves = newMoves;
        loop = newLoop;
        localStorage.setItem(STORAGE_KEY, JSON.stringify({ moves, loop }));
    }

    function sendInterpolatedMove() {
        const now = performance.now();
        if (now - lastMoveSendMs < 100) return;
        lastMoveSendMs = now;
        const p = interpAt(scrubT);
        PanTiltSocket.send({ cmd: "moveTo", pan: Math.round(p.pan), tilt: Math.round(p.tilt) });
    }

    function play() {
        if (playing) return;
        if (!moves) load();
        if (!moves || moves.length < 2) {
            showToast("No Timeline sequence saved yet");
            return;
        }
        playing = true;
        lastFrame = performance.now();
        const tick = (now) => {
            if (!playing) return;
            const dt = (now - lastFrame) / 1000;
            lastFrame = now;
            scrubT += dt;
            if (scrubT >= duration()) {
                if (loop) scrubT = 0;
                else {
                    scrubT = duration();
                    playing = false;
                }
            }
            sendInterpolatedMove();
            notify();
            if (playing) rafId = requestAnimationFrame(tick);
        };
        rafId = requestAnimationFrame(tick);
        notify();
    }

    function pause() {
        playing = false;
        if (rafId) cancelAnimationFrame(rafId);
        // Hold exactly where the rig actually is right now - without this,
        // the axis keeps coasting toward whatever target was last sent
        // (its own trapezoidal ramp doesn't know playback stopped), so
        // "Pause" wouldn't actually stop the motor until it got there.
        PanTiltSocket.send({ cmd: "moveTo", pan: Math.round(latestPos.pan), tilt: Math.round(latestPos.tilt) });
        notify();
    }

    function rewind() {
        playing = false;
        if (rafId) cancelAnimationFrame(rafId);
        scrubT = 0;
        sendInterpolatedMove();
        notify();
    }

    function setScrubT(t) {
        scrubT = t;
        sendInterpolatedMove();
        notify();
    }

    // Fed by the global toolbar's state listener (every page) with the
    // rig's real position, so pause() knows where to hold.
    function setLatestPosition(pan, tilt) {
        latestPos = { pan, tilt };
    }

    return {
        load,
        save,
        play,
        pause,
        rewind,
        setScrubT,
        setLatestPosition,
        duration,
        interpAt,
        get moves() {
            return moves;
        },
        get loop() {
            return loop;
        },
        get playing() {
            return playing;
        },
        get scrubT() {
            return scrubT;
        },
        // Subscribes to every play/pause/tick/scrub change; returns an
        // unsubscribe function.
        onChange(fn) {
            listeners.add(fn);
            return () => listeners.delete(fn);
        },
    };
})();

// Small persistent toolbar injected right under the nav on every page:
// live Motion Status, a Play button (starts SequencePlayer with whatever
// sequence was last saved on the Timeline page) and a Stop button
// (emergency stop) - reachable without navigating to the Dashboard first.
function initGlobalToolbar() {
    const nav = document.querySelector("nav.topnav");
    if (!nav) return;

    const bar = document.createElement("div");
    bar.className = "global-toolbar";
    bar.innerHTML =
        '<span class="global-toolbar-dot"></span>' +
        '<span class="global-toolbar-label">Idle</span>' +
        '<button class="small gtPlay" title="Start Timeline playback">&#9658; Play</button>' +
        '<button class="small danger gtStop" title="Emergency Stop">&#9632; Stop</button>';
    nav.insertAdjacentElement("afterend", bar);

    const label = bar.querySelector(".global-toolbar-label");
    const stopBtn = bar.querySelector(".gtStop");

    bar.querySelector(".gtPlay").addEventListener("click", () => SequencePlayer.play());
    stopBtn.addEventListener("click", () => {
        PanTiltSocket.send({ cmd: "stop" });
        showToast("Emergency stop triggered");
    });

    PanTiltSocket.onState((state) => {
        if (state.type === "trigger") {
            if (state.armed) {
                showToast("External trigger received - starting playback");
                SequencePlayer.play();
            } else {
                showToast("🔔 External trigger signal detected (not armed - no motion started)");
            }
            document.dispatchEvent(new CustomEvent("externalTriggerSignal", { detail: { armed: !!state.armed } }));
            return;
        }
        if (state.type !== "state") return;
        SequencePlayer.setLatestPosition(state.axes.pan.position, state.axes.tilt.position);
        const status = motionStatusFor(state);
        bar.className = "global-toolbar" + (status.cls ? " " + status.cls : "");
        label.textContent = status.label;
        stopBtn.classList.toggle("state-active", state.safety.emergency);
    });
}

// common.js loads before ws.js on every page (script tag order), so
// PanTiltSocket doesn't exist yet at this point - defer until the rest of
// the page's scripts (ws.js included) have run.
if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initGlobalToolbar);
} else {
    initGlobalToolbar();
}
