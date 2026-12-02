# Spielregeln

Die Regeln sind ein getreuer Port des Java-Originals (`FieldGen.moveActive` und die Entity-Klassen); die
Java-Referenzläufe halten sie fest (`docs/design/tests.md`). Was hier als **Fix** steht, ist eine bewusste
Abweichung vom Original.

## Takt

- Jede Eingabe ist ein Takt der Welt: Spieler bewegen, Gegner, Geschosse, Angriffsfelder, Marker neu setzen.
- Schwerkraft ist ein Takt alle **303 ms** (drei Durchläufe der 101-ms-Schleife des Originals).
- Übergänge laufen außerhalb der Welt: Wipe (Zelle je 2,5 ms; Zeilen, Zufall oder Spirale), Zahl
  (500 ms warten, 1000 ms zeigen), Aufdecken (24 × 50 ms, nur bei einem Fenster), Tod (25 Schritte à 10 ms,
  ein wachsendes Quadrat aus Todesblöcken), Sieg (Phasen à 500 ms: WIN blinkt, dann Levels und Tode).
  Farben ticken während dieser Phasen alle 50 ms.

## Steuerung

| Empfohlen | Legacy (Leertaste + Mausrad) |
|---|---|
| A/D oder Rad: seitwärts · W/Leertaste: springen · Umschalt: schweben · 1–9, C/X: Spieler wechseln · F: Zeitstopp | Leertaste springt; zweite Leertaste binnen 202 ms schaltet auf Wechseln, dann wählt das Rad den Spieler |

Jeder Seitwärtsschritt spult die Musik 1 s vor (am Ende von vorn).

## Elemente

- **Spieler:** mehrere Würfel, einer aktiv (1), die anderen warten (2). Erreicht der aktive das Ziel,
  wechselt die Steuerung zum nächsten; stehen alle im Ziel, ist das Level geschafft.
- **Schlüssel/Türen, Schalter/Schalttüren, Portale** wie im Code-Vertrag (`datenformate.md`). Ein Schalter
  öffnet seine Schalttür, solange etwas auf ihm steht; ein Gegner mit `shutdown_lock` steht dann still.
- **Gegner:** Läufer und Flieger (10/11, 15/16) und Mehrfeld-Gegner aus `enemies/` mit Animationen und
  Angriffsfeldern. Berührung mit Rot (Gegner, Todesblock, Strahl, Angriff) tötet — außer im Ziel.
- **Schräge Schritte eines Mehrfeld-Gegners** (`UPLEFT` …, neu gegenüber dem Original, wo nur Geschosse
  schräg gingen): erst seitwärts (an einer Wand dreht er um wie bei `LEFT`/`RIGHT`), dann hoch oder runter;
  ein schräger Schritt nach oben zählt wie `UP` als Sprung (im nächsten Takt fällt er nicht).
- **Zeitstopp (9999):** einsammeln, dann F: die Welt steht eine Weile, Strahlen werden fest, die Farben
  wechseln auf ihre Zeitstopp-Farben.
- **LED-Felder (21–25, leuchtend 90–94) und Laserschranken (70–74)** (DEV): ein Spieler darauf lässt das
  Feld leuchten; leuchten alle einer Gruppe, verschwinden die Schranken dieser Gruppe auf allen Fenstern; ein
  Tod bringt beides zurück. Sie werden jeden Takt neu gezeichnet wie Portale, damit Spuren sie nicht verdecken.
- **Hover-Item (9997) und Wechsel-Item (9998)** (DEV, nicht im Original): Schweben (Umschalt) und Wechseln
  von Hand (1–9, C/X, Legacy: Doppelsprung + Rad) gibt es erst, wenn das Item eingesammelt ist; dann für
  den Lauf, wie den Zeitstopp. Liegt das Item in keinem Level eines Modus, gibt es die Fähigkeit dort von
  Anfang an — darum spielen alle Levels ohne diese Items wie vorher und die Referenzläufe bleiben gleich
  (`World::hoverAble`/`switchAble` zählen im `StateHash` nur, solange gesperrt). Erreicht eine Figur das
  Ziel, geht die Steuerung auch ohne Wechsel-Item an die nächste.
- **Schleuder (26 hoch, 27 rechts, 28 runter, 29 links)** (DEV): wer ihre Zelle betritt (laufen, springen,
  fallen), fliegt im selben Takt in ihre Richtung bis vor die nächste Wand, einen anderen Spieler oder den
  Fensterrand, wie sehr schnelles Laufen: Unterwegs wird eingesammelt, Rot tötet, das Ziel beendet den Flug,
  ein Portal schickt ihn vom Partner aus weiter, eine andere Schleuder lenkt um. Ein laufender Sprung endet;
  danach wirkt die Schwerkraft. Schleudern bleiben liegen (jeden Takt neu gezeichnet wie LED-Felder); Läufer
  und Geschosse kommen nicht hinein. Zwei, die sich gegenseitig zurückschicken, geben nach 4 × 24 × 24 Zellen auf.
