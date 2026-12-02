// Small pieces every area uses: messages (a toast and a line in the history), the hint at the bottom of a view,
// the dialog, going to another area.

const lines = [];       // what the page reported this session: {time, text, kind}, oldest first
const MAX_LINES = 200;

// A line in the history (the pane "Verlauf"), without a toast: kind '' | 'ok' | 'bad'.
export function log(text, kind = '') {
  if (!text) return;
  lines.push({ time: new Date().toTimeString().slice(0, 8), text, kind });
  if (lines.length > MAX_LINES) lines.shift();
  renderLog();
}

function renderLog() {
  const box = document.getElementById('logLines');
  if (!box) return;
  box.replaceChildren(...lines.slice().reverse().map((l) => {
    const d = document.createElement('div');
    if (l.kind) d.className = l.kind;
    const t = document.createElement('span');
    t.className = 'time';
    t.textContent = l.time;
    d.append(t, l.text);
    return d;
  }));
}

// A message that comes and goes at the bottom of the page; it stays in the history.
export function toast(text, kind = '') {
  if (!text) return;
  log(text, kind);
  const box = document.getElementById('toasts');
  const t = document.createElement('div');
  t.className = 'toast ' + kind;
  t.textContent = text;
  box.appendChild(t);
  setTimeout(() => t.remove(), 4300);
}

// What an area tells the user (a name that does not fit, a step that cannot go): a toast.
export function status(text) { toast(text); }

// The line at the bottom of a view: what is under the mouse; empty -> the view's keys (set by app.js).
const resting = {};
export function hint(id, text) {
  const box = document.getElementById(id);
  if (box) box.textContent = text || resting[id] || '';
}
export function restingHint(id, text) {
  resting[id] = text;
  hint(id, '');
}

const dlg = () => document.getElementById('dlg');

// A question with a text field; resolves to the text, or null when cancelled.
export function ask({ title, text = '', value = '', ok = 'OK', input = true }) {
  const d = dlg();
  document.getElementById('dlgTitle').textContent = title;
  document.getElementById('dlgText').textContent = text;
  const inp = document.getElementById('dlgInput');
  inp.hidden = !input;
  inp.value = value;
  document.getElementById('dlgOk').textContent = ok;
  return new Promise((resolve) => {
    d.onclose = () => resolve(d.returnValue === 'ok' ? (input ? inp.value.trim() : true) : null);
    d.returnValue = '';
    d.showModal();
    if (input) { inp.focus(); inp.select(); }
  });
}

export async function confirmBox(title, text, ok = 'OK') {
  return (await ask({ title, text, ok, input: false })) === true;
}

export const NAME_RE = /^[A-Za-z0-9_-]{1,64}$/;

// Set by app.js: nav.goto(areaId, payload) opens an area and hands it the payload; nav.top() redraws the top bar;
// nav.reveal(pane) brings a window of the open area to the front.
export const nav = { goto: () => {}, top: () => {}, reveal: () => {} };

export function typing(e) {
  const t = e.target;
  return t && (t.tagName === 'INPUT' || t.tagName === 'SELECT' || t.tagName === 'TEXTAREA' || t.isContentEditable);
}
