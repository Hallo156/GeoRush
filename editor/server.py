"""Levelwerk: the GeoRush content editor -- its server.

    python editor/server.py [--port 8790] [--data DIR] [--exe PATH] [--no-browser]
    (tools/editor.ps1 starts it)

Only the Python standard library. It serves the page in editor/web and owns every write to data/:

* ONE LANE FOR CHANGES. POST /api/ops takes {"base_hash", "reason", "ops": [...]}. The ops apply to
  a copy of the content in memory, all or nothing; a broken reference (a campaign naming a level that
  is gone, ...) refuses the whole batch. Then every changed file is written through a temporary file,
  in the canonical form of georush_data.dumps, so a diff shows only what changed.
* CONFLICTS. base_hash is the hash of the content the page saw; when the files changed meanwhile (an
  editor, git, a second tab) the answer is 409 and the page reloads instead of overwriting.
* HISTORY. Every batch is a named step in editor/history (one file per step, outside git). Undo and
  redo replay a step's files and refuse when a file was changed outside the editor since.
* RULES IN ONE PLACE. The check is the game's own: GeoRush.exe --check-data. The server only refuses
  what would break the files themselves (shape, names, references).
"""
import argparse
import hashlib
import http.server
import json
import os
import re
import socketserver
import struct
import subprocess
import sys
import threading
import time
import urllib.parse
import webbrowser

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import georush_data as gd  # noqa: E402

GRID = gd.GRID
NAME_RE = re.compile(r"^[A-Za-z0-9_\-]{1,64}$")
SINGLE = {"attacks": "attacks.json", "tiles": "tiles.json", "campaign": "campaign.json", "screens": "screens.json", "story": "story.json"}
FOLDER = {"level": "levels", "enemy": "enemies"}
MODES = ("normal", "challenge", "secret")
PLAY_MODES = ("test", "normal", "challenge", "secret")
MAX_STEPS = 200


class OpError(Exception):
    """A batch the server refuses (400): the text says which op and why."""


class Conflict(Exception):
    """The files changed since the page loaded them (409)."""


# ---------------------------------------------------------------- the content on disk

def _read(path):
    with open(path, "r", encoding="utf-8") as f:
        return f.read()


def _wav_info(path):
    """Channels, rate and seconds of a WAV file (only the header is read)."""
    info = {"channels": 0, "rate": 0, "seconds": 0.0}
    try:
        with open(path, "rb") as f:
            head = f.read(12)
            if head[:4] != b"RIFF" or head[8:12] != b"WAVE":
                return info
            block = 0
            while True:
                ch = f.read(8)
                if len(ch) < 8:
                    break
                tag, size = ch[:4], struct.unpack("<I", ch[4:])[0]
                if tag == b"fmt ":
                    fmt = f.read(size)
                    info["channels"], info["rate"] = struct.unpack("<HI", fmt[2:8])
                    block = struct.unpack("<H", fmt[12:14])[0]
                    if size % 2:
                        f.read(1)
                elif tag == b"data":
                    if block and info["rate"]:
                        info["seconds"] = round(size / block / info["rate"], 1)
                    break
                else:
                    f.seek(size + (size % 2), 1)
    except OSError:
        pass
    return info


def find_exe(given=None):
    """The GeoRush.exe that checks the content: --exe, else the newest build in build/."""
    if given:
        return given if os.path.isfile(given) else None
    found = []
    for rel in ("build/bin", "build/x64/Release", "build/x64/Dev", "build/x64/Debug", "build/release/GeoRush"):
        p = os.path.normpath(os.path.join(ROOT, rel, "GeoRush.exe"))
        if os.path.isfile(p):
            found.append((os.path.getmtime(p), p))
    return max(found)[1] if found else None


