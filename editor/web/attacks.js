// Area 4, Angriffe: the attack patterns a sprite cell (codes 2001...) fires. Each shot starts at the
// attack field, at the active player or at the top row, and flies its way for `life` ticks.
import { S, commit, deep } from './api.js';
import { GRID, drawCell, el } from './colors.js';
import { nav } from './ui.js';

const $ = (id) => document.getElementById(id);
const sel = { code: null };

const MOVES = [['RIGHT', 'rechts'], ['LEFT', 'links'], ['UP', 'hoch'], ['DOWN', 'runter'], ['UPRIGHT', 'hoch-rechts'], ['UPLEFT', 'hoch-links'],
  ['DOWNRIGHT', 'runter-rechts'], ['DOWNLEFT', 'runter-links'], ['SmallBox', 'Kasten klein'], ['MediumBox', 'Kasten mittel'], ['LargeBox', 'Kasten groß'], ['Rain', 'Regen']];
const FROM = [['block', 'am Angriffsfeld'], ['player', 'beim Spieler'], ['top', 'oberste Reihe']];
const COL = [['', '–'], ['random', 'zufällige Spalte'], ['column', 'Spalte des Angriffs']];
const DIR = { RIGHT: [1, 0], LEFT: [-1, 0], UP: [0, -1], DOWN: [0, 1], UPRIGHT: [1, -1], UPLEFT: [-1, -1], DOWNRIGHT: [1, 1], DOWNLEFT: [-1, 1] };

export const id = 'attacks';
export const title = 'Angriffe';
export const owns = (file) => file === 'attacks.json';

const list = () => S.content.attacks.attacks;
const attack = () => list().find((a) => a.code === sel.code) || null;

export function summary() { return `${list().length} Muster`; }

export function mount() {
  $('atName').addEventListener('change', (e) => edit((a) => { a.name = e.target.value.trim() || a.name; }, `Angriff ${sel.code} heißt jetzt ${e.target.value.trim()}`));
  $('atLife').addEventListener('change', (e) => edit((a) => { a.life = Math.max(1, Math.min(99, Number(e.target.value) || 1)); }, `Angriff ${sel.code}: Lebensdauer ${e.target.value}`));
  $('atShotAdd').addEventListener('click', () => edit((a) => { a.shots.push({ from: 'block', move: 'RIGHT' }); }, `Angriff ${sel.code}: Schuss hinzugefügt`));
  new ResizeObserver(() => sketch()).observe($('atWrap'));
}

export function render() {
  if (!attack()) sel.code = list().length ? list()[0].code : null;
  renderList();
  renderProps();
  sketch();
}

export function show(target) {
  if (target.code) sel.code = target.code;
  render();
}

function edit(change, reason) {
  const doc = deep(S.content.attacks);
  const a = doc.attacks.find((x) => x.code === sel.code);
  change(a);
  return commit([{ op: 'put', kind: 'attacks', doc }], reason);
}

function users(code) {
  return Object.values(S.content.enemies).filter((e) => e.animations.some((a) => (a.frames || []).some((g) => g.some((r) => r.includes(code))))).map((e) => e.name);
}

function renderList() {
  $('atList').replaceChildren(...list().map((a) => {
    const c = el('canvas');
    c.width = c.height = 48;
    drawMini(c, a);
    const u = users(a.code);
    return el('div', { class: 'card' + (a.code === sel.code ? ' on' : ''), onclick: () => { sel.code = a.code; render(); } },
      c, el('div', { class: 'meta' }, el('b', { text: a.name }), el('span', { text: `${a.code} · ${a.shots.length} Schuss · ${u.length ? u.join(', ') : 'unbenutzt'}` })));
  }));
}

function renderProps() {
  const a = attack();
  $('atCode').value = a ? a.code : '';
  $('atName').value = a ? a.name : '';
  $('atLife').value = a ? a.life : '';
  const box = $('atShots');
  box.replaceChildren(...(a ? a.shots.map((s, i) => shotEditor(s, i)) : []));
  const u = a ? users(a.code) : [];
  $('atUsers').replaceChildren(...(u.length ? u.map((n) => el('span', { class: 'chip', text: n, title: 'Den Gegner öffnen', onclick: () => nav.goto('enemies', { enemy: n }) }))
    : [el('span', { class: 'mute', text: 'Kein Gegner-Bild enthält diesen Code.' })]));
}

function select(options, value, onchange) {
  const s = el('select', { onchange });
  for (const [k, l] of options) s.append(el('option', { value: k, text: l, selected: String(value ?? '') === k }));
  return s;
}

