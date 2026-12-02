# GeoRush — Orientierung für die AI

Kleines Gitter-Puzzle-Jump'n'Run: farbige 2D-Würfel auf einem 24 × 24-Feld, Schlüssel, Türen, Portale,
Schalter, Gegner, Angriffe, Mehrfenster-Levels und ein geheimer Modus. Ursprünglich Java/Swing (liegt als
Referenz in `legacy/java/`), jetzt **C++17, Win32 + GDI, keine Fremd-Bibliotheken**, plus der
Inhalts-Editor **Levelwerk** (`editor/`, Python-Standardbibliothek + Browser).

Projekt-Skill: `.claude/skills/georush/` (Router, Arbeitsabläufe, Regeln R1 …). Er lädt sich bei
GeoRush-Arbeit; diese Datei hält nur Regeln und Befehle.

## Wissen je Bereich: VOR einer Änderung die Datei des Bereichs lesen

| Bereich | Datei |
|---|---|
| Schichten, eine Übersetzungseinheit, `.inl`-Reihenfolge, Ein-Thread-Modell | `docs/design/architektur.md` |
| JSON-Formate, kanonische Form, Code-Vertrag, Prüfung | `docs/design/datenformate.md` |
| Spielregeln, Takte, Modi, die beim Port behobenen Macken | `docs/design/spielregeln.md` |
| Fenster, Zeichnen, Menü, DPI, Musik | `docs/design/rendering-audio.md` |
| Editor: Änderungsbahn, Konflikte, Historie, Bereiche | `docs/design/editor.md` + `editor/README.md` |
| Tests, Java-Referenzläufe, Bild-Harness, Autopilot | `docs/design/tests.md` |

Ein neuer Design-Fakt kommt als KURZER Absatz in die passende `docs/design`-Datei: was und warum, keine
Geschichte. Diese Datei ändert sich nur, wenn sich eine Regel oder ein Befehl ändert.

## Layout

- `src/sim/` — reine, deterministische Spielregeln, **kein `<windows.h>`**: `Json`, `Content` (Laden +
  Prüfen), `JavaRandom`, `World` (Regeln, Port von FieldGen & Co.), `Game` (Ablauf: Übergänge, Tod, Sieg,
  Geheim-Modus), `Save` (Spielstand, Levelauswahl-Regel), `Palette`, `Texts`, `Rules.h` (Tile-Codes).
- `src/audio/` — `Music` (WAV-Leser, Schleife, Lautstärke, Vorspulen), ohne Windows.
- `src/view/` — `Look` (der Look der Spielfenster, ohne Windows): `Animator` sieht das Spiel je Bild und
  liefert `FrameLook` (Zellen mit Übergang, Figuren, Effekte, Rückwand); die festen Look-Zahlen in `Look::`.
- `src/platform/` — `main.cpp` mit `menu_ui.inl`, `game_windows.inl`, `autopilot.inl` als EINE
  Übersetzungseinheit (nie ein `.inl` allein kompilieren, nie umordnen); `Audio.cpp` (waveOut),
  `georush.rc`, `version.h`. `tools/render_frames.cpp` bindet `main.cpp` mit `GEORUSH_HEADLESS` ein.
- `data/` — alle Inhalte als Text: `levels/`, `enemies/`, `attacks.json`, `tiles.json`, `campaign.json`,
  `screens.json`, `story.json`, dazu `music/`, `font/`, `img/`.
- `tests/` — `Test.h`, `test_*.cpp`, `golden/` (Java-Referenzläufe), `fixtures/`, `baseline/` (Bild-Hashes,
  versioniert). `tools/` — Build-, Prüf- und Paketskripte. `editor/` — Levelwerk. `build/` ist reine Ausgabe.
- VS2022 liegt unter `H:\Program Files\Microsoft Visual Studio\2022\Community`; `GeoRush.sln` (Debug · Dev ·
  Release) baut dasselbe wie die Skripte.

## Bauen und prüfen

