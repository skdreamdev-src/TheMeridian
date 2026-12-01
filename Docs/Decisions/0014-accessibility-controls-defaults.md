# 0014 — Accessibility completion: remapping, colour vision, high-contrast HUD

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Source:** `ProjectBrief/DESIGN/04_UI_UX.md` accessibility list: "subtitles, text size, contrast, camera shake, motion blur, color support, hold/toggle, aim assist, audio mix controls and remapping". This decision covers the three items that were still missing: remapping, colour support and contrast. Aim assist does not apply, because the game has no aiming.

| # | Decision | Why |
|---|---|---|
| A1 | **Eleven remappable slots:** move forward/back/left/right, jump, interact, world ability, quick save (keyboard), and jump, interact, world ability (gamepad face buttons). | The actions a player presses. Looking (mouse and sticks) stays analogue and fixed. |
| A2 | **Some keys are reserved:** Escape and Start (pause and menus), B/Circle (back), 1–4 and the D-pad (dialogue choices), the left mouse button, and every axis. | A remap must never lock the player out of menus, conversations or looking. |
| A3 | **Taking a key another action uses swaps the two**, and the menu says so ("Jump: F. Interact moved to Space Bar."). | No action is ever left unbound, and nothing changes silently. |
| A4 | **Prompts show the player's own key** ("[F] Talk"). | A remap that the prompts ignore is a trap. |
| A5 | **Colour vision has three sets:** Standard, Red-green and Blue-yellow (Okabe-Ito based). In the colour-vision sets, calm and danger also differ clearly in lightness. Every coloured state also keeps its text label ("Hidden", "Suspicious", "DETECTED"). | Colour is never the only signal. A test checks that the colours stay distinct. It caught a blue-yellow set whose calm and danger had nearly the same lightness, which was then fixed. |
| A6 | **High-contrast HUD:** dark plates behind every HUD line. | The brief's "contrast" item; it helps on bright scenes and with small text. |
| A7 | **Save schema v3** adds `Settings.Controls` and the two accessibility fields. The v2→v3 migration gives defaults, and validation rejects duplicate or reserved bindings. | The project's schema-change rule (`Docs/SAVE_SCHEMA.md`). |
