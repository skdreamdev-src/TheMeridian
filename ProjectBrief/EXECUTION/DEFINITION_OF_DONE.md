# Definition of Done

A task is done only when all relevant checks below pass.

## Code and data
- change is scoped and readable;
- new data has validation and stable IDs;
- errors are handled and logged;
- existing project conventions are followed;
- no secrets or unlicensed assets were added;
- no unrelated files were rewritten.

## Unreal integration
- correct engine version and target recorded;
- project opens without new critical errors;
- asset references resolve;
- Blueprint/C++ compile succeeds where applicable;
- map/gameplay tested in editor and packaged build where relevant;
- performance checked if the change is costly.

## 3D asset integration
- source `.blend` and script preserved;
- topology/UV/material/rig/collision reviewed;
- export/import tested;
- gameplay-camera review completed;
- performance checked;
- asset register and license evidence complete.

## Audio integration
- source/creator/license recorded;
- edit and loop points checked;
- no clicks/clipping/broken loops;
- correct attenuation/spatialization/reverb;
- transitions and category sliders tested;
- dialogue/subtitle timing checked.

## Claude Code report
Every completion report states what changed, files created/modified, exact commands/tests and outcomes, remaining manual steps, risks and items not verified. Never state “perfect,” “complete” or “tested” without evidence.
