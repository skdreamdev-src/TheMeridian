# 0018 — Swimming, vehicles, real gravity, timed challenges and pursuits

- **Date:** 2026-12-01
- **Made by:** Claude Code under decision 0002. On 2026-12-01 the owner said: "complete this project without any condition by yourself end to end".
- **Owner override:** any part can be overridden.
- **Supersedes:** the "waits for D1" answers in decision 0016 (W03 Q2, W05 Q1, W06 Q1, W07 Q1, W08 Q2) and decision 0017 E5.
- **Why now:** those systems were held back because their feel has to be tuned on real hardware. The owner asked for no conditions, so they are built now as graybox systems:
  - every tuning value is a data field (the map builder sets them; nothing is hard-coded in the rules);
  - their rules are unit tested;
  - the full-campaign autoplay plays each one.

  Tuning them on a GPU machine is still worth doing. It no longer blocks them.

## Swimming and the piloted submersible (chapter 5, M14)
| # | Decision | Why |
|---|---|---|
| S1 | **Swimming is a state of the one character** (02_Core_Gameplay_Systems.md §1). In open water the diver walks the seabed in weighted boots, as before.<br>• **Jump** kicks off and swims freely in three dimensions: Jump rises, the new **Descend** control (C / left shoulder, remappable) sinks.<br>• Sinking onto the seabed puts the boots down again.<br>• At the surface the swimmer floats with head out, **breathes and refills**, and hauls out onto any ledge near the waterline. | The design asks for buoyancy on the reef shelf and a minimum "swimming" state. Keeping boots as the resting state keeps the seabed routes and every earlier test unchanged. |
| S2 | **Swimming uses the engine's flying mode, not physics water volumes.** The Meridian water volume already defines depth, air and the underwater mix. | One source of truth for water; no brush volumes in generated maps. |
| S3 | **Optional ruin chamber** (side quest `Quest.W05.RuinChamber`): a carved room raised six metres on a pillar above the settlement. Only a swimmer reaches it. Reward: evidence `Evidence.W05.ChamberMural`. | 05_Project_Deep_Blue.md optional content: "optional ruin chambers". It gives swimming a reason. |
| S4 | **The submersible is piloted** (`AMeridianSubmersible`).<br>• **Controls:** throttle and brake on forward/back, turn on left/right, rise on Jump, sink on Descend.<br>• **Handling:** acceleration 2.5 m/s², top speed 6 m/s, braking 6 m/s², drag 1.5 m/s², 50°/s turn, 2.2 m/s vertical.<br>• **Collision:** real. A scrape slows the hull and slides it along the rock; it never breaks.<br>• **Tether:** 38 m from the lip winch; the hull cannot pull past it.<br>• **Docking:** at the observatory airlock. The cabin is dry: no air drain or pressure limit aboard. | The world doc lists these exact qualities: "accessible acceleration, turn rate, vertical movement, braking and tether behavior". Failure costs time, never progress. |
| S5 | **The pressure canyon is now a real route.** Two walls 16 m apart, and a rock shelf to steer around. | "Pressure Canyon: narrow deep route … submersible navigation". |
| S6 | **Vehicle assist** (new accessibility option, save v4): the submersible flies the authored canyon route by itself, and the train drives itself (T4). | Accessibility (04_UI_UX.md); some players cannot steer in three dimensions. |
| S7 | **Vehicles keep the character as the player's pawn.** Boarding hides the character inside the vehicle, moves the view to the vehicle camera and routes the controls to it.<br>• Detectors ignore a player inside a hull.<br>• Saving stays allowed: saves record the world and its arrival point, not a position. | Every system that finds "the player" keeps working. Possessing a separate pawn would have touched all of them. |

