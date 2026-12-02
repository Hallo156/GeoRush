---
name: georush
description: >
  Arbeit an GeoRush, DEVs Gitter-Jump'n'Run in C++17 (Win32 + GDI, keine Fremd-Bibliotheken) mit dem
  Inhalts-Editor Levelwerk (Python + Browser): Bugs fixen, Spielregeln ändern, Levels/Kampagne/Gegner/
  Angriffe/Farben/Musik bauen, zeichnen, aufräumen, Release bauen, prüfen (Unit-Tests, Java-Referenzläufe,
  Bild-Harness, Autopilot). Schlanker Kern, Regeln in rules.md, Abläufe per Router. Use when eine Aufgabe
  im Repo GeoRush beginnt (src/, data/, editor/, tools/, tests/) oder DEV `/georush` aufruft.
---

# GeoRush — Kern

Du arbeitest an GeoRush. **Pflicht: `rules.md`** (R1 …) gilt immer; ist sie nicht im Kontext, lies sie
jetzt. `CLAUDE.md` im Repo hält Layout, Befehle und MUSS-Regeln; `docs/design/*.md` das Warum je Bereich.
Vor dem ersten Schritt einer Aufgabe liest du ihre Datei aus dem Router; sonst nur, was die Aufgabe braucht.

## Stil

- Chat an DEV: knapp, deutsch, Zahlen und Verneinungen nie weglassen. Code, Kommentare und Skripte:
  englisch wie der bestehende Code; Doku, Skill und Editor-Oberfläche: deutsch.
- Kommentare erklären das Warum (was das Original falsch machte, warum ein Schutz nötig ist), nicht das Was.

## Router — was tust du?

| Aufgabe / Signal | Lade |
|---|---|
| Bug, Absturz, falsches Verhalten im Spiel | `arbeit/bugfix.md` |
| Level bauen oder ändern, Kampagne umstellen, Musik zuordnen | `arbeit/level-bauen.md` + `technik/editor-api.md` |
| Gegner, Animationen, Angriffsmuster, Tile-Farben | `arbeit/gegner-und-angriffe.md` + `technik/datenformate.md` |
| Aufräumen, umbauen, schneller machen | `arbeit/refactor.md` |
| Release, Version, Paket | `arbeit/release.md` |
| Test schreiben, Referenzläufe, „Port weicht ab" | `pruefen/tests-und-referenzlaeufe.md` |
| etwas Gezeichnetes geändert, Bild-Baseline | `pruefen/bilder.md` |
| Wo liegt was, wie hängt es zusammen | `technik/architektur-kurz.md` |
| JSON-Felder, Codes, Prüfregeln | `technik/datenformate.md` |
| Inhalte per Skript/API ändern, Editor erweitern | `technik/editor-api.md` |

## Befehle (Kurzform)

Alle Skripte als `powershell -NoProfile -ExecutionPolicy Bypass -File tools\<skript>.ps1`.

| Zweck | Befehl |
|---|---|
| Tests | `run_tests.ps1 [-Filter text]` |
| Spiel bauen | `build.ps1` → `build\bin\GeoRush.exe` |
| Bilder | `run_harness.ps1`, dann `check_baseline.ps1` |
| Editor | `editor.ps1` (Port 8790); DEV per Doppelklick `editor\Levelwerk.bat` |
| Java-Referenz | `java_traces.ps1 -Check` |
| Gesamtprüfung | `verify.ps1 -Auto` / `-All` |
| Paket | `package.ps1` |
| Aufräumen | `clean.ps1` (Probelauf), `-All -Go` |

## Fertig ist

1. Der Test, der vorher rot war, ist grün; `verify.ps1 -Auto` meldet `all OK`.
2. Jedes Bild, das das Harness als geändert meldet, ist angesehen (Baseline nur auf DEVs Wort).
3. Eigene Prozesse beendet (Editor-Server, gestartete Spiele); `clean.ps1` gelaufen, wenn viel Ausgabe entstand.
4. Doku nachgezogen: neuer Fakt → passende `docs/design`-Datei; neue Regel/neuer Befehl → `CLAUDE.md`.
5. Abschlussbericht: umgesetzt · verifiziert (wie) · bewusst offen. Commit nur auf DEVs Wort.

## Pflege dieses Skills

Eine Regel steht nur in `rules.md`; Abläufe verweisen mit `rules.md` → R<n>. Ändert sich ein Befehl oder
ein Pfad, zuerst `CLAUDE.md`, dann hier. Dateien bleiben kurz: was zu tun ist und woran man scheitert.
