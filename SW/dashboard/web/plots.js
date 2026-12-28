/* Graphiques des onglets Essais et Comparer.
   Glisser : zoomer. Double-clic : tout revoir. Survol : lire les valeurs. */

const FONT = '11px system-ui, -apple-system, "Segoe UI", sans-serif';
const plots = new Set();
document.addEventListener('colors', () => plots.forEach((p) => p.draw()));

/* pas rond (1, 2 ou 5) donnant au moins `count` graduations */
function step(range, count) {
  const raw = range / count, p = 10 ** Math.floor(Math.log10(raw)), n = raw / p;
  return (n >= 5 ? 5 : n >= 2 ? 2 : 1) * p;
}
const tick = (v, st) => (+v.toFixed(Math.max(0, -Math.floor(Math.log10(st) + 1e-9)))).toLocaleString('fr-FR');

/* premier indice dont la valeur est >= x (tableau trié) */
function lower(a, x) {
  let lo = 0, hi = a.length;
  while (lo < hi) { const m = (lo + hi) >> 1; if (a[m] < x) lo = m + 1; else hi = m; }
  return lo;
}

class Canvas {
  constructor(canvas) {
    this.cv = canvas;
    this.ctx = canvas.getContext('2d');
    this.wrap = canvas.parentElement;
    this.tip = this.wrap.querySelector('.tip');
    this.observer = new ResizeObserver(() => { this.resize(); this.draw(); });
    this.observer.observe(this.wrap);
    this.resize();
    plots.add(this);
  }
  destroy() { this.observer.disconnect(); plots.delete(this); }
  resize() {
    const r = this.wrap.getBoundingClientRect(), dpr = window.devicePixelRatio || 1;
    this.w = r.width; this.h = r.height;
    this.cv.width = Math.max(1, r.width * dpr); this.cv.height = Math.max(1, r.height * dpr);
    this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  }
  /* axes et grille communs. Renvoie les fonctions valeur -> pixel */
  axes([x0, x1], [y0, y1], xLabel) {
    const { ctx, w, h } = this, L = 50, R = 14, T = 10, B = 34;
    this.box = { L, T, pw: w - L - R, ph: h - T - B };
    const { pw, ph } = this.box;
    const x = (v) => L + ((v - x0) / (x1 - x0)) * pw, y = (v) => T + (1 - (v - y0) / (y1 - y0)) * ph;
    ctx.clearRect(0, 0, w, h);
    ctx.font = FONT; ctx.lineWidth = 1;
    const sy = step(y1 - y0, Math.max(2, ph / 60)), sx = step(x1 - x0, Math.max(2, pw / 160));
    ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
    for (let v = Math.ceil(y0 / sy) * sy; v <= y1 + sy * 1e-6; v += sy) {
      const Y = Math.round(y(v)) + 0.5;
      ctx.strokeStyle = Math.abs(v) < sy * 1e-6 ? C.axis : C.grid;
      ctx.beginPath(); ctx.moveTo(L, Y); ctx.lineTo(L + pw, Y); ctx.stroke();
      ctx.fillStyle = C.muted; ctx.fillText(tick(v, sy), L - 8, Y);
    }
    ctx.textAlign = 'center'; ctx.textBaseline = 'top';
    for (let v = Math.ceil(x0 / sx) * sx; v <= x1 + sx * 1e-6; v += sx) { ctx.fillStyle = C.muted; ctx.fillText(tick(v, sx), x(v), T + ph + 6); }
    ctx.fillText(xLabel, L + pw / 2, T + ph + 20);
    return { x, y };
  }
  showTip(html, X, Y) {
    this.tip.innerHTML = html;
    this.tip.style.display = 'block';
    const tw = this.tip.offsetWidth;
    this.tip.style.left = Math.max(0, X + 14 + tw > this.w ? X - 14 - tw : X + 14) + 'px';
    this.tip.style.top = Math.max(0, Y) + 'px';
  }
  hideTip() { this.tip.style.display = 'none'; }
  /* image avec un fond et un titre, pour un rapport */
  png(title, legend = []) {
    const dpr = this.cv.width / this.w, top = 50, out = document.createElement('canvas');
    this.hover = null; this.draw();
    out.width = this.cv.width; out.height = this.cv.height + top * dpr;
    const c = out.getContext('2d');
    c.fillStyle = C.surface; c.fillRect(0, 0, out.width, out.height);
    c.drawImage(this.cv, 0, top * dpr);
    c.scale(dpr, dpr);
    c.textBaseline = 'middle'; c.fillStyle = C.ink; c.font = 'bold 14px system-ui, sans-serif';
    c.fillText(title, 14, 16);
    c.font = '12px system-ui, sans-serif';
    let X = 14;
    for (const s of legend) {
      c.fillStyle = C[s.color]; c.fillRect(X, 35, 16, 3);
      c.fillStyle = C['ink-2']; c.fillText(s.name, X + 22, 37);
      X += 40 + c.measureText(s.name).width;
    }
    return out.toDataURL('image/png').split(',')[1];
  }
}