- **Jedes Skript läuft als `powershell -NoProfile -ExecutionPolicy Bypass -File tools\<skript>.ps1`.**
- **Ein Build zur Zeit** (die Skripte teilen `build\obj`); Läufe dürfen sich überlappen.

| Geändert | Während der Arbeit | Am Ende |
|---|---|---|
| Regeln, Lader, Musik, Texte (`src/sim`, `src/audio`, `tests`) | `run_tests.ps1 -Filter <text>` | `verify.ps1 -Auto` |
| etwas Gezeichnetes (`src/view`, `src/platform`, `render_frames.cpp`) | `run_tests.ps1 -Filter look`, `build.ps1`, `run_harness.ps1`, Bilder in `build\harness` ANSEHEN | `verify.ps1 -Auto`, jedes gemeldete Bild ansehen |
| Inhalte (`data/`) | Levelwerk (`editor.ps1`; DEV: `editor\Levelwerk.bat` doppelklicken) — prüft beim Speichern | `verify.ps1 -Auto` |
| Editor (`editor/`) | `python -m unittest discover -s editor/tests -p "*.py"` | `verify.ps1 -Auto`, im Browser durchklicken |
| Java-Referenz (`legacy/`, `tools/legacy-trace`) | `java_traces.ps1 -Check` | `verify.ps1 -Legacy` |
| ein Release | | `verify.ps1 -All` (baut auch `package.ps1`) |

- `GeoRush.exe --check-data` gibt die Befunde als JSON aus; `--play <Level> --mode test` startet ein Level;
  `--autopilot --out <dir>` spielt alle Modi selbst durch (öffnet echte Fenster) und schreibt Bericht + Bilder.
- Der Spielstand liegt in `Gespeicherte Spiele\PorismDIMs Studios\GeoRush\save.json` und gehört DEV: beim
  Ausprobieren `--save build\probe\save.json` (oder `--no-save`) übergeben; Harness und Autopilot schreiben nie.
- Nach einer Aufgabe: `clean.ps1` zeigt, was weg kann; `clean.ps1 -All -Go` löscht es.
- Spielgefühl und Balance beurteilt DEV beim Spielen; kein Werkzeug misst sie.

## MUSS-Regeln

1. `src/sim`, `src/view` und `src/audio` bleiben ohne `<windows.h>` und ohne Uhrzeit/Threads: Zeit kommt
   über `Game::Update(ms)` und `Animator::Observe(game, ms)`, Eingaben über `Game::Key`. Ein Thread, eine
   Wahrheit; die Regeln lesen nie etwas aus `src/view`.
2. **Codes sind Vertrag.** Tile-Codes (0–99, 660–662, 999–1003, 2201/2202, 9997–9999), Gegner-Codes (≤ −2) und
   Angriffs-Codes (2001–2199) werden nie umnummeriert.
3. Inhalte nur im kanonischen Format (`editor/georush_data.py`: `dumps`) schreiben — über Levelwerk, seine
   API oder `georush_data.save`, nie von Hand umformatiert. JSON-Dateien sind UTF-8 ohne BOM mit LF.
4. Neues Verhalten und jeder Fix: erst ein Test, der rot ist, dann der Code.
5. `tests/golden` (Java-Referenzläufe) und `tests/baseline` (Bild-Hashes) werden nur auf DEVs Wort neu
   gesetzt; die Referenzläufe beschreiben das Original und ändern sich bei Fixes nicht.
6. Keine Warnung: gebaut wird mit `/W3 /WX`.
7. `legacy/java` ist Referenz, wird nicht gebaut und nicht geändert.
8. Commit und Push nur auf DEVs ausdrückliches Wort.
9. **Tiefe stimmt.** Was in die Tiefe ragt, liegt hinter den Fronten der Blöcke; eine Wand daneben verdeckt
   es. Neues mit Tiefe kommt in `DrawLook` vor die Fronten und in die `look:`-Prüfung „Depth“ (Skill R19).
