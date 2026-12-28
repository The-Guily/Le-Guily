/* Onglet « Direct ». Repris de SW/le_guily.html : seule la liaison Bluetooth a changé,
   elle passe maintenant par le programme Python. */
'use strict';

/* =========================================================================
 *  Constantes
 * ========================================================================= */
const WINDOW_S = 10;          /* fenêtre des graphiques (s) */
const KEEPALIVE_MS = 150;     /* renvoi de la commande de pilotage */

const STATES = {
  0: { name: 'Au repos',        s: '',         icon: '⏸', hint: 'Moteurs à l\'arrêt' },
  1: { name: 'En équilibre',    s: 'good',     icon: '✓', hint: 'La régulation tient le robot debout' },
  2: { name: 'Chute détectée',  s: 'critical', icon: '!', hint: 'Angle hors limites, moteurs coupés' },
  3: { name: 'Défaut',          s: 'critical', icon: '✕', hint: 'Un module signale une erreur' },
  4: { name: 'Batterie faible', s: 'warning',  icon: '!', hint: 'Pense à recharger' },
};


/* =========================================================================
 *  Réglages (mémorisés dans le navigateur)
 * ========================================================================= */
const settings = { cells: 3, wheelDiam: 65, wheelbase: 150 };
try { Object.assign(settings, JSON.parse(localStorage.getItem('lg-settings') || '{}')); } catch (e) {}
function saveSettings() { try { localStorage.setItem('lg-settings', JSON.stringify(settings)); } catch (e) {} }

$('setCells').value = settings.cells;
$('setWheel').value = settings.wheelDiam;
$('setBase').value = settings.wheelbase;
$('setCells').onchange = (e) => { settings.cells = +e.target.value; saveSettings(); textDirty = true; };
$('setWheel').onchange = (e) => { settings.wheelDiam = Math.max(10, +e.target.value || 65); saveSettings(); if (view3d.ok) view3d.build(); };
$('setBase').onchange = (e) => { settings.wheelbase = Math.max(20, +e.target.value || 150); saveSettings(); if (view3d.ok) view3d.build(); };

/* =========================================================================
 *  Thème
 * ========================================================================= */
const themes = ['auto', 'light', 'dark'];
let theme = 'auto';
try { theme = localStorage.getItem('lg-theme') || 'auto'; } catch (e) {}
function applyTheme() {
  if (theme === 'auto') document.documentElement.removeAttribute('data-theme');
  else document.documentElement.setAttribute('data-theme', theme);
  $('btnTheme').title = 'Thème : ' + { auto: 'automatique', light: 'clair', dark: 'sombre' }[theme];
  refreshColors();
}
$('btnTheme').onclick = () => {
  theme = themes[(themes.indexOf(theme) + 1) % themes.length];
  try { localStorage.setItem('lg-theme', theme); } catch (e) {}
  applyTheme();
};
let C = {};
function refreshColors() {
  const cs = getComputedStyle(document.documentElement);
  for (const k of ['surface', 'surface-2', 'ink', 'ink-2', 'muted', 'grid', 'axis', 's1', 's2', 's3', 's4', 's5', 's6', 'accent', 'accent-soft',
                   'good', 'warning', 'critical', 'robot-chassis', 'robot-stroke', 'robot-head', 'robot-eye', 'tire', 'rim'])
    C[k] = cs.getPropertyValue('--' + k).trim();
  if (typeof view3d !== 'undefined' && view3d.ok) view3d.applyColors();
  document.dispatchEvent(new Event('colors'));   /* les graphiques des autres onglets se redessinent */
}
matchMedia('(prefers-color-scheme: dark)').addEventListener('change', refreshColors);

/* =========================================================================
 *  Journal
 * ========================================================================= */
const ICONS = { info: 'ℹ', ok: '✓', warn: '!', err: '✕', cmd: '➜' };
/* show : dans le journal de cette page. log : pareil, et gardé dans l'onglet Logs. */
const LOG_LEVEL = { info: 'inf', ok: 'inf', cmd: 'inf', warn: 'wrn', err: 'err' };
function log(type, msg) {
  show(type, msg);
  api('/api/logs', { level: LOG_LEVEL[type], message: msg }).catch(() => {});
}
function show(type, msg) {
  const li = document.createElement('li');
  li.dataset.t = type;
  const t = new Date().toLocaleTimeString('fr-FR');
  li.innerHTML = `<time>${t}</time><span class="ic">${ICONS[type] || 'ℹ'}</span><span></span>`;
  li.lastChild.textContent = msg;
  const ul = $('log');
  ul.prepend(li);
  while (ul.children.length > 120) ul.lastChild.remove();
}
$('logClear').onclick = () => { $('log').innerHTML = ''; };

/* =========================================================================
 *  Données reçues
 * ========================================================================= */
const T = { angle: 0, gyro: 0, setpoint: 0, vl: 0, vr: 0, ml: 0, mr: 0, mv: null, state: null, seq: null, loopUs: null };
let hasFull = false;
let lastRaw = null;
let lastFrame = null;
const stats = {};
const odo = {};
const battHist = [];     /* [t, mV] pour la tendance */

function resetSession() {
  Object.assign(T, { angle: 0, gyro: 0, setpoint: 0, vl: 0, vr: 0, ml: 0, mr: 0, mv: null, state: null, seq: null, loopUs: null });
  hasFull = false; lastRaw = null; lastFrame = null;
  Object.assign(stats, { times: [], lost: 0, received: 0, lastSeq: null, lastT: null, connectedAt: null,
                         angleMin: null, angleMax: null, mvMin: null, shortWarned: false });
  resetOdo();
  battHist.length = 0;
  charts.forEach((c) => c.clear());
  textDirty = true;
}
function resetOdo() {
  Object.assign(odo, { x: 0, y: 0, th: 0, dist: 0, dl: 0, dr: 0, path: 0, trail: [[0, 0]] });
}

/* Décodage d'une trame (voir tableau du protocole) */
function parseFrame(dv) {
  if (dv.byteLength >= 20) {
    return {
      full: true,
      angle: dv.getInt16(0, true) / 100,
      gyro: dv.getInt16(2, true) / 10,
      setpoint: dv.getInt16(4, true) / 100,
      vl: dv.getInt16(6, true),
      vr: dv.getInt16(8, true),
      ml: dv.getInt16(10, true),
      mr: dv.getInt16(12, true),
      mv: dv.getUint16(14, true),
      state: dv.getUint8(16),
      seq: dv.getUint8(17),
      loopUs: dv.getUint16(18, true),
    };
  }
  if (dv.byteLength >= 4) return { full: false, mv: dv.getInt32(0, true) };
  if (dv.byteLength >= 2) return { full: false, mv: dv.getUint16(0, true) };
  return null;
}

function onFrame(dv) {
  const f = parseFrame(dv);
  if (!f) return;
  const now = performance.now() / 1000;
  lastRaw = new Uint8Array(dv.buffer, dv.byteOffset, dv.byteLength).slice();
  lastFrame = f;

  stats.times.push(now);
  while (stats.times.length && stats.times[0] < now - 1) stats.times.shift();

  if (f.mv != null && f.mv > 0) {
    T.mv = f.mv;
    stats.mvMin = stats.mvMin == null ? f.mv : Math.min(stats.mvMin, f.mv);
    battHist.push([now, f.mv]);
    while (battHist.length && battHist[0][0] < now - 60) battHist.shift();
  }

  if (f.full) {
    if (stats.lastSeq != null) {
      const gap = (f.seq - stats.lastSeq + 256) % 256;
      if (gap > 1) stats.lost += gap - 1;
    }
    stats.lastSeq = f.seq;
    stats.received++;

    const dt = stats.lastT == null ? 0 : Math.min(now - stats.lastT, 0.5);
    integrateOdo(f.vl, f.vr, dt);

    if (T.state !== f.state && STATES[f.state]) log(f.state === 1 ? 'ok' : (STATES[f.state].s ? 'warn' : 'info'), 'État : ' + STATES[f.state].name);
    Object.assign(T, f);
    hasFull = true;
    stats.angleMin = stats.angleMin == null ? f.angle : Math.min(stats.angleMin, f.angle);
    stats.angleMax = stats.angleMax == null ? f.angle : Math.max(stats.angleMax, f.angle);

    chAngle.push(now, [f.angle, f.setpoint]);
    chMotor.push(now, [f.ml / 10, f.mr / 10]);
    chSpeed.push(now, [f.vl / 1000, f.vr / 1000]);
  } else if (!stats.shortWarned) {
    stats.shortWarned = true;
    log('warn', `Trame de ${dv.byteLength} octets : seule la batterie est lue (voir « Protocole »).`);
  }
  stats.lastT = now;
  textDirty = true;
}

/* Odométrie : position estimée à partir des vitesses des roues */
function integrateOdo(vl, vr, dt) {
  if (dt <= 0) return;
  const v = (vl + vr) / 2;                       /* mm/s */
  const w = (vr - vl) / settings.wheelbase;      /* rad/s */
  odo.th += w * dt;
  odo.x += (v * dt * Math.cos(odo.th)) / 1000;   /* m */
  odo.y += (v * dt * Math.sin(odo.th)) / 1000;
  odo.dist += v * dt;                            /* mm, signé (animation des roues) */
  odo.dl += vl * dt;
  odo.dr += vr * dt;
  odo.path += Math.abs(v * dt) / 1000;           /* m parcourus */
  const last = odo.trail[odo.trail.length - 1];
  if (Math.hypot(odo.x - last[0], odo.y - last[1]) > 0.01) {
    odo.trail.push([odo.x, odo.y]);
    if (odo.trail.length > 4000) odo.trail.shift();
  }
}

/* =========================================================================
 *  Liaison : Python tient le Bluetooth, la page reçoit les trames par le flux
 * ========================================================================= */
let mode = 'off';   /* off | connecting | ble | demo */

function setMode(m) {
  mode = m;
  $('btnDemo').disabled = m === 'ble' || m === 'connecting';
  $('btnDemo').textContent = m === 'demo' ? 'Quitter la démo' : 'Mode démo';
  $('robotSub').textContent = m === 'demo' ? 'données simulées' : '';
  textDirty = true;
}

/* appelé par app.js quand la liaison Bluetooth change */
function onBleState(state) {
  if (state === 'on') {
    if (mode === 'demo') demo.stop();
    resetSession();
    stats.connectedAt = performance.now() / 1000;
    setMode('ble');
  } else if (state === 'connecting') {
    if (mode === 'demo') demo.stop();
    setMode('connecting');
  } else if (mode === 'ble' || mode === 'connecting') {
    tx.queue.length = 0; tx.drive = null;
    setMode('off');
  }
}