## Driving the Last Train (chapter 6, M15)
| # | Decision | Why |
|---|---|---|
| T1 | **The Snow Pass leg is driven** (yard to the ruined station, `AMeridianTrainCab`). The departure lever now puts the player in the cab.<br>• **Controls:** forward is power (6 km/h per second, up to 70 km/h); back is brake (12 km/h per second, half that on ice).<br>• **The pass:** a curve over the ice has a 30 km/h limit, announced 150 m ahead.<br>• **Arrival:** stop with the cab inside the 100 m platform window. | "The train can be driven directly only where it creates meaningful gameplay"; the Snow Pass is "weather, braking and route planning". The second leg (the tunnel) stays guided. |
| T2 | **No derailment.** Over the limit on the curve for more than a second, the wheels slip and the emergency brake stops the train, with sand on the rails. Then the player drives on. Running past the platform, Mara backs the train up to it. | The world doc asks for an "approachable" system and recoverable setbacks. Mistakes cost time, never progress. |
| T3 | **Each part of the Snow Pass has its own placeholder:** the pass, the ice and the platform are graybox; brake squeal is a generated cue (`SW_TrainBrake`). | Same audio pipeline as decision 0004. |
| T4 | **Vehicle assist drives the line by itself.** It keeps under every limit (planning for weak brakes on the ice) and stops at the platform centre. | Accessibility. |

## Real gravity and timed challenges (chapter 7, M16)
| # | Decision | Why |
|---|---|---|
| G1 | **Real gravity lives in an optional challenge room** (the Turning Room), not on the main path. The main-path anchors keep their guided fall. | The four main regions are built around twin anchors. Turning them real would rebuild every puzzle, and the guided fall is the comfortable default for the story path. The challenge room is where the design asks for optional, harder movement. |
| G2 | **Gravity plates turn the character's gravity for real** (UE custom gravity): the player falls to the ceiling and walks on it. Movement and the camera follow the new "down". The physical gravity turns at once, so the fall goes straight to the new floor; only the view turns over time. | Answers 0016's W07 question 1 with the real system, in the place where it is optional. |
| G3 | **Comfort.** By default the camera rolls smoothly (0.6 s, about its own forward axis) to the new floor. **Gravity turns cut instantly** is a new option (save v4). Leaving the room, a reset or a fall always restores normal gravity, and the view cuts back rather than rolling. | Comfort options for motion (07_Dreamwalker.md acceptance: "Motion/visual effects have comfort settings"). |
| G4 | **Time trial** over the same room: a start plinth, gates in order, a finish. Best time is saved (`Dream_TrialBestTenths`). Timing assist (save v4):<br>• Standard;<br>• Relaxed (+50% time);<br>• Untimed.<br><br>The reward is the same in every mode. | 07_Dreamwalker.md optional content: "challenge rooms … time-trial traversal". Decision 0017 E5 asked for a timing assist. |

## Pursuits (chapters 3 and 8, M17)
| # | Decision | Why |
|---|---|---|
| P1 | **A detector can pursue** (`bPursues`). Once fully alerted it chases the player at a fixed speed, slower than walking, instead of recovering them at once.<br>• **Caught** (within reach): the usual recovery. Position is lost, never progress.<br>• **Escaped:** reach a safe zone, or break line of sight long enough, and it gives up and returns to its patrol. | One shared foundation for pursue/return states (02_Core_Gameplay_Systems.md §8). |
| P2 | **The House presence pursues** down the family wing. The authored escape is back through the hidden doorway into the library, where it never follows. | 03_The_House_That_Remembers.md: "One sound-driven presence or pursuit system can pressure exploration, but behavior must be learnable." |
| P3 | **The Primeval guardian chases** when it sees you. The authored escape is the boulder gap, too narrow for it. | Answers decision 0016 W08 Q2 with an authored escape route. |
| P4 | **Reduced pursuit intensity** (the existing House reduced-intensity option, now in the settings menu and applying to every pursuer):<br>• slower pursuit;<br>• earlier warnings;<br>• a quicker give-up. | The House doc asks for "lower pursuit frequency … and an optional warning cue". |

## Verified
See `Docs/PROJECT_STATUS.md` (M14–M17): unit tests for each rule set, and the full-campaign autoplay playing every system.

## Not done here
- Feel and comfort tuning on a GPU machine: speeds, camera, the gravity roll, how the pursuits read.
- Animation: swimming, cab and creature animations.
- Real art for the cab, the hull and the challenge room.