class Store:
    """The content files under data/ and the history of changes made through the editor."""

    def __init__(self, data_dir, history_dir):
        self.data = os.path.abspath(data_dir)
        self.history = os.path.abspath(history_dir)
        self.lock = threading.RLock()
        os.makedirs(self.history, exist_ok=True)

    # -- reading

    def rel_files(self):
        """Every content file, relative to data/ with forward slashes."""
        out = [name for name in SINGLE.values() if os.path.isfile(os.path.join(self.data, name))]
        for folder in FOLDER.values():
            d = os.path.join(self.data, folder)
            if os.path.isdir(d):
                out += [f"{folder}/{n}" for n in sorted(os.listdir(d)) if n.endswith(".json")]
        return sorted(out)

    def texts(self):
        return {rel: _read(os.path.join(self.data, rel)) for rel in self.rel_files()}

    @staticmethod
    def hash_of(texts):
        h = hashlib.sha1()
        for rel in sorted(texts):
            h.update(rel.encode("utf-8") + b"\0" + texts[rel].encode("utf-8") + b"\0")
        return h.hexdigest()

    def current_hash(self):
        return self.hash_of(self.texts())

    def music(self):
        d = os.path.join(self.data, "music")
        if not os.path.isdir(d):
            return []
        out = []
        for n in sorted(os.listdir(d)):
            if n.lower().endswith(".wav"):
                p = os.path.join(d, n)
                out.append(dict(file=n, bytes=os.path.getsize(p), **_wav_info(p)))
        return out

    def state(self):
        with self.lock:
            texts = self.texts()
            docs = {"levels": {}, "enemies": {}}
            for rel, text in texts.items():
                doc = json.loads(text)
                folder, _, name = rel.partition("/")
                if name:
                    docs["levels" if folder == "levels" else "enemies"][name[:-5]] = doc
                else:
                    docs[rel[:-5]] = doc
            idx = self._index()
            return {
                "hash": self.hash_of(texts),
                "content": docs,
                "music": self.music(),
                "history": self._history_labels(idx),
            }

    # -- the ops

    def _docs(self, texts):
        docs = {}
        for rel, text in texts.items():
            docs[rel] = json.loads(text)
        return docs

    @staticmethod
    def _rel(kind, name=None):
        if kind in SINGLE:
            return SINGLE[kind]
        if kind in FOLDER:
            if not isinstance(name, str) or not NAME_RE.match(name):
                raise OpError(f"name {name!r}: letters, digits, _ and - only (1 to 64)")
            return f"{FOLDER[kind]}/{name}.json"
        raise OpError(f"unknown kind {kind!r}")

    @staticmethod
    def _level(docs, name):
        rel = f"levels/{name}.json"
        if rel not in docs:
            raise OpError(f"no level {name!r}")
        return docs[rel]

    @staticmethod
    def _screen(level, index):
        screens = level.get("screens", [])
        if not isinstance(index, int) or not 0 <= index < len(screens):
            raise OpError(f"level {level.get('name')!r} has no screen {index!r}")
        return screens[index]

    @staticmethod
    def _int(v, what):
        if not isinstance(v, int) or isinstance(v, bool):
            raise OpError(f"{what} must be a whole number, not {v!r}")
        return v

    def _apply_one(self, docs, op):
        kind = op.get("op")
        if kind == "set_cells":
            screen = self._screen(self._level(docs, op.get("level")), op.get("screen", 0))
            grid = screen["grid"]
            cells = op.get("cells")
            if not isinstance(cells, list) or not cells:
                raise OpError("set_cells needs cells: [[x, y, code], ...]")
            for c in cells:
                if not isinstance(c, list) or len(c) != 3:
                    raise OpError(f"cell {c!r} is not [x, y, code]")
                x, y, code = (self._int(v, "a cell value") for v in c)
                if not (0 <= x < GRID and 0 <= y < GRID):
                    raise OpError(f"cell {x},{y} is outside the 24 x 24 grid")
                grid[y][x] = code
        elif kind == "put":
            what = op.get("kind")
            rel = self._rel(what, op.get("name"))
            doc = op.get("doc")
            if not isinstance(doc, dict):
                raise OpError("put needs doc: {...}")
            doc = json.loads(json.dumps(doc))
            if what in FOLDER:
                doc["name"] = op["name"]
            doc["format"] = gd.FORMATS[what]
            docs[rel] = doc
        elif kind == "delete":
            rel = self._rel(op.get("kind"), op.get("name"))
            if rel not in docs:
                raise OpError(f"nothing to delete: {rel}")
            del docs[rel]
        elif kind == "rename":
            what = op.get("kind")
            old, new = self._rel(what, op.get("from")), self._rel(what, op.get("to"))
            if old not in docs:
                raise OpError(f"nothing to rename: {old}")
            if new in docs:
                raise OpError(f"{new} exists already")
            doc = docs.pop(old)
            doc["name"] = op["to"]
            docs[new] = doc
            if what == "level":
                camp = docs.get("campaign.json")
                if camp:
                    if camp.get("loading") == op["from"]:
                        camp["loading"] = op["to"]
                    for mode in camp.get("modes", {}).values():
                        mode[:] = [op["to"] if n == op["from"] else n for n in mode]
            else:
                for rel, d in docs.items():
                    if rel.startswith("enemies/") and d.get("mirror_of") == op["from"]:
                        d["mirror_of"] = op["to"]
        elif kind == "add_screen":
            level = self._level(docs, op.get("level"))
            x, y = self._int(op.get("x"), "x"), self._int(op.get("y"), "y")
            grid = op.get("grid") or [[0] * GRID for _ in range(GRID)]
            level["screens"].append({"x": x, "y": y, "grid": grid})
        elif kind == "move_screen":
            screen = self._screen(self._level(docs, op.get("level")), op.get("screen"))
            screen["x"], screen["y"] = self._int(op.get("x"), "x"), self._int(op.get("y"), "y")
        elif kind == "remove_screen":
            level = self._level(docs, op.get("level"))
            self._screen(level, op.get("screen"))
            if len(level["screens"]) == 1:
                raise OpError("a level keeps at least one screen")
            level["screens"].pop(op["screen"])
        elif kind == "set_campaign":
            camp = docs.get("campaign.json")
            mode, levels = op.get("mode"), op.get("levels")
            if mode not in MODES:
                raise OpError(f"mode {mode!r}: one of {', '.join(MODES)}")
            if not isinstance(levels, list) or not all(isinstance(n, str) for n in levels):
                raise OpError("set_campaign needs levels: [names]")
            camp["modes"][mode] = list(levels)
        else:
            raise OpError(f"unknown op {kind!r}")

    def _check_shape(self, docs):
        """What would break the files themselves; everything else is the game's check."""
        for rel, doc in docs.items():
            fmt = doc.get("format")
            want = gd.FORMATS["level" if rel.startswith("levels/") else "enemy" if rel.startswith("enemies/") else rel[:-5]]
            if fmt != want:
                raise OpError(f"{rel}: format {fmt!r}, expected {want!r}")
            if rel.startswith("levels/"):
                screens = doc.get("screens")
                if not isinstance(screens, list) or not screens:
                    raise OpError(f"{rel}: a level needs at least one screen")
                seen = set()
                for i, s in enumerate(screens):
                    g = s.get("grid")
                    if not (isinstance(g, list) and len(g) == GRID and
                            all(isinstance(r, list) and len(r) == GRID and
                                all(isinstance(v, int) and not isinstance(v, bool) for v in r) for r in g)):
                        raise OpError(f"{rel}: screen {i} is not a 24 x 24 grid of whole numbers")
                    for k in ("x", "y"):
                        self._int(s.get(k), f"{rel}: screen {i} {k}")
                    if (s["x"], s["y"]) in seen:
                        raise OpError(f"{rel}: two screens at {s['x']},{s['y']}")
                    seen.add((s["x"], s["y"]))
        camp = docs.get("campaign.json")
        if camp:
            names = {rel[7:-5] for rel in docs if rel.startswith("levels/")}
            wanted = [camp.get("loading")] + [n for m in camp.get("modes", {}).values() for n in m]
            missing = sorted({n for n in wanted if n not in names})
            if missing:
                raise OpError("the campaign names levels that do not exist: " + ", ".join(missing))
        enemies = {rel[8:-5] for rel in docs if rel.startswith("enemies/")}
        for rel, doc in docs.items():
            if rel.startswith("enemies/") and doc.get("mirror_of") and doc["mirror_of"] not in enemies:
                raise OpError(f"{rel}: mirror_of {doc['mirror_of']!r} does not exist")

    def apply(self, ops, base_hash, reason):
        if not isinstance(ops, list) or not ops:
            raise OpError("ops: a list with at least one op")
        reason = (reason or "").strip() or "Änderung"
        with self.lock:
            texts = self.texts()
            if base_hash != self.hash_of(texts):
                raise Conflict("the content changed since the page loaded it")
            docs = self._docs(texts)
            for i, op in enumerate(ops):
                if not isinstance(op, dict):
                    raise OpError(f"op {i + 1} is not an object")
                try:
                    self._apply_one(docs, op)
                except OpError as e:
                    raise OpError(f"op {i + 1} ({op.get('op')}): {e}") from None
                except (KeyError, TypeError, ValueError, IndexError) as e:
                    raise OpError(f"op {i + 1} ({op.get('op')}): {type(e).__name__} {e}") from None
            self._check_shape(docs)
            after = {rel: gd.dumps(doc) for rel, doc in docs.items()}
            changes = {}
            for rel in set(texts) | set(after):
                b, a = texts.get(rel), after.get(rel)
                if b != a:
                    changes[rel] = {"before": b, "after": a}
            if not changes:
                return {"hash": base_hash, "changed": [], "step": None}
            self._write(changes, "after")
            self._push_step(reason, changes)
            return {"hash": self.current_hash(), "changed": sorted(changes), "step": reason}

    # -- writing and history

    def _write(self, changes, side):
        """Writes every file of `changes` as its `side` (None deletes); on a failure the files
        already written go back to the other side, so a batch never lands half."""
        other = "before" if side == "after" else "after"
        tmps = {}
        try:
            for rel, ch in changes.items():
                if ch[side] is not None:
                    path = os.path.join(self.data, rel)
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    tmp = path + ".levelwerk.tmp"
                    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
                        f.write(ch[side])
                    tmps[rel] = tmp
        except OSError:
            for tmp in tmps.values():
                if os.path.exists(tmp):
                    os.remove(tmp)
            raise
        done = []
        try:
            for rel, ch in changes.items():
                path = os.path.join(self.data, rel)
                if ch[side] is None:
                    if os.path.exists(path):
                        os.remove(path)
                else:
                    os.replace(tmps[rel], path)
                done.append(rel)
        except OSError:
            for rel in done:
                prev = changes[rel][other]
                path = os.path.join(self.data, rel)
                if prev is None:
                    if os.path.exists(path):
                        os.remove(path)
                else:
                    gd.write_atomic(path, prev)
            raise

    def _index_path(self):
        return os.path.join(self.history, "index.json")

    def _index(self):
        try:
            with open(self._index_path(), "r", encoding="utf-8") as f:
                idx = json.load(f)
            if isinstance(idx.get("steps"), list) and isinstance(idx.get("pos"), int):
                return idx
        except (OSError, ValueError):
            pass
        return {"steps": [], "pos": 0, "next": 1}

    def _save_index(self, idx):
        gd.write_atomic(self._index_path(), json.dumps(idx, ensure_ascii=False, indent=1))

    def _step_path(self, sid):
        return os.path.join(self.history, f"step_{sid:06d}.json")

    def _load_step(self, sid):
        with open(self._step_path(sid), "r", encoding="utf-8") as f:
            return json.load(f)

    @staticmethod
    def _history_labels(idx):
        steps, pos = idx["steps"], idx["pos"]
        return {
            "undo": steps[pos - 1]["label"] if pos > 0 else None,
            "redo": steps[pos]["label"] if pos < len(steps) else None,
            "steps": [s["label"] for s in steps[:pos]][-12:],
        }

    def _push_step(self, label, changes):
        idx = self._index()
        for s in idx["steps"][idx["pos"]:]:  # a new step drops what could have been redone
            try:
                os.remove(self._step_path(s["id"]))
            except OSError:
                pass
        steps = idx["steps"][:idx["pos"]]
        sid = idx.get("next", 1)
        gd.write_atomic(self._step_path(sid), json.dumps(
            {"label": label, "time": time.strftime("%Y-%m-%d %H:%M:%S"), "files": changes}, ensure_ascii=False))
        steps.append({"id": sid, "label": label})
        while len(steps) > MAX_STEPS:
            old = steps.pop(0)
            try:
                os.remove(self._step_path(old["id"]))
            except OSError:
                pass
        self._save_index({"steps": steps, "pos": len(steps), "next": sid + 1})

    def _replay(self, base_hash, undo):
        with self.lock:
            texts = self.texts()
            if base_hash != self.hash_of(texts):
                raise Conflict("the content changed since the page loaded it")
            idx = self._index()
            pos = idx["pos"]
            if undo and pos == 0:
                raise OpError("nothing to undo")
            if not undo and pos >= len(idx["steps"]):
                raise OpError("nothing to redo")
            entry = idx["steps"][pos - 1 if undo else pos]
            step = self._load_step(entry["id"])
            want, side = ("after", "before") if undo else ("before", "after")
            for rel, ch in step["files"].items():
                if texts.get(rel) != ch[want]:
                    raise Conflict(f"{rel} was changed outside the editor since \"{entry['label']}\"")
            self._write(step["files"], side)
            idx["pos"] = pos - 1 if undo else pos + 1
            self._save_index(idx)
            return {"hash": self.current_hash(), "changed": sorted(step["files"]), "step": entry["label"]}

    def undo(self, base_hash):
        return self._replay(base_hash, True)

    def redo(self, base_hash):
        return self._replay(base_hash, False)


