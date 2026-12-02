# Editor „Levelwerk"

Bedienung und API stehen in `editor/README.md`. Hier das Warum.

- **Server + Seite statt Desktop-Programm:** Python-Standardbibliothek und HTML/JS ohne Build — nichts zu
  installieren, Canvas reicht für 24 × 24-Gitter, und dieselbe API nutzen Seite, Tests und Claude.
- **Eine Änderungsbahn:** alles läuft über `POST /api/ops`. Ein Batch landet ganz oder gar nicht (erst auf
  einer Kopie im Speicher angewendet, dann alle Dateien über Temp-Dateien ersetzt; scheitert eine, gehen
  die schon ersetzten zurück). So gibt es keine halben Stände, und jede Änderung ist ein benannter Schritt.
- **Konflikte statt Überschreiben:** jeder Batch nennt den Hash des Stands, den die Seite gesehen hat.
  Weicht der Stand ab (Git-Checkout, zweiter Tab, Handarbeit), lädt die Seite neu.
- **Historie außerhalb von Git:** `editor/history/` hält je Schritt Vorher/Nachher der Dateien; Undo prüft,
  dass die Dateien noch so sind, wie der Schritt sie hinterließ.
- **Eine Regelquelle:** der Server lehnt nur ab, was die Dateien zerbräche (Form, Namen, Verweise). Ob ein
  Level spielbar ist, sagt die C++-Prüfung (`--check-data`), die der Editor nach jeder Änderung abfragt und
  als Status-Punkte und Befunde zeigt; „Zeigen" springt zur gemeldeten Zelle.
- **Striche in Reihe:** Änderungen gehen nacheinander hinaus (`api.js` → Warteschlange); die Werkzeuge
  rechnen mit dem sichtbaren Stand inklusive noch unterwegs befindlicher Striche — sonst ginge ein schnell
  folgendes Füllen gegen einen veralteten Stand.
- **Moveset folgt dem Spiel:** welche Schritte ein Gegner gehen kann, sagt die Prüfung (`enemy_moves`); die
  Seite gibt ihnen nur Zeichen und Worte. Die Abläufe aller Figuren (ihre Schrittfolgen, jede einmal) lassen
  sich in eine Animation setzen oder zu einer neuen machen.
- **Schritte und Bilder bleiben passend:** jeder Schritt außer `Frozen`/`Stop` zeigt das nächste Bild.
  Einsetzen legt darum Kopien des Bildes an dieser Stelle dazu, Entfernen nimmt solche Kopien (ein Bild wie
  das vor ihm, das letzte wie das erste) wieder weg — nie ein gemaltes Bild; bleibt eins zu viel, meldet
  es die Prüfung. Ein Spiegelbild (`mirror_of`) hat die Bilder seiner Quelle: dort gehen nur Änderungen,
  die keine Bilder mehr oder weniger brauchen.
- **Story:** ein Bereich (7) mit den Einträgen in Dateireihenfolge (↑/↓ ordnet, denn Einträge für
  denselben Moment sprechen in dieser Reihenfolge), Auslöser, Level, Gegenstand und Zeilen mit Stimmung und
  Zeichenzähler; die Vorschau zeichnet Blase und Würfel ungefähr wie das Spiel. Ob ein Eintrag passt, sagt
  die Prüfung des Spiels; „Im Spiel testen" startet sein Level im Testlauf, wo die Story jedes Mal kommt.
- **Aussehen:** Farbvariablen wie Rigwerk (dunkel Standard, hell per `data-theme`), Bereichsleiste mit
  Status-Punkt und Einzeiler, Tasten 1–7. Die Kacheln zeigen die Spielfarben plus eine kleine Marke für
  Bewegtes (Regenbogen-Ziel, Schlüssel, Portale, Schalter, Schalttür-Nummer, Gegner-Kürzel, Angriffe).
