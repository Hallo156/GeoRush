// Levelwerk's page (built like Rigwerk): the top bar, the seven areas (keys 1 to 7) with a status dot and a
// one-line summary each, and per area a dock of windows (dock.js) with a rail on the left that opens and closes
// them; the findings of the game's check and the history are windows of every area. Each area's layout is kept
// per machine (/api/ui/layout); "Layout zurücksetzen" brings back the start layout below.
import { S, load, onChange, play, quit, redo, undo, runCheck } from './api.js';
import { el } from './colors.js';
import { createDock } from './dock.js';
import { log, nav, restingHint, toast, typing } from './ui.js';
import * as levels from './levels.js';
import * as campaign from './campaign.js';
import * as enemies from './enemies.js';
import * as attacks from './attacks.js';
import * as tiles from './tiles.js';
import * as music from './music.js';
import * as story from './story.js';

const $ = (id) => document.getElementById(id);
const AREAS = [levels, campaign, enemies, attacks, tiles, music, story];
const PANES = [...document.querySelectorAll('#panes > [data-pane]')];   // before any dock takes them
let active = null;
const mounted = new Set();
const docks = {};          // area id -> its dock
let layouts = {};          // area id -> the layout this machine keeps

// The start layouts: g(tabs) is a group of tabs, row/col take [share, node] pairs.
const row = (...k) => ({ split: 'row', sizes: k.map((x) => x[0]), children: k.map((x) => x[1]) });
const col = (...k) => ({ split: 'col', sizes: k.map((x) => x[0]), children: k.map((x) => x[1]) });
const LAYOUTS = {
  levels: (g) => row([0.18, g(['lv-list'])], [0.56, g(['lv-view'])], [0.26, col([0.6, g(['lv-palette'])], [0.4, g(['lv-screens', 'lv-props'])])]),
  campaign: (g) => row([0.77, g(['cp-board'])], [0.23, g(['cp-loading'])]),
  enemies: (g) => row([0.15, g(['en-list'])], [0.5, col([0.7, g(['en-view'])], [0.3, g(['en-timeline'])])], [0.17, g(['en-palette', 'en-props'])], [0.18, col([0.45, g(['en-moves'])], [0.55, g(['en-moveset'])])]),
  attacks: (g) => row([0.18, g(['at-list'])], [0.5, g(['at-view'])], [0.32, col([0.34, g(['at-props', 'at-users'])], [0.66, g(['at-shots'])])]),
  tiles: (g) => row([0.72, g(['tl-table'])], [0.28, col([0.68, g(['tl-preview'])], [0.32, g(['tl-special'])])]),
  music: (g) => row([0.74, col([0.55, g(['mu-table'])], [0.45, g(['mu-levels'])])], [0.26, g(['mu-menu'])]),
  story: (g) => row([0.2, g(['st-list'])], [0.44, g(['st-view'])], [0.36, col([0.45, g(['st-entry'])], [0.55, g(['st-lines'])])]),
};

const PAINT_KEYS = 'B Stift · R Rechteck · F Füllen · I Pipette · E Radierer · Alt+Klick nimmt eine Kachel auf';

function icon(id) {
  const NS = 'http://www.w3.org/2000/svg';
  const s = document.createElementNS(NS, 'svg');
  s.setAttribute('class', 'ic');
  const u = document.createElementNS(NS, 'use');
  u.setAttribute('href', '#' + id);
  s.appendChild(u);
  return s;
}

function areaOf(file) {
  if (/music|\.wav/i.test(file)) return music;
  return AREAS.find((a) => a.owns(file)) || null;
}

// Findings of one area: [{severity, file, ...}]
function findingsFor(area) {
  if (!S.check || !S.check.findings || !area) return [];
  return S.check.findings.filter((f) => areaOf(f.file) === area || (area === music && /music|\.wav/i.test(f.text)));
}

const plural = (n, one, many) => `${n} ${n === 1 ? one : many}`;

function renderAreas() {
  const box = $('areas');
  box.replaceChildren(...AREAS.map((a, i) => {
    const f = findingsFor(a);
    const errors = f.filter((x) => x.severity === 'error').length, warnings = f.length - errors;
    const dot = !S.check || !S.check.available ? 'none' : errors ? 'bad' : warnings ? 'warn' : 'ok';
    const line = S.content ? a.summary() + (errors ? ` · ${errors} Fehler` : '') + (warnings ? ` · ${plural(warnings, 'Warnung', 'Warnungen')}` : '') : '';
    return el('button', { class: 'step' + (a === active ? ' on' : ''), title: `${a.title} (${i + 1})`, onclick: () => open(a) },
      el('span', { class: 'num' }, String(i + 1), el('span', { class: 'dot ' + dot })),
      el('span', { class: 'tt' }, el('b', { text: a.title }), el('span', { text: line })), el('kbd', { text: i + 1 }));
  }));
}