/* ---------- Envoi des commandes (une écriture à la fois) ---------- */
const tx = { busy: false, queue: [], drive: null };
const toHex = (bytes) => Array.from(bytes, (b) => b.toString(16).padStart(2, '0')).join('');

function sendCmd(bytes, isDrive) {
  $('cmdHex').textContent = toHex(bytes).toUpperCase().match(/../g).join(' ');
  if (mode === 'demo') {
    demo.apply(bytes);
    if (bytes[0] === 0x02) log('cmd', 'Arrêt d\'urgence (démo)');
    return;
  }
  if (mode !== 'ble') return;
  if (isDrive) tx.drive = bytes; else tx.queue.push(bytes);
  pump();
}

async function pump() {
  if (tx.busy || mode !== 'ble') return;
  let next = tx.queue.shift();
  if (!next && tx.drive) { next = tx.drive; tx.drive = null; }
  if (!next) return;
  tx.busy = true;
  try {
    await api('/api/ble/command', { hex: toHex(next) });
    if (next[0] === 0x02) log('cmd', 'Arrêt d\'urgence envoyé');
  } catch (err) {
    const what = next[0] === 0x02 ? 'Arrêt d\'urgence NON envoyé' : 'Commande non envoyée';
    log('err', `${what} : ${err.message}`);
    if (next[0] === 0x02) toast(what, 'err');
  } finally {
    tx.busy = false;
    pump();
  }
}

/* =========================================================================
 *  Pilotage (clavier + boutons)
 * ========================================================================= */
const keys = { up: false, down: false, left: false, right: false };
const KEYMAP = {
  ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right',
  KeyW: 'up', KeyS: 'down', KeyA: 'left', KeyD: 'right',   /* KeyW/KeyA = Z/Q sur AZERTY */
};
let drive = { fwd: 0, turn: 0 };

const int8 = (v) => (Math.round(v) + 256) % 256;

function updateDrive(force) {
  const max = +$('maxSpeed').value;
  const fwd = ((keys.up ? 1 : 0) - (keys.down ? 1 : 0)) * max;
  const turn = ((keys.right ? 1 : 0) - (keys.left ? 1 : 0)) * max;
  document.querySelectorAll('#dpad [data-k]').forEach((el) => el.classList.toggle('on', keys[el.dataset.k]));
  if (!force && fwd === drive.fwd && turn === drive.turn) return;
  drive = { fwd, turn };
  $('cmdFwd').textContent = fwd;
  $('cmdTurn').textContent = turn;
  $('joyDot').style.transform = `translate(${(turn / 100) * 38}px, ${(-fwd / 100) * 38}px)`;
  sendCmd(new Uint8Array([0x01, int8(fwd), int8(turn)]), true);
}

setInterval(() => { if ((drive.fwd || drive.turn) && (mode === 'ble' || mode === 'demo')) updateDrive(true); }, KEEPALIVE_MS);

function sendStop(silent) {
  keys.up = keys.down = keys.left = keys.right = false;
  tx.drive = null;
  drive = { fwd: 0, turn: 0 };
  $('cmdFwd').textContent = 0; $('cmdTurn').textContent = 0;
  $('joyDot').style.transform = '';
  document.querySelectorAll('#dpad [data-k]').forEach((el) => el.classList.remove('on'));
  $('balance').checked = false;
  if (mode === 'off') {
    if (!silent) { log('err', 'Arrêt d\'urgence NON envoyé : aucun robot connecté en Bluetooth.'); toast('Arrêt NON envoyé : pas de liaison Bluetooth', 'err'); }
    return;
  }
  sendCmd(new Uint8Array([0x02]), false);
}

function isTyping(e) { return /^(INPUT|SELECT|TEXTAREA)$/.test(e.target.tagName) && e.target.type !== 'range' && e.target.type !== 'checkbox'; }

window.addEventListener('keydown', (e) => {
  if (isTyping(e)) return;
  if (e.code === 'Space') { e.preventDefault(); if (!e.repeat) sendStop(); return; }
  if (tab !== 'direct') return;   /* le pilotage ne marche que dans son onglet, l'arrêt partout */
  if (e.code === 'KeyB' && !e.repeat) { $('balance').click(); return; }
  const k = KEYMAP[e.code];
  if (!k) return;
  e.preventDefault();
  if (!keys[k]) { keys[k] = true; updateDrive(); }
});
window.addEventListener('keyup', (e) => {
  const k = KEYMAP[e.code];
  if (!k || !keys[k]) return;
  keys[k] = false;
  updateDrive();
});
function releaseKeys() { keys.up = keys.down = keys.left = keys.right = false; updateDrive(); }
window.addEventListener('blur', releaseKeys);

document.querySelectorAll('#dpad [data-k]').forEach((el) => {
  const k = el.dataset.k;
  el.addEventListener('pointerdown', (e) => { e.preventDefault(); el.setPointerCapture(e.pointerId); keys[k] = true; updateDrive(); });
  const up = () => { keys[k] = false; updateDrive(); };
  el.addEventListener('pointerup', up);
  el.addEventListener('pointercancel', up);
});
$('keyStop').onclick = () => sendStop();
$('btnStop').onclick = () => sendStop();
$('maxSpeed').oninput = (e) => { $('maxLbl').textContent = e.target.value; updateDrive(); };
$('balance').onchange = (e) => {
  sendCmd(new Uint8Array([0x03, e.target.checked ? 1 : 0]), false);
  log('cmd', e.target.checked ? 'Équilibre activé' : 'Équilibre désactivé');
};

/* =========================================================================
 *  Mode démo : simule le robot et fabrique de vraies trames de 20 octets
 * ========================================================================= */
const demo = {
  timer: null,
  start() {
    Object.assign(this, { fwd: 0, turn: 0, balance: true, t: 0, v: 0, w: 0, angle: 0, mv: 12300, seq: 0 });
    $('balance').checked = true;
    resetSession();
    stats.connectedAt = performance.now() / 1000;
    setMode('demo');
    log('ok', 'Mode démo lancé : pilote avec les flèches du clavier !');
    this.timer = setInterval(() => this.step(0.05), 50);
  },
  stop() {
    clearInterval(this.timer);
    this.timer = null;
    log('info', 'Mode démo arrêté');
    setMode('off');
  },
  apply(b) {
    if (b[0] === 0x01) { this.fwd = (b[1] << 24) >> 24; this.turn = (b[2] << 24) >> 24; }
    else if (b[0] === 0x02) { this.fwd = this.turn = 0; this.balance = false; }
    else if (b[0] === 0x03) { this.balance = b[1] === 1; }
  },
  step(dt) {
    const B = settings.wheelbase;
    let ml = 0, mr = 0, sp = 0, gyro = 0, state;
    this.t += dt;
    if (!this.balance) {
      this.v *= 0.8; this.w *= 0.8;
      const a = this.angle * 0.8;
      gyro = (a - this.angle) / dt; this.angle = a;
      state = 0;
    } else {
      const tv = (this.fwd / 100) * 700;
      const tw = -(this.turn / 100) * 2.2;   /* virage à droite = rotation horaire */
      const acc = (tv - this.v) * 2.2;
      this.v += acc * dt;
      this.w += (tw - this.w) * 4 * dt;
      sp = Math.max(-12, Math.min(12, acc * 0.01 + this.v * 0.008));
      const a = sp + Math.sin(this.t * 2.1) * 0.6 + Math.sin(this.t * 7.3) * 0.25 + (Math.random() - 0.5) * 0.3;
      gyro = (a - this.angle) / dt; this.angle = a;
      const base = this.v + this.angle * 40;
      ml = base - this.w * 120; mr = base + this.w * 120;
      state = this.mv < 9900 ? 4 : 1;
    }
    const vl = this.v - (this.w * B) / 2;
    const vr = this.v + (this.w * B) / 2;
    this.mv = Math.max(9600, this.mv - 0.05 - ((Math.abs(ml) + Math.abs(mr)) / 1000) * 0.12);
    this.seq = (this.seq + 1) & 255;
    if (Math.random() < 0.012) return;   /* trame "perdue" pour l'exemple */

    const i16 = (v) => Math.max(-32768, Math.min(32767, Math.round(v)));
    const dv = new DataView(new ArrayBuffer(20));
    dv.setInt16(0, i16(this.angle * 100), true);
    dv.setInt16(2, i16(gyro * 10), true);
    dv.setInt16(4, i16(sp * 100), true);
    dv.setInt16(6, i16(vl), true);
    dv.setInt16(8, i16(vr), true);
    dv.setInt16(10, i16(Math.max(-1000, Math.min(1000, ml))), true);
    dv.setInt16(12, i16(Math.max(-1000, Math.min(1000, mr))), true);
    dv.setUint16(14, Math.round(this.mv + (Math.random() - 0.5) * 8), true);
    dv.setUint8(16, state);
    dv.setUint8(17, this.seq);
    dv.setUint16(18, Math.round(210 + Math.random() * 40), true);
    onFrame(dv);
  },
};
$('btnDemo').onclick = () => (mode === 'demo' ? demo.stop() : demo.start());

/* =========================================================================
 *  Graphiques (canvas, survol avec réticule + infobulle)
 * ========================================================================= */
function niceStep(range) {
  const raw = range / 4;
  const p = Math.pow(10, Math.floor(Math.log10(raw)));
  const n = raw / p;
  return (n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10) * p;
}

