# Shared Gameplay Systems

## 1. Player locomotion

Implement one base locomotion framework with world-specific interaction contexts rather than eight separate player classes. Minimum states: grounded, falling, jumping, crouched, climbing/traversing (only where authored), swimming, injured/disabled, and vehicle-controlled. Blend animations by speed and state. Root-motion actions must be reserved for authored moves where exact foot placement matters.

## 2. Interaction framework

Use an interaction interface with:
- `CanInteract` and `GetInteractionPrompt`;
- a stable interaction target selection rule;
- short/long interaction support where needed;
- distance and line-of-sight validation;
- gamepad/keyboard prompt mapping;
- accessibility support for hold-versus-toggle.

Interactions include inspecting, collecting, activating, talking, operating controls, opening, repairing and starting a world ability.

## 3. Inventory and equipment

Use data-driven item definitions. Categories: quest evidence, tools, crafting resources, consumables, keys/credentials, research samples, and world-specific equipment. Avoid one giant item list with no functional meaning. Inventory must be searchable, filterable, readable and keyboard/controller navigable.

World-specific gear is represented by loadout slots and soft asset references. Do not silently remove items at a portal; explain restrictions and preserve items in storage.

## 4. Abilities

Eight signature abilities are acquired through the campaign. They must be distinct but share one activation framework:
- Memory Vision (World 1)
- Signal Hijack (World 2)
- Spatial Echo (World 3)
- Field Ecology (World 4)
- Echo Pulse (World 5)
- Train Command/Field Logistics (World 6)
- Dream Rules (World 7)
- Field Study (World 8)

Abilities need clear cooldown/charge/state rules, visual and audio feedback, accessibility settings and failure feedback. Cross-world uses should be authored and tested, not arbitrary.

## 5. Quest and mission system

Quest definitions are data assets or data-driven records, not hardcoded strings in UI. Required fields: ID, title, summary, world, prerequisite IDs, stages, objectives, optional objectives, completion conditions, rewards, dialogue references, state effects, and save migration ID. Support main, side, character, world-state and tutorial quest categories.

## 6. Dialogue and choices

Dialogue records need speaker, localization key, text, subtitle timing, optional VO reference, choice ID, condition tags, consequence tags and context. Always allow players to read lines without voice audio. Avoid time-limited dialogue choices except for explicitly designed urgent scenes.

## 7. Threat and AI framework

Share perception and state-machine foundations but keep world-specific behaviors separate. Example states: idle, investigate, alert, pursue, attack, flee, return, sleep/rest, feed, patrol and interact. Use perception events and authored encounter volumes. Do not force combat into horror or nature worlds where evasion/resolution is more suitable.

## 8. Survival

Survival pressure differs by world:
- Wild Earth: stamina, exposure, hydration and field supplies;
- Deep Blue: oxygen, pressure, suit integrity and vehicle energy;
- Last Train: fuel/energy, maintenance, food and passenger morale;
- Primeval: injuries, supplies, weather and predator awareness.

Avoid hunger/thirst micromanagement in all eight worlds. Use only systems that serve the chapter fantasy.

## 9. Crafting and upgrades

Crafting stations use recipes and explicit material costs. Upgrades must have visible functional impact. Avoid random loot rarity inflation. Equipment tiers should be understandable and world-appropriate. All recipe requirements need a clear acquisition route.

## 10. World travel and streaming

Portal travel sequence: validate destination unlock; capture safe player state; trigger transition; fade/mute/transition audio; asynchronously load destination; place player at a named arrival point; restore state; activate destination audio state; mark mission/session entry. Handle failure, cancellation, save during travel, and duplicate transition requests. Keep hub and world levels separate.

## 11. Save/load

Persist profile, world unlocks, abilities, inventory, quest states, world flags, discovered points, hub state, train state, and audio/accessibility options. Use versioned save data and explicit migration functions. Test interrupted save, corrupted save fallback, new game, multiple profiles if implemented, and load from every world.

## 12. Map and journal

The map should prioritize useful information: current objective, explored region, discovered points, travel gates, hazards, and player marker. The journal stores evidence and a clue board. Avoid presenting a giant wall of unreadable lore.
