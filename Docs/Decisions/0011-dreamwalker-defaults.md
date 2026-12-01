# 0011 — Dreamwalker (chapter 7) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W07_Dreamwalker_Data.md`.

| # | Decision | Why |
|---|---|---|
| D1 | **Two rules: gravity orientation (down/up) and time state (present/past).** Each field holds one or both. | "Limit simultaneous changes to one or two active rules"; "a small set of environmental rules". Geometry is left as an open question. |
| D2 | **Rules turn only at authored points:** gravity from a stable anchor ring, time at a time lens, inside a rule field. Elsewhere the ability is refused with a reason and nothing is spent. | "Use authored rule volumes and clearly marked interactables"; the core loop's "identify stable anchors". |
| D3 | **A gravity turn carries the player to the anchor's twin.** The character's real gravity is not flipped, so there is no camera roll and no long fall. | Comfort and readability can't be reviewed on this machine (D1 GPU). A real flip stays possible later (UE custom gravity). |
| D4 | **Changes that would trap the player are refused:** matter appearing in their space, their only ground fading, or a landing inside matter. | "Geometry changes never create invisible collision traps"; "no irreversible softlock". |
| D5 | **Field states are not saved.** Every field is at rest on arrival, each region has a reset stone, and arrival-island waystones lead to every reached region. | "Every puzzle has a reset path"; a loaded save can never be stuck behind a solved puzzle. |
| D6 | **Dream Rules is unlocked by the anchor pillar when the rule is taught** (new action `UnlockAbility`). 7.1 also lists it as its reward. | The ability is taught mid-quest. The reward entry keeps the content validator's "every ability is obtainable" check meaningful. |
| D7 | **World abilities can be refused by a world system before activation** (`UMeridianAbilityEventSubsystem::OnAbilityCheck`). | Untargeted abilities had no way to say "not here" without being spent. |
| D8 | **7.3's original memory is the upside-down city.** It is identified by matching the Last Signal route (`Evidence.W02.TrainRoute`). The reflection asks to stay or fade (`Choice.W07.Reflection`). | "Compare duplicated spaces and identify the original memory" using "evidence from previous worlds"; the anchor theme "identity and memory are not errors to erase". |
| D9 | **`Dreamwalker_RuleMastery` is an enum {Unproven, Mastered}, set to Mastered by 7.4.** 7.4 also opens the Navigation Gallery and unlocks Primeval (W08). | World State Matrix: "World 7 finale — unlocks final Convergence interaction"; the hub design's Navigation Gallery hosts the map table. |
| D10 | **The arrival line reflects `Choice.W06.NextRoute`.** | The chapter 6 route choice "affects the next expedition", without reordering chapters. |
