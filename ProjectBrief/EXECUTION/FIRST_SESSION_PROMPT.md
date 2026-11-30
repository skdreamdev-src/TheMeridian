# Claude Code — First Session Prompt

Read `CLAUDE.md` and every file in `README_FIRST.md` referenced as mandatory before changing the project.

You are the primary technical implementation agent for **THE MERIDIAN: EIGHT WORLDS**. The project is one connected single-player Unreal Engine game with eight chapters, a shared hub called The Meridian, and a mobile field train in World 6.

## First-session objectives — inspection only

1. Inspect the repository, `.uproject`, source layout, engine version, plugins, Git state and existing documentation.
2. Inspect the machine's OS, CPU, GPU, RAM, free disk space, installed Unreal versions, Visual Studio/build tools (if Windows), Blender version and available audio tools. Do not expose private paths or machine identifiers unnecessarily.
3. Identify which assets are already present and whether their source/license evidence exists.
4. Compare the current project with `TECHNICAL/00_Architecture.md` and `TECHNICAL/01_UE_Project_Structure.md`.
5. Report blockers, unknowns, compatibility risks and the smallest safe next step.
6. Create a written implementation plan in `Docs/PROJECT_STATUS.md` only after inspection. Do not generate large maps, download assets, buy assets, delete files or upgrade engine/plugins in this session.

## Required report format

- Existing project and engine state
- Machine/toolchain capability summary
- Current source-control state
- Current assets and license evidence status
- Architecture gaps
- Risks and unknowns
- Proposed milestone 1 tasks in dependency order
- Exact tests/commands that could be run, or why not

Stop after the report and ask the owner to approve the milestone 1 implementation plan.
