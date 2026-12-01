# 0009 — Project Deep Blue (chapter 5) defaults

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Design data:** `Docs/Design/W05_DeepBlue_Data.md`.

| # | Decision | Why |
|---|---|---|
| D1 | **Weighted-boot seabed diving in the graybox, not three-dimensional swimming.** Depth = water surface − player. | It keeps every survival rule (oxygen, pressure, recovery) testable headless today. Swimming physics and feel need the GPU machine and a controller. |
| D2 | **The submersible is a ride:** boarding moves the player between the canyon lip, the observatory and the dock. A free vehicle controller is deferred. | "Short submersible route" in the vertical slice; vehicle feel cannot be tuned without seeing it. |
| D3 | **Air: 120 s at the surface rate, faster deeper; warnings at 50/25/10 %; refills at the surface and at air stations; the suit is rated to 40 m with a 4 s grace before a forced ascent.** | "Oxygen is a clear, bounded resource with conservative warnings and safe refill points"; "pressure constraints are introduced before the first dangerous dive". |
| D4 | **Failure tethers the diver back to the dock with a full suit.** There is no game over and no lost progress. | "Failure states should allow rescue/recovery … rather than deleting major progress." |
| D5 | **Echo Pulse has 3 charges (one recharging every 6 s) and a 1 s cooldown.** It is a 35° cone of 3500 cm that needs line of sight, and its returns are typed and ranged. | "Cooldown and energy cost are visible"; "without revealing every object through walls"; "a discovery aid, not a perfect map". |
| D6 | **The underwater mix is an audio-state variant**, entered and left with the water. The theme continues in both. | "Low-pass environmental beds"; music never restarts. |
| D7 | **`DeepBlue_Station_Status` is {Silent, Restored}; 5.4 opens the Observation Ring and unlocks the Last Train (W06).** | Matrix: "submersible and research services improve"; chapters stay sequential (L1). |
