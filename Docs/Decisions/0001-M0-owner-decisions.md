# 0001 — M0 owner decisions

- **Date:** 2026-11-30
- **Context:** The first-session inspection report (`Docs/PROJECT_STATUS.md`) asked for decisions D1–D5 and approval of the M0/M1 plan. The owner replied "go ahead" without choosing individual options. Claude Code applied the recommended defaults below. Any of them can be overridden; record an override as a new numbered decision.

| ID | Decision | Applied | Status |
|---|---|---|---|
| D1 | GPU / review machine | No answer. Only work verifiable headless (`-nullrhi`) proceeds. Character, camera, audio, maps, profiling and all visual work wait. | **OPEN — blocking for visual work** |
| D2 | Repository root | `D:\Dev\TheMeridian` (short path; Windows long paths are disabled on this machine) | Applied (default) |
| D3 | Title / code name | Code name and C++ module `Meridian`; display title "THE MERIDIAN: EIGHT WORLDS" (package default) | Applied (default) |
| D4 | Tool installs | Blender and Audacity (both free) via winget. REAPER is not purchased. Windows long paths are not changed. | Applied (default) |
| D5 | Source-control hosting | Local Git + Git LFS only; no remote | Applied (default) |

## Design-conflict proposals adopted with this approval
- **C2:** The root `CLAUDE.md` is the handoff copy plus one note saying design paths are relative to `ProjectBrief/`.
- **C3:** `Docs/` registers are canonical. They keep the CLAUDE.md column order and append `DownloadDate,Version,Cost` (assets), plus `EditHistory` and the audio QA-matrix fields (audio).
- **C4:** Save schema v2 replaces the v1 design sketch before any code writes saves (see `Docs/SAVE_SCHEMA.md`).
- **C9:** Stable ID for World 6's ability is `Ability.TrainCommand`.

## Still open (not needed for M0/M1)
C1 (final title), C5 (protagonist customization scope), C6 (dinosaur roster era-mixing), protagonist voice approach.
