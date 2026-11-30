// Area 3, Gegner: a sprite painter for every frame of every animation, the timeline of frames,
// the properties and the move list. In the game each tick takes the next move: "warten" keeps the
// frame, every other move shows the next frame; after the last frame the animation starts over.
import { S, commit, deep } from './api.js';
import { codeName, drawThumb, el } from './colors.js';
import { Palette } from './palette.js';
import { Painter } from './painter.js';
import { NAME_RE, ask, confirmBox, status } from './ui.js';

const $ = (id) => document.getElementById(id);
const sel = { enemy: null, anim: 0, frame: 0 };
let painter, palette, playing = 0, playFrame = 0;

export const MOVES = [
  ['Frozen', 'warten (Bild bleibt)'], ['Idle', 'nächstes Bild, an Ort'],
  ['LEFT', 'nächstes Bild, links'], ['RIGHT', 'nächstes Bild, rechts'], ['UP', 'nächstes Bild, hoch'], ['DOWN', 'nächstes Bild, runter'],
  ['UPLEFT', 'nächstes Bild, hoch-links'], ['UPRIGHT', 'nächstes Bild, hoch-rechts'], ['DOWNLEFT', 'nächstes Bild, runter-links'], ['DOWNRIGHT', 'nächstes Bild, runter-rechts'],
  ['JustMove', 'nächstes Bild, in Blickrichtung'], ['JustMoveUP', 'nächstes Bild, Blickrichtung + hoch'], ['JustMoveDOWN', 'nächstes Bild, Blickrichtung + runter'],
  ['BigJump', 'nächstes Bild, großer Sprung'], ['NoHover', 'nächstes Bild; danach Animation nach Schweben'], ['Stop', 'anhalten (für immer)'],
];
const moveLabel = (m) => (MOVES.find((x) => x[0] === m) || [m, m])[1];

export const id = 'enemies';
export const title = 'Gegner';
export const owns = (file) => file.startsWith('enemies/');

const enemy = () => (S.content && sel.enemy ? S.content.enemies[sel.enemy] : null);
// The enemy whose pictures this one shows (itself, or the one it mirrors).
const source = () => { const e = enemy(); return e && e.mirror_of ? S.content.enemies[e.mirror_of] : e; };
const mirrored = () => { const e = enemy(); return !!(e && e.mirror_of); };
const anim = () => { const e = enemy(); return e ? e.animations[Math.min(sel.anim, e.animations.length - 1)] : null; };
function frames(a = sel.anim) {
  const s = source();
  if (!s || !s.animations[a]) return [];
  const f = s.animations[a].frames || [];
  return mirrored() ? f.map((g) => g.map((row) => [...row].reverse())) : f;
}
const frame = () => { const f = frames(); return f.length ? f[Math.min(playing ? playFrame : sel.frame, f.length - 1)] : null; };

export function summary() {
  const all = Object.values(S.content.enemies);
  return `${all.length} Gegner · ${all.reduce((n, e) => n + e.animations.length, 0)} Animationen`;
}

