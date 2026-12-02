# Tests und Referenzläufe

> **Laden wenn:** ein Test entsteht, ein Referenzlauf abweicht, Regeln von `World` sich ändern sollen. ·
> **Verweist auf:** `rules.md` → R7, R14, `docs/design/tests.md`

## Unit-Tests

- Rahmen: `tests/Test.h` (`TEST`, `CHECK`, `CHECK_EQ`), Läufer `tests/TestMain.cpp` (`--filter`, `--verbose`),
  Dateien `tests/test_*.cpp`. Neue Datei = automatisch dabei (`run_tests.ps1` und `GeoRush.Tests.vcxproj`
  sammeln per Muster).
- Tests laufen mit dem Repo als Arbeitsordner; Pfade über `RepoPath("data")`.
- Fixtures für kaputte Inhalte: `tests/fixtures/broken_data` (mit `georush_data.save` schreiben).

## Java-Referenzläufe

- `tests/golden/<modus>_<nr>_<Level>.trace`: je Lauf Startwert, Zeitstopp-Flag, Eingaben und der Hash nach
  jedem Takt, erzeugt vom Java-Original (`tools/java_traces.ps1`, Details `docs/design/tests.md`).
- **Weicht ein Lauf ab**, ist der Port falsch, nicht die Referenz. `test_traces` nennt Datei, Lauf und
  Takt; den Takt im Test nachspielen und mit dem Java-Code in `legacy/java/src` vergleichen.
- **Regeln absichtlich ändern** (DEVs Wunsch, kein Port-Fix): die Änderung in `Game` oder hinter einem
  Schalter halten, sodass die Referenzläufe gleich bleiben; geht das nicht, DEV fragen, ob die betroffenen
  Läufe ausgenommen oder neu gesetzt werden (R14) — nie still neu erzeugen.
- `java_traces.ps1 -Check` erzeugt alles neu in `build\` und vergleicht: zeigt, dass Referenz und
  Erzeugung zusammenpassen (braucht das JDK, `javac` im PATH).

## Wann was

| Änderung | mindestens |
|---|---|
| `World`, `Rules.h` | `run_tests.ps1` (alle Referenzläufe), Debug-Build-Tests |
| `Game`, `Palette`, `Texts` | `run_tests.ps1`, `run_harness.ps1` |
| `Content` (Lader/Prüfung) | `run_tests.ps1`, `GeoRush.exe --check-data` auf `data/` |
| `src/view` (Look) | `run_tests.ps1 -Filter look`, `run_harness.ps1` (LookChecks), Bilder ansehen |
| `src/audio` | `run_tests.ps1 -Filter music`, einmal hören |
