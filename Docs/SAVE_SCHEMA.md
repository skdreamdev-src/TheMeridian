# Save Schema — v4 (current)

**Code:** `Source/Meridian/Public/Save/MeridianSaveTypes.h` (data), `MeridianSaveCodec.h` (encode/decode/migrate/validate), `MeridianSaveSubsystem.h` (slot IO).
**Tests:** `Source/Meridian/Private/Tests/MeridianSaveTests.cpp` (`Meridian.Save.*`).
**Replaces:** the v1 design sketch `ProjectBrief/TECHNICAL/Schemas/SaveGameSchema.json` (decision 0001, C4). No v1 file was ever written; the v1→v2 step exists so the migration chain is exercised by tests from day one.

## Files

One profile = two slots in the engine's save directory (`Saved/SaveGames/` in editor builds):

| Slot | Content |
|---|---|
| `Meridian_<ProfileId>.sav` | Primary (latest save) |
| `Meridian_<ProfileId>_Backup.sav` | Last known-good primary, kept automatically |

`ProfileId` is 1–32 characters of `[A-Za-z0-9_]`, because it becomes part of the file name.

**Save slots (decision 0015):** the game offers three slots, `Slot1`, `Slot2` and `Slot3`. Each is one profile with the two files above. `-MeridianSaveSlots=<Name>` uses `<Name>1`–`<Name>3` instead; the autoplay uses `Autoplay`. Slots did not change the file format: a save from before M11 is `Slot1`.

## File layout

| Offset | Type | Field |
|---|---|---|
| 0 | uint32 | Magic `0x4E44524D` ("MRDN") |
| 4 | uint32 | Envelope version (1) |
| 8 | int32 | Schema version (3) |
| 12 | uint32 | Payload size in bytes |
| 16 | uint32 | CRC-32 of the payload |
| 20 | bytes | Payload: `UGameplayStatics::SaveGameToMemory(UMeridianSaveGame)` (tagged UE property serialization) |

Corrupt or truncated files fail the size or CRC check before any deserialization is attempted. A save from a newer build is rejected as `SaveUnsupportedVersion`, not `SaveCorrupt`, so the UI can say "update the game" rather than "your save is damaged".

## Write and load protocol

**Write** (`UMeridianSaveSubsystem::SaveActiveProfile`):
1. Refused with `SaveBlockedDuringTravel` while a portal travel is in progress. The profile location changes only when travel completes, so a save never records a half-finished travel.
2. Validate. Invalid data is never written (`SaveValidationFailed`).
3. Encode.
4. If the current primary decodes, copy it to the backup slot. If the backup write fails, stop and leave the primary untouched.
5. Write the primary, then read it back and compare bytes.

**Load** (`LoadProfile`): decode the primary. If it is missing or corrupt, decode the backup and report `bRestoredFromBackup = true`; the UI must tell the player. If both fail, return `SaveCorrupt`, `SaveUnsupportedVersion` or `SaveNotFound`. A new profile is never silently substituted.

## Schema contents (the v2 base; fields added in v3 and v4 are marked)

