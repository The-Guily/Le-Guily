/* Onglets « Essais » et « Comparer ». */

const STOP = { 0: 'repos', 1: 'équilibre', 2: 'chute', 3: 'défaut', 4: 'batterie faible' };
const SOURCE = { demo: 'simulation', fichier: 'fichier' };
const GAINS = [
  ['angle_kp', 'ANGLE_KP'], ['angle_ki', 'ANGLE_KI'], ['angle_kd', 'ANGLE_KD'], ['max_cmd', 'MAX_CMD'],
  ['speed_kp', 'SPEED_KP'], ['speed_ki', 'SPEED_KI'], ['speed_kd', 'SPEED_KD'], ['max_angle', 'MAX_ANGLE'], ['filter_alpha', 'FILTER_ALPHA'],
];
/* clé, nom, unité, décimales, sens : -1 = plus petit est mieux, 1 = plus grand, 0 = aucun */
const METRICS = [
  ['duration_s', 'Durée analysée', 's', 1, 0],
  ['rms_error_deg', 'Écart moyen à la consigne', '°', 2, -1],
  ['max_error_deg', 'Écart maximal', '°', 1, -1],
  ['mean_error_deg', 'Penchant moyen', '°', 2, 0],
  ['overshoot_pct', 'Dépassement au départ', '%', 0, -1],
  ['settling_s', 'Temps de stabilisation', 's', 2, -1],
  ['osc_freq_hz', 'Fréquence dominante', 'Hz', 1, 0],
  ['osc_amp_deg', 'Amplitude à cette fréquence', '°', 2, -1],
  ['rms_cmd_pct', 'Effort moyen des moteurs', '%', 1, -1],
  ['saturated_pct', 'Temps moteurs à fond', '%', 1, -1],
  ['max_speed_m_s', 'Vitesse maximale', 'm/s', 2, 0],
  ['drift_m', 'Déplacement', 'm', 2, 0],
  ['worst_gap_ms', 'Plus grand trou de mesure', 'ms', 0, -1],
];
const COLORS = ['s1', 's2', 's3', 's4', 's5', 's6'];

let trials = [], current = null;
const picked = [];           /* essais cochés, dans l'ordre : chacun garde sa couleur */
let live = [];               /* graphiques affichés, à libérer avant d'en créer d'autres */
const nameOf = (t) => t.label || `Essai n° ${t.id}`;
const dateOf = (t) => new Date(t.created_at * 1000).toLocaleString('fr-FR', { dateStyle: 'short', timeStyle: 'short' });
const gainText = (v) => (v == null ? '—' : v.toLocaleString('fr-FR', { maximumFractionDigits: 6 }));

async function loadTrials() {
  const list = await attempt(() => api('/api/trials'));
  if (!list) return;
  trials = list;
  for (const id of [...picked]) if (!trials.some((t) => t.id === id)) picked.splice(picked.indexOf(id), 1);
  $('nTrials').textContent = trials.length;
  drawList();
}

/* ---------- Liste ---------- */
function drawList() {
  const q = $('trialSearch').value.trim().toLowerCase(), ul = $('trialList');
  const found = trials.filter((t) => [nameOf(t), t.tags, t.notes, STOP[t.stop_mode]].join(' ').toLowerCase().includes(q));
  ul.innerHTML = found.length ? '' : `<li class="hint">${trials.length ? 'Aucun essai ne correspond.' : 'Pas encore d\'essai.'}</li>`;
  for (const t of found) {
    const li = document.createElement('li');
    li.className = t.id === current ? 'on' : '';
    li.innerHTML = `<input type="checkbox" aria-label="Comparer" ${picked.includes(t.id) ? 'checked' : ''}>
      <div><div class="name">${esc(nameOf(t))}</div>
      <div class="meta">${dateOf(t)} · ${fr(t.duration_ms / 1000)} s · ${STOP[t.stop_mode] || '?'}</div>
      <div>${SOURCE[t.source] ? `<span class="badge">${SOURCE[t.source]}</span>` : ''}${t.complete ? '' : '<span class="badge">incomplet</span>'}${t.tags.split(',').map((g) => g.trim()).filter(Boolean).map((g) => `<span class="badge">${esc(g)}</span>`).join('')}</div></div>`;
    const box = li.querySelector('input');
    box.onclick = (e) => {
      e.stopPropagation();
      if (box.checked && picked.length >= 6) { box.checked = false; return toast('6 essais au maximum : décoche-en un.'); }
      if (box.checked) picked.push(t.id); else picked.splice(picked.indexOf(t.id), 1);
      $('nCompare').textContent = picked.length;
    };
    li.onclick = () => openTrial(t.id);
    ul.append(li);
  }
  $('nCompare').textContent = picked.length;
  if (!current) $('detail').innerHTML = trials.length
    ? '<section class="card empty"><b>Choisis un essai</b>Ses courbes et ses résultats s\'afficheront ici.</section>'
    : '<section class="card empty"><b>Aucun essai pour le moment</b>Connecte le câble USB et récupère l\'essai du robot, ou lance un essai simulé pour découvrir l\'analyse.</section>';
}
$('trialSearch').oninput = drawList;

