# 0005 — Front end: main menu, pause, settings

- **Date:** 2026-11-30
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Sources:** `ProjectBrief/DESIGN/04_UI_UX.md` (menus, settings, accessibility list); CLAUDE.md §7 (separate audio sliders, subtitle settings).

## Decisions
| # | Decision | Detail |
|---|---|---|
| F1 | **The game launches into a main-menu map.** | `/Game/UI/L_MainMenu` (generated graybox backdrop: a dormant gate) uses `AMeridianMenuGameMode`. `GameDefaultMap` points there; the editor still opens the hub, and Play-In-Editor in a world map still works (the game mode creates a profile when none is active). |
| F2 | **Menus are Slate, built in code (`UMeridianMenuSubsystem`).** | Screens:<br>• main menu: Continue, New Game, Settings, Quit;<br>• pause menu: Resume, Settings, Return to Main Menu, Quit to Desktop;<br>• settings;<br>• two confirmations.<br>All are keyboard, mouse and gamepad navigable. Escape or B goes back one step; Escape or Start toggles pause. Fonts follow the player's text-size setting live. The visual style is graybox; art direction comes later (D1). |
| F3 | **All game flow goes through `UMeridianFrontEndSubsystem`.** | The buttons and the autoplay call the same functions:<br>• `ContinueGame`, `StartNewGame`, `ReturnToMainMenu`, `QuitGame`, `ApplySettings`;<br>• the `Prepare*` variants do the profile work without opening a map, which makes them testable. |
| F4 | **One profile slot for now.** | `Slot1`, or `-MeridianProfile=<Id>`. A save-slot picker can come later without changing the save format. **Replaced by decision 0015 (three slots and a picker).** |
| F5 | **A new game never replaces a save silently.** | Over an existing save, New Game shows a confirmation, and the safe button (Cancel) has focus. Return to Main Menu also asks first, and saves before leaving. Continue on an unreadable save leaves the file untouched and says so. A save restored from backup is announced, in the menu and in game. |
| F6 | **Settings stay in the profile (save schema v2, unchanged).** | Before a profile exists (main menu), changes are kept as pending settings and become the new game's settings. Changes apply live: audio sliders, text size, motion blur. Leaving the settings screen saves them. |
| F7 | **The menu plays The Meridian's audio state.** | New Game continues the theme into the hub without a seam. The autoplay checks that the theme keeps one playback from the menu through both worlds, back to the menu and through Continue. |

## Settings offered
- **Audio:** master, music, ambience, effects, interface, dialogue, vehicles, creatures.
- **Subtitles and text:** subtitles on/off, speaker names, subtitle size, subtitle background, text size.
- **Comfort:** camera shake, motion blur, reduce flashing, interact hold/toggle.

Every option already existed in the save's settings data. Camera shake, reduce flashing and interact hold/toggle are stored but have no gameplay effect yet: nothing in the slice shakes, flashes or needs a hold.

## Not done here
- **Not seen yet:** how the menus look and read; that needs the GPU machine (D1).
- **Not built yet:**
  - input remapping;
  - colour-blind options;
  - a save-slot picker;
  - controller glyphs;
  - localisation (all text is `NSLOCTEXT`, so it is ready to be gathered).
