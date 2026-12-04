# Echoes Vertical Slice — Data Design (proposal)

- **Status:** implemented as graybox (decision 0002). The data assets and maps are generated from this design by `-run=MeridianBuildContent`. The owner can still review and override it.
- **Sources:**
  - `ProjectBrief/DESIGN/Worlds/01_Echoes_of_the_Forgotten.md` (vertical-slice definition, mission beats, rewards)
  - `ProjectBrief/DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md` (Prologue, 1.1–1.4, side missions)
  - `ProjectBrief/DESIGN/Hub/The_Meridian_Hub_Design.md` (first playable hub slice)
  - `ProjectBrief/DESIGN/Narrative/World_State_Matrix.md`
- **Executable copy:** `Source/Meridian/Public/Dev/MeridianSliceSpec.h` (used by the tests and by the generator); the maps are in `Source/MeridianEditor/Private/MeridianSliceMaps.cpp`. The playthrough test `Meridian.Integration.EchoesSlicePlaythrough` runs this exact data through the real systems: quests, rewards, world state, dialogue, Memory Vision rules, save, then load in a new session. Change this page and the fixture together.

## Worlds
| World ID | Chapter | Map (to be built) | Default arrival | Locked explanation |
|---|---|---|---|---|
| `World.W00.Meridian` | 0 | `/Game/Hub_Meridian/L_Meridian_Hub` | `Arrival.Hub.Main` | — |
| `World.W01.Echoes` | 1 | `/Game/Worlds/W01_Echoes/L_W01_Echoes` | `Arrival.W01.CanopyApproach` | "Restore power to the gate rotunda to open this gate." |
| `World.W02.LastSignal` | 2 | not in the slice | `Arrival.W02.Entry` | Needed for the hub's "visibly locked" second gate; its definition is created with the hub map |

A new profile starts in the hub with W00 and W01 unlocked. The W01 gate is usable once the prologue's power puzzle is done, which the hub map enforces. W02 unlocks on completing 1.4.

## Quests
Objective IDs are written into saves; do not rename them after release without a migration.

