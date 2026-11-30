# Editor-API (Inhalte per Skript ändern)

> **Laden wenn:** Claude Inhalte ändert oder den Editor erweitert. · **Verweist auf:** `editor/README.md`
> (Routen, Ops, Bedienung), `docs/design/editor.md`, `rules.md` → R12, R13, R16

## Warum über die API

Sie schreibt kanonisch, atomar, als benannten Schritt (DEV kann im Editor rückgängig machen) und mit
Konfliktschutz. Direkt in `data/` schreiben nur mit `georush_data.save` und nur, wenn kein Editor läuft.

## Ablauf

```python
import json, urllib.request
B = "http://127.0.0.1:8790"
def call(path, body=None):
    req = urllib.request.Request(B + path, data=None if body is None else json.dumps(body).encode(),
                                 headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as r:
        return json.loads(r.read())
st = call("/api/state")
call("/api/ops", {"base_hash": st["hash"], "reason": "Start: Mauer über dem Ziel",
                  "ops": [{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[10, 9, 40], [11, 9, 40]]}]})
print(call("/api/check")["findings"])
```

- `reason` ist der Name des Schritts in DEVs Historie: deutsch, konkret („Kampagne: Key → Normal 6").
- 409 = Daten haben sich geändert: Stand neu holen, Ops neu rechnen, nicht blind wiederholen.
- 400 = abgelehnt (Form, Name, Verweis); der Text nennt Op und Grund.

## Ausprobieren ohne DEVs Daten zu ändern

Kopie anlegen und den zweiten Eintrag aus `.claude/launch.json` nutzen („Levelwerk (Probe)", Port 8791):
`build\editor-probe\data` und eigene Historie. Kopie vorher frisch aus `data/` ziehen.

## Editor erweitern

- Server (`editor/server.py`): neue Op in `Store._apply_one`, Formprüfung in `_check_shape`, Route in
  `ROUTES` + Handler. Test in `editor/tests/test_server.py` (läuft auf einer Kopie von `data/`).
- Seite (`editor/web/`): ein Bereich ist ein Modul mit `id, title, owns, summary, mount, render` (optional
  `show`, `key`) und einem `section#area-<id>` in `index.html`; Änderungen nur über `commit(ops, reason)`.
- `web_check.py` prüft IDs, Routen und Bereiche; danach im Browser durchklicken (R16), hell und dunkel.
