# Project Status — THE MERIDIAN: EIGHT WORLDS

> Updated 2026-12-03 by Claude Code. Decisions: `Docs/Decisions/0001-M0-owner-decisions.md`, `0002-autonomous-delivery-defaults.md` (owner: "complete this project end to end by yourself"), `0003-github-public-sync.md`, `0004-generated-placeholder-audio.md`, `0005-front-end-and-menus.md`, `0006-last-signal-defaults.md`, `0007-house-defaults.md`, `0008-wild-earth-defaults.md`, `0009-deep-blue-defaults.md`, `0010-last-train-defaults.md`, `0011-dreamwalker-defaults.md`, `0012-primeval-defaults.md`, `0013-finale-defaults.md`, `0014-accessibility-controls-defaults.md`, `0015-save-slots-defaults.md`, `0016-chapter-outcomes-and-open-questions.md`, `0017-encounters-defaults.md`, `0018-movement-and-pursuit-systems.md` (owner: "complete this project without any condition by yourself end to end"), `0019-primeval-species-roster.md`, `0020-asset-pipeline-credits-release-candidate.md`, `0021-field-book-player-screens.md` (owner: "implement the functions as much as you can"), `0022-side-missions-per-world.md`, `0023-asset-validation-and-report.md`, `0024-remaining-optional-content.md` (owner, 2026-12-03: "complete this project end to end").
> The first-session inspection findings (machine, toolchain, conflicts C1–C9) are kept in §6–§7 below.

| Field | Value |
|---|---|
| Date | 2026-11-30 |
| Repository path | `D:\Dev\TheMeridian` (local Git + LFS, branch `main`; first commit `322df82`, 2026-11-30) |
| Unreal project file | `Meridian.uproject` (C++ module `Meridian`) |
| Unreal Engine version | 5.8.3 (CL 58210709), launcher install `C:\Program Files\Epic Games\UE_5.8` |
| Compiler | MSVC 14.44.35229 (VS Build Tools 2022 17.14), Windows SDK 10.0.22621.0; accepted by UBT |
| Blender version | 5.3.0 (build 2026-11-10), `C:\Program Files\Blender Foundation\Blender 5.3\blender.exe` |
| Target OS/platform | Windows PC |
| Target minimum hardware profile | **Not set; blocked on D1 (GPU/review machine)** |
| Source control | Git 2.55 + Git LFS 3.7.1, local only (D5) |
| Current milestone | M0 done except M0.6; M1 (Echoes vertical slice, audio, front end, packaged build), M2 (Last Signal), M3 (The House That Remembers), M4 (Wild Earth), M5 (Project Deep Blue), M6 (The Last Train Home), M7 (Dreamwalker), M8 (Primeval), M9 (the Convergence finale), M10 (accessibility completion: remapping, colour vision, high-contrast HUD; save schema v3) M11 (save slots) and **M12 chapter outcomes (the Echoes archive, Last Signal's district power and the House's memory thread are player choices the world remembers; crew trust is heard later; the gates stay open after the ending; every open design question answered in decision 0016) and **M13 encounters (the Deep Blue canyon hunter: noise, light, route, concealment; the Dreamwalker sentinel that exists only in the present)**, then **M14 swimming and the piloted submersible, M15 driving the Last Train, M16 real gravity and the time trial, M17 pursuits, and M18 the Primeval species roster**, **M19 the asset pipeline end to end (the first original Blender props and the first CC0 asset, scale-checked), credits and a Shipping release candidate**, M20 rendered evidence, **M21 the Field Book (journal, inventory, map, train panel, hub console) with prompts from the player's bindings**, **M22 one more side mission in every world**, **M23 automated asset validation and the asset report**, and **M24 the rest of the worlds' optional content** done, verified headless. **The whole campaign is functionally complete as a graybox**; what remains needs the owner, a GPU machine (D1) or asset work (§5) |
| Build status | `MeridianEditor Win64 Development`: **Succeeded**, 0 warnings (adaptive and forced-unity builds). **Packaged Win64 Development build: Succeeded** (BuildCookRun, 0 warnings, 647 cooked packages); Shipping release candidate: Succeeded, 0 warnings, smoke test passed |
| Automated tests | **79/79 pass** headless (`Meridian.*`); mutation checks (M1, M1b, M2) confirm the tests catch injected bugs; **autoplay 450/450 steps** (editor and packaged build, rendered): the whole campaign from the main menu through chapters 1–8 (with one outcome choice in each of chapters 1–3, the canyon hunter and the cathedral sentinel, swimming and the piloted submersible, driving the Snow Pass, the Turning Room and its time trial, the House and Primeval chases, and the basin roster), the Field Book's pages and the prompts, the fifteen side missions of M22 and M24, and the finale, a trip back to Echoes after the ending, then remapping and colour settings, a second game in slot 2 (started, left, deleted) and a menu round trip, with real (silent) audio components (`Tools\Build\RunAutoplay.ps1`) |
| Manual tests | None by a person. The game has been rendered on this machine's integrated GPU (D3D11, about 3 fps), and the screenshots and clips of a full rendered run were looked at by Claude: they found four presentation bugs, all fixed (M20). Gallery: `Docs/Evidence/README.md`. A person's review on proper hardware is still to come (D1) |
| Asset licensing blockers | None. First free asset in: `PH-MODEL-0001` (Poly Haven, CC0, evidence in `Docs/Licenses/`); two project-original Blender props; remaining leads `NOT_DOWNLOADED`. Audit: `Docs/Licenses/LICENSE_AUDIT.md` |
| Audio blockers | Only generated placeholder sounds (project-original, decision 0004), never listened to. RDP session audio is not valid for listening tests |
| Next task | Owner review: play the packaged build on a GPU machine (D1), review decisions 0016–0019, and choose the asset and audio direction. The systems once held for D1 are built (M14–M18); what remains is tuning and review on D1, assets and people (§5) |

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

### M1c — Playable graybox vertical slice (decision 0002, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Content generator | Editor module `MeridianEditor`, commandlet `-run=MeridianBuildContent`. It writes the 13 slice data assets from `Dev/MeridianSliceSpec` (the same code the tests use) and both graybox maps. It refuses to save if content validation finds errors | Ran headless. The Asset Manager discovers the assets: travel registers 3 worlds, and `Meridian.Content.ProjectAssets` validates the 13 real assets |
| Graybox maps | **Hub** (`/Game/Hub_Meridian/L_Meridian_Hub`): concourse, Keeper, power puzzle, journal, map table, workshop, Echoes gate, locked Last Signal gate, Anchor cradle, archive wing. **Echoes** (`/Game/Worlds/W01_Echoes/L_W01_Echoes`): canopy route, stairs, terrace, survey-camp side quest, two memory anchors, archive seal, checkpoint beacon, root-beam pit, observatory, fragment, return gate. Engine basic shapes and movable lighting | Autoplay |
| Gameplay framework | `AMeridianGameMode`: profile bootstrap, arrival-point spawn, arrival completion + autosave, quest feedback.<br>`AMeridianCharacter`: camera, Enhanced Input built in code, interact / advance dialogue, world ability (incl. ending early), fall recovery, motion-blur setting.<br>`AMeridianPlayerController`, `AMeridianArrivalPoint`.<br>Data-driven `AMeridianInteractableActor` / `AMeridianObjectiveVolume` with `FMeridianGameplayAction`: start quest, complete objective, dialogue, travel with locked-gate explanation, restore charges, save, message.<br>`UMeridianDialogueSubsystem`, `UMeridianFeedbackSubsystem`.<br>Canvas `AMeridianHUD`: objective, prompt, subtitles + choices, charges, messages, text scale | Autoplay; 40/40 tests |
| Autoplay smoke test | `UMeridianAutoplaySubsystem` (excluded from Shipping; enabled by `-MeridianAutoplay`). Plays the whole slice in the real game (`-game -nullrhi`) and writes a JSON report | **34/34 steps** (`Saved/Autoplay/autoplay_sixth.json`) |
| Fixes found by the autoplay | • The survey camp gave no feedback before its side quest was available; it now says "Not yet".<br>• Pressing the ability during an active Memory Vision was silently refused; it now ends the vision early.<br>• Play-In-Editor map names (`UEDPIE_n_`) would have failed travel arrival; the prefix is now stripped.<br>• Regenerating a map crashed or refused to save; the builder now uses a fresh, fully loaded package | Autoplay re-run |

### M1.9 — World audio with generated placeholder sounds (decision 0004, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Placeholder sounds | `Tools/Audio/generate_placeholder_audio.py`: 10 original, seeded, procedurally synthesised WAVs in `SourceArt/Audio/Generated/`:<br>• loops: hub bed, Meridian theme, Echoes canopy bed;<br>• interface: interact, positive, refuse, save;<br>• Memory Vision activate and fail;<br>• gate travel.<br>Loops are rendered circularly (seamless). The script checks seams, clipping, DC offset and silent edges, writes `manifest.json` and owns the `GEN-AUD-*` register rows | Generator checks pass; `--check` confirms byte-identical regeneration; spectrograms inspected (two click risks found and fixed: truncated reverb tails, unfaded stream bubbles). **Not listened to** |
| Licence category "Project-original" | `validate_registers.py`: a project-original entry's `SourceURL` must be the repository tool that made it | Self-test PASS (new cases); registers 0 errors |
| Import | `MeridianAudioImport` in `-run=MeridianBuildContent`: imports a sound when its source hash changes; loops get `bLooping` + `PlayWhenSilent`. Audio states and Memory Vision cues are now written | Second run: `0 imported or updated` |
| No-churn content build | The commandlet compares each existing asset property by property and saves only what the spec changed (texts compare by display string) | Re-run after restoring the committed assets: `1 written, 14 unchanged` (only the ability, which gained its cues) |
| World-audio runtime | `UMeridianAudioSubsystem`:<br>• persistent 2D layers driven by `FMeridianAudioCrossfader`;<br>• the crossfade starts when the gate opens; shared layers never restart;<br>• a map opened directly enters its state in `AMeridianGameMode::BeginPlay`;<br>• the profile's bus sliders are applied every frame;<br>• works without an audio device | `Meridian.Integration.WorldAudio`; autoplay |
| Interface cues | `EMeridianFeedbackKind` on `PushMessage` (Positive / Refusal / Saved / Info); interact click on success; ability Activate/Fail cues; gate cue; 0.15 s de-duplication. Cue sounds are configured in `DefaultGame.ini` (`UMeridianAudioConfig`); `/Game/Core/Audio` is always cooked | Same |
| Headless audio verification | `RunAutoplay.ps1` uses `-DeterministicAudio` (non-realtime renderer: real components, nothing sent to the speakers); `-NoSound` covers the no-device path | Autoplay **40/40** with each |

### Packaged build smoke test ("launch packaged build" acceptance)
| Item | Implemented as | Verified by |
|---|---|---|
| Win64 Development package | `RunUAT BuildCookRun -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory=D:\Builds\Meridian` (outside the repository) | `BUILD SUCCESSFUL`, 4 min 18 s, 0 warnings, 0 errors |
| Packaged autoplay | `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe`: the same 40-step playthrough on the cooked, packaged game. The non-realtime audio renderer is linked into non-Shipping game builds, so the packaged run has real audio components too | **40/40 steps, exit 0** (`Saved/Autoplay/autoplay_packaged_m19b.json`; `audioDevice: true`) |
| Fix found | `RunAutoplay.ps1` did not wait for the packaged exe (a GUI-subsystem program), so it reported "no report" while the game was still running. It now waits with `Start-Process -Wait` and uses the process exit code | Re-run above |