/* ---------- Un essai ---------- */
function clearPlots() { live.forEach((p) => p.destroy()); live = []; }
const legend = (series) => `<div class="legend">${series.map((s) => `<span style="color:${C[s.color]}"><i class="sw${s.dash ? ' dash' : ''}" style="background:var(--${s.color})"></i><span style="color:var(--ink-2)">${esc(s.name)}</span></span>`).join('')}</div>`;

function plotBlock(id, title, series, height) {
  return `<div class="plot-title"><b>${title}</b>${series.length > 1 ? legend(series) : ''}<button class="btn small" data-png="${id}">Image</button></div>
    <div class="plot"${height ? ` style="height:${height}px"` : ''}><canvas id="${id}"></canvas><div class="tip"></div></div>`;
}
/* title : fonction, car l'essai peut être renommé après l'affichage */
function wirePng(root, title, map) {
  root.querySelectorAll('[data-png]').forEach((b) => {
    b.onclick = () => {
      const [plot, name] = map[b.dataset.png], full = title();
      exportFile({ name: `${full} - ${name}.png`, base64: plot.png(`${full} : ${name}`, plot.series.length > 1 ? plot.series : []) });
    };
  });
}

async function openTrial(id) {
  const [t, a, logs] = await attempt(() => Promise.all([api(`/api/trials/${id}`), api(`/api/trials/${id}/analysis`), api(`/api/trials/${id}/logs`)])) || [];
  if (!t) return;
  current = id;
  if (tab !== 'essais') openTab('essais');
  clearPlots();
  drawList();
  const s = t.series, title = () => nameOf(trials.find((o) => o.id === id) || t);
  const angle = [{ name: 'Angle mesuré', color: 's1', x: s.t, y: s.angle }, { name: 'Consigne', color: 's2', dash: true, x: s.t, y: s.target }];
  const speed = [{ name: 'Vitesse', color: 's1', x: s.t, y: s.speed }], cmd = [{ name: 'Commande', color: 's1', x: s.t, y: s.cmd }];
  const root = $('detail');
  root.innerHTML = `
    <section class="card">
      <div class="detail-head">
        <input class="title-input" id="dLabel" value="${esc(t.label)}" placeholder="Essai n° ${t.id}" aria-label="Nom de l'essai">
        <button class="btn small" id="dCsv">Exporter en CSV</button>
        <button class="btn small danger" id="dDelete">Supprimer</button>
      </div>
      <p class="hint" style="margin:4px 0 12px">${dateOf(t)} · ${fr(t.duration_ms / 1000)} s · ${t.count} mesures${t.complete ? '' : ` sur ${t.expected}`} · arrêt : <b>${STOP[t.stop_mode] || 'inconnu'}</b>${SOURCE[t.source] ? ' · ' + SOURCE[t.source] : ''}</p>
      <div class="gains">${GAINS.map(([k, n]) => `<span>${n} <b>${gainText(t.gains[k])}</b></span>`).join('')}</div>
    </section>
    <section class="card">
      <h2>Résultats <span class="sub" id="dWindow"></span></h2>
      <div class="results" id="dResults"></div><ul class="hints" id="dHints"></ul>
    </section>
    <section class="card">
      <h2>Courbes <span class="sub">glisse pour zoomer, double-clic pour tout revoir</span></h2>
      ${plotBlock('pAngle', 'Inclinaison (°)', angle, 240)}${plotBlock('pSpeed', 'Vitesse (m/s)', speed, 160)}${plotBlock('pCmd', 'Commande des moteurs (%)', cmd, 160)}
    </section>
    <section class="card" id="dSpecCard">
      <h2>Oscillations <span class="sub">un pic haut = le robot oscille à cette fréquence</span></h2><div id="dSpec"></div>
    </section>
    <section class="card">
      <h2>Notes</h2>
      <textarea class="field" id="dNotes" placeholder="Sol, charge, ce que tu as observé…">${esc(t.notes)}</textarea>
      <input class="field" id="dTags" value="${esc(t.tags)}" placeholder="Étiquettes, séparées par des virgules" style="width:100%;margin-top:8px">
    </section>
    <section class="card">
      <h2>Logs du robot pendant l'essai</h2>
      ${logs.length ? '<div class="console mini" id="dLogs"></div>' : '<p class="hint" style="margin:0">Aucun : le câble USB n\'était pas branché pendant cet essai.</p>'}
    </section>`;
  if (logs.length) logs.forEach((e) => $('dLogs').append(logRow(e)));

  const group = {};
  const pa = new Lines($('pAngle'), { series: angle, unit: '°', dec: 2, group, minRange: 2 });
  const ps = new Lines($('pSpeed'), { series: speed, unit: 'm/s', dec: 3, group });
  const pc = new Lines($('pCmd'), { series: cmd, unit: '%', dec: 1, group, minRange: 5 });
  live = [pa, ps, pc];
  pa.all();
  wirePng(root, title, { pAngle: [pa, 'inclinaison'], pSpeed: [ps, 'vitesse'], pCmd: [pc, 'commande'] });

  let request = 0;
  const showAnalysis = (r) => {
    const m = r.metrics;
    $('dWindow').textContent = `de ${fr(m.start_s)} à ${fr(m.end_s)} s`;
    $('dResults').innerHTML = METRICS.map(([k, n, u, d]) => `<div class="result"><div class="v num">${fr(m[k], d)}${m[k] == null ? '' : `<small>${u}</small>`}</div><div class="l">${n}</div></div>`).join('');
    $('dHints').innerHTML = r.hints.map(([k, text]) => `<li data-k="${k}"><i>${{ ok: '✓', warn: '!', info: 'i' }[k]}</i><span>${esc(text)}</span></li>`).join('');
    const old = live[3];
    if (old) { old.destroy(); live.length = 3; }
    if (!r.spectrum.freq.length) { $('dSpec').innerHTML = '<p class="hint" style="margin:0">Partie trop courte pour chercher une oscillation.</p>'; return; }
    const series = [{ name: 'Amplitude', color: 's1', x: r.spectrum.freq, y: r.spectrum.amp }];
    $('dSpec').innerHTML = plotBlock('pSpec', 'Amplitude (°)', series, 180);
    const p = new Lines($('pSpec'), { series, unit: '°', dec: 3, xLabel: 'fréquence (Hz)', xUnit: 'Hz', fromZero: true });
    live.push(p);
    wirePng($('dSpec'), title, { pSpec: [p, 'oscillations'] });
  };
  showAnalysis(a);
  group.onZoom = async (view) => {
    const n = ++request;
    const r = await attempt(() => api(`/api/trials/${id}/analysis` + (view ? `?start=${view[0]}&end=${view[1]}` : '')));
    if (r && n === request && current === id) showAnalysis(r);   /* ignore une réponse dépassée */
  };

  const save = (field, el) => { el.onchange = () => attempt(async () => { await api(`/api/trials/${id}`, { [field]: el.value.trim() }); await loadTrials(); }); };
  save('label', $('dLabel')); save('notes', $('dNotes')); save('tags', $('dTags'));
  $('dCsv').onclick = () => exportFile({}, `/api/trials/${id}/csv`);
  $('dDelete').onclick = async () => {
    const ok = await ask('Supprimer cet essai ?', `« ${nameOf(t)} » et ses ${t.count} mesures seront effacés de la base. C'est définitif.`, [{ label: 'Supprimer définitivement', value: true, danger: true }]);
    if (!ok) return;
    await attempt(() => api(`/api/trials/${id}/delete`, {}));
    clearPlots();
    current = null;
    await loadTrials();
  };
}