/* Courbes. group : objet partagé par les graphiques qui zooment ensemble. */
class Lines extends Canvas {
  constructor(canvas, { series, unit, dec = 1, xLabel = 'temps (s)', xUnit = 's', group = {}, minRange = 0.1, fromZero = false }) {
    super(canvas);
    Object.assign(this, { series, unit, dec, xLabel, xUnit, group, minRange, fromZero });
    group.members = [...(group.members || []), this];
    this.full = [Math.min(...series.map((s) => s.x[0] ?? 0)), Math.max(...series.map((s) => s.x[s.x.length - 1] ?? 1))];
    if (!group.full) group.full = this.full;
    else group.full = [Math.min(group.full[0], this.full[0]), Math.max(group.full[1], this.full[1])];
    const at = (e) => {
      const [a, b] = this.range(), { L, pw } = this.box;
      return Math.max(a, Math.min(b, a + ((e.offsetX - L) / pw) * (b - a)));
    };
    canvas.addEventListener('pointerdown', (e) => { group.drag = [at(e), at(e)]; canvas.setPointerCapture(e.pointerId); });
    canvas.addEventListener('pointermove', (e) => { group.hover = at(e); if (group.drag) group.drag[1] = group.hover; this.all(this); });
    canvas.addEventListener('pointerleave', () => { group.hover = null; this.all(); });
    canvas.addEventListener('pointerup', () => {
      const d = group.drag && [...group.drag].sort((a, b) => a - b), [a, b] = this.range();
      group.drag = null;
      if (d && d[1] - d[0] > (b - a) * 0.01) this.zoom(d); else this.all(this);
    });
    canvas.addEventListener('pointercancel', () => { group.drag = null; this.all(); });
    canvas.addEventListener('dblclick', () => this.zoom(null));
    this.draw();
  }
  range() { return this.group.view || this.group.full; }
  zoom(view) { this.group.view = view; this.all(); if (this.group.onZoom) this.group.onZoom(view); }
  all(active = null) { this.group.active = active; this.group.members.forEach((p) => p.draw()); }
  draw() {
    if (!this.series || this.w < 80 || this.h < 60) return;
    const { ctx, group } = this, [x0, x1] = this.range();
    const cut = this.series.map((s) => [Math.max(0, lower(s.x, x0) - 1), Math.min(s.x.length, lower(s.x, x1) + 1)]);
    let lo = Infinity, hi = -Infinity;
    this.series.forEach((s, k) => { for (let i = cut[k][0]; i < cut[k][1]; i++) { if (s.y[i] < lo) lo = s.y[i]; if (s.y[i] > hi) hi = s.y[i]; } });
    if (lo > hi) { lo = 0; hi = 1; }
    if (this.fromZero) lo = 0;
    const pad = Math.max((hi - lo) * 0.08, (this.minRange - (hi - lo)) / 2, 1e-6);
    const { x, y } = this.axes([x0, x1], [this.fromZero ? 0 : lo - pad, hi + pad], this.xLabel);
    const { L, T, pw, ph } = this.box;
    ctx.save();
    ctx.beginPath(); ctx.rect(L, T, pw, ph); ctx.clip();
    ctx.lineWidth = 2; ctx.lineJoin = 'round';
    this.series.forEach((s, k) => {
      ctx.strokeStyle = C[s.color]; ctx.setLineDash(s.dash ? [6, 5] : []);
      ctx.beginPath();
      for (let i = cut[k][0]; i < cut[k][1]; i++) ctx.lineTo(x(s.x[i]), y(s.y[i]));
      ctx.stroke();
    });
    ctx.setLineDash([]);
    if (group.drag) {
      ctx.globalAlpha = 0.18; ctx.fillStyle = C.accent;
      ctx.fillRect(x(group.drag[0]), T, x(group.drag[1]) - x(group.drag[0]), ph);
      ctx.globalAlpha = 1;
    }
    ctx.restore();
    if (group.hover == null || group.hover < x0 || group.hover > x1) return this.hideTip();
    const X = Math.round(x(group.hover)) + 0.5;
    ctx.strokeStyle = C.muted; ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(X, T); ctx.lineTo(X, T + ph); ctx.stroke();
    if (group.active !== this) return this.hideTip();
    const rows = this.series.map((s) => {
      let i = lower(s.x, group.hover);
      if (i > 0 && (i >= s.x.length || group.hover - s.x[i - 1] < s.x[i] - group.hover)) i--;
      if (group.hover > s.x[s.x.length - 1] + 0.05 * (x1 - x0)) return '';   /* cet essai est déjà fini ici */
      return `<div class="r"><i class="sw" style="background:${C[s.color]}"></i>${esc(s.name)}<b>${fr(s.y[i], this.dec)} ${this.unit}</b></div>`;
    }).join('');
    this.showTip(`<div class="t">${fr(group.hover, 2)} ${this.xUnit}</div>${rows}`, X, T);
  }
}

