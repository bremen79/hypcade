#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""European DL policies, original CPU/player and independent physical replay."""
import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import time

import cine_rules as cine
import cost_runtime
import euro_moves
import euro_optimality
import euro_tables
import rom_proof
import rom_kernel
from scene_strategies import solve_scenes


def build(out,accept_pc,*,playback=False):
    base=out/'base';euro_moves.build(base,playback=playback)
    source=(cine.ROOT/'euro_routes.cpp').read_text()
    source=source.replace('static uint8_t mem_read(void*ctx,uint16_t at){return',
        'static unsigned accepted_commands;\nstatic uint8_t mem_read(void*ctx,uint16_t at){if(at=='+str(accept_pc)+' && machine.z80.pc==at+1)++accepted_commands;return')
    old='difficulty,replay?"true":"false");'
    assert source.count(old)==1
    source=source.replace('\\"replay\\":%s}\\n','\\"replay\\":%s,\\"accepted_commands\\":%u}\\n').replace(old,'difficulty,replay?"true":"false",accepted_commands);')
    path=out/'euro-policy-routes.cpp';path.write_text(source);vendor=cine.ROOT/'vendor/src';binary=out/'euro-policy-routes'
    subprocess.run([os.environ.get('CXX','g++'),'-O2','-std=c++17',*(['-DHYPCADE_PLAYBACK_CLOCK'] if playback else []),'-I'+str(base),'-I'+str(vendor),'-I'+str(euro_moves.REPO/'android/app/jni'),str(path),str(base/'z80.o'),str(base/'ldp.o'),'-o',str(binary)],check=True)
    return binary




def audit_rules(rom,folder):
    kernel=rom_kernel.Kernel(rom,folder/'kernel')
    # The constructor copies exactly the 36 authored roots for both players.
    entry=rom.find(bytes.fromhex('2108201102a0ed4b0020afcb11cb10edb0'))
    if entry<0:raise ValueError('Unknown D2 queue constructor')
    stop=rom.find(bytes.fromhex('edb0'),entry+17)+2
    actual,_=kernel.call(bytearray(1024),entry,stop=stop)
    expected=rom[0x2008:0x2050]
    if actual[2:74]!=expected or actual[0x82:0xca]!=expected:raise ValueError('Initial room multiset differs')
    shuffles=0
    for seed in range(128):
        shuffled,_=kernel.call(actual,0xded,refresh=seed)
        for base in (2,0x82):
            if sorted(int.from_bytes(shuffled[i:i+2],'little') for i in range(base,base+72,2))!=sorted(int.from_bytes(expected[i:i+2],'little') for i in range(0,72,2)):raise ValueError('Queue shuffle changes its multiset')
        shuffles+=1
    # Audit every fixed record's original loader and packed-BCD reward carry.
    model=euro_optimality.Model(rom,'lair_d2');loader=rom.find(bytes.fromhex('c5d5e5dde53e63d300af216da1'))
    if loader<0 or rom[0x15f0:0x15f9]!=bytes.fromhex('ed5b52a116002142a1'):raise ValueError('Unknown D2 loader/reward update')
    records=0;rewards=0
    for record in model.data['records']:
        ram=bytearray(1024);ram[0x10b:0x10d]=record['id'].to_bytes(2,'little');loaded,_=kernel.call(ram,loader)
        address=euro_tables.BASE+(record['id']-1)*32
        if loaded[0x10f:0x12f]!=rom[address:address+32]:raise ValueError('Fixed record copy differs')
        records+=1
        for baseline in (0,129998):
            ram=bytearray(loaded);ram[0x142:0x145]=bytes.fromhex(f'{baseline:06d}')
            scored,_=kernel.call(ram,0x15f0)
            if int(scored[0x142:0x145].hex())!=baseline+record['award']:raise ValueError('BCD award update differs')
            rewards+=1
    return dict(queue_copy_pc=entry,queue_shuffle_pc=0xded,shuffle_residues=shuffles,record_loader_pc=loader,original_record_loads=records,original_reward_cases=rewards,score_update_pc=0x15f0,queue='Fixed ROM multiset; shuffle only exchanges its entries')



