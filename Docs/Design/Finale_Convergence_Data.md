# Finale — The Convergence: data and graybox design

- **Status:** implemented as a graybox in The Meridian (decisions 0002 and 0013). The owner can still review and override this design.
- **Sources:**
  - `ProjectBrief/DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md`: "Finale — The Convergence" and "Ending families".
  - `ProjectBrief/DESIGN/Narrative/World_State_Matrix.md`: `Dreamwalker_RuleMastery`, `Primeval_Evidence_Set`, `Convergence_Choice`.
  - `ProjectBrief/DESIGN/Hub/The_Meridian_Hub_Design.md`: hub evolution, Navigation Gallery.
- **Where it lives in code:**
  - quest and dialogue: `MeridianSliceSpec.cpp` (`Quest.W00.Convergence`, `Dialogue.W00.Convergence`);
  - epilogue: `Source/Meridian/Public/Game/MeridianEpilogue.h`;
  - screen: `UMeridianMenuSubsystem` (`EMeridianMenuScreen::Epilogue`);
  - hub: `MeridianSliceMaps.cpp` (`BuildHub`).

## Flow
1. **The worlds overlap.** Archiving the basin's research (8.5) starts `Quest.W00.Convergence`. While it is active, pieces of other worlds appear in the hub: roots through the concourse floor, a rail line, rain falling from nowhere. Walking into the concourse completes **SeeTheOverlap**.
2. **Decide at the Convergence table.** It opens only when `Dreamwalker_RuleMastery` = Mastered (the World State Matrix's "unlocks final Convergence interaction") and the finale is active. The Station Keeper lays out three ending families and a "Not yet" option:
   - **Separate Paths:** each world keeps its own shape; travel stays rare and careful.
   - **Shared Threshold:** a door between worlds opens only where both sides agree.
   - **Unified Control:** the network is held steady from the Meridian, as the Cartographer planned.
   Each answer names what is kept and what is given up. None is framed as correct. Choosing sets `Convergence_Choice`. "Not yet" changes nothing.
3. **Commit at the Convergence core.** It works only once a family is chosen. It completes the finale, saves, and shows the **epilogue** screen (the game pauses). "Continue in the Meridian" returns to free play.
4. **The hub's final shape** follows the choice: gate seals (Separate Paths), a threshold arch (Shared Threshold) or a control spire (Unified Control). The overlap pieces settle away.

## The epilogue (`MeridianEpilogue::Compose`)
- **One paragraph for the ending family.**
- **Then one line for each thing this playthrough changed:**
  - both Anchors restored;
  - the House's memory resolved;
  - the Wild Earth corridor restored;
  - the Deep Blue station restored;
  - the crew's trust (6 or more: "a crew, not cargo"; otherwise "they keep to themselves");
  - the reflection kept or released;
  - the basin priority;
  - the oldest fracture found.
- **Then the Meridian's own closing line.**
- Nothing comes from collectibles ("do not hide the ending behind a large number of obscure collectibles"). Every line comes from main-path outcomes or choices the player made.
- The commit core can be used again later to reread the epilogue.

## World state
| Key | Type / values | Set by |
|---|---|---|
| `Convergence_Choice` | enum {Undecided, SeparatePaths, SharedThreshold, UnifiedControl} / Undecided | The Convergence decision (dialogue consequence) |
| `Dreamwalker_RuleMastery` | enum {Unproven, Mastered} (chapter 7) | Read here: gates the Convergence table |
| `Primeval_Evidence_Set` | The journal's `Evidence.W08.*` (chapter 8) | Read here: the oldest-fracture line |

New condition type: `WorldStateEnumIs` (Key = value, can be negated), used by the table, the core and the ending room states.

## Verified
- `Meridian.Finale.EpilogueReflectsTheWorldState`:
  - undecided gives no epilogue;
  - three distinct openings;
  - lines appear only for outcomes the profile holds;
  - a different basin choice gives a different line.
- `Meridian.Finale.EnumWorldStateConditions`:
  - the table is gated by mastery;
  - the core refuses while undecided;
  - undocumented values are rejected.
- Autoplay, full campaign:
  - the overlap appears;
  - the core refuses before a decision;
  - "Not yet" leaves the choice Undecided;
  - Shared Threshold, then commit: the quest completes, progress saves, and the epilogue shows paused with 10 lines matching this playthrough;
  - Continue unpauses, the threshold arch stands, the other endings' pieces are absent and the overlap is gone;
  - after a main-menu round trip the finale is still complete.

## Open questions for the owner
> **Answered 2026-12-01 by decision 0016** (defaults the owner can override). Presentation waits for D1 and assets. All families stay offered. After the ending, every gate stays open.

1. **Ending presentation:** the epilogue is text on a menu screen. Cinematics, music and voice for each family need the D1 machine and the asset pipeline.
2. **Choice gating:** all three families are always offered. Should any depend on world state (for example, Shared Threshold only with the crew's trust)?
3. **Post-game:** the player continues in the Meridian. Should the gates close, stay open, or change per ending?