export function mount() {
  palette = new Palette($('enPalette'), $('enCurrent'), { transparent: true, attacks: true, skipKinds: ['spieler', 'spur', 'geheim', 'schluessel', 'portal', 'tuer', 'faehigkeit'], start: 42 });
  painter = new Painter($('enCanvas'), $('enWrap'), {
    grid: frame,
    primary: () => palette.code,
    secondary: () => -1,
    pick: (code) => { palette.pick(code); painter.setTool('pen'); },
    hover: (x, y, code) => status(x < 0 ? '' : `${sel.enemy} · Animation ${sel.anim + 1}, Bild ${sel.frame + 1} · x ${x}, y ${y} · ${code} ${codeName(code)}`),
    commit: (cells, what) => edit((doc) => {
      const g = doc.animations[sel.anim].frames[sel.frame];
      for (const [x, y, code] of cells) g[y][x] = code;
    }, `${sel.enemy}: ${what} in Animation ${sel.anim + 1}, Bild ${sel.frame + 1}`),
    readonly: () => !enemy() || mirrored() || !!playing,
  });
  painter.toolbar($('enTools'), [el('button', { id: 'enPlayBtn', title: 'Die Animation abspielen (Leertaste)', onclick: togglePlay }, '▶ Abspielen'),
    el('span', { class: 'grow' }), el('label', { class: 'check', style: 'margin:0 6px' },
      el('input', { type: 'checkbox', checked: true, onchange: (e) => { painter.lines = e.target.checked; painter.draw(); } }), 'Linien')]);
  $('enSearch').addEventListener('input', renderList);
  $('enNew').addEventListener('click', newEnemy);
  $('enRename').addEventListener('click', rename);
  $('enDuplicate').addEventListener('click', duplicate);
  $('enDelete').addEventListener('click', remove);
  $('enFly').addEventListener('change', (e) => edit((d) => { d.can_fly = e.target.checked; }, `${sel.enemy} ${e.target.checked ? 'fliegt' : 'fliegt nicht'}`));
  $('enImmune').addEventListener('change', (e) => edit((d) => { d.immune = e.target.checked; }, `${sel.enemy} ${e.target.checked ? 'unverwundbar' : 'verwundbar'}`));
  $('enLock').addEventListener('change', (e) => edit((d) => { d.shutdown_lock = Number(e.target.value); }, `${sel.enemy}: Schalttür ${e.target.value || 'keine'}`));
  $('enMirror').addEventListener('change', setMirror);
  $('enResize').addEventListener('click', resize);
  $('enMoveAdd').addEventListener('click', () => edit((d) => { d.animations[sel.anim].moves.push($('enMoveKind').value); },
    `${sel.enemy}: Schritt „${moveLabel($('enMoveKind').value)}" angehängt`));
  $('enLock').replaceChildren(el('option', { value: 0, text: 'keine' }), ...[1, 2, 3, 4, 5].map((n) => el('option', { value: n, text: `Schalttür ${n}` })));
  $('enMoveKind').replaceChildren(...MOVES.map(([k, l]) => el('option', { value: k, text: l })));
}

export function render() {
  if (!sel.enemy || !S.content.enemies[sel.enemy]) { sel.enemy = Object.keys(S.content.enemies).sort()[0] || null; sel.anim = 0; sel.frame = 0; }
  const e = enemy();
  if (e) {
    sel.anim = Math.min(sel.anim, e.animations.length - 1);
    sel.frame = Math.max(0, Math.min(sel.frame, frames().length - 1));
  }
  palette.render();
  renderList();
  renderTimeline();
  renderProps();
  $('enNote').hidden = !mirrored();
  if (mirrored()) $('enNote').textContent = `Spiegelbild von ${e.mirror_of}: die Bilder malt man dort. Hier: Eigenschaften und Bewegung.`;
  painter.resize();
}

export function show(target) {
  if (target.enemy && S.content.enemies[target.enemy]) { sel.enemy = target.enemy; sel.anim = 0; sel.frame = 0; }
  render();
}

export function key(e) {
  if (e.key === ' ') { togglePlay(); return true; }
  if (e.key === 'ArrowRight' || e.key === 'ArrowLeft') {
    const n = frames().length;
    if (n) { sel.frame = (sel.frame + (e.key === 'ArrowRight' ? 1 : n - 1)) % n; render(); }
    return true;
  }
  return painter.key(e);
}

// Applies `change` to a copy of the enemy and sends it as one step.
function edit(change, reason) {
  const doc = deep(enemy());
  change(doc);
  return commit([{ op: 'put', kind: 'enemy', name: sel.enemy, doc }], reason);
}

