# HANDOFF – NACHTEULE

**Stand 30.12.2026:** Branch `brighter-treble` als Testversion, wartet auf Freigabe. 1.2 freigegeben (hohe Tasten ab C5 sanfter, `TK`/`TV` in `Engine.h`), 1.1 brachte DECAY und NOISE mit mehr Weg (`decayOf`, `noiseOf`, `clickOf`); Projekte und eigene Sounds aus 1.0 werden beim Laden umgerechnet (`fromBefore`, Projekt `curve` 2, Sound `format` 2), aufgezeichnete Automation nicht.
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
- VIBRATO ist ein Tremolo (beide Seiten gleich), kein Panning. So gewollt, nicht zurückbauen.
- Hohe Tasten (`TK`/`TV` in `Engine.h`): 1.0/1.1 zu scharf (INIT +13 dB über dem mittleren C, gehörrichtig), 1.2 bis 1.4 zu dumpf (VELVET, NEON FOG, NIGHT SHIFT bis -5 dB). Jetzt etwa 3 dB unter 1.1. Immer mit ALLEN vier Presets messen, nicht nur mit INIT.
- Chorus: zweite Welle braucht eigene Uhr (Klick bei jedem Umlauf). Schutz am Ausgang nie ohne Vorausschau. CLEAR LOW auf klingender Taste gleiten lassen. Dämpferwerte unter 1e-6 auf 0 (Denormals = 6-fache Last).
- Glocken-Moden im Bass kurz und leise halten, sie reiben am 7. Oberton. Akkorde immer mitmessen: Fremdtöne ≤ −35 dB bei DRIVE 0.

**Offen:** Section Zoom fehlt (Fenster ist frei skalierbar); evtl. später Bläser-Schicht.

- MTS-ESP (24.12.2026): `swtd::Tuning tuning` in the processor, the engines read `tuned[key]` in semitones all the time. Check: target `TuningTest` (`-DSWTD_STANDARD=ON`, needs /usr/local/lib/libMTS.so, see build.yml). Not checked by hand: M1CR0 and this plugin together in a DAW.
