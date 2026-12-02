# Zeichnen und Musik

## Fenster

- **Menü** (`menu_ui.inl`): 760 × 480 Design-Einheiten (× DPI, beim Vergrößern mitskaliert), links
  PLAY/LEVELS/OPTIONS/ABOUT (Tasten 1–4) und EXIT, rechts die offene Seite: PLAY (je Modus Fortschritt,
  START/CONTINUE/FROM 01, Log), LEVELS (Levelauswahl als Kacheln mit Vorschau des ersten Fensters),
  OPTIONS (Steuerung, Lautstärke in 20 Blöcken, Fortschritt löschen), ABOUT (Text, Summen aus dem
  Spielstand). Bahnschrift, eine Akzentfarbe Cyan wie die Spielfiguren (Umfrage 1); der Look des Spiels
  (Umfrage 23): hinter allem die Rückwand des Spiels, stark abgedunkelt (`BackWall`, ein leerer Raum mit
  Decke, Boden und dem Würfel unten rechts); jeder Kasten ein dunkler Block mit Tiefe (`Box` über
  `MenuSlab`), der gewählte cyan; vor GEORUSH die Story-Figur, atmend und blinzelnd; unter der Maus fließen
  Hologramm-Streifen durch den Knopf (an den Nav-Knöpfen kommen und gehen sie in 140 ms); eine neue Seite
  poppt in 420 ms Zelle für Zelle auf, die alte schrumpft weg (`TurnPop`); das Log ist eine Konsole, Neues
  tippt sich (9 ms je Zeichen) und ein Cursor blinkt; Level-Vorschauen im Spiel-Look (`MenuLevelPicture`,
  einmal gezeichnet und skaliert, in den Farben ihres eigenen Spiels); Fortschritt und Lautstärke als
  LED-Felder. Selbst gezeichnet in einen DIB-Puffer mit eigener Uhr (`MenuTick`): bewegt sich nur die Figur,
  wird nur sie neu gezeichnet (`DrawMenuFigure`), sonst das ganze Menü etwa 25-mal je Sekunde; große Blöcke
  rechnen nur ihren Rand pro Pixel. Klickflächen aus der letzten Zeichnung (`g_menu.hits`); Textfelder
  zeigen ganze Zeilen und scrollen zeilenweise. Im Geheim-Finale der Titel in „His toung" (`data/font/his-toung.ttf`, privat
  geladen mit `AddFontResourceEx`).
- **Einspiel** (Umfragen 24 und 25): bei jedem Start vor dem Menü das Zeichen von PorismDIMs Studios wie
  in ProjektZ, an derselben Stelle, gleich groß und mit demselben Umriss (dessen `DrawSplashMark` /
  `SplashLockup` / `RenderSplash`, Maße im Koordinatensystem des Logos, `SplashMap`): drei Kästchen liegen
  aufeinander, während die Karte mit dem steigenden Ton einblendet, springen auf den Glockenschlag
  (+12 % in 0,1 s) und fächern sich in 0,36 s auf, ein Licht kommt dahinter auf; nach 3,5 s (Ausblenden
  0,54 s) poppt das ganze Menü auf (`TurnPop` über das ganze Fenster) und die Menümusik beginnt. Eine
  Taste oder ein Klick überspringt es; `--play` und der Autopilot zeigen es nicht. DEVs Wahl: die
  Kästchen als Blöcke des Spiels wie die Knöpfe im Menü (runde Ecken, Tiefe nach oben rechts, jeder Block
  ganz vor dem nächsten gezeichnet, Umfrage 25); vorne der Block als Spielerwürfel (Cyan, das Visier schaut
  umher, ab der Glocke geradeaus, blinzelt einmal), hinten dunkelgrau, links das Raster von Levelwerk,
  rechts Hologramm-Streifen, die wie die Tiefe nach oben rechts laufen („/“, anders als im Menü);
  „PorismDIMs“ über „STUDIOS“ in
  Blöcken des Spiels (5 × 7, Tiefe hinter den Fronten), Porism weiß, DIMs cyan, STUDIOS grau. Die Uhr
  ist rein (`view/Splash`: `Splash::At(ms)` → Deckkraft, Licht, Auffächern, Sprung), gezeichnet von
  `DrawSplash` (`game_windows.inl`), gestartet und beendet vom Menü (`MenuSplashStart`/`End`).
