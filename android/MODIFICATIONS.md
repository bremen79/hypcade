# Android features and changes from upstream

Hypcade **v0.3** is an Android arcade adaptation of
[Hypseus Singe 3.0.2](https://github.com/DirtBagXon/hypseus-singe), based on commit
`a16e2521ee3233ef20c44e562008c47f4b4293df`. It includes changes to the emulator
engine as well as a new Android launcher. It is an independent project, not an
official Hypseus Singe release.

Hypcade: **Copyright (C) 2026 Francesco Orabona**.
Francesco Orabona maintains the Android adaptation. Upstream authors retain
their original credits and copyrights.

This document describes the current Android features and engine differences
from the pinned upstream revision. It is organized by area, without release
history. See the [changelog](../CHANGELOG.md) for version summaries. Original
copyright and license notices remain in place.

## External launchers

Both builds use a [shared JSON library](README.md#external-launchers) for game
settings. Both accept the game launch intent by default. Only the launcher
activity is exported. It accepts a game ID, validates the saved configuration
and starts the private emulator process.
Game discovery and direct launch use the same ROM checks as the ROM picker.

## An interface for arcade cabinets

The launcher lets players choose a game and change its options using a joystick
and buttons. It discovers games from their framefiles and scripts, saves settings
automatically, and highlights the selected control. Opening a settings section
scrolls its contents into view. Options unsupported by the selected game or ROM
are hidden, and the help text describes the available controls.
Multiple-choice settings place their label on the left and a separate selector
on the right. New game profiles default to smooth video scaling; saved settings
and imported command-file settings retain their selected behavior.
The ROM selector checks the game folder’s ROM files for the expected names,
sizes and CRC32 values when supplied by the driver. The picker and game launch
share the native ROM definitions, revision selection and file reader.
Driver memory and hardware are initialized when the game launches.
The picker pins a valid framefile Default at the top, then lists the
validated revisions alphabetically by game. Singe remains available for
scripts. The selector marks the active choice and preserves its settings
when reselected. Newly discovered profiles use the same revision names. See
[game selection](README.md#find-and-launch-games).

Directory selection and controller setup are shared by all games. The arcade
build requires a configured controller before allowing play. The setup wizard
asks the player to press each direction and button, with optional assignments
for a second-player start, pause and the game's service menu. The main screen
and About show the app version; Exit closes the launcher, and diagnostic
controls and logs are grouped under Debug.

The ARMv7 arcade build uses the panel's landscape resolution and has no touch
controls or rotation setting. A secondary ARM64 mobile build provides on-screen
controls, including Start 2 and an Options / Service button for Singe, Dragon's
Lair II and Space Ace '91. The Options button sits in the top button row and
passes the original Service switch without adding a button combination. The mobile
build follows window size changes on foldable phones. Users can play with touch controls or a
configured controller; at least one must be available.

Space Ace has separate operator difficulty and skill choices. Operator difficulty
uses the existing DIP switches: increase after three or five consecutive episodes,
at a slow or fast rate. The launcher reads the effective bank settings, saves the
chosen combination per game and preserves unrelated switches. Cadet, Captain and
Ace are saved separately and applied using the original skill input when Start
is pressed. All supported difficulty menus show concrete choices, initialized
from the effective DIP settings or saved EEPROM level. DIP layouts share a
small catalog and a common reader/writer.

European and Italian Dragon’s Lair expose four native operator levels through
upstream `-bank`, with defaults read from their distinct factory switch bytes.
The catalog masks only difficulty bits and preserves other settings. The move
selector follows Euro's global cutoff and level-zero bypass, and Italian's
per-player signed comparison. DLE21 has no difficulty setting, as specified by
its author.

Game Options exposes difficulty for supported games. For Dragon's Lair II US
3.19, a small driver addition uses the existing `-preset` hook for levels 0–4
to set the EEPROM difficulty at startup. It preserves other valid saved
operator data and high scores, and checks the original ROM's checksum before
using this mapping. The launcher reads the saved level when initializing the
choice and refreshes it after a successful session. Other DL2 ROM revisions
keep this control disabled.

The [Lives selector](README.md#video-sound-and-moves) applies after the
operator settings. Classic boards use DIP switches. European boards use
switches for starting lives and suppress counter decrements for unlimited
play. DL2 and Space Ace ’91 adjust the start, continue and life-loss
instructions in the verified program in memory. These overrides leave the
ROM files and saved life settings in EEPROM unchanged.

## Games stay on the SD card

ROMs, videos, audio and scripts are read directly from the selected folder.
Hypcade does not import or duplicate the game library. Small settings, saves
and logs live in private internal storage. Native NVRAM, EEPROM and supported
high-score data persist there across app updates.

Video indexes are checked before gameplay. Missing or invalid indexes are
created beside writable videos, with internal storage as a fallback. Valid
indexes are reused so later scene changes do not have to stop for parsing.
Index files are written through temporary files to avoid replacing a valid
file with an incomplete one.

Bundled graphics, fonts and sounds load directly from the APK, avoiding
a second extracted copy in internal storage. WAV effects are compressed
without changing their audio data and are reused after loading. Identical
bundled WAVs share one APK asset. Filesystem overrides use the original names.

On first discovery, a game's optional `.commands` file supplies its initial
settings and native emulator switches. GUI choices take priority. Rescanning
preserves saved settings, while Android retains control of storage paths,
controller configuration and display geometry. Singe scripts keep their original
asset layout and use private copies for supported writable settings.

## Video decoding and rendering

Hypcade can use Android's hardware MPEG-2 decoder when a suitable codec is
available. Unsupported streams and decoder failures fall back to software.
The software decoder includes ARM NEON acceleration for motion compensation
and parts of the inverse transform, while retaining a portable fallback.
Seeking, frame ordering and game timing remain under the emulator's control.

Video normally draws directly to the OpenGL ES window. Rotation and unusual
crops retain an intermediate rendering path. Decoder and renderer threads
coordinate access to video data, and textures are destroyed on the rendering
thread.

The CRT option uses an adaptation of Greg Hogan's **zfast-crt** shader. Video
and game text receive one GPU CRT pass. ROM-generated text and calculated
moves share the cached-font `draw_singleline_LDP1450()` renderer. Android keeps
three ROM text lines, caches their glyph geometry, and draws each as one SDL
batch. It avoids CPU glyph blits and repeated uploads of the text surface. Hypcade's added score/lives display, FPS counter,
subtitles and cabinet bezels are drawn afterward, without scanlines. The pattern
uses output pixels, so SD and HD videos have the same spacing and scaling does
not blur the scanlines. The output-sized GPU buffer is reused; there is no CPU
readback or separate filtering pass for each text source. CRT-off rendering
keeps the direct path, and unsupported renderers show plain video.

Android video state, cached text, CRT composition, resizing and texture retirement
live in `src/video/video_android.*`. Shared `video.cpp` retains small guarded
hooks. Desktop-only bitmap text, CPU scanlines, the startup splash and the
embedded desktop window icon are excluded from Android compilation; the app
uses its Android icon and always launches without the desktop splash.

The original Dragon’s Lair driver checks for both Z80 startup delay instructions
before applying the F/F2 shortcut. Earlier revisions use those addresses for
other data or code. See [startup behavior](README.md#video-sound-and-moves).

The launcher exposes CRT, smoothing, V-sync and an optional
FPS counter. Hardware MPEG-2 decoding is automatic, with software fallback and
no launcher toggle. Deinterlacing remains available through the native `-blend` switch
in command files. The FPS counter measures presentation rate; for Dragon's Lair
II it also shows the driver's nominal 18.2 fps limit.

## Game assistance and scoreboards

The calculated ROM profiles listed in [the policy results](moves/README.md)
have optional moves and audio cues. The offline tool decodes revision-pinned ROM scene/step tables,
input windows, transitions, score awards and death/scene-exit flags. It derives
separate candidate routes for Max score and Fewest moves, executes the ROM at
maximum speed without media, and independently replays successful full games.
The verification matrix includes all three Space Ace skills and all four
operator difficulty settings. Watch Mode checks additionally model IRQ
publication, Java polling, SDL input delivery and button holds, with varied
queue phases. The tools can run these checks on the laptop and on Android.
The APK identifies ranked rules by ROM scene and step, matching live inputs.
The bundler retains every decoded ROM rule and ranked alternative, including
retry-only scenes absent from sampled winning games. Successful independent
replays retain timing measurements in the host audit rather than defining
runtime coverage. Replay timing arrays are not compiled into the APK.
The selector matches live ROM-loaded controls, windows and outcomes, preserving
conditional inputs and skill-dependent timers. The retained policies remain
available after alternate actions or a lost life. Structural checks reconstruct the
complete ROM inventory and reject missing decoded windows or ranked playable
alternatives. Death, ignored and otherwise non-playable rules remain auditable
with explicit exclusions. A player receives one selected action;
ROM rankings preserve deliberate waiting instead of inserting optional actions.
Shared rule pools use compact 16-bit strategy indices. The running ROM supplies
timers for its current skill, operator setting and in-game difficulty progression;
no separate expanded timing table is loaded for a difficulty level.

After calculating both objectives, the generator applies the one-input
retention rule using ROM room costs and scheduler contracts. It selects
one or both policies according to the certified room-allocation input gap.
The complete calculated rankings and certificates remain in the source audit.
The [ROM policy summary](moves/README.md) lists the packaged sets and calculated
input/score ranges for every supported profile.
The generated Java catalog and native profiles describe the same retained sets;
the build gate rejects a mismatch. Single-policy games show Off / On, while
profiles retaining both objectives offer Off, Max score and Fewest moves. Watch Mode follows the
chosen set, defaulting to Max score when the display is Off. Rankings use inputs
and rewards inside the current scene plus the chosen exit's continuation cost.
Independent ROM decision-DAG and scheduler proofs establish the requested
one-life primary objectives: an attainable smallest input count or highest
score, without probability estimates. Cardinal directions and the action
button are candidates; Space Ace ’91 also requires diagonal directions. Complete rule inventories supply runtime coverage;
successful plays provide separate physical attainment and delivery evidence.
Optimality after arbitrary mistakes/deaths is outside the current proof scope.

European Space Ace uses a relocated scratch/player view and the loaded skill,
score gate and replay context. Space Ace ’91 uses its own indirect-record
selector, current difficulty and bounded score phase. Its Max score policy can
repeat a life-preserving ROM restart before finishing at the score cap. Its
Fewest inputs policy finishes directly. Both adapters read live windows;
Android-only instruction observations track loading and acceptance without
changing CPU registers, memory, emulated cycles or IRQ delivery. ROM CRCs guard
the observation addresses. The European skill menu can acknowledge Watch Start
and confirm the ROM's current menu choice.

Dragon's Lair II US, European and Spanish 3.19 use their own ROM prompts, controlled by the launcher
Off/On setting. Its Watch Mode guidance does not draw a second calculated
label over the native prompt. It has no extra timing-cue option because the video already supplies
cues. Singe games retain their original Lua options menus rather than receiving
a duplicate move system from Hypcade.
Space Ace ’91's native score text and calculated move labels share the font
cache. Having native text does not suppress calculated guidance; DL2 remains
a ROM-derived guidance family.
Calculated DL1 and Space Ace text appears on the same native ready event as
the optional audio cue, without an early visual preview. Android audio and
screen output retain their own physical latency. DL2 prompt configuration
bypasses both ROM assistance gates so Show moves works at all five difficulties.
Each revision is CRC-checked before patching its four prompt-branch bytes.
European 3.19 Philips `D/W` move text is forwarded to the shared native font;
its clear commands clear the prompt. Other games retain their existing Philips
text behavior. All [nine DL2 revisions](README.md#video-sound-and-moves)
support Watch Mode. The six older revisions use CRC-checked, read-only
records and the shared font renderer. They need no generated strategy arrays
or ROM patches.

US 2.11, 3.00 and 3.14 expect a low EEPROM output on chip deselection.
European 3.16 writes a different settings marker from the one its loader
accepts. Android corrects that marker in memory while preserving the other
settings. Watch Mode waits for two credits on US 2.11 and 3.00 and reads
the configured start price on US 3.14 and 3.15.

The DL2 decoder uses the ROM's earliest accepted phase and exclusive closing
frame, including its special and exit input records. It does not wait for the
later cue threshold, which can leave too little time for Android input delivery.
On all nine revisions it follows the ROM's pending treasure
record until the current player's collection flag is set, then resumes the
ordinary move. The decoder reads the existing ROM tables and live item state.
European 3.19 Watch waits until native prompt transmission completes so a short
press cannot expire while the ROM is blocked sending Philips text.

Space Ace Enhancement 1.0 has its own CRC-pinned table extraction, complete
policies and host replay evidence for all three skills and both operator
difficulties. A shared ROM catalog selects the appropriate arrays; aliases
can share one data set. Combining verified game bundles preserves each game's
original replay evidence and source fingerprints. SAE skill selection uses
its operator DIP setting so startup retries cannot lose a skill-button press.

US Dragon's Lair revisions A–F have complete calculated ROM-derived policies;
only the retained Max score rankings are compiled into the APK. Identical
immutable arrays are stored once across revisions;
replay timing evidence remains in the host audit. The host verifier supplies a
PR-7820 adapter for A–C without changing the pinned vendor sources.

European and Italian Dragon’s Lair use a shared fixed-record decoder and compact native
policy with 16-bit targets. A read-only Android hook in the European driver's
50 Hz tick publishes moves and the ROM's credits/lives through the existing
guidance and Watch Mode APIs. Emulated CPU, CTC/DART and VP932 timing remain
unchanged. A revision catalog selects separate ROM-derived pools, sharing
identical arrays. Malformed ROM links remain auditable rather than being
repaired by hand. The host verifier reuses production driver/protocol methods and
independently replays recorded physical inputs; its modeled Android input
cadences do not replace an Android runtime test.

Supported games also offer Watch Mode. It inserts coins until the game's own
credit counter confirms a credit, then retries Player 1 Start until the ROM
signals gameplay. A credit decrease alone does not acknowledge Start. This waits through ROM startup that
ignores early input. Watch Mode then replays the same native move events used
by the move system. During automatic play, ordinary controls are blocked;
Pause and Exit remain available. Dragon's Lair II reads its native move data
for automation while the Show moves setting independently controls visibility.

The optional score/lives and Space Ace skill controls are documented in the
[setup guide](README.md#scores-lives-and-space-ace-skill). Scoreboards reuse the
upstream artwork, painters and cached texture; the Android backend owns layout.
The skill panel uses the renderer's actual output dimensions so its bottom row
stays visible when Android's drawable differs from the launch resolution.
All nine DL2 adapters share the revision-pinned metadata used by the ROM decoder.
The European DL1 revisions share their BCD adapter. European Space Ace reads
its live binary counters, and Space Ace ’91 observes the original CPU’s
initialization of player records on the ROM stack. Guidance can remain Off while
these read-only displays are enabled. Shared formatting validates values and
controls participant visibility.

The Sony/Philips native-text path remains independent of optional scoreboards.
Philips character-page writes retain separate rows and columns, clear/visibility
commands, and high-score cursors. DL2’s recognized move text still controls its
Watch readiness and Show moves setting; score, life and service text are not
filtered as move prompts. Lowercase ROM labels use the shared bitmap font’s
uppercase glyphs. No ROM scoring rule, CPU timing or input window is changed.

A short coin-slot sound confirms a coin-button press;
credit acceptance remains the game's responsibility. Player 2 Start uses the
emulator's existing input and supports alternating play where the game allows it.

Watch Mode uses one Java coin/Start state machine for every supported ROM. It
waits two seconds after native readiness before its first coin, retries coins
until credits increase, and enables automatic moves only after the ROM signals
gameplay. Credit decreases are not used as a substitute for that signal.
The European/Italian state publisher rejects RAM self-test patterns until the
ROM installs its interrupt-return stub, then uses the ROM's match flag to
exclude attract mode. It does not alter the ROM or CPU timing.

The generator checks candidate inputs against simultaneous no-input execution.
Necessary zero-score transitions, including Space Ace's final UP, are retained.
Repeated starts sample randomized screen orders; deliberate input omissions
check recovery after a lost life. These checks apply to the supported ROM
revisions and do not establish every possible input timing or retry context.
One-life optimality instead follows from the separate ROM/DAG bounds and
attaining executions, with the queue qualifications documented in VALIDATION.md.

## Android integration and smaller packages

The app supports Android 7.1, including 7.1.2, and newer. Each game runs in a
separate native process, which exits when the session ends while the launcher
stays open. Emulator time excludes time spent in the background, and held
controls are released on interruption or controller disconnection.

Android-specific file handling distinguishes game files from APK assets and
supports large media files on both 32-bit and 64-bit devices. Platform guards
keep Android changes separate from desktop behavior where practical. A lost
graphics device currently ends the game cleanly; relaunching recreates it.

The build retains SDL for rendering, sound, input and lifecycle integration.
Both Android flavors build SDL with OpenSL ES as their only device audio backend.
The Android launcher uses SDL input and the virtual laserdisc player. ManyMouse
and the desktop no-video player modes are excluded from the APK.
It uses optimized native code, link-time optimization, Java code shrinking and
resource shrinking. Separate APKs contain only the ABI and interface appropriate
to their target. Unused MIDI synthesis and its SoundFont, CPU-test ROM assets,
optional media formats and unsupported desktop hardware backends are excluded.
Their source notices remain preserved where applicable.

## Tools, artwork and attribution

The Android build, packaging tools, automated checks and synthetic media fixtures
are additions to the upstream project. The offline move generator runs game
logic faster than real time without decoding videos. It includes an attributed
GPL-3.0-or-later subset of **Jeff Nyman's laser-vault**, pinned to revision
`1f12c84dfabf3c8e5d028c8804b2f96678c798fa`; its notices and source provenance are
kept in [tools/offline-moves/vendor](../tools/offline-moves/vendor/).

Hypcade has its own cabinet-and-laserdisc logo, Android icons and TV banner.
Its prompt and provenance are in [android/artwork](artwork/).

Development used **GPT-6 family and Codex** extensively for implementation,
refactoring, debugging, builds, tests and documentation. Francesco Orabona
provides requirements, review and feedback. See the
[AI-assistance disclosure](../README.md#ai-assisted-development).

Hypseus Singe, Hypseus, Daphne and Singe remain the foundation of the emulator.
The NEON decoder work preserves libmpeg2's notices; the CRT shader retains its
attribution to Greg Hogan. The CC0 coin sound is credited to bassmosphere.
Dependencies keep their own licenses.

See [NOTICE](../NOTICE), [LICENSE](../LICENSE) and
[third-party notices](THIRD_PARTY_NOTICES.md) for credits and licensing.
Full license texts remain in the repository and the external release notices,
rather than inside the APK. APK redistribution must include access to the
matching complete corresponding source, not merely unchanged upstream code.

For setup and building, read the [Android guide](README.md). The
[validation record](VALIDATION.md) distinguishes executed checks,
user-reported results and remaining gaps; the feature summary above is not a
claim of complete game or hardware validation.
