# Blender Original Asset Pipeline

## When to model

Search for a genuinely free, technically suitable and appropriately licensed asset first. If none meets the visual and technical bar, create an original model in Blender. Do not purchase anything without the project owner's explicit approval.

## Concept-to-model stages

1. **Brief:** define gameplay purpose, camera distance, dimensions, silhouette, material zones, interactions, animation needs and target platform.
2. **References:** gather real-world and generated ChatGPT concept references. Record which details are factual and which are artistic interpretation.
3. **Blockout:** build scale-correct primary volumes; validate silhouette from the gameplay camera.
4. **High/low model:** sculpt or model high detail; create deformation-ready or game-ready topology.
5. **UV and bake:** consistent texel density, non-overlapping UVs where appropriate, bake normals/AO and validate seams.
6. **Materials:** build PBR maps; keep roughness response physically plausible.
7. **Rig/animation:** for characters and creatures, create or adapt a correct skeleton, skin weights, motion set, root-motion policy and retargeting tests.
8. **Optimization:** create LODs or Nanite setup where supported and appropriate; build collision and test memory.
9. **Export:** preserve `.blend`, scripts, textures and an export note; use agreed FBX/glTF pipeline with consistent units and axes.
10. **Import and review:** import into a test map, verify materials/skeleton/collision, record warnings, inspect in game camera and profile.

## Realistic scale conventions

- Blender scene units: metric; agree project scale before modeling.
- Unreal uses centimeters by default; validate one known-size calibration prop during first import.
- Apply transforms where appropriate; keep object origins meaningful for pivots and animation.
- Use clear object/collection names and avoid hidden duplicate objects.

## Blender file organization

`Assets/Original/<World>/<AssetID>/Source/` for `.blend` and scripts; `Export/` for game-ready files; `Textures/` for texture maps; `Reference/` for image references; `Docs/` for notes and approvals.

## Hero asset rules

For dinosaurs and named characters, procedural primitives are blockouts only. Use sculpting, retopology, UVs, texture baking, rigging, skin weights, animation and visual review. Each named species/hero must have an intentional silhouette and distinct proportions/behavior.

## Approval gate

The artist/owner visually reviews the source in Blender and the imported result in Unreal. Claude can validate file properties and automate checks, but cannot certify beauty or anatomy without visual review.
