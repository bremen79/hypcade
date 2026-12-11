# Changelog

A short history of Hypcade. The [modification record](android/MODIFICATIONS.md)
describes the current differences from upstream Hypseus Singe.

## v0.3

- Use OpenSL ES for Android audio and remove unused desktop input and no-video modes from the APK.
- Bundle one copy of each identical WAV.
- Speed up the first launch of games with many video clips.
- Expand Dragon’s Lair I/Space Ace move guidance, including Space Ace ’91, and add hints for all nine supported DL2 revisions.
- Improve move strategies to account for later scenes, with timings read from the ROM.
- Offer only Max score when Fewest moves saves at most one input.
- Fix Watch Mode startup and play for European and Italian Dragon’s Lair.
- Show clearer ROM names in alphabetical game groups, use the selected revision for game options, and keep saved profiles separate by game folder.
- Mark the active ROM and retain its settings when reselected.
- Reject repeated ROM version options in game command files.
- Show installed ROMs that pass the emulator’s file checks in the ROM picker.
- Remove the legacy `-serialhack` option for Dragon’s Lair II.
- Add optional score/lives layouts and a separate Space Ace skill panel, all off by default.
- Fix two-player score/lives displays and restore native score, status and high-score text.
- Make GitHub builds more reliable and update the move-policy documentation.
- Simplify the About text and mobile version subtitle.

## v0.2.1

- Improved user interface.
- More reliable ROM-derived moves and Watch Mode, with automatic policy retention
  and an Off/On selector when only Max score is packaged.
- Game difficulty and Space Ace skill selection, with its dedicated bezel.
- Faster game-text rendering and consistent CRT filtering of game graphics and text.
- Smaller packages and improved build tooling and documentation.

## v0.1

- Initial Android arcade adaptation of Hypseus Singe 3.0.2.
- SD-card game libraries, arcade controller setup and a secondary mobile interface.
- Hardware and ARM NEON video decoding, with GPU CRT filtering.
- Move guidance, audio cues, scoreboards and persistent settings and saves.
