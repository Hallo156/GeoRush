# Bilder prüfen

> **Laden wenn:** etwas Gezeichnetes sich ändert (Menü, Gitter, Fenster-Anordnung, Farben, Übergänge) oder
> Inhalte, die man sieht. · **Verweist auf:** `rules.md` → R14, R16, R17, R19, `docs/design/tests.md`

1. `run_harness.ps1` baut und zeichnet alles nach `build\harness` (~100 Bilder, wenige Sekunden).
   `RESULT: FAILED` nennt Probleme (Level startet nicht, Fenster außerhalb des Bildschirms, eine
   `look:`-Prüfung aus `LookChecks`). Die Spielbilder zeigen den Look so, wie er nach einer Sekunde Ruhe steht.
2. `check_baseline.ps1` listet NEW/CHANGED/GONE gegen `tests/baseline`.
3. **Jedes genannte Bild ansehen** (`build\harness\frame_<name>.png`). Viele auf einmal: zu Übersichtsbögen
   zusammenlegen (Pillow ist da) und die Bögen ansehen. Objekte neben Wänden vergrößert ansehen: was in die
   Tiefe ragt, verschwindet hinter der Wand (R19).
4. Stimmt alles und DEV gibt das Wort: `check_baseline.ps1 -Freeze` (R14). Die Baseline ist versioniert;
   der Diff von `tests/baseline/frame_hashes.txt` ist das Protokoll.
5. Was das Harness nicht zeigt — echte Fenster, DPI-Wechsel, Musik, Tastatur — prüft der Autopilot
   (`GeoRush.exe --autopilot --out build\autopilot-run`, R17) oder ein Spiel von Hand.

Menübilder hängen an GDI-Text und sind nur auf derselben Maschine pixelgleich; auf einer anderen Maschine
ist eine Änderung der `menu_*`-Hashes allein kein Befund.
