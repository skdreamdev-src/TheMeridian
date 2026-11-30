# Character Design Bible — The Wayfinder

## Narrative role
The Wayfinder is the player's customizable protagonist and the only known person able to navigate the damaged Meridian routes. They are not a born monarch, chosen deity or superhuman. Their compatibility comes from carrying a damaged navigation instrument during the first portal event.

## Player-facing design goals
- Readable silhouette at gameplay distance and during low-light scenes.
- Practical explorer identity rather than a generic armored soldier.
- Believable layers: base clothing, weather protection, utility harness, gloves, boots and modular equipment.
- Accessories can change by world without changing the core recognizable silhouette.
- No copied costume shapes, franchise symbols, famous character likenesses or recognizable proprietary props.

## Visual direction
**Base outfit:** durable field jacket or technical overshirt, layered midsection, utility belt/harness, reinforced trousers, gloves and boots. The exact style is an original design decision to be resolved by concept iterations.

**Meridian instrument:** compact navigation device worn on wrist/forearm or clipped to the harness. It has a circular/segmented display, physical controls and a damaged central lens. The instrument is a narrative prop and a key UI bridge; its light must remain restrained during gameplay.

**World-specific accessories:**
- Echoes: archaeology field notebook, light waterproof outer layer, artifact gloves.
- Last Signal: insulated hood/neck layer, compact signal probe and non-lethal utility tools.
- House: quiet footwear, flashlight, small recording tool.
- Wild Earth: binoculars, camera trap kit and sample bag.
- Deep Blue: dive suit/helmet and tether equipment, with a consistent core body identity.
- Train: weather coat, repair gloves and carriage access tool.
- Dreamwalker: minimal surreal accents that do not obscure silhouette or controls.
- Primeval: field pack, camera/scanner, protective gaiters and research kit.

## Body, rig and animation requirements
- One shared core humanoid rig wherever practical.
- Modular clothing must preserve skinning and avoid clipping under crouch, climb, swim and vehicle entry.
- Minimum movement states: idle variants, walk, jog, sprint, stop, turn, crouch, jump, fall/land, climb where supported, swim, interact, inspect, carry, injured and vehicle transitions.
- Interaction animations should be short, interruptible where safe and consistent with camera framing.
- Facial rig/cinematic close-up scope is deferred until the first vertical slice is stable.

## Character design deliverables
1. Generated character concept sheet: front, back, side and three-quarter views.
2. Material callouts and wearable gear list.
3. Scale reference beside a 1.75 m neutral figure marker.
4. Blender blockout, sculpt/high-poly, retopology, UVs and PBR textures.
5. Rig, skin weights, deformation test poses and animation clips.
6. Unreal import test with LODs, collision, material instances and target-hardware validation.

## Voice and performance
The project owner must choose fully voiced, lightly voiced or silent protagonist before recording. Until then, dialogue must not depend on a specific spoken identity. If voiced, use original performers or properly licensed synthetic voices; do not imitate celebrities or clone voices without explicit rights. Provide subtitles and configurable dialogue volume.
