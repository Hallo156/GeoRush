# Datenformate kurz

> **Laden wenn:** du JSON-Inhalte liest oder schreibst. · **Verweist auf:** `docs/design/datenformate.md`
> (vollständig: Felder, Code-Vertrag, Prüfregeln), `rules.md` → R11–R13

- Schreiben nur kanonisch: `georush_data.save(path, doc)` oder über die Editor-API — nie `json.dump`.
- Level: `{"format": "georush-level/1", "name", "screens": [{"x", "y", "grid": 24 × 24}], "music"?}`.
- Gegner: `{"format": "georush-enemy/1", "name", "code" ≤ -2, "can_fly", "immune", "shutdown_lock" 0–5,
  "mirror_of"?, "animations": [{"destroy", "moves": [MoveKind], "frames": [Gitter, -1 = durchsichtig]}]}`.
- MoveKind-Namen: `Frozen Idle DOWN UP LEFT RIGHT JustMove JustMoveUP JustMoveDOWN BigJump NoHover Stop
  UPRIGHT UPLEFT DOWNRIGHT DOWNLEFT` (Angriffe zusätzlich `SmallBox MediumBox LargeBox Rain`).
- Angriff: `{"code" 2001–2199, "name", "life", "shots": [{"move", "from": block|player|top, "col"?:
  random|column, "dx"?: ±1, "jitter"?: 1|2}], "column"?: {"min", "max"}}`.
- Kampagne: `{"loading", "modes": {"normal", "challenge", "secret"}: [Levelnamen], "music": {"menu", "levels"}}`.
- Befund-JSON von `--check-data`: `{"errors", "warnings", "findings": [{"severity": error|warning, "file"
  (relativ zu data/), "screen", "x", "y" (−1 = ohne Stelle), "text"}]}`.

Häufigste Falle: eine Zahl als `true`/`false` oder Gleitkomma — die Prüfung verlangt ganze Zahlen.
