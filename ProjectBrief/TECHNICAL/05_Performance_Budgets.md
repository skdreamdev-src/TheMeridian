# Performance and Content Budgets

## Budget policy

The final target PC has not yet been specified. Do not lock GPU/CPU/RAM numbers until the owner shares the machine and target audience. The first task is to benchmark the actual development machine and agree a minimum-spec target.

## Required measurements per milestone

- frame time average and worst-case spikes;
- CPU/GPU frame time;
- working set and peak memory;
- texture/mesh streaming misses;
- shader compile duration and shader count;
- actor count and animation cost;
- Niagara/translucency cost;
- audio voice count and CPU cost;
- load/travel time;
- save/load time;
- packaged build size.

## Content controls

- Use Nanite only on assets that benefit and on target platforms that support it.
- Use LODs or lower-detail variants for skeletal meshes and distant creatures as needed.
- Keep collision geometry simpler than render geometry.
- Limit simultaneous high-cost translucent effects.
- Use HLODs/World Partition only when appropriate to the world layout and installed engine version.
- Avoid unnecessarily unique 4K textures for tiny props; set texel density by camera distance.
- Cap AI perception updates and animation work at distance.
- Use audio concurrency and distance-based ambience culling.

## Provisional target

The design target is a stable 60 FPS experience on an agreed mid-range PC profile at an agreed 1080p-quality configuration, with lower settings/upscaling available. This is a goal to measure, not a verified capability or guarantee. Set a fallback target only after profiling the vertical slice.
