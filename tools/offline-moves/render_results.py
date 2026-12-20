#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Render the common ROM results README and CSV from the canonical dataset."""
import argparse
import csv
import io
import json
from pathlib import Path

from rom_registry import PROFILES

REPO = Path(__file__).resolve().parents[2]
MOVES = REPO/'android/moves'
GRID = '<table border="1" rules="all" cellspacing="0" cellpadding="6" style="border-collapse: collapse;">'


def metric(case, name, objective=False):
    bounds = case['ranges'][name]
    attained = case.get('attained_endpoints', {}).get(name)
    target = 'min' if case['objective']=='shortest' else 'max'
    def endpoint(end):
        value = bounds[end]
        if value is None:
            return '?'
        if attained is not None:
            known = attained.get(end)==value
        elif 'enclosure' in case['range_scope'].lower():
            known = objective and end==target
        else:
            known = True
        text = f'{value:,}'
        return text if known else '('+text+')'
    if bounds['min']==bounds['max']:
        return endpoint(target if objective else 'min')
    return endpoint('min')+' - '+endpoint('max')


def table(headers, rows):
    return '\n'.join([GRID, '<thead><tr>'+''.join('<th scope="col">'+h+'</th>' for h in headers)+'</tr></thead>',
                      '<tbody>', *['<tr>'+''.join('<td>'+cell+'</td>' for cell in row)+'</tr>' for row in rows],
                      '</tbody>', '</table>'])


def game_tables(folder, manifest, cases, families):
    profiles = [game for group in families.values() for game in group]
    rows=[]
    for game in profiles:
        profile=json.loads((folder/'strategies'/(game+'.json')).read_text())
        both='shortest' in profile['retention']['objectives']
        rows.append(['<code>'+game+'</code>', 'Max score / Fewest moves' if both else 'Max score',
                     'Yes' if game in manifest['delivery_profiles'] else 'No'])
    lines = [table(['ROM','Retained calculated policies','Published in APK'],rows),'']
    headers=['ROM','Skill / operator level','Fewest inputs: inputs min - max','Fewest inputs: score min - max',
             'Max score: score min - max','Max score: inputs min - max']
    for title,profiles in families.items():
        rows=[]
        for game in profiles:
            for skill in PROFILES[game]['skills']:
                by_level={}
                for c in cases:
                    if c['game']==game and c['skill']==skill:by_level.setdefault(c['difficulty'],{})[c['objective']]=c
                groups=[]
                for level,pair in sorted(by_level.items()):
                    f,m=pair['shortest'],pair['highest-score']
                    cells=[metric(f,'moves',True), metric(f,'score'), metric(m,'score',True), metric(m,'moves')]
                    if game in ('ace91', 'ace91_euro'):
                        cells[2] += ' (∞)'
                    if groups and groups[-1][1]==cells and groups[-1][0][-1]+1==level:groups[-1][0].append(level)
                    else:groups.append(([level],cells))
                for levels,cells in groups:
                    level=str(levels[0]) if len(levels)==1 else str(levels[0])+'–'+str(levels[-1])
                    label='Fixed' if PROFILES[game].get("family")=="dle21" else (skill.title()+' · ' if PROFILES[game]['engine'] in ('ace','sae') else '')+level
                    rows.append(['<code>'+game+'</code>',label,*cells])
        lines += ['### '+title,'',table(headers,rows),'']
        if any(cell.startswith('(') or ' - (' in cell or '?' in cell for row in rows for cell in row[2:]):
            lines += ['Parentheses mark unverified bounds. A `?` means the bound is unknown.', '']
        elif title=='US Dragon’s Lair':
            lines += ['Every score and input-count endpoint for revisions A–D was verified on one life. '
                'The [replay records](verification/dl1-range-replays.json) and '
                '[shared replay proof](../../tools/offline-moves/US-DL1-ALLOCATION.md#shared-replays) '
                'cover both strategies at all four difficulty levels.', '']
        if title=='European and Italian Dragon’s Lair':
            lines += ['For Italian Dragon’s Lair, different coin and Start timings produced the room queues '
                'that reached each endpoint. The [one-life replays](verification/dl1-range-replays.json) '
                'cover all four levels.','']
        if title=='Space Ace ’91':
            lines += ['Both revisions require diagonal inputs. The Max score strategy uses a restart to earn '
                      'points until the ROM stops awarding them at 1,000, then finishes the game.', '']
    return lines


def dl2_table(folder):
    data = folder/'verification/dl2'
    experiments = json.loads((data/'one-life-scores.json').read_text())
    repeats = {r['game']: r for r in experiments
               if r['maximum_proven'] and r['cycles'] and not r['losses']}
    rows = []
    for profile in json.loads((data/'input-ranges.json').read_text()):
        game = profile['game']
        groups = []
        for run in profile['runs']:
            low, high = sorted(run[t]['score'] for t in ('early', 'late'))
            score = f'{low:,}' if low == high else f'{low:,}–{high:,}'
            level = run['level']
            if groups and groups[-1][1] + 1 == level and groups[-1][2] == score:
                groups[-1][1] = level
            else:
                groups.append([level, level, score])
        def label(start, end):
            if len(profile['runs']) == 1:
                return 'Fixed'
            return str(start) if start == end else f'{start}–{end}'
        levels = '<br>'.join(label(a, b) for a, b, _ in groups)
        scores = '<br>'.join(score for _, _, score in groups)
        repeat = repeats.get(game)
        rows.append([f'<code>{game}</code>', levels, scores,
                     f"{repeat['score']:,} (∞)" if repeat else '—',
                     str(repeat['cycles']) if repeat else '—'])
    return table(['ROM', 'Operator level', 'One-pass score range', 'Score with repeats',
                  'Stage repeats in replay'], rows)