/* ---------- Récupération, import, simulation ---------- */
function onDump(e) {
  const box = $('dump');
  box.hidden = false;
  $('dumpText').textContent = e.message || (e.total ? `Récupération : ${e.got} lignes sur ${e.total}` : 'Le robot prépare l\'envoi…');
  box.querySelector('.bar').hidden = e.state !== 'progress';
  $('dumpBar').style.width = e.total ? (100 * e.got) / e.total + '%' : '0';
  $('btnDump').disabled = e.state === 'progress';
  $('dumpRetry').hidden = !['partial', 'error'].includes(e.state);
  $('dumpKeep').hidden = e.state !== 'partial';
  if (e.state === 'saved' || e.state === 'known') {
    toast(e.message);
    box.hidden = true;
    loadTrials().then(() => openTrial(e.trial));
  }
}
async function dump() {
  if (links.usb.state !== 'on') return toast('Connecte d\'abord le câble USB.', 'err');
  if (await attempt(() => api('/api/usb/dump', {})) === null) $('btnDump').disabled = false;
}
$('btnDump').onclick = dump;
$('dumpRetry').onclick = dump;
$('dumpKeep').onclick = () => attempt(() => api('/api/usb/keep', {}));
$('btnImport').onclick = () => $('fileImport').click();
$('fileImport').onchange = async (e) => {
  const file = e.target.files[0];
  e.target.value = '';
  if (file) await attempt(async () => api('/api/import', { text: await file.text() }));
};
$('btnBackup').onclick = () => exportFile({}, '/api/backup');
$('btnExports').onclick = () => attempt(() => api('/api/exports/open', {}));
$('btnSim').onclick = () => {
  const d = $('dialog'), fields = [['angle_kp', 700], ['angle_ki', 0], ['angle_kd', 60], ['speed_kp', 0.1]];
  d.innerHTML = `<h2>Essai simulé</h2><p>Un modèle très simplifié, pour découvrir l'analyse. Ses gains ne conviennent pas au vrai robot.</p>
    <div class="form">${fields.map(([k, v]) => `<label>${k.toUpperCase()}<input class="field" type="number" step="any" name="${k}" value="${v}"></label>`).join('')}</div>
    <div class="row"><button class="btn" id="simNo">Annuler</button><button class="btn primary" id="simYes">Simuler</button></div>`;
  d.onclose = null;
  $('simNo').onclick = () => d.close();
  $('simYes').onclick = () => {
    const gains = Object.fromEntries([...d.querySelectorAll('input')].map((i) => [i.name, +i.value || 0]));
    d.close();
    attempt(() => api('/api/demo', { gains }));
  };
  d.showModal();
};

