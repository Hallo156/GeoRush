// Area 7, Story: what the player's cube says in its bubble. An entry speaks when its level starts, when
// its item is picked up or at the first death (anywhere, or in one level), line by line, each in a mood
// the cube shows; every entry once per save, in a test run every time. Entries for the same moment speak
// one after the other, in the order of this list.
import { S, commit, deep, play } from './api.js';
import { el } from './colors.js';
import { confirmBox } from './ui.js';

const $ = (id) => document.getElementById(id);
const sel = { id: null, line: 0 };
const WHEN = [['level', 'ein Level betritt'], ['pickup', 'etwas aufhebt'], ['death', 'stirbt (das erste Mal)']];
const MOODS = [['normal', 'Normal'], ['elan', 'Mit Elan, nach oben'], ['plot', 'Finster planend'], ['ask', 'Fragend']];
const ITEMS = [5, 6, 7, 8, 9, 662, 9999, 9997, 9998];
const MAX = 160;  // the game's limit for a line (kStoryLineMax): the bubble holds about three rows

export const id = 'story';
export const title = 'Story';
export const owns = (file) => file === 'story.json';

const doc = () => S.content.story || { format: 'georush-story/1', entries: [] };
const list = () => doc().entries;
const entry = () => list().find((e) => e.id === sel.id) || null;
const levelNames = () => Object.keys(S.content.levels).sort((a, b) => a.localeCompare(b));
const firstLevel = () => (S.content.campaign.modes.normal || [])[0] || levelNames()[0] || '';
const chars = (t) => [...t].length;

function itemName(code) {
  const t = S.content.tiles.tiles.find((x) => x.code === code);
  return t ? t.name : String(code);
}

function whenText(e) {
  if (e.when === 'level') return `betritt ${e.level || '?'}`;
  const where = e.level ? ` in ${e.level}` : '';
  return e.when === 'pickup' ? `hebt ${itemName(e.object)} auf${where}` : `stirbt${where}`;
}

export function summary() { return `${list().length} Einträge`; }

export function mount() {
  $('stWhen').replaceChildren(...WHEN.map(([k, l]) => el('option', { value: k, text: l })));
  $('stObject').replaceChildren(...ITEMS.map((c) => el('option', { value: String(c), text: `${itemName(c)} (${c})` })));
  $('stAdd').addEventListener('click', add);
  $('stDel').addEventListener('click', remove);
  $('stUp').addEventListener('click', () => move(-1));
  $('stDown').addEventListener('click', () => move(1));
  $('stId').addEventListener('change', (e) => rename(e.target.value.trim()));
  $('stWhen').addEventListener('change', (e) => edit((x) => {
    x.when = e.target.value;
    if (x.when === 'pickup') x.object = x.object || 5; else delete x.object;
    if (x.when === 'level' && !x.level) x.level = firstLevel();
  }, `${sel.id}: kommt, wenn der Würfel ${WHEN.find((w) => w[0] === e.target.value)[1]}`));
  $('stLevel').addEventListener('change', (e) => edit((x) => { if (e.target.value) x.level = e.target.value; else delete x.level; },
    `${sel.id}: ${e.target.value || 'in jedem Level'}`));
  $('stObject').addEventListener('change', (e) => edit((x) => { x.object = Number(e.target.value); }, `${sel.id}: ${itemName(Number(e.target.value))}`));
  $('stLineAdd').addEventListener('click', () => edit((x) => { x.lines.push({ mood: 'normal', text: '…' }); sel.line = x.lines.length - 1; }, `${sel.id}: neue Zeile`));
  $('stPlay').addEventListener('click', () => { const e = entry(); const lv = e && e.level ? e.level : firstLevel(); if (lv) play(lv, 'test'); });
  new ResizeObserver(() => preview()).observe($('stWrap'));
}

export function render() {
  if (!entry()) { sel.id = list().length ? list()[0].id : null; sel.line = 0; }
  const e = entry();
  if (e && sel.line >= e.lines.length) sel.line = Math.max(0, e.lines.length - 1);
  renderList();
  renderProps();
  preview();
}

