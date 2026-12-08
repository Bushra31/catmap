// drag, pinch and zoom for the campus map on map.html.
// small names (class "minor" in map.svg) only show once you zoom in, the dots stay the same size,
// and the map stays where you left it when the page reloads
(function () {
  const vp = document.getElementById("vp"), stage = document.getElementById("stage");
  if (!vp || !stage) return;
  const MAX = 5;                         // most you can zoom in
  let v = { k: 1, x: 0, y: 0 };          // k = zoom (1 = whole campus), x/y = how far it's shifted, in pixels
  try { v = JSON.parse(sessionStorage.getItem("catmap-view")) || v; } catch (e) {}

  function show(animate) {
    const W = vp.clientWidth, H = vp.clientHeight;
    v.k = Math.min(MAX, Math.max(1, v.k));
    v.x = Math.min(0, Math.max(W - W * v.k, v.x));   // never drag the campus off the screen
    v.y = Math.min(0, Math.max(H - H * v.k, v.y));
    stage.style.transition = animate ? "transform .25s ease" : "none";
    stage.style.transform = "translate(" + v.x + "px," + v.y + "px) scale(" + v.k + ")";
    stage.style.setProperty("--inv", 1 / v.k);       // dots and outlines shrink back to normal size
    vp.classList.toggle("far", v.k < 1.7);
    try { sessionStorage.setItem("catmap-view", JSON.stringify(v)); } catch (e) {}
  }

  // zoom to k2 keeping the point (px, py) of the box still
  function zoomAt(px, py, k2, animate) {
    k2 = Math.min(MAX, Math.max(1, k2));
    v.x = px - (px - v.x) * (k2 / v.k);
    v.y = py - (py - v.y) * (k2 / v.k);
    v.k = k2;
    show(animate);
  }

  // one finger or the mouse drags, two fingers pinch
  const fingers = new Map();
  let g = null, dragged = false;
  function start() {
    const r = vp.getBoundingClientRect(), p = [...fingers.values()];
    if (p.length === 1) g = { mode: "drag", sx: p[0].x, sy: p[0].y, x0: v.x, y0: v.y, moved: false };
    if (p.length === 2) g = { mode: "pinch", d0: Math.hypot(p[0].x - p[1].x, p[0].y - p[1].y) || 1,
      mx: (p[0].x + p[1].x) / 2 - r.left, my: (p[0].y + p[1].y) / 2 - r.top, k0: v.k, x0: v.x, y0: v.y, moved: true };
  }
  vp.addEventListener("pointerdown", e => {
    if (e.target.closest(".zoomctl")) return;
    fingers.set(e.pointerId, { x: e.clientX, y: e.clientY });
    start();
  });
  window.addEventListener("pointermove", e => {
    if (!fingers.has(e.pointerId) || !g) return;
    fingers.set(e.pointerId, { x: e.clientX, y: e.clientY });
    const r = vp.getBoundingClientRect(), p = [...fingers.values()];
    if (g.mode === "drag" && p.length === 1) {
      const dx = p[0].x - g.sx, dy = p[0].y - g.sy;
      if (!g.moved && Math.hypot(dx, dy) < 5) return;   // a tap wobbles a bit, that's not a drag
      g.moved = true;
      v.x = g.x0 + dx; v.y = g.y0 + dy;
      show(false);
    } else if (g.mode === "pinch" && p.length === 2) {
      const k2 = Math.min(MAX, Math.max(1, g.k0 * Math.hypot(p[0].x - p[1].x, p[0].y - p[1].y) / g.d0));
      const mx = (p[0].x + p[1].x) / 2 - r.left, my = (p[0].y + p[1].y) / 2 - r.top;
      v.k = k2;
      v.x = mx - (g.mx - g.x0) * (k2 / g.k0);
      v.y = my - (g.my - g.y0) * (k2 / g.k0);
      show(false);
    }
  });
  function end(e) {
    if (!fingers.delete(e.pointerId)) return;
    if (g && g.moved) dragged = true;
    if (fingers.size === 1) { start(); g.moved = true; }            // pinch ended, carry on dragging
    else if (fingers.size === 0) { g = null; setTimeout(() => { dragged = false; }, 0); }
  }
  window.addEventListener("pointerup", end);
  window.addEventListener("pointercancel", end);

  // a drag that ends on a building or a dot shouldn't open it
  vp.addEventListener("click", e => {
    if (dragged) { e.preventDefault(); e.stopPropagation(); dragged = false; }
  }, true);
  vp.addEventListener("dragstart", e => e.preventDefault());       // stops links being dragged like files

  vp.addEventListener("wheel", e => {
    e.preventDefault();
    const r = vp.getBoundingClientRect();
    zoomAt(e.clientX - r.left, e.clientY - r.top, v.k * Math.exp(-e.deltaY * 0.0015), false);
  }, { passive: false });

  vp.querySelectorAll("[data-zoom]").forEach(b => b.addEventListener("click", () => {
    const cx = vp.clientWidth / 2, cy = vp.clientHeight / 2;
    if (b.dataset.zoom === "in") zoomAt(cx, cy, v.k * 1.6, true);
    if (b.dataset.zoom === "out") zoomAt(cx, cy, v.k / 1.6, true);
    if (b.dataset.zoom === "fit") { v = { k: 1, x: 0, y: 0 }; show(true); }
  }));

  window.addEventListener("resize", () => show(false));
  show(false);
})();