def effective_rules(table, objective):
    """The live selector stops at the first deliberate wait in each record."""
    by_record = {}
    for index in table['orders'][objective]:
        record, target, control = table['rules'][index]
        choices = by_record.setdefault(record, [])
        if not choices or choices[-1][1]:
            choices.append((target, control))
    return by_record


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--playback-clock',action='store_true');p.add_argument('--roms',type=Path,required=True)
    p.add_argument('--candidate',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--game',choices=euro_tables.LAYOUTS,required=True)
    p.add_argument('--level',type=int,choices=range(4),action='append')
    p.add_argument('--phase',type=int,choices=range(17),action='append')
    p.add_argument('--opening-ms',type=int,nargs='+',default=[],
                   help='Start time followed by ascending coin times in milliseconds')
    a=p.parse_args();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
    if a.opening_ms:
        start,*coins=a.opening_ms
        if not coins or not 0 <= coins[0] < start < 3600000 or coins[-1]>=start or any(
                y-x<136 for x,y in zip(coins,coins[1:])):
            p.error('Expected Start after one or more nonoverlapping coin pulses')
    game=a.game;spec=euro_tables.LAYOUTS[game]
    rom=euro_tables.load(a.roms/(game+'.zip'),game)
    signature=bytes.fromhex('1a320ba1131a32');pc=rom.find(signature)
    if pc<0 or rom.find(signature,pc+1)>=0:raise ValueError('Unknown accepted-target store')
    table=json.loads((a.candidate/(game+'.json')).read_text())
    model=euro_optimality.Model(rom,game);model.verify_room_boundaries()
    graph=model.graph();values=rom_proof.solve(graph)
    if values['fewest']!=values['fewest_at_score']:
        raise ValueError('Euro verification requires equal input potentials for both objectives')
    if game == 'lair_ita' and effective_rules(table, 'shortest') != effective_rules(table, 'highest-score'):
        raise ValueError('Italian policies now require separate replays')
    # Every winning path in each room has the same command count. Test the
    # Max score policy once; it attains both objectives for the ROM-created queue.
    policy=a.output/'highest-score.policy';lines=['HYPCADE_EURO_POLICY_V1']
    for rank,i in enumerate(table['orders']['highest-score']):
        record,target,control=table['rules'][i];lines.append(f'{record} {control} {target} {rank}')
    policy.write_text('\n'.join(lines)+'\n');program=a.output/'program.bin';program.write_bytes(rom)
    binary=build(a.output/'build',pc,playback=a.playback_clock);results=[]
    levels=a.level or list(range(4));phases=a.phase or [0,8,16]
    for level in levels:
        for phase in phases:
            trace=a.output/f'd{level}-q{phase}.trace';proofs=[];totals=None
            banks=list(spec['banks']);banks[0]=(banks[0]&63)|((3-level)<<6)
            for replay in [0,1]:
                command=[str(binary),str(program),str(policy),str(trace),'0',str(phase),'0',str(replay),*map(str,banks),str(int(spec['per_player_difficulty']))]
                command.extend(map(str,a.opening_ms))
                log=a.output/f'd{level}-q{phase}-r{replay}.log'
                with log.open('w') as err:r=subprocess.run(command,stdout=subprocess.PIPE,stderr=err,text=True,timeout=90)
                proof=json.loads(r.stdout);proof['returncode']=r.returncode;proofs.append(proof)
                if not replay:
                    queue=re.search(r'QUEUE count=(\d+)([^\n]+)',log.read_text())
                    if not queue:raise ValueError('Missing ROM-created queue')
                    roots=list(map(int,queue[2].split()))
                    if spec['per_player_difficulty']:
                        if len(roots)!=17:raise ValueError('Invalid Italian queue')
                        roots=roots[:12]
                    elif Counter(roots)!=Counter(model.data['roots'][3:]):
                        raise ValueError('Room multiset changed')
                    totals=model.totals(graph,values,roots)
            fields=['score','moves','lives','initial_lives','ms','difficulty','accepted_commands']
            ok=all(x.get('win') and x['returncode']==0 and x.get('score')==totals['maximum_score'] and x.get('accepted_commands')==totals['minimum_commands'] for x in proofs) and all(proofs[0][k]==proofs[1][k] for k in fields)
            results.append(dict(level=level,phase=phase,verified=ok,initial_bounds=totals,proofs=proofs))
            report=dict(game=game,results=results,planned_cases=len(levels)*len(phases),all_passed=len(results)==len(levels)*len(phases) and all(x['verified'] for x in results),scope='Single policy attains both objectives conditional on the original ROM queue; original CPU/CTC/DART/VP932 and independent physical-input replay.',rom_sha256=hashlib.sha256(rom).hexdigest())
            if a.playback_clock:report['clock']='Hypcade'
            if a.opening_ms:report['opening_ms']=a.opening_ms
            (a.output/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(game,level,phase,'PASS' if ok else 'FAIL',flush=True)
            if not ok:raise SystemExit(1)


if __name__=='__main__':main()
