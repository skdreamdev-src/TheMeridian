# 0010 — The Last Train Home (chapter 6) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W06_LastTrain_Data.md`.

| # | Decision | Why |
|---|---|---|
| T1 | **Power distribution uses five named presets within a 6-unit budget**, not free sliders. Each journey or job states its needs. | "Avoid an overly complex train simulator; focus on approachable systems"; checklist: "understandable without simulation expertise". |
| T2 | **Train Command (Q) cycles the preset; the power panel does the same.** The HUD shows the current plan. | "Player controls … power modes"; the state is always visible. |
| T3 | **Journeys are guided** (a departure lever moves the train between stops). There is no free driving yet. | "The train can be driven directly only where it creates meaningful gameplay; otherwise use a guided route with interactive tasks." |
| T4 | **The carriage is one interior with doors to each reached stop.** | Keeps the train a "moving field base" in the graybox without a moving level. |
| T5 | **Passenger morale is `Train_Crew_Trust` (int 0–10, default 3), set by what the player offers in conversation.** It shows in the passenger's answer. | "Communicated through conversations and visible behaviour, not a hidden punishment meter alone". |
| T6 | **6.3's junction requires the House coordinates and the Last Signal route.** | The campaign doc: "repair a route junction using evidence from the House and Last Signal". |
| T7 | **6.4 records the next route (`Choice.W06.NextRoute`), opens the Rail Platform and unlocks Dreamwalker (W07).** | "Commit to a route that affects the next expedition"; chapters stay sequential (L1). |