class LineChart {
  constructor(id, opts) {
    this.cv = $(id);
    this.ctx = this.cv.getContext('2d');
    this.wrap = this.cv.parentElement;
    this.tip = this.wrap.querySelector('.tip');
    Object.assign(this, opts);
    this.data = [];
    this.hoverX = null;
    new ResizeObserver(() => this.resize()).observe(this.wrap);
    this.resize();
    const move = (x) => { this.hoverX = x; };
    this.cv.addEventListener('pointermove', (e) => move(e.offsetX));
    this.cv.addEventListener('pointerleave', () => { this.hoverX = null; this.tip.style.display = 'none'; });
  }
  resize() {
    const r = this.wrap.getBoundingClientRect();
    const dpr = window.devicePixelRatio || 1;
    this.w = r.width; this.h = r.height;
    this.cv.width = Math.max(1, r.width * dpr);
    this.cv.height = Math.max(1, r.height * dpr);
    this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  }
  push(t, v) {
    this.data.push({ t, v });
    while (this.data.length && this.data[0].t < t - WINDOW_S - 1) this.data.shift();
  }
  clear() { this.data = []; }
  draw(now) {
    const { ctx, w, h } = this;
    const L = 46, R = 12, Tp = 10, Bt = 24;
    const pw = w - L - R, ph = h - Tp - Bt;
    ctx.clearRect(0, 0, w, h);
    if (pw <= 0 || ph <= 0) return;

    /* échelle verticale : minimum fixe, s'élargit si besoin, symétrique autour de 0 */
    let m = this.minRange;
    for (const d of this.data) for (const v of d.v) m = Math.max(m, Math.abs(v));
    const step = niceStep(2 * m);
    const hi = Math.ceil(m / step) * step, lo = -hi;
    const y = (v) => Tp + (1 - (v - lo) / (hi - lo)) * ph;
    const x = (t) => L + (1 - (now - t) / WINDOW_S) * pw;

    /* grille + graduations */
    ctx.font = '11px system-ui, -apple-system, "Segoe UI", sans-serif';
    ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
    for (let v = lo; v <= hi + 1e-9; v += step) {
      const yy = Math.round(y(v)) + 0.5;
      ctx.strokeStyle = Math.abs(v) < 1e-9 ? C.axis : C.grid;
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(L, yy); ctx.lineTo(L + pw, yy); ctx.stroke();
      ctx.fillStyle = C.muted;
      ctx.fillText(+v.toFixed(this.dec) + '', L - 8, yy);
    }
    ctx.textAlign = 'center'; ctx.textBaseline = 'top';
    for (let s = 0; s <= WINDOW_S; s += 2) {
      ctx.fillStyle = C.muted;
      ctx.textAlign = s === 0 ? 'right' : 'center';
      ctx.fillText(s === 0 ? 'maintenant' : '−' + s + ' s', x(now - s) + (s === 0 ? R - 2 : 0), Tp + ph + 7);
    }

    /* courbes */
    ctx.save();
    ctx.beginPath(); ctx.rect(L, Tp - 2, pw, ph + 4); ctx.clip();
    ctx.lineJoin = 'round'; ctx.lineCap = 'round'; ctx.lineWidth = 2;
    this.series.forEach((s, i) => {
      ctx.strokeStyle = C[s.color];
      ctx.setLineDash(s.dash ? [6, 5] : []);
      ctx.beginPath();
      this.data.forEach((d, j) => { const X = x(d.t), Y = y(d.v[i]); j ? ctx.lineTo(X, Y) : ctx.moveTo(X, Y); });
      ctx.stroke();
    });
    ctx.setLineDash([]);
    ctx.restore();

    /* survol */
    if (this.hoverX != null && this.data.length && this.hoverX >= L && this.hoverX <= L + pw) {
      const tq = now - (1 - (this.hoverX - L) / pw) * WINDOW_S;
      let best = this.data[0];
      for (const d of this.data) if (Math.abs(d.t - tq) < Math.abs(best.t - tq)) best = d;
      const X = x(best.t);
      ctx.strokeStyle = C.axis; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(Math.round(X) + 0.5, Tp); ctx.lineTo(Math.round(X) + 0.5, Tp + ph); ctx.stroke();
      this.series.forEach((s, i) => {
        ctx.beginPath(); ctx.arc(X, y(best.v[i]), 4.5, 0, Math.PI * 2);
        ctx.fillStyle = C[s.color]; ctx.fill();
        ctx.lineWidth = 2; ctx.strokeStyle = C.surface; ctx.stroke();
      });
      this.tip.innerHTML = `<div class="t">il y a ${(now - best.t).toFixed(1)} s</div>` +
        this.series.map((s, i) => `<div class="r"><i class="sw" style="background:${C[s.color]}"></i>${s.label}<b>${best.v[i].toFixed(this.dec)} ${this.unit}</b></div>`).join('');
      this.tip.style.display = 'block';
      const tw = this.tip.offsetWidth;
      this.tip.style.left = (X + 14 + tw > w ? X - 14 - tw : X + 14) + 'px';
      this.tip.style.top = Tp + 'px';
    } else {
      this.tip.style.display = 'none';
    }
  }
}

const chAngle = new LineChart('chAngle', { series: [{ label: 'Angle', color: 's1' }, { label: 'Consigne', color: 's2', dash: true }], unit: '°', minRange: 5, dec: 1 });
const chMotor = new LineChart('chMotor', { series: [{ label: 'Gauche', color: 's1' }, { label: 'Droite', color: 's2' }], unit: '%', minRange: 20, dec: 0 });
const chSpeed = new LineChart('chSpeed', { series: [{ label: 'Gauche', color: 's1' }, { label: 'Droite', color: 's2' }], unit: 'm/s', minRange: 0.2, dec: 2 });
const charts = [chAngle, chMotor, chSpeed];

/* =========================================================================
 *  Carte de la trajectoire
 * ========================================================================= */
const map = { cv: $('map'), zoom: 160 /* px par mètre */ };
map.ctx = map.cv.getContext('2d');
new ResizeObserver(() => {
  const r = $('mapWrap').getBoundingClientRect(), dpr = window.devicePixelRatio || 1;
  map.w = r.width; map.h = r.height;
  map.cv.width = r.width * dpr; map.cv.height = r.height * dpr;
  map.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
}).observe($('mapWrap'));
$('zoomIn').onclick = () => { map.zoom = Math.min(800, map.zoom * 1.5); };
$('zoomOut').onclick = () => { map.zoom = Math.max(20, map.zoom / 1.5); };
$('mapReset').onclick = () => { resetOdo(); log('info', 'Trajectoire réinitialisée'); };

function drawMap() {
  const { ctx, w, h, zoom } = map;
  if (!w) return;
  ctx.clearRect(0, 0, w, h);
  const cx = w / 2 - odo.x * zoom, cy = h / 2 + odo.y * zoom;   /* centré sur le robot */
  const P = (px, py) => [cx + px * zoom, cy - py * zoom];

  /* quadrillage */
  let g = 0.5;
  while (g * zoom < 40) g *= 2;
  while (g * zoom > 160) g /= 2;
  $('gridLbl').textContent = g >= 1 ? g + ' m' : Math.round(g * 100) + ' cm';
  ctx.strokeStyle = C.grid; ctx.lineWidth = 1;
  const x0 = Math.floor((-cx) / (g * zoom)) * g * zoom + cx;
  for (let X = x0; X < w; X += g * zoom) { ctx.beginPath(); ctx.moveTo(Math.round(X) + .5, 0); ctx.lineTo(Math.round(X) + .5, h); ctx.stroke(); }
  const y0 = Math.floor((-cy) / (g * zoom)) * g * zoom + cy;
  for (let Y = y0; Y < h; Y += g * zoom) { ctx.beginPath(); ctx.moveTo(0, Math.round(Y) + .5); ctx.lineTo(w, Math.round(Y) + .5); ctx.stroke(); }

  /* point de départ */
  const [sx, sy] = P(0, 0);
  ctx.fillStyle = C['accent-soft']; ctx.beginPath(); ctx.arc(sx, sy, 9, 0, Math.PI * 2); ctx.fill();
  ctx.strokeStyle = C.s1; ctx.lineWidth = 2; ctx.stroke();

  /* trace */
  ctx.strokeStyle = C.s1; ctx.lineWidth = 2; ctx.lineJoin = 'round'; ctx.lineCap = 'round';
  ctx.beginPath();
  odo.trail.forEach(([px, py], i) => { const [X, Y] = P(px, py); i ? ctx.lineTo(X, Y) : ctx.moveTo(X, Y); });
  ctx.lineTo(...P(odo.x, odo.y));
  ctx.stroke();

  /* robot (flèche) */
  ctx.save();
  ctx.translate(w / 2, h / 2);
  ctx.rotate(-odo.th);
  ctx.beginPath(); ctx.moveTo(14, 0); ctx.lineTo(-9, 9); ctx.lineTo(-4, 0); ctx.lineTo(-9, -9); ctx.closePath();
  ctx.fillStyle = C.ink; ctx.fill();
  ctx.lineWidth = 2; ctx.strokeStyle = C.surface; ctx.stroke();
  ctx.restore();
}

/* =========================================================================
 *  Rendu du robot (SVG)
 * ========================================================================= */
const disp = { angle: 0, sp: 0, dist: 0, v: 0, yaw: 0 };
const ticksG = $('groundTicks');
for (let i = 0; i < 16; i++) {
  const l = document.createElementNS('http://www.w3.org/2000/svg', 'line');
  l.setAttribute('class', 'tick');
  l.setAttribute('x1', i * 40); l.setAttribute('x2', i * 40 - 12);
  l.setAttribute('y1', 264); l.setAttribute('y2', 280);
  ticksG.appendChild(l);
}
let blinkUntil = 0, nextBlink = 0;

