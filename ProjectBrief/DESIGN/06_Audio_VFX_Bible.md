# Audio, Voice and VFX Bible

## Audio quality goal

Audio should make every world feel physically present and emotionally distinct. The target is a coherent, professional game mix—not merely a collection of loud effects. Every sound must have a gameplay, spatial or emotional purpose.

## Global audio architecture

- Separate buses: Master, Music, Ambience, SFX, UI, Dialogue/VO, Vehicle and Creature.
- World audio states drive environment beds, reverb, occlusion, filters, music stems and danger layers.
- Use MetaSounds for procedural/parameterized sound where suitable; use Quartz for precise music and event synchronization.
- Use attenuation, spatialization, obstruction/occlusion and environmental reverb deliberately.
- Smoothly crossfade when moving between hub, world, interiors and vehicles. Avoid all sounds cutting or restarting at a portal.
- Maintain a loudness/peak policy and test on headphones and ordinary speakers at low and normal listening levels.

## World audio identities

1. **Echoes:** canopy insects, distant birds, water, leaves, stone movement, hollow chambers, ancient mechanical resonance. Memory Vision introduces a filtered reverse motif and localized whisper-like memory textures without unintelligible dialogue clutter.
2. **Last Signal:** electrical transformer hum, rain, elevated traffic, distant announcements, data pulses, drones and tight industrial interiors. Music layers react to detection and network control.
3. **House:** low house tone, clockwork, room-specific resonance, wood expansion, soft footsteps, distant plumbing, subtly incorrect spatial reflections. Horror cues should be sparse and earned; avoid constant stingers.
4. **Wild Earth:** species-specific calls, wind, water, insects, birds, movement in brush, weather and distant herd sounds. Directionality helps track animals without making every animal a threat.
5. **Deep Blue:** suit breathing, bubbles, equipment vibration, pressure groans, low-pass underwater ambience, sonar, submarine motor, hull creaks and sudden deep-ocean silence.
6. **Train:** rail rhythm, wheel and brake textures, couplers, engine/power system, carriage movement, station PA, passenger conversation, wind through gaps and weather on the roof. Music can use rhythmic motifs from the train.
7. **Dreamwalker:** stretched/reversed source textures, airy tones, unstable pulse, spatially moving notes and intentional silence. Avoid ear-fatiguing high-frequency effects.
8. **Primeval:** insects, wind, foliage, distant herd calls, heavy footfalls, vocalizations with species identity, wing beats from pterosaurs, water, mud and predator warning behavior. Do not use the same roar for every species.

## Voice acting

- Cast original performers or use properly licensed synthetic voices.
- No celebrity imitation, voice cloning or unlicensed likeness recreation.
- Keep a voice character sheet: accent direction, emotional range, pace, mic distance, performance continuity and pronunciation list.
- Record clean dialogue with room tone and pickup notes. Edit breaths/noise tastefully, not unnaturally.
- Include subtitles for all spoken narrative and meaningful creature/companion communication cues where appropriate.
- Keep VO optional in the mix; never require voice audio to understand a clue.

## Music

Create original themes for the franchise, The Meridian, each world, key NPCs and selected emotional outcomes. Each world has a small motif family. Use adaptive stems for exploration, tension, combat, discovery, boss, resolution and transition. Music must not mask important environmental clues or dialogue.

## VFX direction

- World transitions use recognizable but restrained Meridian visual language.
- Ability VFX should communicate range, target, state, cost and cooldown.
- Use scalable VFX tiers and reduced-flash variants.
- Avoid full-screen obstruction during core gameplay.
- Keep particles, translucency and volumetric effects within performance budgets.

## Audio QA gate

No clipping, clicks, pops, broken loops, severe level jumps or broken localization timing. Critical cues must remain audible in a normal mix. Check spatial position, attenuation, reverb, occlusion, crossfades, low-volume playback and subtitle behavior.
