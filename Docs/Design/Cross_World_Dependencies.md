# Cross-World Dependency Map

- **Purpose:** every place where one world's outcome feeds another, so quest prerequisites, world-state keys and content validation can be planned before each chapter is built (Backlog P4: "Cross-world quest dependency validation").
- **Sources:** the "Rewards and cross-world links" sections of `ProjectBrief/DESIGN/Worlds/01–08_*.md` and `ProjectBrief/DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md`. Nothing here is new design; open questions are listed at the end.

## Campaign spine
Prologue (hub) → W01 Echoes → W02 Last Signal → W03 House → W04 Wild Earth → W05 Deep Blue → W06 Last Train → W07 Dreamwalker → W08 Primeval → Finale (hub).

The campaign doc requires pacing ("must not unlock all eight worlds at once"). Content validation enforces it: a main quest may not require a quest from a later chapter.

## Links between worlds
| # | From | What it provides | To | Kind | Campaign beat |
|---|---|---|---|---|---|
| 1 | W01 Echoes | Symbol sequence that decodes an old Last Signal network key | W02 | Evidence → key | 1.4 |
| 2 | W02 Last Signal | Old station route used by the Last Train | W06 | Route data | 2.4 |
| 3 | W03 House | Coordinates pointing to the railway network | W06 | Route data | 3.4 |
| 4 | W03 House | Coordinate pattern shared with Dreamwalker | W07 | Puzzle motif | 3.4 |
| 5 | W02 + W03 | Evidence used to repair the route junction | W06 | Evidence (inbound to 6.3) | 6.3 |
| 6 | W04 Wild Earth | Tools, observation practice and ecological data for reading creature signs | W08 | Knowledge/tools | 4.4 |
| 7 | W05 Deep Blue | Components and knowledge that improve the field-lab carriage | W06 | Train upgrade | 5.x |
| 8 | W05 Deep Blue | Signal pattern that becomes a Dreamwalker puzzle motif | W07 | Puzzle motif | 5.4 |
| 9 | W06 Last Train | Carries research teams/tools to Wild Earth and Primeval | W04 (revisit), W08 | Logistics | 6.4 |
| 10 | W01–W06 | "Evidence from previous worlds" in the Mirror City puzzle | W07 | Evidence (inbound to 7.3) | 7.3 |
| 11 | W08 Primeval | Field equipment and ecology knowledge improve later optional objectives | W04 (revisit, optional) | Side content | — |
| 12 | W08 Primeval | Evidence that unlocks the final Dreamwalker context | W07 or Finale (see Q1) | Evidence | 8.4 |

## Links to the hub and the finale
| From | Hub change | Finale input |
|---|---|---|
| W01 | Archive wing restored (`Hub.ArchiveWing`, `Anchor_Echoes_Restored`) | Evidence explaining the Convergence Attempt |
| W02 | Power restored to a Meridian wing (`Anchor_LastSignal_Restored`) | Machine logs: an alternate account of the Convergence |
| W03 | Character and hub dialogue change (`House_MemoryThread_Resolved`) | Evidence the Cartographer used memory records |
| W04 | Research display changes (`WildEarth_Corridor_Status`) | Anchor instability affects migration and environmental cycles |
| W05 | Ancient energy tech stabilizes a gate (`DeepBlue_Station_Status`) | Energy signature shared with the Meridian gates (5.4) |
| W06 | Train becomes the mobile base (`Train_Crew_Trust`, train save section) | — |
| W07 | Unlocks the final Convergence interaction (`Dreamwalker_RuleMastery`) | Convergence interface and the final choice context |
| W08 | Primeval research archive | What the player knows before the finale (`Primeval_Evidence_Set`), so it feeds `Convergence_Choice` |

World-state keys in backticks are from `ProjectBrief/DESIGN/Narrative/World_State_Matrix.md`. Only `Anchor_Echoes_Restored` is registered in code so far. Each other key is added, documented and tested when its chapter starts.

## How these become data
- Evidence links (1, 5, 10, 12) are `Evidence.*` IDs granted by quests or dialogue and checked by dialogue/quest conditions. Content validation warns when a condition needs evidence that nothing grants.
- Route and motif links (2, 3, 4, 8) become main-quest prerequisites only when the later chapter truly cannot proceed without them. Otherwise they stay evidence-gated optional lines.
- Revisits to earlier worlds (9, 11) must be **side** content. A main quest that depends on a later chapter is a validation error.
- Hub changes are quest completion effects (`UnlockHubRoomIds`, `CompletionStateEffects`), as in Echoes 1.4.

## Open questions for the owner
1. **Q1, link 12:** Dreamwalker (chapter 7) comes before Primeval (chapter 8). "Evidence unlocks final Dreamwalker context" therefore means one of two things: a return to Dreamwalker after Primeval, or context shown in the Finale at the hub. Which is it? As a main-quest dependency, it would break chapter order.
2. **Q2, link 7:** the field-lab carriage is unlocked in 6.4, but Deep Blue components "improve" it. Is that an upgrade installed after 6.4, which would require visiting W05 first (already true in chapter order)?
3. **Q3:** World 6 is the only chapter whose state key is a range (`Train_Crew_Trust`). Its bounds and default need defining before W06 starts.
