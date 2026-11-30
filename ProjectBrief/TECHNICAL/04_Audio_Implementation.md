# Unreal Audio Implementation Plan

## Audio buses

Create master and category buses for Music, Ambience, SFX, UI, Dialogue, Vehicle and Creature. Expose player settings and persist them. Use a consistent loudness/peak workflow for source editing and in-engine mix.

## World audio state

Each world has a data-driven audio-state definition containing:
- ambience layers and volume ranges;
- music state/stem set;
- reverb/volume settings;
- low-pass/high-pass or underwater filtering rules;
- danger/tension parameters;
- localized emitter groups;
- transition fade timing;
- subtitle/VO cues where relevant.

## Implementation tools

- MetaSounds for parameterized/procedural sounds and variation.
- Quartz for tempo/event synchronization where timing precision matters.
- Audio Modulation for dynamic control where supported by the installed engine branch.
- Attenuation/spatialization/occlusion/reverb for spatial sources.
- Audio concurrency limits for repeated creature/ambience sounds.

## Source asset intake

Every audio source must have a documented source URL, creator, license, download date, allowed uses, attribution requirement, edit history and approval state in `Docs/AUDIO_REGISTER.csv`. Do not train AI models on audio unless the exact license expressly permits it. The Sonniss 2026 license explicitly prohibits AI/ML training with its licensed sound effects.

## Voice pipeline

Script → casting/permission → scratch recording clearly marked placeholder → final performance → editing/noise treatment → loudness consistency → subtitles/timing → in-game contextual test → localization review. No unlicensed voice cloning or celebrity imitation.

## Listening tests

Test: headphones; ordinary desktop speakers; low volume; dialogue-heavy; combat-heavy; underwater filtering; portal transitions; long loop duration; subtitle/VO sync; master/category slider behavior.
