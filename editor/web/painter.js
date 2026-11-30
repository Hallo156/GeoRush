// A paint surface for a grid of codes: the level painter and the sprite painter share it.
// Tools: Stift (B), Rechteck (R, with Shift only the edge), Füllen (F), Pipette (I), Radierer (E).
// A stroke draws at once on the page and goes to the server as one step when the mouse comes up.
import { drawCell, el } from './colors.js';

export const TOOLS = [
  { id: 'pen', key: 'B', label: 'Stift', title: 'Stift: Zellen malen (B)' },
  { id: 'rect', key: 'R', label: 'Rechteck', title: 'Rechteck: ziehen füllt, mit Umschalt nur der Rand (R)' },
  { id: 'fill', key: 'F', label: 'Füllen', title: 'Füllen: die zusammenhängende Fläche gleicher Kacheln (F)' },
  { id: 'pick', key: 'I', label: 'Pipette', title: 'Pipette: eine Kachel aufnehmen (I, oder Alt+Klick)' },
  { id: 'erase', key: 'E', label: 'Radierer', title: 'Radierer: malt die rechte Kachel (E)' },
];

export class Painter {
  // opts: grid() -> rows, primary() / secondary() -> code, commit(cells, what), pick(code),
  //       hover(x, y, code) (x = -1: off the grid), readonly() -> bool
  constructor(canvas, wrap, opts) {
    this.c = canvas;
    this.wrap = wrap;
    this.o = opts;
    this.tool = 'pen';
    this.lines = true;
    this.cell = 16;
    this.pending = null;   // Map "x,y" -> code: the stroke being drawn
    this.inflight = [];    // strokes sent to the server and not answered yet, oldest first
    this.rect = null;      // {x0, y0, x1, y1, code, edge}
    this.hoverAt = null;
    this.mark = null;      // {x, y, until} a cell to point at (a finding)
    this.timestop = false;
    canvas.addEventListener('pointerdown', (e) => this.down(e));
    canvas.addEventListener('pointermove', (e) => this.move(e));
    canvas.addEventListener('pointerup', (e) => this.up(e));
    canvas.addEventListener('pointerleave', () => { this.hoverAt = null; this.o.hover(-1, -1, null); this.draw(); });
    canvas.addEventListener('contextmenu', (e) => e.preventDefault());
    new ResizeObserver(() => this.resize()).observe(wrap);
  }

  toolbar(box, extra = []) {
    box.replaceChildren(...TOOLS.map((t) => el('button', {
      class: 'tool', 'data-tool': t.id, title: t.title, onclick: () => this.setTool(t.id),
    }, t.label, el('kbd', { text: t.key }))), el('span', { class: 'sep' }), ...extra);
    this.toolBox = box;
    this.setTool(this.tool);
  }

  setTool(t) {
    this.tool = t;
    if (this.toolBox) for (const b of this.toolBox.querySelectorAll('[data-tool]')) b.classList.toggle('on', b.dataset.tool === t);
  }

  key(e) {
    const t = TOOLS.find((x) => x.key === e.key.toUpperCase());
    if (t && !e.ctrlKey && !e.altKey && !e.metaKey) { this.setTool(t.id); return true; }
    return false;
  }

  size() {
    const g = this.o.grid();
    return g && g.length ? { w: g[0].length, h: g.length } : { w: 1, h: 1 };
  }

  resize() {
    const { w, h } = this.size();
    const W = this.wrap.clientWidth - 28, H = this.wrap.clientHeight - 28;
    this.cell = Math.max(6, Math.floor(Math.min(W / w, H / h)));
    const r = window.devicePixelRatio || 1;
    this.c.style.width = `${this.cell * w}px`;
    this.c.style.height = `${this.cell * h}px`;
    this.c.width = Math.round(this.cell * w * r);
    this.c.height = Math.round(this.cell * h * r);
    this.draw();
  }

  at(e) {
    const r = this.c.getBoundingClientRect();
    const x = Math.floor((e.clientX - r.left) / this.cell), y = Math.floor((e.clientY - r.top) / this.cell);
    const { w, h } = this.size();
    return x >= 0 && y >= 0 && x < w && y < h ? { x, y } : null;
  }

  // What the cell shows: the stroke being drawn, else the newest stroke on its way, else the content.
  code(x, y, skip = null) {
    const k = `${x},${y}`;
    if (this.pending && this.pending !== skip && this.pending.has(k)) return this.pending.get(k);
    for (let i = this.inflight.length - 1; i >= 0; i--) if (this.inflight[i] !== skip && this.inflight[i].has(k)) return this.inflight[i].get(k);
    return this.o.grid()[y][x];
  }