function shotEditor(s, i) {
  const set = (field, v, what) => edit((a) => {
    const shot = a.shots[i];
    if (v === '' || v === null) delete shot[field]; else shot[field] = v;
  }, `Angriff ${sel.code}, Schuss ${i + 1}: ${what}`);
  const num = (v) => (v === '' ? '' : Number(v));
  return el('div', { class: 'shot' },
    el('div', { class: 'shead' }, el('b', { text: `Schuss ${i + 1}` }),
      el('button', { class: 'ghost', title: 'Schuss entfernen', onclick: () => edit((a) => { a.shots.splice(i, 1); }, `Angriff ${sel.code}: Schuss ${i + 1} entfernt`) }, '✕')),
    el('label', {}, 'Bahn', select(MOVES, s.move, (e) => set('move', e.target.value, `Bahn ${e.target.value}`))),
    el('label', {}, 'Start', select(FROM, s.from, (e) => set('from', e.target.value, `Start ${e.target.value}`))),
    el('label', {}, 'Spalte (oben)', select(COL, s.col, (e) => set('col', e.target.value, `Spalte ${e.target.value || '–'}`))),
    el('label', {}, 'Versatz x', select([['', '–'], ['-1', '−1'], ['1', '+1']], s.dx, (e) => set('dx', num(e.target.value), `Versatz ${e.target.value || '–'}`))),
    el('label', {}, 'Streuung (Spieler)', select([['', '–'], ['1', '±1'], ['2', '±2']], s.jitter, (e) => set('jitter', num(e.target.value), `Streuung ${e.target.value || '–'}`))));
}

// The paths of an attack's shots on an empty board, the attack field in the middle.
function paths(a) {
  const cells = new Map(), put = (x, y, v) => { if (x >= 0 && y >= 0 && x < GRID && y < GRID && !cells.has(`${x},${y}`)) cells.set(`${x},${y}`, v); };
  const ax = 12, ay = 13, px = 5, py = 18;
  for (const s of a.shots) {
    let sx = ax, sy = ay;
    if (s.from === 'player') { sx = px; sy = py; }
    if (s.from === 'top') { sy = 0; sx = (s.col === 'column' ? 12 : 17) + (s.dx || 0); }
    const box = { SmallBox: 1, MediumBox: 2, LargeBox: 3 }[s.move];
    if (box) {
      for (let r = 1; r <= box; r++) for (let d = -r; d <= r; d++) { put(sx + d, sy - r, 19); put(sx + d, sy + r, 19); put(sx - r, sy + d, 19); put(sx + r, sy + d, 19); }
    } else if (s.move === 'Rain') {
      for (let k = 0; k < 6; k++) for (let y = 0; y < Math.min(GRID, a.life * 2); y++) put((k * 7 + 3) % GRID, y, 19);
    } else {
      const [dx, dy] = DIR[s.move] || [0, 0];
      for (let t = 1; t <= GRID; t++) put(sx + dx * t, sy + dy * t, t <= a.life ? 19 : 1001);
    }
    if (s.from === 'player' && s.jitter) for (let dy = -s.jitter; dy <= s.jitter; dy++) for (let dx = -s.jitter; dx <= s.jitter; dx++) put(px + dx, py + dy, 999);
  }
  return { cells, ax, ay, px, py, usesPlayer: a.shots.some((s) => s.from === 'player') };
}

function drawBoard(ctx, a, size) {
  const P = paths(a), cs = size / GRID;
  for (let y = 0; y < GRID; y++) for (let x = 0; x < GRID; x++) {
    const v = P.cells.get(`${x},${y}`) ?? 0;
    drawCell(ctx, v, Math.round(x * cs), Math.round(y * cs), Math.ceil(cs));
  }
  drawCell(ctx, a.code, Math.round(P.ax * cs), Math.round(P.ay * cs), Math.ceil(cs));
  if (P.usesPlayer) drawCell(ctx, 1, Math.round(P.px * cs), Math.round(P.py * cs), Math.ceil(cs));
}

function drawMini(c, a) { drawBoard(c.getContext('2d'), a, 48); }

function sketch() {
  const a = attack(), c = $('atSketch'), wrap = $('atWrap');
  if (!a || !wrap.clientWidth) return;
  const size = Math.max(120, Math.floor(Math.min(wrap.clientWidth, wrap.clientHeight) - 28) / GRID * GRID);
  const r = window.devicePixelRatio || 1;
  c.style.width = c.style.height = `${size}px`;
  c.width = c.height = Math.round(size * r);
  const ctx = c.getContext('2d');
  drawBoard(ctx, a, size * r);
  ctx.strokeStyle = 'rgba(0,0,0,.35)'; ctx.lineWidth = 1; ctx.beginPath();
  for (let i = 0; i <= GRID; i++) { const p = Math.round(i * size * r / GRID) + 0.5; ctx.moveTo(p, 0); ctx.lineTo(p, size * r); ctx.moveTo(0, p); ctx.lineTo(size * r, p); }
  ctx.stroke();
}
