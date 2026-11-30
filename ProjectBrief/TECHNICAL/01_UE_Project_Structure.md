# Proposed Unreal Project Structure

```text
TheMeridian/
├── TheMeridian.uproject
├── CLAUDE.md
├── Config/
├── Content/
│   ├── Core/
│   │   ├── Blueprints/
│   │   ├── Data/
│   │   ├── Interfaces/
│   │   ├── Materials/
│   │   ├── UI/
│   │   └── Audio/
│   ├── Hub_Meridian/
│   ├── Worlds/
│   │   ├── W01_Echoes/
│   │   ├── W02_LastSignal/
│   │   ├── W03_House/
│   │   ├── W04_WildEarth/
│   │   ├── W05_DeepBlue/
│   │   ├── W06_LastTrain/
│   │   ├── W07_Dreamwalker/
│   │   └── W08_Primeval/
│   ├── Characters/
│   ├── Creatures/
│   ├── Vehicles/
│   ├── Props/
│   ├── VFX/
│   └── Cinematics/
├── Source/
├── Plugins/                 # only approved, version-verified plugins
├── Docs/
│   ├── ASSET_REGISTER.csv
│   ├── AUDIO_REGISTER.csv
│   ├── Licenses/
│   └── Decisions/
├── Tools/
│   ├── Blender/
│   ├── Validation/
│   └── Build/
├── Tests/
└── README.md
```

## Naming conventions

- Levels: `L_W01_Ruin_Archive`, `L_Meridian_Hub`.
- Static mesh: `SM_`.
- Skeletal mesh: `SK_`.
- Material: `M_`; material instance: `MI_`.
- Texture: `T_` plus purpose suffix (`_BC`, `_N`, `_R`, `_M`, `_AO`).
- Blueprint actor: `BP_`; component: `BPC_`.
- Data asset: `DA_`.
- Niagara system: `NS_`; Niagara emitter: `NE_`.
- Sound cue/wave/meta sound: `SC_`, `SW_`, `MS_`.

Do not mass-rename imported source assets without preserving source/creator IDs and license metadata.
