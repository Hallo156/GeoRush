// Area 5, Tiles & Farben: every tile's name, group and colours, and the special colours. The code
// of a tile is a contract with the levels and the game and cannot change here.
import { S, commit, deep } from './api.js';
import { GRID, KIND_LABEL, KIND_ORDER, drawCell, drawSwatch, el } from './colors.js';

const $ = (id) => document.getElementById(id);
const EFFECTS = [['', 'feste Farbe'], ['rainbow', 'Regenbogen (Ziel)'], ['rainbow2', 'Regenbogen 2 (Zeitstopp)'], ['key', 'Schlüssel (blinkt)'],
  ['portal', 'Portal (pulsiert)'], ['button', 'Schalter (Farbe seiner Tür)'], ['door', 'Schalttür'], ['fade', 'Verblassen (Finale)'], ['enemy_trail', 'Gegnerspur']];
let previewLevel = null;

export const id = 'tiles';
export const title = 'Tiles & Farben';
export const owns = (file) => file === 'tiles.json' || file === 'screens.json';

export function summary() { return `${S.content.tiles.tiles.length} Tiles in ${new Set(S.content.tiles.tiles.map((t) => t.kind)).size} Gruppen`; }

export function mount() {
  for (const [id, key, label] of [['tlAttack', 'attack_color', 'Angriffsfelder'], ['tlEnemy', 'enemy_marker_color', 'Gegner-Startfeld'], ['tlUnknown', 'unknown_color', 'Unbekannter Code']])
    $(id).addEventListener('change', (e) => edit((d) => { d[key] = e.target.value.toUpperCase(); }, `Farbe ${label}: ${e.target.value.toUpperCase()}`));
  $('tlPreviewLevel').addEventListener('change', (e) => { previewLevel = e.target.value; preview(); });
  $('tlTimestop').addEventListener('change', preview);
}

function edit(change, reason) {
  const doc = deep(S.content.tiles);
  change(doc);
  return commit([{ op: 'put', kind: 'tiles', doc }], reason);
}

const editTile = (code, change, reason) => edit((d) => change(d.tiles.find((t) => t.code === code)), reason);

export function render() {
  const T = S.content.tiles;
  $('tlAttack').value = (T.attack_color || '#FFFF00').toLowerCase();
  $('tlEnemy').value = (T.enemy_marker_color || '#FFFFFF').toLowerCase();
  $('tlUnknown').value = (T.unknown_color || '#000000').toLowerCase();
  const ps = $('tlPreviewLevel');
  if (!previewLevel || !S.content.levels[previewLevel]) previewLevel = S.content.campaign.modes.challenge[0] || Object.keys(S.content.levels)[0];
  ps.replaceChildren(...Object.keys(S.content.levels).sort().map((n) => el('option', { value: n, text: n })));
  ps.value = previewLevel;
  renderTable();
  preview();
}

function colorInput(value, onchange) {
  return el('input', { type: 'color', value: (value || '#000000').toLowerCase(), onchange: (e) => onchange(e.target.value.toUpperCase()) });
}

