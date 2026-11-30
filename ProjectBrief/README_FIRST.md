# THE MERIDIAN: EIGHT WORLDS — Complete Claude Code Design Handoff

**Pack type:** Detailed game-design source, visual references, production briefs, asset/audio sourcing plan, technical architecture and Claude Code execution instructions.  
**Prepared:** 30 November 2026  
**Status:** Pre-production design handoff — not a finished Unreal project or game build.  
**Primary builder:** Claude Code, directed and reviewed by the project owner.  
**Initial target:** Windows PC; confirm the actual machine, GPU, memory, storage and installed Unreal/Blender versions before locking performance budgets.

## What this archive contains

### Session design history
- `SESSION/SESSION_DESIGN_ARCHIVE.md` — preserves the original seven game pitches, the decision to combine them into one game, the dinosaur addition, the final eight-world concept, and the owner's mandatory rules.
- `SESSION/CHANGELOG.md` — decisions made in this session.

### Generated visual references
- `VISUALS/Eight_Worlds_Concept_Board.png` — generated eight-world concept-art board.
- `VISUALS/Worlds/01_...png` through `08_...png` — individual crops for each world.
- `VISUALS/IMAGE_MANIFEST.md` — explains exactly what the images are and how Claude should use them.
- Important: the eight image crops come from one generated composite board. They are visual mood references, not final concept sheets, 3D models, textures, rigs or animations.

### Detailed game design
- `DESIGN/00_Master_Game_Design_Document.md` — overall game pitch and design pillars.
- `DESIGN/Worlds/` — eight individual world design dossiers covering premise, gameplay loop, regions, mechanics, missions, assets, art direction, audio, progression and acceptance checks.
- `DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md` — prologue, main missions, side content, chapter order and ending families.
- `DESIGN/01_Story_Bible.md` — universe, protagonist, antagonist, cast roles and themes.
- `DESIGN/Characters/` — Wayfinder, supporting cast and dinosaur species standards.
- `DESIGN/Hub/The_Meridian_Hub_Design.md` — hub layout, gates, interactions, progression and audio.
- `DESIGN/Vehicles/The_Last_Train_Design.md` — train, carriage modules, gameplay and audio.
- `DESIGN/Asset_Design_Catalog.md` — model and environment asset inventory for all worlds.
- `DESIGN/02_Core_Gameplay_Systems.md`, `03_Progression_and_Economy.md`, `04_UI_UX.md`, `05_Art_Direction.md`, `06_Audio_VFX_Bible.md`, `07_Production_Scope_and_Risks.md` — shared systems and quality rules.
- `DESIGN/Audio/Audio_Scene_and_Adaptive_Music_Design.md` — detailed sound layers and music-reactivity for the hub and all eight worlds.

### Assets, models and sound
- `ASSETS/FREE_ASSET_SOURCES.md` — free-first sources and license warnings.
- `ASSETS/ASSET_REGISTER.csv`, `ASSETS/AUDIO_REGISTER.csv` — registers to update as assets are acquired.
- `ASSETS/Blender_Hero_Model_Briefs.md` — initial hero-model requirements.
- `ASSETS/Prompts/Concept_Art_Prompt_Library.md` and `Detailed_Asset_Prompt_Library.md` — original design-reference prompts for environments, characters, vehicles, props and dinosaurs.
- `ASSETS/Audio_Design_Worklist.md` — audio asset inventory and mixing intent.
- `ASSETS/Optional_Dinosaur_Asset_Leads.md` — candidate marketplace leads to inspect; not blanket approval or proof of free availability.
- `ASSETS/Licenses/README.md` — license evidence process.

### Technical and implementation handoff
- `CLAUDE.md` — mandatory project instructions for Claude Code.
- `TECHNICAL/` — Unreal architecture, folder structure, system contracts, save schema, Blender pipeline, audio implementation, performance guidance and test plan.
- `TOOLS/blender_selected_mesh_qa.py` — non-destructive Blender scene QA helper; it is not a modeling generator.
- `EXECUTION/FIRST_SESSION_PROMPT.md` — initial Claude Code prompt.
- `EXECUTION/TASK_BACKLOG.md` — phased task backlog.
- `EXECUTION/DEFINITION_OF_DONE.md` — verification criteria.
- `SOURCES/REFERENCE_LINKS.md` — web/reference links to verify during acquisition.

## How to use this package
1. Extract the ZIP.
2. Copy the contents into a project repository or keep the folder as `/ProjectBrief`.
3. For a new Unreal project, create/open the project with the version already installed. UE 5.8 is a candidate baseline in this handoff; Claude Code must verify the installed version and must not upgrade an existing project automatically.
4. Place `CLAUDE.md` at the root of the actual Unreal project repository.
5. Open Claude Code in that repository.
6. Paste `EXECUTION/FIRST_SESSION_PROMPT.md`.
7. Ask Claude to inventory hardware/software, inspect the repo, read the full design package, identify missing tools and propose the first vertical slice.
8. Build and verify the first playable slice before expanding all eight worlds.

## Owner's non-negotiable rules
1. Hero/featured models must be unique, realistic and highly polished.
2. Use excellent free assets where licensing and technical quality permit.
3. If no suitable free model exists, generate an original design reference and create the actual model in Blender. Concept art is not a 3D mesh.
4. Claude Code is the primary end-to-end coding and automation agent. No separate design team is assumed. The owner still approves purchases, legal terms and major irreversible decisions.
5. Background audio, ambience, voices, creatures, music and sound transitions must be exceptional and professionally mixed.
6. Nothing is “complete” until it has been built/imported and tested with evidence.

## What this ZIP does not contain
- No `.uproject` or compiled Unreal game.
- No installed Unreal Engine or Blender application.
- No downloaded Fab/Sketchfab/marketplace packages.
- No production `.blend` hero meshes, final retopology, UVs, textures, rigged characters or creature animations.
- No raw music/SFX library, recorded voice performances or licensed external recordings.
- No claim that marketplace listings are free or commercially usable without checking the individual terms.

These are deliberately not bundled. Marketplace and sound libraries may prohibit redistribution. Claude Code must acquire them through approved sources and record license evidence, or create original models/audio as directed.

## Source of truth order
1. New explicit owner decisions.
2. Root `CLAUDE.md`.
3. `SESSION/SESSION_DESIGN_ARCHIVE.md` and `DESIGN/00_Master_Game_Design_Document.md`.
4. Individual world, campaign, character, hub, vehicle, audio and asset design files.
5. Technical architecture and test plans.
6. Visual references and marketplace descriptions.

When documents conflict, do not silently guess. Report the conflict and request the owner's decision.
