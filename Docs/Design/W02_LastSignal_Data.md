# Last Signal (chapter 2): data and graybox design

- **Status:** implemented as a graybox (decisions 0002 and 0006). The data assets and the map are generated from code by `-run=MeridianBuildContent`. The owner can still review and override this design.
- **Sources:**
  - `ProjectBrief/DESIGN/Worlds/02_Last_Signal.md`: identity, Signal Hijack rules, mission beats, vertical-slice definition, acceptance checklist.
  - `ProjectBrief/DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md`: missions 2.1–2.4 and the side missions.
  - `ProjectBrief/DESIGN/Narrative/World_State_Matrix.md`: `Anchor_LastSignal_Restored`.
  - `ProjectBrief/DESIGN/Audio/Audio_Scene_and_Adaptive_Music_Design.md`: Last Signal recipe.
- **Where it lives in code:**
  - content: `Source/Meridian/Private/Dev/MeridianSliceSpec.cpp` (chapter 2 block);
  - map: `Source/MeridianEditor/Private/MeridianSliceMaps.cpp` (`BuildLastSignal`, plus the hub additions);
  - systems: `Source/Meridian/Public/Stealth/`.

## Systems
| System | Rules | Code | Tests |
|---|---|---|---|
| Detection | Suspicion goes from 0 to 1 only while the player is inside the view cone, in range and in line of sight.<br>• Closer is faster (1.5× at point blank, 0.5× at the edge, about 1.6 s at mid range).<br>• States: Unaware → Suspicious (0.3) → Alerted (1.0).<br>• An alert holds for 2 s after the player was last seen, then drains over 3 s.<br>• On the way down there is hysteresis: Unaware again only below 0.15. | `MeridianStealth::` | `Meridian.Stealth.ViewCone`, `.SuspicionIsReadableAndFair` (includes the no-flicker check, mutation-proven) |
| Detectors | `AMeridianSecurityDetector`: a fixed or sweeping camera, or a waypoint patrol drone.<br>When it alerts:<br>• alert cue;<br>• "Detected by the … Security returns you to the last safe point.";<br>• one second later, the player is moved to the detector's recovery point.<br>A detection costs position, never progress. | Stealth actors | Autoplay |
| Signal Hijack | Ability `Ability.SignalHijack`: instant, 2 s cooldown, unlimited uses, needs `AbilityTarget.SignalNode`, Last Signal only. A node must be powered and exposed. A refusal explains itself and does not spend the ability. Effects are bounded (at most 120 s) and temporary:<br>• camera loop and drone reroute blind the target;<br>• distraction turns the target toward the node;<br>• door unlock opens a door, which never closes on the player;<br>• power cut. | `MeridianHijack::`, `AMeridianSignalNode` | `Meridian.Stealth.HijackIsBoundedAndExplained` (mutation-proven); autoplay |
| Direct fallback | Power-isolation switches (`AMeridianPowerSwitch`) toggle hazards and doors:<br>• live water (`AMeridianHazardVolume`) warns the player and returns them while it is powered;<br>• a magnetic door fails open when its power is cut. | Network actors | Autoplay |
| Readout | The HUD shows "Security: Hidden / Suspicious / DETECTED", a suspicion bar, and timers for active hijacks. | `AMeridianHUD` | — (visual check on D1) |
| Adaptive audio | `Audio.W02.TransitUnderpass` (rain + Meridian theme) switches to `Audio.W02.Alert` (rain + quiet theme + tension pulse) while any detector is alerted, and back afterwards. The shared layers never restart. | `UMeridianStealthSubsystem` → `UMeridianAudioSubsystem::SetSecurityAlert` | `Meridian.Integration.WorldAudio`; autoplay |

