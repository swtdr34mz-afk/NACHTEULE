# HANDOFF – NACHTEULE

**Stand 24.12.2026:** 1.1 ist freigegeben (PR #2): DECAY und NOISE wirken über den ganzen Reglerweg (`decayOf`, `noiseOf`, `clickOf` in Engine.h). Projekte und eigene Sounds aus 1.0 werden beim Laden umgerechnet (`fromBefore`, Projekt `curve` 2, Sound `format` 2); aufgezeichnete Automation nicht.
**Nächster Schritt:** nichts Festes, Rückmeldungen abwarten. Änderungen auf neuem Branch von `main`, Notizen unter `## Unreleased`. Nicht von Hand in FL Studio, Cubase oder auf einem echten Mac geprüft (nur automatische Tests).

**Entschieden**
- Name „Rhodes“ nie im Plugin (Marke), nur „in the spirit of“ auf Karte/Manual. Keine Samples, keine Röhre, kein Lautsprecher.
- INIT = Startwerte (DRIVE 0, BELL 0, SPREAD 35), SAG ab Werk HEAVY. BELL in allen Presets niedrig. Presets INIT, VELVET, NEON FOG, NIGHT SHIFT sind abgenommen.
- Kein Pitch Bend, kein MPE. Halbpedal ja. SAG und VOLUME gehören nicht zum Sound.
- Rechte Lampe CL = CLEAR LOW, linke Lampe SAG.

**Technik**
- `src/Engine.h` rechnet blockweise vier Tasten zugleich (`src/Simd.h`); 88 Tasten, das Panel zeigt 73. `Preamp.h` (COMP, DRIVE, EQ, Vibrato, `Sag`), `Fx.h` (Chorus, Delay, Reverb, Schutz mit 1,5 ms Vorausschau = gemeldete Latenz).
- Werte und Texte: `shownAs` in PluginProcessor.cpp. Tooltips/Manual kommen aus der Homepage (`tools/manuals/content.py`, dann tips.py und mantext.py), nicht hier ändern.
- Eigene Sounds: Dokumente/swtdr34mz/NACHTEULE/Presets.

**Gelernt (jeweils mit Test)**
- Chorus: zweite Welle braucht eigene Uhr (Klick bei jedem Umlauf). Schutz am Ausgang nie ohne Vorausschau. CLEAR LOW auf klingender Taste gleiten lassen. Dämpferwerte unter 1e-6 auf 0 (Denormals = 6-fache Last).
- Glocken-Moden im Bass kurz und leise halten, sie reiben am 7. Oberton. Akkorde immer mitmessen: Fremdtöne ≤ −35 dB bei DRIVE 0.

**Offen:** Section Zoom fehlt (Fenster ist frei skalierbar); evtl. später Bläser-Schicht.
