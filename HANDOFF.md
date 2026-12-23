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

## 22 December, evening: the new panel
- The first panel was turned down. Now: open lid, 73 hammers/tines/tone bars/pickups that move with every note (src/PluginEditor.cpp, `Action`), front with rendered knobs, toggle, maker's plate and amber display; the two lamps follow the vibrato left/right.
- Next: feedback on panel and sound from the second listening version; then MPE, pitch bend, half pedal, user presets, welcome card, ?-button and manual, better SIGNATURE presets. Default branch on GitHub must be switched to `main` before the first release.
- The PHASER was replaced by a REVERB (Fx.h, class Reverb; DECAY, TONE, MIX) at the end of the chain. Third listening version.
- Feedback 22 Dec, 23:30: panel liked. INIT is now the user's own setting (BELL 0, DRIVE 0.76, MID +11, HIGH +7); BELL must stay low in every preset. Fixed: chorus clicked whenever its wave wrapped, guard bit into single waves on big chords (now 1.5 ms lookahead, reported as latency), bell modes rang > 1 s in the bass and rubbed against the 7th harmonic.
- User presets: src/UserPresets.h (SAVE in the display, menu: save as, delete, open the folder); VOLUME is not stored.
- SPREAD (every tine its own place, levels only, mono unchanged); CLEAR LOW is now the lamp right of the name (CL); NIGHT SHIFT is the user's second own sound, in place of LOW LIGHT. Sound: 'wunderschoen'.
- The engine runs in blocks, four keys at once (src/Simd.h): pedal and thirty notes about 5 % of a core instead of 32 % (the pedal used to crackle on the listening version 3).
- Half pedal is in (CC 64, full range). No pitch bend and no MPE: decided 23 Dec, a Rhodes has neither. The user builds the new VELVET and NEON FOG himself; take his preset files (%APPDATA%/NACHTEULE/Presets). Next: those presets, welcome card, ?-button and manual, icon, homepage card, Mac/Linux.
- 88 keys (21..108; the panel shows 73, the outer ones move its ends). CLEAR LOW glides on a sounding key (it crackled in low octaves). NIGHT SHIFT: second set of values from the user; VELVET and NEON FOG are approved.
- SAG (lamp left of the name: off, light, medium, heavy; not part of a sound, a new instance starts with the last one): velocity curve, hammer travel (up to 27 ms for the softest key) and a level that dips and blooms (`ne::Sag`). INIT has DRIVE 0 now, everything else in it is approved. Waiting for the user's word on how SAG feels.
- SAG HEAVY is the default (user: 'wow'); the feel is approved.
