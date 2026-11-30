// The palette: every code by group, a click picks it. Used by the level painter and the sprite painter.
import { S } from './api.js';
import { KIND_LABEL, KIND_ORDER, codeName, drawSwatch, el } from './colors.js';

export class Palette {
  // opts: {enemies: bool, attacks: bool, transparent: bool, skipKinds: [kind], onPick(code)}
  constructor(box, current, opts) {
    this.box = box;
    this.current = current;
    this.opts = opts;
    this.code = opts.start !== undefined ? opts.start : 40;
    this.builtFor = null;
  }

  groups() {
    const out = [];
    if (this.opts.transparent) out.push({ label: 'Durchsichtig', codes: [-1] });
    const byKind = new Map();
    for (const t of S.content.tiles.tiles) {
      if ((this.opts.skipKinds || []).includes(t.kind)) continue;
      if (!byKind.has(t.kind)) byKind.set(t.kind, []);
      byKind.get(t.kind).push(t.code);
    }
    const kinds = [...KIND_ORDER.filter((k) => byKind.has(k)), ...[...byKind.keys()].filter((k) => !KIND_ORDER.includes(k))];
    for (const k of kinds) out.push({ label: KIND_LABEL[k] || k, codes: byKind.get(k) });
    if (this.opts.enemies) {
      const list = Object.values(S.content.enemies).sort((a, b) => b.code - a.code);
      out.push({ label: 'Gegner (Startfeld)', codes: list.map((e) => e.code) });
    }
    if (this.opts.attacks) out.push({ label: 'Angriffe', codes: S.content.attacks.attacks.map((a) => a.code) });
    return out;
  }

  render() {
    if (this.builtFor !== S.content) {
      this.builtFor = S.content;
      this.box.replaceChildren();
      for (const g of this.groups()) {
        const sw = el('div', { class: 'swatches' });
        for (const code of g.codes) {
          const c = el('canvas');
          drawSwatch(c, code);
          sw.append(el('button', {
            class: 'swatch', 'data-code': code, title: `${codeName(code)} (${code})`,
            onclick: () => this.pick(code),
          }, c));
        }
        this.box.append(el('div', { class: 'pgroup' }, el('span', { text: g.label }), sw));
      }
    }
    for (const b of this.box.querySelectorAll('.swatch')) b.classList.toggle('on', Number(b.dataset.code) === this.code);
    const c = el('canvas');
    drawSwatch(c, this.code, 30);
    this.current.replaceChildren(c, el('div', { class: 'meta' }, el('b', { text: codeName(this.code) }), el('span', { text: `Code ${this.code}` })));
  }

  pick(code) {
    this.code = code;
    this.render();
    if (this.opts.onPick) this.opts.onPick(code);
  }
}
