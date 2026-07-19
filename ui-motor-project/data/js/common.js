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
