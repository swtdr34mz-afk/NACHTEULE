# HANDOFF – NACHTEULE

**Stand 23.12.2026:** Klang, Spielgefühl, Oberfläche abgenommen. Branch `test/first-sound`, PR #1 mit `hold`. Welcome-Karte, ?-Knopf, Manual (offline + online), Tooltips, Icon sind drin.
**Nächster Schritt:** Freigabe zum Release (Label `hold` weg → 1.0 kommt von selbst). Danach Homepage-PR (Karte, Bild, Manual) mergen und prüfen, dass Release, Karte, P0RT4L und Discord-Post da sind.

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
