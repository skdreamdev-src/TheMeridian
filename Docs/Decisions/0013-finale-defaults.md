# 0013 — Finale (The Convergence) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/Finale_Convergence_Data.md`.

| # | Decision | Why |
|---|---|---|
| F1 | **The finale happens in The Meridian:** the worlds overlap there, the decision is made at the Convergence table and committed at the core. | "The player returns to The Meridian, makes a final network decision". |
| F2 | **The table is gated by `Dreamwalker_RuleMastery` = Mastered** (new condition type `WorldStateEnumIs`). | World State Matrix: rule mastery "unlocks final Convergence interaction". |
| F3 | **All three ending families are always offered**, plus "Not yet". Choosing and committing are separate steps. | "Do not hide the ending behind a large number of obscure collectibles"; a decision this large should not be made by a single misclick. |
| F4 | **Each family is written with its cost.** None is presented as the correct answer. | "The moral presentation must remain nuanced; do not make one ending a simplistic correct answer." |
| F5 | **The epilogue is composed from world state and the player's own choices:** anchors, House, corridor, station, trust, reflection, basin, the oldest fracture. It is shown on a menu screen and can be reread at the core. | "An ending that reflects meaningful world-state variables". Text is what can be built and verified before the asset and D1 work. |
| F6 | **`Convergence_Choice` is an enum {Undecided, SeparatePaths, SharedThreshold, UnifiedControl}.** The hub's final shape follows it. | World State Matrix: "Selects ending branch"; hub evolution. |
| F7 | **After the epilogue, play continues in the Meridian** (post-game). | The game keeps the save meaningful and lets the player see the hub's final shape. Gate behaviour after the ending is left to the owner. |
