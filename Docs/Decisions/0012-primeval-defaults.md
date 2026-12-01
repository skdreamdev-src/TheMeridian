# 0012 — Primeval (chapter 8) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W08_Primeval_Data.md`.

| # | Decision | Why |
|---|---|---|
| P1 | **Field Study shares Field Ecology's rules** (confidence from sign kinds, sighting vs call, too-close refusal). Signs are filed under the world they were recorded in (`Evidence.W08.Sign.*`). | Both designs describe the same non-invasive observation verb. One tested rule set avoids two diverging copies. |
| P2 | **The guardian is a predator built on the stealth detector:** cone, line of sight, suspicion, warning, alert, recovery to a safe point, then forgetting. | "Survive … through observation, route choice, cover and timing"; "predators telegraph danger and can disengage"; "killing the animal is not the default solution". |
| P3 | **Being noticed by the guardian costs position, never life:** the player backs off to the territory's edge. | The project's rule that a failure is a recoverable setback (as in chapters 2 and 3), and "clear escape/fail/recovery state". |
| P4 | **`Primeval_Evidence_Set` is the set of `Evidence.W08.*` IDs in the journal**, not a new world-state key. | The matrix calls it a set; the journal already is one, saved, versioned and tested. A set type in the world-state store would need a save-schema change for no gain. |
| P5 | **The basin choice (`Choice.W08.BasinPriority` = Nests / Station / Artifact) is made in the researcher's call, and each option changes the station area visibly.** | The design's world-state outcomes: "preserve a sensitive nesting zone, relocate the research station, or prioritize recovering a dangerous artifact", with visible changes. |
| P6 | **8.5 completes in the hub by archiving the research, which opens the Workshop.** No new world unlocks: the finale happens in The Meridian. | "Unlock … the Primeval research archive"; the campaign finale "returns to The Meridian". |
| P7 | **Accuracy defaults:** a turkey-sized feathered Velociraptor, the flyer labelled as a pterosaur, and a closed-mouth rumble for T. rex. | The design's realism requirements. |