function renderList() {
  const q = $('enSearch').value.trim().toLowerCase(), box = $('enList');
  const bad = {};
  for (const f of (S.check && S.check.findings) || []) if (f.file.startsWith('enemies/')) {
    const n = f.file.slice(8, -5);
    bad[n] = bad[n] === 'error' || f.severity === 'error' ? 'error' : 'warning';
  }
  box.replaceChildren(...Object.values(S.content.enemies).sort((a, b) => b.code - a.code)
    .filter((e) => !q || e.name.toLowerCase().includes(q)).map((e) => {
      const th = el('canvas');
      const src = e.mirror_of ? S.content.enemies[e.mirror_of] : e;
      const g = src && src.animations[0] && src.animations[0].frames && src.animations[0].frames[0];
      if (g) drawThumb(th, e.mirror_of ? g.map((r) => [...r].reverse()) : g, 4);
      const flags = [e.can_fly ? 'fliegt' : 'läuft', e.immune ? 'unverwundbar' : '', e.mirror_of ? `Spiegel von ${e.mirror_of}` : ''].filter(Boolean).join(' · ');
      return el('div', { class: 'card' + (e.name === sel.enemy ? ' on' : ''), onclick: () => { stop(); sel.enemy = e.name; sel.anim = 0; sel.frame = 0; render(); } },
        th, el('div', { class: 'meta' }, el('b', { text: e.name }), el('span', { text: `Code ${e.code} · ${flags}` })),
        bad[e.name] ? el('span', { class: 'dot ' + (bad[e.name] === 'error' ? 'bad' : 'warn') }) : null);
    }));
}

function renderTimeline() {
  const e = enemy(), box = $('enTimeline');
  box.replaceChildren();
  if (!e) return;
  e.animations.forEach((a, ai) => {
    const list = frames(ai);
    const fr = el('div', { class: 'frames' }, ...list.map((g, fi) => {
      const c = el('canvas');
      drawThumb(c, g, 4);
      return el('div', { class: 'frame' + (ai === sel.anim && fi === sel.frame ? ' on' : ''), title: `Bild ${fi + 1}`,
        onclick: () => { stop(); sel.anim = ai; sel.frame = fi; render(); } }, c, el('i', { text: fi + 1 }));
    }));
    const can = !mirrored();
    const acts = el('div', { class: 'aacts' },
      can ? el('button', { title: 'Das gewählte Bild verdoppeln', onclick: () => addFrame(ai) }, '+ Bild') : null,
      can && list.length > 1 ? el('button', { title: 'Das gewählte Bild entfernen', onclick: () => delFrame(ai) }, '− Bild') : null,
      can && list.length > 1 ? el('button', { title: 'Bild nach links', onclick: () => moveFrame(ai, -1) }, '◀') : null,
      can && list.length > 1 ? el('button', { title: 'Bild nach rechts', onclick: () => moveFrame(ai, 1) }, '▶') : null,
      e.animations.length > 1 ? el('button', { class: 'ghost', title: 'Diese Animation entfernen', onclick: () => delAnim(ai) }, '✕') : null);
    const destroy = el('label', { class: 'check', title: 'Der Gegner wechselt in diese Animation auch dann, wenn ihr erstes Bild an Wände stößt' },
      el('input', { type: 'checkbox', checked: a.destroy, onchange: (ev) => edit((d) => { d.animations[ai].destroy = ev.target.checked; }, `${sel.enemy}: Animation ${ai + 1} ${ev.target.checked ? 'braucht keinen Platz' : 'braucht Platz'}`) }), 'auch ohne Platz');
    box.append(el('div', { class: 'anim' },
      el('div', { class: 'alabel' }, el('b', { text: `Animation ${ai + 1}` }), el('span', { class: 'mute', text: `${list.length} Bilder · ${a.moves.length} Schritte` }), destroy), fr, acts));
  });
  if (!mirrored()) box.append(el('div', { class: 'row', style: 'margin-top:6px' }, el('button', { onclick: addAnim }, '+ Animation')));
}

