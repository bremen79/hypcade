#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compile cost-plus-future rankings; keep every timing value in the live ROM.

A3 and SAE consume their independently checked scene/exit-cost exports.
DL1 emits per-exit rankings after checking that a common continuation offset
cancels; its whole-game scheduler/attainment proofs are verified separately.
"""
import argparse
import hashlib
import json
from pathlib import Path
import tempfile
import gc
import shutil
from rom_registry import PROFILES

import cine_room_optimality
import rom_controls
import dl1_exit_strategies
import move_arrays
import rom_proof
import rom_tables
import euro_optimality
import euro_tables as euro_rom
import policy_retention

OBJECTIVES = ('highest-score', 'shortest')
ALLOWED = {0, 1, 2, 4, 8, 16}
ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[1]
def source_identity():
    names=('cost_runtime.py','rom_registry.py','cine_rules.py','ace91_rules.py','scene_strategies.py','ace_scene_strategies.py',
           'rom_tables.py','rom_proof.py','dl1_exit_strategies.py','cine_room_optimality.py','cine_global_model.py',
           'cine_recovery_model.py','ace_rules.py','sae_rules.py','sae_continuations.py','rom_rules.py','rom_controls.py',
           'move_arrays.py','euro_optimality.py','euro_tables.py','policy_retention.py','audit_dl1_rules.py',
           'dl1_selector.py','verify_dl1_scheduler.py',
           'proof-inputs/us-selectors.json','proof-inputs/dle-scheduler.json')
    paths=[ROOT/n for n in names]
    paths.extend(REPO/'android/app/jni'/n for n in ('arcade_move_policy.h','arcade_move_catalog.h','arcade_euro_policy.h','arcade_i86_policy.h'))
    return {str(p.relative_to(REPO)):hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}


def pack(kind, alternatives, *, allowed=ALLOWED):
    pool = sorted({row for rows in alternatives.values() for _, row in rows})
    if len(pool) > 65536 or any(row[-1] not in allowed for row in pool):
        raise ValueError('Invalid runtime rule pool')
    index = {row: i for i, row in enumerate(pool)}
    orders = {objective: list(dict.fromkeys(index[row] for _, row in sorted(rows, key=lambda x: x[0])))
              for objective, rows in alternatives.items()}
    return dict(kind=kind, rules=pool, orders=orders,
                equivalent_ranked_aliases={o: len(alternatives[o])-len(orders[o]) for o in orders})


def ace_tables(folder, *, allowed=ALLOWED):
    alternatives = {o: [] for o in OBJECTIVES}
    for skill in ('cadet', 'captain', 'ace'):
        for objective in OBJECTIVES:
            lines = (folder/(skill+'-'+objective+'.policy')).read_text().splitlines()
            if lines[0] != 'HYPCADE_ROM_POLICY_V2':
                raise ValueError('Expected contextual A3 exit-cost policy')
            for line in lines[1:]:
                scene, step, control, window, outcome, rank, selected, mask, value = map(int, line.split())
                if mask != 8 or value not in (0, 8):
                    raise ValueError('Unmapped A3 context')
                state = scene | step << 7
                context = selected | ((value >> 3) << 2) | (2 << 4)
                row = (state, context, 255, window % 3, 0, outcome, control)
                alternatives[objective].append(((state, context, rank), row))
    return pack('ArcadeCostRule', alternatives, allowed=allowed)


def sae_tables(folder):
    table = json.loads((folder/'policy.json').read_text())
    if table['timing'] != 'live-rom':
        raise ValueError('SAE policies must use live ROM timing')
    alternatives = {o: [] for o in OBJECTIVES}
    for objective in OBJECTIVES:
        for rank, index in enumerate(table['orders'][objective]):
            state, gate, slot, window, header, outcome, control = table['rules'][index]
            context = 3 | (2 << 2) | (gate << 4)
            row = (state, context, slot, window, header, outcome, control)
            alternatives[objective].append(((state, context, rank), row))
    return pack('ArcadeCostRule', alternatives)


def dl1_tables(rom, game):
    model = cine_room_optimality.Model(rom, game)
    graph, reference, _ = rom_controls.simplify_controls(model, model.graph())
    terminals = {u: ':'.join(map(str, list(model.return_labels)[graph['states'][u][1]]))
                 if graph['states'][u][0] == 128 else 'win' for u in graph['goals']}
    coefficients = dl1_exit_strategies.factor(graph, terminals)
    common = {name: dict.fromkeys(dl1_exit_strategies.FIELDS, 0) for name in coefficients}
    values = dl1_exit_strategies.evaluate(coefficients, common)
    if values != reference:
        raise ValueError('Common future cost changes DL1 ranking')
    alternatives = {o: [] for o in OBJECTIVES}
    for objective in OBJECTIVES:
        ranked, unequal = rom_proof.ranked(graph, values, objective)
        if unequal:
            raise ValueError('Unresolved DL1 scene branch')
        for state, choices in zip(graph['states'], ranked):
            for rank, (_, label, _) in enumerate(choices):
                if state[0] >= 128:
                    raise ValueError('Dispatch boundary has an input recommendation')
                control, window, outcome = label
                key = state[0] | state[1] << 7
                alternatives[objective].append(((key, rank), (key, window % 3, outcome, control)))
    table = pack('ArcadeRomRule', alternatives)
    table['certificate'] = dict(graph=graph,values=values,
        end_bypass=sorted(model.end_bypass),terminals=terminals,inventory=model.inventory)
    return table


def euro_table(rom,game):
    model=euro_optimality.Model(rom,game);model.verify_room_boundaries()
    graph=model.graph();values=rom_proof.solve(graph)
    alternatives={o:[] for o in OBJECTIVES}
    for objective in OBJECTIVES:
        ranked,_=rom_proof.ranked(graph,values,objective)
        for state,rows in zip(graph['states'],ranked):
            for rank,(_,label,_) in enumerate(rows):
                alternatives[objective].append(((state,rank),(state,label[2],label[0])))
    table=pack('ArcadeEuroRule',alternatives)
    table['certificate']=dict(graph=graph,values=values,inventory=model.data,
        room_queue_independent=True,per_player_difficulty=euro_rom.LAYOUTS[game]['per_player_difficulty'])
    return table


def include(tables,*,full=False):
    if full:tables={g:dict(t,retention=dict(objectives=list(OBJECTIVES))) for g,t in tables.items()}
    lines = ['// SPDX-License-Identifier: GPL-3.0-or-later',
             '// Generated by cost_runtime.py; cost + future, live ROM timing only.']
    for game, table in sorted(tables.items()):
        if table['kind']=='ArcadeEuroRule':continue
        table = policy_retention.runtime_table(table)
        lines.append('static const %s %s_rules[] = {' % (table['kind'], game))
        lines.extend('    {'+', '.join(map(str, row))+'},' for row in table['rules'])
        lines.append('};')
        for objective, suffix in [('highest-score', 'max'), ('shortest', 'fewest')]:
            if objective not in table['orders']:continue
            order = table['orders'][objective]
            lines.append('static const uint16_t %s_rules_%s[] = {' % (game, suffix))
            lines.extend('    '+', '.join(map(str, order[i:i+16]))+',' for i in range(0, len(order), 16))
            lines.append('};')
    lines.append('static const ArcadeCineProfile arcade_cine_profiles[] = {')
    for game, table in sorted(tables.items()):
        if table['kind']=='ArcadeEuroRule':continue
        macro = 'ARCADE_COST_PROFILE' if table['kind'] == 'ArcadeCostRule' else 'ARCADE_CINE_PROFILE'
        if 'shortest' not in table['retention']['objectives']:
            macro = macro.replace('_PROFILE', '_SINGLE_PROFILE')
        lines.append('    %s("%s", %s),' % (macro, game, game))
    lines.append('};')
    return move_arrays.deduplicate('\n'.join(lines)+'\n')[0]


def euro_include(tables,*,full=False):
    if full:tables={g:dict(t,retention=dict(objectives=list(OBJECTIVES))) for g,t in tables.items()}
    lines=['// SPDX-License-Identifier: GPL-3.0-or-later',
           '// Generated by cost_runtime.py; common queue continuation costs.']
    euro={g:t for g,t in tables.items() if t['kind']=='ArcadeEuroRule'}
    for game,table in sorted(euro.items()):
        table = policy_retention.runtime_table(table)
        lines.append('static const ArcadeEuroRule %s_rules[] = {'%game)
        lines.extend('    {'+', '.join(map(str,row))+'},' for row in table['rules']);lines.append('};')
        for objective,suffix in [('highest-score','max'),('shortest','fewest')]:
            if objective not in table['orders']:continue
            order=table['orders'][objective];lines.append('static const uint16_t %s_rules_%s[] = {'%(game,suffix))
            lines.extend('    '+', '.join(map(str,order[i:i+16]))+',' for i in range(0,len(order),16));lines.append('};')
    lines.append('static const ArcadeEuroProfile arcade_euro_profiles[] = {')
    for game,table in sorted(euro.items()):
        macro = 'ARCADE_EURO_PROFILE' if 'shortest' in table['retention']['objectives'] else 'ARCADE_EURO_SINGLE_PROFILE'
        lines.append('    %s("%s", %s, %s),'%(macro,game,game,
            'true' if table['certificate']['per_player_difficulty'] else 'false'))
    lines.append('};')
    return move_arrays.deduplicate('\n'.join(lines)+'\n')[0]


def generate(roms,output,*,games=None,no_diagonals=None,delivery=None,control_modes=None):
    """Generate every selected revision through its engine-family model."""
    import cine_rules
    import ace91_rules
    import scene_strategies
    from audit_dl1_rules import policy_ranges
    output=Path(output);output.mkdir(parents=True,exist_ok=True);roms=Path(roms)
    games=list(dict.fromkeys(games or PROFILES));proofs=output/'proofs';proofs.mkdir(exist_ok=True)
    delivery=Path(delivery) if delivery else REPO/'android/moves/strategies/delivery.json'
    published=[game for game in json.loads(delivery.read_text())['profiles'] if game in games]
    (output/'delivery.json').write_text(json.dumps(dict(profiles=published,scope='Explicit APK publication selection; all calculated profiles share this source bundle'),indent=2)+'\n')
    scratch=REPO/'local-tools';scratch.mkdir(exist_ok=True)
    for game in games:
        spec=PROFILES[game];restricted=(control_modes or {}).get(game,not spec['requires_diagonals'] if no_diagonals is None else no_diagonals)
        with tempfile.TemporaryDirectory(prefix=game+'-policy-',dir=scratch) as work:
            work=Path(work)
            if spec['decoder']=='cine':
                rom=rom_tables.load(roms/(game+'.zip'),game)
                if spec['engine']=='dl1':
                    table,_=cine_rules.room_candidate(rom,game,work,no_diagonals=restricted)
                    if spec["family"]!="dle21" and not spec["optional_rooms"]:table['certificate']['allocation_ranges']=policy_ranges(rom,game,table)
                elif spec['engine']=='ace':table,_=cine_rules.ace_candidate(rom,game,work,no_diagonals=restricted)
                else:
                    scene_strategies.generate(roms/(game+'.zip'),work)
                    table=sae_tables(work)
                for path in work.glob('*.json'):
                    if path.name=='inventory.json' or path.name.endswith('-proof.json'):
                        (proofs/(game+'-'+path.name)).write_text(json.dumps(json.loads(path.read_text()),separators=(',',':'))+'\n')
            elif spec['decoder']=='euro_dl':table=euro_table(euro_rom.load(roms/(game+'.zip'),game),game)
            else:
                rom=ace91_rules.load(roms/(game+'.zip'),game);cases={}
                for level in (1,2,3):
                    ace91_rules.generate(rom,game,level,work/str(level),no_diagonals=restricted)
                    name=game+'-d'+str(level)+'-proof.json';shutil.copyfile(work/str(level)/'policy.json',proofs/name);cases[str(level)]=name
                table=dict(kind='ArcadeI86Policy',proofs=cases)
            table['no_diagonals']=restricted;table['retention']=policy_retention.decide(game,table,proofs)
            (output/(game+'.json')).write_text(json.dumps(table,separators=(',',':'))+'\n')
        cine_global_model=__import__('cine_global_model');cine_global_model.AceModel.record.cache_clear();gc.collect()
        print(game,'calculated',flush=True)
    write_outputs(output,games,published)
    print('Calculated',len(games),'ROM profiles;',len(published),'selected for APK publication')


def i86_table(output,game):
    profile=json.loads((output/(game+'.json')).read_text());rows=[]
    for level,name in profile['proofs'].items():
        proof=json.loads((output/'proofs'/name).read_text())
        if proof['no_diagonals'] or not proof['cyclic_rules']:
            raise ValueError('i86 publication needs a surviving diagonal-enabled policy')
        for farm,key in enumerate(('shortest','until-score-cap')):
            for state,choices in zip(proof['graph']['states'],proof['policies'][key]):
                for rank,choice in enumerate(choices):
                    control,window,target=choice['label']
                    row=(state[0]|state[1]<<7,(int(level)-1)*2+farm,window,target,control)
                    rows.append(((row[0],row[1],rank),row))
    pool=sorted({row for _,row in rows});index={row:i for i,row in enumerate(pool)}
    if len(pool)>65536:raise ValueError('i86 rule indices overflow')
    order=list(dict.fromkeys(index[row] for _,row in sorted(rows)))
    return dict(kind='ArcadeI86Rule',rules=pool,orders={'ranked':order})


def i86_include(output,games):
    lines=['// SPDX-License-Identifier: GPL-3.0-or-later',
           '// Generated by cost_runtime.py; full ranked i86 policies, live ROM windows.']
    for game in games:
        table=i86_table(output,game);pool=table['rules'];order=table['orders']['ranked']
        lines.append('static const ArcadeI86Rule '+game+'_rules[] = {')
        lines.extend('    {'+', '.join(map(str,row))+'},' for row in pool);lines.append('};')
        lines.append('static const uint16_t '+game+'_rules_order[] = {')
        lines.extend('    '+', '.join(map(str,order[i:i+16]))+',' for i in range(0,len(order),16));lines.append('};')
    lines.append('static const ArcadeI86Profile arcade_i86_profiles[] = {')
    for game in games:
        spec=PROFILES[game]
        fields=['step','descriptors','base','frame','difficulty','loader','loader_return','accept_store']
        values=[spec[k] for k in fields]+[spec['frame']-2]
        lines.append('    {"'+game+'", '+game+'_rules, '+game+'_rules_order, ARCADE_COUNT('+game+'_rules_order), '+str(spec['crc'])+'U, '+', '.join(map(str,values))+'},')
    lines.append('};')
    return move_arrays.deduplicate('\n'.join(lines)+'\n')[0]


def runtime_data(table):
    """Keep renderer metadata without holding complete certificate graphs."""
    data={k:v for k,v in table.items() if k!='certificate'}
    if table['kind']=='ArcadeEuroRule':data['certificate']={'per_player_difficulty':table['certificate']['per_player_difficulty']}
    return data


def write_outputs(output,games=None,published=None):
    output=Path(output);games=list(games or [g for g in PROFILES if (output/(g+'.json')).exists()])
    published=list(published if published is not None else json.loads((output/'delivery.json').read_text())['profiles'])
    host={};runtime={};sizes={};excluded={}
    for game in games:
        table=json.loads((output/(game+'.json')).read_text())
        if table['kind']!='ArcadeI86Policy':host[game]=runtime_data(table)
        if game in published:
            if table['no_diagonals'] and PROFILES[game]['requires_diagonals']:
                excluded[game]='The cardinal-only certificate has no surviving completion';continue
            if table['kind']=='ArcadeI86Policy':
                runtime[game]=table;packed=i86_table(output,game)
                sizes[game]=6*len(packed['rules'])+2*len(packed['orders']['ranked']);continue
            if not table['no_diagonals']:raise ValueError('Unsupported compact-ROM control mode: '+game)
            runtime[game]=host[game];packed=policy_retention.runtime_table(table)
            sizes[game]=(8 if table['kind']=='ArcadeCostRule' else 6)*len(packed['rules'])+2*sum(map(len,packed['orders'].values()))
    published=[g for g in published if g not in excluded]
    (output/'delivery.json').write_text(json.dumps(dict(profiles=published,scope='Explicit APK publication selection; all calculated profiles share this source bundle'),indent=2)+'\n')
    (output/'rom_moves.inc').write_text(include(host,full=True));(output/'euro_rom_moves.inc').write_text(euro_include(host,full=True))
    i86_games=[g for g in published if PROFILES[g]['decoder']=='i86']
    classic={g:t for g,t in runtime.items() if t['kind']!='ArcadeI86Policy'}
    (output/'arcade_moves.inc').write_text(include(classic));(output/'arcade_euro_moves.inc').write_text(euro_include(classic))
    (output/'arcade_i86_moves.inc').write_text(i86_include(output,i86_games))
    (output/'MovePolicyCatalog.java').write_text(policy_retention.java_catalog(runtime))
    (output/'manifest.json').write_text(json.dumps(dict(schema=8,profiles=games,delivery_profiles=published,excluded_from_delivery=excluded,runtime_timing='live-rom',method='local scene cost plus exit continuation',runtime_bytes=sizes,sources=source_identity(),files={str(p.relative_to(output)):hashlib.sha256(p.read_bytes()).hexdigest() for p in output.rglob('*') if p.is_file() and p.name!='manifest.json'}),indent=2)+'\n')


def main():
    import cine_rules
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--roms',type=Path);parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--refresh-outputs',action='store_true');parser.add_argument('--game',choices=PROFILES,action='append');parser.add_argument('--delivery',type=Path)
    cine_rules.control_options(parser);parser.set_defaults(no_diagonals=None);args=parser.parse_args()
    if args.refresh_outputs:write_outputs(args.output);return
    if args.roms is None:parser.error('--roms is required for generation')
    generate(args.roms,args.output,games=args.game,no_diagonals=args.no_diagonals,delivery=args.delivery)


if __name__=='__main__':main()
