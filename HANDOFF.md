# HANDOFF – NACHTEULE

**Stand 22.12.2026:** erste Testversion zum Anhören, Branch `test/first-sound`, PR mit `test` + `hold` (nur Windows).
E-Piano in the spirit of Rhodes MK8, alles berechnet, keine Samples. Name „Rhodes“ nie im Plugin verwenden (Marke).

**Klang:** `src/Engine.h`: Hammer (nichtlinearer Kontakt, Kontaktzeit je Taste gestuft) -> Zunge (4 Biegemoden + Tonebar + Seitenebene, Verhältnisse 7,15/20,1/37,8
aus `tools/beam.py`) -> Tonabnehmer (Feld^1.5, bester Treffer aus Messung) -> Spule. Schwingweite je Anschlag wird beim Start eingemessen (14 Hammergeschwindigkeiten).
Referenzen (NICHT im Repo): jRhodes3d (CC BY 4.0, nur Messung) und eine Aufnahme eines MK8 (Stelle 0:51–1:13 nachgespielt: Ton-Pegel ~1 dB, Klangbild ~3 dB).
**Gelernt:** Röhre/Lautsprecher vor der Summe verzerren Akkorde („total übersteuert“) – weggelassen. Jede Kette mit Akkorden messen: Fremdtöne <= -35 dB.
Mitschwingen klein halten (schaukelt sich mit Pedal auf). Hammer darf nicht zu lange anliegen (sonst Dynamik-Loch um C2).

**Tests:** `ne_engine_test`, `ne_render out.png`.
**Offen:** Rückmeldung zum Klang; echte Oberfläche nach Plugin-Standard (Rauchglas, Zungen glühen bernstein); MPE, Pitchbend, halbes Pedal; User-Presets, Willkommenskarte, ?-Knopf + Manual;
SIGNATURE-Presets überarbeiten; später evtl. Bläser (BREATH). Vor dem ersten Release: Notiz mit [major].