### M1.11 — Front end: main menu, pause, settings (decision 0005, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Main-menu map | `/Game/UI/L_MainMenu` (generated graybox backdrop), `AMeridianMenuGameMode` (spectator, hub audio state, main menu); `GameDefaultMap` points here | Autoplay starts here |
| Game flow | `UMeridianFrontEndSubsystem`:<br>• Continue (summary: world + save time);<br>• New Game (confirmation over an existing save);<br>• Return to Main Menu (saves first);<br>• Quit;<br>• settings (pending before a profile exists; clamped; applied live; saved on leaving the screen);<br>• backup-restore notice | `Meridian.Integration.FrontEndFlow`; autoplay |
| Menus | `UMeridianMenuSubsystem` (Slate from code):<br>• main, pause, settings and two confirmations;<br>• keyboard, mouse and gamepad; Escape/B goes back; Escape/Start toggles pause (`IA_Pause`, works while paused);<br>• fonts follow the text-size setting | Autoplay (`widget=1`: the widgets are built and added to the viewport even headless) |
| Settings screen | 8 audio sliders; subtitles, speaker names, subtitle size and background; text size; camera shake; motion blur; reduce flashing; interact hold/toggle; reset to defaults | Autoplay: subtitle size Large, text 1.25×, music 60 % → applied live (theme 0.349 = gain × 0.6) and on disk after Back |

### M2 — Chapter 2, Last Signal (decision 0006, verified headless; design data `Docs/Design/W02_LastSignal_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Detection model | `MeridianStealth::`: view cone; distance-weighted suspicion; Unaware/Suspicious/Alerted with alert hold, drain and hysteresis | `Meridian.Stealth.ViewCone`, `.SuspicionIsReadableAndFair` |
| Signal Hijack rules | `MeridianHijack::`: powered/exposed checks with reasons; bounded (≤ 120 s), temporary, no stacking; refusals do not extend effects | `Meridian.Stealth.HijackIsBoundedAndExplained` |
| Stealth actors | `AMeridianSecurityDetector`: camera sweep or drone patrol; line of sight; alert cue, message and recovery.<br>Network actors:<br>• `AMeridianSignalNode`: camera loop, drone reroute, distraction, door unlock, power cut;<br>• `AMeridianDoor`: never closes on the player; fails open without power;<br>• `AMeridianPowerSwitch`;<br>• `AMeridianHazardVolume`.<br>`UMeridianStealthSubsystem` (HUD + audio); interactables can refuse an ability before it is spent (`CanRespondToAbility`) | Autoplay |
| Adaptive audio | `bWorldDefault` + `AlertStateId` on audio states; `SetSecurityAlert` switches the mix while alerted. Generated sounds: rain bed, tension pulse (100 bpm), hijack cue, detection sting | `Meridian.Integration.WorldAudio`; autoplay |
| Content | World W03 (locked gate); quests 2.1–2.4 + side quest; ability `Ability.SignalHijack`; 2 audio states; world-state key `Anchor_LastSignal_Restored` | `Meridian.Content.*`, `Meridian.World.StateRegistryRules` |
| Graybox map | `/Game/Worlds/W02_LastSignal/L_W02_LastSignal`: underpass → market → camera checkpoint or flooded tunnel → yard → Relay Tower (hacked front door or powered-down maintenance door, distractable camera, sealed node) → transit platform. The hub gains the transit console, the transit wing and the House gate | Autoplay |
| Safe travel to unbuilt worlds | `RequestTravel` refuses a world whose map does not exist (`MapUnavailable`) before changing anything | Autoplay: the House gate refuses; the player stays in the hub |
| Fixes found by the autoplay | • An alert mix without the theme made it restart after every escape; the theme now stays, quieter.<br>• An engine-side load failure for an unbuilt world would have dropped the player at the main menu; travel now refuses first | Autoplay re-run |

### M3 — Chapter 3, The House That Remembers (decision 0007, verified headless; design data `Docs/Design/W03_House_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Spatial Echo | Untargeted pulse ability, broadcast through `UMeridianAbilityEventSubsystem` | Autoplay |
| Hidden connections | `AMeridianHiddenPassage`:<br>• revealed by a pulse within 900 cm, only once its clues are found (otherwise a hint);<br>• opened by the player's choice;<br>• state restored from quest progress after a load | Autoplay: hint before the clues, reveal after, opening by choice |
| Authored room states | `AMeridianRoomStateActor`: quest-driven geometry with a shared cue (`SW_RoomShift`) and a message | Autoplay: the attic stair appears when 3.3 completes |
| The presence | Detector extensions:<br>• footsteps (`MovementCueSound`);<br>• custom alert message;<br>• reduced intensity: half-speed noticing, 60 % patrol speed, a spoken warning | Autoplay, run with reduced intensity on: warning, caught after 4.4 s, heartbeat mix, back in the hall with progress kept |
| Journaled clues | `GrantEvidence` action | `Meridian.Integration.GrantEvidenceAction` |
| Content | Worlds W03 (map) and W04 (locked gate); quests 3.1–3.4 + side quest; ability `Ability.SpatialEcho`; 2 audio states; key `House_MemoryThread_Resolved`. Generated sounds: house tone, dread heartbeat, Spatial Echo cue, room-shift cue, presence footsteps | `Meridian.Content.*`, `Meridian.World.StateRegistryRules` |
| Graybox map | `/Game/Worlds/W03_House/L_W03_House`: front hall (safe exit) → gallery → drawing/dining/library → hidden doorway → family wing with the presence → attic. The hub gains the cartography table, the Crew Quarters and the Wild Earth gate | Autoplay |

### M4 — Chapter 4, Wild Earth (decision 0008, verified headless; design data `Docs/Design/W04_WildEarth_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Confidence model | `MeridianEcology::`: signs are journal evidence; each kind counts once; possible/probable/confirmed, never certain; wording that keeps uncertainty visible | `Meridian.Ecology.ObservationsCarryConfidence` |
| Two behaviour sets | Skittish (watch, then flee) and territorial (display, then one bluff charge that pushes the player back, harmless); disturbances counted | `Meridian.Ecology.WildlifeBehaviourSets`; autoplay |
| Field actors | `AMeridianWildlife`:<br>• routes, alternate routes on quest conditions, retreat point, calls;<br>• Field Ecology response: a sighting only in view and at a respectful distance; a call within earshot, through walls.<br>`AMeridianFieldSign` (tracks); `AMeridianCameraTrap` | Autoplay |
| Content | Worlds W04 (map) and W05 (locked gate); quests 4.1–4.4 + side quest; ability `Ability.FieldEcology`; audio state; key `WildEarth_Corridor_Status`; generated sounds: forest bed, Field Ecology cue, lynx call | `Meridian.Content.*`, `Meridian.World.StateRegistryRules` |
| Graybox map | `/Game/Worlds/W04_WildEarth/L_W04_WildEarth`: forest edge → blocked corridor → marsh → field station. The hub gains the research bench, the Research Lab and the Deep Blue gate | Autoplay |
| Autoplay robustness | Stand points are validated (capsule room + line of sight, 8 directions); cooldown waits check the real game-time cooldown | 134/134 |

### M5 — Chapter 5, Project Deep Blue (decision 0009, verified headless; design data `Docs/Design/W05_DeepBlue_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Dive rules | `MeridianDive::`:<br>• air drains faster deeper and refills at the surface or air stations;<br>• warnings at 50/25/10 %, each once per dive;<br>• suit rating 40 m: a warning, then a forced ascent after 4 s | `Meridian.Dive.OxygenIsBoundedAndWarned`, `.PressureWarnsBeforeAscent` |
| Diving in the world | `UMeridianDiveSubsystem` + `AMeridianWaterVolume` + `AMeridianAirStation`:<br>• depth from the water surface;<br>• warnings; out of air or forced ascent → tether recovery to the dock (progress kept);<br>• the underwater mix while submerged;<br>• HUD: air time left at this depth, depth vs the rating | Autoplay |
| Echo Pulse | 3 charges (6 s recharge), 1 s cooldown. `AMeridianSonarTarget` + wildlife: a directional cone that needs line of sight; typed returns with distance | Autoplay (no return from a vault behind a wall) |
| Submersible | `MovePlayer` action, run only on the player's choice (graybox ride) | Autoplay |
| Content | Worlds W05 (map) and W06 (locked gate); item `Item.PowerCell.W05`; quests 5.1–5.4 + side quest; ability `Ability.EchoPulse`; 2 audio states; key `DeepBlue_Station_Status`; generated sounds: dock bed, underwater bed, Echo Pulse cue. The hub gains the gate resonator, the Observation Ring and the Last Train gate | `Meridian.Content.*`, `Meridian.World.StateRegistryRules` |
| Test upkeep | `Meridian.Integration.WorldAudio` now checks the alert variant on the real Last Signal states (fixture fallback) and an empty world ID for the refusal, so new chapters no longer break it | 50/50 |

### M6 — Chapter 6, The Last Train Home (decision 0010, verified headless; design data `Docs/Design/W06_LastTrain_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Train Command rules | `MeridianTrain::`: five presets within a 6-unit budget, saved with the train; needs checks with plain refusals; carriage coupling rules | `Meridian.Train.PowerPlansAreUnderstandable`, `.CarriagesCoupleOnce` |
| Train actors | `AMeridianPowerPanel`, `AMeridianPowerGate` (departures, the field-lab upgrade), `UMeridianTrainSubsystem` (the ability cycles the plan); actions `TrainInstallCarriage`, `TrainSetPassenger`; HUD power line | Autoplay |
| Content | Worlds W06 (map) and W07 (locked gate); quests 6.1–6.4 + side quest; ability `Ability.TrainCommand`; dialogues `Dialogue.W06.MaraIntro`, `.RouteChoice`; key `Train_Crew_Trust`; audio state; generated sounds: yard bed, departure, Train Command cue. The hub gains the rail-platform console, the Rail Platform and the Dreamwalker gate | `Meridian.Content.*`, `Meridian.World.StateRegistryRules` |
| Graybox map | `/Game/Worlds/W06_LastTrain/L_W06_LastTrain`: rail yard → carriage → ruined station → junction | Autoplay |

### M7 — Chapter 7, Dreamwalker (decision 0011, verified headless; design data `Docs/Design/W07_Dreamwalker_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Dream Rules | `MeridianDream::`: fields holding gravity and/or time (at most two rules), turning and resetting, stabilised fields refuse, matter placement per state, geometry safety (fills the player's space, removes their only ground, blocked landing) | `Meridian.Dream.RulesAreLearnable`, `.ChangesNeverTrapThePlayer` |
| Dream actors | `AMeridianDreamField`, `AMeridianDreamAnchor` (gravity ring or time lens, with preview), `AMeridianDreamMatter`, `AMeridianDreamResetStone`, `AMeridianDreamRuleStone`, `UMeridianDreamSubsystem`; HUD field line | Autoplay |
| Engine-side additions | `UMeridianAbilityEventSubsystem::OnAbilityCheck` (a world system refuses an ability before it is spent; reason `AbilityRefusedHere`); action `UnlockAbility`; reasons `DreamFieldAtRest`, `DreamRuleNotHeld`, `DreamChangeUnsafe`; tag `Arrival.W08.Entry` | Autoplay, build |
| Content | Worlds W07 (map) and W08 (locked gate); quests 7.1–7.4 + side quest; ability `Ability.DreamRules`; dialogue `Dialogue.W07.Reflection`; key `Dreamwalker_RuleMastery`; audio state; generated sounds: dream bed, gravity cue, time cue. The hub gains the interface socket, the Navigation Gallery and the Primeval gate | `Meridian.Content.*`, `Meridian.World.StateRegistryRules` |
| Graybox map | `/Game/Worlds/W07_Dreamwalker/L_W07_Dreamwalker`: arrival island → archipelago → inverted garden → mirror city → cloud cathedral and observatory | Autoplay |