/* ---------- Comparer ---------- */
let scatter = null, cmpPlots = [];
async function drawCompare() {
  cmpPlots.forEach((p) => p.destroy()); cmpPlots = [];
  const card = $('cmpCard');
  drawScatter();
  if (picked.length < 2) {
    card.innerHTML = '<div class="empty"><b>Coche au moins deux essais</b>Dans l\'onglet Essais, coche ceux que tu veux superposer ici.</div>';
    return;
  }
  const ids = [...picked];
  const all = await attempt(() => Promise.all(ids.map((id) => Promise.all([api(`/api/trials/${id}`), api(`/api/trials/${id}/analysis`)]))));
  if (!all || tab !== 'comparer' || ids.join() !== picked.join()) return;
  const T = all.map(([t]) => t), M = all.map(([, a]) => a.metrics);
  const err = T.map((t, i) => ({ name: nameOf(t), color: COLORS[i], x: t.series.t, y: t.series.angle.map((v, k) => v - t.series.target[k]) }));
  const spec = all.map(([t, a], i) => ({ name: nameOf(t), color: COLORS[i], x: a.spectrum.freq, y: a.spectrum.amp })).filter((s) => s.x.length);
  const row = (name, cells) => `<tr><td>${name}</td>${cells.join('')}</tr>`;
  const gains = GAINS.map(([k, n]) => {
    const differ = new Set(T.map((t) => t.gains[k])).size > 1;
    return row(n, T.map((t) => `<td class="r${differ ? ' diff' : ''}">${gainText(t.gains[k])}</td>`));
  });
  const metrics = METRICS.map(([k, n, u, d, way]) => {
    const v = M.map((m) => m[k]), known = v.filter((x) => x != null);
    const best = way && new Set(known.map((x) => fr(x, d))).size > 1 ? (way < 0 ? Math.min(...known) : Math.max(...known)) : null;
    return row(`${n} (${u})`, v.map((x) => `<td class="r${best != null && x != null && fr(x, d) === fr(best, d) ? ' best' : ''}">${fr(x, d)}</td>`));
  });
  card.innerHTML = `<h2>Comparaison</h2>
    ${plotBlock('cErr', 'Écart à la consigne (°)', err, 260)}
    ${spec.length ? plotBlock('cSpec', 'Oscillations : amplitude (°)', spec, 200) : ''}
    <div class="tablescroll" style="margin-top:16px"><table class="compare-table">
      <thead><tr><th></th>${T.map((t, i) => `<th class="r"><i class="sw" style="background:var(--${COLORS[i]})"></i>${esc(nameOf(t))}</th>`).join('')}</tr></thead>
      <tbody><tr class="sep"><td colspan="${T.length + 1}">Gains (surlignés s'ils diffèrent)</td></tr>${gains.join('')}
      <tr class="sep"><td colspan="${T.length + 1}">Résultats (✓ le meilleur)</td></tr>${row('Arrêt', T.map((t) => `<td class="r">${STOP[t.stop_mode]}</td>`))}${metrics.join('')}</tbody></table></div>
    <p class="hint" style="margin:10px 0 0">Deux essais ne se comparent bien que dans les mêmes conditions : même sol, même charge, même batterie.</p>`;
  const map = { cErr: [new Lines($('cErr'), { series: err, unit: '°', dec: 2, minRange: 2 }), 'écart à la consigne'] };
  if (spec.length) map.cSpec = [new Lines($('cSpec'), { series: spec, unit: '°', dec: 3, xLabel: 'fréquence (Hz)', xUnit: 'Hz', fromZero: true }), 'oscillations'];
  cmpPlots = Object.values(map).map(([p]) => p);
  wirePng(card, () => 'Comparaison', map);
}
onTab.comparer = drawCompare;

