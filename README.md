# THE MERIDIAN: EIGHT WORLDS

Single-player Unreal Engine 5.8 action-adventure: eight worlds connected through The Meridian hub.
Internal code name / C++ module: `Meridian`.

**Status (2026-12-01):** the whole campaign is playable as a graybox and verified headless: the prologue, all eight chapters with their outcome choices, encounters, swimming, vehicles, real gravity, chases and the full species roster, the Convergence finale, the front end with three save slots, and the accessibility options. That means 71/71 automated tests, a 370-step full-campaign autoplay (also run rendered, see below), a packaged Windows build and a Shipping release candidate. Nobody has looked at it on a GPU or listened to it yet. Placeholder geometry and generated placeholder sounds stand in for most art and audio; the first original Blender props and the first CC0 asset are in (see `Docs/Licenses/LICENSE_AUDIT.md`). See `Docs/PROJECT_STATUS.md` for the evidence and what remains.

## See it running

Rendered by the full-campaign autoplay on the packaged Windows build: graybox levels, integrated graphics, a few frames per second. Gallery, every clip and the screenshots: **[Docs/Evidence/README.md](Docs/Evidence/README.md)**.

| Real gravity: walking the ceiling | The Last Train on the icy curve | The guardian chase |
|---|---|---|
| ![Real gravity](Docs/Evidence/previews/04_real_gravity.gif) | ![Train](Docs/Evidence/previews/03_train.gif) | ![Chase](Docs/Evidence/previews/06_guardian_chase.gif) |

| The Field Book: journal | The Field Book: map | A side mission: the tablet's past (Memory Vision) |
|---|---|---|
| ![Journal](Docs/Evidence/stills/011_field_book_the_tab_view_key_opens_the_journal.jpg) | ![Map](Docs/Evidence/stills/012_field_book_map_north_up_sketch_nearby_landmark.jpg) | ![Artifact Provenance](Docs/Evidence/stills/049_memory_vision_on_the_tablet_carried_up_out_of_t.jpg) |

| Path | Purpose |
|---|---|
| `CLAUDE.md` | Mandatory project rules for Claude Code (handoff copy plus one path note). |
| `ProjectBrief/` | The complete design handoff package (v2.0). Do not edit routine-wise; see CLAUDE.md §12. |
| `Docs/PROJECT_STATUS.md` | Current milestone, build/test evidence, risks, next task. |
| `Docs/Decisions/` | Owner decisions, numbered. |
| `Docs/ASSET_REGISTER.csv`, `Docs/AUDIO_REGISTER.csv`, `Docs/Licenses/` | License evidence for every third-party asset. |
| `Docs/SAVE_SCHEMA.md` | Save format (schema v2), migration rules, stable ID namespaces. |
| `Docs/CONTENT_VALIDATION.md` | Cross-asset content rules (errors vs warnings) and how they are tested. |
| `Docs/Design/` | Implementation-level design data (Echoes slice; Last Signal, House, Wild Earth, Deep Blue, Last Train, Dreamwalker and Primeval chapters; the Convergence finale; cross-world dependency map). |
| `Source/Meridian/` | C++ game module. Tests are in `Private/Tests/`. |
| `Config/` | Engine/game config. |
| `Content/` | Unreal content (Git LFS). |
| `SourceArt/` | Source files that Unreal assets are imported from (Git LFS), e.g. `SourceArt/Audio/Generated/` (placeholder sounds, decision 0004). |
| `Tools/` | Blender, validation and build scripts. |
| `_Incoming/` | Git-ignored staging for raw downloads awaiting license review. |

## Build and test (Windows, UE 5.8.3 launcher install)

One command (build + every `Meridian.*` test headless; exit code 0 = all passed):

```bat
powershell -ExecutionPolicy Bypass -File Tools\Build\BuildAndTest.ps1
python -I Tools\Validation\validate_registers.py
```

