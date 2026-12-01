# 0008 — Wild Earth (chapter 4) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W04_WildEarth_Data.md`.

| # | Decision | Why |
|---|---|---|
| E1 | **Observations are journal evidence; confidence is derived.** Each sign kind counts once (1 − ∏(1 − w)); levels are possible, probable and confirmed. Nothing is ever certain. | "Observation records confidence level, not omniscient facts." No save-schema change is needed. |
| E2 | **Two behaviour sets:** skittish (watch, then flee) and territorial (display, then one bluff charge that pushes the player back). Neither harms the player. | The vertical slice asks for "two wildlife behaviour sets"; "predators do not attack on sight"; nonviolent resolution. |
| E3 | **Field Ecology is a pulse that each animal interprets:** a sighting only from a respectful distance and in view; a call within earshot, even through walls; a "too close" message instead of credit when crowding. | "Non-invasive evidence": watching close enough to disturb records nothing. |
| E4 | **Confirmation needs a chain:** the field notebook confirms the lynx only with a track, a call and a camera-trap image. | Mission beat: "complete a non-invasive observation chain". |
| E5 | **The habitat intervention re-routes animals** (alternate patrol routes on quest conditions) and is persisted through `WildEarth_Corridor_Status`. | "Player interventions should visibly change local animal movement … Track a small set of explicit variables." |
| E6 | **No alert music in Wild Earth.** | The world doc warns against "turning the environment into a constant alert system". |
| E7 | **The autoplay's stand points are validated:** room for the capsule and a clear line of sight, trying 8 directions. Cooldown waits check the ability's real remaining cooldown, which runs on game time. | Found during this milestone: a stand point inside a rock, and a real-time wait that a slow frame made too short. Neither was a game bug. |
