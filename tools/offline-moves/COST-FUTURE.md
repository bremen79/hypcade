# Cost plus continuation: strategy tools

All ROM profiles are defined in [rom_registry.py](rom_registry.py). The shared
source bundle is [`android/moves/strategies/`](../../android/moves/strategies/);
its manifest lists calculated profiles and source/output fingerprints.
Per-profile JSONs keep complete rankings and certificates. Engine-specific
proofs and decoded inventories are under `proofs/`. No ROM payloads are included.
[The results](../../android/moves/README.md) list all input/score ranges.

## Criteria and calculation

Optimize a surviving, one-life initial game. Fewest inputs must have a physically
attainable path with the smallest accepted-command count; Max score must have
one with the highest score. No probabilities or expectations are calculated.
The common generator defaults to each ROM's control requirements and exposes
`--no-diagonals` / `--allow-diagonals`. Space Ace ’91 requires diagonals.

Calculate both objectives before deciding retention. Keep every ranked surviving
alternative, necessary zero-score actions and decoded inventories of excluded,
death and ignored windows. Sampling never defines coverage. Functional recovery
does not establish global optimality after arbitrary mistakes or deaths.

Scene calculation adds local input/reward cost to each chosen exit's solved
continuation. Independent graph solves check objective and tie-break values.
US room schedulers and European queue contracts establish when a common suffix
cancels. Early Space Ace accounts for consumed queue/history aliases; European
Space Ace uses its relocated RAM and record layout. SAE retains its score gate
and descriptor identity. Space Ace ’91 uses exact shortest-input potentials and
a bounded score state: a life-preserving restart can accumulate points to the
ROM's cap before a final surviving completion. Its model permits that cycle.

## Policy retention

`policy_retention.py` runs after complete calculation. Max score replaces Fewest
inputs when a ROM contract certifies at most one extra accepted input for
corresponding room allocations. This compares corresponding allocations, not
unrelated randomized plays. Equal input potentials also satisfy the rule.
Missing contracts conservatively retain both objectives.

Schema 8 keeps every calculated profile together. `rom_moves.inc` and
`euro_rom_moves.inc` contain both calculated objectives for host verification.
[delivery.json](../../android/moves/strategies/delivery.json) separately selects
APK publication. The retained publication outputs are `arcade_moves.inc`,
`arcade_euro_moves.inc`, `arcade_i86_moves.inc` and `MovePolicyCatalog.java`; only these are copied to
the JNI/Java source locations. Unretained indices and unused rules are pruned.
Single-policy native profiles map either selection to Max score, and the UI
shows Off / On. The current publication selection includes every calculated profile. A
cardinal-only Space Ace ’91 audit keeps its negative certificate but excludes
that impossible control mode from APK publication.

## Rebuild and check

See the [tool guide](README.md) for common generation, proof and original-CPU
replay commands. All commands accept the same bundle layout. The common
video-less entry point dispatches by engine family, runs sequentially and avoids
testing identical effective policies twice. Family-specific backends expose
skill, difficulty and input-phase controls for bounded investigations.

`verify_cost_runtime.py --roms` reconstructs every profile from pinned ROMs and
compares full inventories, contexts and ranked alternatives. Without ROMs it
checks saved independent certificates and source/output fingerprints. The
[Android build gate](../../android/tests/test_bundled_moves.py) additionally
requires JNI includes and the Java catalog to match the publication outputs.
`--apk FILE` checks retained native rule pools and strategy indices.

`audit_schedulers.py` provides original-CPU scheduler audits for its documented
families; `audit_dl1_rules.py`, `audit_ace_aliases.py`,
`audit_european_ace.py` and `audit_ace91.py` cover their specific ROM rules.
`optimality.py` composes the common registry's initial objective bounds;
its classic/Space Ace stored-witness replay options target those fixture sets.
With `--production-guidance`, the Space Ace ’91 and European Space Ace backends
exercise the APK selectors and read-only record observations.
The common `verify_rom_policies.py` executes generated policies in the original
CPU/player and independently replays physical inputs in a fresh machine.

A bound becomes a proven optimum when an original-ROM execution attains it.
European/Italian room policies are optimal conditional on the constructed
queue. The [Italian replays](../../android/moves/verification/dl1-range-replays.json)
verify that the ROM can generate queues attaining each pool bound. Separate
metric extrema need not occur in the same run. Current proof and runtime scope
are maintained in [VALIDATION.md](../../android/VALIDATION.md).

After checks, update the complete source bundle. Publish its retained JNI
includes and Java catalog together when changing APK delivery. Do not package
graphs, decoded inventories, proof inputs or sampled timing tables. Guidance
reads current accepted windows and difficulty adjustments from the live ROM.
Android Watch harnesses and installed-APK plays are distinct checks; see
[WATCH-VERIFY.md](WATCH-VERIFY.md).

## Results and reusable tools

The canonical ranges are in
[`one-life-ranges.json`](../../android/moves/verification/one-life-ranges.json).
After updating them, run `render_results.py` to refresh the common results
README and CSV; `render_results.py --check` detects stale rendered documents.
Keep numerical results in that dataset and validation evidence in its linked
reports rather than duplicating them in generation instructions.

| Location | Responsibility |
| --- | --- |
| `rom_registry.py` | All revision pins, engine families and layout traits |
| `rom_tables.py`, `euro_tables.py`, `ace91_rules.py` | Compact, fixed-record and i86 inventories |
| `cine_rules.py`, `ace_rules.py`, `sae_rules.py`, `euro_optimality.py` | Source-addressed transitions, rewards and contexts |
| `rom_proof.py`, `scene_strategies.py`, `dl1_exit_strategies.py` | Graph checks and local cost plus continuation |
| `rom_kernel.*`, `i86_rom_kernel.*`, `vendor/`, `board_adapter.c` | Original CPU/player and bounded routine audits |
| `verify_rom_policies.py`, family backends | Sequential original-machine games and independent physical replays |
| `proof-inputs/` | Original-CPU schedules and scheduler certificates |
| `future_roms/` | Optional analysis not needed by the current generator |

New revisions need validated pins, layouts and scheduler contracts. Collapse
contexts only when their objective-relevant futures are equivalent. Reject
unresolved destinations; classify surviving cycles explicitly instead of
assuming that every game has a DAG. Closed automatic loops have no winning
continuation. The older local-search pipeline is not required.