Regenerate the placeholder sounds, the slice data assets and the graybox maps from code, then play the whole vertical slice headless (exit code 0 = every step passed):

```bat
python -I Tools\Audio\generate_placeholder_audio.py
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Dev\TheMeridian\Meridian.uproject" -run=MeridianBuildContent -unattended -nullrhi
powershell -ExecutionPolicy Bypass -File Tools\Build\RunAutoplay.ps1
```

- The content build imports changed sounds, saves only the data assets the spec changed, and rebuilds every graybox map (the menu, the hub and the eight worlds). Add `-NoMaps` when the map code is unchanged, or `git checkout` the maps that did not change, so unchanged map files are not rewritten.
- Asset validation runs with the tests (`Meridian.Content.AssetAudit`: names, texture settings, broken references, licence rows, collision). `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianAssetReport -unattended -nullrhi` writes the full report to [Docs/Reports/ASSET_REPORT.md](Docs/Reports/ASSET_REPORT.md).
- The autoplay mixes audio on the engine's silent non-realtime renderer (`-DeterministicAudio`), so nothing plays aloud. Add `-NoSound` to run without an audio device.

Play it yourself (needs a GPU): run `UnrealEditor.exe Meridian.uproject -game` (starts at the main menu: Continue / New Game / Load Game / Settings / Quit; three save slots, and Load Game can delete a save), or open the project in the editor (the hub map loads) and press Play. A packaged build is made with `Build.bat Meridian Win64 Development -WaitMutex` followed by `RunUAT BuildCookRun -project=... -platform=Win64 -clientconfig=Development -nocompileeditor -cook -stage -pak -archive -archivedirectory=D:\Builds\Meridian` (building separately avoids a UBT mutex conflict with other projects on this machine), and `RunAutoplay.ps1 -GameExe D:\Builds\Meridian\Windows\Meridian.exe` plays it headless. Controls:
- **Move:** WASD / left stick. **Look:** mouse / right stick. **Jump (swim up):** Space / A. **Sink (swimming, the submersible):** C / LB.
- **Interact or continue dialogue:** E / X. **Dialogue choices:** 1–4 / D-pad.
- **World ability:** Q / Y (Memory Vision in Echoes; Signal Hijack on network nodes in Last Signal; Spatial Echo pulse in the House; Field Ecology observation in Wild Earth; Echo Pulse sonar in Deep Blue; Train Command power plans on the Last Train; Dream Rules at gravity anchors and time lenses in Dreamwalker; Field Study in Primeval). **Quick save:** F5.
- **Field Book:** Tab / View. Journal (quests, evidence, decisions, species dossiers), Inventory (filter, search, Meridian storage), Map (a north-up sketch with the tracked objectives and directions), Train panel and Hub console. Pages: 1–5 / LB and RB. The game pauses while it is open.
- **Pause menu:** Escape / Start. In menus: arrows / stick / mouse to move, Enter / A to choose, Escape / B to go back.
- **Prompts** always name your own keys: rebind the world ability to R and every prompt says [R]; on a gamepad they say [Y].
- **Remapping and accessibility:** Settings > Controls remaps movement, jump, sink, interact, the world ability, quick save and the Field Book (keyboard), and jump, sink, interact and the world ability (gamepad). Settings also has colour-vision sets for the HUD, a high-contrast HUD, subtitle and text options, and comfort toggles.

The same steps by hand:

```bat
:: Compile the editor target
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MeridianEditor Win64 Development -Project="D:\Dev\TheMeridian\Meridian.uproject" -WaitMutex

:: Run all project automation tests headless (no GPU needed)
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Dev\TheMeridian\Meridian.uproject" -ExecCmds="Automation RunTests Meridian" -TestExit="Automation Test Queue Empty" -unattended -nullrhi -nosplash -nosound -log -ReportExportPath="D:\Dev\TheMeridian\Saved\Automation"
```
