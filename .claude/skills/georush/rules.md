# Regeln — gelten in jeder GeoRush-Aufgabe

> **Laden wenn:** immer. · **Verweist auf:** `CLAUDE.md`, `docs/design/*.md`

Jede Regel steht nur hier. Eine Ablaufdatei, die eine Regel verschärft, sagt das ausdrücklich.

## A. Mit DEV

- **R1 Freigaben sind ausdrücklich.** „ok", „mach", „go" sind Freigaben; „danke" nicht. Commit und Push nur
  auf DEVs Wort für genau diesen Commit, auf dem aktuellen Branch; nie `reset`, `rebase`, `--force`.
- **R2 Geschmack zeigen, nicht beschreiben.** Fragen, die etwas zeigen oder vorspielen müssen (Farben,
  Looks, Animationen, Musik, UI-Varianten), gehen über `/umfrage:seite`; danach den Exporttext abwarten und
  alte Umfrage-Medien aufräumen (`umfrage.py aufraeumen`).
- **R3 Spielgefühl urteilt DEV.** Balance und „fühlt sich gut an" misst kein Werkzeug; nichts dazu behaupten.
- **R4 Kein Scope-Wachstum.** Genau das Bestellte; „wenn wir schon dabei sind" entscheidet DEV.

## B. Code

- **R5 Regeln bleiben rein.** `src/sim`, `src/view` und `src/audio` ohne `<windows.h>`, Uhr, Threads,
  Dateischreiben. Zeit nur über `Game::Update(ms)` und `Animator::Observe(game, ms)`, Eingaben nur über
  `Game::Key`; die Regeln lesen nie aus `src/view`.
- **R6 Ein Thread.** Nichts in der Plattform ruft die Welt aus einem anderen Thread; der Audio-Thread
  berührt nur `MusicTrack` unter seiner Critical Section.
- **R7 Erst rot, dann grün.** Neues Verhalten und jeder Fix beginnen mit einem Test, der ohne die Änderung
  fehlschlägt; den roten Lauf gesehen haben.
- **R8 Keine Warnung.** `/W3 /WX`; eine Warnung wird an der Stelle behoben, nicht unterdrückt.
- **R9 Erst suchen, dann bauen.** Vorhandene Helfer (`Game`, `World`, `Palette`, `georush_data`, Test-
  Helfer wie `DropOnto`) wiederverwenden statt daneben neu bauen.
- **R10 Ein Build zur Zeit.** Die Skripte teilen `build\obj`; parallel nur Läufe, nie zwei Builds.
- **R19 Tiefe stimmt.** Was in die Tiefe ragt (nach oben rechts, Kabinettprojektion), liegt hinter den
  Fronten der Blöcke und wird von einer Wand daneben verdeckt — nie darüber gezeichnet. Neues mit Tiefe
  kommt in `DrawLook` vor die Fronten (Schritt 6) oder nutzt `g_depth`; nach den Fronten nur, was wirklich
  davor liegt. Jedes neue Objekt bekommt eine Zeile in der `look:`-Prüfung „Depth“ (`render_frames.cpp`),
  und sein Bild wird an einer Wand angesehen (DEV, nach dem Schleuder-Hologramm vor der Wand).

## C. Inhalte und Referenzen

- **R11 Codes sind Vertrag.** Tile-, Gegner- und Angriffs-Codes nie umnummerieren (Tabelle:
  `docs/design/datenformate.md`).
- **R12 Kanonisch schreiben.** Inhalte nur über Levelwerk, seine API oder `georush_data.save` — nie per
  Hand umformatiert, nie mit einem anderen JSON-Writer. UTF-8 ohne BOM, LF.
- **R13 Eine Regelquelle.** Was spielbar ist, prüft nur die C++-Prüfung (`--check-data`); keine zweite
  Prüfung in Python oder JS nachbauen.
- **R14 Referenzen nur auf DEVs Wort.** `tests/golden` beschreibt das Java-Original und ändert sich bei
  Fixes nicht; `tests/baseline` wird erst eingefroren, wenn jedes geänderte Bild angesehen ist und DEV es sagt.
- **R15 `legacy/java` ist Referenz.** Nicht bauen, nicht ändern; nur `java_traces.ps1` kopiert es nach `build/`.

## D. Prüfen und Abschluss

- **R16 Ansehen statt annehmen.** Gezeichnetes gilt erst als richtig, wenn die Bilder angesehen sind;
  Editor-Änderungen erst, wenn sie im Browser durchgeklickt sind (gegen eine Kopie der Daten, siehe
  `technik/editor-api.md`).
- **R17 Echte Fenster ankündigen.** `--autopilot` und `--play` öffnen Fenster mit Musik auf DEVs Desktop:
  vorher sagen, danach eigene Prozesse beenden.
- **R18 Ehrlich berichten.** Was nicht lief oder nicht geprüft ist, steht im Bericht als offen.
