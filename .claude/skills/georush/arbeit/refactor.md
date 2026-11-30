# Aufräumen und umbauen

> **Laden wenn:** Code lesbarer, kürzer oder schneller werden soll, ohne dass sich Verhalten ändert. ·
> **Verweist auf:** `rules.md` → R4, R5, R9, R14, `pruefen/*`

1. **Netz zuerst:** `run_tests.ps1` grün, `run_harness.ps1` gelaufen, Baseline aktuell (oder die Hash-Liste
   des letzten Laufs als Vergleich gesichert). Ein Umbau ändert keinen Referenzlauf und kein Bild.
2. **Kleine Schritte**, je Schritt Tests; bei `World` nach jedem Schritt alle 114 Referenzläufe.
3. **Grenzen halten:** Regeln bleiben in `src/sim` (R5); die `.inl`-Reihenfolge bleibt; `World` bleibt ein
   getreuer Port — „schöner" heißt nicht „anders rechnen".
4. **Messen statt glauben** bei Geschwindigkeit: vorher/nachher mit derselben Messung (z. B. Zeit für
   `run_tests.ps1 -Filter trace` oder den Harness-Lauf), Zahlen im Bericht.
5. **Ende:** `verify.ps1 -Auto` → `all OK`, `check_baseline.ps1` → 0 Unterschiede.

Toter Code: der alte Java-Code liegt in `legacy/java` und bleibt (R15). Im C++-Code gibt es keinen
„für später"-Code; was nichts aufruft, kommt weg.
