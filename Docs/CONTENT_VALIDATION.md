# Content Validation

**Code:** `Source/Meridian/Public/Core/MeridianContentCatalog.h` (`MeridianContent::ValidateCatalog`, `LoadProjectCatalog`), plus each definition's own `Validate()`.
**Tests:**
- `Meridian.Content.ProjectAssets` validates every real asset registered with the Asset Manager. Any error fails the test, and warnings are reported.
- `Meridian.Content.CrossReferenceRules` proves each rule below fires.
- `Meridian.Content.EchoesSliceIsConsistent` validates the vertical-slice data design (`Docs/Design/W01_Echoes_Slice_Data.md`).

**Licence registers:** checked separately by `python -I Tools/Validation/validate_registers.py`. Add `--self-test` to check the script's own rules.

## Definition types (Asset Manager, `Config/DefaultGame.ini`)
| Type | Class | Scanned folders |
|---|---|---|
| `MeridianWorld` | `UMeridianWorldDefinition` | `/Game/Core/Data/Worlds` |
| `MeridianQuest` | `UMeridianQuestDefinition` | `/Game/Core/Data/Quests`, `/Game/Worlds` |
| `MeridianItem` | `UMeridianItemDefinition` | `/Game/Core/Data/Items`, `/Game/Worlds` |
| `MeridianAbility` | `UMeridianAbilityDefinition` | `/Game/Core/Data/Abilities` |
| `MeridianDialogue` | `UMeridianDialogueDefinition` | `/Game/Core/Data/Dialogue`, `/Game/Hub_Meridian`, `/Game/Worlds` |
| `MeridianAudioState` | `UMeridianAudioStateDefinition` | `/Game/Core/Audio`, `/Game/Hub_Meridian`, `/Game/Worlds` |

A definition stored outside these folders is invisible to the game's ID lookups. Its type is also not checked, and `ProjectAssets` reports a load error if the type itself is not registered.

Every definition also implements the editor's data validation (`IsDataValid`), so **Validate Assets** in the editor reports the same per-asset errors.

## Errors (content is broken; must be fixed before it ships)
| Rule | Why |
|---|---|
| A definition fails its own `Validate()` (IDs, required fields, ranges, dialogue structure, ability timing, etc.) | Each class documents its rules in its header |
| Two assets share a stable ID | Saves and lookups use IDs; a duplicate makes one asset unreachable |
| A quest's prerequisite does not exist | The quest can never start |
| Quest prerequisites form a cycle | None of the quests in the cycle can ever start |
| A **main** quest in chapter N ≥ 1 requires a quest from a later chapter | Breaks chapter pacing (Campaign doc). Hub (chapter 0) and side/character content are exempt |
| A reward item is not registered with the Asset Manager | Inventory/UI resolve items by ID |
| A dialogue condition references a quest that does not exist | The condition can never pass, so the choice is silently hidden |
| An audio state's `AlertStateId` names a state that does not exist | Detection would silently leave the mix unchanged |

## Warnings (content is incomplete; tracked, not fatal)

Since the finale (M9), the full campaign content validates with **0 errors and 0 warnings**: every world has a definition, a map, an unlocking quest and world audio.
| Rule | Typical cause |
|---|---|
| A quest, dialogue, audio state or ability references a world with no world definition | The world's map and definition come later |
| A quest rewards an ability with no ability definition | Ability authored later |
| A world definition exists but no quest unlocks it (W00/W01 are unlocked on a new game) | Gate unreachable |
| A world has no world-default audio state (alert variants with `bWorldDefault = false` do not count) | "Worlds must never be silent" |
| No quest rewards an ability that has a definition | Ability is unobtainable |
| A dialogue choice requires evidence or an ability that nothing grants | The choice can never be offered |

## Rules enforced inside definitions (selection)
- **Quest:** `Quest.*` ID; at least one stage; every stage has a required objective; unique stage and objective IDs; completion state effects target documented world-state keys with the right type; hub rooms are `Hub.*` and evidence is `Evidence.*`.
- **Dialogue:**
  - `Dialogue.*` ID; speakers are `Character.*` or none.
  - Every link resolves, and every node is reachable from the start node.
  - A node with choices has no `NextNodeId`, and at least one of its choices has no conditions, so a conversation can never dead-end.
  - Consequences use valid namespaces and documented world-state keys.
  - Conditions are well formed. A `WorldStateEnumIs` condition (finale) must name a registered enum key and one of its documented values.
- **Ability:**
  - One of the eight signature IDs.
  - Timed abilities have a duration.
  - A charge recharge time requires charges.
  - A required target needs at least one target tag.
  - `UsableInWorlds` includes the home world.
- **Audio state:** `Audio.*` ID; at least one layer (never silent); unique layer IDs; every layer has a sound; volumes are 0–1; fades are 0–30 s.

## Adding a rule
Add it to `ValidateCatalog` (or the class's `Validate()`) and add a case to `Meridian.Content.CrossReferenceRules` that proves it fires. Then update this page.
