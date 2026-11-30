// Area 1, Levels: the list by campaign order, the painter with its palette, the windows of a
// multi-screen level, and the level's name, music and use.
import { S, commit, deep, play } from './api.js';
import { GRID, codeName, drawThumb, el } from './colors.js';
import { Palette } from './palette.js';
import { Painter } from './painter.js';
import { NAME_RE, ask, confirmBox, nav, status } from './ui.js';

const $ = (id) => document.getElementById(id);
const sel = { level: null, screen: 0 };
let painter, palette, mapDrag = null;

export const id = 'levels';
export const title = 'Levels';
export const owns = (file) => file.startsWith('levels/');
export const current = () => sel.level;

const level = () => (S.content && sel.level ? S.content.levels[sel.level] : null);
const screen = () => { const l = level(); return l ? l.screens[Math.min(sel.screen, l.screens.length - 1)] : null; };

export function summary() {
  const all = Object.values(S.content.levels);
  const multi = all.filter((l) => l.screens.length > 1).length;
  return `${all.length} Levels · ${multi} mit mehreren Fenstern`;
}

// Where the campaign uses a level: [{mode, label, index}]
export function uses(name) {
  const c = S.content.campaign, out = [];
  if (c.loading === name) out.push({ mode: 'loading', label: 'Ladebild', index: 0 });
  const label = { normal: 'Normal', challenge: 'Challenge', secret: 'Geheim' };
  for (const m of ['normal', 'challenge', 'secret']) {
    const i = (c.modes[m] || []).indexOf(name);
    if (i >= 0) out.push({ mode: m, label: `${label[m]} ${i + 1}`, index: i });
  }
  return out;
}

export function mount() {
  palette = new Palette($('lvPalette'), $('lvCurrent'), { enemies: true, attacks: false, skipKinds: ['spur'], start: 40, onPick: () => {} });
  painter = new Painter($('lvCanvas'), $('lvWrap'), {
    grid: () => (screen() ? screen().grid : null),
    primary: () => palette.code,
    secondary: () => 0,
    pick: (code) => { palette.pick(code); painter.setTool('pen'); },
    hover: (x, y, code) => status(x < 0 ? `${sel.level || ''}` : `${sel.level} · Fenster ${sel.screen + 1} · x ${x}, y ${y} · ${code} ${codeName(code)}`),
    commit: (cells, what) => commit([{ op: 'set_cells', level: sel.level, screen: sel.screen, cells }],
      `${what}: ${cells.length} Zelle${cells.length === 1 ? '' : 'n'} in ${sel.level}`),
    readonly: () => !level(),
  });
  const lines = el('label', { class: 'check', style: 'margin:0 6px' }, el('input', { type: 'checkbox', checked: true, onchange: (e) => { painter.lines = e.target.checked; painter.draw(); } }), 'Linien');
  const ts = el('label', { class: 'check', style: 'margin:0 6px', title: 'Die Farben, die das Spiel im Zeitstopp zeigt' },
    el('input', { type: 'checkbox', onchange: (e) => { painter.timestop = e.target.checked; painter.draw(); } }), 'Zeitstopp');
  painter.toolbar($('lvTools'), [el('span', { class: 'tabs', id: 'lvTabs' }), el('span', { class: 'grow' }), lines, ts]);

  $('lvSearch').addEventListener('input', renderList);
  $('lvNew').addEventListener('click', newLevel);
  $('lvRename').addEventListener('click', rename);
  $('lvName').addEventListener('keydown', (e) => { if (e.key === 'Enter') rename(); });
  $('lvMusic').addEventListener('change', setMusic);
  $('lvPlay').addEventListener('click', () => sel.level && play(sel.level, $('playMode').value));
  $('lvDuplicate').addEventListener('click', duplicate);
  $('lvDelete').addEventListener('click', remove);
  $('lvAddScreen').addEventListener('click', addScreen);
  $('lvDelScreen').addEventListener('click', removeScreen);
  const map = $('lvMap');
  map.addEventListener('pointerdown', mapDown);
  map.addEventListener('pointermove', mapMove);
  map.addEventListener('pointerup', mapUp);
}

export function render() {
  if (!sel.level || !S.content.levels[sel.level]) {
    sel.level = S.content.campaign.modes.normal[0] || Object.keys(S.content.levels)[0] || null;
    sel.screen = 0;
  }
  const l = level();
  if (l && sel.screen >= l.screens.length) sel.screen = 0;
  palette.render();
  renderList();
  renderTabs();
  renderMap();
  renderProps();
  painter.resize();
  nav.top();
}

