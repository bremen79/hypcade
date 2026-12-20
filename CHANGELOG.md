# Changelog

A short history of Hypcade. The [modification record](android/MODIFICATIONS.md)
describes the current differences from upstream Hypseus Singe.


## TBD

- Use software MPEG-2 decoding on arcade and mobile to avoid driver stalls.
- Reduce pauses when switching between video clips.
- Keep incompatible disc conversions and difficulty presets out of ROM overrides.

## v0.3

- Use OpenSL ES for Android audio and remove unused desktop input and no-video modes from the APK.
- Size optimizations for the APK.
- Speed up the first launch of games with many video clips.
- Expand all the move strategies.
- Improved UI and enabled some options by default.
- Add optional score/lives layouts and a separate Space Ace skill panel.
- Fix two-player score/lives displays and restore native score, status and high-score text.
- Save game settings in one shared JSON file and let other launchers start games by ID.
- Fast startup is automatic where supported. Dragon’s Lair II keeps its opening image on screen during startup tests.
- Choose 3, 5 or unlimited lives for Dragon’s Lair, Dragon’s Lair II and Space Ace.
- Enable Watch Mode and correct treasure hints for all six earlier Dragon’s Lair II revisions.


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