### M8 — Chapter 8, Primeval: The Lost Kingdom (decision 0012, verified headless; design data `Docs/Design/W08_Primeval_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Field Study | `MeridianEcology::IsObservationAbility` (Field Ecology and Field Study), signs filed per world (`Evidence.W08.Sign.*`), confidence read across worlds; ability `Ability.FieldStudy` unlocked by the field kit | `Meridian.Ecology.FieldStudySharesTheRules` + autoplay |
| Predator | `AMeridianSecurityDetector` gains `bAlwaysWarnWhenSuspicious` and `ReadoutLabel` (HUD "Predator: …"; the House presence now reads "Presence: …"). The guardian patrols the ash field with footfalls, a warning, a rumble and recovery to the edge | Autoplay |
| Room states | `AMeridianRoomStateActor` also refreshes when a conversation ends, so a choice changes the world at once | Autoplay (the nest cordon) |
| Content | World W08 (map); quests 8.1–8.5 + side quest; dialogue `Dialogue.W08.StationChoice` (`Choice.W08.BasinPriority`); audio state; generated sounds: basin bed, Field Study cue, Triceratops call, guardian footfalls and rumble. The hub gains the Primeval research archive, the Workshop door, and the Primeval gate now starts 8.1 | `Meridian.Content.*` (no warnings left) |
| Graybox map | `/Game/Worlds/W08_Primeval/L_W08_Primeval`: floodplain → river delta → field station → fossil corridor → the guardian's ash field | Autoplay |

### M9 — Finale, The Convergence (decision 0013, verified headless; design data `Docs/Design/Finale_Convergence_Data.md`)
| Item | Implemented as | Verified by |
|---|---|---|
| Epilogue | `MeridianEpilogue::Compose`: the ending family's paragraph, a line per outcome the save holds (anchors, House, corridor, station, trust, reflection, basin, the oldest fracture), the Meridian's closing line; no collectibles | `Meridian.Finale.EpilogueReflectsTheWorldState` |
| Decision rules | Condition type `WorldStateEnumIs` (negatable); key `Convergence_Choice`; action `ShowEpilogue`; menu screen `Epilogue` (pauses; Continue returns to the Meridian) | `Meridian.Finale.EnumWorldStateConditions`, `Meridian.World.StateRegistryRules` |
| Content | Quest `Quest.W00.Convergence` (after 7.4 and 8.5); dialogue `Dialogue.W00.Convergence` (three families + "Not yet"). Hub: overlap pieces while the finale is active, the Convergence table (gated by rule mastery), the commit core, one final shape per family | `Meridian.Content.*`, autoplay |

### M10 — Accessibility completion (decision 0014, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Remapping | `MeridianControls`: 11 slots (keyboard and gamepad). Reserved keys are refused; a taken key swaps; validation rejects duplicates. The mapping context is rebuilt from the profile (`UMeridianInputConfig::ApplyBindings`). Settings > Controls captures the next key (Escape cancels). Prompts show the player's key | `Meridian.Controls.RebindingIsSafe`, autoplay |
| Colour vision and contrast | `MeridianHudPalette`: Standard, Red-green and Blue-yellow sets for every HUD state colour, with text labels kept. High-contrast HUD plates. Both in Settings | `Meridian.Controls.HudColoursStayDistinct` (it caught a blue-yellow set whose calm and danger were too close in lightness; fixed) |
| Save schema v3 | `Settings.Controls`, `ColourVision`, `bHighContrastHud`; v2→v3 migration; bindings validated | `Meridian.Save.V2ToV3AddsControls`; the autoplay loads a real v2 save at launch |

### M11 — Save slots (decision 0015, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Slots | Three profiles, `Slot1`–`Slot3` (the existing save is slot 1). `UMeridianFrontEndSubsystem`: `GetSlots`, `SelectSlot`, `FindLatestSlot`, `LoadGame`, `DeleteSlot`. `-MeridianSaveSlots=<Name>` gives a run its own slots (it replaces `-MeridianProfile`) | `Meridian.Integration.SaveSlots` |
| Menus | Main menu: Continue (the newest readable save, named by slot), New Game, Load Game, Settings, Quit. The picker (`SaveSlots`): a new game in an empty slot starts at once; a filled slot asks first. Load Game has Delete with its own confirmation (`ConfirmDeleteSave`, Cancel focused). Pause can neither open over these screens nor close them | `Meridian.Integration.SaveSlots`, autoplay |
| Safety | A damaged save is listed as unreadable, skipped by Continue and never changed, and can be deleted. A failed load keeps the previous selection. Deleting the profile in memory closes it, so quitting does not write it back | `Meridian.Integration.SaveSlots` |
| Launch settings | `PrepareMainMenu`: before any game is loaded, the menu takes the newest save's settings (text size, audio, controls) | `Meridian.Integration.SaveSlots`; autoplay run 2 opened the menu at text 1.25 / music 0.60 from the previous run's save |

### M12 — Chapter outcomes and the open questions (decision 0016, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Echoes outcome | `Dialogue.W01.ArchiveChoice` when the fragment comes free: `Choice.W01.ArchivePriority` = Preserved / Extracted / Stabilized. Hub archive-wing exhibit (`ArchiveExhibit*` room states and a note), the Keeper's archive answer (`AskArchive<Value>`; plain `AskArchive` when no choice was recorded), a revisit line in Echoes, an epilogue line | `Meridian.Outcomes.ChapterChoices`, `Meridian.Outcomes.KeeperRemembers`, autoplay |
| Last Signal outcome | `Dialogue.W02.DistrictPower` (the Signal Engineer) at the transit relay: `Choice.W02.DistrictPower` = Survivors / Gate. Lamp strings over the market and platform, or a conduit to the gate; in the hub, the survivors' radio or a stabiliser ring over the gate; revisit lines; an epilogue line | `Meridian.Outcomes.ChapterChoices`, autoplay |
| House outcome | `Dialogue.W03.MemoryThread` (the occupant) at the hidden plan: `Choice.W03.MemoryThread` = Preserved / Released (`House_MemoryThread_Resolved` unchanged). The Keeper's "I went to the House" topic, revisit lines, the epilogue's House line | `Meridian.Outcomes.ChapterChoices`, `Meridian.Outcomes.KeeperRemembers`, autoplay |
| Crew trust | New dialogue condition `WorldStateIntAtLeast` (appended). `Train_Crew_Trust` >= 6: Mara on the radio on arriving in chapters 7 and 8, and the crew's support point on the hub's rail platform (restores charges, saves); otherwise quiet lines | `Meridian.Outcomes.TrustConditions`, autoplay |
| After the ending | Every gate stays open in all three endings; worlds remember their outcomes on a revisit | autoplay (Echoes and back after the epilogue) |
| Open questions | Every question in `Docs/Design/*_Data.md` answered in decision 0016 (built, unchanged, next, or waiting for D1/assets) | review |

### M13 — Encounters (decision 0017, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Canyon hunter (5.3) | A detector (`CanyonHunter`) dormant until 5.3 (`ActiveWhen`), patrolling the canyon lip; hears Echo Pulse within 13 m (`HearingRadiusCm`, `HeardAbilities`); follows the lure's light (`bApproachesDistraction`, the new `DistractDetector` action on the `LureBeacon` lever); a kelp bed hides the southern approach. Seen: back to the settlement steps, unharmed. Cues `SW_HunterGlide`, `SW_HunterTurn`, `SW_LureBeacon` | autoplay (wake, noise, calm, lure, unseen walk) |
| Cathedral sentinel (7.4) | `AMeridianDreamSentinel`: a detector that exists only in the present; dormant and hidden while the cathedral field is in the past. Seen in the present: folded back to the cathedral door. Cue `SW_SentinelWake`. The plaque moved toward the door | autoplay (caught in the present, absent in the past, no alert afterwards) |
| Challenge room and time trial | Built in M16 (decision 0018 G1–G4) | below |

### M14 — Swimming and the piloted submersible (decision 0018 S1–S7, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Swimming | One character, a new state.<br>• **Jump** in open water kicks off: free 3D swimming (the engine's flying mode with water drag).<br>• Jump rises; the new remappable **Descend** control (C / left shoulder) sinks.<br>• Sinking onto the seabed puts the boots down again.<br>• At the surface the swimmer breathes and refills, and hauls out onto a ledge near the waterline. | autoplay (kick off, swim into the chamber, sink to its floor, rise and breathe, haul out at the dock) |
| Ruin chamber | Optional room six metres up on a pillar; side quest `Quest.W05.RuinChamber`, reward `Evidence.W05.ChamberMural` | autoplay |
| Submersible | `AMeridianSubmersible`, a vehicle the character boards. The character stays the pawn: it hides inside, the view moves to the hull, the controls are routed to it.<br>• **Handling:** throttle, turn, rise and sink; acceleration, braking and drag.<br>• **Collision:** a swept hull. A scrape slows and slides it (`SW_HullScrape`).<br>• **Tether:** 38 m from the lip winch.<br>• **Docking:** at the airlock. The cabin is dry.<br>• **The canyon:** two walls and a rock shelf. | `Meridian.Vehicle.SubmersibleHandling`; autoplay (scrape the north wall, hit the end of the tether, assist flies the route and docks) |
| Vehicle assist | New accessibility option (save v4): the submersible flies its authored route; the train drives itself | unit tests; autoplay |
| Save v4 | Vehicle assist, timing assist and instant gravity turns (v3 → v4 migration) | `Meridian.Save.V3ToV4AddsAssists` |

### M15 — Driving the Last Train (decision 0018 T1–T4, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| The Snow Pass | The departure lever puts the player in the cab (`AMeridianTrainCab`) for 620 m of line.<br>• **Controls:** forward is power, back is brake.<br>• **The curve over the ice:** 30 km/h, with the brakes at half strength on the ice. Over the limit, the wheels slip and the emergency brake stops the train (`SW_TrainBrake`).<br>• **The platform window:** stop in it to arrive. Running past it, Mara backs the train up. | `Meridian.Vehicle.TrainDriving`; autoplay (full power slips on the curve, then careful power and brake arrive at the station) |

### M16 — Real gravity and the time trial (decision 0018 G1–G4, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| The Turning Room | An optional challenge room (waystone on the arrival island after 7.1).<br>• **Gravity plates** turn the player's own gravity (UE custom gravity): walk the ceiling upside down over a pit and drop onto the far floor.<br>• **The controller:** a gravity-aware player controller keeps looking and walking relative to the current floor; the camera rolls with a turn.<br>• **Safety:** falling "up" out of the room sets you back at the door. | `Meridian.Dream.RealGravityFollowsTheFloor`; autoplay (the roll, the ceiling walk, the drop, the fall-up safety with the instant-turn option) |
| Time trial | The plinth: gates in order and a 14 s limit.<br>• **Timing assist:** relaxed 21 s, or untimed.<br>• **Best time** saved (`Dream_TrialBestTenths`).<br>• **Timeout** returns you to the start.<br>• **Reward:** `Quest.W07.TurningRoom`, `Evidence.W07.TurningShard`. | autoplay (timeout; a run inside the limit; an untimed run that keeps going past 14 s and does not replace the best) |

