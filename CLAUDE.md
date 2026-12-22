# Notes for working on NACHTEULE (the plugin)

## Working rules (several chats work on these repos at the same time)

- Before you start: list the open PRs (`gh api repos/swtdr34mz-afk/NACHTEULE/pulls?state=open --jq '.[]|[.number,.title]'`).
  If one already covers the same topic, build on its branch instead of opening a second PR.
- Notes go only under `## Unreleased` in CHANGES.md, one point per line (`[minor]` / `[major]` for a bigger step,
  `<!-- no-announce -->` for no Discord post). Never touch VERSION: the release sets it after the merge.
- Shared code (`SwtdHelp.h` ...) lives in swtdr34mz-afk/swtd-common (the submodule `common/`); `src/Swtd*.h` forward there.
- Open the PR when the work is done and stop there: `automerge` merges it once the build is green, the release follows.
  The label `hold` keeps a PR from merging.
- Save tokens: short outputs (`--jq`, `tail`), no long logs, nothing checked twice.

## This repo
- Start with HANDOFF.md.
- `src/Engine.h` hammer, tine, pickup (73 keys, no samples, no JUCE); `src/Preamp.h` comp, drive, EQ, stereo vibrato; `src/Fx.h` chorus, phaser, delay, guard.
- Rule for the sound: measure the distortion of every chain with chords (at most -35 dB with DRIVE at 0). No tube, no speaker.
- Tests: `cmake -B build-tools -DNE_TOOLS=ON` - `ne_engine_test [dir]` (dir: writes demos), `ne_render out.png` (the panel, its tests).
- A PR with the label `test` builds Windows only (a version to listen to).
