# Project Status — THE MERIDIAN: EIGHT WORLDS

> Updated 2026-11-30 by Claude Code. Decisions: `Docs/Decisions/0001-M0-owner-decisions.md`, `0002-autonomous-delivery-defaults.md` (owner: "complete this project end to end by yourself").
> The first-session inspection findings (machine, toolchain, conflicts C1–C9) are kept in §6–§7 below.

| Field | Value |
|---|---|
| Date | 2026-11-30 |
| Repository path | `D:\Dev\TheMeridian` (local Git + LFS, branch `main`; first commit `e7d2afa`, 2026-11-30) |
| Unreal project file | `Meridian.uproject` (C++ module `Meridian`) |
| Unreal Engine version | 5.8.3 (CL 58210709), launcher install `C:\Program Files\Epic Games\UE_5.8` |
| Compiler | MSVC 14.44.35229 (VS Build Tools 2022 17.14), Windows SDK 10.0.22621.0; accepted by UBT |
| Blender version | 5.3.0 (build 2026-11-10), `C:\Program Files\Blender Foundation\Blender 5.3\blender.exe` |
| Target OS/platform | Windows PC |
| Target minimum hardware profile | **Not set; blocked on D1 (GPU/review machine)** |
| Source control | Git 2.55 + Git LFS 3.7.1, local only (D5) |
| Current milestone | M0 done except M0.6; M1.1–M1.7 done; M1b (GPU-free systems: quest effects, abilities, dialogue, audio logic, content validation, slice playthrough) done; next: M1.8–M1.10 functional work, verified headless (decision 0002) |
| Build status | `MeridianEditor Win64 Development`: **Succeeded**, 0 warnings (adaptive and forced-unity builds) |
| Automated tests | **40/40 pass** headless (`Meridian.*`); mutation checks (M1 and M1b) confirm the tests detect injected bugs |
| Manual tests | None (nothing visual exists yet) |
| Asset licensing blockers | None acquired. Registers contain 4 leads, all `NOT_DOWNLOADED` |
| Audio blockers | No sound content yet. RDP session audio is not valid for listening tests |
| Next task | M1.8 player character/controller/camera + M1.10 script-generated graybox maps, data assets and functional travel tests (decision 0002) |

---

## 1. What was done

### M0 — Repository and feasibility
| Task | Result |
|---|---|
| M0.1 decisions recorded | `Docs/Decisions/0001-M0-owner-decisions.md` (D2–D5 defaults applied; D1 open) |
| M0.2 tool installs | Done: Blender 5.3.0, Audacity 4.0.2 (§4) |
| M0.3 repo scaffold | Folder layout per `ProjectBrief/TECHNICAL/01_UE_Project_Structure.md`; `.gitignore`/`.gitattributes` (LFS for uasset/umap/blend/fbx/textures/audio); `ProjectBrief/` = full handoff (67/67 checksums OK); root `CLAUDE.md` = handoff copy + one path note (C2); `Docs/` registers with C3 columns; `Docs/Licenses/`, `Docs/Decisions/` |
| M0.4 C++ project + toolchain proof | Builds. UBT log: `Using Visual Studio 14.44.35229 toolchain`, so risk R3 is closed |
| M0.5 headless test pipeline | Works (`UnrealEditor-Cmd -nullrhi`); helper script `Tools/Build/BuildAndTest.ps1` |
| M0.6 benchmark / min-spec | **Blocked (D1)** |

### M1 — Core systems (headless-verifiable part)
Class names use a `Meridian` prefix to avoid engine/plugin name collisions; they map onto the names suggested in `ProjectBrief/TECHNICAL/00_Architecture.md`:

