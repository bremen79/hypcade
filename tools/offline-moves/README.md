# Offline arcade strategy tools

All calculated ROM profiles share one revision-pinned [registry](rom_registry.py),
[source bundle](../../android/moves/strategies/) and generation/proof pipeline.
Engine families select the appropriate decoder; revisions are not divided into
separate old/new collections. The [ROM results](../../android/moves/README.md)
list every profile, retained policy and input/score range. DL2 reads its own
ROM moves at runtime. Commercial ROMs and media are not included.

```bash
python3 tools/offline-moves/cost_runtime.py \
  --roms /path/to/roms --output local-tools/cost-future-candidate
python3 tools/offline-moves/verify_cost_runtime.py \
  --bundle-dir local-tools/cost-future-candidate --roms /path/to/roms
python3 tools/offline-moves/verify_rom_policies.py \
  --roms /path/to/roms --candidate local-tools/cost-future-candidate \
  --game lair --output local-tools/rom-plays
python3 android/tests/test_bundled_moves.py
```

Generation calculates scene cost plus the chosen exit's continuation cost.
Both objectives are calculated before policy retention. `--game` can select any
registered profile; omit it to calculate all profiles. Control restrictions are
explicit: `--no-diagonals` or `--allow-diagonals`. Without either flag, the common
generator uses each ROM's control requirements. Space Ace ’91 requires diagonals;
cardinal-only calculation records that no surviving completion exists.

The proof checker verifies complete inventories, ranked alternatives,
independent graph certificates and source/output fingerprints. With `--roms`,
it reconstructs every profile from its pinned ROMs. The video-less verifier
executes the original CPU/player and independently replays physical inputs;
without `--game` it runs all profiles in the candidate sequentially. It skips
identical effective policies. Add `--production-guidance` to exercise the APK
adapters for European Space Ace and Space Ace ’91. Python 3.9+ is required; native checks also need
C/C++ compilers, zlib development headers and, for the i86 driver, an installed
JDK. Host checks do not need video files, Android SDK or an Android emulator.
Keep scratch output under ignored `local-tools/` and use one native worker.

Use the ZIP names listed in the registry. Chip sizes and CRCs are validated;
unknown revisions are rejected. Split ZIPs need their matching parent beside
them. The source bundle contains complete calculated policies for every profile;
[delivery.json](../../android/moves/strategies/delivery.json) separately selects
which profiles enter the APK. This selection does not change calculation or
verification. See [COST-FUTURE.md](COST-FUTURE.md) for publication details.

## Player timing and score replays

