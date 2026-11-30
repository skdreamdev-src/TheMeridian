# THE MERIDIAN: EIGHT WORLDS

Single-player Unreal Engine 5.8 action-adventure: eight worlds connected through The Meridian hub.
Internal code name / C++ module: `Meridian`.

| Path | Purpose |
|---|---|
| `CLAUDE.md` | Mandatory project rules for Claude Code (handoff copy plus one path note). |
| `ProjectBrief/` | The complete design handoff package (v2.0). Do not edit routine-wise; see CLAUDE.md §12. |
| `Docs/PROJECT_STATUS.md` | Current milestone, build/test evidence, risks, next task. |
| `Docs/Decisions/` | Owner decisions, numbered. |
| `Docs/ASSET_REGISTER.csv`, `Docs/AUDIO_REGISTER.csv`, `Docs/Licenses/` | License evidence for every third-party asset. |
| `Docs/SAVE_SCHEMA.md` | Save format (schema v2) and migration rules. |
| `Source/Meridian/` | C++ game module. Tests are in `Private/Tests/`. |
| `Config/` | Engine/game config. |
| `Content/` | Unreal content (Git LFS). |
| `Tools/` | Blender, validation and build scripts. |
| `_Incoming/` | Git-ignored staging for raw downloads awaiting license review. |

## Build and test (Windows, UE 5.8.3 launcher install)

```bat
:: Compile the editor target
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MeridianEditor Win64 Development -Project="D:\Dev\TheMeridian\Meridian.uproject" -WaitMutex

:: Run all project automation tests headless (no GPU needed)
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Dev\TheMeridian\Meridian.uproject" -ExecCmds="Automation RunTests Meridian" -TestExit="Automation Test Queue Empty" -unattended -nullrhi -nosplash -nosound -log -ReportExportPath="D:\Dev\TheMeridian\Saved\Automation"
```
