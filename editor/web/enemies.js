// Area 3, Gegner: a sprite painter for every frame of every animation, the timeline of frames,
// the properties, the move list and the moveset to place moves from. In the game each tick takes the
// next move: "warten" keeps the frame, every other move shows the next frame; after the last frame
// the animation starts over.
import { S, commit, deep } from './api.js';
import { codeName, drawThumb, el } from './colors.js';
import { Palette } from './palette.js';
import { Painter } from './painter.js';
import { NAME_RE, ask, confirmBox, hint, status } from './ui.js';

const $ = (id) => document.getElementById(id);
const sel = { enemy: null, anim: 0, frame: 0, step: -1 };
let painter, palette, playing = 0, playFrame = 0;

// What a figure can do, one move per game tick: name, sign, short and long words. Which moves the
// game takes says its check (enemy_moves); this table only gives them signs and words.
export const MOVES = [
  ['Frozen', '‖', 'warten', 'warten: das Bild bleibt, er bewegt sich nicht'],
  ['Idle', '•', 'an Ort', 'nächstes Bild, an Ort'],
  ['LEFT', '←', 'links', 'nächstes Bild, ein Feld nach links'],
  ['RIGHT', '→', 'rechts', 'nächstes Bild, ein Feld nach rechts'],
  ['UP', '↑', 'hoch', 'nächstes Bild, ein Feld hoch'],
  ['DOWN', '↓', 'runter', 'nächstes Bild, ein Feld runter'],
  ['UPLEFT', '↖', 'hoch-links', 'nächstes Bild, ein Feld nach links und eins hoch'],
  ['UPRIGHT', '↗', 'hoch-rechts', 'nächstes Bild, ein Feld nach rechts und eins hoch'],
  ['DOWNLEFT', '↙', 'runter-links', 'nächstes Bild, ein Feld nach links und eins runter'],
  ['DOWNRIGHT', '↘', 'runter-rechts', 'nächstes Bild, ein Feld nach rechts und eins runter'],
  ['JustMove', '⇢', 'geradeaus', 'nächstes Bild, ein Feld in Blickrichtung; an einer Wand dreht er um'],
  ['JustMoveUP', '⇢↑', 'geradeaus hoch', 'nächstes Bild, ein Feld in Blickrichtung und eins hoch'],
  ['JustMoveDOWN', '⇢↓', 'geradeaus runter', 'nächstes Bild, ein Feld in Blickrichtung und eins runter'],
  ['BigJump', '⇈', 'großer Sprung', 'nächstes Bild, drei Felder hoch'],
  ['NoHover', '≈', 'nach Schweben', 'nächstes Bild; am Ende der Animation weiter mit Animation 2, wenn der Spieler schwebt, sonst mit Animation 1'],
  ['Stop', '■', 'anhalten', 'anhalten: das Bild bleibt für immer'],
];
const info = (m) => MOVES.find((x) => x[0] === m) || [m, '?', m, m];
const moveLabel = (m) => info(m)[2];
// The moves the game takes for a figure (its check names them; this table while there is no check), in
// the order of this table, ones it does not know yet at the end.
const gameMoves = () => {
  if (!S.check || !Array.isArray(S.check.enemy_moves)) return MOVES.map((m) => m[0]);
  const game = S.check.enemy_moves;
  return [...MOVES.map((m) => m[0]).filter((m) => game.includes(m)), ...game.filter((m) => !MOVES.some((x) => x[0] === m))];
};