| Section | Fields | Covers |
|---|---|---|
| root | `SchemaVersion`, `ProfileId`, `LastSavedUtc` | versioning |
| `Player` | `CurrentWorldId`, `ArrivalPointId` (tags), `UnlockedAbilities` (tags), `Inventory.Carried`, `Inventory.Stored`, `EquipmentSlots`, `HealthFraction` | inventory persistence (Test Plan #5); Meridian storage (Core Gameplay §3) |
| `WorldProgress` | `UnlockedWorldIds`, `WorldState` (registered keys only), `DiscoveredPointIds`, `QuestLog` (state, stage index, per-objective state), `TrackedQuestId` | quest stage / optional objective persistence (Test Plan #6); World State Matrix |
| `Hub` | `UnlockedRoomIds`, `InstalledModuleIds`, `DisplayedArtifactIds` | hub evolution |
| `Train` | `bUnlocked`, `InstalledCarriageIds`, `Resources`, `PassengerStates` | Test Plan #11 |
| `Narrative` | `ChoiceFlags`, `RelationshipStates` | explicit choice variables (Story Bible) |
| `Journal` | `EvidenceIds`, `DossierConfidence` | evidence board, Field Ecology/Field Study dossiers |
| `Settings.Audio` | Master, Music, Ambience, Sfx, Ui, Dialogue, Vehicle, Creature volumes (0–1) | one slider per bus (Audio design) |
| `Settings.Accessibility` | subtitles on/size/background opacity/speaker labels, text scale (0.5–2), camera shake, motion blur, reduced flashes, interact Hold/Toggle, reduced pursuit intensity (`bHouseReducedIntensity`; since M17 it applies to every pursuer), colour vision (Standard / Red-green / Blue-yellow, v3), high-contrast HUD (v3), vehicle assist (v4), timing assist (Standard / Relaxed / Untimed, v4), instant gravity turns (v4) | UI/UX accessibility list; reduced-intensity mode; decision 0018 |
| `Settings.Controls` (v3) | `KeyBindings`: slot ID → key for the remappable slots (`MeridianControls::Slots`). A slot that is not listed uses its default. No key may be used twice, and reserved keys (Escape, Start, B, 1–4, the D-pad, the left mouse button, axes) are rejected | UI/UX accessibility list: remapping (decision 0014) |

New profile: located at `World.W00.Meridian` / `Arrival.Hub.Main`, with the hub and `World.W01.Echoes` unlocked.

## Validation rules (`MeridianSave::Validate`)
- Schema version is current; profile ID is valid.
- Current world is set **and unlocked**; arrival point is set; health is 0–1.
- Inventory: valid `Item.*` IDs, positive quantities, one stack per item (carried and stored).
- World state: every stored key is registered in `FMeridianWorldStateRegistry::Project()` with a matching type and an in-range value.
- Quest records are never `NotStarted` and never have a negative stage.
- Hub rooms are `Hub.*` IDs and journal evidence is `Evidence.*` IDs, with no duplicates.
- Narrative choice flags have `Choice.*` keys and a non-empty single-segment value (e.g. `Choice.W00.KeeperFirstTopic = Gates`); relationship keys are `Character.*` IDs.
- Volumes and subtitle opacity are 0–1; text scale is 0.5–2.

The ID-namespace rules for hub rooms, evidence, choice flags and relationships were added on 2026-11-30, before any save existed. They change validation only, not the struct layout, so the schema stays at v2.

## Registered world-state keys
Only registered keys can be stored (`FMeridianWorldStateRegistry::Project()`); each key is added when its chapter starts. Adding a key does not change the struct layout: older saves simply do not contain it and read the default.

| Key | Type / default | Set by | Since |
|---|---|---|---|
| `Anchor_Echoes_Restored` | bool / false | 1.4 completion | M1b |
| `Anchor_LastSignal_Restored` | bool / false | 2.4 completion | M2 (2026-11-30; no migration needed) |
| `House_MemoryThread_Resolved` | enum {Unresolved, Resolved} / Unresolved | 3.4 completion | M3 (2026-11-30; values can be added later without a migration) |
| `WildEarth_Corridor_Status` | enum {Blocked, Restored} / Blocked | 4.4 completion | M4 (2026-11-30) |
| `DeepBlue_Station_Status` | enum {Silent, Restored} / Silent | 5.4 completion | M5 (2026-11-30) |
| `Train_Crew_Trust` | int 0–10 / 3 | Mara's conversation (6.2) | M6 (2026-11-30) |

| `Dreamwalker_RuleMastery` | enum {Unproven, Mastered} / Unproven | 7.4 completion | M7 (2026-11-30) |
| `Convergence_Choice` | enum {Undecided, SeparatePaths, SharedThreshold, UnifiedControl} / Undecided | The finale's Convergence decision | M9 (2026-11-30) |
| `Dream_TrialBestTenths` | int 0–100000 / 0 | The Turning Room trial's best time in tenths of a second (0 = not yet run) | M16 (2026-12-01; older saves read 0) |

Chapter 8 adds no world-state key. `Primeval_Evidence_Set` (World State Matrix type "set") is the set of `Evidence.W08.*` IDs in `Journal.EvidenceIds`; it is saved, versioned and migrated with the journal (decision 0012, P4). Field Study signs are journal evidence `Evidence.W08.Sign.<Species>.<Kind>`. Wild Earth's signs keep `Evidence.W04.Sign.*`, and confidence reads both. Chapter 8 also adds the choice flag `Choice.W08.BasinPriority` (Nests / Station / Artifact). Schema v2 is unchanged.

**Chapter outcomes (M12, decision 0016)** add three choice flags: `Choice.W01.ArchivePriority` (Preserved / Extracted / Stabilized), `Choice.W02.DistrictPower` (Survivors / Gate) and `Choice.W03.MemoryThread` (Preserved / Released). `House_MemoryThread_Resolved` keeps its values {Unresolved, Resolved}. A save that finished those chapters before M12 simply has no flag; the game then shows the plain Keeper topic and the original House epilogue line, so nothing is migrated. Crew trust is read through the new dialogue condition `WorldStateIntAtLeast`, which lives in content data, not in the save. Schema v3 is unchanged.

Chapter 7 adds the choice flag `Choice.W07.Reflection` (Kept / Released), set in `Dialogue.W07.Reflection`. Dream field states (gravity, time, stabilised) are deliberately **not saved**: every field is at rest on arrival and each region has a reset stone (decision 0011, D5). Dream Rules is unlocked into the existing `Player.UnlockedAbilities` by the new `UnlockAbility` action. Schema v2 is unchanged.

Chapter 6 also uses the existing `Train` section (schema v2, unchanged): `bUnlocked`, `InstalledCarriageIds` (known `Carriage.*` IDs), `PassengerStates` (`Passenger.*` → state) and `Resources["Power.Preset"]` (preset index; invalid values read as Balanced).

Field Ecology observations are journal evidence (`Evidence.W04.Sign.<Species>.<Kind>`), so they need no schema change; confidence is derived from them when needed.

## Not saved (by design)
| Runtime state | After loading |
|---|---|
| Ability charges, cooldowns, active abilities (`FMeridianAbilityRuntime`) | Charges full, nothing active, no cooldown |
| A running conversation (`FMeridianDialogueSession`) | Conversations restart from their start node; consequences of choices already made are in `Narrative`/`Journal` |
| Audio crossfade progress (`FMeridianAudioCrossfader`) | The current world's audio state fades in |
| A travel in progress | Never saved: saving is refused during travel |
| Level puzzle state: doors, power junctions, hijacked nodes, detector suspicion (chapter 2) | The map loads fresh at its arrival point. Objectives already completed stay completed, so nothing has to be redone |
| Air, depth and Echo Pulse charges (chapter 5) | Full air on load; charges full (like all ability runtime) |
| Hidden passages and room states (chapter 3) | Rebuilt from quest progress when the map loads (`StartRevealed`/`StartOpen` conditions, room-state conditions), so a load never undoes a reveal |
| Vehicles, swimming, turned gravity, a running trial, a pursuit (M14–M17) | A save records the world and its arrival point, not a position: on load the player is on foot, at the arrival point, with normal gravity; vehicles are back at their start, no trial runs and nothing pursues. The trial's best time is saved (`Dream_TrialBestTenths`) |

## Stable ID namespaces
`World.*`, `Arrival.*`, `Ability.*`, `AbilityTarget.*` (native gameplay tags); `Quest.*`, `Item.*`, `Evidence.*`, `Hub.*`, `Choice.*`, `Character.*`, `Dialogue.*`, `Audio.*` (FName IDs, checked by `MeridianIds::IsValidNamespacedId`). Objective, stage, dialogue node/choice and audio layer IDs are single segments, unique within their parent.

## Changing the schema (mandatory process)
1. Change the structs in `MeridianSaveTypes.h`.
2. Increment `MeridianSave::CurrentSchemaVersion`.
3. Add an `if (Data.SchemaVersion == N) { ...; Data.SchemaVersion = N + 1; }` step to `MeridianSave::Migrate`.
4. Add a migration test in `MeridianSaveTests.cpp` that proves old values survive and new fields get correct defaults.
5. Update this document.

Renaming or removing a stable ID (any namespace above, or a world-state key) also counts as a schema change. Saves that still contain the old ID must be migrated, or validation rejects them.

### v3 → v4 step (M14–M17, decision 0018)
Kept from v3: everything. Added with defaults: `Accessibility.bVehicleAssist` (off), `Accessibility.TimingAssist` (Standard), `Accessibility.bInstantGravityTurns` (off). Validation rejects a timing value outside its range. Tested by `Meridian.Save.V3ToV4AddsAssists`. The autoplay still loads a real v2 save from disk at launch (v2 → v3 → v4) and continues it.

### v2 → v3 step (M10)
Kept from v2: everything. Added with defaults: `Settings.Controls` (no remaps), `Accessibility.ColourVision` (Standard), `Accessibility.bHighContrastHud` (off). Tested by `Meridian.Save.V2ToV3AddsControls`. The autoplay also loads a real v2 save from disk at launch and continues it.

### v1 → v2 step
Kept from v1: master/music/SFX/dialogue volumes, subtitles on/size, camera shake, reduced flashes and all progression fields. Reset to v2 defaults: Meridian storage, quest log, journal, ambience/UI/vehicle/creature volumes and the remaining accessibility options.
