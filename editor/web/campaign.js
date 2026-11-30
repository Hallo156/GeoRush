// Area 2, Kampagne: the three level orders side by side plus the levels in none of them.
// Drag a level into a column at a place; the drop is one step for every column it touched.
import { S, commit } from './api.js';
import { drawThumb, el } from './colors.js';
import { nav } from './ui.js';

const $ = (id) => document.getElementById(id);
const COLS = [
  { mode: 'normal', label: 'Normal' }, { mode: 'challenge', label: 'Challenge' }, { mode: 'secret', label: 'Geheim' },
  { mode: null, label: 'Nicht verwendet' },
];
let drag = null;

export const id = 'campaign';
export const title = 'Kampagne';
export const owns = (file) => file === 'campaign.json';

export function summary() {
  const m = S.content.campaign.modes;
  return `Normal ${m.normal.length} · Challenge ${m.challenge.length} · Geheim ${m.secret.length}`;
}

export function mount() {
  $('cpLoading').addEventListener('change', (e) => {
    const doc = JSON.parse(JSON.stringify(S.content.campaign));
    doc.loading = e.target.value;
    commit([{ op: 'put', kind: 'campaign', doc }], `Ladebild ist jetzt ${e.target.value}`);
  });
}

function unused() {
  const m = S.content.campaign.modes;
  const all = new Set([...m.normal, ...m.challenge, ...m.secret, S.content.campaign.loading]);
  return Object.keys(S.content.levels).filter((n) => !all.has(n)).sort();
}

export function render() {
  const c = S.content.campaign;
  const lsel = $('cpLoading');
  lsel.replaceChildren(...Object.keys(S.content.levels).sort().map((n) => el('option', { value: n, text: n })));
  lsel.value = c.loading;
  const board = $('cpBoard');
  board.replaceChildren();
  for (const col of COLS) {
    const names = col.mode ? c.modes[col.mode] : unused();
    const drop = el('div', { class: 'drop', 'data-mode': col.mode || '' });
    names.forEach((n, i) => drop.append(item(n, i, col.mode)));
    drop.addEventListener('dragover', (e) => over(e, drop));
    drop.addEventListener('dragleave', (e) => { if (!drop.contains(e.relatedTarget)) clearMarker(); });
    drop.addEventListener('drop', (e) => dropOn(e, drop, col.mode));
    board.append(el('div', { class: 'col' + (col.mode ? '' : ' unused') },
      el('div', { class: 'chead' }, el('b', { text: col.label }), el('span', { class: 'chip', text: names.length })), drop));
  }
}

function item(name, index, mode) {
  const th = el('canvas');
  const lv = S.content.levels[name];
  if (lv) drawThumb(th, lv.screens[0].grid, 2);
  const acts = mode ? el('span', { class: 'acts' },
    el('button', { title: 'Nach oben', onclick: (e) => { e.stopPropagation(); shift(mode, index, -1); } }, '▲'),
    el('button', { title: 'Nach unten', onclick: (e) => { e.stopPropagation(); shift(mode, index, 1); } }, '▼'),
    el('button', { title: 'Aus dieser Folge nehmen', onclick: (e) => { e.stopPropagation(); move(name, mode, index, null, 0); } }, '✕')) : null;
  const it = el('div', {
    class: 'item', draggable: 'true', title: `${name} – Doppelklick öffnet es`,
    ondblclick: () => nav.goto('levels', { level: name }),
    ondragstart: (e) => { drag = { name, mode, index }; e.dataTransfer.effectAllowed = 'move'; e.dataTransfer.setData('text/plain', name); it.classList.add('dragging'); },
    ondragend: () => { it.classList.remove('dragging'); clearMarker(); drag = null; },
  }, el('span', { class: 'idx', text: mode ? index + 1 : '' }), th, el('span', { class: 'nm', text: name }), acts);
  if (!lv) it.title = `${name} fehlt in data/levels`;
  return it;
}

function clearMarker() { for (const m of document.querySelectorAll('.drop .marker')) m.remove(); }

function slot(e, drop) {
  const items = [...drop.querySelectorAll('.item:not(.dragging)')];
  for (let i = 0; i < items.length; i++) {
    const r = items[i].getBoundingClientRect();
    if (e.clientY < r.top + r.height / 2) return { index: i, before: items[i] };
  }
  return { index: items.length, before: null };
}

function over(e, drop) {
  if (!drag) return;
  e.preventDefault();
  clearMarker();
  if (!drop.dataset.mode) return;  // the unused column has no order
  const s = slot(e, drop);
  const m = el('div', { class: 'marker' });
  if (s.before) drop.insertBefore(m, s.before); else drop.append(m);
}

function dropOn(e, drop, mode) {
  e.preventDefault();
  clearMarker();
  if (!drag) return;
  const s = slot(e, drop);
  move(drag.name, drag.mode, drag.index, mode, s.index);
}

// One step: out of `from` (at index), into `to` (at index; null = no column).
function move(name, from, fromIndex, to, toIndex) {
  const modes = JSON.parse(JSON.stringify(S.content.campaign.modes));
  if (from) modes[from].splice(fromIndex, 1);
  if (to) {
    let at = toIndex;
    if (from === to && fromIndex < toIndex) at = Math.max(0, toIndex);  // the dragged item is not counted in slot()
    modes[to].splice(Math.min(at, modes[to].length), 0, name);
  }
  if (!from && !to) return;
  const ops = [];
  for (const m of new Set([from, to].filter(Boolean))) ops.push({ op: 'set_campaign', mode: m, levels: modes[m] });
  const label = { normal: 'Normal', challenge: 'Challenge', secret: 'Geheim' };
  const why = to ? `${name} → ${label[to]} ${modes[to].indexOf(name) + 1}` : `${name} aus ${label[from]} genommen`;
  if (from === to && modes[to].indexOf(name) === fromIndex) return;
  commit(ops, `Kampagne: ${why}`);
}

function shift(mode, index, d) {
  const list = S.content.campaign.modes[mode];
  const to = index + d;
  if (to < 0 || to >= list.length) return;
  const modes = [...list];
  [modes[index], modes[to]] = [modes[to], modes[index]];
  commit([{ op: 'set_campaign', mode, levels: modes }], `Kampagne: ${list[index]} → Platz ${to + 1}`);
}
