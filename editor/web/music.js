// Area 6, Musik: the tracks in data/music, which one the menu plays, which ones a level picks from
// at random, and the levels with a track of their own.
import { S, commit, deep } from './api.js';
import { el } from './colors.js';

const $ = (id) => document.getElementById(id);

export const id = 'music';
export const title = 'Musik';
export const owns = (file) => false;  // music findings name the file that refers to the track

const mmss = (s) => `${Math.floor(s / 60)}:${String(Math.round(s % 60)).padStart(2, '0')}`;

export function summary() {
  const pool = S.content.campaign.music.levels.length;
  return `${S.music.length} Stücke · ${pool} im Zufallspool`;
}

function editCampaign(change, reason) {
  const doc = deep(S.content.campaign);
  change(doc.music);
  return commit([{ op: 'put', kind: 'campaign', doc }], reason);
}

export function mount() {
  $('muMenu').addEventListener('change', (e) => editCampaign((m) => { m.menu = e.target.value; }, `Menü spielt ${e.target.value}`));
}

export function render() {
  const m = S.content.campaign.music;
  $('muMenu').replaceChildren(...S.music.map((t) => el('option', { value: t.file, text: t.file, selected: t.file === m.menu })));
  const fixed = {};
  for (const lv of Object.values(S.content.levels)) if (lv.music) (fixed[lv.music] = fixed[lv.music] || []).push(lv.name);
  const tb = $('muTable');
  tb.replaceChildren(el('tr', {}, ...['', 'Stück', 'Länge', 'Format', 'Menü', 'Zufallspool', 'Fest in'].map((h) => el('th', { text: h }))));
  for (const t of S.music) {
    const inPool = m.levels.includes(t.file);
    tb.append(el('tr', {},
      el('td', {}, el('button', { class: 'play', title: 'Anhören', onclick: () => listen(t.file) }, '▶')),
      el('td', {}, el('b', { text: t.file })),
      el('td', { text: t.seconds ? mmss(t.seconds) : '?' }),
      el('td', { class: 'mute', text: t.rate ? `${t.rate / 1000} kHz · ${t.channels === 2 ? 'Stereo' : t.channels + ' Kanal'}` : 'kein lesbares WAV' }),
      el('td', {}, el('input', { type: 'radio', name: 'muMenuRadio', checked: t.file === m.menu, onchange: () => editCampaign((mm) => { mm.menu = t.file; }, `Menü spielt ${t.file}`) })),
      el('td', {}, el('input', { type: 'checkbox', checked: inPool, onchange: (e) => editCampaign((mm) => {
        mm.levels = e.target.checked ? [...mm.levels, t.file] : mm.levels.filter((x) => x !== t.file);
      }, e.target.checked ? `${t.file} in den Zufallspool` : `${t.file} aus dem Zufallspool`) })),
      el('td', { class: 'mute', text: (fixed[t.file] || []).join(', ') || '–' })));
  }
  const known = new Set(S.music.map((t) => t.file));
  for (const f of m.levels.filter((x) => !known.has(x))) tb.append(el('tr', {}, el('td'), el('td', {}, el('b', { text: f })), el('td', { colspan: 5, class: 'mute', text: 'fehlt in data/music – die Prüfung meldet es' })));
  const box = $('muLevels');
  box.replaceChildren(...Object.keys(S.content.levels).sort().map((n) => {
    const lv = S.content.levels[n];
    return el('label', {}, el('span', { text: n }), el('select', {
      onchange: (e) => {
        const doc = deep(lv);
        if (e.target.value) doc.music = e.target.value; else delete doc.music;
        commit([{ op: 'put', kind: 'level', name: n, doc }], e.target.value ? `${n} spielt ${e.target.value}` : `${n} spielt Musik aus dem Pool`);
      },
    }, el('option', { value: '', text: 'Zufall', selected: !lv.music }), ...S.music.map((t) => el('option', { value: t.file, text: t.file, selected: lv.music === t.file }))));
  }));
}

function listen(file) {
  const a = $('muAudio');
  a.src = `/api/music/${encodeURIComponent(file)}`;
  a.play();
}
