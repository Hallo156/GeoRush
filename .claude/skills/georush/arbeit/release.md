# Release

> **Laden wenn:** eine neue Version gebaut oder weitergegeben wird. · **Verweist auf:** `rules.md` → R1, R14, R18

1. Version in `src/platform/version.h` setzen (einzige Stelle; `.rc` und Zip lesen sie).
2. `verify.ps1 -All`: Tests, Inhalte, Harness + Baseline, Editor, Java-Referenz, Paket.
3. `package.ps1` prüft selbst: nur `user32/gdi32/kernel32/winmm` importiert (statische CRT, nichts zu
   installieren), Inhalte 0 Fehler, das entpackte Zip findet aus einem fremden Ordner gestartet seine Daten.
   Ergebnis: `build\release\GeoRush\` und `build\release\GeoRush-<version>.zip`.
4. Einmal von Hand: das Zip entpacken, `GeoRush.exe` starten, Menü, ein Level, Musik, Fenster schließen.
5. Bericht an DEV mit Version, Zip-Größe, Prüfergebnissen. Taggen, committen, hochladen nur auf DEVs Wort (R1).