export function show(target) {
  if (target.level && S.content.levels[target.level]) { sel.level = target.level; sel.screen = Math.max(0, target.screen || 0); }
  render();
  if (target.x >= 0 && target.y >= 0) painter.pointAt(target.x, target.y);
}

export function key(e) { return painter.key(e); }

// ---------------------------------------------------------------- the list

function renderList() {
  const q = $('lvSearch').value.trim().toLowerCase();
  const c = S.content.campaign, box = $('lvList');
  const seen = new Set();
  const groups = [
    ['Normal', c.modes.normal || []], ['Challenge', c.modes.challenge || []], ['Geheim', c.modes.secret || []],
    ['Ladebild', [c.loading]],
  ];
  const rest = Object.keys(S.content.levels).filter((n) => !groups.some((g) => g[1].includes(n))).sort();
  groups.push(['Nicht in der Kampagne', rest]);
  const findings = levelFindings();
  box.replaceChildren();
  for (const [label, names] of groups) {
    const shown = names.filter((n) => S.content.levels[n] && !seen.has(n) && (!q || n.toLowerCase().includes(q)));
    if (!shown.length) continue;
    box.append(el('div', { class: 'group-title' }, label, el('span', { class: 'chip', text: shown.length })));
    shown.forEach((n) => {
      seen.add(n);
      const lv = S.content.levels[n];
      const th = el('canvas');
      drawThumb(th, lv.screens[0].grid, 2);
      const f = findings[n];
      const u = uses(n);
      const meta = [u.map((x) => x.label).join(' · ') || 'frei', lv.screens.length > 1 ? `${lv.screens.length} Fenster` : ''].filter(Boolean).join(' · ');
      box.append(el('div', {
        class: 'card' + (n === sel.level ? ' on' : ''), title: n,
        onclick: () => { sel.level = n; sel.screen = 0; render(); },
        ondblclick: () => play(n, $('playMode').value),
      }, th, el('div', { class: 'meta' }, el('b', { text: n }), el('span', { text: meta })),
      f ? el('span', { class: 'dot ' + (f.errors ? 'bad' : 'warn'), title: `${f.errors} Fehler, ${f.warnings} Warnungen` }) : null));
    });
  }
  const on = box.querySelector('.card.on');
  if (on && !q) on.scrollIntoView({ block: 'nearest' });
}

function levelFindings() {
  const out = {};
  if (!S.check || !S.check.findings) return out;
  for (const f of S.check.findings) {
    if (!f.file.startsWith('levels/')) continue;
    const n = f.file.slice(7, -5);
    out[n] = out[n] || { errors: 0, warnings: 0 };
    out[n][f.severity === 'error' ? 'errors' : 'warnings']++;
  }
  return out;
}

// ---------------------------------------------------------------- windows

function renderTabs() {
  const l = level(), box = $('lvTabs');
  box.replaceChildren();
  if (!l || l.screens.length < 2) return;
  l.screens.forEach((s, i) => box.append(el('button', {
    class: i === sel.screen ? 'on' : '', title: `Fenster ${i + 1} (Versatz ${s.x}, ${s.y})`,
    onclick: () => { sel.screen = i; render(); },
  }, `${i + 1}`)));
}

function mapLayout() {
  const l = level(), cvs = $('lvMap');
  const xs = l.screens.map((s) => s.x), ys = l.screens.map((s) => s.y);
  const x0 = Math.min(...xs) - 1, x1 = Math.max(...xs) + 1, y0 = Math.min(...ys) - 1, y1 = Math.max(...ys) + 1;
  const W = cvs.clientWidth || 270, H = cvs.clientHeight || 150;
  const cell = Math.floor(Math.min(W / (x1 - x0 + 1), H / (y1 - y0 + 1)));
  const ox = Math.floor((W - cell * (x1 - x0 + 1)) / 2), oy = Math.floor((H - cell * (y1 - y0 + 1)) / 2);
  return { x0, y0, x1, y1, cell, ox, oy, W, H };
}

