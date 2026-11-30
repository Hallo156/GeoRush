# GeoRush – das Java-Original (Referenz, wird nicht gebaut)

Der ursprüngliche Java-17/Swing-Code mit seinen `.ser`-Leveldateien, unverändert aufbewahrt.

- **Wozu noch:** `tools/java_traces.ps1` kopiert diesen Ordner nach `build/legacy-trace`, ersetzt nur Fenster,
  Ton und Zufall durch Stubs und spielt damit die Referenzläufe in `tests/golden`, an denen die C++-Fassung
  Takt für Takt gemessen wird. Die Inhalte in `data/` entstanden einmalig aus `data/` hier
  (`tools/convert_ser.py`).
- **Nicht** bauen, nicht ändern, nicht ausliefern. Neue Arbeit geschieht in `src/`, `data/` und `editor/`.