for (const [k, n] of GAINS) $('scX').add(new Option(n, 'g:' + k));
for (const [k, n, u] of METRICS) { $('scX').add(new Option(`${n} (${u})`, 'm:' + k)); $('scY').add(new Option(`${n} (${u})`, 'm:' + k)); }
$('scY').value = 'm:rms_error_deg';
function drawScatter() {
  if (!scatter) scatter = new Scatter($('scatter'), openTrial);
  const get = (t, key) => (key[0] === 'g' ? t.gains : t.metrics)[key.slice(2)];
  const text = (v, key) => (key[0] === 'g' ? gainText(v) : fr(v, 2));
  const kx = $('scX').value, ky = $('scY').value;
  const pts = trials.filter((t) => $('scDemo').checked || t.source !== 'demo')
    .map((t) => ({ id: t.id, name: nameOf(t), hollow: t.source === 'demo', x: get(t, kx), y: get(t, ky), xt: text(get(t, kx), kx), yt: text(get(t, ky), ky) }))
    .filter((p) => p.x != null && p.y != null);
  scatter.set(pts, $('scX').selectedOptions[0].text, $('scY').selectedOptions[0].text);
}
$('scX').onchange = $('scY').onchange = $('scDemo').onchange = drawScatter;
$('scPng').onclick = () => exportFile({ name: 'Tous les essais.png', base64: scatter.png(`${scatter.yLabel} selon ${scatter.xLabel}`) });