/* Nuage de points : un point par essai. */
class Scatter extends Canvas {
  constructor(canvas, onPick) {
    super(canvas);
    this.points = []; this.hover = null;
    const near = (e) => {
      let best = null, d = 16;
      for (const p of this.points) { const k = Math.hypot(p.X - e.offsetX, p.Y - e.offsetY); if (k < d) { d = k; best = p; } }
      return best;
    };
    canvas.addEventListener('pointermove', (e) => { this.hover = near(e); canvas.style.cursor = this.hover ? 'pointer' : 'default'; this.draw(); });
    canvas.addEventListener('pointerleave', () => { this.hover = null; this.draw(); });
    canvas.addEventListener('click', (e) => { const p = near(e); if (p) onPick(p.id); });
  }
  set(points, xLabel, yLabel) { Object.assign(this, { points, xLabel, yLabel, hover: null }); this.draw(); }
  draw() {
    if (!this.points || this.w < 80) return;
    const { ctx } = this;
    if (!this.points.length) { ctx.clearRect(0, 0, this.w, this.h); this.hideTip(); return; }
    const span = (k) => {
      const v = this.points.map((p) => p[k]), a = Math.min(...v), b = Math.max(...v), pad = (b - a) * 0.1 || Math.abs(a) * 0.1 || 1;
      return [a - pad, b + pad];
    };
    const { x, y } = this.axes(span('x'), span('y'), this.xLabel);
    for (const p of this.points) {
      p.X = x(p.x); p.Y = y(p.y);
      ctx.beginPath(); ctx.arc(p.X, p.Y, p === this.hover ? 7 : 5, 0, Math.PI * 2);
      ctx.fillStyle = C.surface; ctx.fill();
      ctx.fillStyle = ctx.strokeStyle = C.s1; ctx.lineWidth = 2;
      if (!p.hollow) ctx.fill();
      ctx.stroke();
    }
    if (this.hover) this.showTip(`<div class="t">${esc(this.hover.name)}</div><div class="r">${esc(this.xLabel)}<b>${this.hover.xt}</b></div><div class="r">${esc(this.yLabel)}<b>${this.hover.yt}</b></div>`, this.hover.X, this.hover.Y - 20);
    else this.hideTip();
  }
}
