# Gegner, Angriffe, Farben

> **Laden wenn:** ein Gegner, eine Animation, ein Angriffsmuster oder eine Tile-Farbe neu entsteht oder sich
> ändert. · **Verweist auf:** `rules.md` → R2, R11–R13, `technik/datenformate.md`

## Gegner

- Editor, Bereich Gegner (3): Sprite je Bild malen (rechts = durchsichtig, −1), Zeitleiste: „+ Bild"
  verdoppelt, ◀ ▶ verschiebt, „+ Animation"; Leertaste spielt ab. Bewegungsfolge als Klartext-Schritte.
- Schritte und Bilder müssen passen: Schritte ohne „warten" (`Frozen`) = Anzahl Bilder; endet die Folge mit
  „anhalten" (`Stop`), eins weniger. Sonst ist es ein Fehler der Prüfung.
- Ein neuer Gegner bekommt den nächsten freien Code (≤ −2); im Level steht dieser Code auf dem Startfeld.
  Codes nie ändern (R11) — Levels verweisen darauf.
- `mirror_of` spart doppelte Bilder (EyeR spiegelt Eye); gemalt wird nur im Original.
- `shutdown_lock` n: der Gegner hält an, solange Schalttür n offen ist — ein Schalter n ist dann auch ohne
  eigene Tür sinnvoll.

## Angriffe

- Ein Angriff wird durch ein Feld 2001–2199 in einem Gegnerbild ausgelöst. Bereich Angriffe (4): Name,
  Lebensdauer, Schüsse (Bahn, Start, Spalte, Versatz, Streuung); die Skizze zeigt die Richtung, die genaue
  Bahn rechnet das Spiel. „Benutzt von" nennt die Gegner, deren Bilder den Code tragen.
- Neue Bahn-Arten oder Startpunkte brauchen Code in `World::Summon`/`DoProjectiles` und einen Test (R7);
  dann `MoveKind` + JSON-Namen in `Content.cpp` und die Auswahl in `editor/web/attacks.js` ergänzen.

## Farben

- Bereich Tiles & Farben (5): Name, Gruppe, Farbe/Effekt, Zeitstopp-Farbe je Code; Vorschau mit einem Level.
- Farb- und Look-Fragen an DEV über `/umfrage:seite` mit Bildern der Varianten (R2): Bilder aus
  `run_harness.ps1` oder Editor-Screenshots.
- Ein neuer Effekt braucht `ColorEffect` + `Palette::Spec` (C++), die Darstellung in `editor/web/colors.js`
  und ein Harness-Bild.
