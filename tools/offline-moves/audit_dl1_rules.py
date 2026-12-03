#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Finite original-Z80 scheduler/reward proofs for F2 and the DL prototypes."""
import argparse
import hashlib
import itertools
import re
import os
import subprocess
import json
from pathlib import Path
import cine_rules as cine
import dl1_selector
import rom_kernel
import rom_proof
import rom_tables
import verify_dl1_scheduler as scheduler

def audit(rom,game,folder):
 model=cine.RoomModel(rom,game);graph=model.graph();values=rom_proof.solve(graph)
 desc=scheduler.descriptors(rom,game);offset=cine.SPECS[game]['harder_offset']
 playable={0}|{s+d for row in desc.values() for s in row['scenes'] for d in (0,offset)}
 effects,mixed=scheduler.room_effects(model,graph,playable)
 if mixed or any(desc[i]['flags']!=(10 if i==13 else 2) or desc[i]['mask']!=7 for i in desc):raise ValueError('Unrecognized room exhaustion')
 kernel=rom_kernel.Kernel(rom,folder/'build');entry=dl1_selector.entry_pc(rom,game)
 cases=0
 for raw,hard in ((False,False),(False,True),(True,True)):
  for group in range(1,14):
   at=dl1_selector.descriptor_base(rom)+4*group
   for mask in range(7):
    seen=set()
    for seed in range(128):
     ram=bytearray(1024);ram[0x10]=2|(4 if raw else 0);ram[0x11]=8;ram[0x35]=16 if hard else 0
     ram[0x50:0x54]=rom[at:at+4];ram[0x54]=group;ram[0x60+group]=mask
     out,_=kernel.call(ram,entry,refresh=seed)
     bit=(out[0x60+group]&7)^mask
     if not bit or bit&(bit-1) or mask&bit:raise ValueError('Group history is not monotone')
     choice=bit.bit_length()-1;expected=desc[group]['scenes'][choice]+(offset if raw or hard else 0)
     if out[14]&127!=expected or out[15]!=0 or any(out[0x70:0x75]):raise ValueError('Unexpected selected room or injected optional room')
     if group==13 and choice!=next(i for i in (2,1,0) if not mask&(1<<i)):raise ValueError('Final room order changed')
     seen.add(choice);cases+=1
    if group!=13 and seen!={i for i in range(3) if not mask&(1<<i)}:raise ValueError('Incomplete variant support')
 sig=bytes.fromhex('3a12a0cb7fc821050019cb66c02107001934');pc=rom.find(sig)
 thresholds=(5,cine.SPECS[game]['normal_groups'][3]+1)
 progress=0
 for bank,threshold in zip((0,16),thresholds):
  for count in range(256):
   for hard in (0,16):
    ram=bytearray(1024);ram[0x11]=bank;ram[0x35]=hard;ram[0x37]=count;ram[0x12]=128
    out,_=kernel.call(ram,pc)
    after=count if hard else (count+1)&255
    if out[0x37]!=after or out[0x35]!=(hard|(16 if after==threshold else 0)):raise ValueError('Difficulty threshold mismatch')
    progress+=1
 rom_tables.LAYOUTS[game]=cine.layout(game)
 rewards=scheduler.reward_audit(kernel,game,rom)
 index={s:u for u,s in enumerate(graph['states'])}
 def value(scene):
  u=index[scene,0];return values['fewest'][u],values['highest_score'][u]
 totals=[]
 for level,normal in enumerate(cine.SPECS[game]['normal_groups']):
  minimum,maximum=value(0);group_rows=[]
  for group in range(1,14):
   roots=desc[group]['scenes'];perms=[tuple(reversed(roots))] if group==13 else list(itertools.permutations(roots))
   sums=[]
   for order in perms:
    v=[value(s+(0 if lap==0 and group<=normal else offset)) for lap,s in enumerate(order)]
    sums.append((sum(x[0] for x in v),sum(x[1] for x in v)))
   low=min(x[0] for x in sums);high=max(x[1] for x in sums);minimum+=low;maximum+=high
   group_rows.append(dict(group=group,input_lower_bound=low,score_upper_bound=high))
  totals.append(dict(level=level,minimum_inputs_bound=minimum,maximum_score_bound=maximum,normal_groups=normal,groups=group_rows))
 return dict(game=game,rom_sha256=hashlib.sha256(rom).hexdigest(),room_states=len(graph['states']),single_scheduler_exit_for_every_surviving_state=True,complete_selector_pc=entry,original_selector_cases=cases,original_progress_cases=progress,thresholds=list(thresholds),rewards=rewards,initial_bounds=totals,scope='Exact additive three-lap room exhaustion and all selector refresh residues; endpoint attainment is checked separately by physical-input game replays.')