function renderMap() {
  const l = level(), cvs = $('lvMap');
  $('lvScreenCount').textContent = l ? `${l.screens.length}` : '';
  $('lvDelScreen').disabled = !l || l.screens.length < 2;
  if (!l) return;
  const L = mapLayout(), r = window.devicePixelRatio || 1;
  cvs.width = L.W * r; cvs.height = L.H * r;
  const ctx = cvs.getContext('2d');
  ctx.scale(r, r);
  ctx.strokeStyle = 'rgba(128,128,128,.35)';
  ctx.setLineDash([3, 3]);
  for (let gx = L.x0; gx <= L.x1; gx++) for (let gy = L.y0; gy <= L.y1; gy++)
    ctx.strokeRect(L.ox + (gx - L.x0) * L.cell + 2.5, L.oy + (gy - L.y0) * L.cell + 2.5, L.cell - 5, L.cell - 5);
  ctx.setLineDash([]);
  const tmp = document.createElement('canvas');
  l.screens.forEach((s, i) => {
    let gx = s.x, gy = s.y;
    if (mapDrag && mapDrag.index === i && mapDrag.to) { gx = mapDrag.to.x; gy = mapDrag.to.y; }
    drawThumb(tmp, s.grid, 1);
    const px = L.ox + (gx - L.x0) * L.cell + 3, py = L.oy + (gy - L.y0) * L.cell + 3, sz = L.cell - 6;
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(tmp, px, py, sz, sz);
    ctx.strokeStyle = i === sel.screen ? '#5b8def' : 'rgba(128,128,128,.8)';
    ctx.lineWidth = i === sel.screen ? 3 : 1;
    ctx.strokeRect(px - 1, py - 1, sz + 2, sz + 2);
    ctx.fillStyle = '#fff'; ctx.strokeStyle = '#000'; ctx.lineWidth = 3;
    ctx.font = 'bold 12px system-ui'; ctx.strokeText(`${i + 1}`, px + 4, py + 14); ctx.fillText(`${i + 1}`, px + 4, py + 14);
  });
}

function mapCell(e) {
  const L = mapLayout(), r = $('lvMap').getBoundingClientRect();
  const gx = Math.floor((e.clientX - r.left - L.ox) / L.cell) + L.x0, gy = Math.floor((e.clientY - r.top - L.oy) / L.cell) + L.y0;
  return { x: gx, y: gy };
}

function mapDown(e) {
  const l = level();
  if (!l) return;
  const p = mapCell(e);
  const i = l.screens.findIndex((s) => s.x === p.x && s.y === p.y);
  if (i < 0) return;
  sel.screen = i;
  mapDrag = { index: i, from: p, to: null };
  $('lvMap').setPointerCapture(e.pointerId);
  render();
}

function mapMove(e) {
  if (!mapDrag) return;
  const p = mapCell(e);
  mapDrag.to = p.x === mapDrag.from.x && p.y === mapDrag.from.y ? null : p;
  renderMap();
}

function mapUp() {
  if (!mapDrag) return;
  const d = mapDrag;
  mapDrag = null;
  const l = level();
  if (!d.to || l.screens.some((s) => s.x === d.to.x && s.y === d.to.y)) { renderMap(); return; }
  commit([{ op: 'move_screen', level: sel.level, screen: d.index, x: d.to.x, y: d.to.y }],
    `Fenster ${d.index + 1} von ${sel.level} nach ${d.to.x}, ${d.to.y} verschoben`);
}

function addScreen() {
  const l = level();
  if (!l) return;
  const s = screen();
  const taken = (x, y) => l.screens.some((o) => o.x === x && o.y === y);
  const spot = [[1, 0], [0, 1], [-1, 0], [0, -1], [1, 1], [-1, 1], [1, -1], [-1, -1]].map(([dx, dy]) => ({ x: s.x + dx, y: s.y + dy }))
    .find((p) => !taken(p.x, p.y));
  if (!spot) return;
  sel.screen = l.screens.length;
  commit([{ op: 'add_screen', level: sel.level, x: spot.x, y: spot.y, grid: emptyGrid(false) }], `Fenster zu ${sel.level} hinzugefügt`);
}

async function removeScreen() {
  const l = level();
  if (!l || l.screens.length < 2) return;
  if (!(await confirmBox(`Fenster ${sel.screen + 1} entfernen?`, `Das Fenster und alles darin verschwindet aus ${sel.level}. Rückgängig geht.`, 'Entfernen'))) return;
  const i = sel.screen;
  sel.screen = 0;
  commit([{ op: 'remove_screen', level: sel.level, screen: i }], `Fenster ${i + 1} aus ${sel.level} entfernt`);
}

