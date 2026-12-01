# 0006 — Last Signal (chapter 2) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W02_LastSignal_Data.md`.

| # | Decision | Why |
|---|---|---|
| L1 | **Chapters stay sequential:** 2.4 unlocks chapter 3 (The House). | Same rule as chapter 1 (decision 0002). The campaign doc forbids unlocking all worlds at once. |
| L2 | **Detection costs position, never progress.** An alerted detector returns the player to a recovery point after a one-second beat. There is no fail screen, no reload, no lost objectives. | The world doc says failed attempts "never silently corrupt saves or make a mission impossible", and it asks for fairness. |
| L3 | **Signal Hijack:** instant, unlimited uses, 2 s cooldown. Each node bounds its own effect (at most 120 s, no stacking). A refused hijack costs nothing. | The world doc asks for "bounded and temporary" effects. Charges would add bookkeeping without adding any choice. |
| L4 | **Every main objective has a no-hack alternative:** the tunnel junction for 2.2, the maintenance junction for 2.3. | The world doc asks for "a stealth route and a direct-action fallback" and "multiple routes for critical objectives". |
| L5 | **The district outcome choice is deferred** (no `LastSignal_District_Power` key yet). | The world-state matrix lists only `Anchor_LastSignal_Restored` for chapter 2, and the Echoes outcome is deferred the same way. It is an open question for the owner. |
| L6 | **No combat:** no pursuing drones or turrets. Detectors observe; they do not attack. | The world doc says "the chapter should not require constant shooting". Combat is a separate system for later chapters, if the owner wants it. |
| L7 | **Gates to unbuilt worlds refuse travel before anything changes.** `RequestTravel` checks that the map exists; the gate says "nothing answers on the other side yet". | Found while building 2.4: an engine-side load failure falls back to the default map (now the main menu), which would throw the player out of the game. |
| L8 | **Detection adds tension and lowers the theme, but never stops it** (`Audio.W02.Alert` keeps the theme at 0.12). | Found by the autoplay: an alert mix without the theme made it restart after every escape. The audio design says detection "adds a rhythmic tension layer". |
