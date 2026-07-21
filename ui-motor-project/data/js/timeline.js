(() => {
    // Keyframe sequence lives entirely in this page's memory - there is no
    // firmware-side sequencer. Playback works by streaming the same
    // "moveTo" command the Dashboard uses, at a throttled interval, as this
    // script interpolates between keyframes. This keeps the WebSocket
    // protocol and firmware architecture completely unchanged.
    let moves = [
        { t: 0, pan: 0, tilt: 0, spd: 500 },
        { t: 4, pan: 0, tilt: 0, spd: 500 },
    ];
    let pxPerSec = 90;
    let selected = -1;
    let playing = false;
    let scrubT = 0;
    let rafId = null;
    let lastFrame = 0;
    let lastMoveSendMs = 0;

    // Last state broadcast per axis - used to scale the track to each
    // axis's real calibrated Min/Max, and to drive the live rig preview.
    const latest = { pan: null, tilt: null };

    function axisRange(axis) {
        const a = latest[axis];
        if (a && a.calibrated && a.max > a.min) return { min: a.min, max: a.max };
        // Not calibrated yet - a generic window so the track is still usable.
        return { min: -1000, max: 1000 };
    }

    function duration() {
        return Math.max(4, moves[moves.length - 1].t + 1);
    }
    function valToY(v, min, max, h) {
        return h - ((v - min) / (max - min)) * h;
    }
    function yToVal(y, min, max, h) {
        return min + ((h - y) / h) * (max - min);
    }
    function fmtTime(s) {
        const m = Math.floor(s / 60);
        const ss = (s - m * 60).toFixed(1).padStart(4, "0");
        return String(m).padStart(2, "0") + ":" + ss;
    }
    function ease(t) {
        return 1 - Math.pow(1 - t, 3);
    }
    function interpAt(time) {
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

    function renderTimeline() {
        const dur = duration();
        const w = dur * pxPerSec;
        document.getElementById("tlInner").style.width = w + "px";
        document.getElementById("tcTotal").textContent = fmtTime(dur);

        const ruler = document.getElementById("ruler");
        ruler.innerHTML = "";
        ruler.style.width = w + "px";
        const step = pxPerSec >= 140 ? 0.5 : pxPerSec >= 70 ? 1 : 2;
        for (let s = 0; s <= dur + 0.001; s += step) {
            const tick = document.createElement("div");
            tick.className = "tick";
            tick.style.left = s * pxPerSec + "px";
            tick.innerHTML = "<span>" + fmtTime(s) + "</span>";
            ruler.appendChild(tick);
        }

        renderTrack("trackPan", "panPath", "pan", w);
        renderTrack("trackTilt", "tiltPath", "tilt", w);
        renderSpeedLane(w);
        updatePlayhead();
    }

    function renderSpeedLane(w) {
        const lane = document.getElementById("speedLane");
        lane.querySelectorAll(".speed-chip").forEach((c) => c.remove());
        lane.style.width = w + "px";
        moves.forEach((m, i) => {
            const chip = document.createElement("div");
            chip.className = "speed-chip" + (selected === i ? " sel" : "");
            chip.style.left = m.t * pxPerSec + "px";
            chip.textContent = m.spd + " sps";
            chip.addEventListener("pointerdown", (e) => {
                e.stopPropagation();
                selectKf(i);
            });
            lane.appendChild(chip);
        });
    }

    // Updates only the playhead position, clock and segment readout - the
    // cheap parts that change every animation frame during playback/scrub.
    // Deliberately does not touch the keyframe/track DOM.
    function updatePlayhead() {
        document.getElementById("playhead").style.left = scrubT * pxPerSec + "px";
        document.getElementById("scrubHit").style.left = scrubT * pxPerSec + "px";
        document.getElementById("tcNow").textContent = fmtTime(scrubT);

        const el = document.getElementById("segRange");
        if (scrubT <= moves[0].t) {
            el.innerHTML = '<span class="muted">Before first keyframe</span>';
            return;
        }
        for (let i = 0; i < moves.length - 1; i++) {
            const a = moves[i], b = moves[i + 1];
            if (scrubT >= a.t && scrubT <= b.t) {
                el.innerHTML =
                    `<span style="color:var(--accent)">Pan</span> ${a.pan} &rarr; ${b.pan}` +
                    `&nbsp;&nbsp;&middot;&nbsp;&nbsp;<span style="color:var(--tilt-accent)">Tilt</span> ${a.tilt} &rarr; ${b.tilt}` +
                    `&nbsp;&nbsp;&middot;&nbsp;&nbsp;<span class="muted">${b.spd} sps over ${(b.t - a.t).toFixed(1)}s</span>`;
                return;
            }
        }
        const last = moves[moves.length - 1];
        el.innerHTML = `<span class="muted">At final keyframe - Pan ${last.pan} &middot; Tilt ${last.tilt}</span>`;
    }

    function renderTrack(trackId, pathId, key, w) {
        const track = document.getElementById(trackId);
        track.style.width = w + "px";
        track.querySelectorAll(".kf").forEach((k) => k.remove());
        const h = track.clientHeight || 74;
        const { min, max } = axisRange(key);
        const pts = [];
        moves.forEach((m, i) => {
            const x = m.t * pxPerSec, y = valToY(m[key], min, max, h);
            pts.push(x + "," + y);
            const kf = document.createElement("div");
            kf.className = "kf" + (selected === i ? " sel" : "");
            kf.style.left = x + "px";
            kf.style.top = y + "px";
            kf.dataset.idx = i;
            kf.addEventListener("pointerdown", (e) => startDragKf(e, i, key, track));
            track.appendChild(kf);
        });
        document.getElementById(pathId).setAttribute("points", pts.join(" "));
        document.getElementById(pathId).parentElement.setAttribute("width", w);
        document.getElementById(pathId).parentElement.setAttribute("height", h);
    }

    function startDragKf(e, idx, key, track) {
        e.stopPropagation();
        selectKf(idx);
        track.setPointerCapture(e.pointerId);
        const r = track.getBoundingClientRect();
        const h = track.clientHeight || 74;
        const { min, max } = axisRange(key);
        function move(ev) {
            const x = Math.max(0, ev.clientX - r.left);
            const y = Math.max(0, Math.min(h, ev.clientY - r.top));
            let t = x / pxPerSec;
            const minT = idx > 0 ? moves[idx - 1].t + 0.05 : 0;
            const maxT = idx < moves.length - 1 ? moves[idx + 1].t - 0.05 : duration() + 2;
            t = Math.max(minT, Math.min(maxT, t));
            moves[idx].t = Math.round(t * 10) / 10;
            moves[idx][key] = Math.round(yToVal(y, min, max, h));
            renderTimeline();
            syncPanel();
        }
        function up() {
            track.removeEventListener("pointermove", move);
            track.removeEventListener("pointerup", up);
        }
        track.addEventListener("pointermove", move);
        track.addEventListener("pointerup", up);
    }

    function selectKf(i) {
        selected = i;
        document.getElementById("kfPanel").style.display = i >= 0 ? "flex" : "none";
        syncPanel();
        renderTimeline();
    }
    function syncPanel() {
        if (selected < 0) return;
        const m = moves[selected];
        document.getElementById("kfTime").value = m.t;
        document.getElementById("kfPan").value = m.pan;
        document.getElementById("kfTilt").value = m.tilt;
        document.getElementById("kfSpeed").value = m.spd;
    }
    ["kfTime", "kfPan", "kfTilt", "kfSpeed"].forEach((id) => {
        document.getElementById(id).addEventListener("input", () => {
            if (selected < 0) return;
            const m = moves[selected];
            m.t = +document.getElementById("kfTime").value;
            m.pan = +document.getElementById("kfPan").value;
            m.tilt = +document.getElementById("kfTilt").value;
            m.spd = +document.getElementById("kfSpeed").value;
            moves.sort((a, b) => a.t - b.t);
            renderTimeline();
        });
    });
    document.getElementById("btnDeleteKf").onclick = () => {
        if (selected < 0 || moves.length <= 2) return;
        moves.splice(selected, 1);
        selected = -1;
        document.getElementById("kfPanel").style.display = "none";
        renderTimeline();
    };

    [
        ["trackPan", "pan"],
        ["trackTilt", "tilt"],
    ].forEach(([id, key]) => {
        document.getElementById(id).addEventListener("pointerdown", (e) => {
            if (e.target.classList.contains("kf")) return;
            const r = e.currentTarget.getBoundingClientRect();
            const x = e.clientX - r.left, y = e.clientY - r.top;
            const h = e.currentTarget.clientHeight;
            const { min, max } = axisRange(key);
            const t = Math.round((x / pxPerSec) * 10) / 10;
            const cur = interpAt(t);
            const nm = { t, pan: Math.round(cur.pan), tilt: Math.round(cur.tilt), spd: 600 };
            nm[key] = Math.round(yToVal(y, min, max, h));
            moves.push(nm);
            moves.sort((a, b) => a.t - b.t);
            selectKf(moves.indexOf(nm));
        });
    });

    const scrubHit = document.getElementById("scrubHit"), ruler = document.getElementById("ruler");
    function scrubTo(clientX) {
        const r = document.getElementById("tlInner").getBoundingClientRect();
        scrubT = Math.max(0, Math.min(duration(), (clientX - r.left) / pxPerSec));
        sendInterpolatedMove();
        updatePlayhead();
    }
    [scrubHit, ruler].forEach((el) =>
        el.addEventListener("pointerdown", (e) => {
            el.setPointerCapture(e.pointerId);
            scrubTo(e.clientX);
            const move = (ev) => scrubTo(ev.clientX);
            el.addEventListener("pointermove", move);
            el.addEventListener("pointerup", () => el.removeEventListener("pointermove", move), { once: true });
        })
    );

    // Streams the same "moveTo" command the Dashboard uses - throttled so a
    // fast scrub or a 60fps playback loop doesn't flood the WebSocket.
    function sendInterpolatedMove() {
        const now = performance.now();
        if (now - lastMoveSendMs < 100) return;
        lastMoveSendMs = now;
        const p = interpAt(scrubT);
        PanTiltSocket.send({ cmd: "moveTo", pan: Math.round(p.pan), tilt: Math.round(p.tilt) });
    }

    // Shared by the Play button and the external hardware trigger (see
    // below) - both should start playback identically.
    function startPlayback() {
        if (playing) return;
        playing = true;
        lastFrame = performance.now();
        const tick = (now) => {
            if (!playing) return;
            const dt = (now - lastFrame) / 1000;
            lastFrame = now;
            scrubT += dt;
            if (scrubT >= duration()) {
                if (document.getElementById("loopChk").checked) {
                    scrubT = 0;
                } else {
                    scrubT = duration();
                    playing = false;
                }
            }
            sendInterpolatedMove();
            updatePlayhead();
            if (playing) rafId = requestAnimationFrame(tick);
        };
        rafId = requestAnimationFrame(tick);
    }
    document.getElementById("btnPlay").onclick = startPlayback;
    document.getElementById("btnPause").onclick = () => {
        playing = false;
        if (rafId) cancelAnimationFrame(rafId);
    };
    document.getElementById("btnRewind").onclick = () => {
        playing = false;
        if (rafId) cancelAnimationFrame(rafId);
        scrubT = 0;
        sendInterpolatedMove();
        updatePlayhead();
    };
    document.getElementById("zoomIn").onclick = () => {
        pxPerSec = Math.min(220, pxPerSec + 30);
        renderTimeline();
    };
    document.getElementById("zoomOut").onclick = () => {
        pxPerSec = Math.max(40, pxPerSec - 30);
        renderTimeline();
    };

    // Save/Load the keyframe sequence to a local file.
    document.getElementById("btnSaveTimeline").onclick = () => {
        const data = { moves, loop: document.getElementById("loopChk").checked };
        const blob = new Blob([JSON.stringify(data, null, 2)], { type: "application/json" });
        const a = document.createElement("a");
        a.href = URL.createObjectURL(blob);
        a.download = "pantilt-timeline.json";
        a.click();
        URL.revokeObjectURL(a.href);
        showToast("Timeline saved");
    };
    document.getElementById("btnLoadTimeline").onclick = () => document.getElementById("fileLoadTimeline").click();
    document.getElementById("fileLoadTimeline").addEventListener("change", (e) => {
        const file = e.target.files[0];
        if (!file) return;
        const reader = new FileReader();
        reader.onload = () => {
            try {
                const data = JSON.parse(reader.result);
                if (!Array.isArray(data.moves) || data.moves.length < 2) throw new Error("bad file");
                playing = false;
                if (rafId) cancelAnimationFrame(rafId);
                moves = data.moves;
                document.getElementById("loopChk").checked = !!data.loop;
                selected = -1;
                document.getElementById("kfPanel").style.display = "none";
                scrubT = 0;
                renderTimeline();
                showToast("Timeline loaded");
            } catch (err) {
                showToast("Invalid timeline file");
            }
        };
        reader.readAsText(file);
        e.target.value = "";
    });

    // Live rig preview + position readouts follow the real device state,
    // same as every other page. The track/keyframe DOM is only rebuilt when
    // an axis's calibrated range actually changes, so an in-progress drag
    // or scrub is never disturbed by the ~100ms state broadcast.
    let lastRangeKey = "";
    PanTiltSocket.onState((state) => {
        if (state.type === "trigger") {
            showToast("External trigger received - starting playback");
            startPlayback();
            return;
        }
        if (state.type !== "state") return;
        const { pan, tilt } = state.axes;
        latest.pan = pan;
        latest.tilt = tilt;

        renderRig("Tl", pan, tilt);
        document.getElementById("panValTl").textContent = pan.position;
        document.getElementById("tiltValTl").textContent = tilt.position;

        const rangeKey = JSON.stringify([axisRange("pan"), axisRange("tilt")]);
        if (rangeKey !== lastRangeKey) {
            lastRangeKey = rangeKey;
            renderTimeline();
        }
    });

    renderTimeline();
})();