### M17 — Pursuits (decision 0018 P1–P4, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Pursuit | A detector option (`bPursues`): fully alerted, it chases instead of recovering you at once.<br>• **Caught** (within reach): the usual recovery.<br>• **Escape:** reach a safe zone, or break sight for long enough, and it forgets you.<br>• **Reduced pursuit intensity** (now in the settings menu): 30% slower, and it gives up twice as fast. | autoplay |
| House presence | Chases through the walls of the family wing. The library is the escape (`SW_PresenceRush`) | autoplay (seen, chased, escape through the hidden doorway; no catch) |
| Primeval guardian | Charges at 3.8 m/s, blocked by rock (`SW_GuardianCharge`). A two-metre rock gap is the escape, and the crossing objective moved beyond it | autoplay (the chase and escape, then the unseen crossing with no new chase) |

### M18 — The Primeval species roster (decision 0019, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| Brachiosaurus, Stegosaurus, Spinosaurus | Graybox bodies sized to each animal, each with its own behaviour and sign:<br>• Brachiosaurus: slow, wary at scale;<br>• Stegosaurus: spacing and a tail warning;<br>• Spinosaurus: a river-edge wader, its hunting labelled as interpretation.<br><br>Side quest `Quest.W08.BasinRoster`, reward `Evidence.W08.BasinRoster` | autoplay (each sign read; each animal filed with Field Study, undisturbed; the Stegosaurus's tail warning from too close) |

### M19 — The asset pipeline end to end, credits and a Shipping release candidate (decision 0020, verified headless)
| Item | Implemented as | Verified by |
|---|---|---|
| First original Blender assets (backlog P2) | `Tools/Blender/make_original_props.py`, run headless in Blender 5.3, makes `SM_CalibrationCube_1m` (1 m) and `SM_MeridianGateRing`.<br>• **Each gets:** a `.blend`, an FBX with `UCX_` collision, the brief's QA report and an export note.<br>• **The gate ring:** the main menu's backdrop. | `Meridian.Content.ImportedProps`; the QA reports (all `BASIC_CHECKS_PASSED_NEEDS_VISUAL_REVIEW`) |
| First free asset end to end (backlog P0) | Poly Haven "Ceramic Vase 04" (CC0) by James Ray Cock: FBX plus colour, normal and roughness maps, MD5-checked against the API.<br>• **Evidence:** in `Docs/Licenses/PH-MODEL-0001_*`.<br>• **Register:** row `PH-MODEL-0001`.<br>• **In Unreal:** imported with a material built from its maps. | `validate_registers.py` (0 errors); `Meridian.Content.ImportedProps` (its published 18.3 × 18.2 × 34.2 cm) |
| Calibration and review level (backlog P0, P2) | `/Game/Props/L_PropReview`: every prop beside a 1.75 m figure and a 1 m plinth (not cooked). The calibration cube caught a 100× unit error on the first import; fixed with Convert Scene Unit | `Meridian.Content.ImportedProps` (cube 100 cm) |
| Licence audit and credits (backlog P4) | Main menu → **Credits** (engine notices, the CC0 author, the engine font, the project-original work). `Docs/Licenses/LICENSE_AUDIT.md` | `Meridian.Content.CreditsCoverThirdParty`; autoplay (credits screen) |
| Release candidate (backlog P4) | A Shipping package (`D:\Builds\MeridianShipping`). With `-MeridianSmokeQuit`, the game writes a marker once the main menu is up and quits; `Tools/Build/RunShippingSmoke.ps1` checks the marker and exit code 0 | the smoke test below |

### M20 — Rendered evidence, and the presentation bugs it found (verified)
| Item | Implemented as | Verified by |
|---|---|---|
| This machine can render | The packaged game falls back to DirectX 11 (SM5) on the Intel UHD 630 over Remote Desktop: roughly 3 frames per second at 1280x720, graybox. Not a performance or final-visuals platform, but enough to look at the game | the capture runs |
| Evidence capture | `RunAutoplay.ps1 -Capture <dir>` runs the full-campaign autoplay with rendering on:<br>• it saves stills (UI included) at 38 key steps;<br>• it records frames during six sequences: swimming, the submersible, the train, real gravity, and the two chases.<br><br>`Tools/Evidence/make_evidence.py` turns them into `Docs/Evidence/` (JPG stills, MP4 clips at their real capture rate, GIF previews, a highlights reel, a captioned gallery). The README shows three previews | `Docs/Evidence/README.md` |
| Presentation bugs found by looking | **Raw IDs:** the HUD showed raw IDs as quest and objective titles ("Quest.W01.RootsThroughStone"). Titles are now readable (`MeridianSlice::ReadableTitle`).<br>**Overlap:** the top-right readouts drew over each other (Predator over Air). They now stack.<br>**Message width:** long messages ran into that column. They now wrap.<br>**Bleed-through:** the HUD showed through menus. It now steps aside while a menu is open. | `Meridian.Content.ReadableTitles`; the before/after stills in `Docs/Evidence/README.md` |
| Harness fixes found on the way | **Gravity comfort check:** it was timing-based and could not tell a cut from a 0.6 s roll at 3 fps. The controller now counts cuts and rolls.<br>**Runner arguments:** `RunAutoplay.ps1` mangled its arguments when not capturing (a one-item PowerShell list). Fixed | the runs below |

### M21 — The Field Book: journal, inventory, map, train panel, hub console; prompts from the bindings (verified)
| Item | Implemented as | Verified by |
|---|---|---|
| The five main screens of 04_UI_UX.md | **The Field Book** (decision 0021): one paused book with five pages, opened and closed with its own key (Tab, remappable; View on a gamepad). LB / RB or 1–5 turn the pages; Escape and B close it.<br>• **Journal:** active quests (tracked first; any can be tracked), each with its world, summary and current objectives; finished quests in campaign order; evidence in words; decisions in the player's own chosen line; species dossiers; people.<br>• **Inventory:** carried and stored items with name, category, quantity and description; a category filter and a search; store and take in the Meridian only.<br>• **Map:** a north-up sketch drawn from the level (arrival points, gates, found landmarks, the tracked quest's open objectives, the player's arrow, a scale bar), with each objective also listed as text ("Restore Power Path: 9 m south-west"). Landmarks are found by walking within 15 m, and the save keeps them.<br>• **Train panel:** carriages, power plan (set from the book while aboard), passengers, crew trust, the next line.<br>• **Hub console:** every route with its state and progress, leads that can start now, restored rooms, a station log of the tracked outcomes, recent messages. The hub's navigation table opens it; the expedition journal opens the journal | `Meridian.UI.FieldBook.Journal`, `.Inventory`, `.TrainAndConsole`, `.MapDirections`; 17 new autoplay steps (every page, both keys, page turning, storage, refusals, the train's power from the book) |
| Prompts from the player's bindings | Authored text names actions as tokens (`[Ability]`, `[FieldBook]`, ...). Every message, the HUD's ability and interact lines, dialogue choices, the swimming hint, the vehicle status and the train's refusal show the player's key for the device last used ("[Q]", or "[Y]" on a pad). Gamepad buttons use the Xbox layout's labels | `Meridian.Input.PromptTokens`; autoplay: Memory Vision's hint reads "[Q]", and the gamepad prompts read Y and View |
| Words instead of IDs | **Summaries:** every quest has the mission board's one-line summary (the brief's mission records require one).<br>**Items:** the three items have names and descriptions; they had shown their raw IDs.<br>**Clues:** all 35 clues have a title and a sentence from their scene. | `Meridian.Content.FieldBookWords` |
| Packaged-build labels | Enum display names exist only in the editor, so a packaged game showed raw enum names (Settings read "RedGreen", "ExtraLarge", "Relaxed"). The Settings screen and the book now use explicit labels | code review of `UEnum::GetDisplayNameTextByIndex`; `Meridian.Content.FieldBookWords` checks the book's labels |
| The prologue's "learn the journal and map" | Opening the journal completes the optional "Review Journal" objective | autoplay |
| Found by looking (rendered run of the packaged build) | **Map labels:** in the busy hub, the labels piled on top of each other. They are now placed by importance (objective, gate, arrival, landmark) in the first free place of four, so none overlap. A marker always shows; a label with no free place is left out, except the tracked objective's.<br>**Hub route:** the Meridian's route read "0 of 1 main missions"; it now describes the station.<br>**Current tab:** its [ ] marker was clipped on the widest tab (only colour was left to show it); the tabs have less padding now | the stills of run `m21` (before) and of runs `m22b` and `m22c` (after: no overlapping labels, the hub route reads right, the current tab keeps its marker); pairs in `Docs/Evidence/README.md` |

### M22 — One more side mission in every world (verified)
| Item | Implemented as | Verified by |
|---|---|---|
| Eight side missions from the worlds' optional-content lists | Decision 0022, one per world:<br>• **W01 Artifact Provenance:** Memory Vision on a tablet found out of place; the archive plinth accepts it only once its past is known.<br>• **W02 Hidden Broadcast:** a junction's loop, with its code in a roof cache.<br>• **W03 Object Histories:** three objects in three rooms remember one evening.<br>• **W04 Nest Survey:** count from the stakes; walking up to a nest flushes the bird.<br>• **W05 Specimen Log:** two reef specimens and a slate by the air bell.<br>• **W06 The Driver's Logbook:** Ilya's father's logbook, which warns about the interchange.<br>• **W07 The Cartographer's Sketches:** three views of one gate.<br>• **W08 Fossil Map:** three outcrops placed outside the herds' comfort distance, then the comparison.<br>Each has a summary and a clue in words (the Field Book shows both), and every refusal says what is missing. No save-schema change. The world data docs list them | `Meridian.Content.FieldBookWords` (every new quest and clue has its words); content validation; autoplay: 423 steps, including each mission's refusals and completion |
| Harness and tooling found on the way | **Autoplay:** pressing Memory Vision while an earlier vision is still running ends that vision (Ok, nothing new). The autoplay now waits for the vision to end, as a player would.<br>**Autoplay retries:** at the river crossing a Triceratops can walk between the player and the camera-trap post, leaving nothing in focus. One rendered run failed there (the earlier ones passed by timing). An action that found nothing in focus now stands again and retries, up to five times. A press with nothing in focus does nothing, so a retry never doubles an action.<br>**Evidence gallery:** before/after pairs are matched by step name, not step number (numbers shift when steps are added).<br>**GitHub sync:** a session transcript over 40 MB is now published as parts (GitHub refuses files over 100 MB; this session's had reached 57 MB), and the credential helper no longer duplicates itself on every sync | the runs below; the exporter's self-test |
| Found by looking (rendered run `m22`) | **HUD on bright floors:** white HUD text nearly vanished over Last Signal's pale yard. Every HUD line now sits on a soft dark plate (40%; the high-contrast option keeps its 85% plate).<br>**Map:** with labels no longer overlapping, a landmark's dot could still land on a label's text. All markers are now placed before any label.<br>**Titles:** two titles made from IDs lost their apostrophes ("Drivers Log"); explicit titles: "The Driver's Logbook", "The Cartographer's Sketches".<br>**A sketch beside a waystone:** the first Dreamwalker sketch stood so close to a waystone that interaction picked the waystone; it was moved (found by the editor autoplay).<br>**Messages:** a burst of messages ran under the interaction prompt and off the screen. The HUD now shows the newest six and stops above the prompt (all of them stay in the Field Book's hub console) | stills of runs `m22` (before) and `m22b`/`m22c` (after) |

