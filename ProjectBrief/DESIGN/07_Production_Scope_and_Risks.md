# Production Scope, Milestones and Risks

## Production stance

This is a large game concept. A solo developer plus Claude Code can accelerate coding, data creation, scripting and repetitive setup, but cannot skip the human work of selecting assets, art direction, retopology/rigging, animation review, sound design, narrative editing, integration and playtesting. Keep the scope honest.

## Milestones

### M0 — Repository and feasibility
- inspect machine, OS, GPU, RAM, disk, Unreal installation and Blender installation;
- create version control and ignore rules;
- select engine branch and target hardware;
- lock coding conventions and folder layout;
- create asset registers and licensing evidence folder.

### M1 — Core prototype
- third-person player movement;
- interaction framework;
- simple inventory and quest framework;
- portal transition test map;
- save/load prototype;
- audio state transitions.

### M2 — Vertical slice: Echoes
- small hub portion;
- one world region;
- one original or verified free hero asset set;
- one Memory Vision interaction/puzzle;
- one threat encounter;
- one quest and return path;
- packaged build test and short capture.

### M3 — Shared foundation lock
- player, world travel, save, inventory, quest, ability, UI, audio and content data contracts documented and tested;
- performance budget measured;
- import/export standards locked.

### M4 — World chapters 2–4
Develop Last Signal, House and Wild Earth with focused scope and world-specific mechanics.

### M5 — World chapters 5–6
Develop underwater vehicle/pressure and railway mobile base/passenger systems.

### M6 — World chapters 7–8
Develop dream rules and dinosaur ecology/research; connect final story reveals.

### M7 — Final campaign pass
Mission pacing, ending choices, narrative coherence, localization, accessibility, optimization and credits.

### M8 — Release candidate
QA matrix, packaging, security/license audit, crash review, store assets and release checklists.

## Major risks

- **Scope explosion:** mitigate with a single vertical slice and milestone gates.
- **Asset inconsistency:** mitigate with art bible, scale sheets, material review and asset register.
- **License mistakes:** mitigate by requiring exact license capture for every downloaded file.
- **Dinosaur/character quality:** hero models need proper sculpting, retopology, rigging and animation; procedural primitives are not final.
- **AI coding errors:** require builds/tests and diff review; do not accept “looks correct” as verification.
- **Audio overload:** design bus hierarchy and mix target early.
- **Engine incompatibility:** use installed engine version, test plugin compatibility, do not upgrade automatically.
- **Performance:** profile on target hardware early; Nanite/Lumen are not substitutes for profiling.
- **Narrative sprawl:** maintain a world-state matrix and cross-world dependency map.

## Gate policy

Do not start a later milestone while a critical defect blocks the previous one. Scope may be reduced with explicit owner approval, but quality gates may not be silently waived.
