// How a code looks in the editor: the game's own colours from tiles.json, plus a small mark for what
// moves or blinks in the game (goal, keys, portals, switches, doors, enemies, attacks), so a still
// picture still tells them apart.
import { S } from './api.js';

export const GRID = 24;
export const KIND_LABEL = {
  leer: 'Leer', spieler: 'Spieler', ziel: 'Ziel', schluessel: 'Schlüssel', tuer: 'Türen', wand: 'Wände', gefahr: 'Gefahr',
  gegner: 'Läufer & Flieger', portal: 'Portale', schalter: 'Schalter', schalttuer: 'Schalttüren', geheim: 'Geheim',
  spur: 'Spuren', deko: 'Deko', faehigkeit: 'Fähigkeit', led: 'LED-Felder', laser: 'Laserschranken', schleuder: 'Schleudern',
};
export const KIND_ORDER = ['leer', 'wand', 'spieler', 'ziel', 'gefahr', 'gegner', 'schluessel', 'tuer', 'schalter', 'schalttuer',
  'led', 'laser', 'portal', 'schleuder', 'geheim', 'faehigkeit', 'deko', 'spur'];

export const isAttack = (c) => c >= 2001 && c <= 2199;
export const isEnemy = (c) => c <= -2;

let cache = null, cacheFor = null;
function table() {
  const tiles = S.content && S.content.tiles;
  if (cacheFor === tiles && cache) return cache;
  cache = new Map();
  cacheFor = tiles;
  if (tiles) for (const t of tiles.tiles) cache.set(t.code, t);
  return cache;
}

export function tileDef(code) { return table().get(code) || null; }

export function enemyByCode(code) {
  if (!S.content) return null;
  for (const e of Object.values(S.content.enemies)) if (e.code === code) return e;
  return null;
}

export function attackByCode(code) {
  return S.content ? S.content.attacks.attacks.find((a) => a.code === code) || null : null;
}

// Name of a code for the status line and tooltips.
export function codeName(code) {
  if (code === -1) return 'Durchsichtig';
  const t = tileDef(code);
  if (t) return t.name;
  if (isEnemy(code)) { const e = enemyByCode(code); return e ? `Gegner ${e.name}` : 'Gegner (unbekannt)'; }
  if (isAttack(code)) { const a = attackByCode(code); return a ? `Angriff ${a.name}` : 'Angriff (unbekannt)'; }
  return 'unbekannter Code';
}

// {fill, mark, num}: the colour to paint and the mark to draw over it.
export function look(code, timestop = false) {
  const tiles = S.content.tiles;
  if (code === -1) return { fill: null, mark: 'clear' };
  const t = tileDef(code);
  if (t) {
    let spec = t.color;
    if (timestop) spec = t.timestop !== undefined ? t.timestop : '#000000';
    if (typeof spec === 'string') {
      if (t.kind === 'schleuder') return { fill: spec, mark: 'arrow', num: code };
      if (code === 9997 || code === 9998) return { fill: spec, mark: 'secret', text: code === 9997 ? 'H' : 'W' };
      return { fill: spec, mark: t.kind === 'geheim' ? 'secret' : null };
    }
    switch (spec.effect) {
      case 'rainbow': return { fill: '#ff5050', mark: 'rainbow' };
      case 'rainbow2': return { fill: '#50a0ff', mark: 'rainbow' };
      case 'key': return { fill: spec.base, mark: 'key' };
      case 'portal': return { fill: spec.base, mark: 'portal' };
      case 'door': return { fill: spec.base, mark: 'door', num: spec.lock };
      case 'button': {
        const door = tileDef(spec.door);
        return { fill: door && door.color.base ? door.color.base : '#888888', mark: 'button' };
      }
      case 'fade': return { fill: '#c8c8c8', mark: 'fade' };
      case 'enemy_trail': return { fill: spec.base, mark: null };
      default: return { fill: spec.base || '#888888', mark: null };
    }
  }
  if (isAttack(code)) return { fill: tiles.attack_color, mark: 'attack' };
  if (isEnemy(code)) return { fill: tiles.enemy_marker_color, mark: 'enemy', num: code };
  return { fill: tiles.unknown_color || '#000000', mark: 'unknown' };
}

function checker(ctx, x, y, s) {
  const css = getComputedStyle(document.documentElement);
  const a = css.getPropertyValue('--checker-a') || '#2a2d33', b = css.getPropertyValue('--checker-b') || '#22252a';
  const h = s / 2;
  ctx.fillStyle = a; ctx.fillRect(x, y, s, s);
  ctx.fillStyle = b; ctx.fillRect(x, y, h, h); ctx.fillRect(x + h, y + h, s - h, s - h);
}

function contrast(hex) {
  const v = parseInt((hex || '#000000').slice(1), 16);
  const l = 0.299 * (v >> 16) + 0.587 * ((v >> 8) & 255) + 0.114 * (v & 255);
  return l > 140 ? 'rgba(0,0,0,.75)' : 'rgba(255,255,255,.85)';
}