### M23 — Automated asset validation and the asset report (verified)
| Item | Implemented as | Verified by |
|---|---|---|
| Asset validation (backlog P2) | `MeridianAssetAudit` checks every asset under `/Game` (decision 0023):<br>• the brief's name prefixes;<br>• texture purpose suffix against sRGB and compression;<br>• every `/Game` package an asset depends on exists;<br>• licence rows (sounds by content path in `AUDIO_REGISTER.csv`; meshes and textures through `MeshManifest.json` IDs in `ASSET_REGISTER.csv`; materials with a registered mesh);<br>• collision on every static mesh.<br>It runs as the test `Meridian.Content.AssetAudit` on every `BuildAndTest.ps1` | `Meridian.Content.AssetAuditRules` (the rules on good and bad samples); `Meridian.Content.AssetAudit` (the project: 0 findings) |
| Asset report | `-run=MeridianAssetReport` writes `Docs/Reports/ASSET_REPORT.md`: counts, every mesh's triangles, size and collision, every texture's size, colour space and compression, every sound's length and channels. It exits 1 on any finding | the report: 170 assets, 0 errors, 0 notes |
| A real gap it found | The Last Signal detection sting (`SW_Detected`) was generated and registered but never played. Every Last Signal security device now plays it on alert; the autoplay's detection step checks for it | autoplay |

### M24 — The rest of the worlds' optional content (verified)
| Item | Implemented as | Verified by |
|---|---|---|
| Seven more side missions | Decision 0024:<br>• **W01 Expedition Caches:** the absent team's story in three notes.<br>• **W02 Drone Salvage:** two drones become a repeater.<br>• **W03 The Clock Mechanism:** a winding key, a clock that strikes five at four.<br>• **W04 Habitat Restoration:** saplings on both corridor banks.<br>• **W05 Submersible Repair:** a spare dive plane.<br>• **W06 The Maintenance Log:** a frozen brake line whose heater needs heat 3, so Train Command's Cold plan is the answer and any other plan is refused with the shortfall.<br>• **W08 Environment Tracks:** flood line, burnt ferns, ash drift.<br>Each has a summary, a clue in words and refusals that say what is missing | `Meridian.Content.FieldBookWords`; the asset audit; autoplay: 450 steps |
| Found on the way | **Discovery:** a landmark visited for less than half a second could be missed. Using anything now also discovers what is around the player.<br>**Harness:** the lantern ray's route runs behind the vault wall as seen from the Silent City post. The Echo Pulse step passed only when the timing was right; it now waits until the ray is in view, as a player would.<br>**Placement:** a skittish ray's awareness reaches 9 m, so the dive-plane bracket went to the far side of the submersible | the runs below |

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

M1c evidence:

| Command | Outcome |
|---|---|
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | Exit 0. 13 data assets written. `Saved map .../L_Meridian_Hub.umap (result 0)` and `.../L_W01_Echoes.umap (result 0)`. 3 expected warnings (no audio states yet) |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 34/34 steps, all steps passed (exit 0)`. Steps covered:<br>• **Hub:** Keeper dialogue; refusals at the dark gate and the locked W02 gate; power puzzle.<br>• **Real portal travel** to Echoes.<br>• **Echoes:** 1.1; side quest; Memory Vision (wrong target, two anchors, ending early, cooldown, charges); 1.2; fall and recover; 1.3.<br>• **Real portal travel** back to the hub.<br>• **Hub:** archive wing sealed; Anchor installed (chapter complete, W02 unlocked, archive wing opens); Keeper's archive topic; save and read-back identical |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M1c_final` | `Result: Succeeded`, 0 compiler warnings. `Tests: 40 passed, 0 failed`. The only report warnings are the 3 missing audio states (`Content.ProjectAssets`) |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` (`Module.Meridian.cpp`), no unity collisions |

M1.9 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` then `--check` | 10 sounds, 0 problems; loop seams below the 99.9th-percentile sample step (hub 0.0045/0.0145, theme 0.0009/0.0136, canopy 0.0041/0.0341); `--check` exit 0 |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `Generated audio: 10 sound(s) in manifest, 10 imported or updated, 0 failure(s)`; both audio states saved; one expected warning (`World.W02.LastSignal has no audio state`) |
| Same, again, with `-NoMaps` | `0 imported or updated`; `1 written (0 new), 14 unchanged` |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M1_9_final` | `Result: Succeeded`, 0 compiler warnings; `Tests: 41 passed, 0 failed, 41 total` |
| `powershell -File Tools\Build\RunAutoplay.ps1` (`-DeterministicAudio`) | `Autoplay: 40/40 steps, all steps passed (exit 0)`. Audio steps:<br>• hub state with components playing (`device=1`);<br>• music slider 50 % → applied 0.082 = gain 0.164 × 0.5;<br>• interact, refusal and objective cues;<br>• Echoes canopy fades in with the gate cue, and the theme keeps playback serial 2 (no restart);<br>• the hub bed has fully faded out 2.9 s after arrival;<br>• Memory Vision fail and activate cues;<br>• back in the hub, the theme is still serial 2 |
| `powershell -File Tools\Build\RunAutoplay.ps1 -NoSound` | `Autoplay: 40/40 steps, all steps passed (exit 0)` (logical mix only) |
| `python -I Tools/Validation/validate_registers.py --self-test` / without flag | `Self-test: PASS`; `Registers: 0 error(s), 0 warning(s)` (10 `GEN-AUD-*` rows) |

M1.11 evidence:

| Command | Outcome |
|---|---|
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `0 written, 15 unchanged`; `Saved map .../UI/L_MainMenu.umap (result 0)` (the hub and Echoes maps were restored to their committed bytes: their builder code did not change) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label UI_1` | `Result: Succeeded`, 0 compiler warnings; `Tests: 42 passed, 0 failed, 42 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 49/49 steps, all steps passed (exit 0)`. New steps:<br>• main menu at launch with Continue offered;<br>• New Game asks before replacing the save;<br>• pause menu pauses;<br>• settings applied live, then saved to disk on Back;<br>• Resume unpauses;<br>• Return to Main Menu (confirmed, saved);<br>• Continue → back in the hub with chapter 1 complete and the settings kept;<br>• the theme kept one playback (serial 2) from the menu through every map change |

M23–M24 evidence:

| Command | Outcome |
|---|---|
| `Build.bat MeridianEditor Win64 Development -WaitMutex` (M23, M24 and each fix) | `Result: Succeeded`, 0 compiler warnings |
| `UnrealEditor-Cmd ... -run=MeridianAssetReport -unattended -nullrhi` (first run) | Exit 0: `163 assets, 0 errors, 6 notes`. Five notes were sounds named only in `DefaultGame.ini` (now counted as a use). The sixth was a real gap: `SW_Detected` was never played (now wired) |
| Same, after M24 | `Asset report: 170 assets, 0 errors, 0 notes` |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M23_1`, `-Label M24_1` | `Tests: 79 passed, 0 failed, 79 total` both times (new: `Meridian.Content.AssetAuditRules`, `Meridian.Content.AssetAudit`) |
| `RunAutoplay.ps1 -Label autoplay_m24_editor`, first run | `210/450`: the Echo Pulse step on the lantern ray. The ray swims behind the vault wall as seen from the post, so the step passed only with lucky timing; the new steps shifted it |
| Same, second run (bracket moved) | `30/450`: the Outer Entrance was not yet discovered. The player had stood there for less than the half-second discovery sweep, so using anything now also discovers what is around |
| Same, third run | `210/450`: the lantern ray again (the bracket was not the cause). The step now waits until the ray is in view |
| Same, fourth run | `Autoplay: 450/450 steps, all steps passed (exit 0)` (the ray step waited 11 s for the ray) |
| `RunUAT BuildCookRun ... -clientconfig=Development` | `BUILD SUCCESSFUL`, `Success - 0 error(s), 0 warning(s)`, 662 packages cooked |
| `RunAutoplay.ps1 -GameExe ... -Capture Saved\Capture\m24` (rendered) | **`Autoplay: 450/450 steps, all steps passed (exit 0)`**; 59 stills, 6 clips -> `Docs/Evidence/` (14 MB); the new stills looked at: the heat shortfall and its fix, the team's notes and the clock read correctly |

M22 evidence:

| Command | Outcome |
|---|---|
| `Build.bat MeridianEditor Win64 Development -WaitMutex` (M22, and after each fix) | `Result: Succeeded`, 0 compiler warnings (one fix first failed to compile: a lambda named like `OnPaint`'s `Style` parameter; renamed) |
| `UnrealEditor-Cmd ... -run=MeridianBuildContent` | 8 new quest assets, 8 world maps with the missions; the menu, prop-review and hub maps restored with `git checkout`. Later runs: the Dreamwalker map (a sketch moved), then two quest assets (titles) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M22_1` ... `M22_4` | `Tests: 77 passed, 0 failed, 77 total` each time (`Meridian.Content.FieldBookWords` now covers the 8 new quests and clues) |
| `RunAutoplay.ps1 -Label autoplay_m22_editor`, first run | `48/422`: Memory Vision on the tablet ended the vision still running from the archive instead of starting a new one. The autoplay now waits for a vision to end |
| Same, second run | `265/423`: interaction picked a waystone instead of the first Dreamwalker sketch beside it. The sketch moved |
| Same, third run, and again after the title and HUD fixes | `Autoplay: 423/423 steps, all steps passed (exit 0)` |
| `RunUAT BuildCookRun ... -clientconfig=Development` (final content) | `BUILD SUCCESSFUL`, `Success - 0 error(s), 0 warning(s)`, 655 packages cooked. Two re-stages failed first because another project's AutomationTool held UAT's single-instance lock; they waited for it to finish |
| `RunAutoplay.ps1 -GameExe ... -Capture Saved\Capture\m22` (rendered) | `Autoplay: 423/423 steps, all steps passed (exit 0)`; 52 stills looked at: HUD text vanished on a bright floor, map dots on labels, "Drivers Log" (all fixed) |
| `RunAutoplay.ps1 -GameExe ... -Capture Saved\Capture\m22b` (rendered, after those fixes) | `Autoplay: 423/423 steps, all steps passed (exit 0)`; looked at: the plates, the map and the titles are right; a burst of messages overflowed (fixed) |
| `RunAutoplay.ps1 -GameExe ... -Capture Saved\Capture\m22c` (rendered, after the message cap) | `363/423`: at the river crossing nothing was in focus (a Triceratops between the player and the camera-trap post); the step never retried. The autoplay now retries such a press |
| `RunAutoplay.ps1 -Label autoplay_m22_editor` (with the retry) | `Autoplay: 423/423 steps, all steps passed (exit 0)` |
| `Build.bat Meridian Win64 Development`, `BuildCookRun ... -skipcook -stage -pak -archive`, then `RunAutoplay.ps1 -GameExe ... -Capture Saved\Capture\m22c` (final, rendered) | `Result: Succeeded`; `BUILD SUCCESSFUL`; **`Autoplay: 423/423 steps, all steps passed (exit 0)`**; 52 stills, 6 clips -> `Docs/Evidence/` (13 MB), with seven before/after pairs from runs `run1`, `m21` and `m22` |

