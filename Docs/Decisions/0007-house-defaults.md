# 0007 — The House That Remembers (chapter 3) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W03_House_Data.md`.

| # | Decision | Why |
|---|---|---|
| H1 | **Spatial Echo is an untargeted pulse:** instant, 4 s cooldown, 900 cm reveal radius. It reveals hidden passages and never moves the player; opening a revealed passage is the player's choice. | The world doc says it "reveals a limited set of hidden connections" and "never moves the player without consent". |
| H2 | **A reveal waits for its clues.** A pulse before the three clues are found gives a hint instead of using up the reveal. | Found while designing 3.2: otherwise an early pulse would leave the reveal objective unreachable (a softlock). |
| H3 | **Room changes are quest-driven geometry with one shared cue** (`AMeridianRoomStateActor`, `SW_RoomShift`). | "Changes occur at scripted milestones with understandable foreshadowing"; "every major room-state change gets a subtle, consistent sonic cue". |
| H4 | **The presence is the stealth detector, tuned slow and audible.** It patrols, warns and catches, but does not chase or attack. Being caught costs position, never progress. | "Behaviour must be learnable": the same readable suspicion model as chapter 2, with footsteps. Pursuit needs tuning on real hardware. |
| H5 | **Reduced intensity is honoured** (`bHouseReducedIntensity`): the presence notices half as fast, patrols at 60 % speed, and gives a spoken warning. | The world doc asks for "lower pursuit frequency … provide an optional warning cue". |
| H6 | **Clues are journaled when they are found** (new `GrantEvidence` action), not only at quest completion. | Checklist: "clues are journaled". |
| H7 | **`House_MemoryThread_Resolved` is registered as {Unresolved, Resolved}.** The outcome variants are an open question. | The matrix names an enum but no values; values can be added later without a save migration. |
| H8 | **3.4 opens the Crew Quarters and unlocks Wild Earth (W04).** | Matrix: "character and hub dialogue changes"; chapters stay sequential (L1). |