| Plan item | Architecture name | Implemented as | Tests |
|---|---|---|---|
| M1.1 stable IDs + world data | IDs, `UWorldDefinition` | Native tags `MeridianTags::*` (9 worlds, 2 arrivals, 8 abilities); `MeridianIds` for `Quest.*`/`Item.*` names; `UMeridianWorldDefinition` (primary data asset, soft map ref, `Validate()` + editor data validation) | `Meridian.Ids.*`, `Meridian.World.DefinitionValidation` |
| M1.2 save v2 | `USaveProfileSubsystem` | `FMeridianSaveData` (schema v2, `Docs/SAVE_SCHEMA.md`); `MeridianSave::` encode/decode with CRC envelope, validate, migrate (v1→v2 chain), primary+backup fallback; `UMeridianSaveSubsystem` (slots, read-back verify, blocked during travel) | `Meridian.Save.*` (7 tests, including real disk IO and simulated mid-write corruption) |
| M1.3 world state | `UWorldStateSubsystem` | Typed registry (`Bool`/`Int`/`Enum`); unregistered/undocumented keys rejected; only `Anchor_Echoes_Restored` registered (active milestone); `UMeridianWorldStateSubsystem` | `Meridian.World.StateRegistryRules`, `.StateStoreTypedAccess` |
| M1.4 travel | `UWorldTravelSubsystem` | Pure `FMeridianTravelStateMachine` (validation, duplicate guard, complete, fail = safe restore); `UMeridianTravelSubsystem` (Asset Manager world registry, `OpenLevelBySoftObjectPtr`, PostLoadMap/TravelFailure handling, profile location updated only on completion) | `Meridian.World.TravelValidation`, `.TravelLifecycle` |
| M1.5 quests | `UQuestSubsystem`, `UQuestDefinition` | `UMeridianQuestDefinition` (stages, required/optional objectives, prerequisites, item/ability rewards); pure `MeridianQuest::` rules (optional objectives become `Skipped`, never lost; fail + reset recovery); rewards overflow to Meridian storage; `UMeridianQuestSubsystem` (commit-on-success) | `Meridian.Quest.*` (5 tests) |
| M1.6 inventory | `UInventoryComponent`, `UItemDefinition` | `UMeridianItemDefinition`; atomic `MeridianInventory::` add/remove/transfer; `UMeridianInventoryComponent` (stateless; data lives in the profile so it survives travel) | `Meridian.Inventory.*` |
| M1.7 interaction | `UInteractionComponent`, Interactable | `IMeridianInteractable` (BP-implementable); `MeridianInteraction::SelectTarget` (priority, then centrality, then distance, deterministic tie-break, anti-flicker hysteresis); `UMeridianInteractionComponent` (overlap + line-of-sight query) | `Meridian.Interaction.*` |

Every system returns `FMeridianResult` (success + `EMeridianReason` + detail) and logs failures under `LogMeridian`; nothing fails silently.