// ---------------------------------------------------------------- the docks and the rail

function saveLayout(areaId, layout) {
  layouts[areaId] = layout;
  fetch('/api/ui/layout', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ area: areaId, layout }) })
    .then((r) => { if (!r.ok) log('Das Layout ließ sich nicht merken.', 'bad'); })
    .catch(() => log('Das Layout ließ sich nicht merken: der Server antwortet nicht.', 'bad'));
}

function dockOf(area) {
  if (docks[area.id]) return docks[area.id];
  const els = PANES.filter((p) => p.dataset.area === area.id || p.dataset.area === 'all');
  const home = {};
  for (const p of els) home[p.dataset.pane] = p.dataset.home || 'left';
  const D = createDock($(`dock-${area.id}`), els, {
    center: els.find((p) => p.dataset.fixed === '1').dataset.pane,
    home,
    defaults: LAYOUTS[area.id],
    save: (layout) => saveLayout(area.id, layout),
    toast: (text, bad) => toast(text, bad ? 'bad' : ''),
  });
  docks[area.id] = D;
  D.onChange(() => { if (active === area) renderRail(); });
  D.init(layouts[area.id]);
  return D;
}

// a rail button or the check chip: closes the window when it is in front, else brings it there
function toggle(pane) {
  const D = active && docks[active.id];
  if (!D) return;
  if (D.isShown(pane) && !D.isFixed(pane)) D.close(pane); else D.reveal(pane);
}
nav.reveal = (pane) => { const D = active && docks[active.id]; if (D) D.reveal(pane); };

function renderRail() {
  const D = active && docks[active.id];
  if (!D) return;
  const btn = (p) => {
    const id = p.dataset.pane, title = p.dataset.title;
    const b = el('button', { class: 'rb' + (D.isShown(id) ? ' on' : ''), 'data-go': id, onclick: () => toggle(id),
      title: `${title} – Klick: öffnen oder schließen` }, icon(p.dataset.icon), el('span', { text: p.dataset.rail || title }));
    if (id === 'find') {
      const f = findingsFor(active), errors = f.filter((x) => x.severity === 'error').length;
      if (f.length) {
        b.append(el('i', { class: 'badge' + (errors ? '' : ' warn'), text: f.length > 99 ? '99+' : String(f.length) }));
        b.title = `Befunde in ${active.title}: ${errors} Fehler, ${plural(f.length - errors, 'Warnung', 'Warnungen')} – Klick: öffnen oder schließen`;
      }
    }
    return b;
  };
  $('rail').replaceChildren(el('div', { class: 'rlabel', text: active.title, title: active.title }),
    ...PANES.filter((p) => p.dataset.area === active.id && p.dataset.fixed !== '1').map(btn),
    el('div', { class: 'rsep' }),
    ...PANES.filter((p) => p.dataset.area === 'all').map(btn));
}

function centerOf(area) {
  const p = PANES.find((x) => x.dataset.area === area.id && x.dataset.fixed === '1');
  return p && p.dataset.pane;
}

function open(area, payload) {
  if (!S.content) return;
  active = area;
  try { localStorage.setItem('levelwerk.area', area.id); } catch (e) { /* kein Speicher */ }
  for (const a of AREAS) $(`dock-${a.id}`).hidden = a !== area;
  const D = dockOf(area);
  D.refresh();                       // the shared windows (Befunde, Verlauf) come over from the last area
  if (!mounted.has(area)) { area.mount(); mounted.add(area); }
  renderAreas();
  if (payload && area.show) { area.show(payload); D.reveal(centerOf(area)); } else area.render();
  renderRail();
  renderFindings();
}
nav.top = () => renderTop();
nav.goto = (areaId, payload) => { const a = AREAS.find((x) => x.id === areaId); if (a) open(a, payload); };

// ---------------------------------------------------------------- top bar, findings, history

function renderTop() {
  const h = S.history;
  $('btnUndo').disabled = !h.undo;
  $('btnRedo').disabled = !h.redo;
  $('btnUndo').title = h.undo ? `Rückgängig: ${h.undo} (Strg+Z)` : 'Nichts rückgängig zu machen';
  $('btnRedo').title = h.redo ? `Wiederholen: ${h.redo} (Strg+Y)` : 'Nichts zu wiederholen';
  $('lastStep').textContent = h.undo ? `Zuletzt: ${h.undo}` : '';
  $('btnPlay').disabled = !levels.current();
  $('btnPlay').title = levels.current() ? `${levels.current()} im Spiel starten (Strg+Enter)` : 'Erst ein Level wählen';
  $('logSteps').replaceChildren(...(h.steps || []).slice().reverse().map((s) => el('div', { text: s, title: s })));
}

