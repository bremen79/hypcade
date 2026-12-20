# ROM policy results

Readable summary of the canonical [one-life results](verification/one-life-ranges.json) ([CSV](verification/one-life-ranges.csv)). All 22 calculated ROM profiles and 228 setting/objective combinations share one [source bundle](strategies/). DL2 uses its native ROM prompts.

## Calculated and packaged guidance

Both objectives are calculated for every profile. Max score alone is retained when it needs at most one extra accepted input for corresponding room allocations. See [the retention contract](../../tools/offline-moves/COST-FUTURE.md#policy-retention). APK publication is selected separately in [delivery.json](strategies/delivery.json); it does not change the calculation or proof path.

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Retained calculated policies</th><th scope="col">Published in APK</th></tr></thead>
<tbody>
<tr><td><code>ace</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace91</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace91_euro</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace_a</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>ace_a2</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>aceeuro</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>dle11</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>dle20</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>dle21</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
<tr><td><code>lair</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_a</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_b</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_c</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_d</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_d2</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_e</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_f</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_ita</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_n1</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>lair_x</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>laireuro</code></td><td>Max score</td><td>Yes</td></tr>
<tr><td><code>sae</code></td><td>Max score / Fewest moves</td><td>Yes</td></tr>
</tbody>
</table>

Published single-policy profiles offer Off / On; profiles with both policies offer Off / Max score / Fewest moves. On means Max score. With guidance Off, Watch Mode uses Max score while hiding guidance. Timings come from the running ROM and its current skill/difficulty.

## Reading the ranges

Each cell gives minimum - maximum for that policy; equal endpoints appear once. Bold marks the attained objective: minimum inputs for Fewest inputs, maximum score for Max score. Parentheses mark bounds without established attainment; `?` means no known bound. Different metrics need not reach their extrema on the same play.

Inputs are accepted commands, excluding coins, Start and ignored pulses. Cardinal directions and the action button are used except for the two Space Ace ’91 profiles, which require diagonals. The scripts expose `--no-diagonals` / `--allow-diagonals`; the common generator defaults to the ROM’s control requirements.

The objectives concern surviving one-life play: a non-zero possibility of attaining the objective, without probabilities or deliberate deaths. Optimal continuation after arbitrary mistakes or deaths is outside this proof scope. See [validation](../VALIDATION.md) for execution evidence and limitations.

## Dragon’s Lair Enhanced

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>dle11</code></td><td>0</td><td><strong>189</strong></td><td>311,982</td><td><strong>328,648</strong></td><td>198</td></tr>
<tr><td><code>dle11</code></td><td>1</td><td><strong>193</strong></td><td>318,594</td><td><strong>319,089</strong></td><td>194</td></tr>
<tr><td><code>dle11</code></td><td>2</td><td><strong>196</strong> - 198</td><td>319,768 - (321,928)</td><td>(320,642) - <strong>322,802</strong></td><td>(198) - 200</td></tr>
<tr><td><code>dle11</code></td><td>3</td><td><strong>192</strong> - (198)</td><td>(317,829) - (324,592)</td><td>(320,642) - <strong>330,436</strong></td><td>(198) - 200</td></tr>
<tr><td><code>dle20</code></td><td>Fixed</td><td><strong>147</strong></td><td>314,457</td><td><strong>333,333</strong></td><td>155</td></tr>
<tr><td><code>dle21</code></td><td>Fixed</td><td><strong>147</strong></td><td>314,457</td><td><strong>333,333</strong></td><td>155</td></tr>
</tbody>
</table>

## US Dragon’s Lair

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>lair</code></td><td>0–1</td><td><strong>197</strong></td><td>325,753</td><td><strong>326,248</strong></td><td>198</td></tr>
<tr><td><code>lair</code></td><td>2</td><td><strong>197</strong> - 198</td><td>325,753 - 326,124</td><td>(326,248) - <strong>326,619</strong></td><td>(198) - 199</td></tr>
<tr><td><code>lair</code></td><td>3</td><td><strong>191</strong> - 198</td><td>325,374 - 326,124</td><td>(325,869) - <strong>326,619</strong></td><td>(192) - (199)</td></tr>
<tr><td><code>lair_a</code></td><td>0–1</td><td><strong>173</strong> - (218)</td><td>(254,217) - (376,516)</td><td>(254,712) - <strong>377,011</strong></td><td>(173) - (219)</td></tr>
<tr><td><code>lair_a</code></td><td>2</td><td><strong>185</strong> - (208)</td><td>(273,748) - (364,661)</td><td>(274,243) - <strong>365,156</strong></td><td>(186) - (209)</td></tr>
<tr><td><code>lair_a</code></td><td>3</td><td><strong>179</strong> - (208)</td><td>(273,369) - (364,661)</td><td>(273,864) - <strong>365,156</strong></td><td>(180) - (209)</td></tr>
<tr><td><code>lair_b</code></td><td>0–1</td><td><strong>173</strong> - (218)</td><td>(254,217) - (376,516)</td><td>(254,712) - <strong>377,011</strong></td><td>(173) - (219)</td></tr>
<tr><td><code>lair_b</code></td><td>2</td><td><strong>179</strong> - (211)</td><td>(268,782) - (365,156)</td><td>(268,782) - <strong>365,651</strong></td><td>(180) - (212)</td></tr>
<tr><td><code>lair_b</code></td><td>3</td><td><strong>177</strong> - (208)</td><td>(268,403) - (364,661)</td><td>(268,403) - <strong>365,156</strong></td><td>(177) - (209)</td></tr>
<tr><td><code>lair_c</code></td><td>0–1</td><td><strong>173</strong> - (218)</td><td>(254,217) - (376,516)</td><td>(254,712) - <strong>377,011</strong></td><td>(173) - (219)</td></tr>
<tr><td><code>lair_c</code></td><td>2</td><td><strong>179</strong> - (211)</td><td>(268,782) - (365,156)</td><td>(268,782) - <strong>365,651</strong></td><td>(180) - (212)</td></tr>
<tr><td><code>lair_c</code></td><td>3</td><td><strong>177</strong> - (208)</td><td>(268,403) - (364,661)</td><td>(268,403) - <strong>365,156</strong></td><td>(177) - (209)</td></tr>
<tr><td><code>lair_d</code></td><td>0–1</td><td><strong>173</strong> - (218)</td><td>(254,217) - (376,516)</td><td>(254,712) - <strong>377,011</strong></td><td>(173) - (219)</td></tr>
<tr><td><code>lair_d</code></td><td>2</td><td><strong>179</strong> - (211)</td><td>(268,782) - (365,156)</td><td>(268,782) - <strong>365,651</strong></td><td>(180) - (212)</td></tr>
<tr><td><code>lair_d</code></td><td>3</td><td><strong>177</strong> - (208)</td><td>(268,403) - (364,661)</td><td>(268,403) - <strong>365,156</strong></td><td>(177) - (209)</td></tr>
<tr><td><code>lair_e</code></td><td>0–1</td><td><strong>197</strong></td><td>325,753</td><td><strong>326,248</strong></td><td>198</td></tr>
<tr><td><code>lair_e</code></td><td>2</td><td><strong>197</strong> - 198</td><td>325,753 - 326,124</td><td>326,248 - <strong>326,619</strong></td><td>198 - 199</td></tr>
<tr><td><code>lair_e</code></td><td>3</td><td><strong>191</strong> - 198</td><td>325,374 - 326,124</td><td>325,869 - <strong>326,619</strong></td><td>(192) - 199</td></tr>
<tr><td><code>lair_f</code></td><td>0–1</td><td><strong>197</strong></td><td>325,753</td><td><strong>326,248</strong></td><td>198</td></tr>
<tr><td><code>lair_f</code></td><td>2</td><td><strong>197</strong> - 198</td><td>325,753 - 326,124</td><td>326,248 - <strong>326,619</strong></td><td>198 - 199</td></tr>
<tr><td><code>lair_f</code></td><td>3</td><td><strong>191</strong> - 198</td><td>325,374 - 326,124</td><td>325,869 - <strong>326,619</strong></td><td>(192) - 199</td></tr>
<tr><td><code>lair_n1</code></td><td>0–1</td><td><strong>192</strong></td><td>319,918</td><td><strong>319,918</strong></td><td>192</td></tr>
<tr><td><code>lair_n1</code></td><td>2–3</td><td><strong>192</strong> - 193</td><td>319,918 - 320,289</td><td>319,918 - <strong>320,289</strong></td><td>192 - 193</td></tr>
<tr><td><code>lair_x</code></td><td>0–1</td><td><strong>192</strong></td><td>319,918</td><td><strong>319,918</strong></td><td>192</td></tr>
<tr><td><code>lair_x</code></td><td>2–3</td><td><strong>192</strong> - 193</td><td>319,918 - 320,289</td><td>319,918 - <strong>320,289</strong></td><td>192 - 193</td></tr>
</tbody>
</table>

## Space Ace

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>ace</code></td><td>Cadet · 0–3</td><td><strong>85</strong></td><td>185,686</td><td><strong>257,784</strong></td><td>134</td></tr>
<tr><td><code>ace</code></td><td>Captain · 0–3</td><td><strong>109</strong></td><td>213,098</td><td><strong>289,102</strong></td><td>166</td></tr>
<tr><td><code>ace</code></td><td>Ace · 0–3</td><td><strong>136</strong></td><td>213,092</td><td><strong>374,338</strong></td><td>217</td></tr>
<tr><td><code>ace_a</code></td><td>Cadet · 0–3</td><td><strong>85</strong></td><td>185,686</td><td><strong>257,784</strong></td><td>134</td></tr>
<tr><td><code>ace_a</code></td><td>Captain · 0–3</td><td><strong>109</strong></td><td>213,098</td><td><strong>289,102</strong></td><td>166</td></tr>
<tr><td><code>ace_a</code></td><td>Ace · 0–3</td><td><strong>136</strong></td><td>213,092</td><td><strong>374,338</strong></td><td>217</td></tr>
<tr><td><code>ace_a2</code></td><td>Cadet · 0–3</td><td><strong>85</strong></td><td>185,686</td><td><strong>257,784</strong></td><td>134</td></tr>
<tr><td><code>ace_a2</code></td><td>Captain · 0–3</td><td><strong>109</strong></td><td>213,098</td><td><strong>289,102</strong></td><td>166</td></tr>
<tr><td><code>ace_a2</code></td><td>Ace · 0–3</td><td><strong>136</strong></td><td>213,092</td><td><strong>374,338</strong></td><td>217</td></tr>
<tr><td><code>aceeuro</code></td><td>Cadet · 0–3</td><td><strong>85</strong></td><td>185,686</td><td><strong>257,784</strong></td><td>134</td></tr>
<tr><td><code>aceeuro</code></td><td>Captain · 0–3</td><td><strong>111</strong></td><td>213,098</td><td><strong>288,502</strong></td><td>167</td></tr>
<tr><td><code>aceeuro</code></td><td>Ace · 0–3</td><td><strong>140</strong></td><td>215,092</td><td><strong>374,338</strong></td><td>220</td></tr>
</tbody>
</table>

## Space Ace Enhancement 1.0

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>sae</code></td><td>Cadet · 0–1</td><td><strong>85</strong></td><td>150,396</td><td>318,706 - <strong>319,498</strong></td><td>151</td></tr>
<tr><td><code>sae</code></td><td>Captain · 0–1</td><td><strong>110</strong></td><td>179,410</td><td><strong>366,836</strong></td><td>183</td></tr>
<tr><td><code>sae</code></td><td>Ace · 0–1</td><td><strong>119</strong></td><td>188,112</td><td><strong>398,412</strong></td><td>212</td></tr>
</tbody>
</table>

## European and Italian Dragon’s Lair

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>lair_d2</code></td><td>0–3</td><td><strong>207</strong></td><td>202,599</td><td><strong>202,599</strong></td><td>207</td></tr>
<tr><td><code>lair_ita</code></td><td>0–3</td><td>(53) - (91)</td><td>(53,549) - (97,650)</td><td>(53,549) - (97,650)</td><td>(53) - (91)</td></tr>
<tr><td><code>laireuro</code></td><td>0–3</td><td><strong>207</strong></td><td>202,599</td><td><strong>202,599</strong></td><td>207</td></tr>
</tbody>
</table>

Italian policies are optimal conditional on the ROM-created queue. The pool bounds allow choices independently; joint RNG attainment remains unknown. The recorded queue’s 76 inputs and 88,250 points do not establish global extrema.

## Space Ace ’91

<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">
<thead><tr><th scope="col">ROM</th><th scope="col">Skill / operator level</th><th scope="col">Fewest inputs: inputs min - max</th><th scope="col">Fewest inputs: score min - max</th><th scope="col">Max score: score min - max</th><th scope="col">Max score: inputs min - max</th></tr></thead>
<tbody>
<tr><td><code>ace91</code></td><td>1–3</td><td><strong>116</strong></td><td>298</td><td><strong>1,000</strong></td><td>386</td></tr>
<tr><td><code>ace91_euro</code></td><td>1–3</td><td><strong>116</strong></td><td>298</td><td><strong>1,000</strong></td><td>386</td></tr>
</tbody>
</table>

Cardinal-only play cannot pass the mandatory mirrored diagonal inputs. Max score reaches the ROM’s 1,000-point cap through its life-preserving restart, then finishes without losing a life. The bounded score state handles this restart explicitly.

Generation, revision pins and proof commands are in the [offline tool guide](../../tools/offline-moves/README.md). Commercial ROMs and media are not included.
