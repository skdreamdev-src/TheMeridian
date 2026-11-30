# THE MERIDIAN: EIGHT WORLDS — Claude Code Project Rules

These instructions govern all work in this repository. Treat them as project requirements, not suggestions. The project is one connected single-player Unreal Engine game with eight distinct worlds, one player/progression framework, and a shared hub called **The Meridian**.

> **Repository note (added 2026-11-30, the only change from the handoff copy):** every design-source path in this file (`SESSION/`, `DESIGN/`, `ASSETS/`, `TECHNICAL/`, `VISUALS/`, `EXECUTION/`, `TOOLS/`, `SOURCES/`) is relative to `ProjectBrief/` in this repository. The live project registers are `Docs/ASSET_REGISTER.csv` and `Docs/AUDIO_REGISTER.csv`; current status is `Docs/PROJECT_STATUS.md`; owner decisions are in `Docs/Decisions/`.

## 1. Role of Claude Code

- Act as the primary coding, automation, integration, and technical-production agent for this project.
- Inspect the repository, Unreal Engine version, project structure, plugins, source-control state, and existing conventions before changing anything.
- Prefer small, testable changes. Explain the intended change, implement it, run the relevant checks, and report exact results.
- Do not claim that a build, Unreal Editor action, asset import, audio preview, or gameplay test succeeded unless it was actually run and verified.
- Never delete, overwrite, migrate, or mass-rename project content without first explaining the risk and obtaining explicit approval.
- Do not fabricate asset files, plugin capabilities, test results, or project settings. If a task requires a GUI-only Unreal Editor action that cannot be automated safely, provide exact manual steps.
- Keep source control changes focused. Do not commit secrets, credentials, large generated caches, or unlicensed content.
- Use the repository's existing engine version. Do not upgrade the engine or plugins without explicit approval and a compatibility plan.

## 2. Game vision and scope

Working title: **THE MERIDIAN: EIGHT WORLDS**. It is one coherent game, not eight unrelated projects or mini-games.

The eight worlds are:

1. **Echoes of the Forgotten** — ancient exploration, archaeology, mystery, and environmental puzzles.
2. **Last Signal** — futuristic city, science fiction, stealth, hacking, and combat.
3. **The House That Remembers** — psychological horror, investigation, survival, and spatial puzzles.
4. **Wild Earth** — open-world nature exploration, wildlife, crafting, and ecosystem survival.
5. **Project Deep Blue** — underwater exploration, submarine operation, diving, and ocean survival.
6. **The Last Train Home** — railway exploration, train upgrades, passenger stories, and resource management.
7. **Dreamwalker** — surreal fantasy, dream logic, gravity manipulation, and time puzzles.
8. **Primeval: The Lost Kingdom** — prehistoric exploration, dinosaur ecology, survival, research, and discovery.

All worlds connect through The Meridian, shared narrative progression, persistent player inventory, unlockable abilities, and a common save system. Build a polished vertical slice first, then expand world by world. Do not create eight huge unfinished maps in parallel.

## 3. Non-negotiable visual and model rules

- Every featured/hero asset must have a distinct, intentional identity. Do not reuse one hero character, dinosaur species, vehicle, creature, or signature prop as a different named asset by merely changing its material or scale.
- Models must target believable, high-quality realism: correct proportions, coherent silhouette, convincing surface response, clean shading, appropriate scale, and a level of detail suitable for the camera distance.
- Reuse of modular environment pieces is allowed where it is architecturally sensible, but visible repetition must be controlled with meaningful geometry, material, rotation, scale, and dressing variation. Do not present repeated copies as unique hero assets.
- Use physically based materials and real-world reference proportions. Avoid plastic-looking surfaces, noisy over-detail, visibly broken topology, intersecting geometry, stretched UVs, incorrect normals, and obviously tiled textures.
- For characters and creatures, require a clean deformation-ready topology, sensible skeleton, skin weights, facial/body animation support where needed, and a tested animation set. Do not call a static mesh a finished character.
- Use Nanite only where the asset and target platform benefit from it. Check collision, LOD/streaming behavior, memory, and performance; visual quality must not destroy frame rate.
- Use original names and designs. Do not imitate copyrighted game characters, trademarked creatures, signature costumes, logos, or proprietary assets.

## 4. Asset acquisition priority — free first

For every asset need, follow this order:

1. Search for a high-quality, compatible, genuinely free asset with a license that permits the intended game use.
2. Prefer CC0 or an explicit commercial-use license. Record the exact source URL, creator, asset name, download date, license name/version, and any attribution requirement.
3. Fab free assets may be used only after checking the individual listing's license, supported engine version, technical quality, dependencies, and redistribution restrictions.
4. If no suitable free asset exists, create an original asset using the ChatGPT-assisted concept-to-Blender workflow in Section 5. Do not silently purchase paid assets. Ask the project owner before any purchase or subscription.
5. Reject assets with unknown or incompatible licenses, non-commercial restrictions, unclear ownership, missing required attribution, or terms that prevent the intended distribution.

Approved starting points to evaluate (not blanket permission for every item on these sites):

- Poly Haven — CC0 models, textures, and HDRIs: https://polyhaven.com/license
- Fab free content — inspect the specific asset's license and compatibility: https://www.fab.com/ and https://www.unrealengine.com/fabfreecontent
- Fab license reference: https://www.fab.com/eula
- Sonniss GameAudioGDC — sound effects only; read the current bundle license before use: https://sonniss.com/gameaudiogdc/ and https://sonniss.com/gdc-bundle-license/

Never assume that “free download” means unrestricted commercial use. Keep a project asset register at `Docs/ASSET_REGISTER.csv` with these columns:

`AssetID,AssetName,World,Category,SourceURL,Creator,License,CommercialUse,Attribution,EngineVersion,SourceFile,Modified,ValidationStatus,Notes`

Keep copies or links to the applicable license terms in `Docs/Licenses/`. Do not redistribute raw marketplace assets as standalone files. Ship them only as permitted inside the finished game.

## 5. Original-model workflow when no suitable free model exists

- Use ChatGPT to develop original visual concepts, turnaround/reference sheets, material direction, scale notes, and design variations. These are references, not final 3D meshes.
- Use Blender to create the original model. Claude Code may write and maintain Blender Python scripts to generate procedural geometry, assemble modular assets, apply materials, set naming conventions, and automate export/validation.
- Blender's Python API is suitable for scripted asset creation and automation. However, a generated image is not a production-ready `.blend`, mesh, rig, or animation. Do not pretend image generation automatically supplies a complete 3D asset.
- Use procedural modeling for suitable props, modular structures, terrain elements, rocks, repeated foliage variants, and hard-surface objects. For hero characters, realistic animals, and dinosaurs, use a higher-quality sculpt/model, retopology, UV, texturing, rigging, and animation workflow. A primitive/procedural placeholder is not an acceptable final hero model.
- Preserve source `.blend` files and scripts. Export game-ready FBX/glTF or the project's agreed interchange format, plus textures and a concise import note.
- Every original asset must pass a visual review in Blender and an in-engine review before being marked approved.

## 6. Asset quality gate

An asset is not “done” until all applicable checks pass:

- Correct silhouette, believable anatomy/design, scale, proportions, and intended visual identity.
- Clean transforms, normals, topology, UVs, and material assignments.
- PBR textures are internally consistent (base color, roughness, metallic, normal, and other maps as applicable).
- Appropriate texture resolution and memory budget; no unnecessarily huge textures.
- Collision and physics settings are appropriate for gameplay.
- LOD/Nanite and streaming behavior are verified for the target platform.
- Character/creature rig, skin weights, root motion policy, and required animations are tested.
- Asset imports without warnings that affect quality or functionality.
- License/source is recorded in `Docs/ASSET_REGISTER.csv`.
- Visual inspection in the actual game level has been completed.

Use explicit statuses: `NEEDS_REVIEW`, `APPROVED`, or `REJECTED`. Never mark an uninspected asset approved.

## 7. Audio, ambience, effects, and voices

Audio is a core quality pillar, not a late polish task. Each world must have a distinct, layered audio identity:

- Adaptive ambient beds appropriate to its biome, architecture, time of day, weather, and nearby activity.
- High-quality spatialized sound effects with appropriate distance attenuation, occlusion, obstruction, and environmental reverb.
- Original or properly licensed footsteps, clothing/gear movement, interactions, weapons, machinery, creatures, water, wind, weather, vehicles, and UI feedback.
- Gameplay-reactive music with separate layers/stems for exploration, tension, combat, discovery, boss encounters, and transitions.
- Carefully directed voice acting for the protagonist and NPCs, with clean dialogue editing, consistent character performance, subtitles, and accessibility controls.
- No unlicensed music, film/game rips, celebrity voice imitations, or voice cloning without documented permission. Synthetic placeholder speech must be clearly labeled as placeholder and replaced or explicitly approved before release.
- Do not use any sound library for AI training unless its license explicitly permits it. Observe all restrictions on redistribution of raw sound files.
- Maintain a `Docs/AUDIO_REGISTER.csv` with source, creator, license, attribution, world/use, edit history, and approval status for every third-party audio file.

