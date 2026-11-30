# Tests

| Was | Wo | Läuft mit |
|---|---|---|
| Unit-, Daten-, Ablauf-, Musik-, Text-Tests | `tests/test_*.cpp` | `run_tests.ps1` |
| Java-Referenzläufe | `tests/golden/*.trace`, `test_traces.cpp` | `run_tests.ps1`; neu erzeugen: `java_traces.ps1` |
| Bild-Harness | `tools/render_frames.cpp` → `build\harness`, `tests/baseline` | `run_harness.ps1`, `check_baseline.ps1` |
| Autopilot im echten Spiel | `GeoRush.exe --autopilot` | von Hand (öffnet Fenster) |
| Editor | `editor/tests` | `python -m unittest discover -s editor/tests -p "*.py"` |
| Release | `tools/package.ps1` | `verify.ps1 -Ship` |

## Java-Referenzläufe

Damit der Port die Regeln des Originals trifft, spielt `tools/java_traces.ps1` das Original selbst:
`legacy/java` wird nach `build/legacy-trace` kopiert, nur Ein-/Ausgabe wird ersetzt (Stubs für Fenster
und Audio, gesäte Zufallsströme `TraceRng.attack/enemy`, ein Thread), dann spielt `TraceMain` je Level
gesäte Zufallseingaben (Schritte, Sprung, Wechsel, Schweben, Zeitstopp, Schwerkraft). Nach jedem Takt
schreibt es einen FNV-1a-Hash über alle Fenster und die relevanten Flags. `test_traces.cpp` spielt dieselben
Eingaben durch `World` und verlangt jeden Hash gleich (114 Läufe, ~32 000 Eingaben). Der letzte Lauf je
Level beginnt mit Zeitstopp-Fähigkeit; Mutationstests haben gezeigt, dass eine geänderte Regel auffällt.
Fixes liegen in `Game` oder als Schutz, der in den Läufen nie greift — darum bleiben die Referenzläufe
eine reine Beschreibung des Originals und werden bei Fixes nicht neu gesetzt.

## Bild-Harness

`render_frames.exe` zeichnet ohne Fenster mit dem Code des Spiels: Menü-Felder (auch 150 % DPI, Log nach
drei Levels, Geheim-Finale, Abschied), das erste Bild jedes Levels, die Anordnung jedes Mehrfenster-Levels
auf einem 1920 × 1080-Bildschirm, Zeitstopp-Farben, Start-Übergang, Levelwechsel, Tod, Sieg. Je Bild ein
PNG und ein FNV-Hash in `frame_hashes.txt`; Probleme (Level startet nicht, Fenster außerhalb des
Bildschirms) stehen in `harness_report.txt`. `check_baseline.ps1` vergleicht die Hashes mit
`tests/baseline` (`-Freeze` nur auf DEVs Wort, nachdem jedes geänderte Bild angesehen wurde). GDI-Text ist
nur auf derselben Maschine pixelgleich.

## Autopilot

`GeoRush.exe --autopilot --out DIR` spielt Normal, Challenge und Geheim im echten Fenster mit echter Musik
(fast stumm): legt Ziele unter den aktiven Spieler (steht er auf einem Marker, daneben und tritt hinein),
stirbt jedes dritte Level einmal, schreibt den privaten Speicher je Levelstart und ein Bild je Level.
`RESULT: OK` heißt: alle drei Siegbildschirme erreicht, kein Level hing länger als 60 s Spielzeit. Der
Speicher schwankt nur mit dem geladenen Musikstück (etwa 8–26 MB) und wächst nicht.

## Debug-Build

`GeoRush.sln` → Debug hat geprüfte Container-Zugriffe; Tests und Autopilot laufen auch dort grün. Nach
größeren Änderungen an `World` lohnt ein Lauf: `build\x64\Debug\GeoRush.Tests.exe` aus dem Repo-Ordner.
