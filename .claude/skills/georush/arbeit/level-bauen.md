# Level bauen, Kampagne, Musik

> **Laden wenn:** ein Level neu entsteht oder sich ändert, die Kampagne umgestellt wird, Musik zugeordnet
> wird. · **Verweist auf:** `rules.md` → R2, R11–R13, `technik/editor-api.md`, `technik/datenformate.md`

## Mit DEV im Editor

DEV startet Levelwerk per Doppelklick auf `editor\Levelwerk.bat` (ohne Konsole; ein zweiter Doppelklick
öffnet nur die Seite), Claude mit `tools\editor.ps1` (Port 8790). Jeder Bereich hat links eine Schiene, die
seine Fenster öffnet und schließt; Reiter lassen sich ziehen, andocken und schweben, „Layout zurücksetzen"
stellt den Anfang her. Levels (1): Liste nach Kampagne, „+ Neu" legt ein Level mit Rahmen,
Spieler und Ziel an. Malen: B Stift, R Rechteck (Umschalt: Rand), F Füllen, I Pipette, E Radierer; rechts
malt Leer. Fenster-Karte: „+ Fenster" für Mehrfenster-Levels, Ziehen verschiebt. Kampagne (2): Levels in
die Folgen ziehen. Der Prüfstatus oben zeigt sofort, ob das Level spielbar ist; die Befunde (Schiene, mit
Zähler) und „Zeigen" springen zur Zelle.
„▶ Spielen" (Strg+Enter) startet das Level im Spiel. Story (7): was der Würfel sagt, wenn ein Level beginnt,
etwas aufgehoben wird oder er stirbt; Texte auf Englisch, je Zeile eine Stimmung, höchstens 160 Zeichen.
Neue Bausteine: Schleudern 26–29 (in Pfeilrichtung bis zur nächsten Wand), Hover-Item 9997, Wechsel-Item 9998
(sperren die Fähigkeit im Modus bis dorthin).

## Selbst (per API)

1. Editor-Server gegen die echten Daten starten (oder gegen eine Kopie zum Ausprobieren, `technik/editor-api.md`).
2. Stand holen (`GET /api/state`), Ops als **einen** Batch mit sprechendem `reason` senden (ein Level =
   ein `put` mit `doc: {screens: [{x, y, grid}]}`, Einzelzellen per `set_cells`, Kampagne per `set_campaign`).
3. `GET /api/check` lesen: 0 Fehler; Warnungen zu diesem Level erklären oder beheben.
4. Ein neues Level muss erreichbar sein: aktiver Spieler (1), Ziel (4 oder 98) oder Geheimtor, Portale
   paarweise, jeder Schlüssel mit Tür, jeder Schalter mit Schalttür (oder einem Gegner mit `shutdown_lock`).
5. Ob es Spaß macht und lösbar ist, entscheidet DEV beim Spielen (R3) — ein spielbares Level ist nicht
   automatisch lösbar.

## Woran man scheitert

- Namen sind Dateinamen: Buchstaben, Ziffern, `_`, `-`. Umbenennen über `rename` (zieht die Kampagne mit).
- Ein Level, das in der Kampagne steht, lässt sich nur zusammen mit seiner Entfernung aus der Kampagne löschen.
- Mehr als 99 Levels in einem Modus lehnt die Prüfung ab (Zahlen-Bildschirme gehen bis 99).
- Musikdateien müssen in `data/music` liegen (WAV, 16 bit); ein Level ohne `music` spielt aus dem Pool.
- Nach Inhaltsänderungen: `run_harness.ps1` zeichnet die Level-Bilder neu — geänderte Bilder ansehen,
  Baseline nur auf DEVs Wort (R14).
