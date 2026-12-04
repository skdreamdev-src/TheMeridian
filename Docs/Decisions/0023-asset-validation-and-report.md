# 0023 — Automated asset validation and the asset report

- **Date:** 2026-12-03
- **Made by:** Claude Code under decision 0002 (the owner, 2026-12-03: "complete this project end to end").
- **Owner override:** any part can be overridden.
- **Why:** the brief's backlog lists "Add automated asset validation/reporting" (P2). Until now, the licence registers were checked in Python (`validate_registers.py`) and the Blender props wrote their own QA reports, but nothing checked the engine's content itself: names, texture settings, broken references, or an imported asset missing its licence row.

| # | Decision | Why |
|---|---|---|
| V1 | **One audit, two uses.** `MeridianAssetAudit` (editor-only, in the game module) scans every asset under `/Game`:<br>• **Test:** the automation test `Meridian.Content.AssetAudit` fails on any finding, so every `BuildAndTest.ps1` run checks the content.<br>• **Report:** the commandlet `-run=MeridianAssetReport` writes `Docs/Reports/ASSET_REPORT.md`, and exits 1 on any finding. | Validation that only runs by hand stops running. The report keeps the figures reviewable in the repository. |
| V2 | **Rules:**<br>• **Names:** the class prefixes of `01_UE_Project_Structure.md` (`L_`, `SM_`, `SK_`, `M_`, `MI_`, `T_`, `BP_`/`BPC_`, `DA_`, `NS_`, `NE_`, `SC_`, `SW_`, `MS_`).<br>• **Texture purpose:** the suffix agrees with the settings: `_BC` is sRGB colour, `_N` uses normal-map compression, `_R`/`_M`/`_AO` are linear data.<br>• **References:** every `/Game` package an asset depends on exists.<br>• **Licences:** every sound has a row in `AUDIO_REGISTER.csv` (by content path); every mesh and texture is imported from `MeshManifest.json` under an ID that has a row in `ASSET_REGISTER.csv`; every material is built for, or imported with, a registered mesh.<br>• **Collision:** every static mesh has some. | These are the brief's rules (naming, licence evidence, "asset references resolve" in the Definition of Done), turned into checks. |
| V3 | **Notes, not errors:** an asset that no other asset and no project setting refers to is listed as a note. The UI and gate sounds are named in `DefaultGame.ini`, which counts as a use. | An unused asset may be on its way in. A note asks for a look without blocking a build. |
| V4 | **The first run found a real gap:** the Last Signal detection sting (`SW_Detected`) was generated and registered but never played. Every Last Signal security device now plays it when it alerts, and the autoplay's detection step checks for it. | The kind of thing the audit is for. |
| V5 | **Figures in the report:** triangles, size and collision shapes for each mesh; resolution, colour space and compression for each texture; length, channels and looping for each sound; the class of each data asset. | Reviewable without opening the editor. The visual review itself is still D1 and the owner's (`03_Blender_Asset_Pipeline.md`: "Claude can validate file properties and automate checks, but cannot certify beauty"). |

## Verified
See `Docs/PROJECT_STATUS.md` (M23).
