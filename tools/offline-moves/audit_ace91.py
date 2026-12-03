#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Original-i86 loader and cardinal-only impossibility certificate for Ace '91.

This is a finite routine audit, not a full game replay. Diagonals are exercised
only as negative controls, never exported as permitted strategy actions.
"""
import argparse
import hashlib
import json
from pathlib import Path
import ace91_rules as rules
from i86_rom_kernel import Kernel
from cine_rules import control_options

def put(data,at,value):data[at:at+2]=value.to_bytes(2,'little')
def audit(rom,game,kernel,out):
 results=[];s=rules.SPECS[game]
 for level in (1,2,3):
  p=rules.generate(rom,game,level,out/str(level));model=rules.Rules(rom,game,level)
  if any(v is not None for v in p['initial'].values()):raise ValueError('Cardinal-only impossibility no longer holds')
  loads=0;loaded={}
  # Audit every decoded table entry, not only a sampled successful route.
  for state,record in model.records.items():
   data=bytearray(rom);data[0xc201]=state[0];data[s['step']]=state[1];put(data,s['difficulty'],level)
   actual=kernel.call(data,s['loader'],stop=s['loaded']);at=s['trailer'];trailer=record['trailer']
   if list(actual[at:at+5])!=trailer[:5] or list(actual[at+6:at+8])!=trailer[5:7]:raise ValueError(('Trailer mismatch',game,state))
   if rules.word(actual,s['count'])!=len(record['inputs']):raise ValueError('Input count mismatch')
   for e in record['inputs']:
    a=s['descriptors']+11*e['slot']
    if actual[a]!=e['header'] or actual[a+1]!=e['selector'] or list(actual[a+2:a+2+len(e['outcomes'])])!=e['outcomes'] or actual[a+7]!=e['delay'] or list(actual[a+8:a+8+len(e['ends'])])!=e['ends']:raise ValueError(('Descriptor mismatch',game,state,e,actual[a:a+11].hex()))
   loads+=1
   if state in ((2,2),(3,2)):loaded[state]=actual
  switches=(0,1,2,4,8,64);polls=0;controls=[]
  for state,data in loaded.items():
   duration=rules.word(bytes(model.records[state]['trailer']),2)+(7 if game=='ace91_euro' and level==1 else 0)
   observed=set()
   for tick in range(duration+1):
    for mask in switches:
     d=bytearray(data);put(d,s['base'],0);put(d,s['frame'],tick);d[s['outcome']]=255
     actual=kernel.call(d,s['poll'],stop=s['accepted'],mask=mask);polls+=1
     if actual[s['outcome']]!=255:observed.add(actual[s['outcome']])
   # All surviving exits from the first mandatory mirror pair require a
   # diagonal. Every cardinal input/timeout leads to a death record.
   if any(not model.records[state[0],target]['death'] for target in observed):raise ValueError('Unexpected cardinal escape')
   diagonal=9 if state[0]==2 else 5
   d=bytearray(data);put(d,s['base'],0);put(d,s['frame'],46);d[s['outcome']]=255
   actual=kernel.call(d,s['poll'],stop=s['accepted'],mask=diagonal)
   if actual[s['outcome']]!=3:raise ValueError('Diagonal negative control did not advance')
   controls.append(dict(scene=state[0],step=state[1],cardinal_targets=sorted(observed),required_diagonal_mask=diagonal,diagonal_target=3))
  results.append(dict(level=level,decoded_records=loads,original_i86_loader_cases=loads,original_i86_physical_switch_cases=polls+2,reachable_cardinal_states=len(p['graph']['states']),successful_terminal_reachable=False,choke_points=controls))
  print(game,level,'PASS: no cardinal-only winning policy',loads,polls,flush=True)
 return dict(game=game,rom_sha256=hashlib.sha256(rom).hexdigest(),levels=results,all_passed=True,scope='Complete cardinal-only graph and original-i86 loader audit; exhaustive physical-switch timing at both mandatory choke points. No full-game completion is claimed.',result='No surviving one-life policy under cardinal/button-only constraint')
def policy_walk(rom,game,level,kernel,report,objective,parity_mode):
 s=rules.SPECS[game];model=rules.Rules(rom,game,level,no_diagonals=False);graph=report['graph'];index={tuple(state):u for u,state in enumerate(graph['states'])}
 data=bytearray(rom);arg=0xc200;data[arg:arg+12]=bytes(12);data[arg]=129;data[arg+5]=3;data[s['outcome']]=129;put(data,s['difficulty'],level)
 accepted=0;steps=0;score_before=0;trajectory=[]
 while steps<2000:
  put(data,s['parity'],parity_mode if parity_mode<2 else steps&1)
  data=kernel.call(data,0x5e2);data=kernel.call(data,0x3ce)
  state=(data[arg+1]&127,data[s['step']]);u=index[state];record=model.record_for(state)
  data=kernel.call(data,s['loader'],stop=s['loaded'])
  if data[s['trailer']]&16:raise ValueError('Policy entered a death record')
  if model.won(state):
   data=kernel.call(data,0x854,stop=0x86c)
   if rules.word(data,arg+6)!=min(1000,score_before+2):raise ValueError('Final score update differs')
   break
  strategy='shortest' if objective=='shortest' or score_before>=1000 else 'until-score-cap'
  choices=report['policies'][strategy][u]
  if not choices:raise ValueError('No policy continuation')
  label=tuple(choices[0]['label']);control,window,target=label
  if control:
   ticks=model.regions(record)[label];tick=ticks[len(ticks)//2]
   put(data,s['base'],0);put(data,s['frame'],tick);data[s['outcome']]=255
   data=kernel.call(data,0x3f2)
   data=kernel.call(data,s['poll'],stop=s['accepted'],mask=64 if control==16 else control)
   if data[s['outcome']]!=target:raise ValueError(('Physical acceptance differs',state,label,tick,data[s['outcome']]))
   accepted+=1;data=kernel.call(data,0x3ce)
  else:
   data=kernel.call(data,0x2552 if game=='ace91' else 0x22d0,stop=0x256b if game=='ace91' else 0x22e9)
   if data[s['outcome']]!=target:raise ValueError('Original timeout target differs')
  data=kernel.call(data,0x854,stop=0x85f)
  if rules.word(data,arg+6)!=min(1000,score_before+2) or data[arg+5]!=3:raise ValueError('Score/life update differs')
  score_before=rules.word(data,arg+6);steps+=1
  trajectory.append(dict(state=state,label=label,score_after=score_before))
 else:raise ValueError('Policy did not reach ROM success branch')
 score=rules.word(data,arg+6);target=report['initial']['fewest'] if objective=='shortest' else 1000
 if (accepted if objective=='shortest' else score)!=target:raise ValueError('Policy did not attain its primary bound')
 return dict(objective=objective,parity_mode=parity_mode,accepted_commands=accepted,score=score,completed_records=steps+1,lives=data[arg+5],rom_success_branch=0x86c,verified=True,trajectory=trajectory)


def diagonal_audit(rom,game,kernel,out):
 levels=[]
 for level in (1,2,3):
  report=rules.generate(rom,game,level,out/str(level),no_diagonals=False);walks=[]
  for objective in ('shortest','highest-score'):
   for parity in (0,1,2):walks.append(policy_walk(rom,game,level,kernel,report,objective,parity))
  levels.append(dict(level=level,initial_bounds=report['initial'],walks=walks));print(game,level,'diagonal-enabled routine policies PASS',[(w['objective'],w['accepted_commands'],w['score']) for w in walks],flush=True)
 return dict(game=game,no_diagonals=False,levels=levels,all_passed=True,scope='Original-i86 routine-composed policies with physical switch acceptance, all mirror parities, saturating score and original success branch; frames/parity are routine fixtures. This is not a natural boot/player game replay.',natural_game_optimality_certified=False)


def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--output',type=Path,required=True);control_options(p);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True);kernel=Kernel(a.output/'build');results=[]
 for game in rules.SPECS:
  results.append((audit if a.no_diagonals else diagonal_audit)(rules.load(a.roms/(game+'.zip'),game),game,kernel,a.output/game));(a.output/'report.json').write_text(json.dumps(dict(results=results,all_passed=True),indent=2)+'\n')
if __name__=='__main__':main()
