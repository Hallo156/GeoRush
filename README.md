# GeoRush

Ein kleines Gitter-Jump'n'Run: blaue Würfel auf einem 24 × 24-Feld, ein Ziel, Schlüssel und Türen,
Portale, Schalter, Gegner mit Angriffen, Levels über mehrere Fenster — und ein geheimer Modus.
20 Levels Normal, 15 Challenge, 3 geheime.

Ursprünglich ein Semesterprojekt in Java/Swing (liegt als Referenz in `legacy/java/`), jetzt neu in
C++17 mit Win32 + GDI, ohne Fremd-Bibliotheken, mit einem Editor für alle Inhalte.

## Spielen

Release-Zip entpacken (`tools\package.ps1` baut es) und `GeoRush.exe` starten — Windows 10 oder neuer,
nichts zu installieren. Der Ordner `data` bleibt neben der exe.

Steuerung (empfohlen): **A/D** oder Mausrad seitwärts · **W/Leertaste** springen · **Umschalt** schweben ·
**1–9** oder **C/X** Würfel wechseln · **F** Zeitstopp (sobald eingesammelt). Unter *Options* gibt es die
alte Steuerung (nur Leertaste und Mausrad). Jeder Seitwärtsschritt spult die Musik eine Sekunde vor.

Der Fortschritt speichert sich nach jedem geschafften Level selbst, unter
`Gespeicherte Spiele\PorismDIMs Studios\GeoRush`. *Levels* zeigt alle geschafften und das nächste
offene Level von Normal und Challenge; *Play* macht dort weiter, wo du aufgehört hast.

## Bauen

Visual Studio 2022 (C++), PowerShell:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1        # build\bin\GeoRush.exe
powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1    # Tests inkl. Java-Referenzläufe
powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -All  # alles, auch das Release-Paket
```

Oder `GeoRush.sln` öffnen (Debug · Dev · Release).

## Inhalte bearbeiten: Levelwerk

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\editor.ps1
```

Öffnet den Editor im Browser: Levels malen (auch Mehrfenster-Levels), Kampagne ordnen, Gegner und ihre
Animationen zeichnen, Angriffe, Farben und Musik einstellen. Jede Änderung ist sofort gespeichert und
rückgängig zu machen; das Spiel prüft die Inhalte live und „▶ Spielen" startet ein Level direkt.
Mehr: `editor/README.md`.

## Aufbau

| Ordner | Inhalt |
|---|---|
| `src/sim` | Spielregeln, Inhalte laden und prüfen (ohne Windows) |
| `src/audio` | Musik (WAV) |
| `src/platform` | Fenster, Menü, Zeichnen, Ton, Hauptloop |
| `data` | Levels, Gegner, Angriffe, Farben, Kampagne als JSON; Musik, Schrift, Icon |
| `editor` | Levelwerk (Python-Server + Browser-Seite) |
| `tests` | Unit-Tests, Java-Referenzläufe, Bild-Baseline |
| `tools` | Build-, Prüf- und Paketskripte, Bild-Harness |
| `docs/design` | Warum was wie gebaut ist |
| `legacy/java` | das Java-Original (Referenz, wird nicht gebaut) |
