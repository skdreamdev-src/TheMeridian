# 0016 — Chapter outcomes, and answers to the design docs' open questions

- **Date:** 2026-12-01
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself", repeated on 2026-12-01). The owner can override any part.
- **Why now:** the world docs ask for outcome choices in chapters 1–3 that were not built yet. Every design doc ended with open questions for the owner. Under decision 0002 they are design defaults to decide and record, not reasons to wait.

## Part 1 — What M12 builds

| # | Decision | Why |
|---|---|---|
| O1 | **Echoes outcome: `Choice.W01.ArchivePriority` = Preserved / Extracted / Stabilized.** Taking the Anchor fragment (1.3) sets the flooded archive moving again, and the Wayfinder protects one thing (`Dialogue.W01.ArchiveChoice`, narration). Shown in the Meridian's archive-wing exhibit (rubbings, the star plate, or a model of the shored chamber), in the Station Keeper's archive answer, in a line on any later visit to Echoes, and in the epilogue. | 01_Echoes_of_the_Forgotten.md: "preserving the archive, extracting a key artifact, or stabilizing the flooded chamber … changes the Meridian exhibit and one later dialogue; it must not block campaign completion." Every answer completes the chapter. |
| O2 | **Last Signal outcome: `Choice.W02.DistrictPower` = Survivors / Gate.** Waking the transit relay (2.4) brings in the Signal Engineer, a survivor on the relay channel (`Dialogue.W02.DistrictPower`). The relay works either way. Survivors: lamp strings over the market and the platform, and a survivors' radio in the hub. Gate: a power conduit to the return gate, and a stabiliser ring over the Last Signal gate in the hub. Either way, a line on any later visit and an epilogue line. | 02_Last_Signal.md: "A district can be powered for local survivors or rerouted to stabilize a Meridian gate. Show visible lighting/traffic/inhabitant changes. Neither choice should permanently remove core progression." The story bible names a Signal Engineer. |
| O3 | **House outcome: `Choice.W03.MemoryThread` = Preserved / Released.** At the hidden plan (3.4), the occupant asks whether the House may keep its last memory (`Dialogue.W03.MemoryThread`). Shown in a new Station Keeper topic ("I went to the House"), a line on any later visit, and the epilogue. **`House_MemoryThread_Resolved` stays {Unresolved, Resolved}**: it is the progression key that later chapters read; the outcome is a separate choice flag, like chapters 6–8. | World State Matrix: the memory thread changes "character and hub dialogue"; 03_The_House_That_Remembers.md: "memory can preserve, distort or imprison". Keeping the progression key unchanged needs no save migration and no change to its readers. |
| O4 | **Crew trust is read later (`Train_Crew_Trust` ≥ 6).** New condition type `WorldStateIntAtLeast`, appended to the enum so stored values do not shift. Trusting crew: Mara on the radio when the Wayfinder arrives in chapters 7 and 8, and a crew support point on the hub's rail platform (checks the kit, restores charges, saves). Otherwise, quiet lines and "No one answers from the crew carriage." | World State Matrix: trust drives "passenger scenes and available support". |
| O5 | **After the ending, every gate stays open in all three endings.** The ending changes the hub's shape and the epilogue, not the player's access. | Separate Paths says "travel is still possible, but rare and careful". Closing gates on a finished save would lock away optional content and the revisit lines. (Answers Finale question 3.) |
| O6 | **Older saves:** a save that finished a chapter before these choices existed has no outcome flag. It gets the old Keeper topic ("AskArchive") and the old House epilogue line; outcome-specific exhibits, lines and epilogue lines are simply absent. Nothing to migrate. | Choice flags are optional by design (SAVE_SCHEMA.md). |

## Part 2 — Answers to every open question in `Docs/Design/*_Data.md`

