# Technical Architecture — Unreal Engine

## Engine policy

- Inspect the installed engine and existing project before making changes.
- Epic announced Unreal Engine 5.8 on 23 June 2026; it is the current UE5 baseline referenced by this handoff. For an existing project, keep its version unless the owner explicitly approves an upgrade.
- Do not assume a plugin or marketplace asset supports the installed branch. Verify compatibility in the editor and with a minimal test map.

## Architecture overview

Use modular C++ for stable foundations and Blueprint/Data Assets for content configuration and iteration. Do not place all eight worlds into a monolithic game mode or one giant Blueprint.

### Proposed runtime layers

1. **Game framework:** GameInstance, GameMode, PlayerController, Character, GameState.
2. **Subsystems:** world travel, world state, quest, save, audio state, profile/settings.
3. **Components:** interaction, inventory, ability, health/status, equipment, field research.
4. **Data assets:** world definitions, quest definitions, item definitions, ability definitions, creature profiles, audio-state definitions, dialogue metadata.
5. **World content:** independent maps, Data Layers/streaming only where justified, world-specific actors and content folders.
6. **UI:** Common UI only if the installed engine/plugin configuration supports it and the project owner approves; otherwise use a small in-house widget framework.

## Proposed class/service names

Names are suggestions; Claude should inspect the project before creating them.

- `UMeridianGameInstance`
- `AMeridianGameMode`
- `AMeridianPlayerController`
- `AMeridianPlayerCharacter`
- `UWorldTravelSubsystem`
- `UWorldStateSubsystem`
- `UQuestSubsystem`
- `USaveProfileSubsystem`
- `UAudioWorldStateSubsystem`
- `UInventoryComponent`
- `UInteractionComponent`
- `UAbilityComponent`
- `UFieldResearchComponent`
- `UWorldDefinition` (Primary Data Asset)
- `UQuestDefinition`
- `UItemDefinition`
- `UAbilityDefinition`
- `UCreatureDefinition`
- `UAudioStateDefinition`

## Travel sequence contract

1. Request destination by stable world ID.
2. Validate unlock and current transition state.
3. Store safe arrival/save context; disable duplicate requests.
4. Trigger fade and audio transition cue.
5. Async load destination map/level content.
6. Spawn/teleport at named arrival point; restore player/world state.
7. Apply destination audio state and objective.
8. Complete transition; handle failure with fallback UI and safe state restoration.

Do not rely only on level names; map world IDs to soft references in data.

## Streaming strategy

- Keep each world as its own map/package.
- Use World Partition for large continuous spaces when the level size and engine version justify it.
- Use sublevels/Level Instances or straightforward maps for small interiors and hub modules where simpler.
- Use soft references and async loading for large assets.
- Avoid loading all eight worlds simultaneously.

## Data strategy

Prefer stable IDs and tags over hardcoded display text. Localize UI/dialogue text. Data records should be versionable and validated. Keep asset paths in soft references, not fragile string-built paths.

## Build and source-control strategy

- Use Git or Perforce; decide one before production content grows.
- Track source code, project settings, small scripts and docs.
- Do not track DerivedDataCache, intermediate, saved autosaves, local engine binaries or unlicensed asset zips.
- Use Git LFS or Perforce for approved large binary source assets if appropriate.
- Keep license evidence for downloaded files.
- Every build/test result must state exact engine version, target and command used.
