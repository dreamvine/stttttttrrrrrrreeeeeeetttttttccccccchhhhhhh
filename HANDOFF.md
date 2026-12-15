# Stretch It handoff — PR 3

## This PR
[PR 3 — Stretch It UI](https://github.com/dreamvine/stttttttrrrrrrreeeeeeetttttttccccccchhhhhhh/pull/3) (`cursor/stretch-it-ui-57cf`)

Contains:
- Contract Stretch It editor (replaces the generic parameter view)
- Recording controls: Load / Play / Live Input / Save Result (file I/O off the audio thread)
- Light white / off-white modular theme with dark type and calm slate accents (no dark theme)
- Stretch, window size, Freeze, Core, Texture, Filter, Spectrum, presets, global Bypass
- One non-scrolling view; Texture / Filter can collapse
- Parameter IDs and DSP unchanged

Open size: **1180 × 740** (resize down to 1040 × 680). Preview captures: agent store `media/ui-light/`.

Base branch: `cursor/auv2-engine-16e0` (engine from PR 1).

## Known gaps
- A further control-size pass was started and then stopped; knobs / hit targets may still feel small in Logic.
- A Mac host may still have an older dark “inspired” AU build installed — rebuild `StretchIt_AU` from this branch before judging the light UI in Logic.
- This Linux environment cannot rebuild the Audio Unit or open Logic; Mac checks remain on the PR description.

## Related PRs
- [PR 1 — AUv2 engine and spectral modules](https://github.com/dreamvine/stttttttrrrrrrreeeeeeetttttttccccccchhhhhhh/pull/1)
- [PR 2 — DSP tests and post-build auval script](https://github.com/dreamvine/stttttttrrrrrrreeeeeeetttttttccccccchhhhhhh/pull/2)