function renderCheck() {
  const c = S.check, dot = $('checkDot'), text = $('checkText');
  if (!c) { dot.className = 'dot none'; text.textContent = 'Prüfung …'; return; }
  if (!c.available) { dot.className = 'dot none'; text.textContent = 'keine Prüfung'; $('btnCheck').title = c.text || ''; return; }
  dot.className = 'dot ' + (c.errors ? 'bad' : c.warnings ? 'warn' : 'ok');
  text.textContent = c.errors || c.warnings ? `${c.errors} Fehler · ${plural(c.warnings, 'Warnung', 'Warnungen')}` : 'alles in Ordnung';
  $('btnCheck').title = `Die Prüfung des Spiels (${c.exe}). Klick: die Befunde`;
  renderFindings();
  renderRail();
}

function target(f) {
  if (f.file.startsWith('levels/')) return { area: 'levels', payload: { level: f.file.slice(7, -5), screen: f.screen, x: f.x, y: f.y } };
  if (f.file.startsWith('enemies/')) return { area: 'enemies', payload: { enemy: f.file.slice(8, -5) } };
  const a = areaOf(f.file);
  return a ? { area: a.id, payload: null } : null;
}

function renderFindings() {
  const c = S.check, box = $('findList'), sum = $('findSummary');
  if (!c || !c.available) {
    box.replaceChildren(el('div', { class: 'empty', text: c ? c.text : 'Die Prüfung läuft …' }));
    sum.textContent = '';
    sum.className = 'chip';
    return;
  }
  const all = $('findAll').checked;
  const list = all ? c.findings : findingsFor(active);
  const errors = list.filter((f) => f.severity === 'error').length;
  sum.textContent = `${errors} Fehler · ${plural(list.length - errors, 'Warnung', 'Warnungen')}`;
  sum.className = 'chip ' + (errors ? 'bad' : list.length ? 'warn' : 'ok');
  if (!list.length) {
    const others = c.findings.length;
    box.replaceChildren(el('div', { class: 'empty' },
      all || !active ? 'Die Prüfung des Spiels findet nichts. ✓' : `In ${active.title} findet die Prüfung nichts. ✓`,
      !all && others ? el('div', { text: `In den anderen Bereichen: ${others}. „alle Bereiche“ zeigt sie.` }) : null));
    return;
  }
  const byFile = new Map();
  for (const f of [...list].sort((a, b) => (a.severity === b.severity ? 0 : a.severity === 'error' ? -1 : 1))) {
    if (!byFile.has(f.file)) byFile.set(f.file, []);
    byFile.get(f.file).push(f);
  }
  box.replaceChildren();
  for (const [file, fs] of byFile) {
    box.append(el('div', { class: 'fgroup', text: file }));
    for (const f of fs) {
      const t = target(f);
      const where = f.x >= 0 ? `Fenster ${f.screen + 1}, x ${f.x}, y ${f.y}` : f.screen >= 0 ? `Fenster ${f.screen + 1}` : '';
      const row = el('div', { class: 'find ' + (f.severity === 'error' ? 'block' : 'warn'), title: f.text },
        el('div', { class: 't' }, el('span', { text: f.text })),
        el('div', { class: 'fx' }, where ? el('span', { class: 'where', text: where }) : null,
          t ? el('button', { title: 'Die Stelle zeigen', onclick: (e) => { e.stopPropagation(); nav.goto(t.area, t.payload); } }, 'Zeigen') : null));
      row.addEventListener('click', () => row.classList.toggle('open'));
      box.append(row);
    }
  }
}

// ---------------------------------------------------------------- theme, reload, keys

function setThemeText() { $('themeText').textContent = document.documentElement.dataset.theme === 'light' ? 'Dunkel' : 'Hell'; }

function toggleTheme() {
  const light = document.documentElement.dataset.theme !== 'light';
  if (light) document.documentElement.dataset.theme = 'light'; else delete document.documentElement.dataset.theme;
  try { localStorage.setItem('levelwerk.theme', light ? 'light' : 'dark'); } catch (e) { /* kein Speicher */ }
  setThemeText();
  if (active) active.render();
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// "Neu laden": the page comes back as it was (area, level, enemy); with newer server code on disk the server
// starts anew first.
async function reload() {
  try {
    sessionStorage.setItem('levelwerk.back', JSON.stringify({ area: active && active.id, level: levels.current(), enemy: enemies.current() }));
  } catch (e) { /* kein Speicher */ }
  let st = null;
  try { st = await (await fetch('/api/status')).json(); } catch (e) { /* kein Server: die Seite lädt trotzdem */ }
  if (st && st.code_changed) {
    toast('Der Server hat neuen Code – er startet neu …');
    await fetch('/api/restart', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: '{}' }).catch(() => null);
    for (let i = 0; i < 60; i++) {
      await sleep(250);
      try {
        const r = await fetch('/api/status');
        if (r.ok && (await r.json()).pid !== st.pid) break;
      } catch (e) { /* noch nicht da */ }
    }
  }
  location.reload();
}