function drawRobot(dt, nowMs) {
  const live = mode === 'ble' || mode === 'demo';
  const k =Math.min(1, dt * 12);
  disp.angle += ((hasFull ? T.angle : 0) - disp.angle) * k;
  disp.sp += ((hasFull ? T.setpoint : 0) - disp.sp) * k;
  disp.dist += (odo.dist - disp.dist) * Math.min(1, dt * 10);

  /* le robot avance/recule dans la scène (effet caméra qui suit) */
  disp.v += ((hasFull && live ? (T.vl + T.vr) / 2 : 0) - disp.v) * Math.min(1, dt * 3);
  disp.yaw += ((hasFull && live ? (T.vr - T.vl) / settings.wheelbase : 0) - disp.yaw) * Math.min(1, dt * 6);
  const shift = Math.max(-100, Math.min(100, disp.v * 0.22));
  $('robotGroup').setAttribute('transform', `translate(${shift.toFixed(1)} 0)`);
  const dust = $('dust');
  dust.style.opacity = Math.min(1, Math.abs(disp.v) / 250).toFixed(2);
  dust.setAttribute('transform', disp.v >= 0 ? '' : 'translate(480 0) scale(-1 1)');
  const ti = $('turnIcon');
  ti.textContent = disp.yaw > 0 ? '↶' : '↷';
  ti.style.opacity = Math.min(1, Math.abs(disp.yaw) / 0.8).toFixed(2);

  const a = Math.max(-90, Math.min(90, disp.angle));
  $('robotBody').setAttribute('transform', `rotate(${a.toFixed(2)} 240 230)`);

  /* roue et sol : 32 px de rayon à l'écran = rayon réel de la roue */
  const rMm = settings.wheelDiam / 2;
  const pxPerMm = 32 / rMm;
  $('spokes').setAttribute('transform', `rotate(${((disp.dist / rMm) * 180 / Math.PI).toFixed(1)})`);
  const off = (((-disp.dist * pxPerMm) % 40) + 40) % 40;
  ticksG.setAttribute('transform', `translate(${off.toFixed(1)} 0)`);

  /* arc d'angle */
  const R = 120, rad = (a * Math.PI) / 180;
  const ex = 240 + R * Math.sin(rad), ey = 230 - R * Math.cos(rad);
  $('angleArc').setAttribute('d', Math.abs(a) < 0.05 ? '' : `M240 ${230 - R} A${R} ${R} 0 0 ${a > 0 ? 1 : 0} ${ex.toFixed(1)} ${ey.toFixed(1)}`);
  const mid = rad / 2;
  const lab = $('arcLabel');
  lab.setAttribute('x', (240 + (R + 14) * Math.sin(mid) + (a >= 0 ? 4 : -40)).toFixed(1));
  lab.setAttribute('y', (230 - (R + 14) * Math.cos(mid)).toFixed(1));
  lab.textContent = hasFull ? (a >= 0 ? '+' : '') + a.toFixed(1) + '°' : '';

  const spr = (Math.max(-90, Math.min(90, disp.sp)) * Math.PI) / 180;
  const sl = $('setpointLine');
  sl.setAttribute('x2', (240 + 170 * Math.sin(spr)).toFixed(1));
  sl.setAttribute('y2', (230 - 170 * Math.cos(spr)).toFixed(1));
  sl.style.display = hasFull ? '' : 'none';

  /* visage */
  const fallen = T.state === 2 || T.state === 3;
  $('eyesOpen').style.display = live && !fallen ? '' : 'none';
  $('eyesClosed').style.display = live ? 'none' : '';
  $('eyesX').style.display = live && fallen ? '' : 'none';
  $('zzz').style.display = live ? 'none' : '';
  $('sleepMsg').classList.toggle('hide', live);
  if (nowMs > nextBlink) { blinkUntil = nowMs + 130; nextBlink = nowMs + 2500 + Math.random() * 3000; }
  const look = (drive.fwd / 100) * 3 + (drive.turn / 100) * 1.5;
  for (const id of ['eyeL', 'eyeR']) {
    const e = $(id);
    e.classList.toggle('blink', nowMs < blinkUntil);
    e.setAttribute('transform', `translate(${look.toFixed(1)} 0)`);
  }

  /* LED + batterie du dessin */
  const st = STATES[T.state];
  const ledOn = live && (Math.floor(nowMs / 500) % 2 === 0 || T.state === 1);
  $('led').setAttribute('fill', !live ? 'var(--muted)' : st && st.s ? `var(--${st.s})` : ledOn ? 'var(--good)' : 'var(--muted)');
  const pct = battPct();
  $('packFill').setAttribute('width', pct == null ? 0 : (36 * pct) / 100);
  $('packFill').setAttribute('fill', `var(--${battLevel(pct).s || 'muted'})`);
}

/* =========================================================================
 *  Batterie : estimation de la charge d'après la tension d'un élément LiPo
 * ========================================================================= */
const LIION = [[3.30, 0], [3.50, 5], [3.60, 10], [3.70, 30], [3.75, 45], [3.80, 55], [3.90, 70], [4.00, 82], [4.10, 92], [4.20, 100]];
function battPct() {
  if (T.mv == null) return null;
  const v = T.mv / 1000 / settings.cells;
  if (v <= LIION[0][0]) return 0;
  for (let i = 1; i < LIION.length; i++) {
    if (v <= LIION[i][0]) {
      const [v0, p0] = LIION[i - 1], [v1, p1] = LIION[i];
      return p0 + ((v - v0) / (v1 - v0)) * (p1 - p0);
    }
  }
  return 100;
}
function battLevel(p) {
  if (p == null) return { s: '', icon: '–', txt: 'En attente de données' };
  if (p >= 40) return { s: 'good', icon: '✓', txt: 'Bonne charge' };
  if (p >= 20) return { s: 'warning', icon: '!', txt: 'Charge moyenne' };
  return { s: 'critical', icon: '!', txt: 'Faible : recharge bientôt' };
}

/* =========================================================================
 *  Mise à jour des textes (10 fois par seconde max)
 * ========================================================================= */
let textDirty = true, lastText = 0;
const sign = (v, d) => (v > 0 ? '+' : v < 0 ? '−' : '') + Math.abs(v).toFixed(d);
const fmtDur = (s) => { s = Math.floor(s); const m = Math.floor(s / 60); return `${m}:${String(s % 60).padStart(2, '0')}`; };

function updateText(nowS) {
  /* robot */
  $('angleBig').innerHTML = hasFull ? `${sign(T.angle, 1)}<small>°</small>` : '--<small>°</small>';
  $('speedBig').innerHTML = hasFull ? `${sign((T.vl + T.vr) / 2000, 2)}<small>m/s</small>` : '--<small>m/s</small>';
  $('gyroBig').innerHTML = hasFull ? `${sign(T.gyro, 0)}<small>°/s</small>` : '--<small>°/s</small>';
  $('spVal').textContent = hasFull ? sign(T.setpoint, 1) + '°' : '--';
  $('angMin').textContent = stats.angleMin != null ? sign(stats.angleMin, 1) + '°' : '--';
  $('angMax').textContent = stats.angleMax != null ? sign(stats.angleMax, 1) + '°' : '--';
  $('motVal').textContent = hasFull ? `${Math.round(T.ml / 10)} % / ${Math.round(T.mr / 10)} %` : '--';

  /* batterie */
  $('cellsLabel').textContent = settings.cells + 'S LiPo';
  const p = battPct(), lvl = battLevel(p);
  $('battV').innerHTML = T.mv != null ? `${(T.mv / 1000).toFixed(2)}<small>V</small>` : '--<small>V</small>';
  $('battPct').textContent = p != null ? Math.round(p) + ' %' : '-- %';
  $('battGauge').style.width = (p || 0) + '%';
  $('battGauge').style.background = `var(--${lvl.s || 'muted'})`;
  const bs = $('battStatus');
  bs.dataset.s = lvl.s;
  bs.innerHTML = `<i>${lvl.icon}</i><span>${lvl.txt}</span>`;
  $('battMin').textContent = stats.mvMin != null ? (stats.mvMin / 1000).toFixed(2) + ' V' : '--';
  $('battCell').textContent = T.mv != null ? (T.mv / 1000 / settings.cells).toFixed(2) + ' V' : '--';
  if (battHist.length > 5 && battHist[battHist.length - 1][0] - battHist[0][0] > 5) {
    const [t0, v0] = battHist[0], [t1, v1] = battHist[battHist.length - 1];
    $('battTrend').textContent = sign(((v1 - v0) / (t1 - t0)) * 60, 0) + ' mV/min';
  } else $('battTrend').textContent = '--';

  /* état */
  const st = STATES[T.state];
  $('stateIcon').dataset.s = st ? st.s : '';
  $('stateIcon').textContent = st ? st.icon : (mode === 'off' ? 'z' : '…');
  $('stateName').textContent = st ? st.name : (mode === 'off' ? 'Endormi' : 'Inconnu');
  $('stateHint').textContent = st ? st.hint : (mode === 'off' ? 'Pas de connexion' : hasFull ? 'Code d\'état inconnu' : 'En attente de la télémétrie complète');

  /* tuiles */
  const v = (T.vl + T.vr) / 2 / 1000;
  $('tSpeed').innerHTML = hasFull ? `${sign(v, 2)}<small>m/s</small>` : '--<small>m/s</small>';
  $('tDist').innerHTML = `${odo.path.toFixed(2)}<small>m</small>`;
  const hd = (((odo.th * 180) / Math.PI) % 360 + 360) % 360;
  $('tHead').textContent = Math.round(hd);
  $('compass').style.transform = `rotate(${90 - hd}deg)`;
  const yaw = ((T.vr - T.vl) / settings.wheelbase) * 180 / Math.PI;
  $('tYaw').innerHTML = hasFull ? `${sign(yaw, 0)}<small>°/s</small>` : '--<small>°/s</small>';
  const live = mode === 'ble' || mode === 'demo';
  $('tHz').innerHTML = `${live ? stats.times.filter((t) => t > nowS - 1).length : '--'}<small>Hz</small>`;
  const tot = stats.received + stats.lost;
  $('tLost').innerHTML = `${tot ? ((stats.lost / tot) * 100).toFixed(1) : '--'}<small>%</small>`;
  $('tLostH').textContent = `${stats.lost} sur ${tot} attendues`;
  $('tLoop').innerHTML = `${T.loopUs != null ? T.loopUs : '--'}<small>µs</small>`;
  $('tUp').textContent = live && stats.connectedAt != null ? fmtDur(nowS - stats.connectedAt) : '--';
  $('tUpH').textContent = mode === 'demo' ? 'simulation' : mode === 'ble' ? links.ble.name : '—';

  /* dernière trame */
  if (lastRaw) {
    $('frameLen').textContent = lastRaw.length + ' octets';
    $('hex').innerHTML = Array.from(lastRaw, (b) => `<span>${b.toString(16).padStart(2, '0').toUpperCase()}</span>`).join('');
    const f = lastFrame;
    const rows = f.full ? [
      ['Angle', f.angle * 100, sign(f.angle, 2) + ' °'],
      ['Gyro', f.gyro * 10, sign(f.gyro, 1) + ' °/s'],
      ['Consigne', f.setpoint * 100, sign(f.setpoint, 2) + ' °'],
      ['Vitesse G', f.vl, f.vl + ' mm/s'],
      ['Vitesse D', f.vr, f.vr + ' mm/s'],
      ['Moteur G', f.ml, (f.ml / 10).toFixed(1) + ' %'],
      ['Moteur D', f.mr, (f.mr / 10).toFixed(1) + ' %'],
      ['Batterie', f.mv, (f.mv / 1000).toFixed(3) + ' V'],
      ['État', f.state, STATES[f.state] ? STATES[f.state].name : 'inconnu'],
      ['Compteur', f.seq, '#' + f.seq],
      ['Boucle', f.loopUs, f.loopUs + ' µs'],
    ] : [['Batterie', f.mv, (f.mv / 1000).toFixed(3) + ' V']];
    $('frameTable').innerHTML = rows.map(([n, r, v]) => `<tr><td>${n}</td><td class="r">${Math.round(r)}</td><td class="r">${v}</td></tr>`).join('');
  }
}

