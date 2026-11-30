# Zeichnen und Musik

## Fenster

- **Menü** (`menu_ui.inl`): 600 × 400 (× DPI), schwarz mit weißen Rahmen wie das Original: links
  Game!/Options/About/Exit, rechts Titel, Text mit Bildlauf, darunter Normal/Challenge bzw.
  Legacy/Recommended und auf Options der Lautstärke-Regler. Selbst gezeichnet in einen DIB-Puffer,
  Maße in 1/96 Zoll (`S()`), Schrift Arial; im Geheim-Finale der Titel in „His toung"
  (`data/font/his-toung.ttf`, privat geladen mit `AddFontResourceEx`).
- **Spielfenster** (`game_windows.inl`): ein Hauptfenster (Quadrat, zwei Drittel der Bildschirmhöhe, auf
  ganze Zellen gerundet) oder je Fenster eines Mehrfenster-Levels eines. `MultiPlacement` rechnet die
  Anordnung wie `GameFrame.setPlannedHeight/setLocationS` (kleiner, je mehr Reihen) und rückt den Block
  auf den Bildschirm; das Harness zeichnet dieselbe Anordnung.
- Per-Monitor-DPI v2; `WM_DPICHANGED` übernimmt das vorgeschlagene Rechteck.

## Zeichnen

Jedes Fenster hat einen 32-bpp-DIB (`Surface`) und zeigt ihn mit einem `BitBlt`. Das Gitter: Zelle =
Höhe / 24, gefülltes Quadrat mit schwarzem Rand, Swing-Grau neben dem Gitter. Neu gezeichnet werden nur
Zellen, deren Farbe sich änderte (`GameWin::colors`), und nur dieser Bereich wird invalidiert — das
Original malte jedes Mal alles. Farben liefert `Game::Color(code)` aus `Palette` und `tiles.json`.

## Musik

- `src/audio/Music`: liest WAV (PCM 16 bit, auch `WAVE_FORMAT_EXTENSIBLE`, überspringt `JUNK`/`LIST`),
  mischt mit Lautstärke (Regler 0–100 → Faktor 0,01–0,99 wie im Original), schleift und spult vor.
- `src/platform/Audio.cpp`: ein waveOut-Thread mit 4 Puffern à 2048 Frames (`CALLBACK_EVENT`), öffnet das
  Gerät je Stückformat neu, ohne Gerät stumm statt Absturz. `Audio::Play` ersetzt das Stück (das alte
  wird freigegeben), `SkipForward(1.0)` bei jedem Seitwärtsschritt.
- Das Menü spielt `campaign.music.menu`; ein Level sein `music` oder ein Stück aus dem Zufallspool; der
  Geheim-Modus schweigt.
