# Datenformate

Alle Inhalte liegen als JSON in `data/`. Jede Datei trägt `"format"` und wird in **kanonischer Form**
geschrieben (`editor/georush_data.py`: `dumps`): sortierte Schlüssel, zwei Leerzeichen Einzug, eine Liste
aus Zahlen auf einer Zeile mit vierstellig ausgerichteten Zahlen (eine Gitterzeile pro Zeile), eine Liste
aus Texten auf einer Zeile, sonst ein Element pro Zeile, UTF-8 ohne BOM, LF. Laden und Speichern ändert
kein Byte; ein Diff zeigt nur, was sich geändert hat. Die Daten entstanden einmalig aus den `.ser`-Dateien
des Originals (`tools/convert_ser.py`, Prüfsummen in `tests/fixtures/ser_checksums.txt`).

## Dateien

| Datei | Format | Inhalt |
|---|---|---|
| `levels/<Name>.json` | `georush-level/1` | `name`, `screens: [{x, y, grid}]`, optional `music` |
| `enemies/<Name>.json` | `georush-enemy/1` | `name, code, can_fly, immune, shutdown_lock`, optional `mirror_of`, `animations: [{destroy, moves, frames}]` |
| `attacks.json` | `georush-attacks/1` | `attacks: [{code, name, life, shots: [...]}]`, optional `column: {min, max}` |
| `tiles.json` | `georush-tiles/1` | `tiles: [{code, name, kind, color, timestop?}]`, `attack_color`, `enemy_marker_color`, `unknown_color` |
| `campaign.json` | `georush-campaign/1` | `loading`, `modes: {normal, challenge, secret}`, `music: {menu, levels}` |
| `screens.json` | `georush-screens/1` | `win`, `death`, `levels_cleared`, `gg`, `digits_large[10]`, `digits_small[10]` |
| `story.json` | `georush-story/1` | `entries: [{id, when, level?, object?, lines: [{mood, text}]}]` (fehlt die Datei: keine Story) |

- **Level:** ein Fenster = ein 24 × 24-Gitter mit Versatz `x, y`; mehrere Fenster = Mehrfenster-Level (ein
  Spielfenster je Feld, angeordnet nach Versatz um die Bildschirmmitte). Der Dateiname ist der Name.
  Ohne `music` spielt ein Stück aus `campaign.music.levels`.
- **Gegner:** `frames` sind Gitter beliebiger Größe (≤ 24), `-1` ist durchsichtig. Je Takt nimmt der Gegner
  den nächsten Schritt aus `moves`; `Frozen` behält das Bild, `Stop` hält für immer, jeder andere Schritt
  zeigt das nächste Bild (Schritte ohne `Frozen` = Anzahl Bilder, mit `Stop` eins weniger). Nach dem
  letzten Bild beginnt die Animation von vorn (mit 1/4 Chance eine andere; `NoHover` wählt nach dem
  Schweben des Spielers). Schritte: `Frozen`, `Idle`, `LEFT`/`RIGHT`/`UP`/`DOWN`, die Schrägen
  `UPLEFT`/`UPRIGHT`/`DOWNLEFT`/`DOWNRIGHT`, `JustMove`/`JustMoveUP`/`JustMoveDOWN` (in Blickrichtung),
  `BigJump`, `NoHover`, `Stop`; die Schüsse eigenen (`SmallBox` …, `Rain`) nicht. `destroy`: in diese
  Animation wechseln, auch wenn kein Platz ist.
  `shutdown_lock` 1–5: der Gegner steht still, solange Schalttür 1–5 offen ist. `mirror_of`: die Bilder
  eines anderen Gegners, gespiegelt (die Datei trägt dann nur `moves`/`destroy`).
- **Angriff:** ein Sprite-Feld mit Code 2001–2199 löst sein Muster aus. Ein Schuss: `move` (Richtung,
  `SmallBox`/`MediumBox`/`LargeBox`, `Rain`), `from` (`block` am Feld, `player` beim aktiven Spieler,
  `top` oberste Reihe), `col` (`random` / `column` = die Spalte aus `column`), `dx` (±1), `jitter` (±1/±2
  beim Spieler). `life` = Lebensdauer in Takten.
- **Tile-Farbe:** eine Farbe `"#RRGGBB"` oder ein Effekt `{effect, base?, lock?, door?}` mit `rainbow`,
  `rainbow2`, `key`, `portal`, `button` (Farbe seiner Tür), `door` (Schalttür mit Schloss), `fade`,
  `enemy_trail`. `timestop` ist die Farbe im Zeitstopp; fehlt sie, ist das Tile im Zeitstopp schwarz.

## Der Code-Vertrag

Levels, Gegnerbilder und das Spiel verweisen über Zahlen aufeinander. Diese Zahlen ändern sich nie.

