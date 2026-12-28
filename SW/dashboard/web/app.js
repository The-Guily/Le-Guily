/* Socle commun aux onglets : demandes au programme Python, flux d'événements,
   liaisons, fenêtres de choix et messages. */
'use strict';

const $ = (id) => document.getElementById(id);
const esc = (s) => String(s).replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
const fr = (v, d = 1) => (v == null ? '—' : v.toLocaleString('fr-FR', { minimumFractionDigits: d, maximumFractionDigits: d }));

/* ---------- Demandes à Python ---------- */
async function api(path, body) {
  const opts = body === undefined ? {} : {
    method: 'POST', headers: { 'Content-Type': 'application/json', 'X-LeGuily': '1' }, body: JSON.stringify(body),
  };
  let r;
  try { r = await fetch(path, opts); } catch (e) { throw new Error('le programme Python ne répond plus'); }
  const data = await r.json();
  if (!r.ok) throw new Error(data.error || 'erreur inconnue');
  return data;
}

/* ---------- Messages en bas à droite ---------- */
function toast(text, kind = '', action = null) {
  const el = document.createElement('div');
  el.className = 'toast ' + kind;
  el.textContent = text;
  if (action) {
    const b = document.createElement('button');
    b.textContent = action.label;
    b.onclick = action.run;
    el.append(b);
  }
  $('toasts').append(el);
  setTimeout(() => el.remove(), kind === 'err' ? 9000 : 6000);
}
/* lance une action et montre son erreur, s'il y en a une */
async function attempt(run) {
  try { return await run(); } catch (e) { toast(e.message, 'err'); return null; }
}
async function exportFile(body, path = '/api/export') {
  const r = await attempt(() => api(path, body));
  if (r) toast('Enregistré : ' + r.path, '', { label: 'Ouvrir le dossier', run: () => attempt(() => api('/api/exports/open', {})) });
}

/* ---------- Fenêtre de choix : renvoie la valeur choisie, ou null ---------- */
function ask(title, text, choices) {
  const d = $('dialog');
  d.innerHTML = `<h2>${esc(title)}</h2><p>${esc(text)}</p><div class="choices"></div><div class="row"><button class="btn" value="">Annuler</button></div>`;
  return new Promise((resolve) => {
    let picked = null;
    choices.forEach((c) => {
      const b = document.createElement('button');
      b.className = 'btn' + (c.danger ? ' danger' : '');
      b.innerHTML = `<span>${esc(c.label)}</span><span class="hint">${esc(c.hint || '')}</span>`;
      b.onclick = () => { picked = c.value; d.close(); };
      d.querySelector('.choices').append(b);
    });
    d.querySelector('.row button').onclick = () => d.close();
    d.onclose = () => resolve(picked);
    d.showModal();
  });
}

/* ---------- Onglets ---------- */
let tab = 'direct';
const onTab = {};   /* fonctions à lancer à l'ouverture d'un onglet */
function openTab(name) {
  if (name !== 'direct') releaseKeys();   /* on ne laisse pas une touche de pilotage enfoncée */
  tab = name;
  document.querySelectorAll('#tabs button').forEach((b) => b.classList.toggle('on', b.dataset.tab === name));
  for (const n of ['direct', 'essais', 'comparer', 'logs']) $('tab-' + n).hidden = n !== name;
  if (onTab[name]) onTab[name]();
}
document.querySelectorAll('#tabs button').forEach((b) => { b.onclick = () => { openTab(b.dataset.tab); b.blur(); }; });

/* ---------- Liaisons ---------- */
const links = { ble: { state: 'off', name: '' }, usb: { state: 'off', name: '' } };
const LINK_LABEL = { off: '', connecting: ' : connexion…', waiting: ' : en attente', on: ' : connecté' };

function setLink(link, state, name) {
  links[link] = { state, name };
  const b = $(link === 'ble' ? 'btnBle' : 'btnUsb');
  b.dataset.link = state;
  b.lastElementChild.textContent = (link === 'ble' ? 'Bluetooth' : 'Câble USB') + LINK_LABEL[state];
  b.title = state === 'off' ? 'Cliquer pour connecter' : name + ' : cliquer pour déconnecter';
  if (link === 'ble') onBleState(state);
}