function specEditor(t, field) {
  const spec = t[field];
  const name = field === 'timestop' ? 'Zeitstopp-Farbe' : 'Farbe';
  if (spec === undefined) {
    return el('span', { class: 'colorspec' }, el('span', { class: 'mute', text: 'schwarz' }),
      el('button', { class: 'ghost', title: 'Eine eigene Zeitstopp-Farbe geben', onclick: () => editTile(t.code, (x) => { x.timestop = typeof x.color === 'string' ? x.color : '#FFFFFF'; }, `${t.name}: eigene ${name}`) }, '+ eigene'));
  }
  const plain = typeof spec === 'string';
  const effect = plain ? '' : spec.effect;
  const box = el('span', { class: 'colorspec' });
  box.append(el('select', {
    title: 'Wie die Kachel im Spiel aussieht',
    onchange: (e) => editTile(t.code, (x) => {
      const v = e.target.value, base = typeof x[field] === 'string' ? x[field] : (x[field].base || '#808080');
      if (!v) x[field] = base;
      else if (v === 'button') x[field] = { effect: v, door: 85 };
      else if (v === 'door') x[field] = { effect: v, base, lock: 1 };
      else if (v === 'rainbow' || v === 'rainbow2' || v === 'fade') x[field] = { effect: v };
      else x[field] = { effect: v, base };
    }, `${t.name}: ${name} ${e.target.value || 'fest'}`),
  }, ...EFFECTS.map(([k, l]) => el('option', { value: k, text: l, selected: k === effect }))));
  if (plain) box.append(colorInput(spec, (v) => editTile(t.code, (x) => { x[field] = v; }, `${t.name}: ${name} ${v}`)));
  else {
    if (spec.base !== undefined) box.append(colorInput(spec.base, (v) => editTile(t.code, (x) => { x[field].base = v; }, `${t.name}: ${name} ${v}`)));
    if (effect === 'door') box.append(el('label', { class: 'mute' }, 'Schloss ', el('input', { type: 'number', min: 1, max: 5, value: spec.lock,
      onchange: (e) => editTile(t.code, (x) => { x[field].lock = Math.max(1, Math.min(5, Number(e.target.value) || 1)); }, `${t.name}: Schloss ${e.target.value}`) })));
    if (effect === 'button') box.append(el('label', { class: 'mute' }, 'Tür ', el('input', { type: 'number', min: 85, max: 89, value: spec.door,
      onchange: (e) => editTile(t.code, (x) => { x[field].door = Math.max(85, Math.min(89, Number(e.target.value) || 85)); }, `${t.name}: öffnet Tür ${e.target.value}`) })));
  }
  if (field === 'timestop') box.append(el('button', { class: 'ghost', title: 'Im Zeitstopp schwarz zeigen', onclick: () => editTile(t.code, (x) => { delete x.timestop; }, `${t.name}: Zeitstopp schwarz`) }, '✕'));
  return box;
}

function renderTable() {
  const T = S.content.tiles, tb = $('tlTable');
  tb.replaceChildren(el('tr', {}, ...['', 'Code', 'Name', 'Gruppe', 'Farbe', 'Im Zeitstopp'].map((h) => el('th', { text: h }))));
  const kinds = [...KIND_ORDER, ...new Set(T.tiles.map((t) => t.kind).filter((k) => !KIND_ORDER.includes(k)))];
  for (const k of kinds) {
    const rows = T.tiles.filter((t) => t.kind === k);
    if (!rows.length) continue;
    tb.append(el('tr', { class: 'group' }, el('td', { colspan: 6, text: KIND_LABEL[k] || k })));
    for (const t of rows) {
      const sw = el('canvas');
      drawSwatch(sw, t.code, 26);
      tb.append(el('tr', {},
        el('td', {}, sw),
        el('td', { class: 'code', text: t.code }),
        el('td', {}, el('input', { value: t.name, onchange: (e) => { const v = e.target.value.trim(); if (v) editTile(t.code, (x) => { x.name = v; }, `Tile ${t.code} heißt jetzt ${v}`); } })),
        el('td', {}, el('select', { onchange: (e) => editTile(t.code, (x) => { x.kind = e.target.value; }, `${t.name} gehört jetzt zu ${KIND_LABEL[e.target.value] || e.target.value}`) },
          ...kinds.map((kk) => el('option', { value: kk, text: KIND_LABEL[kk] || kk, selected: kk === t.kind })))),
        el('td', {}, specEditor(t, 'color')),
        el('td', {}, specEditor(t, 'timestop'))));
    }
  }
}

function preview() {
  const c = $('tlPreview'), lv = S.content.levels[previewLevel];
  if (!lv) return;
  const size = c.clientWidth || 270, r = window.devicePixelRatio || 1, px = size * r / GRID;
  c.width = c.height = Math.round(size * r);
  const ctx = c.getContext('2d'), g = lv.screens[0].grid, ts = $('tlTimestop').checked;
  for (let y = 0; y < GRID; y++) for (let x = 0; x < GRID; x++) drawCell(ctx, g[y][x], Math.round(x * px), Math.round(y * px), Math.ceil(px), ts);
}
