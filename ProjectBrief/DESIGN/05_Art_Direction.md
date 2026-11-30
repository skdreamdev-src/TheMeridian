# Art Direction Bible

## North star

Grounded, cinematic realism with clear visual hierarchy. The world may be fantastical, but physical materials, scale, lighting motivation, animation weight and environmental storytelling should feel intentional. “Realistic” does not mean every surface is noisy or every asset is maximum polygon count.

## Model uniqueness rule

- Hero characters, named creatures, major vehicles and signature props require distinct silhouettes and authored visual identities.
- Reuse of modular architecture and common props is allowed, but visible repetition must be dressed and varied.
- Never create fake uniqueness by changing only tint, scale or material on a hero asset.
- Use reference boards and orthographic design sheets for all original hero assets.
- Original designs must avoid recognizable protected characters, franchise logos, proprietary costume silhouettes and copied game assets.

## Materials and surfaces

- Use physically based materials with plausible roughness and metallic response.
- Use real-world scale references for wear, edge damage, fabric thickness, wood grain, stone strata, skin/fur/feather direction and wetness.
- Texture variation should be authored and controlled, not random noise everywhere.
- Avoid glossy plastic skin, stretched UVs, hard shading seams, floaty props and visibly intersecting geometry.

## Lighting and atmosphere

- Use motivated key, fill and practical lights.
- Volumetrics and fog must support depth and mood without hiding gameplay information.
- Each world has a distinct time-of-day/weather palette, but values must remain readable for navigation and threats.
- Lumen/Nanite are tools, not quality guarantees; profile and selectively apply them.

## Animation and deformation

Characters and creatures require tested skeletons, skin weights, deformation, root-motion policy, locomotion transitions and interaction animations. Dinosaur movement must convey mass and species-specific gait. Avoid identical animations across unrelated species.

## Concept reference board

`VISUALS/Eight_Worlds_Concept_Board.png` and the eight crops in `VISUALS/Worlds/` are new high-level concept references. They are mood/biome composition guides only. The final game design must be more specific and may differ after prototyping.

## Visual review checklist

- silhouette readable at gameplay distance;
- scale feels consistent with player and environment;
- no accidental repeated hero assets;
- UVs, normals, topology and material response checked;
- collision appropriate for gameplay;
- lighting and color maintain readability;
- animation tested under gameplay camera;
- asset performs on target hardware;
- source/license recorded.