$('btnUsb').onclick = () => attempt(async () => {
  if (links.usb.state !== 'off') return api('/api/usb/disconnect', {});
  const ports = await api('/api/usb/ports');
  if (!ports.length) throw new Error('Aucune carte trouvée. Le câble USB est-il branché sur la WeAct (et pas sur le ST-Link) ?');
  const robots = ports.filter((p) => p.robot);
  const port = robots.length === 1 ? robots[0].device
    : await ask('Quel port ?', 'Choisis celui de la carte WeAct.', ports.map((p) => ({ label: p.name, hint: p.device, value: p.device })));
  if (port) await api('/api/usb/connect', { port });
});

$('btnBle').onclick = () => attempt(async () => {
  if (links.ble.state === 'on') return api('/api/ble/disconnect', {});
  if (links.ble.state === 'connecting') return;
  const b = $('btnBle');
  b.disabled = true;
  b.lastElementChild.textContent = 'Recherche…';
  let robots;
  try { robots = await api('/api/ble/scan', {}); }
  finally { b.disabled = false; setLink('ble', links.ble.state, links.ble.name); }
  if (!robots.length) throw new Error('Aucun robot trouvé. Est-il allumé, et à moins de quelques mètres ? Sur Mac, autorise aussi le Bluetooth pour le Terminal dans les réglages de confidentialité.');
  const address = robots.length === 1 ? robots[0].address
    : await ask('Quel robot ?', 'Plusieurs robots sont allumés à proximité.', robots.map((r) => ({ label: r.name, hint: r.rssi + ' dBm', value: r.address })));
  const robot = robots.find((r) => r.address === address);
  if (robot) await api('/api/ble/connect', robot);
});

/* ---------- Flux d'événements envoyé par Python ---------- */
const handlers = {
  link: (e) => setLink(e.link, e.state, e.name),
  frame: (e) => {
    const bytes = Uint8Array.from(e.hex.match(/../g) || [], (h) => parseInt(h, 16));
    if (mode === 'ble') onFrame(new DataView(bytes.buffer));
  },
  log: (e) => {
    addLog(e.entry);
    /* le journal de l'onglet Direct montre aussi ce que fait Python */
    if (e.entry.origin === 'appli' && e.entry.module !== 'interface')
      show({ err: 'err', wrn: 'warn' }[e.entry.level] || 'info', `${{ usb: 'USB', ble: 'Bluetooth' }[e.entry.module] || e.entry.module} : ${e.entry.message}`);
  },
  dump: (e) => onDump(e),
};
function listen() {
  const source = new EventSource('/api/events');
  let lost = false;
  source.onmessage = (m) => { const e = JSON.parse(m.data); if (handlers[e.type]) handlers[e.type](e); };
  source.onopen = () => { if (lost) location.reload(); };
  source.onerror = () => {
    if (lost) return;
    lost = true;
    $('banner').innerHTML = '<b>Le programme Python est arrêté.</b> Relance-le : cette page se rechargera toute seule.';
    $('banner').classList.add('show');
    setLink('ble', 'off', '');
    setLink('usb', 'off', '');
  };
}

async function start() {
  const s = await attempt(() => api('/api/status'));
  if (s) {
    const missing = [!s.modules.ble && 'bleak (Bluetooth)', !s.modules.usb && 'pyserial (câble USB)'].filter(Boolean);
    if (missing.length) {
      $('banner').innerHTML = `<b>Il manque ${esc(missing.join(' et '))}.</b> Lance <span class="mono">pip install -r requirements.txt</span>, puis redémarre l'appli.`;
      $('banner').classList.add('show');
    }
    $('btnBle').disabled = !s.modules.ble;
    $('btnUsb').disabled = !s.modules.usb;
    setLink('ble', s.ble.state, s.ble.name);
    setLink('usb', s.usb.state, s.usb.name);
  }
  listen();
  await Promise.all([loadTrials(), loadLogs()]);
}
