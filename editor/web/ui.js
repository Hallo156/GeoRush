// Small pieces every area uses: the status line, the dialog, going to another area.

export function status(text) { document.getElementById('statusText').textContent = text; }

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

// Set by app.js: nav.goto(areaId, payload) opens an area and hands it the payload; nav.top() redraws the top bar.
export const nav = { goto: () => {}, top: () => {} };

export function typing(e) {
  const t = e.target;
  return t && (t.tagName === 'INPUT' || t.tagName === 'SELECT' || t.tagName === 'TEXTAREA' || t.isContentEditable);
}
