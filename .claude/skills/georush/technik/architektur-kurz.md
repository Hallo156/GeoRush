# Architektur kurz

> **Laden wenn:** du wissen musst, wo etwas liegt. · **Verweist auf:** `docs/design/architektur.md`

| Frage | Ort |
|---|---|
| Tile-Codes als Konstanten | `src/sim/Rules.h` (`Tile::…`, `IsPortal`, `IsAttackCode`, …) |
| Inhalte laden, Prüfregeln, Befunde | `src/sim/Content.cpp` (`LoadContent`, `CheckLevel`, `FindingsJson`) |
| Ein Takt der Welt, Spieler, Gegner, Geschosse | `src/sim/World.cpp` (`Apply`, `MovePlayer`, `DoSprite`, `Summon`, `DoProjectiles`) |
| Übergänge, Tod, Sieg, Modi, Musik-Events, Story-Phase | `src/sim/Game.cpp` (Phasen, `AfterStep`, `StartLevel`, `QueueStory`, `AbleAt`) |
| Story-Daten und ihre Prüfung | `data/story.json`, `src/sim/Content.cpp` (`LoadStoryText`) |
| Die Story-Figur (Stimmungen als Posen) | `src/view/Story.cpp` (`PoseAt`) |
| Farben und Effekte | `src/sim/Palette.cpp`, Daten in `data/tiles.json` |
| Menütexte, Log-Einträge | `src/sim/Texts.cpp` |
| Menü-Fenster, Levelauswahl, Stil (`g_style`) | `src/platform/menu_ui.inl` |
| Einspiel vor dem Menü: Uhr, Klang, Zeichnen, Ablauf | `src/view/Splash.cpp`, `src/audio/Sting.cpp`, `game_windows.inl` (`DrawSplash`), `menu_ui.inl` (`MenuSplashStart`) |
| Spielstand: Format, Fortschritt, welche Levels offen sind | `src/sim/Save.cpp`; Pfad und Schreiben in `src/platform/main.cpp` (`DefaultSavePath`, `WriteSave`) |
| Look: Übergänge, Figuren, Effekte, Rückwand-Deko, feste Look-Zahlen (`Look::`) | `src/view/Look.cpp` (`Animator::Observe`, `Frame`, `MakeBackdrop`) |
| Spielfenster, Look zeichnen (Tiefe, Rundung, Objekte), Tasten | `src/platform/game_windows.inl` (`DrawLook`, `RenderWin`) |
| Autopilot | `src/platform/autopilot.inl` |
| Hauptloop, Kommandozeile | `src/platform/main.cpp` |
| Musik abspielen | `src/platform/Audio.cpp` (waveOut), `src/audio/Music.cpp` (WAV, Mischen) |
| Bild-Harness | `tools/render_frames.cpp` |
| Editor-Server / -Seite | `editor/server.py`, `editor/web/*.js` |
| Kanonisches JSON | `editor/georush_data.py` |

Datenfluss: Taste → `GameProc` → `Game::Key` → `World::Apply` → `Game::AfterStep` (Ziel, Tod, Geheimtor)
→ Events → `HandleEvents` (Musik, Log) → `g_look.Observe` → `SyncGameWindows` → `RenderWin` →
`DrawLook` (nur wenn sich das Bild ändert).
