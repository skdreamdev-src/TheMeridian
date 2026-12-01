# 0015 — Save slots: a picker for New Game and Load Game

- **Date:** 2026-12-01
- **Made by:** Claude Code under decision 0002 ("complete this project end to end by yourself"). The owner can override any part.
- **Replaces:** decision 0005 F4 ("one profile slot for now"). The save format does not change; save schema v3 stays.

| # | Decision | Why |
|---|---|---|
| S1 | **Three save slots.** The profiles are `Slot1`, `Slot2` and `Slot3`. An existing save is already `Slot1`, so it appears as slot 1 with nothing to migrate. | Room for a second playthrough or a shared machine, without a profile manager. A slot is just a profile ID, so more slots later are a constant change. |
| S2 | **Continue resumes the most recently saved readable slot.** The main menu shows which one ("Slot 2 - The Last Train Home - saved ..."). A save that cannot be read is skipped, never changed, and shown as "could not be read" in the picker. | The player's last game is one press away; a damaged save never blocks the others. |
| S3 | **New Game opens the slot picker.** An empty slot starts at once. A slot that holds a save asks first, with Cancel focused (decision 0005 F5 still holds). Focus starts on the first empty slot. | No save is ever replaced silently, and the common case (a free slot) needs no extra question. |
| S4 | **Load Game opens the same picker, with Delete beside each save.** Empty and unreadable slots cannot be loaded. Delete asks first ("It cannot be undone"), with Cancel focused. A damaged save can be deleted. Deleting the save that is loaded in memory also closes it, so quitting does not write it back. | Players need a way to clear a slot or a damaged save. Deletion is the one irreversible step, so it always asks. |
| S5 | **Settings stay in each save (decision 0005 F6). At launch, the main menu uses the settings of the most recent save.** A new game takes the settings currently in use. | Before, the menu opened at the default text size and volume on every launch until the player continued. With this, someone who needs large text or quiet music gets it from the first screen. |
| S6 | **`-MeridianSaveSlots=<Name>` gives a run its own slots (`<Name>1`–`<Name>3`).** It replaces `-MeridianProfile=<Id>`. The autoplay uses `Autoplay`, and tests use their own names. Opening a world map directly (editor Play, `-game <map>`) loads the most recent slot. | Automated runs never touch the player's saves. |

## Verified
- `Meridian.Integration.SaveSlots`: slot listing; Continue choosing the newest save and skipping a damaged one; a failed load changing nothing; new game in an empty versus a filled slot; delete with cancel and confirm; the menu at launch taking the latest settings.
- The autoplay:
  - starts a second game in slot 2 while slot 1 holds the finished campaign;
  - checks that slot 2 is a fresh game with the player's settings;
  - returns to the menu and sees Continue point at slot 2;
  - deletes slot 2 (cancel first, then confirm);
  - continues slot 1 with its progress, settings and unbroken theme.

## Not done here
- How the picker looks and reads: that needs the GPU machine (D1).
- Naming slots, save thumbnails and play time: there is no play-time counter in the save yet, and adding one would be a schema change.
