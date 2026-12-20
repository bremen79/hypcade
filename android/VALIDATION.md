# Validation

This document describes validation of the current implementation and its limits.
Detailed policy results and source fingerprints are indexed in
[the integration summary](moves/verification/cost-future-summary.json).
Build instructions are in the [Android guide](README.md); signed APKs and
checksums are under `android/artifacts/`.

## External launcher integration

The host launcher tests cover folder-specific settings and IDs, ROM revision
selection, missing ROMs and checksum failures. The optional
`test_launcher_logic.py --json-classpath PATH` test uses compiled Android
`org.json` classes to check the [shared library](README.md#external-launchers),
including both game types, artwork, edited settings, missing games, switching
folders with identical IDs and preserving malformed JSON.
Android task switching, storage permissions and return to a third-party launcher
still need an on-device run.

## ROM policies and optimality

The source bundle in `moves/strategies/` contains policies for 22 calculated
DL1/Space Ace ROM profiles, complete decoded inventories and independent graph
certificates. All revisions use one registry and source layout; explicit APK
publication is selected in `moves/strategies/delivery.json`. It does not contain game ROM payloads. The generator is
`tools/offline-moves/cost_runtime.py`; optional analysis tools for additional
ROMs are isolated in `tools/offline-moves/future_roms/`.

The calculated objectives are one-life, death-free play with cardinal directions
or button presses, with diagonals required for Space Ace ’91:

- Fewest moves: the policy can attain the minimum number of accepted commands
  with non-zero possibility.
- Max score: the policy can attain the highest score with non-zero possibility.

The [player-input replays](moves/verification/playback.json) cover all 180
retained combinations of ROM, operator level, skill and strategy. The 216 plays
include both score endpoints when they differ. Each finished without a death
and a separate run reproduced the score and accepted command count from switch
events. The check targets scores. Input-count extrema can require other plays.

The video-less tests model Hypcade’s frame clock with no added seek delay
and deliver gameplay inputs every 17 ms. They allow perfectly timed presses,
including timed coin and Start sequences to influence Italian room selection.
The schedules give board-side times. A player can send each coin edge eight
ticks earlier to account for Hypcade’s 125 ms coin buffer. These results show
theoretical reachability under the model. They do not measure reaction time,
device latency or the chance of a particular room order. See the
[replay instructions](../tools/offline-moves/README.md#player-timing-and-score-replays).

Neither objective optimizes an expectation or deliberately spends lives.
Post-calculation [policy retention](../tools/offline-moves/COST-FUTURE.md#policy-retention)
selects which complete rankings enter the APK. The
[retention audit](moves/verification/policy-retention.json) records the decisions for its original profiles,
86 recomputed initial objectives and semantic equality of 22 calculated-policy
and proof files, apart from retention metadata. This preserves the applicability
of the mathematical attaining witnesses; it does not substitute for current
runtime delivery checks.
ROM-derived decision graphs, scene-exit continuation costs and scheduler
contracts establish bounds. Independent executions establish attainment of the
primary endpoints: all [50 classic Cine setting/objective cases](moves/verification/classic-attainment.json)
and all [36 Space Ace cases](moves/verification/space-ace-attainment.json) pass
their original-CPU replay checks. Space Ace move counts use
accepted commands, which can differ from attempted input pulses. European and
Italian policies are optimal conditional on the ROM-created room queue.

[Enhanced 1.1 and 2.0](moves/verification/enhanced-plays.json) completed ten
one-life host plays at normal Watch timing and four with delayed inputs.
Independent replays confirmed both objectives for every setting. The two
increasing difficulties in 1.1 needed timing variations to attain the targets.
Native selector checks covered 43,520 cases for 1.1 and 159,744 for 2.0.
The 2.0 scheduler matches the 412-state graph for 2.1.

The [ROM rule certificates](moves/verification/rom-policy-certificates.json)
cover F2, N1, X, Space Ace A/A2, European Space Ace, European DL D2 and
both Space Ace ’91 revisions. Their [physical results](moves/verification/rom-policy-plays.json)
contain 141 original-machine plays with independent replays. Space Ace ’91
cardinal-only failure is checked at the mandatory mirrored diagonal records;
with diagonals, all three operator settings attain both objectives. Its
life-preserving restart is modeled with bounded score, rather than assumed
acyclic. These checks are host-only. They establish model attainment rather than
installed-APK timing for the new adapters.

The [common-registry check](moves/verification/registry-verification.json)
records ROM reconstruction and independent certificates for 20 calculated
profiles, unchanged complete policy semantics, the host unit suite and
representative original-machine plays/replays through the shared bundle.
The [APK report](moves/verification/release-apks.json) records the
complete publication selection and ARM package checks. Installed-APK display
coverage is recorded below; the full policy-play matrices were not rerun for
these display changes.

The [readable ROM policy results](moves/README.md) summarize the
[one-life min/max dataset](moves/verification/one-life-ranges.json), covering
228 ROM/skill/operator/objective combinations. The
[E/F range refinement](moves/verification/late-attained-ranges.json) combines
ROM inventory/Bellman/scheduler calculations, 48 host Watch plays with
independent replays, and eight original-ROM winning replays. A verified
score/input affine invariant establishes accepted-command counts at level 2
without using attempted Watch pulses. A further
[direct acceptance-count refinement](moves/verification/counted-attained-ranges.json)
adds six endpoints from 43 independently replayed plays. Its read-only observer
recognizes the ROM's accepted-outcome instruction after rejected-input checks;
the independent replay must reproduce the accepted count. Ten common cases
also retain the complete-state hashes of the uninstrumented checker. These
refinements add 22 attained endpoints in total.

The [DL1 range replays](moves/verification/dl1-range-replays.json) test both
calculated strategies before APK retention. The search discarded room choices
that could no longer reach the target, then replayed each successful timing
schedule from boot. A separate run using only the recorded switch events had
to reproduce victory, score, accepted commands and final state without losing
a life. For eleven A–D minimum input counts, the
[shared replay check](../tools/offline-moves/US-DL1-ALLOCATION.md#shared-replays)
proves that both policies follow the same winning inputs. The
[offline guide](../tools/offline-moves/README.md#dragons-lair-one-life-replays)
describes the quick check and the full replays. These host checks do not
change the APK policies.

For Italian Dragon’s Lair, four opening schedules varied coin and Start times
to reach the score and input extrema on all four difficulty levels. Each
independent replay reproduced the ROM-generated queue, final score, accepted
input count and completion time with all three lives intact. Both strategies
select the same actions. The only ranking differences occur after a deliberate
wait, where the selector has already returned. The schedules demonstrate
attainability and do not predict typical play.

The build gate checks every ranked alternative, all three native includes and the
independent Bellman certificates. With supplied ROMs it also reconstructs the
inventories and contextual transition/reward graphs. Coverage comes from the
complete decoded rules, including retry states and necessary zero-score
transitions, rather than a collection of successful sampled routes. Diagonal
inputs are selected only for the Space Ace ’91 profiles. Runtime timing is derived from the loaded ROM descriptors;
there are no calibrated replay timing arrays in the packaged policies.

Shared rule pools retain revision guards. European/Italian rules keep full
16-bit targets and their own difficulty cutoffs, including the European
level-zero bypass and Italian per-player cutoff. The European inventory retains
its invalid no-input link from record 648 to 8043; safe guidance uses the valid
UP transition to 649. Invalid destinations are not silently repaired.

DL2 is excluded from calculated optimization. US, European and Spanish 3.19
use native ROM prompts. CRC-pinned host checks cover all nine upstream-supported
layouts, the original
ROM loader/count-guard operands and every move record (550 actionable records
per ROM). They verify live-window decoding, including adjusted end frames,
wrong-revision refusal and Philips text parsing. Older ROMs are checked for
unchanged bytes under both Off and On; 3.19 permits only its four prompt-branch
bytes to change. The evidence is [ROM guidance guards](moves/verification/dl2/native-prompt-guards.json).
Launcher tests cover all nine aliases and revision selections, Off/On labels,
unsupported revisions and Watch availability for every supported alias.

The production Java controller, original i86 CPU, driver and Sony/Philips player
protocol pass 45 death-free full-game runs across US, European and Spanish 3.19:
all five difficulties, input phases 0/8/16 ms and a 17 ms seek delay.
Every run has 313 inputs and 313 native prompts inside their accepted windows,
with no decoded-direction mismatch. Eleven prompts choose treasure directions
instead of the ordinary move. The read-only decoder follows the ROM's pending
treasure record and the current player's collected-item state. Synthetic
ROM-backed cases check independent collection flags for both players and
return to the ordinary move after collection. European 3.19 Watch waits until
native text transmission completes because Philips transmission blocks the
ROM's input polling.

The [native-hint Watch report](moves/verification/dl2/native-hint-watch.json)
records these runs and negative controls that omit the first or final input.
The [ROM guards](moves/verification/dl2/native-prompt-guards.json) cover all
nine revisions, complete move inventories, original treasure-selection/item
lookup operands, per-player collection, CRC refusal and unchanged acceptance
windows.

The [ROM-derived Watch report](moves/verification/dl2/rom-derived-watch-host.json)
covers 18 complete games on the six earlier revisions and one regression run
on each 3.19 ROM. Each earlier ROM starts with a blank EEPROM at input phases
0 and 8 ms and with initialized settings at 16 ms. US 2.11 and 3.00 use
their defaults for the initialized case. The others use level 4. All 21 runs
finished with all starting lives, 313 matching prompts inside the accepted
windows and 11 treasure choices. Omitting the first input on US 2.11 or the
last on European 3.16 caused a detected death.

The video-less Java/JNI harness also passed on Android 7.1.1 (API 25, x86)
at an 8 ms input phase and 17 ms seek delay. Each earlier revision started
with a blank EEPROM and each 3.19 revision used level 4. All nine finished
without losing a life, with 313 matching prompts inside the accepted windows
and 11 treasure choices each. Both omitted-input checks detected a death.
Installed-APK playback remains unverified for this change.

The separate [offline score player](../tools/offline-moves/README.md#dl2-one-life-scores)
completed [paired one-pass replays](moves/verification/dl2/input-ranges.json)
at all 34 ROM and operator settings. The [results](moves/README.md#dragons-lair-ii)
separate input timing from deliberate stage repeats. The host models normal
playback without measuring a device’s decoder latency.

## Startup video

Video-less traces covered 15 Dragon’s Lair and seven Space Ace ROMs.
US Dragon’s Lair and Enhanced 1.1 and 2.0 first sought frame 323. US Space
Ace sought frame 148, the European and Italian drivers sought frame 166,
and both Space Ace ’91 revisions sought frame 421.
The harness modeled the driver’s earlier splash
seeks to 355 for Dragon’s Lair Enhanced 2.1 and 162 for Space Ace Enhanced.

Enhanced 1.1 reached frame 323 with both startup delays removed. Enhanced 2.0
requires separate handling. Applying the same shortcut caused repeated seeks
to frames 176 and 0 throughout a 110-second replay. The standard driver keeps
both delays and reached frame 323, then played the attract sequence.

Host checks exercised the [opening picture](README.md#video-sound-and-moves)
through pending, failed and successful seeks, including a simulated clip change
and texture recreation. These checks do not verify every video transfer on Android.

## Lives

Video-less tests covered 31 ROMs with all three [Lives settings](README.md#video-sound-and-moves).
After a missed move, 3 dropped to 2 and 5 dropped to 4. Unlimited retained
3 through retries. All nine DL2 revisions restored 5 after a paid continue
with 5 selected. These checks used host emulation.

## Watch Mode matrices

The matrices exercise distinct retained policies. Cine covers DLE21, Space Ace
A3, SAE 1.0 and US Lair A–F, every supported skill/operator setting and queue
phases 0/8/16 ms. European/Italian covers both boards, four operator levels and
the same phases. A single-policy ROM is exercised once per setting/phase,
without replaying its Max/Fewest alias as another policy.

| Check | Host | Android API-25 x86 | Evidence |
| --- | ---: | ---: | --- |
| Cine normal play | 186 | 186 | [Host](moves/verification/cine-watch.json), [Android](moves/verification/android-cine-watch.json) |
| Cine intentional-death recovery | 186 | Not rerun for this integration | [Host](moves/verification/cine-recovery.json) |
| European/Italian Java/JNI play | 24 | 24 | [Host](moves/verification/euro-watch.json), [Android](moves/verification/android-euro-watch.json) |

The Cine harness runs the original CPU/player with IRQ publication, modeled
8 ms controller polling, 17 ms queued input delivery and 100 ms input holds.
Each host case also passes an independent physical-input replay in a fresh
process without policy lookup. The Android native matrix does not run the
production Java event loop or independently replay each trace a second time.
Recovery cases withhold move 20, require exactly one intentional death, then
complete without another loss. This validates functional recovery in the tested
cases, not optimality after a death.

The European/Italian checker runs the production Java Watch controller body,
JNI publisher and packaged selector against the original CPU/CTC/DART/VP932
methods. Host JVM and Android ART runs use a test Handler and simulated clock.
Every case inserts coins, presses Start and finishes with its starting lives
intact. The checker also rejects all 256 uniform RAM-test patterns as credits.
These accelerated runs are distinct from installed-APK gameplay.

All supported Watch games share the two-second initial coin delay and the
coin/Start controller. Gameplay must be acknowledged by ROM state. European
startup publication requires the ROM-installed EI/RETI stub at A102 and the
A001 gameplay bit; RAM-test values cannot acknowledge a start.

For reproduction, see the [offline tool guide](../tools/offline-moves/README.md)
and [Watch verification guide](../tools/offline-moves/WATCH-VERIFY.md).
`verify_euro_watch.py --android SERIAL` uses an already running x86 emulator;
it does not launch one. Saved matrix source fingerprints match the tested
implementation.

## Installed-APK checks

The signed emulator release APKs were launched through the normal launcher and
Watch button, using the actual Java Handler, JNI publisher, SDL queue and
media decoder. Media is synthetic black MPEG-2 video without audio.

| APK / platform | Menu checks | Runtime checks |
| --- | --- | --- |
| Arcade / API-25 x86 | All 12 profiles | All 14 distinct retained policy selections: match started, first two native ready events and no early life loss |
| Mobile / API-35 x86_64 | All 12 profiles | US Lair A On and DLE21 Fewest moves: visible game/score output, touch Exit and return to launcher |

Arcade read-only process sampling confirmed the selected native policy,
visual/Watch flags, ROM match acknowledgment and lives. It did not inject moves
or modify ROM state. Mobile checks use screenshots and process/UI observations,
without RAM inspection. Each game process exited while the launcher remained
available; both test emulators were shut down. Digests and observations are in
[the installed-APK report](moves/verification/android-apk-plays.json).

These are startup checks, not complete installed-APK games. Arcade uses one
saved configuration per ROM, and mobile uses two representative configurations.
The accelerated matrices provide broader settings and full-game coverage.
Neither backend establishes commercial-media synchronization, audible cue
latency or physical-control fidelity.

## Build, packaging and size

Both signed ARM release variants assembled successfully: ARMv7 arcade and ARM64
mobile. They package every calculated profile in the common source bundle and runtime
DL2 guidance for all nine upstream-supported revisions.
Package inspection verifies the existing release certificate, v0.2.1/code 42,
minimum API 25, target API 36, one ABI per flavor and every retained native rule
and ranking array, including Space Ace ’91. Arcade/mobile controls and orientation
checks pass. Emulator APK variants have not been rebuilt with this policy set.

Unique native rule/index arrays occupy 212,030 bytes, compared with 100,462 bytes
for the saved eleven-profile APKs: an increase of 111,568 bytes (about 109 KiB).
These counts include C structure padding and alias sharing, and exclude profile
catalogs and executable code. APK changes below also include runtime adapters
and launcher integration, linking and ZIP compression. Measurements and hashes
are in [the APK report](moves/verification/release-apks.json).

| Flavor | APK bytes | Increase from saved APK |
| --- | ---: | ---: |
| ARMv7 arcade | 6,024,057 | +30,672 (0.51%) |
| ARM64 mobile | 6,341,135 | +32,664 (0.52%) |

The 232-test offline suite, native guidance, launcher/control, Watch controller,
ROM/bundle and APK content checks pass. The new production selectors also pass
six original-machine games with independent physical replays: both objectives
for each Space Ace ’91 revision at operator level 1, and European Space Ace
Cadet at level 0. Both Space Ace ’91 paths reproduce the reference accepted
counts and scores; European Space Ace reproduces its corresponding objective
values. These tests use the APK selector and read-only record observations,
with original CPU/player execution and modeled input delivery. They do not
establish the new adapters’ Java/JNI or installed-APK timing. No Android emulator
or installed-APK play was run for this rebuild. Signed release assembly and vital lint pass;
native compiler and Gradle deprecation warnings remain.

Identical rule and index arrays are shared across revisions. The test planner
avoids repeating an identical effective policy as Max score and Fewest moves.

## Component regression coverage

Launcher host checks cover readable labels for every selectable ROM, imported
revision labels, removal/restoration of `-version`, quoted argument preservation,
and persistence of discovery defaults across profile copies and rescans. The
changed model and launcher Activity compile against the Android SDK. Installed-APK
checks below cover display settings; ROM-default parsing/override semantics retain
their host-test scope.

Score/lives host checks cover all nine DL2 revisions, European DL1 D1/D2 and
Italian one/two-player lifecycle runs, and the European Space Ace and both
Space Ace ’91 adapters with guidance Off, participant visibility, game-over
clearing and unknown-ROM refusal. Short original-Z80 routines independently
verify European Space Ace’s binary-to-BCD score and life transfer. Launcher tests
cover default-Off settings and independent score/skill selections. GLES2/software
checks cover Center layout, independent bottom-corner skill placement and native
font output. The changed Android Java and ARMv7 native sources compile.
This scoreboard/text update passes host checks, signed ARM APK assembly and
package verification, plus API-25 x86 installed-APK checks. Startup probes cover
all 29 available ROMs, with Center-panel label pixels and normal game-process
exit. Targeted current-APK captures verify independent score/skill controls,
all score layouts, both bottom corners and the complete Cadet row using actual
renderer bounds. Center digits match read-only ROM state in sampled DL2,
Space Ace ’91 and European Space Ace lifecycle states. Two-player DL2,
European DL1 and Italian DL1 runs show both participants and decreasing lives.
Five representative launcher profiles verify default-Off settings, Center
choices and persistence across Activity/process restarts.

These Android checks excluded Enhanced 1.1 and 2.0. They do not establish complete-game
play, every operator/skill combination or ARM-device runtime behavior.
European Philips-player ROMs retain a nonfatal unrecognized `0C58`
startup command in their logs. Exact APK hashes, scope and results are in
[the scoreboard report](moves/verification/scoreboards.json).

The signed ARMv7 and ARM64 APKs pass package checks for OpenSL ES and the
exclusion of AAudio, SDL disk audio, ManyMouse and the desktop no-video player modes.
Launcher checks confirm VLDP launch arguments. Installed-device behavior for
this build is unverified.

The signed API-25 x86 APK verified the ROM picker with a valid archive, a
loose ROM, a wrong checksum and a revision that needs shared chips. Reopening
the picker after removing files hid both the affected revision and an
unavailable Default. The empty result offered Singe. With the shared native
reader, the signed APK verified the filtered picker and loaded the 64 KiB
Dragon’s Lair II US 3.19 ROM into memory when launched through the app.

The following host checks provide component coverage beyond the full-play
matrices. They do not constitute installed-APK or physical-device validation
of every feature, and the final policy integration did not rerun every component
scenario.

| Area | Checks and scope |
| --- | --- |
| CI dependency downloads | `tests/test_ci_gradle.py`: CI mirror flag, recovery after HTTP 429, bounded backoff, retained logs, preserved arguments/exit codes and immediate failure for other errors; uses fake Gradle and no real waits |
| Move decoder and publication | `tests/test_arcade_guidance.py`: acceptance boundaries, supported ROM layouts and guidance state |
| Watch and move audio | `tests/test_watch_mode.py`: startup delay, credit/Start acknowledgment, stale events, held-input release and ready-event cue behavior |
| Launcher and controls | `tests/test_launcher_logic.py` checks launch arguments, controller mappings, flavor policies, effective ROM revisions and separate library preferences |
| ROM inventory and loading | `tests/test_launcher_logic.py` exercises the production native inventory and revision resolver with a synthetic ROM. `tests/test_rom_reader.py` covers ZIP and loose ROMs, shared chips, checksums, size differences, per-scan reuse and fresh reads into game memory |
| Clock | `tests/test_android_clock.py`: background-aware timing and shutdown timing |
| Scoreboards | `tests/test_dl2_scoreboard.py` and `tests/test_euro_scoreboard.py`: production RAM adapters, player visibility, score/lives formatting and lifecycle boundaries |
| CRT and text | `tests/test_crt_shader.py --native`: production GLES2/software rendering, shared bitmap-font output, game-layer filtering, unfiltered overlays and fallback behavior |
| Storage and media | Asset-path, WAV-packaging and video-index tests under `tests/`. Generated fixtures check frame advancement, MPEG start codes across read boundaries, index reuse and cancellation. |

Calculated DL1/Space Ace text and optional audio use the same native ready
event. The audio callback polls every 16 ms; actual output latency remains
device-dependent. DL2 displays native ROM text and bypasses both prompt gates
when moves are enabled, without a duplicate calculated prompt.

The [move-text regression](moves/verification/ace91-text.json) exercises
20 calculated profiles and six live-ROM DL2 overlays through the production
capability predicates and renderer on GLES2 and software, using ready-input
fixtures. Every overlay displays cardinal/action labels with guidance On;
both Space Ace ’91 revisions also display diagonal labels. Off hides the
labels, native ROM text can coexist with them, and the three DL2 3.19 revisions
retain their native prompts without duplicate labels. These are small host
pixel checks, not full-game or Android emulator runs.
Media-layout requirements are documented in the [setup guide](README.md#video-sound-and-moves).

CRT filtering applies to video, ROM text and calculated moves together. Added
score/lives, FPS, subtitles and bezels are drawn afterward without filtering.
Software or unsupported renderers retain the plain path. Host GPU/font checks
cannot establish device-specific performance or display/audio synchronization.

Scoreboard adapters have separate single/two-player component coverage. The
full policy plays above are single-player and do not establish two-player
strategy optimality or every scoreboard/layout combination in the APK.

## Reproduction and acceptance requirements

Follow the [Android guide](README.md) for the pinned toolchain, dependencies,
builds and signing, and the [Watch guide](../tools/offline-moves/WATCH-VERIFY.md)
for ROM matrices and delivery checks. Run checks appropriate to the changed
area; documentation-only edits do not require an APK build. Keep Gradle builds
sequential and do not launch an Android emulator unless requested.

Validate the bundled selector using only its packaged rules, without learned
or teacher-assisted fallbacks. Keep causal no-input controls and independent
replays separate from policy construction. Android checks must distinguish
modeled native timing, simulated Java clocks and real installed-APK scheduling;
start installed-APK sessions through the launcher rather than an exported
emulator activity. Compare source fingerprints before attributing saved results
to a changed implementation. Record native diagnostics as well as logcat, and
retain warnings and limitations alongside results. Translated ARM execution
must not be described as execution on physical ARM hardware.

## What remains unproven

One-life optimality has the objective and ROM/queue qualifications stated above.
Optimal continuation after arbitrary deviations, repeated mistakes or deaths,
and later-round optimality are outside the current proof scope. Complete ROM
inventory coverage alone does not establish that every decoded state is
reachable or every input window executable. Recovery matrices demonstrate the
tested recoveries, not every retry branch or optimality after a death.

Synthetic timing media exercises ROM control flow, frame advancement and seeks;
it cannot establish commercial video accuracy or audible synchronization.
Installed-APK startup checks do not establish full-game completion under real
Android scheduling or cover every ROM/settings combination, device,
storage/lifecycle scenario or live scoreboard counter.
A synthetic fixture's `ANDROID_MEDIA_TEST PASS` marker confirms frame
advancement, not commercial-game accuracy.