// Paints one cell of `size` pixels at x, y. Marks only where there is room for them.
export function drawCell(ctx, code, x, y, size, timestop = false) {
  const L = look(code, timestop);
  if (L.mark === 'clear') { checker(ctx, x, y, size); return; }
  ctx.fillStyle = L.fill;
  ctx.fillRect(x, y, size, size);
  if (size < 9 || !L.mark) return;
  const c = contrast(L.fill), m = size / 2;
  ctx.save();
  ctx.strokeStyle = c; ctx.fillStyle = c; ctx.lineWidth = Math.max(1, size / 12);
  switch (L.mark) {
    case 'rainbow': {
      const cols = ['#ff5050', '#ffd34d', '#4dd27a', '#4d8dff'];
      for (let i = 0; i < 4; i++) { ctx.fillStyle = cols[i]; ctx.fillRect(x + (i % 2) * m, y + (i >> 1) * m, m, m); }
      break;
    }
    case 'fade': {
      const g = ctx.createLinearGradient(x, y, x + size, y + size);
      g.addColorStop(0, '#ffffff'); g.addColorStop(1, '#5a5a5a');
      ctx.fillStyle = g; ctx.fillRect(x, y, size, size);
      break;
    }
    case 'key':
      ctx.beginPath(); ctx.arc(x + m * 0.75, y + m, size * 0.16, 0, 7); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(x + m * 0.75 + size * 0.16, y + m); ctx.lineTo(x + size * 0.82, y + m);
      ctx.lineTo(x + size * 0.82, y + m + size * 0.14); ctx.stroke();
      break;
    case 'portal':
      ctx.beginPath(); ctx.arc(x + m, y + m, size * 0.3, 0, 7); ctx.stroke();
      ctx.beginPath(); ctx.arc(x + m, y + m, size * 0.12, 0, 7); ctx.stroke();
      break;
    case 'button':
      ctx.fillStyle = 'rgba(255,255,255,.9)'; ctx.fillRect(x + size * 0.3, y + size * 0.3, size * 0.4, size * 0.4);
      break;
    case 'arrow': {
      // A launcher: an arrow its way (26 up, 27 right, 28 down, 29 left).
      const turn = [-Math.PI / 2, 0, Math.PI / 2, Math.PI][L.num - 26] || 0;
      ctx.translate(x + m, y + m); ctx.rotate(turn);
      ctx.beginPath(); ctx.moveTo(-size * 0.3, 0); ctx.lineTo(size * 0.2, 0); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(size * 0.32, 0); ctx.lineTo(size * 0.08, -size * 0.2); ctx.lineTo(size * 0.08, size * 0.2); ctx.closePath(); ctx.fill();
      break;
    }
    case 'door':
    case 'enemy':
    case 'attack':
    case 'unknown':
    case 'secret': {
      const text = L.mark === 'door' ? String(L.num) : L.mark === 'enemy' ? enemyShort(L.num, size) : L.mark === 'attack' ? '✶' : L.mark === 'secret' ? (L.text || '?') : '!';
      if (L.mark === 'enemy') { ctx.strokeStyle = '#e04040'; ctx.strokeRect(x + 1, y + 1, size - 2, size - 2); ctx.fillStyle = '#e04040'; }
      if (L.mark === 'secret') ctx.fillStyle = L.text ? c : '#9a6bff';
      ctx.font = `bold ${Math.floor(size * (text.length > 1 ? 0.42 : 0.55))}px system-ui, sans-serif`;
      ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
      ctx.fillText(text, x + m, y + m + 1);
      break;
    }
  }
  ctx.restore();
}

// An enemy's start cell: the first letters of its name (two where the cell has room).
function enemyShort(code, size) {
  const e = enemyByCode(code);
  if (!e) return '?';
  const caps = e.name.replace(/[^A-Z0-9]/g, '');
  const two = caps.length >= 2 ? caps.slice(0, 2) : e.name.slice(0, 2);
  return size >= 18 ? two : two[0];
}

// A small picture of a grid (rows of codes) on `canvas`, `px` pixels per cell, no marks.
export function drawThumb(canvas, grid, px = 2, timestop = false) {
  const h = grid.length, w = h ? grid[0].length : 0;
  canvas.width = Math.max(1, w * px);
  canvas.height = Math.max(1, h * px);
  const ctx = canvas.getContext('2d');
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) drawCell(ctx, grid[y][x], x * px, y * px, px, timestop);
}

// A swatch of one code (palette, current tile). An enemy shows its first picture.
export function drawSwatch(canvas, code, size = 22) {
  const r = window.devicePixelRatio || 1, px = Math.round(size * r);
  canvas.width = px;
  canvas.height = px;
  const ctx = canvas.getContext('2d');
  const e = isEnemy(code) ? enemyByCode(code) : null;
  const src = e && e.mirror_of ? enemyByName(e.mirror_of) : e;
  const g = src && src.animations[0] && src.animations[0].frames && src.animations[0].frames[0];
  if (!g) { drawCell(ctx, code, 0, 0, px); return; }
  const rows = e.mirror_of ? g.map((row) => [...row].reverse()) : g;
  const n = Math.max(rows.length, rows[0].length), cs = px / n;
  checker(ctx, 0, 0, px);
  const ox = (px - rows[0].length * cs) / 2, oy = (px - rows.length * cs) / 2;
  for (let y = 0; y < rows.length; y++) for (let x = 0; x < rows[0].length; x++)
    if (rows[y][x] !== -1) drawCell(ctx, rows[y][x], Math.floor(ox + x * cs), Math.floor(oy + y * cs), Math.ceil(cs));
}

function enemyByName(name) { return S.content ? S.content.enemies[name] || null : null; }

export function el(tag, attrs = {}, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs)) {
    if (v === undefined || v === null || v === false) continue;
    if (k === 'class') e.className = v;
    else if (k.startsWith('on')) e.addEventListener(k.slice(2), v);
    else if (k === 'text') e.textContent = v;
    else if (v === true) e.setAttribute(k, '');
    else e.setAttribute(k, v);
  }
  for (const kid of kids.flat()) if (kid !== null && kid !== undefined && kid !== false) e.append(kid instanceof Node ? kid : String(kid));
  return e;
}