/* =========================================================================
 *  Vue 3D (Three.js) : le robot vu de haut, de 3/4
 *  Repère du robot : +x = avant, +y = haut, z = axe des roues. Unités : mètres.
 * ========================================================================= */
const view3d = { ok: false, follow: true, az: 2.0, el: 0.55, dist: 0.9 };

function init3D() {
  if (!window.THREE) return;
  const el = $('view3d');
  const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
  renderer.setPixelRatio(window.devicePixelRatio || 1);
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFSoftShadowMap;
  el.prepend(renderer.domElement);

  const scene = new THREE.Scene();
  const camera = new THREE.PerspectiveCamera(40, 16 / 10, 0.01, 60);

  /* lumières */
  scene.add(new THREE.HemisphereLight(0xffffff, 0x8a8a80, 0.8));
  const sun = new THREE.DirectionalLight(0xffffff, 0.7);
  sun.castShadow = true;
  sun.shadow.mapSize.set(1024, 1024);
  Object.assign(sun.shadow.camera, { left: -0.5, right: 0.5, top: 0.5, bottom: -0.5, near: 0.1, far: 8 });
  scene.add(sun, sun.target);

  /* sol : reçoit l'ombre + quadrillage de 10 cm */
  const ground = new THREE.Mesh(new THREE.PlaneGeometry(60, 60), new THREE.ShadowMaterial({ opacity: 0.2 }));
  ground.rotation.x = -Math.PI / 2;
  ground.receiveShadow = true;
  scene.add(ground);
  let grid = null;

  /* trajectoire au sol + point de départ */
  const MAXP = 4002;
  const trailGeo = new THREE.BufferGeometry();
  trailGeo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(MAXP * 3), 3));
  const trailMat = new THREE.LineBasicMaterial();
  const trail = new THREE.Line(trailGeo, trailMat);
  trail.position.y = 0.002;
  trail.frustumCulled = false;
  scene.add(trail);
  const startMat = new THREE.MeshBasicMaterial({ side: THREE.DoubleSide });
  const start = new THREE.Mesh(new THREE.RingGeometry(0.03, 0.042, 40), startMat);
  start.rotation.x = -Math.PI / 2;
  start.position.y = 0.003;
  scene.add(start);

  /* matériaux du robot (couleurs reprises du thème) */
  const M = {
    chassis: new THREE.MeshStandardMaterial({ roughness: 0.55 }),
    head: new THREE.MeshStandardMaterial({ roughness: 0.35 }),
    eye: new THREE.MeshBasicMaterial(),
    board: new THREE.MeshStandardMaterial({ roughness: 0.7 }),
    chip: new THREE.MeshStandardMaterial({ roughness: 0.4 }),
    pack: new THREE.MeshStandardMaterial({ roughness: 0.5 }),
    tire: new THREE.MeshStandardMaterial({ roughness: 0.95 }),
    rim: new THREE.MeshStandardMaterial({ roughness: 0.35, metalness: 0.4 }),
    led: new THREE.MeshBasicMaterial(),
  };

  const robot = new THREE.Group();
  scene.add(robot);
  let body, wheelL, wheelR, eyes = [], led, wheelR_m = 0.0325;

  function box(w, h, d, mat, x, y, z) {
    const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    return m;
  }

  /* ======================================================================
   *  Modèle 3D détaillé de Le-Guily
   *  Repris de Meca/Le-Guily en 3D.html (même géométrie, mêmes couleurs).
   *
   *  Le modèle est dessiné en MILLIMÈTRES dans le repère de la page Meca :
   *    +z = avant du robot, +y = haut, x = axe des roues,
   *    axe des roues à 35 mm du sol, roues à ±90 mm du centre.
   *  build() le convertit ensuite dans le repère de cette page
   *  (MÈTRES, +x = avant, z = axe des roues).
   * ====================================================================== */
  const BRAS_DEPLOYE = false;   /* true : bras tendu vers l'avant ; false : replié le long du flanc */
  let epaule = null, coude = null;          /* articulations du bras (remplies par build) */
  let brasPos = BRAS_DEPLOYE ? 1 : 0;       /* position affichée : 0 = replié, 1 = déployé */
  let brasCible = brasPos;                  /* position demandée par le bouton */
  const AXE_MM = 35;            /* hauteur de l'axe des roues dans le modèle (mm) */
  const DEMI_VOIE_MM = 90;      /* distance centre du robot -> milieu d'une roue (mm) */
  const ROUE_MODELE_MM = 70;    /* diamètre des roues dessinées dans le modèle (mm) */

  /* matOeil et matLed : matériaux de la page, recolorés à chaque image par draw() */
  function modeleLeGuily(matOeil, matLed) {
    const T = THREE, PI = Math.PI;   /* T local : ne touche pas à l'objet T des mesures */

    /* ---- matériaux ---- */
    const mat = (c, r = .6, m = 0, o = {}) => new T.MeshStandardMaterial(Object.assign({ color: c, roughness: r, metalness: m }, o));
    const M = {
      shell: mat(0xe9ebee, .42), shellD: mat(0xe9ebee, .42, 0, { side: T.DoubleSide }), hatch: mat(0xd3d8de, .5),
      deck: mat(0x2a2f37, .65), acc: mat(0xff5a1f, .35, .35), alu: mat(0xb2b8c0, .35, .55), steel: mat(0x9097a0, .3, .65),
      dark: mat(0x1c1f24, .7), tire: mat(0x141518, .92), tpu: mat(0x2b2f36, .85), tpuD: mat(0x2b2f36, .85, 0, { side: T.DoubleSide }),
      pcb: mat(0x14171b, .5), blue: mat(0x1d3f7a, .5), white: mat(0xf1f0ea, .7), nylon: mat(0xe6e0cf, .6),
      led: mat(0xff5a1f, .4, 0, { emissive: 0xff5a1f, emissiveIntensity: 1 }),
      ledD: mat(0xff5a1f, .4, 0, { emissive: 0xff5a1f, emissiveIntensity: 1, side: T.DoubleSide }),
      red: mat(0xc8312b, .55, 0, { emissive: 0xff2a10, emissiveIntensity: .8 }), green: mat(0x1f8a4c, .6),
      yel: mat(0xf2c230, .5), sblue: mat(0x2f6fd6, .5),
      wY: mat(0xf2c230, .6), wG: mat(0x2fae5c, .6), wB: mat(0x2f6fd6, .6), wR: mat(0xd6332b, .6), wK: mat(0x1a1a1a, .6),
      glass: mat(0x0b0f14, .08, .3, { transparent: true, opacity: .5 }),
    };
    const tex = (w, h, draw) => { const c = document.createElement('canvas'); c.width = w; c.height = h; draw(c.getContext('2d'), w, h); const t = new T.CanvasTexture(c); t.anisotropy = 4; return t; };

    /* ---- petites fonctions de construction (identiques à la page Meca) ---- */
    const reg = (o) => { o.castShadow = true; o.receiveShadow = true; return o; };
    const put = (geo, m, x, y, z, k, g) => { const o = new T.Mesh(geo, m); o.position.set(x, y, z); reg(o); g.add(o); return o; };
    const box = (w, h, d, m, x, y, z, k, g) => put(new T.BoxGeometry(w, h, d), m, x, y, z, k, g);
    const cyl = (ax, r, l, m, x, y, z, k, g, seg = 32) => { const geo = new T.CylinderGeometry(r, r, l, seg); if (ax === 'x') geo.rotateZ(PI / 2); if (ax === 'z') geo.rotateX(PI / 2); return put(geo, m, x, y, z, k, g); };
    const tube = (pts, r, m, k, g) => put(new T.TubeGeometry(new T.CatmullRomCurve3(pts.map((p) => new T.Vector3(...p))), 48, r, 8), m, 0, 0, 0, k, g);
    const ext = (s, t) => new T.ExtrudeGeometry(s, { depth: t, bevelEnabled: false, curveSegments: 14 });
    const poly = (pts) => { const s = new T.Shape(); pts.forEach(([u, v], i) => (i ? s.lineTo(u, v) : s.moveTo(u, v))); s.closePath(); return s; };
    const rr = (p, x, y, w, h, r) => { const a = x - w / 2, b = y - h / 2, c = x + w / 2, d = y + h / 2; p.moveTo(a + r, b); p.lineTo(c - r, b); p.absarc(c - r, b + r, r, -PI / 2, 0, false); p.lineTo(c, d - r); p.absarc(c - r, d - r, r, 0, PI / 2, false); p.lineTo(a + r, d); p.absarc(a + r, d - r, r, PI / 2, PI, false); p.lineTo(a, b + r); p.absarc(a + r, b + r, r, PI, PI * 1.5, false); return p; };
    const hC = (s, x, y, r) => { const p = new T.Path(); p.absarc(x, y, r, 0, PI * 2, true); s.holes.push(p); };
    const hRR = (s, x, y, w, h, r) => s.holes.push(rr(new T.Path(), x, y, w, h, r));
    const hH = (s, x, y, r) => { const p = new T.Path(); for (let i = 0; i < 6; i++) { const a = PI / 6 + i * PI / 3; i ? p.lineTo(x + r * Math.cos(a), y + r * Math.sin(a)) : p.moveTo(x + r * Math.cos(a), y + r * Math.sin(a)); } p.closePath(); s.holes.push(p); };
    const cham = (w, d, c) => { const a = w / 2, b = d / 2; return poly([[-a + c, -b], [a - c, -b], [a, -b + c], [a, b - c], [a - c, b], [-a + c, b], [-a, b - c], [-a, -b + c]]); };
    const plate = (s, t, m, y, k, g) => { const geo = ext(s, t); geo.rotateX(-PI / 2); geo.translate(0, -t / 2, 0); return put(geo, m, 0, y, 0, k, g); };
    const side = (s, d, x0, m, k, g) => { const geo = ext(s, d); geo.rotateY(-PI / 2); return put(geo, m, x0, 0, 0, k, g); };
    const range = (a, b, st) => { const r = []; for (let v = a; v <= b + 1e-6; v += st) r.push(v); return r; };
    const arcBand = (sg, rO, rI) => { const p = []; for (let i = 0; i <= 16; i++) { const a = i / 16 * PI / 2; p.push([sg * (18 + rO * Math.cos(a)), 175 + rO * Math.sin(a)]); } p.push([0, 175 + rO], [0, 175 + rI]); for (let i = 16; i >= 0; i--) { const a = i / 16 * PI / 2; p.push([sg * (18 + rI * Math.cos(a)), 175 + rI * Math.sin(a)]); } return poly(p); };

    /* ---- groupes : « corps » = tout ce qui penche avec le robot (tout sauf les roues) ---- */
    const corps = new T.Group();
    const base_ = new T.Group(), inner = new T.Group(), front = new T.Group(), rear = new T.Group(), topG = new T.Group(), arm = new T.Group(), wires = new T.Group();
    corps.add(base_, inner, front, rear, topG, arm, wires);
    const yeux = [];
    let ledEtat = null;

    /* ---------- JOUES, MOTEURS, PARE-CHOCS ---------- */
    for (const s of [1, -1]) {
      const sh = new T.Shape(); sh.moveTo(-28, 12); sh.lineTo(28, 12); sh.lineTo(48, 28); sh.lineTo(48, 175); sh.absarc(18, 175, 30, 0, PI / 2, false); sh.lineTo(-18, 205); sh.absarc(-18, 175, 30, PI / 2, PI, false); sh.lineTo(-48, 28); sh.closePath();
      hC(sh, 0, 35, 4.5); hC(sh, 8.5, 35, 1.6); hC(sh, -8.5, 35, 1.6); if (s > 0) hC(sh, -10, 189, 7);
      side(sh, 4, s > 0 ? 75 : -71, M.shell, 'joue', base_);
      for (const y of [49, 92, 135, 173]) box(5, 3, 72, M.shell, s * 68.5, y, 0, 'joue', base_);
      const ys = s > 0 ? range(90, 150, 10) : range(90, 170, 10);
      for (const y of ys) for (const z of range(-30, 30, 10)) cyl('x', 1.8, .6, M.dark, s * 75.3, y, z, 'joue', base_, 10);
      cyl('x', 12.5, 21, M.alu, s * 60.5, 35, 0, 'moteur', base_);
      cyl('x', 12.2, 30, M.steel, s * 35, 35, 0, 'moteur', base_);
      cyl('x', 13, 1.6, M.green, s * 20.3, 35, 0, 'moteur', base_);
      cyl('x', 12.5, 8, M.dark, s * 15.5, 35, 0, 'moteur', base_);
      box(4, 3, 8, M.wR, s * 10.5, 38, 3, 'moteur', base_);
      cyl('x', 2, 20, M.steel, s * 81, 35, 0, 'moteur', base_, 16);
      const an = new T.Shape(); an.absarc(0, 0, 14.5, 0, PI * 2, false); hC(an, 0, 0, 12.3); const ag = ext(an, 10); ag.rotateY(PI / 2); put(ag, M.shell, s * 35 - 5, 35, 0, 'collier', base_);
      box(10, 4.5, 14, M.shell, s * 35, 48.25, 0, 'collier', base_);
      side(poly([[50, 56], [50, 27], [30, 10.5], [14, 10.5], [14, 16], [28, 16], [44, 29], [44, 56]].map(([u, v]) => [s * u, v])), 142, 71, M.tpuD, 'parechoc', base_);
    }
    {
      const lt = tex(640, 100, (g) => { g.fillStyle = '#2a2f37'; g.font = '700 78px "Chakra Petch",sans-serif'; g.textBaseline = 'middle'; g.fillText('LE-GUILY', 8, 52); g.fillStyle = '#ff5a1f'; g.fillRect(450, 40, 180, 22); });
      const lg = new T.PlaneGeometry(64, 10); lg.rotateY(-PI / 2);
      const lm = new T.Mesh(lg, new T.MeshBasicMaterial({ map: lt, transparent: true })); lm.position.set(-75.35, 182, 0); base_.add(lm);
    }

    /* ---------- ÉTAGE 1 : plateau + PCB ---------- */
    const railScrews = (y, zs) => { for (const x of [68, -68]) for (const z of zs) cyl('y', 2.8, 1.6, M.steel, x, y, z, 'joue', inner, 16); };
    {
      const s = cham(142, 84, 6);
      for (const x of range(-60, 60, 10)) for (const z of [36, -36]) hC(s, x, -z, 1.7);
      for (const x of [41, -41]) for (const z of [26, -26]) hC(s, x, -z, 1.4);
      for (const x of [68, -68]) for (const z of [-30, 0, 30]) hC(s, x, -z, 1.7);
      for (const x of [35, -35]) hC(s, x, 0, 1.7); for (const x of [50, -50]) hRR(s, x, 0, 6, 24, 3); for (const x of [60, -60]) for (const z of [18, -18]) hH(s, x, -z, 5);
      plate(s, 3, M.deck, 52, 'plateau1', inner); railScrews(54.3, [-30, 0, 30]);
    }
    for (const x of [41, -41]) for (const z of [26, -26]) cyl('y', 2.5, 8, M.nylon, x, 57.5, z, 'pcb', inner, 6);
    const pcbT = tex(900, 600, (g, w, h) => {
      g.fillStyle = '#121519'; g.fillRect(0, 0, w, h); g.strokeStyle = '#1e2c27'; g.lineWidth = 6;
      for (let i = 0; i < 13; i++) { const y = 60 + i * 38, k = (i * 97) % 260; g.beginPath(); g.moveTo(70, y); g.lineTo(300 + k, y); g.lineTo(330 + k, y + 28); g.lineTo(830, y + 28); g.stroke(); }
      g.strokeStyle = '#c8a048'; g.lineWidth = 3; g.strokeRect(10, 10, w - 20, h - 20); g.fillStyle = '#c8a048';
      for (const [a, b] of [[40, 40], [860, 40], [40, 560], [860, 560]]) { g.beginPath(); g.arc(a, b, 22, 0, 7); g.fill(); }
      g.fillStyle = '#e9e6dc'; g.font = '600 22px "IBM Plex Sans",sans-serif'; g.fillText('LE-GUILY · CARTE PORTEUSE v1', 300, 590);
    });
    { const pm = M.pcb, pt = mat(0xffffff, .5, 0, { map: pcbT }); const o = new T.Mesh(new T.BoxGeometry(90, 1.6, 60), [pm, pm, pt, pm, pm, pm]); o.position.set(0, 62.3, 0); reg(o); inner.add(o); }
    const y0 = 63.1;
    for (const x of [-25, 0, 25]) { box(20, 9, 9, M.dark, x, y0 + 4.5, 22.5, 'ext', inner); box(14, 1, 4, M.alu, x, y0 + 9.2, 22.5, 'ext', inner); }
    for (const z of [11.7, -8.7]) box(48, 8.5, 2.5, M.dark, -10, y0 + 4.25, z, 'weact', inner);
    box(55, 1.6, 23, M.blue, -10, y0 + 9.3, 1.5, 'weact', inner); box(7, 1, 7, M.dark, -6, y0 + 10.6, 1.5, 'weact', inner); box(7.5, 3.2, 9, M.alu, -35, y0 + 11.7, 1.5, 'weact', inner);
    cyl('y', 1.2, .8, M.led, 8, y0 + 10.5, -6, 'weact', inner, 10);
    box(25.4, 1.6, 17.8, M.blue, 31, y0 + 3.8, 1.5, 'imu', inner); box(3, 1, 2.5, M.dark, 31, y0 + 5.1, 1.5, 'imu', inner); for (const x of [21, 41]) box(4, 3, 6, M.white, x, y0 + 6, 1.5, 'imu', inner);
    for (const x of [3.5, 30.5]) { box(25, 1.6, 20, M.blue, x, y0 + 3.8, -20, 'drv', inner); box(5, 1.2, 5, M.dark, x, y0 + 5.2, -17, 'drv', inner); for (const o of [-6, 6]) box(10, 8, 7, M.green, x + o, y0 + 8.6, -26, 'drv', inner); }
    box(22, 1.6, 17, M.blue, -23, y0 + 3.8, -20, 'buck', inner); box(7, 4, 7, M.dark, -27, y0 + 6.6, -20, 'buck', inner); box(4, 3, 4, M.sblue, -16, y0 + 6.1, -16, 'buck', inner);
    box(8, 6, 14, M.dark, -40, y0 + 3, -20, 'fuse', inner); box(4, 5, 10, M.wR, -40, y0 + 8.5, -20, 'fuse', inner);
    for (const z of [-4, 8]) box(6, 7, 10, M.white, -42, y0 + 3.5, z, 'jst', inner);

    /* ---------- ÉTAGE 2 : breadboard + ESP32 ---------- */
    { const s = cham(142, 84, 6); for (const x of range(-60, 60, 10)) for (const z of [36, -36]) hC(s, x, -z, 1.7); for (const x of [68, -68]) for (const z of [-30, 30]) hC(s, x, -z, 1.7); for (const x of [54, -54]) hRR(s, x, 0, 8, 36, 4); plate(s, 3, M.deck, 95, 'plateau2', inner); railScrews(97.3, [-30, 30]); }
    const bbT = tex(820, 550, (g, w) => {
      g.fillStyle = '#f4f3ee'; g.fillRect(0, 0, w, 550); g.fillStyle = '#d7d5cc'; g.fillRect(0, 262, w, 26);
      const x0 = (w - 29 * 25.4) / 2, rows = []; for (let k = 0; k < 5; k++) rows.push(275 - 38.1 - k * 25.4, 275 + 38.1 + k * 25.4);
      g.fillStyle = '#3b3b3b'; for (let i = 0; i < 30; i++) { const x = x0 + i * 25.4; for (const y of rows) g.fillRect(x - 5, y - 5, 10, 10); if (i % 6 !== 5) for (const y of [40, 65.4, 485, 510.4]) g.fillRect(x - 5, y - 5, 10, 10); }
      g.fillStyle = '#d6332b'; g.fillRect(20, 20, w - 40, 4); g.fillRect(20, 532, w - 40, 4); g.fillStyle = '#2f6fd6'; g.fillRect(20, 84, w - 40, 4); g.fillRect(20, 466, w - 40, 4);
    });
    { const wm = M.white, tm = mat(0xffffff, .7, 0, { map: bbT }); const o = new T.Mesh(new T.BoxGeometry(82, 8.5, 55), [wm, wm, tm, wm, wm, wm]); o.position.set(0, 100.75, 0); reg(o); inner.add(o); }
    for (const z of [11.43, -11.43]) box(48, 2.5, 2.5, M.dark, 5, 106.25, z, 'esp', inner);
    box(55, 1.6, 28, M.pcb, 5, 108.3, 0, 'esp', inner); box(25.5, 3.2, 18, M.alu, 19.75, 110.7, 0, 'esp', inner); box(6, 3, 8, M.alu, -20.5, 110.6, 0, 'esp', inner);
    tube([[-28, 105.2, 16], [-26, 110, 16], [-22, 105.2, 16]], .8, M.wR, 'fils', inner); tube([[-30, 105.2, -16], [-25, 111, -16], [-18, 105.2, -16]], .8, M.wK, 'fils', inner); tube([[34, 105.2, -14], [36, 111, -20], [38, 105.2, -25]], .8, M.wG, 'fils', inner);
    [[M.wY, 0], [M.wG, 1.8], [M.wB, 3.6], [M.wK, 5.4]].forEach(([m, o]) => tube([[21 + o, y0 + 9.5, 22], [38 + o * .3, 76, 26], [52, 84, 10 - o], [54, 95, -o], [54, 100, -6 - o], [44, 105, -10], [30 - o, 105.6, -11.4]], .8, m, 'fils', wires));

    /* ---------- ÉTAGE 3 : batterie ---------- */
    { const s = cham(142, 84, 6); for (const x of range(-60, 60, 10)) for (const z of [36, -36]) hC(s, x, -z, 1.7); for (const x of [68, -68]) for (const z of [-30, 30]) hC(s, x, -z, 1.7); hRR(s, -56, 0, 6, 20, 3); plate(s, 3, M.deck, 138, 'plateau3', inner); railScrews(140.3, [-30, 30]); }
    box(111, 2, 42, M.tpu, 0, 140.5, 0, 'batterie', inner); for (const x of [56.5, -56.5]) box(3, 9, 42, M.tpu, x, 146, 0, 'batterie', inner); box(111, 9, 2, M.tpu, 0, 146, 21, 'batterie', inner);
    const batT = tex(1050, 340, (g, w, h) => { g.fillStyle = '#1f2633'; g.fillRect(0, 0, w, h); g.fillStyle = '#ff5a1f'; g.fillRect(0, 0, w, 26); g.fillRect(0, h - 26, w, 26); g.fillStyle = '#e9ecf1'; g.font = '700 64px "Chakra Petch",sans-serif'; g.fillText('LiPo 3S', 60, 150); g.font = '500 40px "IBM Plex Sans",sans-serif'; g.fillText('11,1 V · 2200 mAh', 60, 230); });
    { const bm = mat(0x1f2633, .55), lm = mat(0xffffff, .55, 0, { map: batT }); const o = new T.Mesh(new T.BoxGeometry(105, 25, 34), [bm, bm, lm, bm, lm, lm]); o.position.set(0, 154, 0); reg(o); inner.add(o); }
    box(8, 8, 16, M.yel, -40, 147, -30, 'xt60', inner);
    tube([[-38, 152, -17], [-38, 151, -20], [-39, 148, -22]], 1.4, M.wR, 'xt60', inner); tube([[-42, 150, -17], [-42, 149, -20], [-41, 146, -22]], 1.4, M.wK, 'xt60', inner);
    tube([[-40, 147, -38], [-52, 144, -36], [-56, 141, -8], [-56, 130, 0], [-55, 96, 0], [-53, 80, -6], [-50, 67, -14], [-44, y0 + 3, -20]], 1.4, M.wR, 'fils', wires);

    /* ---------- PLATEAU MODULES + BRAS D'ÉPAULE ---------- */
    { const s = cham(142, 84, 6); for (const x of range(-60, 60, 10)) for (const z of [-36, -30, -20, -10, 0, 10, 20, 30, 36]) hC(s, x, -z, 1.7); plate(s, 3, M.deck, 176, 'chapeau', inner); railScrews(178.3, [-30, 30]); }
    cyl('y', 4, 25, M.shell, -48, 190, 0, 'poignee', inner, 16);
    box(36, 1.6, 44, M.tpu, 52.5, 178.3, 0, 'mg', arm);
    box(37, 19.7, 40.7, M.dark, 52.5, 189, 0, 'mg', arm); box(2.5, 19.7, 54, M.dark, 61, 189, 0, 'mg', arm);
    box(8, 3.6, 8, M.shell, 48, 200.7, 0, 'poignee', arm);
    cyl('x', 3, 6, M.steel, 74, 189, -10, 'mg', arm, 16);
    const S = new T.Group(); S.position.set(0, 189, -10); arm.add(S);   /* épaule */
    const stadium = (L, r, slot) => {
      const s = new T.Shape(); s.moveTo(0, -r); s.lineTo(L, -r); s.absarc(L, 0, r, -PI / 2, PI / 2, false); s.lineTo(0, r); s.absarc(0, 0, r, PI / 2, PI * 1.5, false);
      if (slot) { const p = new T.Path(); p.moveTo(slot[0], -slot[2]); p.lineTo(slot[1], -slot[2]); p.absarc(slot[1], 0, slot[2], -PI / 2, PI / 2, false); p.lineTo(slot[0], slot[2]); p.absarc(slot[0], 0, slot[2], PI / 2, PI * 1.5, false); s.holes.push(p); }
      return s;
    };
    const link = (L, r, t, x1, m, g, slot) => { const geo = ext(stadium(L, r, slot), t); geo.rotateY(-PI / 2); return put(geo, m, x1 + t, 0, 0, 'bras', g); };
    cyl('x', 10, 2.5, M.alu, 77.75, 0, 0, 'mg', S);
    link(72, 11, 6, 79, M.shell, S, [20, 52, 4]);
    cyl('x', 13, 3, M.acc, 86.5, 0, 0, 'bras', S, 40); cyl('x', 6, .8, M.dark, 88.3, 0, 0, 'bras', S, 24);
    box(14, 18, 30, M.shell, 92, 0, 72, 'bras', S); cyl('x', 9.5, 1, M.acc, 99.3, 0, 72, 'bras', S, 32);
    const F = new T.Group(); F.position.set(0, 0, 72); S.add(F);           /* coude */
    link(55, 8, 5, 99, M.shell, F, [16, 38, 3]);
    cyl('x', 7, 2, M.acc, 105, 0, 0, 'bras', F, 24);
    box(12, 16, 14, M.shell, 98, 0, 59, 'bras', F);
    for (const o of [-6, 6]) { box(4, 3, 22, M.acc, 98, o, 76, 'bras', F); box(4.4, 3.4, 6, M.dark, 98, o, 85, 'bras', F); }
    S.rotation.x = BRAS_DEPLOYE ? 0.3 : PI / 2;
    F.rotation.x = BRAS_DEPLOYE ? -0.55 : -PI + 0.15;

    /* ---------- COQUES ---------- */
    { const s = poly([[-69.5, 56], [69.5, 56], [69.5, 175], [-69.5, 175]]); hRR(s, 0, 104, 104, 72, 8); for (const x of [13, -13]) hC(s, x, 156, 8.4); hC(s, 0, 156, 2); hC(s, 0, 168, 3); put(ext(s, 2.5), M.shell, 0, 0, 45.5, 'coqueAV', front); }
    side(arcBand(1, 30, 27.5), 139, 69.5, M.shellD, 'coqueAV', front);
    { const g = new T.Mesh(new T.BoxGeometry(108, 76, 2), M.glass); g.position.set(0, 104, 44.5); front.add(g); }
    for (const x of [13, -13]) { const t = new T.Mesh(new T.TorusGeometry(9.6, 1.1, 10, 40), M.acc); t.position.set(x, 156, 48.2); reg(t); front.add(t); }
    ledEtat = cyl('z', 1.8, .6, matLed, 0, 156, 47.6, 'led', front, 12);   /* LED d'état (couleur pilotée par draw) */
    for (const s of [1, -1]) {
      box(1.5, 119, 2.5, M.led, s * 70.25, 115.5, 46.75, 'led', front); side(arcBand(1, 30, 27.5), 1.5, s > 0 ? 71 : -69.5, M.ledD, 'led', front);
      box(1.5, 119, 2.5, M.tpu, s * 70.25, 115.5, -46.75, 'led', rear); side(arcBand(-1, 30, 27.5), 1.5, s > 0 ? 71 : -69.5, M.tpuD, 'led', rear);
    }
    { const s = poly([[-69.5, 56], [69.5, 56], [69.5, 175], [-69.5, 175]]); hRR(s, 0, 149, 114, 42, 6); for (let i = 0; i < 5; i++) hRR(s, 0, 72 + i * 7, 70, 3, 1.5); hRR(s, 0, 116, 80, 3, 1.5); put(ext(s, 2.5), M.shell, 0, 0, -48, 'coqueAR', rear); }
    side(arcBand(-1, 30, 27.5), 139, 69.5, M.shellD, 'coqueAR', rear);
    box(78, 2.4, 1, M.red, 0, 116, -45, 'led', rear);
    put(ext(rr(new T.Shape(), 0, 149, 113, 41, 5), 2.5), M.hatch, 0, 0, -48.2, 'trappe', rear);
    box(22, 3, 1, M.dark, 0, 165, -48.6, 'trappe', rear); for (const x of [-50, 50]) for (const y of [134, 164]) cyl('z', 3, .4, M.alu, x, y, -48.4, 'trappe', rear, 16);

    /* HC-SR04 : ses deux cylindres sont les yeux (couleur + clignement pilotés par draw) */
    box(45, 20, 1.6, M.blue, 0, 156, 43.4, 'hc', inner);
    for (const x of [13, -13]) { cyl('z', 8, 3.8, M.alu, x, 156, 46.1, 'hc', inner); yeux.push(cyl('z', 7.4, .4, matOeil, x, 156, 48.05, 'hc', inner)); }

    /* poignée */
    { const s = rr(new T.Shape(), 0, 212.5, 116, 15, 7); hRR(s, 0, 212, 76, 6, 3); put(ext(s, 18), M.tpu, 0, 0, -9, 'poignee', topG); }
    for (const x of [48, -48]) { cyl('y', 5.5, 4, M.acc, x, 222, 0, 'poignee', topG, 14); cyl('y', 2.2, 1, M.dark, x, 224.2, 0, 'poignee', topG, 6); }

    /* ---------- ROUE (fabriquée à la demande, centrée sur son axe) ---------- */
    function roue(s) {
      const wg = new T.Group();
      const prof = [[25, -13], [31, -13], [33.6, -12], [35, -9], [35, 9], [33.6, 12], [31, 13], [25, 13]].map((p) => new T.Vector2(p[0], p[1]));
      const tg = new T.LatheGeometry(prof, 64); tg.rotateZ(PI / 2); put(tg, M.tire, 0, 0, 0, 'roue', wg);
      for (const o of [-5, 5]) { const tor = new T.TorusGeometry(35.05, .7, 6, 72); tor.rotateY(PI / 2); put(tor, M.dark, o, 0, 0, 'roue', wg); }
      const rs = new T.Shape(); rs.absarc(0, 0, 25, 0, PI * 2, false); hC(rs, 0, 0, 20.5); const rg = ext(rs, 22); rg.rotateY(PI / 2); rg.translate(-11, 0, 0); put(rg, M.shell, 0, 0, 0, 'roue', wg);
      for (let i = 0; i < 5; i++) { const a = i * PI * 2 / 5 + .3; const sp = box(4, 14, 5, M.shell, s * 6, 13 * Math.cos(a), 13 * Math.sin(a), 'roue', wg); sp.rotation.x = a; }
      cyl('x', 7, 16, M.acc, s * 2, 0, 0, 'roue', wg, 24); cyl('x', 4, 2, M.dark, s * 10.5, 0, 0, 'roue', wg, 6);
      return wg;
    }

    return { corps, roue, yeux, led: ledEtat, epaule: S, coude: F };
  }

  /* construit le robot (modèle détaillé) avec le diamètre de roue des réglages */
  function build() {
    robot.clear();
    const r = settings.wheelDiam / 2000;            /* rayon de roue (m) */
    wheelR_m = r;
    const kRoue = settings.wheelDiam / ROUE_MODELE_MM;

    const mdl = modeleLeGuily(M.eye, M.led);
    eyes = mdl.yeux;
    led = mdl.led;
    epaule = mdl.epaule;
    coude = mdl.coude;

    /* corps : pivote autour de l'axe des roues.
       mm -> m (échelle 0.001) ; rotation d'1/4 de tour : l'avant du modèle (+z) devient +x ;
       on descend de 35 mm pour que l'axe des roues du modèle tombe sur le pivot. */
    body = new THREE.Group();
    body.position.y = r;
    robot.add(body);
    mdl.corps.scale.setScalar(0.001);
    mdl.corps.rotation.y = Math.PI / 2;
    mdl.corps.position.y = -AXE_MM / 1000;
    body.add(mdl.corps);

    /* roues : hors du corps pour ne pas pencher avec lui.
       Le côté +x du modèle devient -z ici, c'est-à-dire la gauche du robot. */
    const mkWheel = (s) => {
      const g = new THREE.Group();
      g.position.set(0, r, -s * DEMI_VOIE_MM / 1000);
      const w = mdl.roue(s);
      w.scale.setScalar(0.001 * kRoue);
      w.rotation.y = Math.PI / 2;
      g.add(w);
      robot.add(g);
      return g;
    };
    wheelL = mkWheel(1);
    wheelR = mkWheel(-1);
  }

  function applyColors() {
    const col = (v) => new THREE.Color(v || '#888888');
    M.chassis.color = col(C['robot-chassis']);
    M.head.color = col(C['robot-head']);
    M.board.color = col(C['robot-chassis']).lerp(col(C.good), 0.35);
    M.chip.color = col(C['robot-stroke']);
    M.pack.color = col(C.surface);
    M.tire.color = col(C.tire);
    M.rim.color = col(C.rim);
    trailMat.color = col(C.s1);
    startMat.color = col(C.s1);
    if (grid) { scene.remove(grid); grid.geometry.dispose(); }
    grid = new THREE.GridHelper(12, 120, col(C.axis), col(C.grid));
    grid.position.y = 0.001;
    scene.add(grid);
  }

  /* caméra : glisser pour tourner, molette pour zoomer */
  let drag = null;
  el.addEventListener('pointerdown', (e) => {
    if (e.target.closest('button')) return;
    drag = { x: e.clientX, y: e.clientY };
    el.setPointerCapture(e.pointerId);
  });
  el.addEventListener('pointermove', (e) => {
    if (!drag) return;
    view3d.az += (e.clientX - drag.x) * 0.01;
    view3d.el = Math.max(0.12, Math.min(1.45, view3d.el + (e.clientY - drag.y) * 0.01));
    drag = { x: e.clientX, y: e.clientY };
  });
  const endDrag = () => { drag = null; };
  el.addEventListener('pointerup', endDrag);
  el.addEventListener('pointercancel', endDrag);
  el.addEventListener('wheel', (e) => {
    e.preventDefault();
    view3d.dist = Math.max(0.3, Math.min(4, view3d.dist * (e.deltaY > 0 ? 1.1 : 1 / 1.1)));
  }, { passive: false });
  $('camFollow').onclick = () => {
    view3d.follow = !view3d.follow;
    $('camFollow').textContent = view3d.follow ? 'Caméra : suit le robot' : 'Caméra : fixe';
  };
  $('armToggle').onclick = () => {
    brasCible = brasCible ? 0 : 1;
    $('armToggle').textContent = brasCible ? 'Bras : déployé' : 'Bras : replié';
  };

  new ResizeObserver(() => {
    const r = el.getBoundingClientRect();
    if (!r.width || !r.height) return;
    renderer.setSize(r.width, r.height, false);
    camera.aspect = r.width / r.height;
    camera.updateProjectionMatrix();
  }).observe(el);

  /* état affiché (lissé) */
  const d = { x: 0, y: 0, th: 0, dl: 0, dr: 0, tx: 0, tz: 0 };
  let trailLen = -1, trailFirst = null;

  function draw(dt, nowMs, live) {
    const k = Math.min(1, dt * 10);
    d.x += (odo.x - d.x) * k;
    d.y += (odo.y - d.y) * k;
    d.th += Math.atan2(Math.sin(odo.th - d.th), Math.cos(odo.th - d.th)) * k;
    d.dl += (odo.dl - d.dl) * k;
    d.dr += (odo.dr - d.dr) * k;

    /* position et cap (odométrie : y vers le haut de la carte = -z en 3D) */
    robot.position.set(d.x, 0, -d.y);
    robot.rotation.y = d.th;

    /* inclinaison : angle positif = penché vers l'avant */
    body.rotation.z = -(Math.max(-90, Math.min(90, disp.angle)) * Math.PI) / 180;

    /* rotation des roues */
    wheelL.rotation.z = -(d.dl / 1000) / wheelR_m;
    wheelR.rotation.z = -(d.dr / 1000) / wheelR_m;

    /* bras : glisse doucement vers la position demandée */
    brasPos += (brasCible - brasPos) * Math.min(1, dt * 4);
    epaule.rotation.x = Math.PI / 2 + (0.3 - Math.PI / 2) * brasPos;
    coude.rotation.x = (-Math.PI + 0.15) + (-0.55 + Math.PI - 0.15) * brasPos;

    /* yeux et LED */
    const fallen = T.state === 2 || T.state === 3;
    M.eye.color.set(!live ? C['robot-stroke'] : fallen ? C.critical : C['robot-eye']);
    const blink = nowMs < blinkUntil || !live ? 0.15 : 1;
    eyes.forEach((e) => { e.scale.y = blink; });
    const st = STATES[T.state];
    M.led.color.set(!live ? C.muted : st && st.s ? C[st.s] : Math.floor(nowMs / 500) % 2 ? C.good : C.muted);

    /* trace au sol */
    if (odo.trail.length !== trailLen || odo.trail[0] !== trailFirst || live) {
      const pos = trailGeo.attributes.position.array;
      let n = 0;
      for (const [px, py] of odo.trail) { pos[n++] = px; pos[n++] = 0; pos[n++] = -py; }
      pos[n++] = odo.x; pos[n++] = 0; pos[n++] = -odo.y;
      trailGeo.setDrawRange(0, n / 3);
      trailGeo.attributes.position.needsUpdate = true;
      trailLen = odo.trail.length; trailFirst = odo.trail[0];
    }

    /* quadrillage recentré sous le robot (par pas de 1 m) */
    if (grid) grid.position.set(Math.round(d.x), 0.001, Math.round(-d.y));

    /* caméra de 3/4, qui suit le robot */
    d.tx += (d.x - d.tx) * Math.min(1, dt * 5);
    d.tz += (-d.y - d.tz) * Math.min(1, dt * 5);
    const az = view3d.az - (view3d.follow ? d.th : 0);
    const h = 0.12;
    camera.position.set(
      d.tx + view3d.dist * Math.cos(view3d.el) * Math.cos(az),
      h + view3d.dist * Math.sin(view3d.el),
      d.tz + view3d.dist * Math.cos(view3d.el) * Math.sin(az));
    camera.lookAt(d.tx, h, d.tz);
    sun.position.set(d.x + 1.2, 3, -d.y + 0.8);
    sun.target.position.set(d.x, 0, -d.y);

    renderer.render(scene, camera);
  }

  Object.assign(view3d, { ok: true, build, applyColors, draw });
  build();
  applyColors();
}

