# Architektur

## Schichten

| Schicht | Ordner | Darf | Darf nicht |
|---|---|---|---|
| Regeln | `src/sim` | rechnen, Inhalte laden und prüfen | Windows, Uhr, Threads, Dateien schreiben |
| Look | `src/view` | das Spiel lesen, Übergänge und Figuren daraus machen | Windows, Uhr, in die Regeln schreiben |
| Musik ohne Gerät | `src/audio` | WAV lesen, mischen, vorspulen, den Klang des Einspiels rechnen | Windows |
| Plattform | `src/platform` | Fenster, GDI, waveOut, Tastatur, Datei-Suche | Spielregeln |

`Game` ist die einzige Tür zwischen Plattform und Regeln: `Init(content, seed)`, `Start(mode)` /
`StartAt(mode, level)`, `Key(key)`, `Update(ms)`, `View()` (was die Fenster zeigen), `Color(code)`,
`TakeEvents()` (Musik, Log-Einträge, Spielende). Die Plattform zeichnet, was `View()` sagt, und spielt,
was die Events sagen — sie entscheidet nichts.

Zwischen `View()` und dem Bild steht `src/view` (`Animator`): es sieht das Spiel nach jedem Takt
(`Observe(game, ms)`), vergleicht mit dem letzten Bild und macht daraus ein `FrameLook` je Fenster —
Zellen mit Übergang, Figuren mit Weg, Effekte, die Rückwand. Die Regeln lesen nie daraus, darum ändert der
Look keinen Referenzlauf; sein eigener Zufall (Portal-Wege, Funken) ist vom Zufall der Regeln getrennt.

## Ein Thread

Das Original lief auf zwei Threads (Swing-Tasten und eine Schwerkraft-Schleife), die dieselben Listen
ohne Absicherung änderten — daher die zufälligen Abstürze. Jetzt läuft alles im Hauptloop: Nachrichten
abholen → `Update(ms)` → Events behandeln → `g_look.Observe` → Fenster abgleichen → `FrameSleep` (60 Hz). Eine Taste ist ein
Takt der Welt; Schwerkraft ist ein Takt alle 303 ms. Nur der waveOut-Mischthread läuft daneben und
berührt nur die Musikdaten (unter einer Critical Section).

## Eine Übersetzungseinheit

`main.cpp` bindet in fester Reihenfolge `menu_ui.inl` → `game_windows.inl` → `autopilot.inl` ein. Damit
teilen sie die gemeinsamen Zustände ohne Header-Geflecht. `tools/render_frames.cpp` definiert
`GEORUSH_HEADLESS` und bindet `main.cpp` ein: es bekommt alle Zeichenfunktionen, aber nicht `wWinMain`,
`HandleEvents` und `StopGame` (die liefert es selbst). So zeichnen Harness und Spiel mit demselben Code.

## Determinismus

Zufall kommt aus `JavaRandom` (bitgleich zu `java.util.Random`), getrennt nach Zweck: `rngAttack`
(Angriffe), `rngEnemy` (Gegner-Animationen), `fx_` (Übergänge, Musikwahl, Farben) und `g_menuRng`
(Menü-Verwürfeln). Mit gleichem Startwert und gleichen Eingaben entsteht dieselbe Welt — darauf beruhen
die Java-Referenzläufe (`docs/design/tests.md`).

## Daten zur Laufzeit

`GeoRush.exe` sucht `data/` neben sich, sonst bis zu sechs Ordner darüber (ein Build in `build\x64\Dev`
findet die Daten des Repos), oder nimmt `--data`. Das Original las aus dem Arbeitsverzeichnis, eine
Verknüpfung mit anderem „Ausführen in" fand nichts. Inhalte mit Fehlern starten das Spiel nicht: eine
Meldung nennt Datei und Fehler, statt still Ersatzwerte zu nehmen.

## Wichtige Typen

- `Content` (Content.h): alles aus `data/`, geprüft. `LoadContent` sammelt `Finding`s (Fehler, Warnung,
  Datei, Fenster, x, y); `FindingsJson` gibt sie für `--check-data` und den Editor aus.
- `World` (World.h): Karten, Spieler, Läufer, Mehrfeld-Gegner, Marker (Portale, Schalter), Geschosse,
  Angriffsfelder; `Apply(Input)` ist ein Takt. Port von `FieldGen.moveActive` und den Entity-Klassen.
- `Game` (Game.h): Phasen `Idle · Wipe · NumberWait · NumberShow · Reveal · Playing · Dying · Win · Over`.
- `Palette`: Farbeffekte (Regenbogen, Blinken, Pulsieren, Verblassen) mit eigenem Takt.
- `Animator`, `FrameLook` (view/Look.h): der Look; `Look::` hält die festen Zahlen aus DEVs Wahl (Tiefe,
  Rundung, Figurentiefe, Stauchen), die Animator und Zeichnen teilen.
- `Splash::At` (view/Splash.h): die Uhr des Einspiels vor dem Menü; sie landet auf den zwei Schlägen des
  Klangs (`Sting::kRiseMs`, `kBellMs` in audio/Sting.h), damit Bild und Ton nicht auseinanderlaufen.
