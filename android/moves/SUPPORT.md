# Move support and scores

These are the **lowest and highest scores observed** in successful one-life
replays following the APK’s hints. Room selection and input timing can change
the score even when every move is correct. A single number means all recorded
scores agreed or only one run was available. Other runs can fall outside these
ranges.

Levels are operator difficulty settings. A dash means the strategy is unavailable.
Games with only an Off / On switch use Max score when enabled, except for
Dragon’s Lair II, which has its own prompts.

## Dragon’s Lair

| Revision | ROM IDs | Max score | Fewest moves |
| --- | --- | --- | --- |
| F2 | `lair` | Levels 0–1 · 326,248<br>Levels 2–3 · 326,619 | — |
| A | `lair_a` | Level 0 · 306,880–347,311<br>Level 1 · 338,820–351,777<br>Level 2 · 305,907–349,090<br>Level 3 · 318,905–350,839 | — |
| B, C | `lair_b`, `lair_c` | Level 0 · 306,880–347,311<br>Level 1 · 338,820–351,777<br>Level 2 · 326,248–337,506<br>Level 3 · 298,529–348,028 | — |
| D | `lair_d` | Level 0 · 322,281–343,554<br>Level 1 · 350,638–355,017<br>Level 2 · 280,470–306,438<br>Level 3 · 323,830–355,018 | — |
| E, F | `lair_e`, `lair_f` | Levels 0–1 · 326,248<br>Level 2 · 326,248–326,619<br>Level 3 · 325,869–326,619 | — |
| Serial no. 1, early revision | `lair_n1`, `lair_x` | Levels 0–1 · 319,918<br>Levels 2–3 · 319,918–320,289 | — |
| European, European D2 | `laireuro`, `lair_d2` | 202,599 | — |
| Italian | `lair_ita` | 68,599–79,400 | — |
| Enhanced 1.1 | `dle11` | Level 0 · 328,648<br>Level 1 · 319,089<br>Level 2 · 321,013–322,802<br>Level 3 · 323,427–330,436 | Level 0 · 311,982<br>Level 1 · 318,594<br>Level 2 · 319,768–320,518<br>Level 3 · 318,579–319,167 |
| Enhanced 2.0, 2.1 | `dle20`, `dle21` | 333,333 | 314,457 |

## Space Ace

| Revision | ROM IDs | Max score | Fewest moves |
| --- | --- | --- | --- |
| A, A2, A3 | `ace_a`, `ace_a2`, `ace` | Cadet 257,784<br>Captain 289,102<br>Ace 374,338 | Cadet 185,686<br>Captain 213,098<br>Ace 213,092 |
| European | `aceeuro` | Cadet 257,784<br>Captain 288,502<br>Ace 374,338 | Cadet 185,686<br>Captain 213,098<br>Ace 215,092 |
| Enhanced | `sae` | Cadet Level 0 · 318,706–319,498<br>Cadet Level 1 · 319,498<br>Captain 366,836<br>Ace 398,412 | Cadet 150,396<br>Captain 179,410<br>Ace 188,112 |
| ’91 US, European | `ace91`, `ace91_euro` | 1,000 | 298 |

Space Ace ’91 requires diagonal inputs. Its Max score strategy uses a restart
that preserves the player’s life. The other games use cardinal directions and
the action button.

## Dragon’s Lair II

| Revision | ROM ID | Move display | Watch Mode score |
| --- | --- | --- | --- |
| US 2.11 | `lair2_211` | ROM-derived labels | 1,599–1,600 |
| US 3.00 | `lair2_300` | ROM-derived labels | 1,598–1,599 |
| US 3.14 | `lair2_314` | ROM-derived labels | Default · 1,597–1,598<br>Level 4 · 1,646 |
| US 3.15 | `lair2_315` | ROM-derived labels | Default · 1,597<br>Level 4 · 1,647 |
| US 3.18 | `lair2_318` | ROM-derived labels | Default · 1,598<br>Level 4 · 1,647 |
| European 3.16 | `lair2_316_euro` | ROM-derived labels | Default · 1,617<br>Level 4 · 1,664 |
| US 3.19 | `lair2` | Native prompts | Levels 0–3 · 1,598<br>Level 4 · 1,646–1,647 |
| European 3.19 | `lair2_319_euro` | Native prompts | Levels 0–3 · 1,495–1,496<br>Level 4 · 1,542–1,544 |
| Spanish 3.19 | `lair2_319_span` | Native prompts | Levels 0–3 · 1,598<br>Level 4 · 1,646–1,648 |

Watch Mode follows the [ROM-derived labels](verification/dl2/rom-derived-watch-host.json)
on earlier revisions and the [native prompts](verification/dl2/native-hint-watch.json)
on 3.19. Default means a fresh game with no saved operator settings.
The separate
[offline score experiments](../../tools/offline-moves/README.md#dl2-one-life-scores)
include extra taps, hidden prompts or deliberate stage repeats.

## Replay sources

Dragon’s Lair and Space Ace scores come from the [Watch Mode tests](../VALIDATION.md#watch-mode-matrices),
[additional ROM replays](verification/rom-policy-plays.json) and
[revision E and F](verification/late-attained-ranges.json)
[timing tests](verification/counted-attained-ranges.json). Only strategies
available in the APK are included. See [policy results](README.md) for
attainable maxima and bounds beyond these samples.