| Quest ID | Category / World | Requires | Stages → objectives (*optional*) | On completion |
|---|---|---|---|---|
| `Quest.W00.StationBetween` | Tutorial / W00 | — | **Arrival:** ReachConcourse, MeetStationKeeper · **PowerPath:** InspectBrokenGate, RestorePowerPath, *ReviewJournal* · **FirstGate:** ActivateEchoesGate | — |
| `Quest.W01.RootsThroughStone` (1.1) | Main / W01 | StationBetween | **Approach:** ReachOuterTerrace, *InspectExpeditionMarker* · **Entrance:** FindOuterEntrance | Ability `Ability.MemoryVision` |
| `Quest.W01.FloodedArchive` (1.2) | Main / W01 | RootsThroughStone | **Observe:** ObserveSealingMemory, ObserveWaterLevelMemory (the "two observations" puzzle) · **Open:** OpenArchiveSeal | Evidence `Evidence.W01.ArchiveSequence` |
| `Quest.W01.ObservatoryBelow` (1.3) | Main / W01 | FloodedArchive | **Descend:** CrossRootGalleries (traversal hazard) · **Align:** AlignInstrument · **Recover:** RecoverAnchorFragment | Item `Item.AnchorFragment.W01` ×1 |
| `Quest.W01.ReturnToMeridian` (1.4) | Main / W01 | ObservatoryBelow | **Return:** ReturnThroughGate, InstallAnchorFragment | `Anchor_Echoes_Restored = true`; hub room `Hub.ArchiveWing`; evidence `Evidence.W01.LastSignalSymbol`; unlock `World.W02.LastSignal` |
| `Quest.W01.MissingSurveyNotes` | Side / W01 | RootsThroughStone | **Search:** FindSurveyCamp, RecoverSurveyNotes | Item `Item.SurveyNotes.W01` ×1 |
| `Quest.W01.ArtifactProvenance` | Side / W01 | RootsThroughStone | **Provenance:** FindTheTablet (outer terrace), ReadItsPast (Memory Vision on the tablet), ReturnItToItsPlinth (archive; refused until the tablet's past is read) | Evidence `Evidence.W01.TabletProvenance` (decision 0022) |
| `Quest.W01.ExpeditionCaches` | Side / W01 | RootsThroughStone | **Caches:** FindTheFirstCache (canopy approach), FindTheSecondCache (survey ledge), FindTheLastCache (deep observatory), in any order: the absent research team's story | Evidence `Evidence.W01.AbsentTeam` (decision 0024) |

The slice's "one recoverable record" is `Evidence.W01.ArchiveSequence`, and its "narrative payoff" is 1.4: the archive wing opens and the Last Signal symbol is revealed.

## Items
| Item ID | Category | Max stack | Source |
|---|---|---|---|
| `Item.AnchorFragment.W01` | KeyCredential | 1 | 1.3 ("one major proof per world") |
| `Item.SurveyNotes.W01` | QuestEvidence | 1 | Side quest "Missing Survey Notes" |

## Ability
`Ability.MemoryVision` — HomeWorld W01, usable in W01 only.
- **Activation:** Timed, 8 s.
- **Target:** needs the `AbilityTarget.MemoryAnchor` tag.
- **Charges:** 2, with no recharge over time; restored by checkpoints/anchors through `RestoreAllCharges`.
- **Cooldown:** 2 s.
- **Rejections:** using it at a non-anchor returns `AbilityInvalidTarget` and costs nothing. That gives feedback without punishment: "wrong inferences produce useful feedback".

## Dialogue
`Dialogue.W00.KeeperIntro`, spoken by `Character.StationKeeper`. The flow is Greeting → Question, followed by one of three choices:
- **AskGates:** sets `Choice.W00.KeeperFirstTopic = Gates` and adds +1 to the `Character.StationKeeper` relationship, then goes to GatesAnswer.
- **AskArchive:** offered only when `Anchor_Echoes_Restored` is true. It records `Evidence.W00.KeeperArchiveAccount`.
- **Leave:** always offered. This is the unconditional fallback, so the conversation can never dead-end.

The lines are placeholders for the writer.

## Audio states
| ID | World | Layers (bus, volume) | Fade in / out |
|---|---|---|---|
| `Audio.W00.Concourse` | W00 | Bed (Ambience 0.8), Theme (Music 0.6) | 2 s / 3 s |
| `Audio.W01.CanopyApproach` | W01 | Canopy (Ambience 1.0), Theme (Music 0.4, same sound as the hub) | 4 s / 2 s |

The shared Meridian theme continues through the portal and only changes volume, so the music never restarts or hard-cuts. The crossfade starts when the gate opens (`UMeridianAudioSubsystem`, decision 0004).

The sounds are generated placeholders (`SW_HubBed`, `SW_MeridianTheme`, `SW_CanopyBed` under `/Game/Core/Audio/Slice/`), made by `Tools/Audio/generate_placeholder_audio.py` and registered as `GEN-AUD-*` in `AUDIO_REGISTER.csv`. They are not yet approved: they need a listening review, then replacement or approval. Memory Vision uses `SW_MemoryVision_Activate` and `SW_Ability_Fail`.

## Open questions for the owner
> **Answered 2026-12-01 by decision 0016** (defaults the owner can override). Question 1 is built: `Choice.W01.ArchivePriority` = Preserved / Extracted / Stabilized, chosen when the fragment comes free. Questions 2 and 3 keep the defaults.

1. **Echoes outcome choice.** The world doc says the player may preserve the archive, extract an artifact or stabilize the chamber, which changes a hub exhibit and one later line. This needs a documented enum world-state key, proposed as `Echoes_Archive_Outcome` {Undecided, Preserved, Extracted, Stabilized}. It is not in the vertical-slice definition, so it has not been added. Should it be in the slice?
2. **When does W02 unlock?** This spec unlocks it at the end of 1.4, so chapters run in sequence. The alternative is a hub quest after 1.4.
3. **Memory Vision charges.** Two charges restored at checkpoints, or unlimited with only a cooldown? Both are supported by data.
