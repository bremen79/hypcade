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


def metric(case, name, objective=False, italian=None):
    bounds = italian[name] if italian else case['ranges'][name]
    attained = case.get('attained_endpoints', {}).get(name)
    target = 'min' if case['objective']=='shortest' else 'max'
    def endpoint(end):
        value = bounds[end]
        if value is None:
            return '?'
        if italian:
            known = False
        elif attained is not None:
            known = attained.get(end)==value
        elif 'enclosure' in case['range_scope'].lower():
            known = objective and end==target
        else:
            known = True
        text = f'{value:,}'
        return '<strong>'+text+'</strong>' if known and objective and end==target else text if known else '('+text+')'
    if bounds['min']==bounds['max']:
        # Coincident endpoints need only one value, with objective emphasis.
        return endpoint(target if objective else 'min')
    return endpoint('min')+' - '+endpoint('max')


def table(headers, rows):
    return '\n'.join([GRID, '<thead><tr>'+''.join('<th scope="col">'+h+'</th>' for h in headers)+'</tr></thead>',
                      '<tbody>', *['<tr>'+''.join('<td>'+cell+'</td>' for cell in row)+'</tr>' for row in rows],
                      '</tbody>', '</table>'])


def render(folder=MOVES):
    data=json.loads((folder/'verification/one-life-ranges.json').read_text())
    manifest=json.loads((folder/'strategies/manifest.json').read_text())
    games=manifest['profiles'];cases=data['cases']
    if set(games)!={c['game'] for c in cases}:
        raise ValueError('Results do not cover the calculated profiles')
    lines=['# ROM policy results', '',
        'Readable summary of the canonical [one-life results](verification/one-life-ranges.json) '
        '([CSV](verification/one-life-ranges.csv)). All '+str(len(games))+' calculated ROM profiles and '+str(len(cases))+
        ' setting/objective combinations share one [source bundle](strategies/). DL2 uses its native ROM prompts.', '',
        '## Calculated and packaged guidance', '',
        'Both objectives are calculated for every profile. Max score alone is retained when it needs at most one extra '
        'accepted input for corresponding room allocations. See [the retention contract]'
        '(../../tools/offline-moves/COST-FUTURE.md#policy-retention). '
        'APK publication is selected separately in [delivery.json](strategies/delivery.json); '
        'it does not change the calculation or proof path.', '']
    rows=[]
    for game in games:
        profile=json.loads((folder/'strategies'/(game+'.json')).read_text())
        both='shortest' in profile['retention']['objectives']
        rows.append(['<code>'+game+'</code>', 'Max score / Fewest moves' if both else 'Max score',
                     'Yes' if game in manifest['delivery_profiles'] else 'No'])
    lines += [table(['ROM','Retained calculated policies','Published in APK'],rows),'',
        'Published single-policy profiles offer Off / On; profiles with both policies offer '
        'Off / Max score / Fewest moves. On means Max score. With guidance Off, Watch Mode uses '
        'Max score while hiding guidance. Timings come from the running ROM and its current skill/difficulty.', '',
        '## Reading the ranges', '',
        'Each cell gives minimum - maximum for that policy; equal endpoints appear once. '
        'Bold marks the attained objective: minimum inputs for Fewest inputs, maximum score for Max score. '
        'Parentheses mark bounds without established attainment; `?` means no known bound. '
        'Different metrics need not reach their extrema on the same play.', '',
        'Inputs are accepted commands, excluding coins, Start and ignored pulses. Cardinal directions and the '
        'action button are used except for the two Space Ace ’91 profiles, which require diagonals. '
        'The scripts expose `--no-diagonals` / `--allow-diagonals`; the common generator defaults to the ROM’s control requirements.', '',
        'The objectives concern surviving one-life play: a non-zero possibility of attaining the objective, '
        'without probabilities or deliberate deaths. Optimal continuation after arbitrary mistakes or deaths '
        'is outside this proof scope. See [validation](../VALIDATION.md) for execution evidence and limitations.', '']
    families=[("Dragon’s Lair Enhanced",lambda g:g.startswith("dle")),
        ("US Dragon’s Lair",lambda g:PROFILES[g]['decoder']=='cine' and PROFILES[g]['engine']=='dl1' and not g.startswith("dle")),
        ("Space Ace",lambda g:PROFILES[g]['engine']=='ace'),
        ("Space Ace Enhancement 1.0",lambda g:PROFILES[g]['engine']=='sae'),
        ("European and Italian Dragon’s Lair",lambda g:PROFILES[g]['decoder']=='euro_dl'),
        ("Space Ace ’91",lambda g:PROFILES[g]['decoder']=='i86')]
    headers=['ROM','Skill / operator level','Fewest inputs: inputs min - max','Fewest inputs: score min - max',
             'Max score: score min - max','Max score: inputs min - max']
    for title,contains in families:
        rows=[]
        for game in games:
            if not contains(game):continue
            for skill in PROFILES[game]['skills']:
                by_level={}
                for c in cases:
                    if c['game']==game and c['skill']==skill:by_level.setdefault(c['difficulty'],{})[c['objective']]=c
                groups=[]
                for level,pair in sorted(by_level.items()):
                    f,m=pair['shortest'],pair['highest-score'];it=data['italian_pool_enclosures'] if game=='lair_ita' else None
                    cells=[metric(f,'moves',True,it),metric(f,'score',italian=it),metric(m,'score',True,it),metric(m,'moves',italian=it)]
                    if groups and groups[-1][1]==cells and groups[-1][0][-1]+1==level:groups[-1][0].append(level)
                    else:groups.append(([level],cells))
                for levels,cells in groups:
                    level=str(levels[0]) if len(levels)==1 else str(levels[0])+'–'+str(levels[-1])
                    label='Fixed' if PROFILES[game].get("family")=="dle21" else (skill.title()+' · ' if PROFILES[game]['engine'] in ('ace','sae') else '')+level
                    rows.append(['<code>'+game+'</code>',label,*cells])
        lines += ['## '+title,'',table(headers,rows),'']
        if title=='European and Italian Dragon’s Lair':
            lines += ['Italian policies are optimal conditional on the ROM-created queue. The pool bounds allow '
                'choices independently; joint RNG attainment remains unknown. The recorded queue’s 76 inputs and '
                '88,250 points do not establish global extrema.','']
        if title=='Space Ace ’91':
            lines += ['Cardinal-only play cannot pass the mandatory mirrored diagonal inputs. Max score reaches '
                'the ROM’s 1,000-point cap through its life-preserving restart, then finishes without losing a life. '
                'The bounded score state handles this restart explicitly.','']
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