| Codes | Bedeutung |
|---|---|
| 0 | leer · 1 aktiver Spieler · 2 wartender Spieler · 4 Ziel |
| 5–9 / 35–39 | Schlüssel / Tür (Schlüssel n öffnet Tür n + 30) |
| 21–25 / 90–94, 70–74 | LED-Feld dunkel / leuchtend, Laserschranke |
| 26–29 | Schleuder hoch / rechts / runter / links |
| 10/11, 15/16 | Läufer rechts/links, Flieger runter/hoch |
| 19, 20 | Strahl, Todesblock |
| 30–34 | Portale (paarweise) |
| 40–45, 99 | Wände, Rand |
| 80–84 / 85–89 | Schalter / Schalttür (Schalter n öffnet Tür n + 5, solange er gehalten wird) |
| 98 | Ziel Finale (verblasst) |
| 660 / 661 / 662 | Geheimtor / verschlossenes Geheimtor / Geheimschlüssel |
| 999, 1000, 1001–1003 | Spuren (Spieler, Gegner, Strahl-Warnung) |
| 2001–2199 | Angriffsfelder in Gegnerbildern |
| 2201, 2202 | Deko (malt nur auf leere Zellen) |
| 9997 / 9998 / 9999 | Hover-Item / Wechsel-Item / Zeitstopp-Fähigkeit |
| ≤ −2 | Startfeld eines Gegners (`enemies/*.json` → `code`) |

- **Story:** `when` ist `level` (dann `level` Pflicht), `pickup` (dann `object`: Schlüssel 5–9,
  Geheimschlüssel 662, Zeitstopp 9999, Hover 9997, Wechsel 9998) oder `death`; `level` schränkt `pickup` und
  `death` auf ein Level ein. `mood` ist `normal`, `elan`, `plot` (finster planend) oder `ask` (fragend).
  Einträge für denselben Moment sprechen in Dateireihenfolge; `id` ist der Name, unter dem der Spielstand
  einen Eintrag als gehört merkt (umbenannt kommt er wieder).

## Spielstand

`Gespeicherte Spiele\PorismDIMs Studios\GeoRush\save.json` (wie ProjektZ; ohne diesen Ordner
`%LOCALAPPDATA%`), Format `georush-save/1`, sortierte Schlüssel: `levels` je **Levelname** `{cleared,
best_deaths, best_moves}`, `modes` (wie oft Normal/Challenge/Geheim durchgespielt, Geheimnis gefunden),
`settings` (`volume`, `legacy`), `story` (die gehörten Story-Einträge), `totals`. Nach Namen, damit eine umsortierte Kampagne den Fortschritt
behält. Geschrieben nach jedem geschafften Level, bei Einstellungsänderung und beim Beenden, atomar
(`.tmp` + `MoveFileExW`); ein unlesbarer Stand wird als `save.json.bak` beiseitegelegt und neu begonnen.
Unbekannte Schlüssel werden überlesen, Zahlen auf ihren Bereich begrenzt (`src/sim/Save.cpp`).
`--save DATEI` nimmt eine andere Datei, `--no-save` keine; Harness und Autopilot schreiben nie.

## Prüfung

`LoadContent` prüft beim Laden; dieselbe Prüfung gibt `GeoRush.exe --check-data` als JSON aus und nutzt
der Editor. Das JSON nennt dazu in `enemy_moves` die Schritte, die ein Gegner gehen kann (`IsEnemyMove`):
Levelwerks Moveset bietet genau diese an. **Fehler** (das Spiel startet nicht): kaputtes JSON, falsches Format oder falsche Typen,
Gitter nicht 24 × 24, Name ≠ Dateiname, Kampagne nennt fehlende Levels, mehr als 99 Levels in einem
Modus, fehlende Musikdatei, doppelte oder unbekannte Gegner-Codes, Schritte passen nicht zu den Bildern,
unbekannter Angriffs-Code in einem Gegnerbild, `mirror_of` ins Leere; in `story.json` doppelte `id`, unbekanntes
`when` oder `mood`, ein Level-Eintrag ohne Level, ein `object`, das kein Gegenstand ist, ein Eintrag ohne
Zeilen, eine leere Zeile. **Warnungen** (spielbar, aber
verdächtig): unbekannter Tile-Code, kein oder mehr als ein aktiver Spieler, kein Ziel (auch nicht in
einem Gegnerbild oder als Geheimtor), Portal ohne Partner, Schlüssel ohne Tür, Schalter ohne Tür, der
auch keinen Gegner anhält, Schalttür ohne Schalter, zwei Fenster am selben Platz; ein Story-Eintrag für ein
Level, das es nicht gibt, eine Story-Zeile über 160 Zeichen. Befunde zu einer Zelle
tragen Fenster, x und y.