### M1b — GPU-free systems (owner: "continue with the tasks that don't need the GPU")
| Item | Implemented as | Tests |
|---|---|---|
| Quest completion effects (mission "state changes") | `UMeridianQuestDefinition`: `CompletionStateEffects`, `UnlockWorldIds`, `UnlockHubRoomIds`, `RewardEvidenceIds`; `MeridianQuest::ApplyCompletion` (all-or-nothing; replaces `ApplyRewards`); `FMeridianStateEffect` | `Meridian.Quest.CompletionEffects` |
| Stricter save validation | `Hub.*`, `Evidence.*`, `Choice.*`, `Character.*` namespaces (validation only; schema stays v2) | same + `Meridian.Save.*` |
| Ability framework (Test Plan #8) | `UMeridianAbilityDefinition` (primary asset `MeridianAbility`); pure `MeridianAbility::` rules (check order, rejected = free, charges/recharge/restore, cooldown, Timed/Toggle/Instant, cancel); `UMeridianAbilityComponent`; tag `AbilityTarget.MemoryAnchor` | `Meridian.Ability.*` (3) |
| Dialogue (Test Plan #9) | `UMeridianDialogueDefinition` (`MeridianDialogue`; structure validation incl. no dead ends); `MeridianDialogue::` runner (conditions, untimed choices, atomic consequences into the save); subtitle rules (on/off, speaker labels, size, duration) | `Meridian.Dialogue.*` (3) |
| Audio world state (Test Plan #10, logic) | `UMeridianAudioStateDefinition` (`MeridianAudioState`); `FMeridianAudioCrossfader` (equal-power, shared layers never restart, interruption continuous); `MeridianAudio::GetBusVolume` | `Meridian.Audio.*` (3) |
| Content validation (Backlog P2/P4) | `MeridianContent::ValidateCatalog` + `LoadProjectCatalog`; rules in `Docs/CONTENT_VALIDATION.md` | `Meridian.Content.*` (3) |
| Echoes slice data design | `Docs/Design/W01_Echoes_Slice_Data.md`; executable copy `Tests/MeridianSliceFixture.h` | `Meridian.Content.EchoesSliceIsConsistent` |
| Slice playthrough in real game instances | New profile → prologue → dialogue → portal request/refusals/failure recovery → 1.1–1.4 + side quest with Memory Vision → save → load in a fresh game instance → field-for-field equal | `Meridian.Integration.EchoesSlicePlaythrough` |
| Cross-world dependency map | `Docs/Design/Cross_World_Dependencies.md` (12 links, hub/finale inputs, open questions) | — |
| Licence register validator | `Tools/Validation/validate_registers.py` (+ `--self-test`) | self-test PASS; real registers 0 errors |

## 2. Evidence (commands actually run, exact outcomes)

Engine 5.8.3, target `MeridianEditor Win64 Development`.

| Command | Outcome |
|---|---|
| `Build.bat MeridianEditor Win64 Development -Project=D:\Dev\TheMeridian\Meridian.uproject -WaitMutex` | `Result: Succeeded`, 0 compiler warnings |
| Same with `-DisableAdaptiveUnity` (forces unity build, as after first commit) | `Result: Succeeded` (`Module.Meridian.cpp`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M1_final` | `Tests: 26 passed, 0 failed, 26 total`; report `Saved\Automation\M1_final\` has 0 warnings/errors; no `LogMeridian`/`LogAssetManager` warnings |
| Mutation check: 3 bugs injected (priority order reversed, volume validation skipped, stack limit off-by-one) | 6 tests failed with specific messages (`Interaction.SelectionOrdering`, `.FocusDoesNotFlicker`, `Inventory.AtomicOperations`, `.MeridianStorageTransfer`, `Quest.RewardsWithStorageOverflow`, `Save.InvalidDataNeverWritten`). Code restored from backup; 26/26 pass again |

M1b evidence (same engine/target):

| Command | Outcome |
|---|---|
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M1b_final` | `Result: Succeeded`, 0 compiler warnings; `Tests: 40 passed, 0 failed, 40 total`; report: 40 succeeded, 0 with warnings; no unexpected `LogMeridian`/`LogAssetManager`/`LogStreaming` warnings |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded`, single `Module.Meridian.cpp`, 0 warnings (no unity collisions) |
| Mutation check: 5 bugs injected (rejected ability activation costs a charge; crossfade restarts from silence; prerequisite cycles unreported; hidden dialogue choices selectable; hub rooms not unlocked) | 6 tests failed with specific messages (`Ability.ActivationAndTargetFailure`, `Audio.CrossfadeWithoutHardCuts`, `Content.CrossReferenceRules`, `Dialogue.ChoicesRecordConsequences`, `Integration.EchoesSlicePlaythrough`, `Quest.CompletionEffects`); code restored byte-identical from backup; 40/40 pass again |
| `python -I Tools/Validation/validate_registers.py --self-test` / without flag | `Self-test: PASS`; `Registers: 0 error(s), 0 warning(s)` |

First commit check: a fresh `git clone` of the repo passes `sha256sum -c ProjectBrief/SHA256SUMS.txt` (67/67), LFS images included. `ProjectBrief/** -text` in `.gitattributes` keeps the design package byte-identical despite `core.autocrlf=true`.

Issues found and fixed during the work:
- Interface default bodies collided with UHT-generated ones. Removed; the header documents the generated defaults.
- File-local helper names would have collided in unity builds. Consolidated into `MeridianProfileAccess`, and the forced unity build is verified.
- Reading a missing save slot produced engine "failed to read" warnings. The code now checks existence first.

## 3. Not verified yet (honest gaps)

| Item | Why | Verified when |
|---|---|---|
| Travel subsystem runtime path (map load, `OnTravelReady`, `NotifyArrivalComplete`, travel-failure event) | Needs real maps + game mode; only the state machine is unit-tested | M1.10 graybox portal map |
| Interaction component world query (overlap, line of sight, view point) | Needs a level with collision; only the selection rule is unit-tested | M1.8/M1.10 |
| Subsystem/component wrappers (`UMeridian*Subsystem`, inventory component) | Thin wrappers over tested logic; not exercised inside a running game instance | M1.10 integration test |
| Asset Manager discovery of `MeridianWorld`/`MeridianQuest`/`MeridianItem` | Config added in `DefaultGame.ini`; no data assets exist yet | First data assets (M1.10) |
| Blueprint exposure of the APIs | Compiles; not opened in the editor UI (no usable GPU session) | GPU machine |
| Interaction implementers | Engine-generated defaults return `false`, so implementers **must** implement `CanInteract` | Documented in `MeridianInteractable.h` |
| Map load → `OnTravelReady` → `NotifyArrivalComplete` | The playthrough test requests travel and simulates the engine's travel failure; arrival is stood in for (no maps yet) | Graybox maps (next milestone) |
| `UMeridianAbilityComponent` in a running world (tick, target tags from actors, events) | Rules are tested; the component is a thin wrapper | Character milestone (M1.8) |
| Audio playback | `FMeridianAudioCrossfader` computes gains; nothing drives audio components yet; no sounds licensed | M1.9 + listening tests on a non-RDP machine |
| Dialogue/subtitle UI | Runner and subtitle rules tested; no widgets | UI milestone |
| Content validation on real assets | `Meridian.Content.ProjectAssets` currently finds 0 assets (passes vacuously) | First data assets |

## 4. Tool installs (M0.2)

Installed via winget on 2026-11-30; both installers' hashes were verified by winget and both exited 0.

| Tool | winget ID | Version | Executable | Verified by |
|---|---|---|---|---|
| Blender | `BlenderFoundation.Blender` | 5.3.0 (build date 2026-11-10) | `C:\Program Files\Blender Foundation\Blender 5.3\blender.exe` | `blender.exe --version` |
| Audacity | `Audacity.Audacity` | 4.0.2 (4.0.2.263060742) | `C:\Program Files\Audacity 4\bin\Audacity4.exe` | `winget list` (GUI not launched) |

Both are free/open-source (GPL); no cost. Blender `.blend` files and Audacity `.aup3` projects are already LFS-tracked in `.gitattributes`. Audio *listening* checks still need a non-RDP session (R1).

## 5. Remaining plan

Per decision 0002, functional work proceeds headless. Visual, performance and listening checks wait for D1.

**Next (functional, verified headless):**
- **M1.8:** player character, controller and camera (Enhanced Input, accessibility toggles); ability and interaction components on the character.
- **M1.9:** audio world-state subsystem driving audio components through `FMeridianAudioCrossfader`; bus sliders applied.
- **M1.10:**
  - script-generated graybox hub and W01 maps (engine basic shapes);
  - world/quest/item/ability/dialogue/audio data assets from `Docs/Design/W01_Echoes_Slice_Data.md`;
  - a game mode calling `NotifyArrivalComplete`;
  - functional tests: real map travel, arrival point, interaction and save/load.

**Waiting for D1 (GPU/review machine):** M0.6 benchmark and minimum spec, visual review of every map/asset, performance budgets, audio listening tests.

## 6. Machine/toolchain summary (from inspection)

- **Machine:** i7-8700 (6C/12T), 64 GB RAM, C: 358 GB free, D: 662 GB free, Windows 11 Pro 26200.
- **GPU — blocker for visual work:** Intel UHD 630 integrated, 2019-era driver. A GeForce GT 710 is registered but not present.
- **Session:** RDP, so rendering and audio are not representative.
- **Long paths:** Windows long paths are disabled, which is why the repo sits at a short root.
- **Software:**
  - Git + LFS and Python 3.12 are installed.
  - RealityScan 2.x and Twinmotion are also installed.
  - No audio editor was present before M0.2.

## 7. Open design decisions / conflicts
- C1, C5, C6, the protagonist voice approach and the slice questions have documented defaults in decision 0002. The owner can override any of them.
- **C7:** concept-board panels that conflict with written rules. Treat the board as mood reference only.
- Open questions in `Docs/Design/W01_Echoes_Slice_Data.md` and `Docs/Design/Cross_World_Dependencies.md` (Q2, Q3).

C2, C3, C4 and C9 were resolved by decision 0001.

## 8. Risks

| ID | Risk | Status |
|---|---|---|
| R1 | No suitable GPU; RDP session | **Open, blocking visual milestones** |
| R2 | Blender/audio tools missing | **Closed:** Blender 5.3.0 and Audacity 4.0.2 installed (§4) |
| R3 | MSVC banned-range | **Closed:** UBT accepted 14.44.35229 |
| R4 | Long paths | Mitigated by `D:\Dev\TheMeridian` and `core.longpaths=true` |
| R5 | Module rename cost | Mitigated by neutral code name `Meridian` |
| R6 | Scope | Milestone gates unchanged; vertical slice first |