def policy_ranges(rom,game,table):
    desc=scheduler.descriptors(rom,game);graph=table['certificate']['graph'];values=table['certificate']['values']
    index={tuple(state):u for u,state in enumerate(graph['states'])};offset=cine.SPECS[game]['harder_offset'];rows=[]
    for level,normal in enumerate(cine.SPECS[game]['normal_groups']):
        result={}
        for objective,fields in [('shortest',('fewest','score_at_fewest')),('highest-score',('fewest_at_score','highest_score'))]:
            def value(scene):return tuple(values[k][index[scene,0]] for k in fields)
            low=list(value(0));high=list(low)
            for group in range(1,14):
                roots=desc[group]['scenes'];orders=[tuple(reversed(roots))] if group==13 else list(itertools.permutations(roots));pairs=[]
                for order in orders:
                    costs=[value(scene+(0 if lap==0 and group<=normal else offset)) for lap,scene in enumerate(order)]
                    pairs.append(tuple(sum(v[i] for v in costs) for i in range(2)))
                for i in range(2):low[i]+=min(p[i] for p in pairs);high[i]+=max(p[i] for p in pairs)
            result[objective]=dict(inputs=[low[0],high[0]],score=[low[1],high[1]])
        gaps=[]
        for group in range(1,14):
            roots=desc[group]['scenes'];orders=[tuple(reversed(roots))] if group==13 else list(itertools.permutations(roots));sums=[]
            for order in orders:
                states=[index[scene+(0 if lap==0 and group<=normal else offset),0] for lap,scene in enumerate(order)]
                sums.append(sum(values['fewest_at_score'][u]-values['fewest'][u] for u in states))
            gaps.append(max(sums))
        result.update(level=level,max_extra_inputs=sum(gaps)+values['fewest_at_score'][index[0,0]]-values['fewest'][index[0,0]])
        rows.append(result)
    return rows


def initial_progress(roms,candidate,folder):
 from verify_cine_policies import prepare
 import moves
 import verify_counted_watch as counted
 folder=folder.resolve();folder.mkdir(parents=True,exist_ok=True)
 binary,machine,pcs,observer=prepare(roms,candidate,folder)
 source=folder/'build/counted-watch.c';text=source.read_text();clauses=[]
 for game in (g for g,spec in cine.SPECS.items() if spec['engine']=='dl1' and g!='dle21' and not spec['optional_rooms']):
  rom=cine.load(roms/(game+'.zip'),game);pc=dl1_selector.entry_pc(rom,game)
  clauses.append(f'(watch_accept_pc=={counted.acceptance_pc(rom,game)} && address=={pc})')
 text=text.replace('static unsigned watch_accept_pc=0x1850;','static unsigned watch_accept_pc=0x1850;\nstatic bool initial_counter_seen;')
 site='        if(address==watch_accept_pc)++watch_accepted;'
 if text.count(site)!=1:raise ValueError('Progress observer insertion changed')
 text=text.replace(site,site+'\n        if(!initial_counter_seen && b->ram[0x54]==2 && ('+' || '.join(clauses)+')){initial_counter_seen=true;fprintf(stderr,"SCHED_INIT counter=%u flags=%u group=%u\\n",b->ram[0x37],b->ram[0x35],b->ram[0x54]);}')
 source.write_text(text);vendor=cine.ROOT/'vendor/src'
 subprocess.run([os.environ.get('CC','cc'),'-O2','-std=c11','-D_POSIX_C_SOURCE=200809L','-DHYPCADE_OFFLINE_ROM_CATALOG="'+str(folder/'rom-catalog.inc')+'"','-DHYPCADE_MOVES_INCLUDE="'+str((candidate/'rom_moves.inc').resolve())+'"','-I'+str(cine.ROOT),'-I'+str(vendor),str(source),*[str(vendor/p) for p in moves.SOURCES],'-lz','-lm','-o',str(binary)],check=True)
 results={}
 for game in (g for g,spec in cine.SPECS.items() if spec['engine']=='dl1' and g!='dle21' and not spec['optional_rooms']):
  command=[str(binary),str(machine/(game+'.zip')),game,'ace','0','3600','1','2','0','0','0']
  log=folder/(game+'.log')
  with log.open('w') as stream:run=subprocess.run(command,stdout=stream,stderr=subprocess.STDOUT,timeout=120)
  match=re.search(r'SCHED_INIT counter=(\d+) flags=(\d+) group=(\d+)',log.read_text())
  if run.returncode or not match or int(match[1])!=2 or int(match[2])&16:raise ValueError('Initial difficulty counter differs from one at the first group: '+game)
  results[game]=dict(second_group_counter=2,second_group=2,harder_flag=False,initial_first_group_counter=1,verified=True,observer_sha256=hashlib.sha256(source.read_bytes()).hexdigest())
 return results


def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--candidate',type=Path);p.add_argument('--audit-initial-progress',action='store_true');p.add_argument('--game',action='append',choices=[g for g,spec in cine.SPECS.items() if spec['engine']=='dl1' and g!='dle21' and not spec['optional_rooms']]);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True);results=[];initial=initial_progress(a.roms,a.candidate,a.output/'initial-progress') if a.audit_initial_progress and a.candidate else {}
 for game in a.game or [g for g,spec in cine.SPECS.items() if spec['engine']=='dl1' and g!='dle21' and not spec['optional_rooms']]:
  result=audit(cine.load(a.roms/(game+'.zip'),game),game,a.output);result['initial_progress']=initial.get(game);results.append(result);(a.output/'report.json').write_text(json.dumps(dict(results=results,all_passed=True),indent=2)+'\n');print(game,result['initial_bounds'],flush=True)
if __name__=='__main__':main()