- **Spielfenster** (`game_windows.inl`): ein Hauptfenster (Quadrat, zwei Drittel der Bildschirmhöhe, auf
  ganze Zellen gerundet) oder je Fenster eines Mehrfenster-Levels eines. `MultiPlacement` rechnet die
  Anordnung wie `GameFrame.setPlannedHeight/setLocationS` (kleiner, je mehr Reihen) und rückt den Block
  auf den Bildschirm; das Harness zeichnet dieselbe Anordnung.
- Per-Monitor-DPI v2; `WM_DPICHANGED` übernimmt das vorgeschlagene Rechteck.

## Zeichnen

Jedes Fenster hat einen 32-bpp-DIB (`Surface`) und zeigt ihn mit einem `BitBlt`. Zelle = Höhe / 24,
Swing-Grau neben dem Gitter. `RenderWin` holt je Fenster `g_look.Frame(...)` und zeichnet mit `DrawLook`
neu, sobald sich dessen Hash (`HashLook`) ändert. Farben liefert `Game::Color(code)` aus `Palette` und
`tiles.json`.

Der Look ist DEVs Wahl aus den Umfrage-Runden, fest eingebaut (Zahlen in `Look::`, keine Schalter):

- **Tiefe:** Kabinettprojektion, die Blöcke stehen 1,6 Drittel einer Zelle nach oben rechts heraus
  (`DepthPx`); die Zellen, die nicht herausstehen, sind die Rückwand eine Blocktiefe dahinter. Ein
  Tiefenpuffer (`g_depth`) entscheidet je Pixel, welche Fläche am nächsten liegt — so verdecken Wände, was
  hinter ihnen steht, auch Figuren, die zurückstehen. Was in die Tiefe ragt, liegt hinter den Fronten der
  Blöcke: `DrawLook` zeichnet Gegenstände, Figuren, Ziele, LED-Felder, Portale, Schleudern, Laser und
  Schalter vor den Fronten (Schritt 6), die verdecken, was davon über die eigene Zelle nach oben rechts
  hinausragt; danach kommt nur, was wirklich davor liegt (Linse, Effekte, Story). Die `look:`-Prüfung
  „Depth“ stellt jedes Objekt neben eine Wand und verlangt, dass deren Front unverändert bleibt.
- **Karte eckig, Figuren rund:** Kartenblöcke bleiben Quadrate mit dünner Fuge; was sich bewegt,
  Gegenstände und Objekte haben runde Ecken und leicht gerundete Kanten (`RoundAll`). Figuren, Gegenstände
  und Konstrukte stehen eine halbe Blocktiefe tief in der Mitte (`FigureDepth`).
- **Konstrukte** (Gegner aus vielen Zellen) runden nur an ihren Außenkanten; wo ihre Zellen sich treffen,
  bleibt alles eckig mit einer Haarlinie (`Shape::joins`, `RoundFront`).
- **Bewegung:** der Spieler staucht und streckt sich, wippt nach dem Landen und neigt sich in
  Seitwärtsschritte; Läufer ziehen einen schmaler und blasser werdenden Schweif; Mehrfeld-Gegner gleiten.
  Wartende Spieler sind Stein mit leuchtenden Adern: der Stein wächst vom Boden her, beim Erwachen
  bekommt er Risse und platzt ab; nur der aktive trägt das Visier.
- **Zellen** wachsen in den Übergängen aus ihrer Mitte (`Pop`) und blenden im Spiel über (`Fade`);
  Schaltertüren flimmern weg (`Dissolve`).
- **Objekte:** Ziele als Wirbel in die Wand mit einer Linse um sich, Portale als Drahtwürfel mit zufälligem
  Weg hinein (gedehnt, gedreht, in Pixeln), Schalter als flackerndes Hologramm, LED-Felder als Platte,
  deren Licht als Prisma aus ihrem Parallelogramm steigt, oben vom selben Parallelogramm geschlossen
  (Umfrage 23), Gegenstände als funkelnde Würfel.
- **Schweben** (Umfrage 16): der aktive Spieler hebt sich auf ein Lichtkissen, wippt, Ringe sinken weg,
  sein Schatten liegt am Boden (`HoverUnder`).
- **Gegner** (Umfragen 16–18): Läufer und Flieger tragen zwei Augen mit böser Braue, die in Laufrichtung
  schauen und blinzeln (`EnemyEyes`); Konstrukte atmen ganz leicht (`Look::kConstructBreath`, 1 %), ihre
  tödlichen Zellen glühen (`HazardGlow`). Ein Strahler ist schwarz, solange er wartet, gelb beim Laden und rot
  vom Schuss, bis sein Strahl weg ist; er zeigt alle seine Zellen, auch wo sein Schuss beginnt.
