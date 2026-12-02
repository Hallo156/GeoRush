// Levelwerk's page: the top bar, the seven areas (keys 1 to 7) with a status dot and a one-line summary
// each, the findings of the game's check, undo and redo, and play.
import { S, load, onChange, play, quit, redo, undo, runCheck } from './api.js';
import { el } from './colors.js';
import { nav, status, typing } from './ui.js';
import * as levels from './levels.js';
import * as campaign from './campaign.js';
import * as enemies from './enemies.js';
import * as attacks from './attacks.js';
import * as tiles from './tiles.js';
import * as music from './music.js';
import * as story from './story.js';

const $ = (id) => document.getElementById(id);
const AREAS = [levels, campaign, enemies, attacks, tiles, music, story];
let active = null;
const mounted = new Set();

function areaOf(file) {
  if (/music|\.wav/i.test(file)) return music;
  return AREAS.find((a) => a.owns(file)) || null;
}

// Findings of one area: [{severity, file, ...}]
function findingsFor(area) {
  if (!S.check || !S.check.findings) return [];
  return S.check.findings.filter((f) => areaOf(f.file) === area || (area === music && /music|\.wav/i.test(f.text)));
}

function renderAreas() {
  const box = $('areas');
  box.replaceChildren(...AREAS.map((a, i) => {
    const f = findingsFor(a);
    const errors = f.filter((x) => x.severity === 'error').length, warnings = f.length - errors;
    const dot = !S.check || !S.check.available ? 'none' : errors ? 'bad' : warnings ? 'warn' : 'ok';
    const line = S.content ? a.summary() + (errors ? ` · ${errors} Fehler` : '') + (warnings ? ` · ${warnings} Warnung${warnings === 1 ? '' : 'en'}` : '') : '';
    return el('button', { class: 'step' + (a === active ? ' on' : ''), title: `${a.title} (${i + 1})`, onclick: () => open(a) },
      el('span', { class: 'num' }, String(i + 1), el('span', { class: 'dot ' + dot })),
      el('span', { class: 'tt' }, el('b', { text: a.title }), el('span', { text: line })), el('kbd', { text: i + 1 }));
  }));
}

function open(area, payload) {
  if (!S.content) return;
  active = area;
  try { localStorage.setItem('levelwerk.area', area.id); } catch (e) { /* kein Speicher */ }
  for (const a of AREAS) $(`area-${a.id}`).hidden = a !== area;
  if (!mounted.has(area)) { area.mount(); mounted.add(area); }
  renderAreas();
  if (payload && area.show) area.show(payload); else area.render();
  $('statusKeys').textContent = area === levels || area === enemies
    ? 'B Stift · R Rechteck · F Füllen · I Pipette · E Radierer · Strg+Z/Y · 1–7 Bereiche'
    : 'Strg+Z/Y Rückgängig/Wiederholen · 1–7 Bereiche';
}
nav.top = () => renderTop();
nav.goto = (areaId, payload) => { const a = AREAS.find((x) => x.id === areaId); if (a) open(a, payload); };

function renderTop() {
  const h = S.history;
  $('btnUndo').disabled = !h.undo;
  $('btnRedo').disabled = !h.redo;
  $('btnUndo').title = h.undo ? `Rückgängig: ${h.undo} (Strg+Z)` : 'Nichts rückgängig zu machen';
  $('btnRedo').title = h.redo ? `Wiederholen: ${h.redo} (Strg+Y)` : 'Nichts zu wiederholen';
  $('lastStep').textContent = h.undo ? `Zuletzt: ${h.undo}` : '';
  $('btnPlay').disabled = !levels.current();
  $('btnPlay').title = levels.current() ? `${levels.current()} im Spiel starten (Strg+Enter)` : 'Erst ein Level wählen';
}

function renderCheck() {
  const c = S.check, dot = $('checkDot'), text = $('checkText');
  if (!c) { dot.className = 'dot none'; text.textContent = 'Prüfung …'; return; }
  if (!c.available) { dot.className = 'dot none'; text.textContent = 'keine Prüfung'; $('btnCheck').title = c.text || ''; return; }
  dot.className = 'dot ' + (c.errors ? 'bad' : c.warnings ? 'warn' : 'ok');
  text.textContent = c.errors || c.warnings ? `${c.errors} Fehler · ${c.warnings} Warnung${c.warnings === 1 ? '' : 'en'}` : 'alles in Ordnung';
  $('btnCheck').title = `Die Prüfung des Spiels (${c.exe}). Klick: Befunde zeigen`;
  renderFindings();
}

function target(f) {
  if (f.file.startsWith('levels/')) return { area: 'levels', payload: { level: f.file.slice(7, -5), screen: f.screen, x: f.x, y: f.y } };
  if (f.file.startsWith('enemies/')) return { area: 'enemies', payload: { enemy: f.file.slice(8, -5) } };
  const a = areaOf(f.file);
  return a ? { area: a.id, payload: null } : null;
}