try { init3D(); } catch (e) { console.error(e); }

/* choix de la vue : 3D ou côté */
let view = '3d';
try { view = localStorage.getItem('lg-view') || '3d'; } catch (e) {}
function setView(v) {
  if (v === '3d' && !view3d.ok) {
    v = 'side';
  }
  view = v;
  $('view3d').hidden = v !== '3d';
  $('robotSvg').style.display = v === '3d' ? 'none' : '';
  document.querySelectorAll('#viewSeg button').forEach((b) => b.classList.toggle('on', b.dataset.v === v));
  try { localStorage.setItem('lg-view', v); } catch (e) {}
}
document.querySelectorAll('#viewSeg button').forEach((b) => { b.onclick = () => setView(b.dataset.v); });

/* =========================================================================
 *  Boucle d'affichage
 * ========================================================================= */
let prev = performance.now();
function frame(nowMs) {
  const dt = Math.min(0.1, (nowMs - prev) / 1000);
  prev = nowMs;
  const nowS = nowMs / 1000;
  const live = mode === 'ble' || mode === 'demo';
  const chartNow = live ? nowS : (stats.lastT || nowS);   /* fige les courbes hors connexion */

  requestAnimationFrame(frame);
  if (tab !== 'direct') return;   /* onglet caché : rien à dessiner */
  drawRobot(dt, nowMs);
  if (view === '3d' && view3d.ok) view3d.draw(dt, nowMs, live);
  charts.forEach((c) => c.draw(chartNow));
  drawMap();
  if (textDirty || nowMs - lastText > 250) {
    if (nowMs - lastText > 100) { updateText(nowS); textDirty = false; lastText = nowMs; }
  }
}

/* =========================================================================
 *  Démarrage
 * ========================================================================= */
resetSession();
applyTheme();
setMode('off');
setView(view);
show('info', 'Bienvenue ! Connecte Le-Guily ou lance le mode démo.');
if (view === 'side' && !view3d.ok) show('warn', 'Vue 3D indisponible : la bibliothèque Three.js n\'a pas pu être chargée (Internet est nécessaire la première fois).');
requestAnimationFrame(frame);
