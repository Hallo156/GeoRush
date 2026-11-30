# Architektur kurz

> **Laden wenn:** du wissen musst, wo etwas liegt. · **Verweist auf:** `docs/design/architektur.md`

| Frage | Ort |
|---|---|
| Tile-Codes als Konstanten | `src/sim/Rules.h` (`Tile::…`, `IsPortal`, `IsAttackCode`, …) |
| Inhalte laden, Prüfregeln, Befunde | `src/sim/Content.cpp` (`LoadContent`, `CheckLevel`, `FindingsJson`) |
| Ein Takt der Welt, Spieler, Gegner, Geschosse | `src/sim/World.cpp` (`Apply`, `MovePlayer`, `DoSprite`, `Summon`, `DoProjectiles`) |
| Übergänge, Tod, Sieg, Modi, Musik-Events | `src/sim/Game.cpp` (Phasen, `AfterStep`, `StartLevel`) |
| Farben und Effekte | `src/sim/Palette.cpp`, Daten in `data/tiles.json` |
| Menütexte, Log-Einträge | `src/sim/Texts.cpp` |
| Menü-Fenster | `src/platform/menu_ui.inl` |
| Spielfenster, Gitter zeichnen, Tasten | `src/platform/game_windows.inl` |
| Autopilot | `src/platform/autopilot.inl` |
| Hauptloop, Kommandozeile | `src/platform/main.cpp` |
| Musik abspielen | `src/platform/Audio.cpp` (waveOut), `src/audio/Music.cpp` (WAV, Mischen) |
| Bild-Harness | `tools/render_frames.cpp` |
| Editor-Server / -Seite | `editor/server.py`, `editor/web/*.js` |
| Kanonisches JSON | `editor/georush_data.py` |

Datenfluss: Taste → `GameProc` → `Game::Key` → `World::Apply` → `Game::AfterStep` (Ziel, Tod, Geheimtor)
→ Events → `HandleEvents` (Musik, Log) → `SyncGameWindows` → `DrawGrid` (nur geänderte Zellen).
