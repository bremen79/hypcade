# ROM policy results

The strategy tables cover 22 Dragon’s Lair and Space Ace ROM profiles and 228 combinations of ROM, skill, difficulty and strategy. See the [one-life results](verification/one-life-ranges.json) ([CSV](verification/one-life-ranges.csv)) and [strategy files](strategies/).

[Dragon’s Lair](#dragons-lair) · [Space Ace](#space-ace) · [Dragon’s Lair II](#dragons-lair-ii)

## Calculated and packaged guidance

Both objectives are calculated for every profile. Max score alone is retained when it needs at most one extra accepted input for corresponding room allocations. See [the retention contract](../../tools/offline-moves/COST-FUTURE.md#policy-retention). APK publication is selected separately in [delivery.json](strategies/delivery.json); it does not change the calculation or proof path.

Published single-policy profiles offer Off / On; profiles with both policies offer Off / Max score / Fewest moves. On means Max score. With guidance Off, Watch Mode uses Max score while hiding guidance. Timings come from the running ROM and its current skill/difficulty.

## Reading the ranges

Each range shows the minimum and maximum for one strategy. A single number means both are equal. The score and input count can reach their extremes on different plays.

For Dragon’s Lair and Space Ace, [player-input replays](verification/playback.json) reached both score endpoints for each strategy offered in the APK. This assumes precise timing. Watch Mode uses its own timing and may produce a narrower range.

Inputs are accepted commands, excluding coins, Start and ignored pulses. Cardinal directions and the action button are used except for the two Space Ace ’91 profiles, which require diagonals. The scripts expose `--no-diagonals` / `--allow-diagonals`; the common generator defaults to the ROM’s control requirements.

A strategy is optimal if it can reach its target without losing a life. Room order and input timing can change the result. The [verification](../VALIDATION.md#rom-policies-and-optimality) covers one-life play and excludes recovery after mistakes or deaths.

The (∞) symbol means a scoring sequence can be repeated without losing a life. The number beside it is the highest score the ROM can display.

## Dragon’s Lair

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Retained calculated policies</th><th scope="col">Published in APK</th></tr></thead>
<tbody>
<tr><td><code>lair</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_a</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_b</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_c</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_d</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_e</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_f</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_n1</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_x</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_d2</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_ita</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>laireuro</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>dle11</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>dle20</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>dle21</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
</tbody>
</table>

### US Dragon’s Lair

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>lair</code></td><td>0–1</td><td>197</td><td>325,753</td><td>326,248</td><td>198</td></tr>
<tr><td><code>lair</code></td><td>2</td><td>197 - 198</td><td>325,753 - 326,124</td><td>326,248 - 326,619</td><td>198 - 199</td></tr>
<tr><td><code>lair</code></td><td>3</td><td>191 - 198</td><td>325,374 - 326,124</td><td>325,869 - 326,619</td><td>192 - 199</td></tr>
<tr><td><code>lair_a</code></td><td>0–1</td><td>173 - 218</td><td>254,217 - 376,516</td><td>254,712 - 377,011</td><td>173 - 219</td></tr>
<tr><td><code>lair_a</code></td><td>2</td><td>185 - 208</td><td>273,748 - 364,661</td><td>274,243 - 365,156</td><td>186 - 209</td></tr>
<tr><td><code>lair_a</code></td><td>3</td><td>179 - 208</td><td>273,369 - 364,661</td><td>273,864 - 365,156</td><td>180 - 209</td></tr>
<tr><td><code>lair_b</code></td><td>0–1</td><td>173 - 218</td><td>254,217 - 376,516</td><td>254,712 - 377,011</td><td>173 - 219</td></tr>
<tr><td><code>lair_b</code></td><td>2</td><td>179 - 211</td><td>268,782 - 365,156</td><td>268,782 - 365,651</td><td>180 - 212</td></tr>
<tr><td><code>lair_b</code></td><td>3</td><td>177 - 208</td><td>268,403 - 364,661</td><td>268,403 - 365,156</td><td>177 - 209</td></tr>
<tr><td><code>lair_c</code></td><td>0–1</td><td>173 - 218</td><td>254,217 - 376,516</td><td>254,712 - 377,011</td><td>173 - 219</td></tr>
<tr><td><code>lair_c</code></td><td>2</td><td>179 - 211</td><td>268,782 - 365,156</td><td>268,782 - 365,651</td><td>180 - 212</td></tr>
<tr><td><code>lair_c</code></td><td>3</td><td>177 - 208</td><td>268,403 - 364,661</td><td>268,403 - 365,156</td><td>177 - 209</td></tr>
<tr><td><code>lair_d</code></td><td>0–1</td><td>173 - 218</td><td>254,217 - 376,516</td><td>254,712 - 377,011</td><td>173 - 219</td></tr>
<tr><td><code>lair_d</code></td><td>2</td><td>179 - 211</td><td>268,782 - 365,156</td><td>268,782 - 365,651</td><td>180 - 212</td></tr>
<tr><td><code>lair_d</code></td><td>3</td><td>177 - 208</td><td>268,403 - 364,661</td><td>268,403 - 365,156</td><td>177 - 209</td></tr>
<tr><td><code>lair_e</code></td><td>0–1</td><td>197</td><td>325,753</td><td>326,248</td><td>198</td></tr>
<tr><td><code>lair_e</code></td><td>2</td><td>197 - 198</td><td>325,753 - 326,124</td><td>326,248 - 326,619</td><td>198 - 199</td></tr>
<tr><td><code>lair_e</code></td><td>3</td><td>191 - 198</td><td>325,374 - 326,124</td><td>325,869 - 326,619</td><td>192 - 199</td></tr>
<tr><td><code>lair_f</code></td><td>0–1</td><td>197</td><td>325,753</td><td>326,248</td><td>198</td></tr>
<tr><td><code>lair_f</code></td><td>2</td><td>197 - 198</td><td>325,753 - 326,124</td><td>326,248 - 326,619</td><td>198 - 199</td></tr>
<tr><td><code>lair_f</code></td><td>3</td><td>191 - 198</td><td>325,374 - 326,124</td><td>325,869 - 326,619</td><td>192 - 199</td></tr>
<tr><td><code>lair_n1</code></td><td>0–1</td><td>192</td><td>319,918</td><td>319,918</td><td>192</td></tr>
<tr><td><code>lair_n1</code></td><td>2–3</td><td>192 - 193</td><td>319,918 - 320,289</td><td>319,918 - 320,289</td><td>192 - 193</td></tr>
<tr><td><code>lair_x</code></td><td>0–1</td><td>192</td><td>319,918</td><td>319,918</td><td>192</td></tr>
<tr><td><code>lair_x</code></td><td>2–3</td><td>192 - 193</td><td>319,918 - 320,289</td><td>319,918 - 320,289</td><td>192 - 193</td></tr>
</tbody>
</table>

Every score and input-count endpoint for revisions A–D was verified on one life. The [replay records](verification/dl1-range-replays.json) and [shared replay proof](../../tools/offline-moves/US-DL1-ALLOCATION.md#shared-replays) cover both strategies at all four difficulty levels.

### European and Italian Dragon’s Lair

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>lair_d2</code></td><td>0–3</td><td>207</td><td>202,599</td><td>202,599</td><td>207</td></tr>
<tr><td><code>lair_ita</code></td><td>0–3</td><td>53 - 91</td><td>53,549 - 97,650</td><td>53,549 - 97,650</td><td>53 - 91</td></tr>
<tr><td><code>laireuro</code></td><td>0–3</td><td>207</td><td>202,599</td><td>202,599</td><td>207</td></tr>
</tbody>
</table>

For Italian Dragon’s Lair, different coin and Start timings produced the room queues that reached each endpoint. The [one-life replays](verification/dl1-range-replays.json) cover all four levels.

### Dragon’s Lair Enhanced

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>dle11</code></td><td>0</td><td>189</td><td>311,982</td><td>328,648</td><td>198</td></tr>
<tr><td><code>dle11</code></td><td>1</td><td>193</td><td>318,594</td><td>319,089</td><td>194</td></tr>
<tr><td><code>dle11</code></td><td>2</td><td>196 - 198</td><td>319,768 - 321,928</td><td>320,642 - 322,802</td><td>198 - 200</td></tr>
<tr><td><code>dle11</code></td><td>3</td><td>192 - 198</td><td>317,829 - 324,592</td><td>320,642 - 330,436</td><td>198 - 200</td></tr>
<tr><td><code>dle20</code></td><td>Fixed</td><td>147</td><td>314,457</td><td>333,333</td><td>155</td></tr>
<tr><td><code>dle21</code></td><td>Fixed</td><td>147</td><td>314,457</td><td>333,333</td><td>155</td></tr>
</tbody>
</table>

## Space Ace

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Retained calculated policies</th><th scope="col">Published in APK</th></tr></thead>
<tbody>
<tr><td><code>ace</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace_a</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace_a2</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>aceeuro</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>sae</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace91</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace91_euro</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
</tbody>
</table>

### Original revisions

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>ace</code></td><td>Cadet · 0–3</td><td>85</td><td>185,686</td><td>257,784</td><td>134</td></tr>
<tr><td><code>ace</code></td><td>Captain · 0–3</td><td>109</td><td>213,098</td><td>289,102</td><td>166</td></tr>
<tr><td><code>ace</code></td><td>Ace · 0–3</td><td>136</td><td>213,092</td><td>374,338</td><td>217</td></tr>
<tr><td><code>ace_a</code></td><td>Cadet · 0–3</td><td>85</td><td>185,686</td><td>257,784</td><td>134</td></tr>
<tr><td><code>ace_a</code></td><td>Captain · 0–3</td><td>109</td><td>213,098</td><td>289,102</td><td>166</td></tr>
<tr><td><code>ace_a</code></td><td>Ace · 0–3</td><td>136</td><td>213,092</td><td>374,338</td><td>217</td></tr>
<tr><td><code>ace_a2</code></td><td>Cadet · 0–3</td><td>85</td><td>185,686</td><td>257,784</td><td>134</td></tr>
<tr><td><code>ace_a2</code></td><td>Captain · 0–3</td><td>109</td><td>213,098</td><td>289,102</td><td>166</td></tr>
<tr><td><code>ace_a2</code></td><td>Ace · 0–3</td><td>136</td><td>213,092</td><td>374,338</td><td>217</td></tr>
<tr><td><code>aceeuro</code></td><td>Cadet · 0–3</td><td>85</td><td>185,686</td><td>257,784</td><td>134</td></tr>
<tr><td><code>aceeuro</code></td><td>Captain · 0–3</td><td>111</td><td>213,098</td><td>288,502</td><td>167</td></tr>
<tr><td><code>aceeuro</code></td><td>Ace · 0–3</td><td>140</td><td>215,092</td><td>374,338</td><td>220</td></tr>
</tbody>
</table>

### Space Ace Enhancement 1.0

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>sae</code></td><td>Cadet · 0–1</td><td>85</td><td>150,396</td><td>318,706 - 319,498</td><td>151</td></tr>
<tr><td><code>sae</code></td><td>Captain · 0–1</td><td>110</td><td>179,410</td><td>366,836</td><td>183</td></tr>
<tr><td><code>sae</code></td><td>Ace · 0–1</td><td>119</td><td>188,112</td><td>398,412</td><td>212</td></tr>
</tbody>
</table>

### Space Ace ’91

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>ace91</code></td><td>1–3</td><td>116</td><td>298</td><td>1,000 (∞)</td><td>386</td></tr>
<tr><td><code>ace91_euro</code></td><td>1–3</td><td>116</td><td>298</td><td>1,000 (∞)</td><td>386</td></tr>
</tbody>
</table>

Both revisions require diagonal inputs. The Max score strategy uses a restart to earn points until the ROM stops awarding them at 1,000, then finishes the game.

## Dragon’s Lair II

Each [one-pass range](verification/dl2/input-ranges.json) shows two completed games at the same operator setting. One used early presses and the other used late presses. Both followed all 313 hints, collected all 11 treasures and finished without losing a life. Input timing can also change which mirrored scenes appear.

These are observed scores, not absolute limits. The video-less player uses Hypcade’s frame clock with no added seek delay. Device decoding time and human reaction time can affect results. See [Watch Mode](SUPPORT.md#dragons-lair-ii) for automatic play.

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Operator level</th><th scope="col">One-pass score range</th><th scope="col">Score with repeats</th><th scope="col">Stage repeats in replay</th></tr></thead>
<tbody>
<tr><td><code>lair2_211</code></td><td>Fixed</td><td>1,207–1,644</td><td>6,553 (∞)</td><td>76</td></tr>
<tr><td><code>lair2_300</code></td><td>Fixed</td><td>1,208–1,641</td><td>6,553 (∞)</td><td>82</td></tr>
<tr><td><code>lair2_314</code></td><td>1–3<br>4</td><td>1,208–1,640<br>1,207–1,689</td><td>6,553 (∞)</td><td>82</td></tr>
<tr><td><code>lair2_315</code></td><td>1–3<br>4</td><td>1,208–1,641<br>1,208–1,689</td><td>6,553 (∞)</td><td>82</td></tr>
<tr><td><code>lair2_316_euro</code></td><td>1–3<br>4</td><td>1,242–1,615<br>1,243–1,662</td><td>6,553 (∞)</td><td>93</td></tr>
<tr><td><code>lair2_318</code></td><td>0–3<br>4</td><td>1,208–1,641<br>1,208–1,689</td><td>6,553 (∞)</td><td>82</td></tr>
<tr><td><code>lair2</code></td><td>0–3<br>4</td><td>1,208–1,641<br>1,207–1,689</td><td>—</td><td>—</td></tr>
<tr><td><code>lair2_319_euro</code></td><td>0–3<br>4</td><td>1,242–1,609<br>1,241–1,656</td><td>—</td><td>—</td></tr>
<tr><td><code>lair2_319_span</code></td><td>0–3<br>4</td><td>1,208–1,641<br>1,208–1,689</td><td>6,553 (∞)</td><td>82</td></tr>
</tbody>
</table>

On seven revisions, delaying the last two treasures lets the player repeat a stage for points. The [repeat replays](verification/dl2/one-life-scores.json) reached the display limit. US and European 3.19 require a lost life to repeat the stage. The one-pass ranges exclude repeats and [experiments with selected seek delays](../../tools/offline-moves/README.md#dl2-one-life-scores).

Generation, revision pins and proof commands are in the [offline tool guide](../../tools/offline-moves/README.md). Commercial ROMs and media are not included.