- **Strahlen** (Umfragen 16–18): die Warnung ist ein Hologramm über den ganzen Strahl mit Blocktiefe,
  Streifen fließen vom Strahler weg, je Stufe schneller und röter (`BeamHolograms`, vor den Fronten, die es
  verdecken); die Wand bleibt frei. Der Einschlag ist Glut mit heißem Kern und Schein (`BeamStrike`).
- **Fähigkeits-Items** (Umfrage 21): das Hover-Item ein hellblauer Würfel auf einem Lichtkissen, das
  Wechsel-Item zwei kleine Figuren (aktiv und wartend), die sich umkreisen; hat der Lauf die Fähigkeit,
  zeigen sie sich weiß wie der Zeitstopp.
- **Schleuder** (Umfrage 22, A): ein Hologramm-Block in ihrer Farbe mit Kanten und Tiefe, Pfeilspitzen
  laufen in ihrer Richtung durch ihn hindurch (`Launcher`).
- **Schleuder-Flug:** ein Flug ist ein schneller Zug (wie ein Schritt, nicht wie ein Portal, höchstens
  280 ms) über den Weg, den `World::flights` festhält: um die Ecken, wo eine Schleuder umlenkt, nie quer
  hinüber; Nachbilder bleiben entlang des Wegs stehen und verblassen. Ein Portal unterwegs macht daraus den
  Sprung durchs Portal.
- **Story** (Umfragen 16–20): unten im Fenster des aktiven Spielers eine weiße Blitz-Blase (beide Seiten
  knicken in der Mitte gleich nach innen und außen, die Spitze geht vom rechten Knick zum Würfel), daneben
  der Würfel als eckiger Wackelpudding in seiner Stimmung (`PoseAt`, nahtlose Zyklen): normal atmend und
  blinzelnd; Elan gestreckt, das Kinn vor (hintere obere Kante 15 % tiefer), die Vorderseite oben und unten
  nach hinten gerollt, Funken; finster geduckt mit schmalem Schlitz; fragend mit hochgezogener Ecke und
  Punkten. Die Wörter tippen sich (`Game::CurrentStory`), ein Dreieck blinkt, wenn eine Taste weiterblättert.
- **Rückwand:** aus dem Level gebaute Deko (`MakeBackdrop`: Muster, Paneele, Rohre, Sockelleiste,
  Lichter, Akzentfarben aus dem Level); die Paneele sind Fenster in eine Halle, die sich mit dem Spieler
  verschiebt (Parallaxe). Sie blendet mit dem Level ein und liegt nie auf den Fronten.

## Musik

- `src/audio/Music`: liest WAV (PCM 16 bit, auch `WAVE_FORMAT_EXTENSIBLE`, überspringt `JUNK`/`LIST`),
  mischt mit Lautstärke (Regler 0–100 → Faktor 0,01–0,99 wie im Original), schleift und spult vor.
- `src/platform/Audio.cpp`: ein waveOut-Thread mit 4 Puffern à 2048 Frames (`CALLBACK_EVENT`), öffnet das
  Gerät je Stückformat neu, ohne Gerät stumm statt Absturz. `Audio::Play` ersetzt das Stück (das alte
  wird freigegeben), `SkipForward(1.0)` bei jedem Seitwärtsschritt.
- **Klang des Einspiels** (`src/audio/Sting`): der Klang von ProjektZ (dessen `SFX_LOGO`) Ton für Ton
  nachgerechnet: ein tiefer Grund, eine gefilterte Quinte steigt bis 1,15 s, ab 1,25 s die Glocke, darüber
  ein Echo; 2,4 s, so laut wie die Menümusik (RMS gemessen). Das Bild landet auf denselben zwei Zahlen
  (`Sting::kRiseMs`, `kBellMs`). `Audio::PlayOnce` spielt ihn einmal (`MusicTrack` ohne Schleife), danach
  Stille bis zur Menümusik. **Vorläufig** (DEV, Umfrage 24): wahrscheinlich ändern, sobald der Spielklang
  insgesamt überarbeitet wird.
- Das Menü spielt `campaign.music.menu`; ein Level sein `music` oder ein Stück aus dem Zufallspool; der
  Geheim-Modus schweigt.
