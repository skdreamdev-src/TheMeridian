# Original Blender Hero Model Briefs

These briefs define what to create if no suitable free, licensed model passes review. ChatGPT-generated images are design references. Blender must produce the actual `.blend`, mesh, UVs, materials, rig and exports.

## Shared delivery package per model

- `Source/AssetName.blend`
- `Source/AssetName_model.py` (if procedural work is used)
- `Reference/` concept and orthographic views
- `Textures/` PBR maps with documented resolution
- `Export/` game-ready FBX/glTF as approved
- `Docs/` scale, pivot, rig, animation, collision, performance and source/license note
- QA screenshot(s) in Blender and Unreal

## Hero briefs

### The Meridian portal arch
Distinct monumental architecture that reads at hub scale. Requirements: unique silhouette, modular structural pieces, readable portal aperture, interactive ring segments, collision walkways, emissive but controlled energy surfaces, LOD/streaming strategy.

### Wayfinder field suit
Functional exploration clothing, modular gear, recognizable silhouette, plausible seams/fasteners/material thickness, compatibility with body rig and world-specific accessories. Avoid copying known sci-fi suits.

### Last Train locomotive and carriages
Functional railway proportions; believable bogies, wheels, brakes, couplers, doors, steps, interior layout and repair access. Carriage modules need consistent attachment points and readable gameplay zones.

### Primeval hero predator
Use a documented species or explicitly original taxon. Require side/front/top reference, body mass distribution, leg/hip/shoulder anatomy, head/neck proportions, skin/feather surface strategy, mouth/teeth, eye placement and species-specific gait. Build a high-quality sculpt, retopology, UVs, texture bake, skeleton, skin weights and required animation set. Do not use a generic T-Rex-like model for several species.

### Primeval herd herbivore
Distinct body silhouette and defensive behavior; believable weight shift, feeding reach, group movement and turn radius. Separate proportions and animation from the predator model.

### Meridian keeper / key NPC
Original face, clothing and silhouette; facial rig if close-up dialogue is needed; performance-friendly LODs; emotion and idle animation set.

## Modeling acceptance

A model is not approved by polygon count or a generated concept image. It must pass deformation, material, collision, camera-distance, import and target-hardware review.