- **Story** (DEV, `data/story.json`): ein Eintrag spricht, wenn sein Level beginnt, sein Gegenstand
  aufgehoben wird oder der Würfel stirbt (überall oder in einem Level), Zeile für Zeile, je Zeile in einer
  Stimmung. Solange er spricht, steht das Spiel (Phase `story`: keine Schwerkraft, keine Gegner, der
  Zeitstopp läuft nicht ab); eine Taste tippt die Zeile fertig, dann blättert sie weiter; Tasten in den
  ersten 250 ms einer Zeile zählen nicht (ein gehaltener Schritt überspringt nichts). Jeder Eintrag kommt
  einmal je Spielstand (`save.json` → `story`, „Fortschritt löschen" bringt ihn zurück); im Testlauf aus
  Levelwerk einmal je Lauf und ohne Merken. Nur das Spiel schaltet die Story ein (`Game::storyOn`); Tests,
  Harness und Autopilot spielen ohne.
- **Geheim-Modus:** ein Geheimtor (660) außerhalb des Geheim-Modus (ThePriestsAreComing) führt in die Geheim-Levels; dort beendet ein Tod
  den Lauf, das Menü verwürfelt seine Texte, das letzte Level zeigt den Titel in der Schrift „His toung"
  und verabschiedet sich am Ende mit einem Text in Binärschrift.
- **Tod** setzt das Level zurück (Türen und Schalter mit). Im Geheim-Modus beendet er den Lauf, im letzten
  Geheim-Level sogar ein Treffer während des Zeitstopps.

## Fortschritt und Levelauswahl

- Ein Level der Levelauswahl ist offen, wenn es das erste seines Modus ist oder das davor geschafft ist;
  die Geheim-Levels stehen nie darin (`LevelOpen`). CONTINUE startet beim ersten offenen, noch nicht
  geschafften Level, sind alle geschafft, von vorn (`ContinueIndex`). Test-Läufe aus dem Editor zählen nicht.
- Wer mitten im Modus einsteigt (Levelauswahl, CONTINUE), bekommt jede Fähigkeit, die ein früheres Level
  dieses Modus austeilt — heute der Zeitstopp (9999) aus ANewHope für Challenge 11–15 und den Weg in den
  Geheim-Modus (`Game::StartAt`, `TimeStopBefore`). Ein Test-Lauf spielt ein Level so wie seine Kampagne.

## Beim Port behobene Macken

1. **Abstürze:** Tasten und Schwerkraft liefen auf zwei Threads über dieselben Listen → ein Thread.
2. **Musik:** Seitwärtsschritt startete das Stück neu → spult 1 s vor; jedes Level hielt seine Musik im
   Speicher (~150 MB je Durchlauf) → ein Stück zur Zeit, Speicher bleibt flach.
3. **Fenster schließen** hing (`Game.join()` auf dem Swing-Thread) → schließt sofort.
4. **Zufalls-Wipe** lief nach einem Abbruch endlos → endet immer.
5. **Strahl zwischen zwei Portalen** lief endlos → nach 4 × 24 × 24 Zellen Schluss.
6. **Kein aktiver Spieler, Portal ohne Partner, alle im Ziel beim Wechseln** → definiert statt Absturz/Endlosschleife.
7. **Türen und Flags** blieben über Level und Läufe hinweg stehen → Schlösser gelten je Level und Tod,
   Zeitstopp-Fähigkeit und Geheimschlüssel je Lauf.
8. **Farben:** verschlossene Schalttüren wurden im Zeitstopp grau → behalten ihre Farbe; Portale drifteten
   ins Weiß → pulsieren zwischen zwei Farben; das Finale-Ziel verblasste je Zelle statt je Takt.
9. **Tempo** hing an einer 2-ms-Schleife → alle Übergänge sind zeitbasiert.
10. **Eingaben während Übergängen** veränderten das nächste Level → werden verworfen, bis es steht.
11. **Log:** der letzte Level eines Modus stand doppelt im Log, und nur bei offenem „Game!"-Feld → einmal, immer.
12. **Geheim-Ausgang im letzten Level** las hinter das Listenende → beendet den Modus.
13. **Zahlen-Bildschirme** waren 20 fertige Bilder → entstehen aus den Ziffern, bis 99 Levels je Modus.
14. **Mehrfenster-Levels** schoben die oberste Fensterreihe über den Bildschirmrand → der Block rückt so
    weit nach unten, dass jede Titelleiste greifbar bleibt.
15. **Datenordner** relativ zum Arbeitsverzeichnis → relativ zur exe.