export function show() { render(); }

// One change of story.json as one step; the file comes into being with the first entry.
function change(fn, reason) {
  const d = deep(doc());
  fn(d);
  return commit([{ op: 'put', kind: 'story', doc: d }], reason);
}

function edit(fn, reason) {
  return change((d) => fn(d.entries.find((x) => x.id === sel.id)), reason);
}

function add() {
  let n = 1;
  while (list().some((e) => e.id === `neu-${n}`)) n++;
  const fresh = { id: `neu-${n}`, when: 'level', level: firstLevel(), lines: [{ mood: 'normal', text: 'Hey!' }] };
  sel.id = fresh.id;
  sel.line = 0;
  change((d) => { d.entries.push(fresh); }, `Story: Eintrag ${fresh.id}`);
}

async function remove() {
  const e = entry();
  if (!e || !(await confirmBox('Eintrag löschen?', `„${e.id}“ mit ${e.lines.length} Zeile(n) verschwindet (Rückgängig holt ihn zurück).`, 'Löschen'))) return;
  const at = list().indexOf(e);
  sel.id = (list()[at + 1] || list()[at - 1] || {}).id || null;
  change((d) => { d.entries.splice(at, 1); }, `Story: ${e.id} gelöscht`);
}

function move(way) {
  const at = list().findIndex((e) => e.id === sel.id), to = at + way;
  if (at < 0 || to < 0 || to >= list().length) return;
  change((d) => { const [x] = d.entries.splice(at, 1); d.entries.splice(to, 0, x); }, `Story: ${sel.id} ${way < 0 ? 'früher' : 'später'}`);
}

function rename(name) {
  const e = entry();
  if (!e || !name || name === e.id) { renderProps(); return; }
  if (list().some((x) => x.id === name)) { $('stId').value = e.id; return; }
  const old = e.id;
  sel.id = name;
  change((d) => { d.entries.find((x) => x.id === old).id = name; }, `Story: ${old} heißt jetzt ${name}`);
}

function renderList() {
  $('stList').replaceChildren(...list().map((e) => el('div', { class: 'card' + (e.id === sel.id ? ' on' : ''), onclick: () => { sel.id = e.id; sel.line = 0; render(); } },
    el('div', { class: 'meta' }, el('b', { text: e.id }), el('span', { text: `${whenText(e)} · ${e.lines.length} Zeile${e.lines.length === 1 ? '' : 'n'}` }),
      el('span', { text: e.lines.length ? `„${e.lines[0].text}“` : '' })))));
}

function select(options, value, onchange) {
  const s = el('select', { onchange });
  for (const [k, l] of options) s.append(el('option', { value: k, text: l, selected: k === value }));
  return s;
}

function renderProps() {
  const e = entry();
  for (const i of ['stId', 'stWhen', 'stLevel', 'stObject', 'stLineAdd', 'stPlay', 'stDel', 'stUp', 'stDown']) $(i).disabled = !e;
  $('stId').value = e ? e.id : '';
  $('stWhen').value = e ? e.when : 'level';
  const names = levelNames();
  $('stLevel').replaceChildren(...(e && e.when !== 'level' ? [el('option', { value: '', text: 'in jedem Level' })] : []),
    ...names.map((n) => el('option', { value: n, text: n })));
  $('stLevel').value = e && e.level ? e.level : '';
  $('stObjectBox').hidden = !e || e.when !== 'pickup';
  $('stObject').value = e && e.object ? String(e.object) : '5';
  $('stLines').replaceChildren(...(e ? e.lines.map((l, i) => lineEditor(e, l, i)) : []));
}