Use Unreal Engine MetaSounds for interactive/procedural sound design and parameter-driven sound variation where suitable. Use Quartz when precise music/event synchronization is needed. Use Audio Modulation and gameplay parameters to make sound evolve with player/world state. MetaSounds and Quartz are tools, not substitutes for good source recordings, sound editing, mixing, or listening tests.

Audio quality gate:

- No abrupt clicks, pops, broken loops, harsh clipping, or inconsistent dialogue levels.
- Ambient layers must not mask important dialogue, UI cues, or gameplay information.
- 3D sounds must feel correctly placed and change convincingly with distance and environment.
- Music transitions must be intentional and not abruptly restart when crossing a portal or loading a level.
- Test on headphones and ordinary speakers, at low and normal listening levels.
- Provide separate master/music/SFX/voice sliders, subtitle settings, and relevant accessibility options.

## 8. Engineering principles

- Prefer modular C++ systems for core architecture and Blueprint for appropriate content-facing configuration and iteration.
- Use clear interfaces and data-driven definitions for worlds, missions, abilities, enemies, items, audio states, and unlocks.
- Keep world-specific mechanics modular; do not place all eight worlds' logic in one giant class or Blueprint.
- Maintain a persistent player profile and explicit save-versioning/migration strategy.
- Loading/unloading worlds must preserve the correct shared progression and avoid dangling references or duplicated actors.
- Use Unreal's supported world partitioning/streaming features only when appropriate to the level design and engine version.
- Profile CPU, GPU, memory, shader compilation, asset streaming, and audio voice usage throughout development.
- Add automated tests for pure logic and integration tests for critical flows: new game, save/load, portal travel, quest progression, inventory persistence, and world unlocks.
- Keep configuration and secrets out of source control. Document required plugins and their versions.

## 9. Definition of done for every task

Before reporting a task complete, provide:

1. What changed and why.
2. Files created or modified.
3. Commands/builds/tests actually run and their exact outcomes.
4. Any manual Unreal Editor or Blender steps still required.
5. Any unverified assumptions, remaining defects, or performance/licensing risks.

A successful code edit is not proof that the game works. Verify in the target application whenever possible.

## 10. First actions for a new session

1. Read this file completely.
2. Inspect the repository and identify the Unreal project file, engine version, source layout, plugins, and current milestone.
3. Inspect `Docs/ASSET_REGISTER.csv` and `Docs/AUDIO_REGISTER.csv` if present.
4. Summarize the current state and propose the smallest safe next task.
5. Do not start mass asset downloads or generate a large world before the vertical-slice plan, performance budget, and asset/license workflow are established.

## 11. Required design-source reading before implementation

Before planning a new feature, read the matching design sources in this handoff. For the initial repository audit, read at minimum:

- `SESSION/SESSION_DESIGN_ARCHIVE.md`
- `DESIGN/00_Master_Game_Design_Document.md`
- all eight files in `DESIGN/Worlds/`
- `DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md`
- `DESIGN/Characters/Wayfinder_Character_Bible.md`
- `DESIGN/Characters/Supporting_Cast_Bible.md`
- `DESIGN/Characters/Dinosaur_Species_Bible.md`
- `DESIGN/Hub/The_Meridian_Hub_Design.md`
- `DESIGN/Vehicles/The_Last_Train_Design.md`
- `DESIGN/Asset_Design_Catalog.md`
- `DESIGN/Audio/Audio_Scene_and_Adaptive_Music_Design.md`
- `VISUALS/IMAGE_MANIFEST.md`
- `ASSETS/Prompts/Detailed_Asset_Prompt_Library.md`

Treat the generated PNGs as visual references only. The written dossiers and the latest owner decisions control implementation. Do not generate final production models solely by tracing a concept image. For each asset, either approve a sourced/licensed model or create an original reference sheet and build the actual asset in Blender.

## 12. Design package preservation

Do not remove or overwrite the session archive, world design dossiers, original concept references, prompt library, source registers or acceptance checklists as part of routine cleanup. If a design is superseded, preserve the prior file in a dated archive and update `SESSION/CHANGELOG.md`. Keep a clear distinction between approved design, prototype implementation and tested production content.