// ---- steps and frames: every step but "warten" and "anhalten" shows the next frame, so an animation
// has as many frames as such steps (one more with "anhalten", which holds the last). Placing steps adds
// copies of the frame shown where they go; taking steps out takes such copies away, never a painted frame.
const shows = (m) => m !== 'Frozen' && m !== 'Stop';
export function framesUsed(moves) {
  let used = 0;
  for (const m of moves) {
    if (m === 'Stop') return { used, stops: true };
    if (shows(m)) used++;
  }
  return { used, stops: false };
}
const framesNeeded = (moves) => { const u = framesUsed(moves); return u.stops ? u.used + 1 : u.used; };
// How many steps that show a frame come before step `at`.
export const movingBefore = (moves, at) => framesUsed(moves.slice(0, at)).used;
const sameGrid = (g, h) => JSON.stringify(g) === JSON.stringify(h);
// Brings the frames of animation `a` to what its steps need, around the frame shown after `b` moving
// steps: copies of that frame in, copies (a frame like the one before it) out. Returns a note.
export function fitFrames(a, b) {
  const f = a.frames;
  if (!f || !f.length) return '';  // a mirror's frames are its source's
  const { stops } = framesUsed(a.moves), need = framesNeeded(a.moves);
  if (f.length < need) {
    const k = need - f.length, src = f[b % f.length];
    f.splice(Math.min(b + 1, f.length), 0, ...Array.from({ length: k }, () => deep(src)));
    return k === 1 ? ', 1 Bild dazu' : `, ${k} Bilder dazu`;
  }
  // A copy: like the frame before it, the last one like the first (the animation runs round).
  const copy = (i) => i >= 1 && i < f.length && (sameGrid(f[i], f[i - 1]) || (i === f.length - 1 && sameGrid(f[i], f[0])));
  let gone = 0;
  while (!stops && f.length > need) {
    let hit = -1;
    for (let d = 0; d < f.length && hit < 0; d++)
      for (const i of [b + 1 + d, b - d]) if (hit < 0 && copy(i)) hit = i;
    if (hit < 0) break;
    f.splice(hit, 1);
    gone++;
  }
  const note = gone ? (gone === 1 ? ', 1 Bildkopie weg' : `, ${gone} Bildkopien weg`) : '';
  return !stops && f.length > need ? `${note}; ein gemaltes Bild zu viel bleibt, die Prüfung meldet es` : note;
}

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
    hover: (x, y, code) => hint('enHint', x < 0 ? '' : `${sel.enemy} · Animation ${sel.anim + 1}, Bild ${sel.frame + 1} · x ${x}, y ${y} · ${code} ${codeName(code)}`),
    commit: (cells, what) => edit((doc) => {
      const g = doc.animations[sel.anim].frames[sel.frame];
      for (const [x, y, code] of cells) g[y][x] = code;
    }, `${sel.enemy}: ${what} in Animation ${sel.anim + 1}, Bild ${sel.frame + 1}`),
    readonly: () => !enemy() || mirrored() || !!playing,
  });
  painter.toolbar($('enTools'), [el('button', { id: 'enPlayBtn', title: 'Die Animation abspielen (Leertaste)', onclick: togglePlay }, '▶ Abspielen'),
    el('span', { class: 'sep' }), el('label', { class: 'check', style: 'margin:0 6px' },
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
  $('enPatSearch').addEventListener('input', renderPatterns);
  const list = $('enMoves');
  list.addEventListener('dragover', (e) => { e.preventDefault(); if (e.target === list) list.classList.add('drop-end'); });
  list.addEventListener('dragleave', () => list.classList.remove('drop-end'));
  list.addEventListener('drop', (e) => { e.preventDefault(); list.classList.remove('drop-end'); dropAt(e, anim() ? anim().moves.length : 0); });
  $('enLock').replaceChildren(el('option', { value: 0, text: 'keine' }), ...[1, 2, 3, 4, 5].map((n) => el('option', { value: n, text: `Schalttür ${n}` })));
}

export function render() {
  if (!sel.enemy || !S.content.enemies[sel.enemy]) { sel.enemy = Object.keys(S.content.enemies).sort()[0] || null; sel.anim = 0; sel.frame = 0; }
  const e = enemy();
  if (e) {
    sel.anim = Math.min(sel.anim, e.animations.length - 1);
    sel.frame = Math.max(0, Math.min(sel.frame, frames().length - 1));
    if (sel.step >= anim().moves.length) sel.step = -1;
  }
  palette.render();
  renderList();
  renderTimeline();
  renderProps();
  renderMoveset();
  renderPatterns();
  $('enNote').hidden = !mirrored();
  if (mirrored()) $('enNote').textContent = `Spiegelbild von ${e.mirror_of}: die Bilder malt man dort. Hier: Eigenschaften und Bewegung.`;
  painter.resize();
}

// The enemy being edited ("Neu laden" comes back to it).
export const current = () => sel.enemy;

export function show(target) {
  if (target.enemy && S.content.enemies[target.enemy]) { sel.enemy = target.enemy; sel.anim = 0; sel.frame = 0; sel.step = -1; }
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

// Applies `change` to a copy of the enemy and sends it as one step; what `change` returns (a note on
// frames added or taken away) ends the step's name.
function edit(change, reason) {
  const doc = deep(enemy());
  const note = change(doc);
  return commit([{ op: 'put', kind: 'enemy', name: sel.enemy, doc }], reason + (typeof note === 'string' ? note : ''));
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
      return el('div', { class: 'card' + (e.name === sel.enemy ? ' on' : ''), onclick: () => { stop(); sel.enemy = e.name; sel.anim = 0; sel.frame = 0; sel.step = -1; render(); } },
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
        onclick: () => { stop(); if (sel.anim !== ai) sel.step = -1; sel.anim = ai; sel.frame = fi; render(); } }, c, el('i', { text: fi + 1 }));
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
  renderMoves();
}

// The steps of the chosen animation: click one to place after it, drag one to move it.
function renderMoves() {
  const a = anim(), box = $('enMoves');
  const n = frames().length, need = a ? framesNeeded(a.moves) : 0;
  const off = a && n && (framesUsed(a.moves).stops ? need > n : need !== n);
  const count = $('enMoveCount');
  count.textContent = a ? `${a.moves.length} Schritte · ${n} Bilder` : '';
  count.className = 'chip' + (off ? ' warn' : '');
  count.title = off ? `Die Schritte zeigen ${need} Bilder, die Animation hat ${n}` : '';
  const moves = gameMoves();
  box.replaceChildren(...(a ? a.moves.map((mv, i) => {
    const row = el('div', { class: 'move' + (i === sel.step ? ' on' : ''), draggable: 'true', title: info(mv)[3],
      onclick: () => { sel.step = sel.step === i ? -1 : i; renderMoves(); renderMoveset(); },
      ondragstart: (e) => { e.dataTransfer.setData('text/plain', JSON.stringify({ from: i })); e.dataTransfer.effectAllowed = 'move'; },
      ondragover: (e) => { e.preventDefault(); e.stopPropagation(); const after = e.offsetY > row.clientHeight / 2; row.classList.toggle('drop-after', after); row.classList.toggle('drop-before', !after); },
      ondragleave: () => row.classList.remove('drop-after', 'drop-before'),
      ondrop: (e) => { e.preventDefault(); e.stopPropagation(); const after = row.classList.contains('drop-after'); row.classList.remove('drop-after', 'drop-before'); dropAt(e, after ? i + 1 : i); } },
    el('span', { class: 'i', text: i + 1 }), el('span', { class: 'g', text: info(mv)[1] }),
    el('select', { onclick: (ev) => ev.stopPropagation(), onchange: (ev) => setStep(i, ev.target.value) },
      ...moves.map((k) => { const o = el('option', { value: k, text: moveLabel(k) }); if (k === mv) o.selected = true; return o; }),
      moves.includes(mv) ? null : el('option', { value: mv, text: mv, selected: true })),
    el('button', { class: 'ghost', title: 'Schritt entfernen', onclick: (ev) => { ev.stopPropagation(); removeStep(i); } }, '✕'));
    return row;
  }) : []));
}

// The moveset: every move the game takes for a figure, to place with a click or by dragging.
function renderMoveset() {
  const a = anim();
  $('enInsertAt').textContent = !a ? '' : sel.step >= 0 ? `nach Schritt ${sel.step + 1}` : 'ans Ende';
  $('enMoveset').replaceChildren(...gameMoves().map((m) => el('button', { class: 'mv', draggable: 'true', title: info(m)[3], disabled: !a,
    onclick: () => place([m], insertAt(), `„${moveLabel(m)}"`),
    ondragstart: (e) => { e.dataTransfer.setData('text/plain', JSON.stringify({ steps: [m], what: `„${moveLabel(m)}"` })); e.dataTransfer.effectAllowed = 'copy'; } },
  el('span', { class: 'g', text: info(m)[1] }), moveLabel(m))));
}

// The step lists of all figures, each once (as the first figure that has it): placed into the chosen
// animation, or a new animation of the chosen figure with its chosen frame.
function patterns() {
  const out = new Map();
  for (const e of Object.values(S.content.enemies).sort((x, y) => x.name.localeCompare(y.name)))
    e.animations.forEach((a, ai) => {
      const key = a.moves.join(' ');
      if (!a.moves.length) return;
      if (out.has(key)) out.get(key).also.push(`${e.name} ${ai + 1}`);
      else out.set(key, { steps: [...a.moves], name: `${e.name} · Animation ${ai + 1}`, enemy: e, ai, also: [] });
    });
  return [...out.values()];
}

function renderPatterns() {
  const q = $('enPatSearch').value.trim().toLowerCase(), a = anim();
  $('enPatterns').replaceChildren(...patterns().filter((p) => !q || [p.name, ...p.also].join(' ').toLowerCase().includes(q)).map((p) => {
    const th = el('canvas');
    const src = p.enemy.mirror_of ? S.content.enemies[p.enemy.mirror_of] : p.enemy;
    const g = src && src.animations[p.ai] && src.animations[p.ai].frames && src.animations[p.ai].frames[0];
    if (g) drawThumb(th, p.enemy.mirror_of ? g.map((r) => [...r].reverse()) : g, 3);
    const glyphs = p.steps.map((m) => info(m)[1]);
    const what = `den Ablauf von ${p.name}`;
    return el('div', { class: 'pattern', draggable: 'true', title: p.steps.map((m, i) => `${i + 1} ${moveLabel(m)}`).join('\n'),
      ondragstart: (e) => { e.dataTransfer.setData('text/plain', JSON.stringify({ steps: p.steps, what })); e.dataTransfer.effectAllowed = 'copy'; } },
    th, el('div', { class: 'meta' }, el('b', { text: p.name }),
      el('span', { class: 'mute', text: `${p.steps.length} Schritte · ${framesNeeded(p.steps)} Bilder` + (p.also.length ? ` · auch ${p.also.join(', ')}` : '') }),
      el('span', { class: 'glyphs', text: glyphs.length > 22 ? glyphs.slice(0, 22).join(' ') + ' …' : glyphs.join(' ') })),
    el('div', { class: 'acts' },
      el('button', { disabled: !a, title: 'In die gewählte Animation einsetzen', onclick: () => place(p.steps, insertAt(), what) }, 'Einsetzen'),
      el('button', { disabled: !a || mirrored(), title: 'Eine neue Animation dieses Gegners mit diesem Ablauf und dem gewählten Bild', onclick: () => asAnimation(p) }, '+ Animation')));
  }));
}

const insertAt = () => (sel.step >= 0 ? sel.step + 1 : anim() ? anim().moves.length : 0);

// A mirror shows its source's frames: steps that would need frames more or fewer go there.
function mirrorBlocks(before, after) {
  if (!mirrored() || framesNeeded(before) === framesNeeded(after)) return false;
  status(`${sel.enemy} ist ein Spiegelbild von ${enemy().mirror_of}: Schritte, die Bilder brauchen, gehen nur dort.`);
  return true;
}

// Places `steps` at `at` in the chosen animation (frames fitted), then selects the last of them.
function place(steps, at, what) {
  const a = anim();
  if (!a || !steps.length) return Promise.resolve(false);
  at = Math.max(0, Math.min(at, a.moves.length));
  const next = [...a.moves];
  next.splice(at, 0, ...steps);
  if (mirrorBlocks(a.moves, next)) return Promise.resolve(false);
  sel.step = at + steps.length - 1;
  return edit((d) => {
    const an = d.animations[sel.anim];
    const b = movingBefore(an.moves, at);
    an.moves.splice(at, 0, ...steps);
    return fitFrames(an, b);
  }, `${sel.enemy}: ${what} bei Schritt ${at + 1} eingesetzt`);
}

function removeStep(i) {
  const a = anim(), mv = a.moves[i];
  const next = a.moves.filter((_, k) => k !== i);
  if (mirrorBlocks(a.moves, next)) return;
  if (sel.step >= i) sel.step = sel.step === i ? -1 : sel.step - 1;
  edit((d) => {
    const an = d.animations[sel.anim];
    const b = movingBefore(an.moves, i);
    an.moves.splice(i, 1);
    return fitFrames(an, b);
  }, `${sel.enemy}: Schritt ${i + 1} („${moveLabel(mv)}") entfernt`);
}

function setStep(i, mv) {
  const a = anim();
  const next = [...a.moves];
  next[i] = mv;
  if (mirrorBlocks(a.moves, next)) { renderMoves(); return; }
  edit((d) => {
    const an = d.animations[sel.anim];
    const b = movingBefore(an.moves, i);
    an.moves[i] = mv;
    return fitFrames(an, b);
  }, `${sel.enemy}: Schritt ${i + 1} ist jetzt „${moveLabel(mv)}"`);
}

// A drop on the step list: a step moved from `from`, or steps from the moveset placed.
function dropAt(e, at) {
  let data;
  try { data = JSON.parse(e.dataTransfer.getData('text/plain')); } catch { return; }
  const a = anim();
  if (!a || !data) return;
  if (Array.isArray(data.steps)) { place(data.steps, at, data.what || 'Schritte'); return; }
  const from = data.from;
  if (typeof from !== 'number' || from === at || from + 1 === at) return;
  const to = from < at ? at - 1 : at;
  const next = [...a.moves];
  next.splice(to, 0, ...next.splice(from, 1));
  if (mirrorBlocks(a.moves, next)) return;
  sel.step = to;
  edit((d) => {
    const an = d.animations[sel.anim];
    an.moves = next;
    return fitFrames(an, movingBefore(next, Math.min(from, to)));
  }, `${sel.enemy}: Schritt ${from + 1} → ${to + 1}`);
}

function asAnimation(p) {
  const g = frame() || [[-1]];
  const need = Math.max(1, framesNeeded(p.steps));
  edit((d) => { d.animations.push({ destroy: false, moves: [...p.steps], frames: Array.from({ length: need }, () => deep(g)) }); },
    `${sel.enemy}: neue Animation mit dem Ablauf von ${p.name}`)
    .then(() => { sel.anim = enemy().animations.length - 1; sel.frame = 0; sel.step = -1; render(); });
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
    .then(() => { sel.anim = enemy().animations.length - 1; sel.frame = 0; sel.step = -1; render(); });
}

async function delAnim(ai) {
  if (!(await confirmBox(`Animation ${ai + 1} entfernen?`, 'Ihre Bilder und Schritte verschwinden. Rückgängig geht.', 'Entfernen'))) return;
  sel.anim = 0; sel.frame = 0; sel.step = -1;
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