function renderProps() {
  const e = enemy();
  $('enName').value = e ? e.name : '';
  $('enCode').value = e ? e.code : '';
  $('enFly').checked = !!(e && e.can_fly);
  $('enImmune').checked = !!(e && e.immune);
  $('enLock').value = e ? String(e.shutdown_lock || 0) : '0';
  const m = $('enMirror');
  m.replaceChildren(el('option', { value: '', text: '– eigene Bilder –' }),
    ...Object.keys(S.content.enemies).filter((n) => n !== sel.enemy && !S.content.enemies[n].mirror_of).sort().map((n) => el('option', { value: n, text: n })));
  m.value = e && e.mirror_of ? e.mirror_of : '';
  const g = frame();
  $('enW').value = g ? g[0].length : '';
  $('enH').value = g ? g.length : '';
  for (const id of ['enW', 'enH', 'enResize']) $(id).disabled = !e || mirrored();
  const a = anim(), box = $('enMoves');
  $('enMoveCount').textContent = a ? `${a.moves.length}` : '';
  box.replaceChildren(...(a ? a.moves.map((mv, i) => el('div', { class: 'move' }, el('span', { class: 'i', text: i + 1 }),
    el('select', { onchange: (ev) => edit((d) => { d.animations[sel.anim].moves[i] = ev.target.value; }, `${sel.enemy}: Schritt ${i + 1} ist jetzt „${moveLabel(ev.target.value)}"`) },
      ...MOVES.map(([k, l]) => { const o = el('option', { value: k, text: l }); if (k === mv) o.selected = true; return o; }),
      MOVES.some((x) => x[0] === mv) ? null : el('option', { value: mv, text: mv, selected: true })),
    el('button', { class: 'ghost', title: 'Schritt entfernen', onclick: () => edit((d) => { d.animations[sel.anim].moves.splice(i, 1); }, `${sel.enemy}: Schritt ${i + 1} entfernt`) }, '✕'))) : []));
}

function addFrame(ai) {
  const fi = ai === sel.anim ? sel.frame : 0;
  edit((d) => { const f = d.animations[ai].frames; f.splice(fi + 1, 0, deep(f[fi])); }, `${sel.enemy}: Bild ${fi + 1} verdoppelt`)
    .then(() => { sel.anim = ai; sel.frame = fi + 1; render(); });
}

function delFrame(ai) {
  const fi = ai === sel.anim ? sel.frame : 0;
  edit((d) => { d.animations[ai].frames.splice(fi, 1); }, `${sel.enemy}: Bild ${fi + 1} entfernt`);
}

function moveFrame(ai, dir) {
  const fi = ai === sel.anim ? sel.frame : 0, to = fi + dir;
  const n = enemy().animations[ai].frames.length;
  if (to < 0 || to >= n) return;
  edit((d) => { const f = d.animations[ai].frames; [f[fi], f[to]] = [f[to], f[fi]]; }, `${sel.enemy}: Bild ${fi + 1} → ${to + 1}`)
    .then(() => { sel.frame = to; render(); });
}

function addAnim() {
  const g = frame() || [[-1]];
  edit((d) => { d.animations.push({ destroy: false, moves: ['Idle'], frames: [deep(g)] }); }, `${sel.enemy}: neue Animation`)
    .then(() => { sel.anim = enemy().animations.length - 1; sel.frame = 0; render(); });
}

async function delAnim(ai) {
  if (!(await confirmBox(`Animation ${ai + 1} entfernen?`, 'Ihre Bilder und Schritte verschwinden. Rückgängig geht.', 'Entfernen'))) return;
  sel.anim = 0; sel.frame = 0;
  edit((d) => { d.animations.splice(ai, 1); }, `${sel.enemy}: Animation ${ai + 1} entfernt`);
}

function resize() {
  const w = Math.max(1, Math.min(24, Number($('enW').value) || 1)), h = Math.max(1, Math.min(24, Number($('enH').value) || 1));
  edit((d) => {
    d.animations[sel.anim].frames = d.animations[sel.anim].frames.map((g) =>
      Array.from({ length: h }, (_, y) => Array.from({ length: w }, (_, x) => (g[y] && g[y][x] !== undefined ? g[y][x] : -1))));
  }, `${sel.enemy}: Animation ${sel.anim + 1} ist jetzt ${w} × ${h}`);
}

