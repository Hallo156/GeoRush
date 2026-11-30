// The page's one way to the server: the content as the server last sent it, and every change as a
// batch of ops against the hash the page saw. A 409 means the files changed elsewhere: the page
// reloads instead of overwriting them.

export const S = {
  hash: null,
  content: null,      // {levels: {name: doc}, enemies: {name: doc}, attacks, tiles, campaign, screens}
  music: [],
  history: { undo: null, redo: null, steps: [] },
  check: null,        // what GeoRush.exe --check-data found, or {available: false, text}
  busy: false,
};

const subs = new Set();
export function onChange(fn) { subs.add(fn); }
function emit(what) { for (const fn of subs) fn(what); }

export function toast(text, kind = '') {
  const box = document.getElementById('toasts');
  const t = document.createElement('div');
  t.className = 'toast ' + kind;
  t.textContent = text;
  box.appendChild(t);
  setTimeout(() => t.remove(), 4300);
}

async function call(method, url, body) {
  const opt = { method, headers: {} };
  if (body !== undefined) {
    opt.headers['Content-Type'] = 'application/json';
    opt.body = JSON.stringify(body);
  }
  const r = await fetch(url, opt);
  let data = null;
  try { data = await r.json(); } catch (e) { data = { error: 'keine Antwort' }; }
  return { status: r.status, data };
}

export async function load() {
  const { status, data } = await call('GET', '/api/state');
  if (status !== 200) { toast('Der Server antwortet nicht: ' + (data.error || status), 'bad'); return; }
  S.hash = data.hash;
  S.content = data.content;
  S.music = data.music;
  S.history = data.history;
  emit('state');
  runCheck();
}

let checkTimer = 0;
export function runCheck() {
  clearTimeout(checkTimer);
  checkTimer = setTimeout(async () => {
    const { data } = await call('GET', '/api/check');
    S.check = data;
    emit('check');
  }, 150);
}

async function afterWrite(res, okText) {
  if (res.status === 200) {
    if (okText && res.data.changed && res.data.changed.length) document.getElementById('statusText').textContent = okText;
    await load();
    return true;
  }
  if (res.status === 409) toast('Die Dateien wurden außerhalb des Editors geändert – neu geladen. ' + (res.data.error || ''), 'bad');
  else toast(res.data.error || ('Fehler ' + res.status), 'bad');
  await load();
  return false;
}

// One named step: the ops land together or not at all. Steps queue up, so a second stroke sent
// before the first is answered goes out against the content the first one left.
let queue = Promise.resolve();
export function commit(ops, reason) {
  if (!ops.length) return Promise.resolve(true);
  const run = queue.then(async () => {
    S.busy = true;
    try {
      const res = await call('POST', '/api/ops', { base_hash: S.hash, reason, ops });
      return await afterWrite(res, '✓ ' + reason);
    } finally { S.busy = false; }
  });
  queue = run.catch(() => false);
  return run;
}

// Undo and redo wait in the same queue, so they never overtake a stroke still on its way.
function replay(url, field, sign) {
  queue = queue.then(async () => {
    const label = S.history[field];
    if (!label) return;
    const res = await call('POST', url, { base_hash: S.hash });
    if (await afterWrite(res)) document.getElementById('statusText').textContent = `${sign} ${label}`;
  }).catch(() => false);
  return queue;
}
export const undo = () => replay('/api/undo', 'undo', '↶ Rückgängig:');
export const redo = () => replay('/api/redo', 'redo', '↷ Wiederholt:');

export async function play(level, mode) {
  const { status, data } = await call('POST', '/api/play', { level, mode });
  if (status === 200) toast(`▶ ${level} startet im Spiel`, 'ok');
  else toast(data.error || 'Das Spiel startet nicht', 'bad');
}

export async function quit() {
  await call('POST', '/api/quit', {});
}

export const deep = (v) => JSON.parse(JSON.stringify(v));
