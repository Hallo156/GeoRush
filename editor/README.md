# Levelwerk – der Inhalts-Editor von GeoRush

Levelwerk bearbeitet alles unter `data/`: Levels, Kampagne, Gegner, Angriffe, Tiles & Farben, Musik.
Ein kleiner Python-Server (nur Standardbibliothek) schreibt die Dateien, die Seite im Browser ist die
Oberfläche. Die Regeln prüft das Spiel selbst (`GeoRush.exe --check-data`), nicht der Editor.

## Starten

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\editor.ps1
```

Öffnet `http://127.0.0.1:8790/`. Optionen: `-Port 8791`, `-NoBrowser`. Direkt:
`python editor/server.py [--port N] [--data DIR] [--history DIR] [--exe PATH] [--no-browser]`.
Für Prüfung und „Spielen" braucht es ein gebautes Spiel (`tools\build.ps1`); ohne geht alles andere.

## Bedienung

| Bereich (Taste) | Was |
|---|---|
| Levels (1) | Liste nach Kampagnen-Reihenfolge, Malfläche, Palette, Fenster-Karte, Name/Musik/Kampagne |
| Kampagne (2) | Normal · Challenge · Geheim · Nicht verwendet; ziehen ordnet, ✕ nimmt heraus, Doppelklick öffnet |
| Gegner (3) | Sprite-Malfläche je Bild, Zeitleiste der Animationen, Eigenschaften, Bewegungsfolge; Moveset: alle Schritte, die das Spiel einem Gegner erlaubt, und die Abläufe aller Figuren zum Einsetzen (Klick: nach dem gewählten Schritt, Ziehen: an jede Stelle) oder als neue Animation |
| Angriffe (4) | Muster der Angriffsfelder (2001 …): Lebensdauer, Schüsse, Skizze, wer sie benutzt |
| Tiles & Farben (5) | Name, Gruppe, Farbe und Zeitstopp-Farbe je Code, Sonderfarben, Vorschau |
| Musik (6) | Stücke anhören, Menü-Stück, Zufallspool, feste Stücke je Level |
| Story (7) | Was der Würfel in der Sprechblase sagt: Einträge (Level betreten, etwas aufheben, sterben), Zeilen mit Stimmung, Vorschau, „Im Spiel testen" |

Malen: **B** Stift · **R** Rechteck (mit Umschalt nur der Rand) · **F** Füllen · **I** Pipette
(oder Alt+Klick) · **E** Radierer. Linke Maustaste malt die gewählte Kachel, rechte malt „Leer"
(im Gegner-Editor „Durchsichtig", −1). **Strg+Z / Strg+Y** Rückgängig/Wiederholen, **Strg+Enter**
spielt das gewählte Level, **Leertaste** spielt im Gegner-Editor die Animation ab, **←/→** blättert
die Bilder.

Kopfleiste: der Prüfstatus (Klick öffnet die Befunde; „Zeigen" springt zur Zelle), „Spielen"
(nur dieses Level oder in seinem Modus), Hell/Dunkel, Beenden. Die Bereichsleiste zeigt je Bereich
einen Status-Punkt (grün: nichts gefunden, gelb: Warnungen, rot: Fehler) und eine Zeile Überblick.

## Wie geschrieben wird

* **Eine Änderungsbahn.** Jede Änderung ist ein Batch von Ops an `POST /api/ops`; er landet ganz oder
  gar nicht. Die Dateien werden über eine temporäre Datei ersetzt, in der kanonischen Form von
  `georush_data.dumps` (sortierte Schlüssel, eine Gitterzeile pro Zeile), damit ein Diff nur zeigt,
  was sich geändert hat.
* **Konflikte.** Jeder Batch nennt den `base_hash` des Stands, den die Seite gesehen hat. Hat sich eine
  Datei inzwischen geändert (Git, ein anderer Editor, ein zweiter Tab), antwortet der Server 409 und
  die Seite lädt neu, statt zu überschreiben.
* **Historie.** Jeder Batch ist ein benannter Schritt in `editor/history/` (eine Datei pro Schritt,
  nicht in Git, höchstens 200). Rückgängig/Wiederholen verweigert, wenn eine Datei seither außerhalb
  geändert wurde.
* **Was der Server ablehnt (400):** kaputte Form (Gitter nicht 24 × 24 ganze Zahlen, zwei Fenster am
  selben Platz, falsches `format`), ungültige Namen, eine Kampagne mit fehlenden Levels, ein
  `mirror_of` ins Leere. Alles Weitere meldet die Prüfung des Spiels als Befund.

## API (für Skripte und Claude)

| Route | Zweck |
|---|---|
| `GET /api/state` | `{hash, content: {levels, enemies, attacks, tiles, campaign, screens, story}, music, history}` |
| `GET /api/check` | Befunde des Spiels: `{available, errors, warnings, enemy_moves: [...], findings: [{severity, file, screen, x, y, text}]}` |
| `POST /api/ops` | `{base_hash, reason, ops: [...]}` → `{hash, changed, step}`; 409 bei Konflikt, 400 bei Ablehnung |
| `POST /api/undo`, `/api/redo` | `{base_hash}` |
| `POST /api/play` | `{level, mode: "test" \| "normal" \| "challenge" \| "secret"}` startet das Spiel |
| `GET /api/music/<datei>.wav` | das Stück zum Anhören |
| `POST /api/quit` | beendet den Server |

Ops:

| Op | Felder |
|---|---|
| `set_cells` | `level, screen, cells: [[x, y, code], …]` |
| `put` | `kind: level \| enemy \| attacks \| tiles \| campaign \| screens \| story`, `name` (bei level/enemy), `doc` |
| `delete` | `kind: level \| enemy`, `name` |
| `rename` | `kind: level \| enemy`, `from`, `to` – zieht Kampagne bzw. `mirror_of` mit |
| `add_screen` / `move_screen` / `remove_screen` | `level`, `x, y` bzw. `screen` |
| `set_campaign` | `mode: normal \| challenge \| secret`, `levels: [...]` |

POSTs brauchen `Content-Type: application/json`; fremde `Origin`s werden abgewiesen, der Server
hört nur auf 127.0.0.1.

## Tests

```powershell
python -m unittest discover -s editor/tests -p "*.py"
```

`test_server.py` (Ops ganz oder gar nicht, Konflikt, Rückgängig/Wiederholen byte-genau, Historie über
Neustarts, kanonische Form aller Dateien, HTTP) und `web_check.py` (jede ID und jede Route der Seite
existiert, jeder Bereich hat seinen Abschnitt). Alle Tests arbeiten auf einer Kopie von `data/`.