## Quests
| Quest ID | Category | Requires | Stages → objectives (*optional*) | On completion |
|---|---|---|---|---|
| `Quest.W02.DistrictWithoutName` (2.1) | Main | `Quest.W01.ReturnToMeridian` | **Arrive:** ReachMarketCanyon, *ReadPatrolNotice* · **Signal:** TraceRepeatingSignal | Ability `Ability.SignalHijack` |
| `Quest.W02.BlindTheWatchers` (2.2) | Main | 2.1 | **Hijack:** HijackCamera · **Route:** ReachServiceYard | — |
| `Quest.W02.RelayTower` (2.3) | Main | 2.2 | **Infiltrate:** EnterRelayTower · **Recover:** RecoverNetworkRecording | Evidence `Evidence.W02.NetworkRecording` |
| `Quest.W02.RouteThatShouldNotExist` (2.4) | Main | 2.3 | **Relay:** ActivateTransitRelay · **Return:** ReturnThroughGate, RestoreTransitWing (hub) | `Anchor_LastSignal_Restored = true`; hub room `Hub.TransitWing`; evidence `Evidence.W02.TrainRoute` (the Last Train route, inbound to 6.3); unlock `World.W03.House` |
| `Quest.W02.SurvivorSignal` | Side | 2.1 | **Answer:** FindSurvivorBeacon, AnswerFromAntenna | Evidence `Evidence.W02.SurvivorLog` |
| `Quest.W02.HiddenBroadcast` | Side | 2.1 | **Broadcast:** FindTheJunction (service yard), FindTheCodeCache (market roof; refused before the junction is found), PlayTheBroadcast (refused without the code) | Evidence `Evidence.W02.HiddenBroadcast` (decision 0022) |
| `Quest.W02.DroneSalvage` | Side | 2.1 | **Salvage:** SalvageTheMarketDrone, SalvageTheYardDrone, BuildTheRepeater (transit platform; refused until both drones are salvaged) | Evidence `Evidence.W02.DroneSalvage` (decision 0024) |

## Graybox layout (west to east)
1. **Transit Underpass** (arrival):
   - a sweeping camera that a player can avoid by keeping to the south wall;
   - the patrol notice.
2. **Neon Market Canyon:**
   - market stalls for cover;
   - the signal receiver (2.1);
   - the survivor beacon;
   - a rooftop antenna up the north stairs (side quest);
   - a patrol drone looping on the south street.
3. **The checkpoint (2.2):** a fixed camera watches the only open passage into the service yard. Two ways through:
   - **Hijack:** loop the camera from the checkpoint node (15 s);
   - **Flooded service tunnel:** no hacking, but the water is live until the tunnel junction is isolated.
4. **Service yard / Relay Tower (2.3):** two ways in.
   - **Front door:** opened by the tower door node (20 s).
   - **Maintenance door:** fails open when the maintenance junction is cut (no hacking).
   - **Inside:** a sweeping camera that the PA node (outside, by the door) can distract.
   - **Teaching refusals:** a sealed relay node next to the door explains why isolated nodes cannot be hacked.
   - **The capsule:** holds the recording.
5. **Transit platform (2.4):** the transit relay and the return gate.

**The hub gains:**
- the Last Signal gate starts 2.1;
- a transit console (2.4, after the return);
- the Transit wing door (opens with `Anchor_LastSignal_Restored`);
- the House gate (chapter 3), unlocked by 2.4. Its map is not built yet, so travel there is refused safely: "The gate flickers, but nothing answers on the other side yet."

## Acceptance checklist (02_Last_Signal.md), current evidence
| Item | Status |
|---|---|
| All detection states are readable and fair | **Rules met and tested:** a warning state before alert, distance-weighted, hold then drain, hysteresis, recovery without progress loss. **Not yet checked:** readability on screen (D1). |
| Signal Hijack effects are bounded and temporary | Tested: cap of 120 s, no stacking, refusals do not extend effects; the autoplay sees each effect end. |
| Main objective has at least two viable approaches | 2.2: hijack the camera, or isolate the junction and take the tunnel. 2.3: hijack the front door, or cut the maintenance power. The autoplay exercises both mechanisms of each pair. |
| No essential path depends on a single fragile AI behavior | Detectors are deterministic: no randomness, no pursuit. The drone only patrols. |
| Rain/neon lighting preserves gameplay contrast | Not done: graybox lighting only (D1). |
| Important audio cues are audible beneath music and rain | Not checked: needs a listening test (owner / D1). |

## Open questions for the owner
> **Answered 2026-12-01 by decision 0016** (defaults the owner can override). Question 1 is built: `Choice.W02.DistrictPower` = Survivors / Gate, chosen at the transit relay. Combat stays out.

1. **District outcome:** "powered for survivors or rerouted to stabilise a Meridian gate". This needs a documented enum key, proposed as `LastSignal_District_Power` {Undecided, Survivors, Gate}. Like the Echoes outcome, it was not added (decision 0006). Should both outcome choices go in together?
2. **Combat:** the chapter is fully stealth and systems based. Security drones that pursue and attack, and turrets, are not built. The world doc says "the chapter should not require constant shooting", so this default fits.
