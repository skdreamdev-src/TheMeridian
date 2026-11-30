# Free-First Asset Source Guide

**Rule:** free is a search priority, not a substitute for quality or license review. For every downloaded asset, capture the exact item page and the license that applied on the download date. A site-wide license does not override a per-item license where applicable.

## Preferred sources to evaluate

| Source | Best use | License position / caution | URL |
|---|---|---|---|
| Poly Haven | PBR materials, HDRIs, some models | Site states all assets are CC0; keep source record anyway | https://polyhaven.com/license |
| ambientCG | PBR surfaces, some models/HDRIs | Site states downloadable assets are CC0 1.0 | https://docs.ambientcg.com/license/ |
| Fab free content | Unreal-ready environments, props, characters, Megascans | Free content may be permanent or limited-time; inspect each listing, license, engine compatibility and dependencies | https://www.unrealengine.com/fabfreecontent |
| Quaternius | Stylized/general 3D packs, prototyping and selected final assets if style fits | QAL v1.0 or CC0 depending on kit; commercial use is allowed under QAL but standalone asset redistribution is restricted. Check each kit's bundled license | https://quaternius.com/license.html |
| Sonniss GDC 2026 | Large professional SFX source library | Current bundle license grants commercial project use with restrictions; no standalone resale/redistribution and no AI/ML training. Read live license | https://gdc.sonniss.com/ and https://sonniss.com/gdc-bundle-license/ |
| Sketchfab | Specific scanned/artist models | Every model's license differs; filter by downloadable and allowed license; check attribution and modification rules | https://sketchfab.com/ |
| Blender | Original modeling, rigging, procedural tools | Blender software is free/open-source; assets made in Blender have their own rights and licenses | https://www.blender.org/ |

## Free asset intake workflow

1. Search for the exact required category and quality (not just a broad world keyword).
2. Confirm downloadable source files and supported format.
3. Open and read the asset-specific license.
4. Verify commercial game use, modification, attribution, redistribution inside a compiled game, and any restrictions.
5. Verify current Unreal version compatibility and material/rig dependencies.
6. Download to the correct source folder; preserve original archive and license file.
7. Run technical/visual checks and fill `ASSET_REGISTER.csv`.
8. Keep status `NEEDS_REVIEW` until the asset passes in Blender and Unreal.

## Important distinction

A free download does not automatically mean unrestricted commercial use. A CC license may require attribution or may disallow commercial use/derivatives. Fab free status can change over time. Do not assume a free asset can be repackaged as a standalone asset; it is normally used as part of the finished game under the applicable license.