function keys(e) {
  if (e.ctrlKey && !e.altKey && (e.key === 'z' || e.key === 'Z') && !typing(e)) { e.preventDefault(); if (e.shiftKey) redo(); else undo(); return; }
  if (e.ctrlKey && !e.altKey && (e.key === 'y' || e.key === 'Y') && !typing(e)) { e.preventDefault(); redo(); return; }
  if (e.ctrlKey && e.key === 'Enter') { e.preventDefault(); if (levels.current()) play(levels.current(), $('playMode').value); return; }
  if (typing(e) || e.ctrlKey || e.altKey || e.metaKey || document.querySelector('dialog[open]')) return;
  if (/^[1-7]$/.test(e.key)) { open(AREAS[Number(e.key) - 1]); e.preventDefault(); return; }
  if (active && active.key && active.key(e)) e.preventDefault();
}

// a view's canvas starts below its pill of tools, however many rows the pill takes
function fitViews() {
  for (const vt of document.querySelectorAll('.view > .vtools')) {
    new ResizeObserver(() => {
      if (!vt.offsetParent) return;                                    // hidden: keep what it had
      vt.parentElement.style.setProperty('--vtools-h', vt.childElementCount ? `${vt.offsetHeight + 16}px` : '0px');
    }).observe(vt);
  }
}

async function loadLayouts() {
  try {
    const r = await fetch('/api/ui/layout');
    if (r.ok) layouts = (await r.json()).layouts || {};
  } catch (e) { /* ohne gemerktes Layout: die Start-Layouts */ }
}

function startArea() {
  let back = null;
  try { back = JSON.parse(sessionStorage.getItem('levelwerk.back') || 'null'); sessionStorage.removeItem('levelwerk.back'); } catch (e) { /* kein Speicher */ }
  if (back && back.level && S.content.levels[back.level]) { if (!mounted.has(levels)) { levels.mount(); mounted.add(levels); } levels.show({ level: back.level }); }
  if (back && back.enemy && S.content.enemies[back.enemy]) { if (!mounted.has(enemies)) { enemies.mount(); mounted.add(enemies); } enemies.show({ enemy: back.enemy }); }
  let start = levels;
  try { start = AREAS.find((a) => a.id === ((back && back.area) || localStorage.getItem('levelwerk.area'))) || levels; } catch (e) { /* kein Speicher */ }
  open(start);
}

async function boot() {
  $('btnUndo').addEventListener('click', undo);
  $('btnRedo').addEventListener('click', redo);
  $('btnPlay').addEventListener('click', () => levels.current() && play(levels.current(), $('playMode').value));
  $('btnCheck').addEventListener('click', () => toggle('find'));
  $('findAll').addEventListener('change', renderFindings);
  $('btnLayout').addEventListener('click', () => {
    if (!active) return;
    dockOf(active).reset();
    toast(`Die Fenster von ${active.title} stehen wieder am Anfang.`);
  });
  $('btnTheme').addEventListener('click', toggleTheme);
  setThemeText();
  $('btnReload').addEventListener('click', reload);
  $('btnQuit').addEventListener('click', async () => { await quit(); document.body.replaceChildren(el('div', { class: 'empty', text: 'Levelwerk ist beendet. Das Fenster kann zu.' })); });
  window.addEventListener('keydown', keys);
  window.addEventListener('focus', () => { if (S.hash) refreshIfChanged(); });
  restingHint('lvHint', PAINT_KEYS);
  restingHint('enHint', PAINT_KEYS + ' · Leertaste spielt · ←/→ Bild');
  fitViews();
  onChange((what) => {
    if (what === 'state') {
      if (!active) startArea(); else active.render();
      if (!mounted.has(levels)) { levels.mount(); mounted.add(levels); levels.render(); }  // "Spielen" needs the chosen level
      renderTop();
      renderAreas();
    }
    if (what === 'check') { renderCheck(); renderAreas(); if (active && (active === levels || active === enemies)) active.render(); }
  });
  await loadLayouts();
  log('Lade …');
  await load();
  log('Bereit. Jede Änderung ist sofort gespeichert und ein Schritt für Rückgängig.');
}

// Back in the window after editing files elsewhere: reload when they changed.
async function refreshIfChanged() {
  const r = await fetch('/api/state');
  if (!r.ok) return;
  const st = await r.json();
  if (st.hash !== S.hash) { await load(); toast('Die Dateien hatten sich außerhalb geändert – neu geladen.'); }
  else runCheck();
}

boot();