M21 evidence:

| Command | Outcome |
|---|---|
| `Build.bat MeridianEditor Win64 Development -WaitMutex` (M21 code) | First attempt: one link error (a test still called the old `MakeItemDef` signature; an overload keeps it). Then `Result: Succeeded`, 0 compiler warnings |
| `UnrealEditor-Cmd Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | Exit 0. Data assets regenerated: 46 quests with summaries, 3 items with names and descriptions. Five maps rewritten (hub, W01, W02, W07, W08); the six unchanged maps restored with `git checkout` |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M21_1` | `Tests: 77 passed, 0 failed, 77 total` (new: `Meridian.UI.FieldBook.Journal`, `.Inventory`, `.TrainAndConsole`, `.MapDirections`, `Meridian.Content.FieldBookWords`, `Meridian.Input.PromptTokens`) |
| `RunAutoplay.ps1 -Label autoplay_m21_editor` (headless editor) | `Autoplay: 387/387 steps, all steps passed (exit 0)`. The log shows the book opened exactly four times, each where a step opened it, and closed each time |
| `Build.bat Meridian Win64 Development -WaitMutex`, then `RunUAT BuildCookRun ... -clientconfig=Development` | `Result: Succeeded`; `BUILD SUCCESSFUL`, `Success - 0 error(s), 0 warning(s)`, 647 packages cooked |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Capture Saved\Capture\m21` (rendered) | `Autoplay: 387/387 steps, all steps passed (exit 0)`; 6 stills of the book, looked at: the map's labels overlapped, the hub route's count, the clipped tab marker (fixed, row above) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M21_2` (after those fixes) | `Tests: 77 passed, 0 failed, 77 total` |

M20 evidence:

