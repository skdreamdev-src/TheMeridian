# UI/UX Design Brief

## Visual principles

The UI is a quiet, highly legible instrument panel. It should not cover the environment unnecessarily. Use one global design system, then small world-specific accent variations. Do not change basic interaction grammar between worlds.

## Main screens

- Main menu: Continue, New Game, Load, Settings, Credits, Exit.
- Hub console: world routes, quest leads, messages, research and world-state changes.
- HUD: health/status only when relevant, ability/tool context, objective cue, interaction prompt and limited resource indicator.
- Inventory: category filters, item details, context actions, compare only where useful.
- Journal: active quests, evidence, character notes, world clues and resolved conclusions.
- Map: local region map, discovered locations, objective, route and legend.
- Train panel: carriage state, passenger needs, route planning and upgrades.
- Accessibility: subtitles, text size, contrast, camera shake, motion blur, color support, hold/toggle, aim assist, audio mix controls and remapping.

## UX requirements

- Every interactive control is keyboard and controller accessible.
- Focus order is deterministic; focus never disappears after closing a panel.
- Prompts use actual input bindings rather than hardcoded “E” or “A”.
- Critical audio information has a visual alternative when practical.
- Subtitle speaker labels, timing, background opacity and size are adjustable.
- Avoid flashing effects; include reduced-flash options for intense VFX.
- Add clear loading/transition feedback and failure recovery.
- Never rely only on color to communicate objective state.

## Art direction by world

Use world accents, but keep the same type scale, spacing system, button behavior and navigation logic. See `05_Art_Direction.md`.
