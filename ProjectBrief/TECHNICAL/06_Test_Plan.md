# Verification and QA Plan

## Core acceptance tests

1. Launch packaged build and reach main menu.
2. New game creates a valid profile and starts at The Meridian.
3. Portal opens the correct unlocked world and arrival point.
4. Travel failure recovers to a safe state without duplicate player/portal actors.
5. Inventory changes persist after save/load.
6. Quest stage, optional objective and reward persist after save/load.
7. World flags update Meridian visuals/dialogue as expected.
8. Ability activation, cooldown, cancellation and target failure are correct.
9. Dialogue choices record expected consequences; subtitles can be enabled/disabled.
10. Audio world state changes smoothly and user mix sliders work.
11. Train module/passenger states persist after travel and save/load.
12. Dinosaur AI can idle, perceive, investigate, flee/attack according to species profile, and return to normal behavior.
13. No critical crash or softlock in a full vertical-slice loop.

## Visual/content tests

- Review hero silhouettes from gameplay camera.
- Check collision, scale and pivots.
- Inspect PBR response under multiple lighting conditions.
- Verify animation transitions, retargeting and root motion.
- Inspect world streaming seams and audio transition points.
- Check text readability, prompt mapping and subtitle timing.

## Regression process

Every bug fix needs a reproduction description and a test. Keep a small smoke-test map. Run tests after engine/plugin changes, major imports and save schema changes. Record the engine version, build configuration, target and exact command/output for every claimed test result.

## Status meanings

- `NOT_STARTED`
- `IN_PROGRESS`
- `NEEDS_REVIEW`
- `APPROVED`
- `REJECTED`

Do not use `APPROVED` unless the required visual/technical/license checks have passed.
