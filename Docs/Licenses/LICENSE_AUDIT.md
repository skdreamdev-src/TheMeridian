# Licence audit

- **Date:** 2026-12-01
- **Backlog item:** P4 "License audit and credits" (decision 0020)
- **Covers:** everything that ships in the packaged game, plus what sits in this repository.
- **Not legal advice.** The owner re-checks every term before a commercial release.

## What ships, and under what terms

| Content | Source | Terms | Evidence / where credited |
|---|---|---|---|
| Unreal Engine 5.8.3 runtime and the engine content the game uses (basic shapes, default materials, the Roboto font) | Epic Games, installed with the Epic Games Launcher | Unreal Engine EULA. The in-game credits carry the engine copyright and trademark notices. Royalties and other release obligations under the EULA are the owner's to review before release | Main menu → Credits; `MeridianCredits::Lines()` |
| Roboto typeface | Google, distributed with the engine | Apache License 2.0 | Credits |
| Engine plugins | Engine-bundled only: `ModelingToolsEditorMode` (editor only, not in the game); `AndroidFileServer` disabled. No third-party or Fab plugins | Unreal Engine EULA | `Meridian.uproject` |
| All code (C++ modules `Meridian`, `MeridianEditor`), maps and data assets | Written in this repository | Project-owned | Git history |
| 46 sounds (`GEN-AUD-*`) | Synthesised by `Tools/Audio/generate_placeholder_audio.py`: oscillators and seeded noise, no samples | Project-original (decision 0004) | `Docs/AUDIO_REGISTER.csv`; Credits |
| `ORIG-PROP-0001` calibration cube, `ORIG-PROP-0002` Meridian gate ring | Modelled by `Tools/Blender/make_original_props.py` in Blender 5.3 | Project-original. Blender is GPL software; what it outputs is not covered by the GPL | `Docs/ASSET_REGISTER.csv`; Credits |
| `PH-MODEL-0001` "Ceramic Vase 04" by James Ray Cock | Poly Haven, downloaded 2026-12-01 | CC0 1.0 (public domain): commercial use, modification and redistribution allowed; attribution not required (credited anyway). The prop review map uses it; it is not cooked into the game yet | `Docs/Licenses/PH-MODEL-0001_PolyHaven_ceramic_vase_04/` (page excerpt, API records, MD5 checks); Credits |

## Tools used to make content (not shipped)
- **Blender 5.3** (GPL).
- **Python 3.12 with NumPy** (PSF and BSD licences), for the audio generator.
- **Audacity 4.0.2** (GPL): installed, not used for any shipped file.

## Not present
- No paid assets.
- No Fab or Marketplace items.
- No downloaded sounds or music.
- No fonts beyond the engine default.
- No content with an unknown licence.

The register's remaining leads (`LEAD-POLYHAVEN-01`, `LEAD-AMBIENTCG-01`, `LEAD-FAB-FREE-01`) are `NOT_DOWNLOADED`.

## Public repository
The repository is public (decision 0003).

| Content | Redistribution |
|---|---|
| The CC0 asset | Allowed: "You can redistribute them". |
| Project-original files | The owner's to publish. |
| `ProjectBrief/` | The owner's own handoff. |
| Engine binaries and engine source | Not in the repository. |

## Checks
| Check | Result |
|---|---|
| `python -I Tools/Validation/validate_registers.py` | 0 errors, 0 warnings (licence evidence, project-original provenance, no cost without owner approval) |
| `Meridian.Content.CreditsCoverThirdParty` | Every downloaded third-party asset in `Docs/ASSET_REGISTER.csv` is credited, with its licence, and the engine notices are present |

## Before a commercial release (owner)
- Read the current Unreal Engine EULA for release obligations (revenue reporting and royalties, notices).
- Re-check the licence of every item added after this audit.
- Final credits: names, roles and any voice or music contributors.