| Doc · question | Answer | Status |
|---|---|---|
| W01 · 1 Echoes outcome | Yes, as a choice flag (O1). | Built (M12) |
| W01 · 2 When W02 unlocks | Keep the end of 1.4: the chapters run in order (Chapter_Sequence_and_Mission_Board.md). | Unchanged |
| W01 · 3 Memory Vision charges | Keep two charges, restored at beacons and checkpoints. The scarcity is small and teaches the beacons. | Unchanged |
| W02 · 1 District outcome | Yes (O2). | Built (M12) |
| W02 · 2 Combat | No combat: drones and cameras detect and send the player back. The world doc says the chapter "should not require constant shooting". | Unchanged |
| W03 · 1 Memory-thread outcome | Yes (O3). | Built (M12) |
| W03 · 2 Pursuit | Keep the patrol-and-catch presence. A chase must be tuned for fairness and comfort on real hardware. | **Superseded:** built in M17 (decision 0018 P2) |
| W04 · 1 Water and disturbance as saved keys | No. They stay local; the matrix lists only the corridor status, and fewer saved keys means fewer migrations. | Unchanged |
| W04 · 2 Species roster | Keep the placeholder roster (red deer, grey heron, moose, Eurasian lynx, curlew) until the asset pass picks hero species. | Waits for assets |
| W05 · 1 Swimming and the submersible | Keep the guided descent. Free 3D swimming and a free submersible are feel systems that need D1. | **Superseded:** built in M14 (decision 0018 S1–S7) |
| W05 · 2 Large-predator encounter | Wanted: the world doc lists it. Built in M13: the canyon hunter (decision 0017 E1). | Built (M13) |
| W06 · 1 Driving | No direct driving: journeys stay guided, with Train Command as the player's control. Driving needs feel tuning on D1. | **Superseded:** the Snow Pass is driven, M15 (decision 0018 T1–T4) |
| W06 · 2 Trust consequences | Yes (O4). | Built (M12) |
| W06 · 3 `Choice.W06.NextRoute` | Already changes the arrival line in chapter 7. Chapter order stays 7 then 8. | Unchanged |
| W07 · 1 Real gravity | Keep the guided anchor-to-anchor fall. Real gravity flips need a comfort review on D1. | **Superseded:** real gravity in the optional Turning Room, M16 (decision 0018 G1–G3); the main path keeps the guided fall |
| W07 · 2 A third rule (geometry) | No: the design asks for "one or two active rules" per space. | Unchanged |
| W07 · 3 Guardian encounter and challenge rooms | The guardian is built in M13: the cathedral sentinel (decision 0017 E2). Challenge rooms and time trials are optional and wait for D1 (0017 E5). | Guardian built (M13); **challenge room and time trial built, M16** (decision 0018 G1–G4) |
| W07 · 4 What the reflection changes | Already: the chapter 8 arrival line and the epilogue. No change to the finale's options (finale decision F3). | Unchanged |
| W08 · 1 Basin choice beyond the station | It stays in the basin, the epilogue and the arrival line. It does not change the finale's options (F3). | Unchanged |
| W08 · 2 A harder guardian chase | Not now: a chase needs fair, authored escape routes tuned on real hardware. | **Superseded:** built in M17 with an authored escape (decision 0018 P3) |
| W08 · 3 More species | Keep one predator and one herd until the asset pass (Optional_Dinosaur_Asset_Leads.md). | **Superseded:** the three named species are in as graybox, M18 (decision 0019); their models and calls wait for assets |
| Finale · 1 Ending presentation | Text epilogue now; cinematics, music and voice need the asset pipeline and D1. | Waits for D1 and assets |
| Finale · 2 Choice gating | All three families are always offered (finale decision F3). | Unchanged |
| Finale · 3 Post-game gates | Stay open (O5). | Built (M12) |

## Verified
See `Docs/PROJECT_STATUS.md` (M12): the tests `Meridian.Outcomes.ChapterChoices`, `Meridian.Outcomes.KeeperRemembers` and `Meridian.Outcomes.TrustConditions`, and the full-campaign autoplay, which makes one choice in each of chapters 1–3, then checks the exhibit, the radio, the Keeper, the crew lines, the epilogue, and a trip back to Echoes after the ending.

## Not done here
- How these scenes look and sound: lamps, exhibits and lighting need D1.
- Voice for the Signal Engineer and the occupant.