The [playback records](../../android/moves/verification/playback.json) cover the
score endpoints for the strategies retained in the APK. Each row describes one
winning play. The [validation notes](../../android/VALIDATION.md#rom-policies-and-optimality)
explain what can be inferred from the timing model.

Use a separate output directory per command. The Cine verifier accepts
`--game`, `--skill`, `--difficulty` and `--mode` to replay a subset.

```sh
tools=tools/offline-moves
roms=/path/to/roms
bundle=android/moves/strategies
python3 "$tools/verify_cine_policies.py" --playback-clock --roms "$roms" \
  --candidate "$bundle" --output local-tools/playback/cine
python3 "$tools/verify_european_ace.py" --production-guidance --playback-clock \
  --roms "$roms" --candidate "$bundle" --output local-tools/playback/aceeuro
for game in ace91 ace91_euro; do
  python3 "$tools/verify_ace91.py" --production-guidance --game "$game" \
    --roms "$roms" --candidate "$bundle" --output "local-tools/playback/$game"
done
for game in laireuro lair_d2; do
  python3 "$tools/verify_euro_policies.py" --playback-clock --game "$game" \
    --roms "$roms" --candidate "$bundle" --phase 0 --output "local-tools/playback/$game"
done
```

For `lair_ita`, use the same European Dragon’s Lair command with `--phase 7`
and pass each distinct `opening_ms` sequence after `--opening-ms`. One opening
checks all four levels. Compare each European and ’91 report with its recorded
score and accepted input count. The quick coverage check in
`test_policy_retention.py` requires no ROMs.

## Dragon’s Lair one-life replays

For a quick check of the A–D endpoints, run
`python3 -m unittest discover -s tools/offline-moves -p test_dl1_allocation.py`.
This checks the recorded results and [shared replays](US-DL1-ALLOCATION.md#shared-replays)
without running a game.

To reproduce the Cine range schedules, build once and replay them sequentially.
Omit the game and difficulty filters to check the full set.

```sh
python3 tools/offline-moves/verify_cine_policies.py --ranges \
  --roms /path/to/roms --candidate android/moves/strategies \
  --game lair_a --difficulty 0 --output local-tools/dl1-ranges
```

The [Enhanced replay records](../../android/moves/verification/enhanced-plays.json)
and [range replays](../../android/moves/verification/dl1-range-replays.json)
give delays in 8 ms polls for each one-based press attempt. Omit delays for
normal Watch timing. The delays apply only to host verification.
For range replays, use `--calculated` to include policies omitted from the APK.
Pass the recorded `--start-delay` in seconds and `--input-phase` in milliseconds.
Check the score, accepted commands and final state hash against the record.

```sh
python3 tools/offline-moves/verify_counted_watch.py --rom /path/to/dle11.zip \
  --game dle11 --difficulty 2 --mode 1 --delay-polls 5 12 --delay-polls 15 4 \
  --output local-tools/dle11-replay
```

For Italian Dragon’s Lair, pass the `opening_ms` array from an Italian range
replay to `verify_euro_policies.py` as `--opening-ms` followed by its values.
The first time is Start and the rest are coin presses, all measured from boot.
Use `--roms /path/to/roms --candidate android/moves/strategies --game lair_ita
--phase 0 --output local-tools/italian-replay` to check all four levels.
The emulator constructs the queue itself.

## DL2 runtime moves

DL2 has no generated policy tables. Display selections and Watch
availability are listed in the [Android guide](../../android/README.md#video-sound-and-moves).
The video-less runner accepts any of the nine upstream-supported ZIPs by CRC,
regardless of the archive's chip filename:

```bash
python3 tools/offline-moves/verify_dl2_watch.py \
  --rom /path/to/roms/lair2_319_euro.zip --output local-tools/dl2-native \
  --level 0 --seek-ms 17 --input-phase 8 --check-prompts
python3 android/tests/test_arcade_guidance.py --dl2-roms /path/to/roms
```

The first command executes the original CPU, driver and Sony/Philips protocol
with the production Java controller. `--max-game-ms` bounds simulated time;
operator settings are revision-specific. Use `--level -1` to test first launch
with a blank EEPROM. `--check-prompts` observes native player text
for 3.19 or the production renderer's ready controls for older revisions.
For native hints it also compares the decoded direction with each displayed
English or Spanish prompt, including treasure choices.

The second command checks all nine ROM identities, original loader/count-guard
instruction operands, complete move inventories, live-window decoding and
unknown-ROM refusal. It verifies exact four-byte Off/On patches for 3.19 and
read-only guidance for older ROMs. No DL2 strategy tables enter the APK. Commercial ROMs remain private.
Current results and limitations are in [VALIDATION.md](../../android/VALIDATION.md).

### DL2 one-life scores

```bash
python3 tools/offline-moves/dl2_scores.py --roms /path/to/roms --output local-tools/dl2-scores
```

Use ZIPs named by ROM ID. Add `--game lair2_318` to select a revision and
`--verify` to run the video-less player sequentially and produce
[one-life-scores.json](../../android/moves/verification/dl2/one-life-scores.json).
The default only computes candidate routes and first-frame ceilings.

Use `--input-ranges` instead of `--verify` to regenerate
[input-ranges.json](../../android/moves/verification/dl2/input-ranges.json).
The two plays at each operator level use the same ROM, prompts, startup,
input phase and 59.94 Hz field clock. A seek completes at the next player
update, with no added latency. The host does not decode a video file.

The score player checks each direction against the live hint. It polls
every 17 ms. Early play waits 34 ms after observing an open window
(119 ms on European 3.19). Late play uses the same minimum delay, then
waits until at most three frames remain on Sony or five on Philips.
Treasure presses keep the early timing in both runs. A valid run requires
313 presses, 11 treasures, the final record and no life lost. The two
scores are samples. The controller can anticipate the moves and time
presses more precisely than someone reacting to the screen.

The ROM awards 999 raw units per eligible treasure and
`close - processed frame + 1` per scored ordinary input. The solver tracks
the difficulty counter through each stage and merges mirrored stages with
the same outgoing counter. A single pass has 302 ordinary inputs and 11
treasures. On revisions that allow a death-free retry, the player defers the
last two treasures and repeats the 50-input stage until the final pass.
Retries pay for ordinary moves but give no treasure bonuses. The player
adjusts delays using the live score and remaining window widths. The estimated
polling loss only selects a candidate. Proof requires completing the final
record without losing a life. The harness rejects a run as soon as the life
count drops. The ROM displays the unsigned 16-bit score divided by ten,
so a finishing value of 65,530–65,535 proves a maximum of 6,553.

US and European 3.19 gate retries on a flag set when a life is lost.
The solver checks both mirror layouts and splits playback at stage seeks
and treasure pickups. Missing a pickup costs 999 raw units, more than the
entire gap between either replay and its ideal first-frame ceiling.
Levels 0–3 also have a lower ideal ceiling than either winning replay.

[The polling model](dl2_polling.py) uses 29.97 fps and a 54,945 µs timer.
It grants every playback segment its best of 200 possible millisecond
rounding phases. It accounts for separate replies to close the previous
window, finish its clip and process the next input. The serial timing
assumptions come from video-less player traces.

* Sony starts playback 4 ms after the timer interrupt. The model allows a
  query at either 0 or 1 ms after each tick for scoring. It relaxes the choice
  independently for each frame boundary.
* Philips starts playback at 3 ms and queries at 7 ms every second tick.
  Showing and clearing hints take an extra tick. The model also allows
  either phase after the first prompt in each segment.

With a fixed 17 ms seek, the US witness delays two pickups and repeats six switches between moves.
These extra taps affect polling and earn no direct points. The report counts
them separately from the 313 required presses. The European witness uses
the ordinary presses with prompts disabled.

`first_frame_raw` assumes every opening is visible. `first_observed_raw`
uses the first frame the controller saw for each move in a particular run.
`polling_limit_attained` compares the finishing score with the modeled upper
limit after integer division by ten. This is conditional on the schedules
above. Both revisions exceed that limit under a different playback clock.
`maximum_proven` is reserved for the unconditional 16-bit limit.

For US and European 3.19, `--verify` also replays a fixed list of simulated
seek times from `VBLANK_SEEKS` in [dl2_scores.py](dl2_scores.py). These
`vblank` runs model the 59.94 Hz field counter in
[ldp::pre_think](../../src/ldp-out/ldp.cpp) at normal speed. Both use level 4,
prompts off and 313 presses. The US player retries one disc seek without
repeating a stage. The chosen latencies reach several seconds. The
`clock: vblank` entries in the one-life score file preserve these experiments.
They are excluded from the one-pass ranges because the delay schedule was
chosen to raise the score.

The score player uses ordinary switches independently of APK Watch Mode.
It shares the [Android driver’s EEPROM handling](../../android/MODIFICATIONS.md) with the Watch harness.

## Criteria and proof scope

Fewest inputs and Max score optimize the possibility of attaining their primary
extreme in a surviving initial game. No probability estimates are needed.
Global optimality after arbitrary mistakes/deaths is outside the current scope.
Complete decoded inventories and ranked surviving alternatives define coverage;
sampled routes do not. Required zero-score actions remain present. A relaxed
graph bound needs physical attainment to establish an attainable optimum.

Runtime priorities use descriptor identities and timings from the running ROM,
including current difficulty. Compact/European room models use independent DAG
checks. Space Ace ’91 uses shortest-input potentials and a bounded score state
for its life-preserving restart; it must not be forced into a DAG model.

Current results and evidence are in [VALIDATION.md](../../android/VALIDATION.md).
[WATCH-VERIFY.md](WATCH-VERIFY.md) distinguishes original-CPU physical replay,
modeled delivery and Java/JNI harnesses from Android runtime tests. Optional
analysis that is not needed by current profiles remains in
[future_roms/](future_roms/README.md).

## ROM rules and reusable analysis

* [ROM record layouts](ROM-EXPORT.md)
* [Decision-DAG reduction and Bellman verification](DAG-OPTIMIZER.md)
* [Executable SAE rules](SAE-RULES.md)
* [US selector allocation](US-DL1-ALLOCATION.md)
* [DLE21 scheduler certificate](DLE-SCHEDULER.md)
* [Composition, retention and publication](COST-FUTURE.md)

The original CPU/player subset is from Jeff Nyman's GPL-3.0-or-later
laser-vault, pinned at `1f12c84dfabf3c8e5d028c8804b2f96678c798fa`.
Preserve its source notices and provenance in `vendor/`. Android additions
retain their GPL-3.0-or-later notices.
