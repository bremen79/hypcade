# Validation

## Release checks

Both signed v0.3 APKs (version code 43) passed signature, checksum and
[package checks](tests/test_apk_flavors.py). Arcade contains only ARMv7 and
mobile only ARM64. Both use the release certificate and OpenSL ES. The checks
also verify touch-control separation and screen orientation.

All 243 offline tests passed. For build and signing instructions, see the
[Android guide](README.md#build-the-app).

## ROM policies and optimality

For Dragon’s Lair and Space Ace, the goal is to finish on one life with the
fewest accepted commands or the highest score possible. A result qualifies
if some valid timing and room order can achieve it. For European and Italian
Dragon’s Lair, optimality is evaluated for the queue the ROM generates.

The [policy checks](../tools/offline-moves/COST-FUTURE.md) verify the decoded
ROM rules, scene exit costs and ranked moves. The [player-input replays](moves/verification/playback.json)
cover 22 ROMs and 180 combinations of operator settings, skills and
strategies retained in the APK. Each of the 216 plays finished without a death. An independent
replay of the switch events reproduced the score and accepted command count.

These plays reached both ends of every published [score range](moves/SUPPORT.md)
for those games. The model uses Hypcade’s frame clock, 17 ms input delivery
and no added seek delay. It allows precise timing, including coin and Start
presses that affect Italian room selection. The results establish theoretical
attainability. They do not predict how often a player will reach a score.

Input-count extremes can require different plays. See the [full results](moves/README.md)
and [replay instructions](../tools/offline-moves/README.md#player-timing-and-score-replays).

## Dragon’s Lair II

All nine revisions support Watch Mode. The three 3.19 revisions display
native prompts. Hypcade derives labels from the ROM on the other six.
[ROM checks](moves/verification/dl2/native-prompt-guards.json) cover revision
detection, input windows and treasure choices for both players.

[Early and late presses](moves/verification/dl2/input-ranges.json) were tested
on one life across 34 ROM and operator settings. The [score tables](moves/README.md#dragons-lair-ii)
separate observed one-pass ranges from scores reached by repeating a stage.

## Watch Mode matrices

These video-less checks exercise automatic input timing. Each distinct
strategy runs once per test configuration. The linked reports identify the
ROMs and settings tested.

| Coverage | Host | Android API 25, x86 |
| --- | --- | --- |
| US Dragon’s Lair and Space Ace, nine ROMs | [186 plays](moves/verification/cine-watch.json) | [186 plays](moves/verification/android-cine-watch.json) |
| European and Italian Dragon’s Lair | [24 plays](moves/verification/euro-watch.json) | [24 plays](moves/verification/android-euro-watch.json) |
| Dragon’s Lair II | [45 native-prompt plays](moves/verification/dl2/native-hint-watch.json) and [21 cross-revision plays](moves/verification/dl2/rom-derived-watch-host.json) | All nine revisions |

Every completed Dragon’s Lair II run matched 313 prompts, including 11
treasure choices, without losing a life. Withholding a required input
triggered a detectable death.

In [186 recovery tests](moves/verification/cine-recovery.json), the controller
withheld move 20 and finished after one death. Optimal play after arbitrary
mistakes, deaths or later rounds remains unproven.

## Component regression coverage

| Area | What the checks cover |
| --- | --- |
| [Launcher](tests/test_launcher_logic.py) and [ROM reader](tests/test_rom_reader.py) | Discovery, checksums, shared ROM chips, revision selection, saved settings, controls and launch arguments |
| [External launchers](tests/ExternalLibraryTest.java) | Daphne and Singe entries, stable IDs, artwork, missing games and malformed library files |
| [Guidance](tests/test_arcade_guidance.py) and [Watch Mode](tests/test_watch_mode.py) | Input windows, coin and Start handling, stale events, held-button release and audio cues |
| [Scoreboards](moves/verification/scoreboards.json) | One- and two-player counters, panel placement, independent Space Ace skill display and saved settings |
| [Video](tests/test_video_indexes.py) and [rendering](tests/test_crt_shader.py) | Index creation, reuse and cancellation, scanlines, text and overlay placement |
| [Audio packaging](tests/test_wav_packaging.py) | Lossless sound assets in both APKs |

Host tests checked the startup image during seeks, clip changes and texture
recreation. Video-less tests covered all three [Lives settings](README.md#video-sound-and-moves)
on 31 ROMs. A missed move reduced 3 lives to 2 and 5 to 4. Unlimited kept
3 lives through retries. All nine Dragon’s Lair II revisions restored 5 lives
after a paid continue with 5 selected.

## Installed-APK checks

[Android emulator checks](moves/verification/android-apk-plays.json) covered
launcher startup, Watch Mode, game exit and return to the launcher using
synthetic video. [Display checks](moves/verification/scoreboards.json) also
covered score and skill layouts. The reports identify the APKs tested.

These checks cover selected configurations. They do not establish full-game
playback on the signed ARM builds, synchronization with commercial media or
device-specific audio latency.
