/* Onglet « Logs » : ceux du robot (câble USB) et ceux de l'appli, dans l'ordre. */

const MAX_ROWS = 3000;         /* lignes gardées à l'écran ; la base, elle, garde tout */
const LEVEL_NAME = { err: 'ERR', wrn: 'WRN', inf: 'INF', dbg: 'DBG', raw: '' };
let entries = [], waiting = [], paused = false, errors = 0;
const modules = new Set();

function logRow(e) {
  const div = document.createElement('div');
  div.dataset.l = e.level;
  const add = (cls, text) => { const s = document.createElement('span'); s.className = cls; s.textContent = text; div.append(s); };
  add('at', new Date(e.at * 1000).toLocaleTimeString('fr-FR'));
  add('lv', LEVEL_NAME[e.level] ?? e.level);
  add('up', e.uptime_ms == null ? '' : (e.uptime_ms / 1000).toFixed(3) + ' s');
  add('mo', e.origin === 'appli' ? `appli/${e.module}` : e.module);
  add('ms', e.message);
  return div;
}
function visible(e) {
  /* « raw » (texte sans niveau) suit le bouton Débogage */
  const level = e.level === 'raw' ? 'dbg' : e.level;
  return document.querySelector(`.chip[data-level="${level}"]`).classList.contains('on')
    && (!$('logModule').value || e.module === $('logModule').value)
    && (!$('logOrigin').value || e.origin === $('logOrigin').value)
    && e.message.toLowerCase().includes($('logSearch').value.trim().toLowerCase());
}
function noteModule(name) {
  if (!name || modules.has(name)) return;
  modules.add(name);
  const after = [...$('logModule').options].slice(1).find((o) => o.value.localeCompare(name) > 0);
  $('logModule').add(new Option(name, name), after || null);
}
function info() {
  $('logInfo').textContent = links.usb.state === 'on' ? '' : 'Le câble USB n\'est pas connecté : les logs du robot n\'arrivent pas.';
  if (paused) $('logInfo').textContent = `En pause : ${waiting.length} ligne(s) en attente.`;
}
function redraw() {
  const box = $('console'), shown = entries.filter(visible);
  box.replaceChildren(...shown.map(logRow));
  if (!shown.length) box.innerHTML = '<p class="hint" style="padding:20px;text-align:center">Aucun log à afficher.</p>';
  box.scrollTop = box.scrollHeight;
  info();
}
async function loadLogs() {
  const list = await attempt(() => api('/api/logs?limit=' + MAX_ROWS));
  if (!list) return;
  const last = list.length ? list[list.length - 1].id : 0;
  entries = [...list, ...entries.filter((e) => e.id > last)];   /* sans perdre ceux arrivés entre-temps */
  entries.forEach((e) => noteModule(e.module));
  redraw();
}

/* Les lignes sont affichées par paquets : le robot peut en envoyer beaucoup d'un coup. */
let batch = [], timer = null;
function addLog(e) {
  if (e.level === 'err' && tab !== 'logs') { errors++; $('nErrors').textContent = errors; $('nErrors').hidden = false; }
  noteModule(e.module);
  if (paused) { waiting.push(e); if (waiting.length % 10 === 1) info(); return; }
  batch.push(e);
  if (!timer) timer = setTimeout(flush, 100);
}
function flush() {
  timer = null;
  const box = $('console'), atEnd = box.scrollTop + box.clientHeight >= box.scrollHeight - 30;
  entries.push(...batch);
  const rows = batch.filter(visible).map(logRow);
  batch = [];
  if (rows.length) {
    box.querySelector(':scope > p')?.remove();
    box.append(...rows);
  }
  if (entries.length > MAX_ROWS) entries = entries.slice(-MAX_ROWS);
  while (box.children.length > MAX_ROWS) box.firstChild.remove();
  if (atEnd) box.scrollTop = box.scrollHeight;   /* suit la fin, sauf si on relit plus haut */
  info();
}

document.querySelectorAll('.chip').forEach((c) => { c.onclick = () => { c.classList.toggle('on'); redraw(); }; });
$('logModule').onchange = $('logOrigin').onchange = $('logSearch').oninput = redraw;
$('logPause').onclick = () => {
  paused = !paused;
  $('logPause').textContent = paused ? 'Reprendre' : 'Pause';
  if (!paused) { batch.push(...waiting); waiting = []; flush(); }
  info();
};
$('logWipe').onclick = () => { entries = []; redraw(); };
$('logExport').onclick = () => {
  const text = entries.filter(visible).map((e) => [new Date(e.at * 1000).toLocaleString('fr-FR'), e.uptime_ms ?? '', e.origin, e.level, e.module, `"${e.message.replace(/"/g, '""')}"`].join(';')).join('\r\n');
  exportFile({ name: 'logs.csv', text: '\ufeffheure;depuis_demarrage_ms;origine;niveau;module;message\r\n' + text + '\r\n' });
};
onTab.logs = () => { errors = 0; $('nErrors').hidden = true; $('console').scrollTop = $('console').scrollHeight; info(); };
