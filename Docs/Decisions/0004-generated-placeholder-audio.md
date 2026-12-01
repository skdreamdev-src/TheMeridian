# 0004 — Generated placeholder audio and the world-audio runtime

- **Date:** 2026-11-30
- **Made by:** Claude Code under the owner's instruction "complete this project end to end by yourself" (decision 0002). The owner can override any part.
- **Why:** The slice had audio states with no sounds, so the audio pipeline (portal crossfade, bus sliders, cues) could not run. Downloading libraries needs licence review, and buying needs owner approval. Sounds synthesised inside the repository have neither problem and unblock the pipeline now.

## Decisions
| # | Decision | Detail |
|---|---|---|
| A1 | **Placeholder sounds are synthesised by a script in the repository.** | `Tools/Audio/generate_placeholder_audio.py` (numpy, seeded, deterministic) writes 10 WAVs (48 kHz, 16-bit) and a manifest to `SourceArt/Audio/Generated/`:<br>• three seamless loops: hub bed, Meridian theme, Echoes canopy bed;<br>• four interface cues;<br>• two Memory Vision cues;<br>• a gate-travel cue.<br>Recipes follow `ProjectBrief/DESIGN/Audio/Audio_Scene_and_Adaptive_Music_Design.md`. Nothing is sampled or downloaded. |
| A2 | **New licence category "Project-original".** | Made inside this repository. Its provenance is the generating tool, which `SourceURL` must name and which must exist; no `Docs/Licenses/` file is needed. `validate_registers.py` enforces this (with self-test cases). The generator owns the `GEN-AUD-*` rows of `Docs/AUDIO_REGISTER.csv`. |
| A3 | **They stay placeholders until a person has listened.** | Status `NEEDS_REVIEW` until listening tests on headphones and speakers (CLAUDE.md audio quality gate). The generator checks seams, clipping, DC offset and silent edges, and I inspected spectrograms; nobody has heard them. Replace them with recorded or licensed sound, or approve them. |
| A4 | **The import is part of the content build.** | `-run=MeridianBuildContent` imports sounds whose source file hash changed (`MeridianAudioImport`). Loops get `bLooping` and `PlayWhenSilent` virtualization, so a layer fading in from silence keeps its position. |
| A5 | **The world-audio runtime is `UMeridianAudioSubsystem`.** | • Each world's audio state plays as persistent 2D layers driven by `FMeridianAudioCrossfader`.<br>• **Portal travel starts the crossfade when the gate opens** (`OnTravelStarted`); the map that loads afterwards continues it.<br>• Layers in both states (the Meridian theme) never restart.<br>• A map opened directly starts its state in `AMeridianGameMode::BeginPlay`.<br>• The profile's bus sliders are applied every frame. |
| A6 | **Interface cues follow feedback kinds.** | `PushMessage` now carries `EMeridianFeedbackKind`:<br>• Positive (objective/quest progress) → chime;<br>• Refusal ("Not yet", locked gate) → soft refusal;<br>• Saved → tick;<br>• Info → silent.<br>Other cues: a successful interaction or dialogue advance clicks; abilities play their own Activate/Fail sounds; gate travel plays the gate cue. The same cue twice within 0.15 s plays once. |
| A7 | **Headless audio verification uses `-DeterministicAudio`.** | The engine's non-realtime renderer creates and mixes real audio components without sending sound to the speakers. The autoplay therefore checks real components on this RDP machine without playing anything aloud. `RunAutoplay.ps1 -NoSound` checks the no-device path. |
| A8 | **The content build saves only assets the spec actually changed.** | Each existing asset is compared property by property before it is saved, because every save rewrites the bytes and would churn Git LFS. |

## What this does not settle
- **Real sound design:** recorded or licensed ambience, Foley, music stems and voice. MetaSounds/Quartz layers, spatialised 3D sources, occlusion and reverb zones, and loudness measured in LUFS.
- **Listening review** of every placeholder (the owner, or D1).
- **Last Signal (W02)** has no audio state yet. The content validator warns about it, which is expected until W02 is built.