  draw() {
    const g = this.o.grid();
    if (!g || !g.length) return;
    const ctx = this.c.getContext('2d');
    const r = window.devicePixelRatio || 1, s = this.cell * r;
    const { w, h } = this.size();
    const inRect = this.rectCells();
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        const k = `${x},${y}`;
        const code = inRect && inRect.has(k) ? inRect.get(k) : this.code(x, y);
        drawCell(ctx, code, Math.round(x * s), Math.round(y * s), Math.round((x + 1) * s) - Math.round(x * s), this.timestop);
      }
    }
    if (this.lines && this.cell >= 8) {
      ctx.strokeStyle = getComputedStyle(document.documentElement).getPropertyValue('--grid-line') || 'rgba(0,0,0,.5)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      for (let x = 0; x <= w; x++) { const p = Math.round(x * s) + 0.5; ctx.moveTo(p, 0); ctx.lineTo(p, h * s); }
      for (let y = 0; y <= h; y++) { const p = Math.round(y * s) + 0.5; ctx.moveTo(0, p); ctx.lineTo(w * s, p); }
      ctx.stroke();
    }
    if (this.hoverAt) {
      ctx.strokeStyle = '#5b8def'; ctx.lineWidth = Math.max(2, r * 2);
      ctx.strokeRect(this.hoverAt.x * s + 1, this.hoverAt.y * s + 1, s - 2, s - 2);
    }
    if (this.mark && this.mark.until > performance.now()) {
      const t = (performance.now() / 300) % 2 < 1;
      ctx.strokeStyle = t ? '#ef6a5f' : '#ffffff'; ctx.lineWidth = Math.max(3, r * 3);
      ctx.strokeRect(this.mark.x * s - 3, this.mark.y * s - 3, s + 6, s + 6);
      requestAnimationFrame(() => this.draw());
    }
  }

  pointAt(x, y) {
    this.mark = { x, y, until: performance.now() + 4000 };
    this.draw();
  }

  rectCells() {
    if (!this.rect) return null;
    const { x0, y0, x1, y1, code, edge } = this.rect;
    const m = new Map();
    const xa = Math.min(x0, x1), xb = Math.max(x0, x1), ya = Math.min(y0, y1), yb = Math.max(y0, y1);
    for (let y = ya; y <= yb; y++) for (let x = xa; x <= xb; x++)
      if (!edge || x === xa || x === xb || y === ya || y === yb) m.set(`${x},${y}`, code);
    return m;
  }

  down(e) {
    if (this.o.readonly && this.o.readonly()) return;
    const p = this.at(e);
    if (!p) return;
    this.c.setPointerCapture(e.pointerId);
    const right = e.button === 2;
    const code = right || this.tool === 'erase' ? this.o.secondary() : this.o.primary();
    if (e.altKey || this.tool === 'pick') { this.o.pick(this.code(p.x, p.y)); return; }
    if (this.tool === 'fill') { this.fill(p.x, p.y, code); return; }
    if (this.tool === 'rect') { this.rect = { x0: p.x, y0: p.y, x1: p.x, y1: p.y, code, edge: e.shiftKey }; this.draw(); return; }
    this.pending = new Map();
    this.strokeCode = code;
    this.drawing = true;
    this.paint(p.x, p.y);
  }

  paint(x, y) {
    if (!this.drawing || !this.pending) return;
    if (this.last) {  // a line between two move events, so a fast stroke has no gaps
      const dx = x - this.last.x, dy = y - this.last.y, n = Math.max(Math.abs(dx), Math.abs(dy));
      for (let i = 1; i < n; i++) this.pending.set(`${this.last.x + Math.round(dx * i / n)},${this.last.y + Math.round(dy * i / n)}`, this.strokeCode);
    }
    this.pending.set(`${x},${y}`, this.strokeCode);
    this.last = { x, y };
    this.draw();
  }

  move(e) {
    const p = this.at(e);
    if (p && (!this.hoverAt || p.x !== this.hoverAt.x || p.y !== this.hoverAt.y)) {
      this.hoverAt = p;
      this.o.hover(p.x, p.y, this.code(p.x, p.y));
      if (this.rect) { this.rect.x1 = p.x; this.rect.y1 = p.y; this.rect.edge = e.shiftKey; }
      if (this.drawing) this.paint(p.x, p.y);
      else this.draw();
    }
  }

  up() {
    this.last = null;
    const wasDrawing = this.drawing;
    this.drawing = false;
    if (this.rect) {
      const m = this.rectCells();
      const what = this.rect.edge ? 'Rechteck-Rand' : 'Rechteck';
      this.rect = null;
      this.send(m, what);
      return;
    }
    if (wasDrawing && this.pending) {
      const m = this.pending;
      this.pending = null;
      this.send(m, this.tool === 'erase' ? 'Radierer' : 'Stift');
    }
  }

  // Only cells that change; the stroke stays drawn until the server's answer replaces it. Strokes
  // go out one after the other (api.commit queues them), each against the content the one before left.
  send(map, what) {
    const cells = [];
    for (const [k, code] of map) {
      const [x, y] = k.split(',').map(Number);
      if (this.code(x, y, map) !== code) cells.push([x, y, code]);
    }
    if (!cells.length) { this.draw(); return; }
    this.inflight.push(map);
    this.draw();
    Promise.resolve(this.o.commit(cells, what)).finally(() => {
      this.inflight = this.inflight.filter((m) => m !== map);
      this.draw();
    });
  }

  fill(x, y, code) {
    const { w, h } = this.size();
    const from = this.code(x, y);
    if (from === code) return;
    const m = new Map(), stack = [[x, y]];
    while (stack.length) {
      const [cx, cy] = stack.pop();
      const k = `${cx},${cy}`;
      if (cx < 0 || cy < 0 || cx >= w || cy >= h || m.has(k) || this.code(cx, cy) !== from) continue;
      m.set(k, code);
      stack.push([cx + 1, cy], [cx - 1, cy], [cx, cy + 1], [cx, cy - 1]);
    }
    this.send(m, 'Füllen');
  }
}