// ---------------------------------------------------------------- the level's properties

function renderProps() {
  const l = level();
  $('lvName').value = l ? sel.level : '';
  const m = $('lvMusic');
  m.replaceChildren(el('option', { value: '', text: 'Zufall aus dem Pool' }), ...S.music.map((t) => el('option', { value: t.file, text: t.file })));
  m.value = l && l.music ? l.music : '';
  const u = $('lvUses');
  const list = l ? uses(sel.level) : [];
  u.replaceChildren(...(list.length ? list.map((x) => el('span', { class: 'chip', text: x.label, title: 'In der Kampagne zeigen', onclick: () => nav.goto('campaign') }))
    : [el('span', { class: 'chip', text: 'nicht in der Kampagne', onclick: () => nav.goto('campaign') })]));
  for (const b of ['lvRename', 'lvPlay', 'lvDuplicate', 'lvDelete', 'lvAddScreen']) $(b).disabled = !l;
}

function emptyGrid(frame = true) {
  const g = Array.from({ length: GRID }, () => Array(GRID).fill(0));
  if (frame) {
    for (let i = 0; i < GRID; i++) { g[0][i] = g[GRID - 1][i] = g[i][0] = g[i][GRID - 1] = 40; }
    g[GRID - 2][2] = 1;
    g[GRID - 2][GRID - 3] = 4;
  }
  return g;
}

async function askName(title, value) {
  for (;;) {
    const n = await ask({ title, text: 'Buchstaben, Ziffern, _ und -; der Name ist auch der Dateiname.', value, ok: 'OK' });
    if (n === null) return null;
    if (!NAME_RE.test(n)) { status('Der Name passt nicht: nur Buchstaben, Ziffern, _ und -.'); value = n; continue; }
    if (S.content.levels[n]) { status(`Ein Level ${n} gibt es schon.`); value = n; continue; }
    return n;
  }
}

async function newLevel() {
  const n = await askName('Neues Level', 'NeuesLevel');
  if (!n) return;
  sel.level = n; sel.screen = 0;
  commit([{ op: 'put', kind: 'level', name: n, doc: { screens: [{ x: 0, y: 0, grid: emptyGrid(true) }] } }], `Level ${n} angelegt`);
}

async function duplicate() {
  const l = level();
  if (!l) return;
  const n = await askName(`${sel.level} kopieren`, `${sel.level}2`);
  if (!n) return;
  const doc = deep(l);
  sel.level = n;
  commit([{ op: 'put', kind: 'level', name: n, doc }], `Level ${n} als Kopie angelegt`);
}

async function rename() {
  const l = level(), n = $('lvName').value.trim();
  if (!l || n === sel.level) return;
  if (!NAME_RE.test(n)) { status('Der Name passt nicht: nur Buchstaben, Ziffern, _ und -.'); return; }
  const old = sel.level;
  sel.level = n;
  if (!(await commit([{ op: 'rename', kind: 'level', from: old, to: n }], `Level ${old} heißt jetzt ${n}`))) sel.level = old;
}

async function remove() {
  const l = level();
  if (!l) return;
  const name = sel.level, u = uses(name);
  const text = u.length ? `Es steht in der Kampagne (${u.map((x) => x.label).join(', ')}) und wird dort mit entfernt. Rückgängig geht.` : 'Rückgängig geht.';
  if (!(await confirmBox(`${name} löschen?`, text, 'Löschen'))) return;
  if (S.content.campaign.loading === name) { status('Das Ladebild-Level kann nicht weg: erst in der Kampagne ein anderes wählen.'); return; }
  const ops = [];
  for (const m of ['normal', 'challenge', 'secret']) {
    const list = S.content.campaign.modes[m] || [];
    if (list.includes(name)) ops.push({ op: 'set_campaign', mode: m, levels: list.filter((x) => x !== name) });
  }
  ops.push({ op: 'delete', kind: 'level', name });
  sel.level = null;
  commit(ops, `Level ${name} gelöscht`);
}

function setMusic() {
  const l = level();
  if (!l) return;
  const doc = deep(l), v = $('lvMusic').value;
  if (v) doc.music = v; else delete doc.music;
  commit([{ op: 'put', kind: 'level', name: sel.level, doc }], v ? `${sel.level} spielt ${v}` : `${sel.level} spielt Musik aus dem Pool`);
}
