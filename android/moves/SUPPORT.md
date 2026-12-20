# Move support and scores

The Dragon’s Lair and Space Ace tables show scores a player can reach in
theory on one life. The [replays](verification/playback.json) use ordinary
controls and allow precise timing. Room selection can change the score even
when every move is correct. Dragon’s Lair II lists automatic play separately.

Levels are operator difficulty settings. A dash means the strategy is unavailable.
Games with only an Off / On switch use Max score when enabled, except for
Dragon’s Lair II, which has its own prompts.

## Dragon’s Lair

| Revision | ROM IDs | Max score | Fewest moves |
| --- | --- | --- | --- |
| F2 | `lair` | Levels 0–1 · 326,248<br>Level 2 · 326,248–326,619<br>Level 3 · 325,869–326,619 | — |
| A | `lair_a` | Levels 0–1 · 254,712–377,011<br>Level 2 · 274,243–365,156<br>Level 3 · 273,864–365,156 | — |
| B, C, D | `lair_b`, `lair_c`, `lair_d` | Levels 0–1 · 254,712–377,011<br>Level 2 · 268,782–365,651<br>Level 3 · 268,403–365,156 | — |
| E, F | `lair_e`, `lair_f` | Levels 0–1 · 326,248<br>Level 2 · 326,248–326,619<br>Level 3 · 325,869–326,619 | — |
| Serial no. 1, early revision | `lair_n1`, `lair_x` | Levels 0–1 · 319,918<br>Levels 2–3 · 319,918–320,289 | — |
| European, European D2 | `laireuro`, `lair_d2` | 202,599 | — |
| Italian | `lair_ita` | 53,549–97,650 | — |
| Enhanced 1.1 | `dle11` | Level 0 · 328,648<br>Level 1 · 319,089<br>Level 2 · 320,642–322,802<br>Level 3 · 320,642–330,436 | Level 0 · 311,982<br>Level 1 · 318,594<br>Level 2 · 319,768–321,928<br>Level 3 · 317,829–324,592 |
| Enhanced 2.0, 2.1 | `dle20`, `dle21` | 333,333 | 314,457 |

## Space Ace

| Revision | ROM IDs | Max score | Fewest moves |
| --- | --- | --- | --- |
| A, A2, A3 | `ace_a`, `ace_a2`, `ace` | Cadet 257,784<br>Captain 289,102<br>Ace 374,338 | Cadet 185,686<br>Captain 213,098<br>Ace 213,092 |
| European | `aceeuro` | Cadet 257,784<br>Captain 288,502<br>Ace 374,338 | Cadet 185,686<br>Captain 213,098<br>Ace 215,092 |
| Enhanced | `sae` | Cadet 318,706–319,498<br>Captain 366,836<br>Ace 398,412 | Cadet 150,396<br>Captain 179,410<br>Ace 188,112 |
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
See [one-life score ranges](README.md#dragons-lair-ii) for early and late
presses at each operator level and separate scores with stage repeats.

See [policy results](README.md) for the full tables and
[validation](../VALIDATION.md#rom-policies-and-optimality) for the timing assumptions.
