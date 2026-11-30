# Hub Design — The Meridian

## Function
The Meridian is the persistent, interstitial home base between the eight worlds. It is not a simple menu room. It must support mission selection, travel gates, research, upgrade stations, archive/journal review, character conversations, equipment preparation and visible progression.

## Spatial layout
1. **Arrival Concourse:** spawn/return space; immediately readable central vista.
2. **Eight-Gate Rotunda:** eight monumental gate positions arranged around an obvious centerline. Locked gates are visibly damaged/inactive rather than hidden.
3. **Navigation Gallery:** map table, world-state board and mission selection.
4. **Workshop:** gear upgrades, equipment loadout, repair and crafting.
5. **Archive Wing:** evidence, world records, Memory Vision exhibits and collected research.
6. **Research Lab:** Field Ecology, Deep Blue and Primeval data; creature dossiers and artifact analysis.
7. **Crew Quarters / Social Space:** optional NPC conversations and character state.
8. **Observation Ring:** cinematic views into interstitial space; used for late-game hub evolution.

## Visual identity
Architecture combines ancient monumental geometry with precise engineered mechanisms. It should not look like a generic sci-fi corridor. Main materials: dark stone/metal composite, warm pale structural surfaces, restrained brass/bronze details, glass and controlled emissive channels. Gate light color may vary by world but must follow one Meridian visual grammar.

## Gate design
Each gate has a unique world symbol, distinct material/lighting signature and clear state: sealed, damaged, discovered, stabilized or active. Gate activation uses a short interaction and transition sequence. Portal VFX must not obscure the player or cause discomfort. Gate assets must be modular for repair-state changes.

## Hub evolution
As Anchors are restored:
- functional lighting returns to more areas;
- gate mechanisms rotate/stabilize;
- archive displays populate with evidence;
- crew routes and conversations change;
- world artifacts appear as controlled exhibits;
- one or more previously inaccessible wings open.

## Interaction and UI
The hub supports a physical map/table plus clear UI lists. Do not force the player to walk to every station for routine functions after the first tutorial. Support a quick mission board and clear travel confirmation. Locked gates explain the requirement in a sentence.

## Audio
A recognizable Meridian theme, distant machinery, low interstitial ambience, gate-specific resonance and localized NPC voice. The hub should feel safe but not silent. As the story advances, subtle system instability enters the mix. Gate travel must crossfade music and ambience without hard cuts.

## Technical design
Keep hub as its own persistent level or controlled world partition region. Use data-driven gate state and soft references for world destinations. Avoid loading all eight complete worlds simultaneously. Persist hub state independently and make save/load safe from hub checkpoints.

## First playable hub slice
Build arrival concourse, rotunda and two gate locations (one active, one visibly locked), navigation gallery, one NPC interaction and one workshop station. Validate navigation clarity, gate transition, save/load, audio state and performance.
