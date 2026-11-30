# Session Design Archive — all game concepts established in this conversation

**Project:** THE MERIDIAN: EIGHT WORLDS  
**Document purpose:** Preserve the creative decisions and concepts developed in the ChatGPT session so Claude Code has the complete design history, not just a short project summary.  
**Status:** Pre-production design source. The project owner has the final authority on changes.

## 1. How the concept evolved

The first discussion proposed seven distinct Unreal Engine 3D game concepts. The project owner then clarified that they wanted all types combined into one total game, not seven separate games. The design was consolidated into one connected campaign with one protagonist, one hub, one persistent progression system and different world-specific gameplay. A dinosaur chapter was subsequently added, bringing the project to eight worlds.

The earliest proposed umbrella name was **SEVEN: The Worlds Beyond**. After the dinosaur addition, the working project name became **THE MERIDIAN: EIGHT WORLDS**. Use the latter name in project files unless the owner explicitly changes it.

## 2. Original concept pitches preserved

### Concept A — Echoes of the Forgotten World
An ancient civilization has vanished. The player explores reclaimed cities, temples, underground settlements and archives. Objects and locations preserve fragments of past events. The initial signature idea was that touching or examining an object could reveal a short memory. In the unified game this became **Memory Vision**, a bounded investigative ability that reveals timed ghost states and lets the player infer what happened rather than automatically showing puzzle answers.

### Concept B — Last Signal: 2049
A futuristic city sends radio transmissions from districts believed to have disappeared decades earlier. The player investigates, hacks systems and evades or confronts machine security. In the unified game this became **Last Signal**, with **Signal Hijack** as a limited network manipulation system. The radio/signal motif remains a narrative device and audio identity.

### Concept C — The House That Remembers
An inherited mansion changes its internal layout and contains rooms tied to forgotten events. The first pitch suggested that the house learns the player's behavior; the production version should use authored, readable room-state changes rather than opaque, arbitrary rearrangement. The signature ability is **Spatial Echo**, which exposes hidden room adjacency and prior states.

### Concept D — Wild Earth: The Last Sanctuary
A wilderness world reclaimed by nature. The player rescues wildlife, studies ecosystems, builds field shelters and observes animal behavior. The unified version emphasizes ecological observation and protection rather than treating wildlife as loot. Its signature system is **Field Ecology**.

### Concept E — Project: Deep Blue
An underwater world containing a sunken civilization. The player uses a submersible, dives, manages oxygen and pressure, studies unfamiliar creatures and finds ancient technology. Its signature mechanic is **Echo Pulse**, a sonar-like reveal that must communicate uncertain distance and direction without turning the ocean into a simple radar screen.

### Concept F — The Last Train Home
A moving train carries survivors across a devastated landscape. The player maintains the train, manages supplies and passenger needs, explores stations and makes community decisions. In the unified game the train is a mobile field base and a major chapter, but it does not replace The Meridian as the inter-world hub.

### Concept G — Dreamwalker
A dream dimension allows controlled manipulation of gravity, time and geometry. Puzzles teach physical rules before combining them. Its signature system is **Dream Rules**, a constrained set of readable world-rule changes rather than unrestricted reality editing.

### Concept H — Primeval: The Lost Kingdom (added later)
A prehistoric basin contains a functioning dinosaur ecosystem, research ruins and evidence tied to the first Anchor fracture. Its signature system is **Field Study**, which infers species, direction, group size, stress and territory from signs, calls, nests and sightings. Dinosaur animals must have species-specific anatomy and behavior. Taming is optional and limited; it is not the default fantasy.

## 3. Combined master concept

**THE MERIDIAN: EIGHT WORLDS** is a third-person cinematic action-adventure campaign that combines:

1. Ancient mystery and exploration — Echoes of the Forgotten.
2. Science-fiction stealth, hacking and action — Last Signal.
3. Psychological horror and investigation — The House That Remembers.
4. Nature exploration and ecological survival — Wild Earth.
5. Underwater exploration and survival — Project Deep Blue.
6. Railway survival, management and character stories — The Last Train Home.
7. Surreal fantasy and puzzle adventure — Dreamwalker.
8. Dinosaur survival, research and prehistoric exploration — Primeval: The Lost Kingdom.

These are not eight unrelated minigames. Shared systems, story clues, equipment, abilities and world-state changes must connect them.

## 4. Universe premise