def render(folder=MOVES):
    data=json.loads((folder/'verification/one-life-ranges.json').read_text())
    manifest=json.loads((folder/'strategies/manifest.json').read_text())
    games=manifest['profiles'];cases=data['cases']
    if set(games)!={c['game'] for c in cases}:
        raise ValueError('Results do not cover the calculated profiles')
    lines=['# ROM policy results', '',
        f'The strategy tables cover {len(games)} Dragon’s Lair and Space Ace ROM profiles and {len(cases)} combinations '
        'of ROM, skill, difficulty and strategy. See the [one-life results](verification/one-life-ranges.json) '
        '([CSV](verification/one-life-ranges.csv)) and [strategy files](strategies/).', '',
        '[Dragon’s Lair](#dragons-lair) · [Space Ace](#space-ace) · [Dragon’s Lair II](#dragons-lair-ii)', '',
        '## Calculated and packaged guidance', '',
        'Both objectives are calculated for every profile. Max score alone is retained when it needs at most one extra '
        'accepted input for corresponding room allocations. See [the retention contract]'
        '(../../tools/offline-moves/COST-FUTURE.md#policy-retention). '
        'APK publication is selected separately in [delivery.json](strategies/delivery.json); '
        'it does not change the calculation or proof path.', '']
    lines += [
        'Published single-policy profiles offer Off / On; profiles with both policies offer '
        'Off / Max score / Fewest moves. On means Max score. With guidance Off, Watch Mode uses '
        'Max score while hiding guidance. Timings come from the running ROM and its current skill/difficulty.', '',
        '## Reading the ranges', '',
        'Each range shows the minimum and maximum for one strategy. A single number means both are equal. '
        'The score and input count can reach their extremes on different plays.', '',
        'For Dragon’s Lair and Space Ace, [player-input replays](verification/playback.json) reached both '
        'score endpoints for each strategy offered in the APK. This assumes precise timing. '
        'Watch Mode uses its own timing and may produce a narrower range.', '',
        'Inputs are accepted commands, excluding coins, Start and ignored pulses. Cardinal directions and the '
        'action button are used except for the two Space Ace ’91 profiles, which require diagonals. '
        'The scripts expose `--no-diagonals` / `--allow-diagonals`; the common generator defaults to the ROM’s control requirements.', '',
        'A strategy is optimal if it can reach its target without losing a life. Room order and input timing '
        'can change the result. The [verification](../VALIDATION.md#rom-policies-and-optimality) covers '
        'one-life play and excludes recovery after mistakes or deaths.', '']
    lines += ['The (∞) symbol means a scoring sequence can be repeated without losing a life. '
              'The number beside it is the highest score the ROM can display.', '']
    sections = {
        'Dragon’s Lair': {
            'US Dragon’s Lair': [g for g in games if PROFILES[g]['decoder']=='cine'
                                and PROFILES[g]['engine']=='dl1' and not g.startswith('dle')],
            'European and Italian Dragon’s Lair': [g for g in games if PROFILES[g]['decoder']=='euro_dl'],
            'Dragon’s Lair Enhanced': [g for g in games if g.startswith('dle')],
        },
        'Space Ace': {
            'Original revisions': [g for g in games if PROFILES[g]['engine']=='ace'],
            'Space Ace Enhancement 1.0': [g for g in games if PROFILES[g]['engine']=='sae'],
            'Space Ace ’91': [g for g in games if PROFILES[g]['decoder']=='i86'],
        },
    }
    for title, families in sections.items():
        lines += ['## '+title, '']
        lines += game_tables(folder, manifest, cases, families)
    lines += ['## Dragon’s Lair II', '',
              'Each [one-pass range](verification/dl2/input-ranges.json) shows two completed games at the same '
              'operator setting. One used early presses and the other used late presses. Both followed all 313 '
              'hints, collected all 11 treasures and finished without losing a life. Input timing can also change '
              'which mirrored scenes appear.', '',
              'These are observed scores, not absolute limits. The video-less player uses Hypcade’s frame clock '
              'with no added seek delay. Device decoding time and human reaction time can affect results. '
              'See [Watch Mode](SUPPORT.md#dragons-lair-ii) for automatic play.', '',
              dl2_table(folder), '',
              'On seven revisions, delaying the last two treasures lets the player repeat a stage for points. '
              'The [repeat replays](verification/dl2/one-life-scores.json) reached the display limit. '
              'US and European 3.19 require a lost life to repeat the stage. '
              'The one-pass ranges exclude repeats and [experiments with selected seek delays]'
              '(../../tools/offline-moves/README.md#dl2-one-life-scores).', '']
    lines += ['Generation, revision pins and proof commands are in the [offline tool guide]'
              '(../../tools/offline-moves/README.md). Commercial ROMs and media are not included.','']
    stream=io.StringIO();writer=csv.writer(stream,lineterminator='\n')
    writer.writerow(['game','skill','difficulty','objective','moves_min','moves_max','score_min','score_max','range_scope'])
    for c in sorted(cases,key=lambda c:(c['game'],c['skill'],c['difficulty'],c['objective'])):
        writer.writerow([c['game'],c['skill'],c['difficulty'],c['objective'],
            *[c['ranges'][metric][end] for metric in ('moves','score') for end in ('min','max')],c['range_scope']])
    return {'README.md':'\n'.join(lines),'verification/one-life-ranges.csv':stream.getvalue()}


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check',action='store_true');a=p.parse_args()
    for name,content in render().items():
        path=MOVES/name
        if a.check:
            if path.read_text()!=content:raise SystemExit('Stale results document: '+str(path))
        else:path.write_text(content)


if __name__=='__main__':main()
