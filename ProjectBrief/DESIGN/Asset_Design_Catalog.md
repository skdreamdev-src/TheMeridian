# Asset Design Catalog — Required Original and Sourced Content

This catalog is a design inventory, not proof that assets have been acquired. Every line must be tracked in `ASSETS/ASSET_REGISTER.csv` with source URL, exact license, author, version, cost, engine version tested, attribution text, modifications and approval status.

## Global hero assets

| Asset | Priority | Source strategy | Acceptance focus |
|---|---|---|---|
| Wayfinder body/outfit | Critical | Search free licensed base; custom Blender design if unsuitable | Distinct silhouette, deformation, materials, readable gear, modular accessories |
| Meridian portal arch | Critical | Original Blender build | Monumental silhouette, modular structure, portal ring, collision, emissive control |
| Meridian navigation instrument | Critical | Original Blender prop | Hand-held scale, readable controls, screen/glass, interaction animation |
| Meridian station interior kit | Critical | Free modular sci-fi/industrial assets where license and style pass; custom hero pieces | Cohesive scale, no obvious asset-pack mismatch, clear navigation |
| Last Train locomotive | High | Search train assets; custom Blender if no high-quality compatible model | Believable engineering, bogies/wheels/couplers/doors, modular carriage joints |
| Research equipment | High | Free science props or original Blender props | Functional plausibility, readable use, consistent world identity |
| Key NPCs | High | MetaHuman or free licensed rigs where appropriate | Original likeness, consistent costume language, performance-ready rig |

## Per-world environment kits and hero props

### 01 Echoes of the Forgotten
- Environment kit: jungle ground, stone blocks, terraces, columns, retaining walls, broken bridges, roots, vines, cliff faces, flooded archive modules.
- Hero props: memory-preserving monolith, carved tablets, archive mechanism, observatory lens, expedition marker.
- Materials: aged limestone, damp basalt, oxidized bronze, wet soil, moss, roots, water surface.
- Interactions: movable stone weight, rotating mechanism, archive seal, inspectable artifact, memory anchor.

### 02 Last Signal
- Environment kit: modular street canyon, tower facades, roof structures, service tunnel, transit platform, antenna garden, rooftop access.
- Hero props: signal relay, camera drone, security console, power junction, encrypted message capsule.
- Materials: wet asphalt, painted metal, glass curtain wall, rubberized cables, brushed alloy, emissive signage.
- Interactions: network node, hackable camera, door lock, drone route, data terminal.

### 03 The House That Remembers
- Environment kit: hall, drawing room, library, dining room, family wing, service corridor, basement utility, attic, stairwell modules.
- Hero props: family clock, framed photograph, hand-written plan, locked cabinet, room key, memory object.
- Materials: wood grain, aged varnish, cracked plaster, wallpaper, old glass, tarnished metal, damp stone.
- Interactions: inspect object, rotate clock, align picture, reveal hidden doorway, compare floor plan.

### 04 Wild Earth
- Environment kit: temperate forest, grassland, marsh, alpine ridge, riverbank, field station, wildlife crossing.
- Hero props: camera trap, field notebook, tracking marker, non-invasive rescue kit, water sampling case.
- Materials: bark, leaf litter, soil, wet rock, grass, ice, mud, weathered field-station metal.
- Interactions: place camera, collect sample, read tracks, repair crossing, set wildlife-safe route.

### 05 Project Deep Blue
- Environment kit: seafloor, reef edge, submerged ruin, trench wall, research dock, submersible interior, pressure lock.
- Hero props: submersible, sonar console, oxygen module, pressure door, research drone, ancient energy device.
- Materials: coral, sediment, mineral encrustation, painted hull, glass dome, brushed metal, bioluminescent organisms.
- Interactions: sonar ping, ballast control, pressure valve, tether, recoverable research sample.

### 06 The Last Train Home
- Environment kit: railway station, rail yard, snow pass, tunnel, service shed, signal tower, moving carriage interiors.
- Hero props: locomotive, passenger carriage, workshop carriage, field laboratory carriage, coupling, brake assembly, portable track repair kit.
- Materials: weathered steel, frost, soot, oil, painted wood, worn upholstery, condensation, glass.
- Interactions: route switch, power allocation, repair panel, passenger station, carriage upgrade.

### 07 Dreamwalker
- Environment kit: floating island modules, cloud platforms, inverted garden, mirrored city, cathedral, fractured observatory, dream sea.
- Hero props: gravity anchor, geometry prism, time lens, memory shard, dream gate, guardian sculpture.
- Materials: impossible stone, translucent mineral, cloud-like volumes, reflective surfaces, controlled emissive channels, stylized vegetation.
- Interactions: gravity mode, time pause, alignment beam, movable geometry, reset anchor.

### 08 Primeval: The Lost Kingdom
- Environment kit: fern floodplain, conifer highland, river delta, volcanic margin, cave corridor, nesting grounds, abandoned field station.
- Hero props: camera trap, fossil record, field scanner, sample container, research beacon, scale marker, damaged time instrument.
- Creatures: species-appropriate dinosaur rigs and animation sets; separate pterosaur designs from dinosaur classification in documentation.
- Materials: layered sediment, mud, wet foliage, bark, scales/feathers as supported by species research, fossil stone, volcanic ash.
- Interactions: inspect track, identify call, place camera, collect non-invasive sample, mark territory, choose safe observation position.

## Sourcing and replacement decision

1. Search Fab, Poly Haven, ambientCG, Sketchfab and other reputable libraries.
2. Confirm license, commercial use, attribution, modification rights, engine compatibility and whether source redistribution is allowed.
3. Inspect real mesh topology, UVs, texture set, scale, rig, animation, collision and LODs. A nice thumbnail is not acceptance evidence.
4. Compare the candidate against the art bible and performance budget.
5. If it fails, do not force it into the project. Create an original design reference and model it in Blender.
6. Record the decision, rejected asset and reason, approved replacement, and QA evidence.

## Unique-model standard

“Unique” applies especially to hero silhouettes, characters, named creatures, major machines and signature props. Reuse of common environment modules is permitted and expected, but level dressing, materials, layout and hero landmarks must avoid obvious copy-paste repetition. Never make a hero asset “unique” only by recoloring or scaling a generic model.