function renderFindings() {
  const c = S.check, box = $('findList');
  if (!c || !c.available) {
    box.replaceChildren(el('div', { class: 'empty', text: c ? c.text : 'Die Prüfung läuft …' }));
    $('findSummary').textContent = '';
    return;
  }
  $('findSummary').textContent = `${c.errors} Fehler · ${c.warnings} Warnungen`;
  $('findSummary').className = 'chip ' + (c.errors ? 'bad' : c.warnings ? 'warn' : 'ok');
  if (!c.findings.length) { box.replaceChildren(el('div', { class: 'empty', text: 'Die Prüfung des Spiels findet nichts. ✓' })); return; }
  const byFile = new Map();
  for (const f of [...c.findings].sort((a, b) => (a.severity === b.severity ? 0 : a.severity === 'error' ? -1 : 1))) {
    if (!byFile.has(f.file)) byFile.set(f.file, []);
    byFile.get(f.file).push(f);
  }
  box.replaceChildren();
  for (const [file, list] of byFile) {
    box.append(el('div', { class: 'fgroup', text: file }));
    for (const f of list) {
      const t = target(f);
      const where = f.x >= 0 ? ` (Fenster ${f.screen + 1}, x ${f.x}, y ${f.y})` : f.screen >= 0 ? ` (Fenster ${f.screen + 1})` : '';
      box.append(el('div', { class: 'find' }, el('span', { class: 'dot ' + (f.severity === 'error' ? 'bad' : 'warn') }),
        el('span', { class: 't', text: f.text + where }),
        t ? el('button', { onclick: () => nav.goto(t.area, t.payload), title: 'Die Stelle zeigen' }, 'Zeigen') : null));
    }
  }
}

function toggleTheme() {
  const light = document.documentElement.dataset.theme !== 'light';
  if (light) document.documentElement.dataset.theme = 'light'; else delete document.documentElement.dataset.theme;
  try { localStorage.setItem('levelwerk.theme', light ? 'light' : 'dark'); } catch (e) { /* kein Speicher */ }
  $('btnTheme').textContent = light ? 'Dunkel' : 'Hell';
  if (active) active.render();
}

function keys(e) {
  if (e.ctrlKey && !e.altKey && (e.key === 'z' || e.key === 'Z') && !typing(e)) { e.preventDefault(); if (e.shiftKey) redo(); else undo(); return; }
  if (e.ctrlKey && !e.altKey && (e.key === 'y' || e.key === 'Y') && !typing(e)) { e.preventDefault(); redo(); return; }
  if (e.ctrlKey && e.key === 'Enter') { e.preventDefault(); if (levels.current()) play(levels.current(), $('playMode').value); return; }
  if (typing(e) || e.ctrlKey || e.altKey || e.metaKey || document.querySelector('dialog[open]')) return;
  if (/^[1-7]$/.test(e.key)) { open(AREAS[Number(e.key) - 1]); e.preventDefault(); return; }
  if (e.key === 'Escape') { $('findings').hidden = true; return; }
  if (active && active.key && active.key(e)) e.preventDefault();
}

async function boot() {
  $('btnUndo').addEventListener('click', undo);
  $('btnRedo').addEventListener('click', redo);
  $('btnPlay').addEventListener('click', () => levels.current() && play(levels.current(), $('playMode').value));
  $('btnCheck').addEventListener('click', () => { $('findings').hidden = !$('findings').hidden; renderFindings(); });
  $('findClose').addEventListener('click', () => { $('findings').hidden = true; });
  $('btnTheme').addEventListener('click', toggleTheme);
  $('btnTheme').textContent = document.documentElement.dataset.theme === 'light' ? 'Dunkel' : 'Hell';
  $('btnQuit').addEventListener('click', async () => { await quit(); document.body.replaceChildren(el('div', { class: 'empty', text: 'Levelwerk ist beendet. Das Fenster kann zu.' })); });
  window.addEventListener('keydown', keys);
  window.addEventListener('focus', () => { if (S.hash) refreshIfChanged(); });
  onChange((what) => {
    if (what === 'state') {
      if (!active) {
        let start = levels;
        try { start = AREAS.find((a) => a.id === localStorage.getItem('levelwerk.area')) || levels; } catch (e) { /* kein Speicher */ }
        open(start);
      } else active.render();
      if (!mounted.has(levels)) { levels.mount(); mounted.add(levels); levels.render(); }  // "Spielen" needs the chosen level
      renderTop();
      renderAreas();
    }
    if (what === 'check') { renderCheck(); renderAreas(); if (active && (active === levels || active === enemies)) active.render(); }
  });
  status('Lade …');
  await load();
  status('Bereit. Jede Änderung ist sofort gespeichert und ein Schritt für Rückgängig.');
}

// Back in the window after editing files elsewhere: reload when they changed.
async function refreshIfChanged() {
  const r = await fetch('/api/state');
  if (!r.ok) return;
  const st = await r.json();
  if (st.hash !== S.hash) { await load(); status('Die Dateien hatten sich außerhalb geändert – neu geladen.'); }
  else runCheck();
}

boot();