| Command | Outcome |
|---|---|
| Windowed packaged launch with `HighResShot` (render probe) | `rhiname="D3D11"`, `shaderplatform="PCD3D_SM5"`, `gpu="Intel(R) UHD Graphics 630"`; a correct frame of the main-menu gate |
| `RunAutoplay.ps1 -GameExe ... -Capture Saved\Capture\run1` | `370/370`; 38 stills and 6 clips, looked at: raw-ID titles, overlapping readouts, the credits shot on their first frame |
| `RunAutoplay.ps1 -GameExe ... -Capture ...\run2` (after the HUD and title fixes) | `236/370`: the comfort step's timing check fails at 3 fps (see above) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label CAP_3` | `Tests: 71 passed, 0 failed, 71 total` (new: `Meridian.Content.ReadableTitles`) |
| `RunUAT BuildCookRun ... -clientconfig=Development` | `BUILD SUCCESSFUL`, `Success - 0 error(s), 0 warning(s)` |
| `RunAutoplay.ps1 -GameExe ... -Capture ...\run3` | **`Autoplay: 370/370 steps, all steps passed (exit 0)`** with rendering on; 38 stills, 6 clips -> `Docs/Evidence/` (about 11 MB) |
| `RunAutoplay.ps1 -Label autoplay_m20_editor` (headless editor) | First attempt: no report (the runner's argument bug). Fixed: `Autoplay: 370/370 steps, all steps passed (exit 0)` |
| Shipping rebuild at the final code (`Build.bat ... Shipping -WaitMutex`, then BuildCookRun without `-build`) | Target: Succeeded, 0 warnings; package: BUILD SUCCESSFUL, Success - 0 error(s), 0 warning(s) |
| `RunShippingSmoke.ps1` | `Shipping smoke: PASSED in 5 s (exit 0; marker: main menu shown; screen 1)` |

M19 evidence:

| Command | Outcome |
|---|---|
| `blender -b --factory-startup -P Tools/Blender/make_original_props.py -- <repo>` | 2 assets: 12 and 1284 triangles, 1 and 18 collision proxies; QA `BASIC_CHECKS_PASSED_NEEDS_VISUAL_REVIEW` for every object |
| Poly Haven API download (generic user agent) | 4 files, each MD5 = the published value |
| `UnrealEditor-Cmd ... -run=MeridianBuildContent` (first) | Cube imported at **1 × 1 × 1 cm** and the gate at 5 cm: Blender's FBX declares metres and Unreal ignored the unit. Fixed (`bConvertSceneUnit`) |
| `UnrealEditor-Cmd ... -run=MeridianBuildContent` (after the fix) | `ORIG-PROP-0001`: 100 × 100 × 100 cm; `ORIG-PROP-0002`: 456 × 80 × 473 cm, 3 materials, 18 collision shapes; `PH-MODEL-0001`: 18 × 18 × 34 cm; `6 in manifest, ... 0 failure(s)` |
| `python -I Tools/Validation/validate_registers.py` (+ `--self-test`) | `0 error(s), 0 warning(s)`; self-test PASS |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M19_1` | `Tests: 69 passed, 1 failed`: the vase material held 4 samples, not 3. The engine's `UMaterialEditingLibrary::DeleteAllMaterialExpressions` removes from the array it iterates, so a rebuild kept a stale node. The importer now copies the list first, and the test checks each input's texture |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M19_2` | `Tests: 70 passed, 0 failed, 70 total` |
| `RunAutoplay.ps1 -Label autoplay_m19_1` | `Autoplay: 370/370 steps, all steps passed (exit 0)` |
| `Build.bat MeridianEditor ... -DisableAdaptiveUnity` | `Result: Succeeded`, 0 warnings |
| `Build.bat Meridian Win64 Development` | `Result: Succeeded` |
| `RunUAT BuildCookRun ... -clientconfig=Development ... -archivedirectory=D:\Builds\Meridian` | BUILD SUCCESSFUL; cook 647 packages, Success - 0 error(s), 0 warning(s) |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m19` | `Autoplay: 370/370 steps, all steps passed (exit 0)` |
| `RunUAT BuildCookRun ... -clientconfig=Shipping -build ... -archivedirectory=D:\Builds\MeridianShipping` | First try failed before compiling: another project held the global UBT mutex (ConflictingInstance), as noted for BuildCookRun -build. Then `Build.bat Meridian Win64 Shipping -WaitMutex`: Succeeded, 0 warnings; BuildCookRun without -build: BUILD SUCCESSFUL, Success - 0 error(s), 0 warning(s); 657 MB |
| `powershell -File Tools\Build\RunShippingSmoke.ps1 -GameExe D:\Builds\MeridianShipping\Windows\Meridian.exe` | `Shipping smoke: PASSED in 5 s (exit 0; marker: main menu shown; screen 1). The first run printed an empty exit code (a PowerShell 5.1 quirk); the script now opens the process handle` |

M14–M18 evidence:

| Command | Outcome |
|---|---|
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M14_1` | `Result: Succeeded`, 0 warnings; `Tests: 67 passed, 0 failed, 67 total` (3 new: `Meridian.Vehicle.SubmersibleHandling`, `Meridian.Vehicle.TrainDriving`, `Meridian.Save.V3ToV4AddsAssists`) |
| `M16_1` | Failed to compile: a local variable in the player controller shadowed `AController::Character` (C4458). Renamed |
| `M17_1` | `Tests: 67 passed, 1 failed`: `Meridian.World.StateRegistryRules` still counted 8 world-state keys. The trial's best time is a ninth key; the test now checks it |
| `python -I Tools\Audio\generate_placeholder_audio.py` | 46 sounds (6 new: `SW_HullScrape`, `SW_TrainBrake`, `SW_TrialCheckpoint`, `SW_TrialFinish`, `SW_PresenceRush`, `SW_GuardianCharge`); the existing files unchanged |
| `UnrealEditor-Cmd ... -run=MeridianBuildContent` | `Generated audio: 46 sound(s), 6 imported or updated, 0 failure(s)`; `87 asset(s) in the slice, 3 written (3 new) ... 0 failure(s), 0 warning(s)`; maps W03, W05–W08 rebuilt (the others restored from Git) |
| `RunAutoplay.ps1 -Label autoplay_m18_1` … `autoplay_m18_9` | The full-campaign autoplay found eight real problems, each fixed before the next run. **Product bugs:**<br>1. Leaving a vehicle far from where it was boarded (the train at the station) blended the camera across the map for 0.4 s. An interaction in that moment looked from the old view. Distant boarding and arrival now cut instead.<br>2. The Stegosaurus stood on the damaged research drone. It moved.<br>3. A smooth gravity turn swung gravity through the horizontal, so the player drifted about 3.5 m toward a wall. Gravity now turns at once and only the view rolls.<br>4. A long frame could carry a rising swimmer just past the surface and end swimming. A swimmer slightly above the surface now stays in the water.<br>5. Assisted, the submersible coasted past its waypoints into the canyon wall: the autopilot never braked. It now brakes to stop at each waypoint, and a unit test keeps it clear of the walls.<br>6. The assisted route clipped the rock shelf. The route moved, and the autoplay now fails if an assisted dive touches rock.<br><br>**Test-harness timing:** other projects' engine processes were loading this machine, and the game ran up to 3.5× slower than real time.<br>7. A real-time wait timed out. Step timeouts now count game seconds, with a real-time backstop; the whole-run limit is 1 hour.<br>8. The same slowdown hit a second step. |
| `RunAutoplay.ps1 -Label autoplay_m18_10` | `Autoplay: 369/369 steps, all steps passed (exit 0)` (860 s on a loaded machine). The only hull contact is the deliberate one in the collision test (`scraped Canyon_WallN`) |
| `Build.bat MeridianEditor ... -DisableAdaptiveUnity` | `Result: Succeeded`, 0 warnings |
| `Build.bat Meridian Win64 Development` | `Result: Succeeded` |
| `RunUAT BuildCookRun ... -archivedirectory=D:\Builds\Meridian` | BUILD SUCCESSFUL; cook: 643 packages, Success - 0 error(s), 0 warning(s) |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m18` | `Autoplay: 369/369 steps, all steps passed (exit 0)` on the packaged build |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M18_11` (adaptive rebuild after the unity check) | `Tests: 68 passed, 0 failed, 68 total` |

M13 evidence:

| Command | Outcome |
|---|---|
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M13_2` | `Result: Succeeded`, 0 compiler warnings; `Tests: 64 passed, 0 failed, 64 total`. (M13_1 had failed to compile: `MeridianEpilogueTests.cpp` was missing an include that unity grouping had hidden; fixed.) |
| `python -I Tools\Audio\generate_placeholder_audio.py` | 40 sounds (4 new), manifest and `AUDIO_REGISTER.csv` updated; existing files unchanged |
| `UnrealEditor-Cmd ... -run=MeridianBuildContent` | `Generated audio: 40 sound(s) in manifest, 4 imported or updated, 0 failure(s)`; `84 asset(s) ... 0 failure(s)`; maps W05 and W07 rebuilt (the others restored from Git) |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_m13_1` | `Autoplay: 337/337 steps, all steps passed (exit 0)`:<br>• The hunter woke with 5.3 (its patrol cue played).<br>• A pulse behind it: it heard, turned and found the player, who was sent back to the settlement steps (1 alert).<br>• It calmed; the lure lever lit the south lamp (cue played) and it swam to the light.<br>• A real-movement walk to the submersible: no new alert.<br>• In the cathedral, in the present, the sentinel saw the player and folded them back to the door. In the past it was dormant and hidden. Anchor, vault and bell: no further alert. |
| `Build.bat MeridianEditor ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` | `Result: Succeeded` |
| `RunUAT BuildCookRun ... -archivedirectory=D:\Builds\Meridian` | `BUILD SUCCESSFUL`; cook `Success - 0 error(s), 0 warning(s)` (634 packages) |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m13` | `Autoplay: 337/337 steps, all steps passed (exit 0)` on the packaged build, covering M12 and M13 |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M13_3` (adaptive rebuild after the unity check) | `Result: Succeeded, 0 compiler warnings; Tests: 64 passed, 0 failed, 64 total` |

M12 evidence:

| Command | Outcome |
|---|---|
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M12_1` | `Result: Succeeded`, 0 compiler warnings; `Tests: 64 passed, 0 failed, 64 total` (new: `Meridian.Outcomes.ChapterChoices`, `Meridian.Outcomes.KeeperRemembers`, `Meridian.Outcomes.TrustConditions`) |
| `UnrealEditor-Cmd ... -run=MeridianBuildContent` | `84 asset(s) in the slice, 4 written (3 new), 80 unchanged, 0 failure(s)`; the hub and maps W01, W02, W03, W07 and W08 rebuilt (the unchanged maps restored from Git) |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_m12_1` | `Autoplay: 327/327 steps, all steps passed (exit 0)`:<br>• Chapter 1: the archive floods; protect the star plate. The hub exhibit shows the star plate (not the rubbings or the model); the Keeper offers only the star-plate topic.<br>• Chapter 2: the Signal Engineer; light the market. The market and platform lamps appear, no conduit; the survivors' radio plays in the hub, no stabiliser.<br>• Chapter 3: release the occupant; the Keeper's House topic knows it.<br>• Trust 6: the crew's support at the platform, and Mara on the radio in chapters 7 and 8.<br>• The epilogue names the star plate, the lit market and the released House (and not the alternatives).<br>• After the ending: through the Echoes gate and back; Echoes notes the missing star plate. The theme serial stayed at 2. |

M11 evidence:

| Command | Outcome |
|---|---|
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M11_1` | `Result: Succeeded`, 0 compiler warnings; `Tests: 61 passed, 0 failed, 61 total` (new: `Meridian.Integration.SaveSlots`) |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL` (ExitCode=0), cook `Success - 0 error(s), 0 warning(s)` |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m11` | `Autoplay: 312/312 steps, all steps passed (exit 0)` on the packaged build, including every slot step (its first run with the new slot names, so the menu had no earlier save to take settings from) |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_m11_1` | `Autoplay: 312/312 steps, all steps passed (exit 0)`, first run:<br>• Load Game listed slot 1 (the campaign) and two empty slots, and refused the empty slot 2 ("There is no saved game yet.").<br>• New Game in slot 2 started without a question, and slot 1's save time did not change.<br>• Slot 2 arrived as a fresh game (`Autoplay2`, prologue active) with text 1.25 and Interact on F.<br>• After returning to the menu, Continue named slot 2.<br>• Delete asked, Cancel kept the save, then the confirmed delete removed it and closed the profile; Continue named slot 1 again.<br>• Continue restored the finished campaign, and the theme serial stayed at 2 throughout. |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_m11_2` | `Autoplay: 312/312 steps, all steps passed (exit 0)`; the menu at launch used the previous run's settings: `launch text=1.25 music=0.60 (latest slot 1)` |

M10 evidence:

| Command | Outcome |
|---|---|
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M10_2` | `Result: Succeeded`, 0 compiler warnings; `Tests: 60 passed, 0 failed, 60 total`. M10_1 had 59/60: the palette test found the blue-yellow calm/danger lightness problem, fixed for M10_2 |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL` (ExitCode=0), cook `0 error(s), 0 warning(s)` |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m10` | `Autoplay: 306/306 steps, all steps passed (exit 0)` on the packaged build |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_m10_1` | `Autoplay: 306/306 steps, all steps passed (exit 0)`, first run. It launched on a v2 save (migrated on read).<br>• Interact remapped to F, and the context shows F, not E.<br>• Escape refused for Jump ("reserved").<br>• Red-green colours and the high-contrast HUD were saved to disk, and all of it survived the main-menu round trip.<br>• Then everything was reset to defaults. |

M9 evidence:

| Command | Outcome |
|---|---|
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi -NoAudioImport` | `81 asset(s) in the slice, 2 written (2 new), 79 unchanged, 0 failure(s), 0 warning(s)`; the hub map rebuilt |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M9_1` | `Result: Succeeded`, 0 compiler warnings; `Tests: 57 passed, 0 failed, 57 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL` (ExitCode=0), cook `0 error(s), 0 warning(s)` |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m9` | `Autoplay: 304/304 steps, all steps passed (exit 0)` on the packaged build: the whole campaign |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_m9_1` | `Autoplay: 304/304 steps, all steps passed (exit 0)`, first run. Finale steps:<br>• the finale starts as the basin is archived; the overlap pieces appear; the core waits for a decision; the overlap is seen;<br>• the table opens (rule mastery); "Not yet" leaves `Convergence_Choice` Undecided; back to the table; Shared Threshold;<br>• commit: the finale completes, progress saves, the epilogue shows paused with 10 lines matching this playthrough (the anchors, corridor, station, a crew, the kept reflection, the nests, the oldest fracture, "a meeting place"; not the ridge line);<br>• Continue: unpaused, the threshold arch stands, the other families' pieces are absent, the overlap is gone;<br>• the menu round trip keeps the finale complete |

M8 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 36 sounds, 0 problems. The earlier 31 are byte-identical; 5 new |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `5 imported or updated`; `79 asset(s) in the slice, 9 written (9 new), 70 unchanged, 0 failure(s), 0 warning(s)`; `Saved map .../L_W08_Primeval.umap (result 0)` |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M8_2` | `Result: Succeeded`, 0 compiler warnings; `Tests: 55 passed, 0 failed, 55 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL` (ExitCode=0), cook `0 error(s), 0 warning(s)` |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m8` | `Autoplay: 294/294 steps, all steps passed (exit 0)` on the packaged build |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_w08_2` | `Autoplay: 294/294 steps, all steps passed (exit 0)`. Run 1 timed out waiting for the camera-trap photo: the autoplay stood beside the trap on the herd's route, and the herd stopped to watch it. The step now withdraws to the blind first (as a researcher would), and run 2 passed. Chapter 8 steps:<br>• gate; basin mix; the kept reflection remembered on arrival; the kit waits for the ground to be read; tracks (possible); browsed cycads; Field Study learned at the kit; the dossier refused on two signs; Field Study at the camp hears the herd behind the ferns (call, no sighting); dossier filed, probable (8.1);<br>• the log waits for a sighting; a sighting from the blind with no disturbance; migration logged; trap placed; withdraw, the herd is photographed (8.2); drone and log (side);<br>• the column needs the scanner; crate; column (alloy older than the Meridian); radio (8.3); protect the nests: the cordon appears and nothing else changes;<br>• the small dromaeosaur sighted and labelled "turkey-sized"; the Anchor waits for the strata; strata; the oldest Anchor (8.4);<br>• huge tracks; walk into the guardian's view: it stops to listen, notices, rumbles, and the player is back at the edge unharmed; wait until it walks north and is calm; **real walk** across the ash field behind it (7.6 s) with no new alert; far gate;<br>• hub: workshop locked → research archived (chapter 8 complete) → workshop opens |

M7 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 31 sounds, 0 problems. The earlier 28 are byte-identical; 3 new |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `3 imported`; `70 asset(s) in the slice, 9 written (9 new), 61 unchanged`; `Saved map .../L_W07_Dreamwalker.umap (result 0)`; 1 expected warning (`World.W08.Primeval has no audio state`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M7_2` | `Result: Succeeded`, 0 compiler warnings; `Tests: 54 passed, 0 failed, 54 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL` (ExitCode=0), cook `0 error(s), 0 warning(s)` |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m7` | `Autoplay: 254/254 steps, all steps passed (exit 0)` on the packaged build |
| `powershell -File Tools\Build\RunAutoplay.ps1 -Label autoplay_w07_3` | `Autoplay: 254/254 steps, all steps passed (exit 0)`. Run 1 failed one check that expected the wrong reason code (the character reports world refusals as `AbilityRefusedHere`); the check was fixed and run 2 passed. Run 3 added the negative-control walk. Chapter 7 steps:<br>• gate; dream-sea mix; the train route remembered on arrival; dark waystone; pillar silent until the tablet is read; Dream Rules learned at the pillar;<br>• refused outside a field and beside a ring (nothing spent); anchor preview; gravity up with the bridge; **real walk** across the bridge (2.8 s); rule stone (7.1); the stabilised field refuses;<br>• garden: lens preview; the past (vine); reset stone; the past again; **without the vine the same walk falls into the gap and recovers**; **real walk** across the vine (3.4 s); gravity up in the past (sapling only), back down; the present at the orchard lens; compass memory (side); gravity up (the tree bridges); **real walk** across the tree (2.7 s); memory bloom (7.2);<br>• mirror city: lower study; lower door explains it is the reflection; gravity up; claim refused before comparing; upper study; claim (7.3); keep the reflection;<br>• cathedral: map memory (side complete); plaque; the past (scaffold clear, no bell); gravity up; the present (bell spans the gap); dropping back refused (the scaffold blocks the landing); **real walk** across the bell (3.3 s); Convergence interface; observatory gate;<br>• hub: gallery dark → interface installed (chapter 7 complete, `Dreamwalker_RuleMastery` = Mastered, W08 unlocked) → gallery opens; the Primeval gate refuses safely |

M6 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 28 sounds, 0 problems. The earlier 25 are byte-identical; 3 new |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `3 imported`; `61 asset(s) in the slice, 10 written (10 new), 51 unchanged`; `Saved map .../L_W06_LastTrain.umap (result 0)`; 1 expected warning (`World.W07.Dreamwalker has no audio state`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M6_1` | `Result: Succeeded`, 0 compiler warnings; `Tests: 52 passed, 0 failed, 52 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL` (ExitCode=0) |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe -Label autoplay_packaged_m6` | `Autoplay: 199/199 steps, all steps passed (exit 0)` on the packaged build |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 199/199 steps, all steps passed (exit 0)`, first run. Chapter 6 steps:<br>• gate; yard mix; yard; locomotive; power core (6.1, Train Command, engine coupled); board;<br>• plan → Survey: snow pass refused ("needs 2 heat … Train Command [Q]"); → Cold: departs (departure cue);<br>• survivors; Mara (warm offer → trust 6); survivors aboard (6.2); notice and crate (side);<br>• board; tunnel refused on Cold ("needs 2 light"); → Survey: junction; points repaired with House and Last Signal evidence; lever (6.3);<br>• board; field lab refused ("needs 2 workshop power"); → Workshop: coupled (the upgrade); route map → "follow the signal";<br>• yard; return; platform shuttered → train docked (chapter 6 complete, W07 unlocked) → platform opens;<br>• the Dreamwalker gate refuses safely |

M5 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 25 sounds, 0 problems. The earlier 22 are byte-identical; 3 new |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `3 imported`; `51 asset(s) in the slice, 10 written (10 new), 41 unchanged`; `Saved map .../L_W05_DeepBlue.umap (result 0)`; 1 expected warning (`World.W06.LastTrain has no audio state`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M5_2` | `Result: Succeeded`, 0 compiler warnings; `Tests: 50 passed, 0 failed, 50 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| Package (`Build.bat Meridian` + `BuildCookRun -nocompileeditor`) and `RunAutoplay.ps1 -GameExe ...` | `BUILD SUCCESSFUL`, 0 warnings; packaged autoplay **164/164, exit 0** |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 164/164 steps, all steps passed (exit 0)` on the second run. Run 1 stopped at "run out of air": the autoplay was standing at the air bell, which correctly kept refilling the suit; the step now moves away first. Chapter 5 steps:<br>• gate; dock mix; suit locker; reef shelf (underwater mix, air draining, theme unchanged);<br>• air warnings at half and a quarter; air bell (5.1, Echo Pulse); out of air → tethered back to the dock;<br>• three pings (charges spent, then recharged); no return from the vault; the lantern ray (5.2); the lost probe (clutter) and its recovery (side);<br>• pressure warning → forced ascent at 44 m; submersible to the observatory (dock mix back); power cell (5.3); console; ride back;<br>• return; ring dark → resonator (chapter 5 complete, `Restored`, W06 unlocked) → ring opens;<br>• the Last Train gate refuses safely |

M4 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 22 sounds, 0 problems. The earlier 19 are byte-identical; 3 new |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `3 imported`; `41 asset(s) in the slice, 8 written (8 new), 33 unchanged`; `Saved map .../L_W04_WildEarth.umap (result 0)`; 1 expected warning (`World.W05.DeepBlue has no audio state`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M4_final` | `Result: Succeeded`, 0 compiler warnings; `Tests: 48 passed, 0 failed, 48 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| Package (`Build.bat Meridian` + `BuildCookRun -nocompileeditor`) and `RunAutoplay.ps1 -GameExe ...` | `BUILD SUCCESSFUL`, 0 warnings; packaged autoplay **134/134, exit 0** |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 134/134 steps, all steps passed (exit 0)` on the third run.<br>• Run 1 stopped at a chapter 2 cooldown: a 2.3 s real-time wait vs a game-time cooldown. All cooldown waits now check the real cooldown.<br>• Run 2 stopped at the corridor winch: the stand point was inside a rock. Stand points are now validated, and the winch moved.<br>Chapter 4 steps:<br>• gate; forest mix; forest edge; hoof prints ("Red deer: possible"); blockage (4.1, Field Ecology);<br>• heron sighted from 12 m; moose display + bluff charge (pushed to 9 m, one disturbance); water; valve (4.2); curlew;<br>• generator; lynx prints; notebook refuses; lynx call heard through the station wall; trap placed; lynx photographed after the player left (6.5 s); notebook confirms (4.3); splint (side);<br>• corridor cleared; the herd walked through it (20 s);<br>• three-toed print; return; lab sealed → findings reported (chapter 4 complete, `Restored`, W05 unlocked) → lab opens;<br>• the Deep Blue gate refuses safely |

M3 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 19 sounds, 0 problems. The earlier 14 are byte-identical; 5 new |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `5 imported`; `33 asset(s) in the slice, 9 written (9 new), 24 unchanged`; `Saved map .../L_W03_House.umap (result 0)`; 1 expected warning (`World.W04.WildEarth has no audio state`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M3_1` | `Result: Succeeded`, 0 compiler warnings; `Tests: 46 passed, 0 failed, 46 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| Package (`Build.bat Meridian` + `BuildCookRun -nocompileeditor`) and `RunAutoplay.ps1 -GameExe ...` | `BUILD SUCCESSFUL`, 0 warnings; packaged autoplay **106/106, exit 0** |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 106/106 steps, all steps passed (exit 0)`, first run. Chapter 3 steps:<br>• reduced intensity on; House gate; room-tone mix with the theme continuing;<br>• front hall; floor plan (journaled); window (3.1, Spatial Echo); cylinder;<br>• echo before the clues gives a hint; three clues; echo reveals the doorway; step through by choice (3.2);<br>• **the presence:** warning, caught, heartbeat mix, front hall; then calm;<br>• clock, photograph, music box (3.3, the stair appears with its cue); second cylinder (side);<br>• attic plan; return; crew quarters locked → coordinates filed (chapter 3 complete, enum `Resolved`, W04 unlocked) → crew quarters open;<br>• Wild Earth gate refuses safely |

M2 evidence:

| Command | Outcome |
|---|---|
| `python -I Tools/Audio/generate_placeholder_audio.py` | 14 sounds, 0 problems. The 10 earlier WAVs are byte-identical; 4 new: `SW_RainBed`, `SW_TensionPulse`, `SW_SignalHijack`, `SW_Detected` |
| `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi` | `4 imported`; `24 asset(s) in the slice, 9 written (9 new), 15 unchanged`; `Saved map .../L_W02_LastSignal.umap (result 0)`; 1 expected warning (`World.W03.House has no audio state`) |
| `powershell -File Tools\Build\BuildAndTest.ps1 -Label M2_final3` | `Result: Succeeded`, 0 compiler warnings; `Tests: 45 passed, 0 failed, 45 total` |
| `Build.bat ... -DisableAdaptiveUnity` | `Result: Succeeded` |
| `Build.bat Meridian Win64 Development -WaitMutex` + `RunUAT BuildCookRun ... -nocompileeditor -cook -stage -pak -archive` | `BUILD SUCCESSFUL`, 0 warnings |
| `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe` (packaged) | **79/79 steps, exit 0**: chapters 1 and 2 on the cooked, packaged game |
| Mutation check: 3 bugs injected (no hysteresis; refused hijacks extend the effect; distance does not affect detection) | The first run caught 2 of 3. The no-flicker test did not exercise the threshold, so it was strengthened: suspicion now dithers across the threshold. Re-run: the hysteresis mutation fails it (31 state flips). Code restored byte-identical (`cmp`); 45/45 pass again |
| `powershell -File Tools\Build\RunAutoplay.ps1` | `Autoplay: 79/79 steps, all steps passed (exit 0)`. Chapter 2 steps:<br>• gate travel; rain mix with the theme continuing;<br>• patrol notice; market; survivor beacon "not yet";<br>• 2.1 (Signal Hijack unlocked); side quest;<br>• **detected at the checkpoint camera:** alerted in 2.6 s, alert mix, returned to safe ground; calm again after 3.1 s;<br>• camera loop, then walking past it unseen; 2.2;<br>• live water returns the player; the isolated junction makes the tunnel safe;<br>• sealed node refuses and the ability is not spent;<br>• maintenance door fails open; tower door hijacked; PA distraction; 2.3;<br>• relay; return; transit wing dark → restored (chapter 2 complete) → opens;<br>• the House gate refuses safely, and the player is still in the hub 1.5 s later |

Issues found and fixed during the work:
- Every content-build save rewrote all 15 data assets (a new byte layout each save), churning Git LFS. The build now saves only changed assets.
- A byte-level snapshot comparison flagged every asset with text, because a regenerated `FText::FromString` has no localization key yet. The comparison is now per property, matching the editor's own rule.
- Interface default bodies collided with UHT-generated ones. Removed; the header documents the generated defaults.
- File-local helper names would have collided in unity builds. Consolidated into `MeridianProfileAccess`, and the forced unity build is verified.
- Reading a missing save slot produced engine "failed to read" warnings. The code now checks existence first.

## 3. Not verified yet (honest gaps)

| Item | Why | Verified when |
|---|---|---|
| Blueprint exposure of the APIs | Compiles; not opened in the editor UI (no usable GPU session) | GPU machine |
| Interaction implementers | Engine-generated defaults return `false`, so implementers **must** implement `CanInteract` | Documented in `MeridianInteractable.h` |
| How the audio sounds | The placeholders and the mix have never been heard. Checked so far: generator measurements, spectrograms, and real components on the non-realtime renderer. Not done: LUFS loudness, spatial 3D sound, occlusion/reverb zones, MetaSounds | Listening tests (owner / D1), then real sound design |
| How the menus and HUD look and read | Built and driven headless; never seen on a screen | GPU machine (D1) |
| What the graybox looks like; camera, movement and HUD feel | **Partly seen (M20):** a full rendered run on the integrated GPU, with 38 stills and 6 clips looked at, found four HUD and menu bugs (fixed). Still no person, no proper GPU, and no controller. The autoplay mostly teleports next to targets. Chapters 7–8 add real walks with movement input over the dream bridges and across the ash field, including a negative-control fall, but most routes and jumps have not been proven walkable by a person | GPU machine (D1) |
| How swimming, the submersible, the train cab, the gravity roll and the chases feel | Built and driven headless with real movement and collision (M14–M17). Never played by a person; speeds, camera distances and the roll's comfort are first guesses, all data fields | GPU machine (D1), playtesting |
| A real engine-side portal travel *failure* | Only simulated in `Meridian.Integration.*` | Packaged-build test with a missing map |
| Input bindings with real devices | The autoplay calls the same functions the bindings call. The mapping context is checked after remapping (the right keys are mapped), but no real key press or gamepad has driven it, and Settings > Controls' key capture has never been used by a person | GPU machine |

## 4. Tool installs (M0.2)

Installed via winget on 2026-11-30; both installers' hashes were verified by winget and both exited 0.

| Tool | winget ID | Version | Executable | Verified by |
|---|---|---|---|---|
| Blender | `BlenderFoundation.Blender` | 5.3.0 (build date 2026-11-10) | `C:\Program Files\Blender Foundation\Blender 5.3\blender.exe` | `blender.exe --version` |
| Audacity | `Audacity.Audacity` | 4.0.2 (4.0.2.263060742) | `C:\Program Files\Audacity 4\bin\Audacity4.exe` | `winget list` (GUI not launched) |

Both are free/open-source (GPL); no cost. Blender `.blend` files and Audacity `.aup3` projects are already LFS-tracked in `.gitattributes`. Audio *listening* checks still need a non-RDP session (R1).

## 5. Remaining plan

Per decision 0002, functional work proceeds headless. Visual, performance and listening checks wait for D1.

**The functional campaign is complete as a graybox:** prologue, chapters 1–8 with their outcome choices, the finale, the front end with three save slots, and the accessibility list, all verified headless (79/79 tests, a 450-step full-campaign autoplay in the editor and in the packaged build). Every entry of the world docs' optional-content lists is built or already covered by earlier content (M22, M24; decision 0024 says which), and every asset is validated on each test run (M23). The player screens of 04_UI_UX.md are built too (M21, the Field Book).

**Every open design question has a recorded answer** (decisions 0016–0019).
- The encounters the world docs ask for are built (M13).
- So are the systems once held for D1: swimming and the piloted submersible (M14), driving (M15), real gravity and the time trial (M16), pursuits (M17) and the species roster (M18).

What remains:
- **D1:** tuning, comfort, visuals, performance and listening.
- **Assets:** models, rigs, animation and real sound.
- **People:** voice and playtesting.

**Needs the owner:**
- review of decisions 0016–0019 (the answers to the design docs' open questions, and the systems built under "without any condition"; override any of them);
- the GitHub sign-in as `skdreamdev-src` (`gh auth login`), so the local commits can be pushed;
- purchases or licences for any non-free assets;
- voice casting and recording;
- playtesting.

**Waiting for D1 (GPU/review machine):** M0.6 benchmark and minimum spec, visual review of every map/asset, performance budgets, audio listening tests (including every `GEN-AUD-*` placeholder).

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
