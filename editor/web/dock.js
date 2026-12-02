// The windows of an area, docked as in Rigwerk (its web/dock.js, rebuilt as a module): every pane is a tab of a
// group; the groups sit in a tree of rows and columns with sashes between them, or float above in windows of
// their own. Dragging a tab shows the dock cross over the group under the pointer (middle: a tab of that group;
// left, right, top, bottom: a group beside it) and four targets at the dock's edges; over a tab strip it goes in
// at that place; let go anywhere else and it floats. A floating window moves by the empty part of its tab strip
// and sizes by its edges and corners. A tab's x closes it; reveal opens it again where it was, else at its home.
// The area's main view (its `center`) never closes and never floats. Every area has a dock of its own; the page
// keeps each one's layout per machine (app.js: /api/ui/layout) and hands it in at init.

const VERSION = 1;
const MIN_W = 140, MIN_H = 80;                  // a docked area keeps at least this (px) when a sash is dragged
const FLOAT_MIN_W = 240, FLOAT_MIN_H = 150;
const T = 34, GAP = 5, EDGE_IN = 26;            // the cross: target size and gap; the edge targets' distance in
const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

// dockEl: the element the dock fills; paneEls: the pane elements (data-pane, data-title, data-icon, data-fixed);
// opts: {center, home: {id: 'left'|'right'|'bottom'}, homeSize, defaults(g) -> root node (g(tabs) makes a group),
//        save(layout), toast(text, bad)}
export function createDock(dockEl, paneEls, opts) {
  const D = { layout: null };
  const HOME_SIZE = Object.assign({ left: 0.22, right: 0.27, bottom: 0.24 }, opts.homeSize || {});
  const homeOf = (id) => (opts.home && opts.home[id]) || 'left';
  const panes = {};
  const cache = new Map();
  const listeners = [];
  let rootEl = null, holder = null, overlay = null, gid = 0, saveT = null;
  const isGroup = (n) => !!n && typeof n.group === 'string';

  // ---- the model ----------------------------------------------------------------------------------------------
  function newGroup(tabs) { return { group: 'g' + (++gid), tabs: tabs.slice(), active: tabs[0] }; }
  function walk(n, fn, parent) {
    if (!n) return;
    fn(n, parent);
    if (!isGroup(n)) n.children.forEach((c) => walk(c, fn, n));
  }
  function groupsAll() {
    const out = [];
    walk(D.layout.root, (n) => { if (isGroup(n)) out.push(n); });
    D.layout.floats.forEach((f) => out.push(f.group));
    return out;
  }
  const groupOf = (id) => groupsAll().find((g) => g.tabs.includes(id)) || null;
  const byId = (g) => groupsAll().find((x) => x.group === g) || null;
  const floatOf = (g) => D.layout.floats.find((f) => f.group === g) || null;
  function parentOf(node) {
    let p = null;
    walk(D.layout.root, (n, par) => { if (n === node) p = par; });
    return p;
  }

  function defaults() {
    gid = 0;
    return { version: VERSION, floats: [], closed: {}, root: opts.defaults(newGroup) };
  }

  // a saved layout as far as it holds: unknown panes leave, a pane in two places stays in the first; null when its
  // shape is broken or the center is not docked (then the start layout)
  function sane(lo) {
    if (!lo || typeof lo !== 'object' || lo.version !== VERSION || !lo.root || typeof lo.root !== 'object') return null;
    const seen = new Set();
    let ok = true;
    const node = (n) => {
      if (!n || typeof n !== 'object') { ok = false; return null; }
      if (typeof n.group === 'string') {
        const tabs = (Array.isArray(n.tabs) ? n.tabs : []).filter((t) => typeof t === 'string' && panes[t] && !seen.has(t));
        tabs.forEach((t) => seen.add(t));
        const m = /^g(\d+)$/.exec(n.group);
        if (m) gid = Math.max(gid, +m[1]);
        return { group: n.group, tabs, active: tabs.includes(n.active) ? n.active : tabs[0] };
      }
      if ((n.split !== 'row' && n.split !== 'col') || !Array.isArray(n.children) || !n.children.length) { ok = false; return null; }
      const sizes = n.children.map((c, i) => {
        const s = Array.isArray(n.sizes) ? +n.sizes[i] : NaN;
        return s > 0 && isFinite(s) ? s : 1;
      });
      return { split: n.split, sizes, children: n.children.map(node) };
    };
    const out = { version: VERSION, root: node(lo.root), floats: [], closed: {} };
    const docked = seen.has(opts.center);
    (Array.isArray(lo.floats) ? lo.floats : []).forEach((f) => {
      if (!f || typeof f !== 'object' || !isFinite(+f.x) || !isFinite(+f.y) || !(+f.w > 0) || !(+f.h > 0)) return;
      const g = node(f.group);
      if (isGroup(g)) out.floats.push({ x: +f.x, y: +f.y, w: +f.w, h: +f.h, group: g });
    });
    const closed = lo.closed && typeof lo.closed === 'object' ? lo.closed : {};
    Object.keys(closed).forEach((id) => {
      const c = closed[id];
      if (panes[id] && !seen.has(id) && c && typeof c.group === 'string') out.closed[id] = { group: c.group, index: +c.index || 0 };
    });
    return ok && docked ? out : null;
  }

  // empty groups leave, a split of one child is that child, a row in a row joins it; the sizes add up to 1
  function normalize() {
    const L = D.layout;
    const fix = (n) => {
      if (isGroup(n)) {
        n.tabs = n.tabs.filter((t) => panes[t]);
        if (!n.tabs.includes(n.active)) n.active = n.tabs[0];
        return n.tabs.length ? n : null;
      }
      const kids = [], sizes = [];
      n.children.forEach((c, i) => {
        const k = fix(c);
        if (!k) return;
        const s = n.sizes[i] > 0 ? n.sizes[i] : 1 / n.children.length;
        if (!isGroup(k) && k.split === n.split) k.children.forEach((cc, j) => { kids.push(cc); sizes.push(s * k.sizes[j]); });
        else { kids.push(k); sizes.push(s); }
      });
      if (!kids.length) return null;
      if (kids.length === 1) return kids[0];
      const sum = sizes.reduce((a, b) => a + b, 0);
      n.children = kids;
      n.sizes = sizes.map((s) => s / sum);
      return n;
    };
    L.root = fix(L.root) || newGroup([opts.center]);
    L.floats = L.floats.filter((f) => fix(f.group));
  }

  // a pane out of its group (the group may be left empty: normalize removes it) -> where it was
  function detach(id) {
    const g = groupOf(id);
    if (!g) return null;
    const at = g.tabs.indexOf(id);
    g.tabs.splice(at, 1);
    if (g.active === id) g.active = g.tabs[Math.min(at, g.tabs.length - 1)];
    return { group: g.group, index: at };
  }

  // node beside the docked target (side: left, right, top, bottom), frac of the target's room
  function beside(target, node, side, frac) {
    const dir = side === 'left' || side === 'right' ? 'row' : 'col', first = side === 'left' || side === 'top';
    const par = parentOf(target);
    if (par && par.split === dir) {
      const i = par.children.indexOf(target), s = par.sizes[i];
      par.children.splice(first ? i : i + 1, 0, node);
      par.sizes.splice(i, 1, ...(first ? [s * frac, s * (1 - frac)] : [s * (1 - frac), s * frac]));
      return;
    }
    const sp = { split: dir, sizes: first ? [frac, 1 - frac] : [1 - frac, frac], children: first ? [node, target] : [target, node] };
    if (!par) D.layout.root = sp;
    else par.children[par.children.indexOf(target)] = sp;
  }

  // node along a whole edge of the dock, frac of its room
  function atEdge(node, side, frac) {
    const dir = side === 'left' || side === 'right' ? 'row' : 'col', first = side === 'left' || side === 'top';
    const r = D.layout.root;
    if (!isGroup(r) && r.split === dir) {
      r.sizes = r.sizes.map((s) => s * (1 - frac));
      if (first) { r.children.unshift(node); r.sizes.unshift(frac); } else { r.children.push(node); r.sizes.push(frac); }
      return;
    }
    D.layout.root = { split: dir, sizes: first ? [frac, 1 - frac] : [1 - frac, frac], children: first ? [node, r] : [r, node] };
  }

  // where a pane goes when it opens and its old group is gone: beside a pane of the same home, else a new group there
  function home(id) {
    const h = homeOf(id);
    const mate = groupsAll().find((x) => !floatOf(x) && x.tabs.some((t) => t !== id && homeOf(t) === h && t !== opts.center));
    if (mate) { mate.tabs.push(id); return mate; }
    const ng = newGroup([id]);
    if (h === 'bottom') beside(groupOf(opts.center), ng, 'bottom', HOME_SIZE.bottom);
    else atEdge(ng, h === 'right' ? 'right' : 'left', HOME_SIZE[h] || HOME_SIZE.left);
    return ng;
  }

  function clampF(r) {
    const W = dockEl.clientWidth || 800, H = dockEl.clientHeight || 600;
    const w = Math.max(FLOAT_MIN_W, Math.min(r.w, W)), h = Math.max(FLOAT_MIN_H, Math.min(r.h, H));
    return { x: Math.round(Math.max(0, Math.min(r.x, W - Math.min(w, 120)))), y: Math.round(Math.max(0, Math.min(r.y, H - 32))),
      w: Math.round(w), h: Math.round(h) };
  }

  // a tab let go: t = {kind: 'tab', group, index} | {kind: 'side', group, side} | {kind: 'edge', side} | {kind: 'float', x, y, w, h}
  function drop(id, t) {
    const src = groupOf(id);
    if (!src || !t) return;
    const srcFloat = floatOf(src);
    if (t.kind === 'float') {
      if (panes[id].fixed) { opts.toast(`${panes[id].title} bleibt angedockt – auf ein Ziel des Kreuzes ziehen`); return; }
      if (srcFloat && src.tabs.length === 1) {          // the window's only tab: the window moves
        Object.assign(srcFloat, clampF({ x: t.x, y: t.y, w: srcFloat.w, h: srcFloat.h }));
        toFront(srcFloat);
        render();
        save();
        return;
      }
      detach(id);
      D.layout.floats.push(Object.assign({ group: newGroup([id]) }, clampF(t)));
    } else if (t.kind === 'tab') {
      const g = byId(t.group);
      if (!g) return;
      let at = t.index;
      if (g === src && g.tabs.indexOf(id) < at) at -= 1;
      detach(id);
      g.tabs.splice(Math.max(0, Math.min(at, g.tabs.length)), 0, id);
      g.active = id;
    } else if (t.kind === 'side') {
      const g = byId(t.group);
      if (!g || (g === src && src.tabs.length === 1)) return;         // beside itself alone: nothing changes
      detach(id);
      beside(g, newGroup([id]), t.side, 0.5);
    } else if (t.kind === 'edge') {
      if (src === D.layout.root && src.tabs.length === 1) return;
      detach(id);
      atEdge(newGroup([id]), t.side, t.side === 'left' || t.side === 'right' ? HOME_SIZE.left : HOME_SIZE.bottom);
    }
    normalize();
    render();
    save();
  }

  function toFront(f) {
    const L = D.layout.floats, i = L.indexOf(f);
    if (i < 0 || i === L.length - 1) return false;
    L.splice(i, 1);
    L.push(f);
    dockEl.querySelectorAll(':scope > .dk-float').forEach((w) => { w.style.zIndex = String(30 + L.indexOf(w.dk)); });
    return true;
  }

  // ---- drawing ------------------------------------------------------------------------------------------------
  function render() {
    const scroll = {};
    Object.keys(panes).forEach((id) => { scroll[id] = panes[id].el.scrollTop; });
    const used = new Set();
    rootEl.replaceChildren(build(D.layout.root, used));
    dockEl.querySelectorAll(':scope > .dk-float').forEach((w) => w.remove());
    D.layout.floats.forEach((f, i) => dockEl.insertBefore(floatEl(f, i, used), overlay));
    [...cache.keys()].forEach((k) => { if (!used.has(k)) cache.delete(k); });
    Object.keys(panes).forEach((id) => {
      const p = panes[id];
      if (!groupOf(id) && dockEl.contains(p.el)) { p.el.classList.remove('on'); holder.appendChild(p.el); }
    });
    Object.keys(scroll).forEach((id) => { if (scroll[id]) panes[id].el.scrollTop = scroll[id]; });
    changed();
  }

  function build(n, used) {
    if (isGroup(n)) return groupEl(n, used);
    const el = document.createElement('div');
    el.className = 'dk-split dk-' + n.split;
    n.children.forEach((c, i) => {
      if (i) {
        const s = document.createElement('div');
        s.className = 'dk-sash';
        s.title = 'Ziehen: die Flächen größer oder kleiner';
        s.dk = { split: n, i };
        el.appendChild(s);
      }
      const cell = document.createElement('div');
      cell.className = 'dk-cell';
      cell.style.flex = n.sizes[i] + ' 1 0px';
      cell.appendChild(build(c, used));
      el.appendChild(cell);
    });
    return el;
  }

  function tabHtml(id, on) {
    const p = panes[id];
    return '<div class="dk-tab' + (on ? ' on' : '') + '" data-pane="' + id + '" title="' + esc(p.title) +
      ' – den Reiter ziehen: woanders andocken oder frei schweben lassen">' +
      (p.icon ? '<svg class="ic sm"><use href="#' + p.icon + '"/></svg>' : '') + '<span>' + esc(p.title) + '</span>' +
      (p.fixed ? '' : '<button class="dk-x" title="Schließen – sein Knopf links öffnet es hier wieder"><svg class="ic sm"><use href="#i-close"/></svg></button>') + '</div>';
  }

  function groupEl(g, used) {
    used.add(g.group);
    let c = cache.get(g.group);
    if (!c) {
      const el = document.createElement('div');
      el.className = 'dk-group';
      el.innerHTML = '<div class="dk-tabs"></div><div class="dk-body"></div>';
      c = { el, tabs: el.firstChild, body: el.lastChild };
      cache.set(g.group, c);
    }
    c.el.dataset.group = g.group;
    c.tabs.innerHTML = g.tabs.map((id) => tabHtml(id, id === g.active)).join('') +
      '<span class="dk-fill"' + (floatOf(g) ? ' title="Ziehen: das Fenster verschieben"' : '') + '></span>';
    g.tabs.forEach((id) => {
      const p = panes[id];
      if (p.el.parentNode !== c.body) c.body.appendChild(p.el);
      p.el.classList.toggle('on', id === g.active);
    });
    return c.el;
  }

  function putFloat(w, f, i) {
    w.style.left = f.x + 'px';
    w.style.top = f.y + 'px';
    w.style.width = f.w + 'px';
    w.style.height = f.h + 'px';
    w.style.zIndex = String(30 + i);
  }

  function floatEl(f, i, used) {
    const w = document.createElement('div');
    w.className = 'dk-float';
    w.dk = f;
    putFloat(w, f, i);
    w.appendChild(groupEl(f.group, used));
    ['n', 's', 'e', 'w', 'ne', 'nw', 'se', 'sw'].forEach((d) => {
      const h = document.createElement('div');
      h.className = 'dk-rs ' + d;
      h.dataset.rs = d;
      w.appendChild(h);
    });
    return w;
  }

  function setActive(g, id) {
    if (g.active === id) return;
    g.active = id;
    const c = cache.get(g.group);
    if (c) c.tabs.querySelectorAll('.dk-tab').forEach((t) => t.classList.toggle('on', t.dataset.pane === id));
    g.tabs.forEach((t) => panes[t].el.classList.toggle('on', t === id));
    save();
    changed();
  }

  function changed() { listeners.forEach((fn) => { try { fn(); } catch (e) { console.error(e); } }); }

  function save() {
    clearTimeout(saveT);
    saveT = setTimeout(() => opts.save(D.layout), 500);
  }

  // ---- dragging -----------------------------------------------------------------------------------------------
  function rectIn(el) {
    const R = dockEl.getBoundingClientRect(), r = el.getBoundingClientRect();
    return { x: r.left - R.left, y: r.top - R.top, w: r.width, h: r.height };
  }

  // the targets while a tab is dragged: the dock's four edges always, the cross of the group under the pointer
  // (in a floating window only its middle), the place in a tab strip under the pointer -> {list, hot, px, py}
  function targets(e) {
    const R = dockEl.getBoundingClientRect();
    const px = e.clientX - R.left, py = e.clientY - R.top, W = R.width, H = R.height;
    const fl = HOME_SIZE.left, fb = HOME_SIZE.bottom;
    const list = [
      { kind: 'edge', side: 'left', cx: EDGE_IN, cy: H / 2, area: { x: 0, y: 0, w: W * fl, h: H } },
      { kind: 'edge', side: 'right', cx: W - EDGE_IN, cy: H / 2, area: { x: W * (1 - fl), y: 0, w: W * fl, h: H } },
      { kind: 'edge', side: 'top', cx: W / 2, cy: EDGE_IN, area: { x: 0, y: 0, w: W, h: H * fb } },
      { kind: 'edge', side: 'bottom', cx: W / 2, cy: H - EDGE_IN, area: { x: 0, y: H * (1 - fb), w: W, h: H * fb } }];
    const under = document.elementFromPoint(e.clientX, e.clientY);
    const gel0 = under && under.closest ? under.closest('.dk-group') : null;
    const gel = gel0 && dockEl.contains(gel0) ? gel0 : null;
    let strip = null;
    if (gel) {
      const g = byId(gel.dataset.group);
      if (g) {
        const r = rectIn(gel), cx = r.x + r.w / 2, cy = r.y + r.h / 2, d = T + GAP;
        list.push({ kind: 'tab', group: g.group, index: g.tabs.length, cx, cy, area: r });
        if (!floatOf(g)) {
          list.push({ kind: 'side', group: g.group, side: 'left', cx: cx - d, cy, area: { x: r.x, y: r.y, w: r.w / 2, h: r.h } });
          list.push({ kind: 'side', group: g.group, side: 'right', cx: cx + d, cy, area: { x: r.x + r.w / 2, y: r.y, w: r.w / 2, h: r.h } });
          list.push({ kind: 'side', group: g.group, side: 'top', cx, cy: cy - d, area: { x: r.x, y: r.y, w: r.w, h: r.h / 2 } });
          list.push({ kind: 'side', group: g.group, side: 'bottom', cx, cy: cy + d, area: { x: r.x, y: r.y + r.h / 2, w: r.w, h: r.h / 2 } });
        }
        const tabsEl = gel.querySelector('.dk-tabs');
        if (under.closest('.dk-tabs') === tabsEl) {
          const tabs = [...tabsEl.querySelectorAll('.dk-tab')];
          let index = tabs.length;
          for (let k = 0; k < tabs.length; k++) {
            const b = tabs[k].getBoundingClientRect();
            if (e.clientX < b.left + b.width / 2) { index = k; break; }
          }
          const tr = rectIn(tabsEl);
          strip = { kind: 'tab', group: g.group, index, area: { x: r.x, y: r.y, w: r.w, h: tr.h } };
        }
      }
    }
    const hot = strip || list.find((t) => Math.abs(px - t.cx) <= T / 2 && Math.abs(py - t.cy) <= T / 2) || null;
    return { list, hot, px, py };
  }

  function drawTargets(tg) {
    const a = tg.hot && tg.hot.area;
    overlay.innerHTML = (a ? '<div class="dk-pv" style="left:' + a.x + 'px;top:' + a.y + 'px;width:' + a.w + 'px;height:' + a.h + 'px"></div>' : '') +
      tg.list.map((t) => '<div class="dk-t' + (t === tg.hot ? ' hot' : '') + (t.kind === 'edge' ? ' edge' : '') + '" style="left:' +
        (t.cx - T / 2) + 'px;top:' + (t.cy - T / 2) + 'px"><i class="' + (t.kind === 'tab' ? 'mid' : t.side) + '"></i></div>').join('');
  }

  function startTabDrag(e, tab) {
    const id = tab.dataset.pane, gel = tab.closest('.dk-group');
    const x0 = e.clientX, y0 = e.clientY;
    let drag = false, ghost = null, tg = null, cancelled = false;
    const end = () => {
      window.removeEventListener('pointermove', move);
      window.removeEventListener('pointerup', up);
      window.removeEventListener('keydown', key, true);
      if (ghost) ghost.remove();
      overlay.hidden = true;
      overlay.innerHTML = '';
      document.body.classList.remove('dk-dragging');
    };
    const move = (ev) => {
      if (!drag) {
        if (Math.hypot(ev.clientX - x0, ev.clientY - y0) < 6) return;
        drag = true;
        ghost = document.createElement('div');
        ghost.className = 'dk-ghost';
        ghost.textContent = panes[id].title;
        document.body.appendChild(ghost);
        document.body.classList.add('dk-dragging');
        overlay.hidden = false;
      }
      ghost.style.left = (ev.clientX + 16) + 'px';
      ghost.style.top = (ev.clientY + 26) + 'px';
      tg = targets(ev);
      drawTargets(tg);
    };
    const up = () => {
      end();
      if (!drag || cancelled || !tg) return;
      let t = tg.hot;
      if (!t) {                                  // nowhere: it floats where it was let go, about as large as its group was
        const r = rectIn(gel), W = dockEl.clientWidth, H = dockEl.clientHeight;
        t = { kind: 'float', x: tg.px - 40, y: tg.py - 14, w: Math.min(Math.max(r.w, FLOAT_MIN_W + 120), W * 0.6),
          h: Math.min(Math.max(r.h, FLOAT_MIN_H + 150), H * 0.7) };
      }
      drop(id, t);
    };
    const key = (ev) => { if (ev.key === 'Escape') { cancelled = true; ev.preventDefault(); ev.stopPropagation(); end(); } };
    window.addEventListener('pointermove', move);
    window.addEventListener('pointerup', up);
    window.addEventListener('keydown', key, true);
  }

  function sashDrag(e, sash) {
    const sp = sash.dk.split, i = sash.dk.i, row = sp.split === 'row';
    const box = sash.parentNode, a = sash.previousElementSibling, b = sash.nextElementSibling;
    const total = (row ? box.clientWidth : box.clientHeight) - box.querySelectorAll(':scope > .dk-sash').length * sash[row ? 'offsetWidth' : 'offsetHeight'];
    const s0 = sp.sizes[i - 1], s1 = sp.sizes[i], p0 = row ? e.clientX : e.clientY;
    const min = Math.min((row ? MIN_W : MIN_H) / Math.max(total, 1), (s0 + s1) / 2);
    sash.setPointerCapture(e.pointerId);
    sash.classList.add('drag');
    document.body.classList.add(row ? 'dk-cols' : 'dk-rows');
    const move = (ev) => {
      const x = Math.max(min, Math.min(s0 + s1 - min, s0 + ((row ? ev.clientX : ev.clientY) - p0) / Math.max(total, 1)));
      sp.sizes[i - 1] = x;
      sp.sizes[i] = s0 + s1 - x;
      a.style.flex = x + ' 1 0px';
      b.style.flex = (s0 + s1 - x) + ' 1 0px';
    };
    const up = () => {
      sash.removeEventListener('pointermove', move);
      sash.removeEventListener('pointerup', up);
      sash.classList.remove('drag');
      document.body.classList.remove('dk-cols', 'dk-rows');
      save();
    };
    sash.addEventListener('pointermove', move);
    sash.addEventListener('pointerup', up);
  }

  // a floating window moved (by its tab strip) or sized (by an edge or a corner: n, s, e, w, ne, nw, se, sw)
  function floatDrag(e, w, how) {
    const f = w.dk, x0 = e.clientX, y0 = e.clientY, r0 = { x: f.x, y: f.y, w: f.w, h: f.h };
    const grip = e.target;
    grip.setPointerCapture(e.pointerId);
    document.body.classList.add('dk-dragging');
    const move = (ev) => {
      const dx = ev.clientX - x0, dy = ev.clientY - y0, r = Object.assign({}, r0);
      if (how === 'move') { r.x += dx; r.y += dy; } else {
        if (how.indexOf('e') >= 0) r.w = r0.w + dx;
        if (how.indexOf('s') >= 0) r.h = r0.h + dy;
        if (how.indexOf('w') >= 0) { r.w = r0.w - dx; r.x = r0.x + dx; }
        if (how.indexOf('n') >= 0) { r.h = r0.h - dy; r.y = r0.y + dy; }
        if (r.w < FLOAT_MIN_W) { if (how.indexOf('w') >= 0) r.x -= FLOAT_MIN_W - r.w; r.w = FLOAT_MIN_W; }
        if (r.h < FLOAT_MIN_H) { if (how.indexOf('n') >= 0) r.y -= FLOAT_MIN_H - r.h; r.h = FLOAT_MIN_H; }
      }
      Object.assign(f, clampF(r));
      putFloat(w, f, D.layout.floats.indexOf(f));
    };
    const up = () => {
      grip.removeEventListener('pointermove', move);
      grip.removeEventListener('pointerup', up);
      document.body.classList.remove('dk-dragging');
      save();
    };
    grip.addEventListener('pointermove', move);
    grip.addEventListener('pointerup', up);
  }

  function myFloat(el) {
    const fw = el.closest('.dk-float');
    return fw && fw.parentNode === dockEl ? fw : null;
  }

  function bind() {
    dockEl.addEventListener('pointerdown', (e) => {
      if (e.button !== 0) return;
      const fw = myFloat(e.target);
      if (fw && toFront(fw.dk)) save();
      if (e.target.closest('.dk-x')) return;                        // its click closes the tab
      const sash = e.target.closest('.dk-sash');
      if (sash) { e.preventDefault(); sashDrag(e, sash); return; }
      const rs = e.target.closest('.dk-rs');
      if (rs && fw) { e.preventDefault(); floatDrag(e, fw, rs.dataset.rs); return; }
      const tab = e.target.closest('.dk-tab');
      if (tab) {
        e.preventDefault();
        const g = byId(tab.closest('.dk-group').dataset.group);
        if (g) setActive(g, tab.dataset.pane);
        startTabDrag(e, tab);
        return;
      }
      if (e.target.closest('.dk-tabs')) e.preventDefault();                 // no text selection from a drag on a strip
      if (fw && e.target.closest('.dk-fill')) floatDrag(e, fw, 'move');
    });
    dockEl.addEventListener('click', (e) => {
      const x = e.target.closest('.dk-x');
      if (x) D.close(x.closest('.dk-tab').dataset.pane);
    });
    // something dragged (a level toward a campaign, a step toward the moves) rests on a tab: that tab comes to the front
    let hoverTab = null, hoverT = null;
    const unhover = () => { clearTimeout(hoverT); hoverTab = null; };
    dockEl.addEventListener('dragover', (e) => {
      const tab = e.target.closest('.dk-tab');
      if (tab === hoverTab) return;
      unhover();
      if (!tab) return;
      hoverTab = tab;
      hoverT = setTimeout(() => {
        const g = byId(tab.closest('.dk-group').dataset.group);
        if (g) setActive(g, tab.dataset.pane);
      }, 450);
    });
    dockEl.addEventListener('drop', unhover);
    document.addEventListener('dragend', unhover);
    dockEl.addEventListener('wheel', (e) => {             // a long tab strip scrolls sideways with the wheel
      const s = e.target.closest('.dk-tabs');
      if (s && s.scrollWidth > s.clientWidth) { s.scrollLeft += e.deltaY; e.preventDefault(); }
    }, { passive: false });
    new ResizeObserver(() => {                             // the page got smaller: the floating windows stay in it
      dockEl.querySelectorAll(':scope > .dk-float').forEach((w) => {
        Object.assign(w.dk, clampF(w.dk));
        putFloat(w, w.dk, D.layout.floats.indexOf(w.dk));
      });
    }).observe(dockEl);
  }

  // ---- what the page calls ----------------------------------------------------------------------------------------
  D.init = function (saved) {
    paneEls.forEach((el) => {
      panes[el.dataset.pane] = { el, title: el.dataset.title, icon: el.dataset.icon || '', fixed: el.dataset.fixed === '1' };
      el.classList.add('pane');
    });
    holder = document.createElement('div');
    holder.hidden = true;
    rootEl = document.createElement('div');
    rootEl.className = 'dk-root';
    overlay = document.createElement('div');
    overlay.className = 'dk-over';
    overlay.hidden = true;
    dockEl.append(rootEl, overlay, holder);
    D.layout = sane(saved) || defaults();
    normalize();
    render();
    bind();
  };

  // shown again (another area's dock may have borrowed a shared pane meanwhile): every pane back in its place
  D.refresh = function () { if (D.layout) render(); };

  D.reveal = function (id) {
    if (!panes[id] || !D.layout) return;
    const g = groupOf(id);
    if (g) {
      if (!dockEl.contains(panes[id].el)) render();
      setActive(g, id);
      const f = floatOf(g);
      if (f && toFront(f)) save();
      return;
    }
    const c = D.layout.closed[id], back = c && byId(c.group);
    if (back) { back.tabs.splice(Math.min(c.index, back.tabs.length), 0, id); back.active = id; } else home(id).active = id;
    delete D.layout.closed[id];
    normalize();
    render();
    save();
  };

  D.close = function (id) {
    if (!panes[id] || panes[id].fixed || !D.layout) return;
    const at = detach(id);
    if (!at) return;
    D.layout.closed[id] = at;
    normalize();
    render();
    save();
  };

  D.isOpen = (id) => !!(D.layout && groupOf(id));
  D.isShown = (id) => { const g = D.layout && groupOf(id); return !!g && g.active === id; };
  D.has = (id) => !!panes[id];
  D.isFixed = (id) => !!(panes[id] && panes[id].fixed);
  D.reset = function () {
    D.layout = defaults();
    normalize();
    render();
    save();
  };
  D.onChange = (fn) => listeners.push(fn);
  return D;
}
