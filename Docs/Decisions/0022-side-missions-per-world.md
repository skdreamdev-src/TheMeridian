# 0022 — One more side mission in every world, from each world's optional-content list

- **Date:** 2026-12-02
- **Made by:** Claude Code under decision 0002 (the owner, 2026-12-02: "implement the functions as much as you can to this project").
- **Owner override:** any part can be overridden.
- **Why:** each world doc in `ProjectBrief/DESIGN/Worlds/` ends with an "Optional content" list. Every world had one or two of those built; most entries were still missing. Each new mission takes one more entry from its world's list. It uses the systems the world already has, so it adds play without adding risk. Each one also tells a small piece of the story, and the Field Book (decision 0021) gives each its summary and a clue in words.

| World | Mission (`Quest.*`) | From the world's list | What the player does | Teaches or tests |
|---|---|---|---|---|
| W01 Echoes | **Artifact Provenance** | "artifact provenance" | A carved tablet sits out of place on the terrace. Memory Vision on it shows a researcher carrying it up as the water rose. The archive's empty plinth refuses it until that past is known; then the tablet goes home. | Memory Vision on an object rather than a place; read the past before acting. |
| W02 Last Signal | **Hidden Broadcast** | "hidden broadcast recordings", "code caches" | An old junction in the service yard still carries a loop, locked behind a code. The code is in a cache on the market roof; the cache means nothing until the junction is found. | Following a lead across the district; refusals that say why. |
| W03 The House | **Object Histories** | "object histories", "optional room memories" | A coat stand, a reading lamp and a sideboard, each in a different room, remember the same evening: a journey packed for and never taken. | Reading rooms through their objects, away from the pursuit's wing. |
| W04 Wild Earth | **Nest Survey** | "nesting-distance surveys" | Count two plover nests from the survey stakes. Walking up to a nest flushes the bird, and the message says so. The station board files the survey only with both counts. | Distance as respect: the same lesson as Field Ecology, without a creature encounter. |
| W05 Deep Blue | **Specimen Log** | "specimen observation" | Log a coral fan and a tube-worm colony on the reef, both leaning toward the drowned city against the current, and file them at a slate beside the air bell. | A short, safe dive with air close by; it foreshadows the signal below. |
| W06 The Last Train | **The Driver's Logbook** | "passenger personal stories" | Once the survivors are aboard, Ilya asks for a father's logbook left in the yard office. Bringing it back, Ilya reads the underlined line: "Do not trust the points at the interchange." | A passenger's story that points at the next mission (6.3). |
| W07 Dreamwalker | **The Cartographer's Sketches** | "visual secrets", "hidden island routes" | Three sketches of one gate, on three islands, drawn from below, from above and from inside itself: "all three are true". | Looking around in a world of altered perspective; it echoes the Convergence theme. |
| W08 Primeval | **Fossil Map** | "fossil mapping" | Map three outcrops across the floodplain (each placed outside the herds' comfort distance) and compare them: one ash layer, laid down in a single day. | Field work in the basin without disturbing the animals; it supports the "first fracture" evidence. |

Rules kept:
- Each mission is optional and can start as soon as its place can be reached (Ilya only once the survivors are aboard). It never blocks the main path, and it records one clue with its own words.
- Each refusal says what is missing ("The playback wants a code.", "The map needs all three outcrops.").
- Nothing new is stored in the save: quests, objectives and evidence use the existing schema (v4).

## Verified
See `Docs/PROJECT_STATUS.md` (M22).

## Not done here
- The remaining optional entries: W01 expedition caches and the restoration puzzle, W02 drone salvage, W03 the family clock mechanism and alternate safe routes, W04 habitat restoration, W05 sonar mapping and submersible repair, W06 maintenance challenges, W08 safe predator-territory observation beyond the guardian.
- How these places look, and whether the stories land (D1, owner).