# ---------------------------------------------------------------- the game's check and play

class Game:
    def __init__(self, store, exe=None):
        self.store = store
        self.given = exe
        self._cache = (None, None)

    def exe(self):
        return find_exe(self.given)

    def check(self):
        exe = self.exe()
        if not exe:
            return {"available": False, "text": "Kein GeoRush.exe gefunden: tools\\build.ps1 baut es."}
        h = self.store.current_hash()
        if self._cache[0] == (h, exe, os.path.getmtime(exe)):
            return self._cache[1]
        try:
            run = subprocess.run([exe, "--check-data", "--data", self.store.data], capture_output=True,
                                 timeout=30, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            out = json.loads(run.stdout.decode("utf-8"))
        except (OSError, ValueError, subprocess.TimeoutExpired) as e:
            return {"available": False, "text": f"Die Prüfung lief nicht: {e}"}
        out.update(available=True, exe=os.path.relpath(exe, ROOT), hash=h)
        self._cache = ((h, exe, os.path.getmtime(exe)), out)
        return out

    def play(self, level, mode):
        exe = self.exe()
        if not exe:
            raise OpError("Kein GeoRush.exe gefunden: tools\\build.ps1 baut es.")
        if mode not in PLAY_MODES:
            raise OpError(f"mode {mode!r}: one of {', '.join(PLAY_MODES)}")
        if not isinstance(level, str) or not os.path.isfile(os.path.join(self.store.data, "levels", f"{level}.json")):
            raise OpError(f"no level {level!r}")
        subprocess.Popen([exe, "--data", self.store.data, "--play", level, "--mode", mode], cwd=os.path.dirname(exe))
        return {"started": level, "mode": mode}


# ---------------------------------------------------------------- HTTP

TYPES = {".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8", ".js": "text/javascript; charset=utf-8",
         ".svg": "image/svg+xml", ".png": "image/png", ".ico": "image/x-icon", ".wav": "audio/wav", ".json": "application/json"}
ROUTES = {"GET": ["/api/state", "/api/check", "/api/music/"], "POST": ["/api/ops", "/api/undo", "/api/redo", "/api/play", "/api/quit"]}


def make_handler(store, game, web_dir, on_quit):
    class Handler(http.server.BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        server_version = "Levelwerk"

        def log_message(self, fmt, *args):  # quiet: the page shows what happened
            pass

        def _send(self, code, body, ctype="application/json"):
            data = body if isinstance(body, bytes) else json.dumps(body, ensure_ascii=False).encode("utf-8")
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)

        def _file(self, path):
            if not os.path.isfile(path):
                return self._send(404, {"error": "not found"})
            with open(path, "rb") as f:
                data = f.read()
            self._send(200, data, TYPES.get(os.path.splitext(path)[1].lower(), "application/octet-stream"))

        def do_GET(self):
            url = urllib.parse.urlparse(self.path).path
            try:
                if url == "/api/state":
                    return self._send(200, store.state())
                if url == "/api/check":
                    return self._send(200, game.check())
                if url.startswith("/api/music/"):
                    name = urllib.parse.unquote(url[len("/api/music/"):])
                    if not re.match(r"^[A-Za-z0-9_\-. ]+\.wav$", name, re.I):
                        return self._send(404, {"error": "not found"})
                    return self._file(os.path.join(store.data, "music", name))
                rel = "index.html" if url in ("/", "/index.html") else url.lstrip("/")
                if rel.startswith("web/"):
                    rel = rel[4:]
                path = os.path.normpath(os.path.join(web_dir, rel))
                if not path.startswith(web_dir + os.sep) and path != os.path.join(web_dir, "index.html"):
                    return self._send(404, {"error": "not found"})
                return self._file(path)
            except Exception as e:  # the page shows it; the server keeps running
                return self._send(500, {"error": f"{type(e).__name__}: {e}"})

        def do_POST(self):
            url = urllib.parse.urlparse(self.path).path
            origin = self.headers.get("Origin")
            if origin and not re.match(r"^http://(127\.0\.0\.1|localhost)(:\d+)?$", origin):
                return self._send(403, {"error": "foreign origin"})
            if not (self.headers.get("Content-Type") or "").startswith("application/json"):
                return self._send(415, {"error": "JSON only"})
            try:
                n = int(self.headers.get("Content-Length") or 0)
                body = json.loads(self.rfile.read(n).decode("utf-8") or "{}") if n else {}
            except ValueError:
                return self._send(400, {"error": "the body is not JSON"})
            try:
                if url == "/api/ops":
                    return self._send(200, store.apply(body.get("ops"), body.get("base_hash"), body.get("reason")))
                if url == "/api/undo":
                    return self._send(200, store.undo(body.get("base_hash")))
                if url == "/api/redo":
                    return self._send(200, store.redo(body.get("base_hash")))
                if url == "/api/play":
                    return self._send(200, game.play(body.get("level"), body.get("mode", "test")))
                if url == "/api/quit":
                    self._send(200, {"bye": True})
                    threading.Thread(target=on_quit, daemon=True).start()
                    return None
                return self._send(404, {"error": "not found"})
            except Conflict as e:
                return self._send(409, {"error": str(e), "hash": store.current_hash()})
            except OpError as e:
                return self._send(400, {"error": str(e)})
            except Exception as e:
                return self._send(500, {"error": f"{type(e).__name__}: {e}"})

    return Handler


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = False


def make_server(data_dir, history_dir, port=8790, exe=None):
    store = Store(data_dir, history_dir)
    game = Game(store, exe)
    holder = {}
    handler = make_handler(store, game, os.path.join(HERE, "web"), lambda: holder["srv"].shutdown())
    srv = Server(("127.0.0.1", port), handler)
    holder["srv"] = srv
    return srv, store, game


def main(argv=None):
    ap = argparse.ArgumentParser(description="Levelwerk, the GeoRush content editor")
    ap.add_argument("--port", type=int, default=8790)
    ap.add_argument("--data", default=os.path.join(ROOT, "data"))
    ap.add_argument("--history", default=os.path.join(HERE, "history"))
    ap.add_argument("--exe", default=None)
    ap.add_argument("--no-browser", action="store_true")
    a = ap.parse_args(argv)
    try:
        srv, store, game = make_server(a.data, a.history, a.port, a.exe)
    except OSError as e:
        print(f"Port {a.port} is taken ({e}). Is Levelwerk already running? http://127.0.0.1:{a.port}/")
        return 1
    url = f"http://127.0.0.1:{srv.server_address[1]}/"
    print(f"Levelwerk: {url}  (data: {store.data}, check: {game.exe() or 'no GeoRush.exe yet'})")
    if not a.no_browser:
        webbrowser.open(url)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    srv.server_close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