The Meridian is an interstitial station built to chart safe paths among eight realities. A failed effort called the **Convergence Attempt** tried to make those paths permanent. It damaged the Anchors that preserve each world's local rules and continuity. This spreading failure is called **The Erasure** because locations, memories and causal links are vanishing or being overwritten.

The player is the **Wayfinder**, an explorer whose damaged navigation instrument makes temporary travel possible. The antagonist concept is **The Cartographer**, a former architect of the Convergence Attempt who sought to prevent separation and loss by normalizing all worlds into one controlled system. Their motivation began as preservation but became destructive control.

## 5. The Meridian and the train are different systems

- **The Meridian** is the persistent central hub. It provides eight world gates, mission planning, research, upgrades, character meetings, archives and long-term progression.
- **The Last Train** is a mobile field base acquired in the railway chapter. It transports people and equipment within connected regions and later supports expeditions to other worlds, but it is not the main portal network.

## 6. Shared signature systems

| World | System | Intended player promise |
|---|---|---|
| Echoes | Memory Vision | Read the past of a place and solve causal puzzles |
| Last Signal | Signal Hijack | Manipulate a limited set of machines and network nodes |
| House | Spatial Echo | Reveal hidden room relationships and former room states |
| Wild Earth | Field Ecology | Read and support a living ecosystem |
| Deep Blue | Echo Pulse | Interpret underwater space through sound and return signals |
| Train | Train Command | Keep a moving community and workshop operational |
| Dreamwalker | Dream Rules | Change limited physical rules to solve traversal puzzles |
| Primeval | Field Study | Understand prehistoric creatures through evidence and observation |

## 7. Mandatory owner rules captured from the session

1. **Models:** All featured models must be unique, highly polished and realistic. Avoid generic placeholder-looking final assets. Hero characters, named creatures, major vehicles and signature props need original silhouettes and authored visual identities.
2. **Free assets first:** Search for excellent free assets with suitable commercial rights before commissioning or creating a replacement. Check the exact listing license, attribution, engine compatibility and redistribution limits for every acquired asset. Never assume that “free download” means unrestricted commercial use.
3. **Original replacement models:** If no free model passes quality and license review, create an original design reference using ChatGPT image generation and make the actual model in Blender (or an explicitly approved 3D tool). The concept image is not the finished mesh. Deliver the `.blend`, mesh, UVs, textures, rig, animations where needed, exports and QA evidence.
4. **Claude Code:** Claude Code is the primary end-to-end coding and project automation agent. It should read `CLAUDE.md`, inspect the installed Unreal/Blender environment, plan tasks, implement, run tests and report evidence. The owner is not hiring a separate design team. Human approval is still required for purchases, licenses, destructive changes and major creative direction.
5. **Audio:** Background and environmental audio must be exceptional: coherent world ambience, spatial placement, dynamic transitions, cinematic music, creature/vehicle sounds, clean voice acting, subtitle support and careful mixing. Do not rely on random stock clips as a final soundscape.
6. **Quality verification:** “Perfect” is the aspiration, not a test result. Every model, sound, system and world must pass documented review on the target hardware before it is called complete.

## 8. Visual design files included in this archive

- `VISUALS/Eight_Worlds_Concept_Board.png` — the generated 2×4 composite concept-art sheet showing the eight world identities.
- `VISUALS/Worlds/01_Echoes_of_the_Forgotten.png` through `08_Primeval_The_Lost_Kingdom.png` — individual panel crops from that composite for quick per-world reference.
- `ASSETS/Prompts/Concept_Art_Prompt_Library.md` — the original environment prompt concepts, character turnaround template, dinosaur turnaround template and prop prompt template.
- `ASSETS/Prompts/Detailed_Asset_Prompt_Library.md` — expanded prompts for all major original designs.

The eight crops are slices of one generated concept board, not eight separately generated illustrations. They are high-level mood/composition references, not final production concept sheets, 3D models or licensed assets. The earlier image previews embedded in chat were not available as original file attachments and are not represented as downloadable source files here.

## 9. Design authority and conflict resolution

Order of authority:
1. New explicit decisions from the project owner.
2. Root `CLAUDE.md` mandatory engineering and production rules.
3. This session archive and `DESIGN/00_Master_Game_Design_Document.md`.
4. Individual world, character, hub, vehicle, audio and campaign design files.
5. Technical implementation documents.
6. Reference images and asset marketplace descriptions.

If a later request conflicts with an earlier design, preserve the newest explicit user decision and record the change in `SESSION/CHANGELOG.md`. If two current requirements cannot both be satisfied, Claude Code must stop and report the conflict rather than silently inventing a compromise.
