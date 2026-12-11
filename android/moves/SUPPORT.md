# Move support and maximum scores

These are the move strategies available in the APK. Max score aims for the
highest attainable score; Fewest moves aims for the fewest accepted inputs.
Scores below describe surviving one-life play. Settings and room order can
change the result. `?` means the maximum has not been established; parentheses
mark an upper bound whose attainment is unknown. A dash means the strategy
is unavailable in the APK.

| Game / revision | ROM IDs | Max score strategy: maximum score | Fewest moves strategy: maximum score |
| --- | --- | --- | --- |
| Dragon’s Lair F2, E, F | `lair`, `lair_e`, `lair_f` | Levels 0–1: 326,248; 2–3: 326,619 | — |
| Dragon’s Lair A | `lair_a` | Levels 0–1: 377,011; 2–3: 365,156 | — |
| Dragon’s Lair B, C, D | `lair_b`, `lair_c`, `lair_d` | Levels 0–1: 377,011; 2: 365,651; 3: 365,156 | — |
| Dragon’s Lair serial no. 1, early revision | `lair_n1`, `lair_x` | Levels 0–1: 319,918; 2–3: 320,289 | — |
| Dragon’s Lair European, European D2 | `laireuro`, `lair_d2` | 202,599 | — |
| Dragon’s Lair Italian | `lair_ita` | ? | — |
| Dragon’s Lair Enhanced 2.1 | `dle21` | 333,333 | 314,457 |
| Space Ace A, A2, A3 | `ace_a`, `ace_a2`, `ace` | Cadet: 257,784; Captain: 289,102; Ace: 374,338 | Cadet: 185,686; Captain: 213,098; Ace: 213,092 |
| Space Ace European | `aceeuro` | Cadet: 257,784; Captain: 288,502; Ace: 374,338 | Cadet: 185,686; Captain: 213,098; Ace: 215,092 |
| Space Ace Enhanced | `sae` | Cadet: 319,498; Captain: 366,836; Ace: 398,412 | Cadet: 150,396; Captain: 179,410; Ace: 188,112 |
| Space Ace ’91 US, European | `ace91`, `ace91_euro` | 1,000 | 298 |

Operator levels are the ROM’s difficulty settings. Space Ace scores apply to all supported
operator levels. Italian guidance is optimal for the queue chosen by the ROM,
but its overall maximum is unknown. Space Ace ’91 reaches its score cap through
a restart that preserves the player’s life.

Calculated guidance uses cardinal directions and the action button.
Space Ace ’91 also requires diagonals. Max score is the only packaged strategy
when Fewest moves would save at most one input. Hints follow the running ROM’s
timing and skill/difficulty.

Dragon’s Lair II uses its own move records, with an Off / On selector.

| Revision | ROM ID | Move display | Highest score in Watch Mode tests |
| --- | --- | --- | --- |
| US 2.11 | `lair2_211` | ROM-derived labels | ? |
| US 3.00 | `lair2_300` | ROM-derived labels | ? |
| US 3.14 | `lair2_314` | ROM-derived labels | ? |
| US 3.15 | `lair2_315` | ROM-derived labels | ? |
| US 3.18 | `lair2_318` | ROM-derived labels | ? |
| European 3.16 | `lair2_316_euro` | ROM-derived labels | ? |
| US 3.19 | `lair2` | Native prompts | Levels 0–3: 1,598 · Level 4: 1,647 |
| European 3.19 | `lair2_319_euro` | Native prompts | Levels 0–3: 1,496 · Level 4: 1,544 |
| Spanish 3.19 | `lair2_319_span` | Native prompts | Levels 0–3: 1,598 · Level 4: 1,648 |

DL2 hints do not select between score and input-count strategies. Watch Mode
is available for US, European and Spanish 3.19. Other DL2 revisions provide hints for
manual play. The 3.19 scores are the highest reached in
[45 one-life replays](verification/dl2/native-hint-watch.json). Earlier inputs
can earn more points, so the absolute maxima remain unknown.

See the [policy results](README.md) for setting-specific score/input ranges and
proof scope, and [validation](../VALIDATION.md) for execution coverage.