function setMirror(e) {
  const v = e.target.value;
  edit((d) => {
    if (v) {
      d.mirror_of = v;
      const src = S.content.enemies[v];
      d.animations = src.animations.map((a) => ({ destroy: a.destroy, moves: [...a.moves] }));
    } else {
      delete d.mirror_of;
      const src = source();
      d.animations = d.animations.map((a, i) => ({ destroy: a.destroy, moves: a.moves,
        frames: (src.animations[i] ? src.animations[i].frames : [[[-1]]]).map((g) => g.map((r) => [...r].reverse())) }));
    }
  }, v ? `${sel.enemy} spiegelt ${v}` : `${sel.enemy} hat eigene Bilder`);
}

function togglePlay() {
  if (playing) { stop(); return; }
  const n = frames().length;
  if (n < 2) return;
  playFrame = sel.frame;
  playing = setInterval(() => { playFrame = (playFrame + 1) % frames().length; painter.draw(); }, 250);
  $('enPlayBtn').textContent = '■ Anhalten';
}

function stop() {
  if (!playing) return;
  clearInterval(playing);
  playing = 0;
  $('enPlayBtn').textContent = '▶ Abspielen';
  painter.draw();
}

async function askName(title, value) {
  for (;;) {
    const n = await ask({ title, text: 'Buchstaben, Ziffern, _ und -.', value });
    if (n === null) return null;
    if (NAME_RE.test(n) && !S.content.enemies[n]) return n;
    status(NAME_RE.test(n) ? `Einen Gegner ${n} gibt es schon.` : 'Der Name passt nicht.');
    value = n;
  }
}

function freeCode() {
  const used = new Set(Object.values(S.content.enemies).map((e) => e.code));
  let c = -2;
  while (used.has(c)) c--;
  return c;
}

async function newEnemy() {
  const n = await askName('Neuer Gegner', 'NeuerGegner');
  if (!n) return;
  const g = Array.from({ length: 5 }, (_, y) => Array.from({ length: 5 }, (_, x) => (x === 0 || y === 0 || x === 4 || y === 4 ? 42 : 41)));
  const doc = { code: freeCode(), can_fly: false, immune: false, shutdown_lock: 0, animations: [{ destroy: false, moves: ['Idle', 'Idle'], frames: [g, deep(g)] }] };
  sel.enemy = n; sel.anim = 0; sel.frame = 0;
  commit([{ op: 'put', kind: 'enemy', name: n, doc }], `Gegner ${n} angelegt (Code ${doc.code})`);
}

async function duplicate() {
  const e = enemy();
  if (!e) return;
  const n = await askName(`${e.name} kopieren`, `${e.name}2`);
  if (!n) return;
  const doc = deep(e);
  doc.code = freeCode();
  sel.enemy = n;
  commit([{ op: 'put', kind: 'enemy', name: n, doc }], `Gegner ${n} als Kopie angelegt (Code ${doc.code})`);
}

async function rename() {
  const e = enemy(), n = $('enName').value.trim();
  if (!e || n === e.name) return;
  if (!NAME_RE.test(n)) { status('Der Name passt nicht.'); return; }
  const old = e.name;
  sel.enemy = n;
  if (!(await commit([{ op: 'rename', kind: 'enemy', from: old, to: n }], `Gegner ${old} heißt jetzt ${n}`))) sel.enemy = old;
}

async function remove() {
  const e = enemy();
  if (!e) return;
  const usedIn = Object.values(S.content.levels).filter((l) => l.screens.some((s) => s.grid.some((r) => r.includes(e.code)))).map((l) => l.name);
  const mirrors = Object.values(S.content.enemies).filter((x) => x.mirror_of === e.name).map((x) => x.name);
  if (mirrors.length) { status(`${e.name} wird von ${mirrors.join(', ')} gespiegelt – erst dort eigene Bilder wählen.`); return; }
  const text = usedIn.length ? `Levels mit seinem Startfeld (${usedIn.join(', ')}) behalten den Code ${e.code}; die Prüfung meldet ihn dann. Rückgängig geht.` : 'Rückgängig geht.';
  if (!(await confirmBox(`${e.name} löschen?`, text, 'Löschen'))) return;
  const name = e.name;
  sel.enemy = null;
  commit([{ op: 'delete', kind: 'enemy', name }], `Gegner ${name} gelöscht`);
}
