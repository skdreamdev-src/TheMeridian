# Master Game Design Document — THE MERIDIAN: EIGHT WORLDS

## 1. Product summary

**Working title:** THE MERIDIAN: EIGHT WORLDS  
**Genre:** third-person action-adventure with distinct world-specific genres: mystery exploration, sci-fi stealth/action, psychological horror, ecological survival, underwater exploration, railway survival/management, surreal puzzle fantasy, and prehistoric survival/research.  
**Mode:** single-player campaign first. No multiplayer dependency in the first release.  
**Platform target:** Windows PC first; console support is a future decision, not a current promise.  
**Presentation:** cinematic 3D with grounded materials, readable silhouettes, deliberate lighting, detailed environmental storytelling and high-quality spatial audio.  
**Game structure:** one connected campaign delivered through eight worlds and The Meridian hub.

## 2. High concept

A mysterious event called **The Erasure** is tearing boundaries between eight realities. The player, known in-world as the **Wayfinder**, discovers The Meridian: an ancient interdimensional station able to reach each world. The player must restore eight damaged Anchors, learn what caused the collapse, and choose how the worlds should coexist.

The eight worlds are not separate mini-games. They are chapters connected by:
- one player character and persistent profile;
- one central hub (The Meridian);
- a shared quest and save system;
- shared inventory categories and long-term upgrades;
- world-specific abilities that unlock interactions elsewhere;
- story clues and consequences that cross world boundaries.

## 3. Experience pillars

1. **Eight memorable identities:** each world must have an unmistakable biome, color language, ambient sound, central mechanic and emotional tone.
2. **Discovery with consequence:** exploration yields story, tools, upgrades or meaningful choices—not only collectibles.
3. **A living world:** creatures, machines, weather, passengers and world states respond to player actions using authored and systemic rules.
4. **Cinematic sensory quality:** believable materials, lighting, animation, ambience, voice direction and sound transitions are first-class requirements.
5. **A finishable production:** ship a small but excellent vertical slice, then expand in controlled releases. Never create eight unfinished maps simultaneously.

## 4. Player fantasy

The player is a capable explorer and problem-solver, not an unstoppable superhero. They investigate, adapt, use tools, make hard choices, and gradually become fluent in the rules of eight realities. Power comes from understanding and earned abilities rather than endless stat inflation.

## 5. Core loop

1. Return to The Meridian, review messages and choose a lead.
2. Prepare equipment, select a loadout and configure accessibility options.
3. Travel to a world and receive a clear local objective.
4. Explore, gather evidence/resources, solve the world-specific problem and respond to threats.
5. Recover an Anchor fragment or other major proof of progress.
6. Make a choice or complete a character/world outcome.
7. Return to The Meridian, persist progress, unlock upgrades and learn how the discovery changes another world.

## 6. The eight worlds

| # | World | Primary genre | Signature mechanic |
|---|---|---|---|
| 1 | Echoes of the Forgotten | Ancient mystery / exploration | Memory Vision reconstructs fragments of past events |
| 2 | Last Signal | Sci-fi stealth / action | Signal Hijack temporarily manipulates networks and machines |
| 3 | The House That Remembers | Psychological horror / investigation | Spatial Echo reveals and alters hidden room relationships |
| 4 | Wild Earth | Nature exploration / survival | Field Ecology tracks animal behavior and ecosystem pressure |
| 5 | Project Deep Blue | Underwater exploration / survival | Echo Pulse reveals structures and motion through water |
| 6 | The Last Train Home | Railway survival / management | The train is a moving shelter, workshop and narrative space |
| 7 | Dreamwalker | Surreal fantasy / puzzle adventure | Dream Rules allow controlled changes to gravity, time and geometry |
| 8 | Primeval: The Lost Kingdom | Dinosaur survival / research | Field Study models creature signs, needs, territory and risk |

See `DESIGN/Worlds/` for the individual chapter briefs.

## 7. Narrative arc

### Act I — The Station Between
The player finds The Meridian and learns that its eight world routes are failing. The first Anchor fragment establishes the rules of inter-world travel. The initial mystery is deliberately local: why are normal places disappearing?

### Act II — The Fractures Spread
The player visits multiple worlds, discovers that each world has a distinct symptom of The Erasure, and uncovers evidence of a past experiment. Character stories and cross-world dependencies become more important.

### Act III — The First Cause
The player learns that an attempt to create a permanent bridge between realities destabilized the Anchors. Primeval contains evidence from before the experiment, while Dreamwalker exposes the mechanism by which memories and physical laws are being overwritten.

### Act IV — The Convergence
The worlds begin overlapping. The player completes final world-specific trials, decides what to preserve, and chooses the future structure of the Meridian network. The finale reflects the player's major world decisions and relationship outcomes.

### Ending principles
- Avoid a simplistic single “good/evil” reveal.
- Provide at least three meaningfully different world-network outcomes.
- Do not lock the player out of understanding the story because they missed optional collectibles.
- Make each ending reflect choices and repaired Anchors, not only a final dialogue option.

## 8. World connection examples

- Memory Vision in World 1 reveals a symbol that unlocks an old network node in World 2.
- Hacking a transit relay in World 2 restores power to a wing of The Meridian.
- Spatial Echo in World 3 exposes a hidden route to an abandoned station used in World 6.
- Ecological knowledge in World 4 teaches the player how to read tracks and territory in World 8.
- Sonar and pressure engineering from World 5 provides equipment to recover a submerged train component in World 6.
- The train in World 6 carries a modular field lab to Worlds 4 and 8.
- Dream Rules in World 7 reveal the Anchor's underlying geometry.
- Dinosaur fossils and time-displaced research in World 8 point to the earliest rupture.

All cross-world gates must have a clear hint and must not require a player to guess an arbitrary item combination.

## 9. Camera, controls and interaction

- Primary camera: third-person over-the-shoulder, with configurable sensitivity, inversion and camera distance.
- Core actions: move, look, jump/traverse, interact, crouch/stealth where relevant, use tool/ability, quick item, journal/map, pause.
- Contextual interaction uses a consistent prompt hierarchy and clear affordances.
- Vehicle contexts (submarine, train) may use specialized control modes with tutorialization and remapping.
- Avoid requiring simultaneous precision aiming and complex movement on the same input without assist options.

## 10. Content structure and provisional scale

This is a production target, not a promise of scope:
- one polished hub;
- eight chapter regions with a focused main path and optional exploration pockets;
- approximately 3–5 main missions per world for the first complete campaign pass, expanded only after pacing tests;
- a small, reusable set of side-activity patterns per world;
- one major climax or encounter per world, with the final Dreamwalker/Convergence sequence as the main finale;
- replayable challenge or exploration content only after the core campaign is complete.

A single developer using AI tooling should expect a long production and substantial manual visual/audio review. Claude Code can automate code, data setup and repetitive workflows, but it does not eliminate art direction, asset review, testing or content creation.

## 11. Monetization and legal direction

No monetization model is locked. The initial goal is a complete standalone premium game. Do not add loot boxes, gambling mechanics, pay-to-win systems, third-party trademarks, unlicensed likenesses, commercial music rips or copied proprietary characters.

## 12. First vertical slice

Build only:
- one traversal-capable player character;
- a small, navigable portion of The Meridian;
- one functioning portal transition;
- the opening region of Echoes of the Forgotten;
- one Memory Vision puzzle;
- one simple enemy or environmental hazard;
- one quest chain, one save/load path and one return-to-hub path;
- a deliberate ambience/music transition and a short dialogue scene.

The vertical slice is complete only when packaged and tested on the selected target PC, not merely when it runs in the editor.