function lineEditor(e, l, i) {
  const count = el('span', { class: 'mute', text: `${chars(l.text)}/${MAX}` });
  const text = el('textarea', { rows: 3, value: l.text, onfocus: () => { sel.line = i; preview(); markLine(); },
    oninput: (ev) => { const n = chars(ev.target.value); count.textContent = `${n}/${MAX}`; count.style.color = n > MAX ? 'var(--bad)' : ''; preview(ev.target.value); },
    onchange: (ev) => edit((x) => { x.lines[i].text = ev.target.value.trim() || x.lines[i].text; }, `${e.id}, Zeile ${i + 1}: Text`) });
  text.value = l.text;
  if (chars(l.text) > MAX) count.style.color = 'var(--bad)';
  const swap = (j) => edit((x) => { const [a] = x.lines.splice(i, 1); x.lines.splice(j, 0, a); sel.line = j; }, `${e.id}: Zeile ${i + 1} verschoben`);
  return el('div', { class: 'shot story-line' + (i === sel.line ? ' on' : ''), onclick: () => { if (sel.line !== i) { sel.line = i; preview(); markLine(); } } },
    el('div', { class: 'shead' }, el('b', { text: `Zeile ${i + 1}` }),
      el('span', { class: 'row' },
        el('button', { class: 'ghost', title: 'Früher', disabled: i === 0, onclick: () => swap(i - 1) }, '↑'),
        el('button', { class: 'ghost', title: 'Später', disabled: i === e.lines.length - 1, onclick: () => swap(i + 1) }, '↓'),
        el('button', { class: 'ghost', title: 'Zeile entfernen', disabled: e.lines.length === 1, onclick: () => edit((x) => { x.lines.splice(i, 1); }, `${e.id}: Zeile ${i + 1} entfernt`) }, '✕'))),
    el('label', { class: 'wide' }, 'Stimmung', select(MOODS, l.mood, (ev) => edit((x) => { x.lines[i].mood = ev.target.value; sel.line = i; }, `${e.id}, Zeile ${i + 1}: ${MOODS.find((m) => m[0] === ev.target.value)[1]}`))),
    el('label', { class: 'wide' }, el('span', { class: 'row' }, 'Text', el('span', { class: 'grow' }), count), text));
}

function markLine() {
  [...$('stLines').children].forEach((c, i) => c.classList.toggle('on', i === sel.line));
}

// The chosen line in the bubble with the cube beside it, roughly as the game draws it: the lightning
// bubble along the bottom, the cube in its mood on the right.
function preview(liveText) {
  const c = $('stPreview'), wrap = $('stWrap');
  if (!wrap.clientWidth) return;
  const w = Math.max(240, wrap.clientWidth - 24), h = Math.round(w * 0.42), r = window.devicePixelRatio || 1;
  c.style.width = `${w}px`;
  c.style.height = `${h}px`;
  c.width = Math.round(w * r);
  c.height = Math.round(h * r);
  const ctx = c.getContext('2d');
  ctx.scale(r, r);
  ctx.fillStyle = '#1c1c1c';
  ctx.fillRect(0, 0, w, h);
  const e = entry(), line = e ? e.lines[sel.line] : null;
  if (!line) return;
  const cs = w / 24, size = cs * 3.1, fx = w - cs * 0.9 - size, fy = h - cs * 0.7 - size;
  cube(ctx, line.mood, fx, fy, size);
  const x0 = cs * 1.5, x1 = fx - cs * 1.4, y0 = h - cs * 5, y1 = h - cs * 0.5, lean = 0.12, W = (x1 - x0) / (1 + lean), H = y1 - y0, jog = 2;
  const edge = (v) => (v <= 0.47 ? -0.5 * jog * v / 0.47 : v <= 0.53 ? jog * ((v - 0.47) / 0.06 - 0.5) : 0.5 * jog * (1 - (v - 0.53) / 0.47));
  const at = (u, v) => [x0 + (u + lean * (1 - v)) * W + edge(v) * cs, y0 + v * H];
  const pts = [at(0, 0), at(1, 0), at(1, 0.47), at(1, 0.53), [fx - cs * 0.25, fy + size / 2], at(1, 0.75), at(1, 1), at(0, 1), at(0, 0.53), at(0, 0.47)];
  ctx.beginPath();
  pts.forEach(([x, y], i) => (i ? ctx.lineTo(x, y) : ctx.moveTo(x, y)));
  ctx.closePath();
  ctx.lineWidth = Math.max(2, cs / 5);
  ctx.strokeStyle = '#101010';
  ctx.stroke();
  ctx.fillStyle = '#ffffff';
  ctx.fill();
  const fontPx = Math.max(8, cs * 0.78), lineH = fontPx * 1.3, pad = cs, side = cs * 1.5, room = x1 - x0 - 2 * pad - 2 * side;
  ctx.font = `600 ${fontPx}px Bahnschrift, "Segoe UI", sans-serif`;
  ctx.fillStyle = '#101010';
  ctx.textBaseline = 'top';
  let row = '', y = y0 + pad;
  for (const word of (liveText ?? line.text).split(/\s+/)) {
    const next = row ? `${row} ${word}` : word;
    if (row && ctx.measureText(next).width > room) { ctx.fillText(row, x0 + pad + side, y); y += lineH; row = word; } else row = next;
  }
  if (row) ctx.fillText(row, x0 + pad + side, y);
}

