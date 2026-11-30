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
- **Zeitstopp (9999):** einsammeln, dann F: die Welt steht eine Weile, Strahlen werden fest, die Farben
  wechseln auf ihre Zeitstopp-Farben.
- **Geheim-Modus:** ein Geheimtor (660) im normalen Modus führt in die Geheim-Levels; dort beendet ein Tod
  den Lauf, das Menü verwürfelt seine Texte, das letzte Level zeigt den Titel in der Schrift „His toung"
  und verabschiedet sich am Ende mit einem Text in Binärschrift.
- **Tod** setzt das Level zurück (Türen und Schalter mit). Im Geheim-Modus beendet er den Lauf, im letzten
  Geheim-Level sogar ein Treffer während des Zeitstopps.

## Beim Port behobene Macken

1. **Abstürze:** Tasten und Schwerkraft liefen auf zwei Threads über dieselben Listen → ein Thread.
2. **Musik:** Seitwärtsschritt startete das Stück neu → spult 1 s vor; jedes Level hielt seine Musik im
   Speicher (~150 MB je Durchlauf) → ein Stück zur Zeit, Speicher bleibt flach.
3. **Fenster schließen** hing (`Game.join()` auf dem Swing-Thread) → schließt sofort.
4. **Zufalls-Wipe** lief nach einem Abbruch endlos → endet immer.
5. **Strahl zwischen zwei Portalen** lief endlos → nach 4 × 24 × 24 Zellen Schluss.
6. **Kein aktiver Spieler, Portal ohne Partner, alle im Ziel beim Wechseln** → definiert statt Absturz/Endlosschleife.
7. **Türen und Flags** (Schlösser, Zeitstopp-Fähigkeit, Geheimschlüssel) blieben über Level und Läufe
   hinweg stehen → werden je Level, Tod und Lauf zurückgesetzt.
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
