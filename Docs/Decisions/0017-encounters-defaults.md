# 0017 — Encounters: the Deep Blue hunter and the Dreamwalker sentinel

- **Date:** 2026-12-01
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Follows:** decision 0016, which listed these encounters as the remaining headless work (W05 question 2, W07 question 3).

| # | Decision | Why |
|---|---|---|
| E1 | **Deep Blue: the canyon hunter.** A large, pale predator patrols the canyon lip south of the arch while 5.3 is active. It is dormant before then, so the 5.2 sonar puzzle stays calm. It reuses the stealth detector, with three new, generic options: **noise** (an Echo Pulse within 13 m turns it toward the sound), **light** (a lure lever lights an old lamp on the south rim, and the hunter swims to it for 20 s), and **dormancy** (`ActiveWhen` conditions). **Route and concealment:** a kelp bed hides the southern approach, and the hunter sees only ahead of it, so the submersible can be reached while it swims away or watches the lamp. Being seen costs position, never life: it turns, and the player is back at the settlement steps. | 05_Project_Deep_Blue.md: "A large predator encounter should be about light, noise, route and concealment, not a forced underwater gunfight." Decision 0002: no fail states that cost progress. |
| E2 | **Dreamwalker: the cathedral sentinel.** A stone sentinel at the far end of the nave watches the buried anchor, but **it exists only in the present** (`AMeridianDreamSentinel`). Walking to the anchor in the present gets the player seen, and the dream folds them back to the cathedral door, with a line saying it "only stands in the present". Turned to the past at the nave lens, its plinth is empty. The encounter is passed by understanding the time rule that the cathedral already teaches, not by reflexes. The plaque moved toward the door so reading it stays safe. | 07_Dreamwalker.md: "one guardian encounter. Threats should test understanding of rules rather than rely on high combat difficulty." |
| E3 | **New generic tools:** `DistractDetector` (an action: a lure with an optional cue), detector hearing (`HearingRadiusCm`, `HeardAbilities`), `bApproachesDistraction` (a creature follows a lure rather than only looking), and `ActiveWhen`. They are data-driven, so later encounters (for example the House pursuit or a harder Primeval chase, once tuned on D1) can reuse them. | Fewer one-off systems, and the same detector rules (suspicion, warnings, recovery) everywhere. |
| E4 | **Sounds:** four generated placeholders (`SW_HunterGlide` while it patrols, `SW_HunterTurn` when it notices you, `SW_LureBeacon`, `SW_SentinelWake`), in the same pipeline and register as the others (decision 0004). Every warning is also a subtitle line. | The hunter is learnable by ear, as the guardian and the presence are; the warnings never rely on sound alone. |
| E5 | **Superseded by decision 0018 G1–G4 (built in M16).** Originally: **Not built: challenge rooms and time-trial routes** (07_Dreamwalker.md "Optional content"). A time trial is about movement feel and timing, which must be tuned on real hardware (D1), and it needs a timing assist for accessibility. It joins the other optional items not built yet (hidden island routes, visual secrets). | Optional per the world doc; a graybox time trial would be tuned twice. |

## Verified
See `Docs/PROJECT_STATUS.md` (M13). The full-campaign autoplay:
- **Deep Blue:** wakes the hunter with 5.3; pulses behind it, and it hears, turns, finds the player and sends them back unharmed; waits for it to calm; pulls the lure; walks (real movement) to the submersible unseen.
- **Dreamwalker:** walks toward the anchor in the present and is folded back by the sentinel; sees the sentinel absent in the past; crosses the anchor, the vault and the bell with no further alert.

## Not done here
- Tuning and readability (sizes, speeds, the lamp, the sentinel's look and sounds) need D1.