function cube(ctx, mood, x, y, size) {
  const own = '#32C8FF';
  let sx = 1, sy = 1, lift = 0;
  if (mood === 'elan') { sx = 0.9; sy = 1.14; }
  if (mood === 'plot') { sx = 1.12; sy = 0.84; }
  const w = size * sx, h = size * sy, l = x + (size - w) / 2, t = y + size - h - lift, d = size * 0.13;
  ctx.fillStyle = mood === 'plot' ? '#1f7fa3' : '#2496c4';
  ctx.beginPath();
  ctx.moveTo(l + w, t); ctx.lineTo(l + w + d, t - d); ctx.lineTo(l + w + d, t + h - d); ctx.lineTo(l + w, t + h); ctx.closePath(); ctx.fill();
  ctx.fillStyle = mood === 'plot' ? '#2a9ccc' : '#6ad8ff';
  ctx.beginPath();
  ctx.moveTo(l, t); ctx.lineTo(l + d, t - d); ctx.lineTo(l + w + d, t - d); ctx.lineTo(l + w, t); ctx.closePath(); ctx.fill();
  ctx.fillStyle = mood === 'plot' ? '#2186ad' : own;
  ctx.beginPath();
  ctx.moveTo(l, mood === 'ask' ? t - size * 0.2 : t); ctx.lineTo(l + w, t); ctx.lineTo(l + w, t + h); ctx.lineTo(l, t + h); ctx.closePath(); ctx.fill();
  const band = mood === 'plot' ? 0.05 : 0.12, vc = t + h * (0.38 + (mood === 'elan' ? -0.06 : mood === 'plot' ? 0.05 : mood === 'ask' ? -0.04 : 0));
  ctx.fillStyle = '#10202A';
  ctx.fillRect(l + w * 0.12, vc - h * band, w * 0.76, h * band * 2);
  ctx.fillStyle = '#E8FFFF';
  const lc = l + w * (0.5 + (mood === 'ask' ? 0.12 : mood === 'plot' ? -0.12 : -0.08));
  ctx.fillRect(lc - w * 0.1, vc - h * (band - 0.03), w * 0.2, h * (band - 0.03) * 2);
  if (mood === 'ask') for (let k = 0; k < 3; k++) ctx.fillRect(x + size * (0.55 + 0.22 * k), y - size * 0.45, size / 8, size / 8);
  if (mood === 'elan') { ctx.fillStyle = '#ffffff'; for (let k = 0; k < 5; k++) { const a = -2.4 + 1.5 * k / 4; ctx.fillRect(x + size / 2 + Math.cos(a) * size * 0.75, y + size * 0.3 + Math.sin(a) * size * 0.75, 4, 4); } }
}
