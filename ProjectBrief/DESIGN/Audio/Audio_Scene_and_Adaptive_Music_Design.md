# Detailed Audio Scene Design and Adaptive Music Plan

## Quality target
Audio should be a premium part of the world design, not a set of loud stock effects. The player should be able to infer space, material, distance, danger and emotional context from sound. Each world needs a layered soundscape with near/mid/far elements, authored transitions, meaningful silence, clean dialogue and music that reacts without becoming noisy.

## Global mix architecture
Create separate buses/groups for Master, Music, Ambience, SFX, UI, Dialogue/VO, Vehicle and Creature. Include user sliders and a master limiter policy. Use MetaSounds for parameterized/procedural layers where justified and Quartz for musical synchronization. Use attenuation, spatialization, occlusion, obstruction and environmental reverb deliberately.

### Core mix rules
- Dialogue must remain intelligible at normal and low playback levels.
- Gameplay-critical cues must not be masked by music, weather or ambience.
- No clipping, clicks, broken loops, harsh transients or accidental level jumps.
- Avoid sudden loud jump-scare spikes.
- Test headphones, ordinary stereo speakers and reduced-volume listening.
- Support subtitles for dialogue and important narrative audio.
- Provide sliders for music, ambience, SFX, UI, dialogue and vehicle/creature channels.
- Use ducking only when a clear priority requires it; avoid constant pumping.

## World audio scene recipes

### The Meridian
- **Near:** player cloth, footsteps, device interface, nearby NPCs.
- **Mid:** ventilation, low machinery, gate mechanisms, workshop tools, soft crowd/crew life.
- **Far:** deep structural resonance, distant gate pulses, interstitial wind-like bed.
- **Music:** main Meridian motif with restrained harmonic changes as wings restore.
- **Transition:** gate-specific tone begins before portal activation; crossfade ambience and music through a short low-pass/space change; restore full destination mix after arrival.

### Echoes of the Forgotten
- **Near:** insects, leaf movement, footsteps on stone/soil, water drips, equipment handling.
- **Mid:** bird calls, stream flow, vines/branches, stone mechanisms.
- **Far:** canopy wind, waterfall, distant animal call, hollow chamber resonance.
- **Ability cue:** reversed tonal breath and localized transient detail; no unintelligible whisper wall.
- **Music:** sparse organic percussion, sustained wood/stone textures and a discovery motif.

### Last Signal
- **Near:** rain droplets, footsteps on wet asphalt/metal, jacket/gear, terminal taps, hack interface.
- **Mid:** transformer hum, drones, automated doors, transit movement, PA announcements.
- **Far:** traffic wash, city wind, distant alarms, signal broadcast fragments.
- **Adaptive layers:** low pulse at suspicion; tighter rhythm during detection; release when line of sight breaks or the player escapes.
- **Music:** electronic but restrained; distinguish alarm tone from score.

### The House That Remembers
- **Near:** wood floor creak, fabric, handle clicks, breath and object inspection.
- **Mid:** clock, plumbing, distant room movement, radiator/pipe resonance.
- **Far:** house tone, wind around windows, faint building settling.
- **Spatial mechanic:** room-state changes alter reflections and stereo image gently; avoid disorienting movement.
- **Music:** rare, small motif fragments; use silence and room tone to create tension.

### Wild Earth
- **Near:** grass/brush movement, boot steps by surface, close insects, equipment handling.
- **Mid:** stream, birds, wind in trees, animal calls.
- **Far:** distant herd, thunder, valley wind, waterfall.
- **Behavioral audio:** calls vary with distance and urgency; use directionality to suggest location, not perfect tracking.
- **Music:** organic instrumental family with exploration and habitat-restoration variants.

### Project Deep Blue
- **Near:** breathing/regulator, bubbles, suit movement, tether, equipment vibration.
- **Mid:** submersible motor, sonar return, underwater creature movement, structure creaks.
- **Far:** low ocean bed, pressure groans, distant biological pulses.
- **Mix:** underwater filtering should be intentional and consistent. Avoid excessive low-frequency energy that overwhelms small speakers.
- **Music:** sustained low/soft textures with open intervals; allow real silence during deep exploration.

### The Last Train Home
- **Near:** interior footsteps, seat/fabric movement, control clicks, passenger voices.
- **Mid:** wheels, carriage vibration, coupling, engine/power hum, brakes.
- **Far:** station PA, weather on roof, wind, rail echo in tunnels.
- **Adaptive layers:** cadence shifts with train speed; brake and switch cues are distinct; interior mix is damped compared with exterior.
- **Music:** rhythmic motif loosely tied to rail cadence, without masking mechanical feedback or conversation.

### Dreamwalker
- **Near:** stable anchor tones, hand interactions, step/land response.
- **Mid:** airy harmonics, spatially moving notes, rule-change transitions.
- **Far:** dream sea wash, distant choral-like textures (originally performed/created), suspended resonance.
- **Comfort:** avoid intense pitch sweeps, sudden phase tricks and constant high-frequency energy. Provide motion/audio comfort options.
- **Music:** adaptive harmonic shifts linked to gravity/time/geometry rules.

### Primeval: The Lost Kingdom
- **Near:** mud/fern movement, breath, equipment, camera trap clicks, close small animals.
- **Mid:** herd calls, water, insects, foliage movement, dinosaur footfalls.
- **Far:** wind, valley ambience, distant species-specific calls, pterosaur wing beats.
- **Predator telegraph:** small evidence cues become stronger as danger increases: branch displacement, footstep rhythm, calls, herd alarm. Avoid one generic roar cue.
- **Music:** restrained natural-history tension and wonder; preserve space for animal audio.

## Voice acting and dialogue production
- Use original performers or correctly licensed synthetic voice services.
- Do not imitate celebrities or clone a real person without permission and rights.
- Create a voice sheet for each character: accent direction, emotional range, pace, mic distance, performance energy and pronunciation list.
- Record dry dialogue plus room tone; keep pickup notes and take IDs.
- Edit noise and breaths carefully; do not make speech sound unnaturally gated.
- Keep dialogue optional in the mix; subtitles and logs preserve clue comprehension.
- Use localized subtitle timing and safe margins. Store voice file IDs in dialogue data, not hardcoded paths in UI.

## Music production brief
Create original themes for the franchise, The Meridian, each of the eight worlds, key supporting characters, key world abilities, boss/guardian encounters and endings. Each world has a compact motif family that can be rearranged into exploration, tension, combat, discovery, resolution and transition stems. The music system should be authored around intensity/area/state parameters and tested for seamless crossfades.

## Deliverable and QA matrix
For each audio asset record: stable ID, category, world, source/creator, license, sample rate, bit depth, channel layout, loudness target, loop points, distance/attenuation profile, bus, tags, subtitles/caption need, localization status and test scene. Run loop seam checks, peak/clipping checks, spatial position checks, occlusion checks, low-volume dialogue checks and cross-world transition checks.
