# Bug fixen

> **Laden wenn:** Absturz, Hänger, falsches Verhalten im Spiel oder im Editor. · **Verweist auf:**
> `rules.md` → R5–R8, R14, `pruefen/tests-und-referenzlaeufe.md`

1. **Nachstellen ohne Fenster.** Fast alles lässt sich in `tests/test_game.cpp` mit `Game` nachstellen:
   `g.Init(Shipped(), seed)`, `g.StartAt(GameMode::…, "Level")`, `RunUntilPlaying(g)`, `DropOnto(g, code)`,
   `g.Key(...)`, `g.Update(ms)`. Erst wenn das nicht reicht: `GeoRush.exe --play <Level> --mode test`.
2. **Test rot sehen** (R7), mit einem Namen, der die Situation beschreibt, und einem Kommentar, was das
   Original bzw. die alte Fassung falsch machte.
3. **Ursache, nicht Symptom.** Gehört der Fehler zu den Regeln des Originals, prüfe zuerst mit den
   Referenzläufen, ob das Original genauso ist: dann ist es eine bewusste Abweichung (Fix) und gehört nach
   `Game` oder als Schutz, der in den Referenzläufen nie greift (R14).
4. **Grün, dann breiter:** `run_tests.ps1` (alle 114 Referenzläufe müssen gleich bleiben), bei Zeichnen
   `run_harness.ps1`, bei Ablauf/Plattform zusätzlich `GeoRush.exe --autopilot --out build\autopilot-run`
   (R17), bei `World` auch der Debug-Build (`GeoRush.sln`, Debug) mit geprüften Zugriffen.
5. **Doku:** eine neue Abweichung vom Original kommt in die Liste in `docs/design/spielregeln.md`.

## Woran man scheitert

- Eine Zelle, die man in einem Test setzt, kann ein **Marker** sein (Portal, Schalter, Schalttür): die
  werden jeden Takt neu gesetzt. `DropOnto` weicht dann auf ein Nachbarfeld aus.
- `PlayerDeath` leert die Geschosse mitten in der Schleife; `DoProjectiles` arbeitet deshalb auf Kopien.
- Ein Autopilot-„FAILED … stuck" heißt meist: der Autopilot kam nicht ans Ziel, nicht das Spiel. Erst im
  Test nachstellen.
