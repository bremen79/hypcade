#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Revision-pinned transcription of Space Ace '91's indirect C record engine.

Pointer-list records are not DL2 prompt records. Timer parity selects mirror
scenes. Keep that choice explicit and compare scene-cost-plus-exit solutions
with independent shortest-path potentials. Life-preserving restarts use a
bounded score state. No timing probabilities are introduced.
"""
import argparse
import heapq
import hashlib
import json
from pathlib import Path
import zipfile
import zlib
import rom_proof
from scene_strategies import solve_scenes

from rom_registry import layouts

SPECS=layouts('i86')
CONTROLS={0:16,1:1,2:2,4:4,8:8}

def word(data,at):return int.from_bytes(data[at:at+2],'little')

def load(path,game):
 with zipfile.ZipFile(path) as z:
  matches=[z.read(i) for i in z.infolist() if i.CRC==SPECS[game]['crc'] and i.file_size==65536]
 if len(matches)!=1 or zlib.crc32(matches[0])&0xffffffff!=SPECS[game]['crc']:raise ValueError('Unknown ROM revision')
 return matches[0]

class Rules:
 def __init__(self,rom,game,level,*,no_diagonals=True,optimistic_windows=False):
  self.rom,self.game,self.level=rom,game,level;self.no_diagonals=no_diagonals;self.optimistic_windows=optimistic_windows;self.spec=SPECS[game];self.records={}
  if len(rom)!=65536 or zlib.crc32(rom)&0xffffffff!=self.spec['crc']:raise ValueError('Unknown ROM')
  for scene in range(1,25):
   root=word(rom,self.spec['roots']+2*scene)
   for step in range(128):
    pointer=word(rom,root+2*step)
    if not 0<pointer<root:break
    try:record=self.decode(pointer);record['step']=step
    except ValueError:break
    self.records[scene,step]=record
   if (scene,0) not in self.records:raise ValueError('Missing scene')
  self.records[0,0]=self.records[1,0]

 def decode(self,pointer):
  r=self.rom;entries=[]
  for slot in range(16):
   at=word(r,pointer+2*slot)
   if not 0x3e00<=at<0xbe00:raise ValueError('Invalid descriptor pointer')
   header=r[at]
   if header<128:
    trailer=list(r[at:at+10])
    return dict(address=pointer,trailer=trailer,inputs=entries,award=0 if header&16 else 2,death=bool(header&16))
   extra_count=(header>>5)&3
   if extra_count==3 or header&15 not in (0,1,2,4,5,6,8,9,10):raise ValueError('Invalid header')
   n=extra_count+1;selector=r[at+1];outcomes=list(r[at+2:at+2+n]);p=at+2+n
   extra=r[p] if header&16 else 0;p+=1
   count=selector&3
   if not 1<=count<=3:raise ValueError('Invalid window count')
   delay=r[p];p+=1;ends=[];end=delay
   for length in r[p:p+count]:end=(end+length)&255;ends.append(end)
   if self.game=='ace91_euro' and self.level==1 and ends[-1]>10:ends[-1]+=1
   if self.game=='ace91' and self.level==2 and ends[-1]>10:ends[-1]-=6
   if self.level==3 and ends[-1]>14:ends[-1]-=10
   entries.append(dict(slot=slot,address=at,header=header,selector=selector,outcomes=outcomes,extra=extra,delay=delay,ends=ends,control=(CONTROLS.get(header&15) if self.no_diagonals else {**CONTROLS,5:5,6:6,9:9,10:10}.get(header&15))))
  raise ValueError('Descriptor budget exceeded')

 def record_for(self,state):return self.records[tuple(state)]
 def won(self,state):return self.record_for(state)['trailer'][0]==64
 def destinations(self,state,outcome):
  if not outcome&128:return [(state[0],outcome)]
  episode=outcome&127;at=self.spec['mapping']+6*episode
  if episode>13:raise ValueError('Unknown logical episode')
  scenes=[self.rom[at+2],self.rom[at+4]] if self.rom[at] else [episode]
  return [(s&127,0) for s in dict.fromkeys(scenes)]
 def regions(self,record):
  # The original compares cumulative endpoints inclusively. Earlier windows
  # own shared endpoints, and the first matching descriptor owns each control.
  duration=word(bytes(record['trailer']),2)
  result={}
  for tick in range(256 if self.optimistic_windows else min(duration,255)+1):
   used=set()
   for e in record['inputs']:
    if e['control'] is None or tick<e['delay'] or e['control'] in used:continue
    for j,end in enumerate(e['ends']):
     if tick>end:continue
     # FF and current-step matches are ignored by the original acceptance.
     target=e['outcomes'][j] if j<len(e['outcomes']) else None
     if target is None:raise ValueError('Window outside outcome array')
     if target not in (255,record['step']):
      used.add(e['control']);label=(e['control'],e['slot']*3+j,target)
      result.setdefault(label,[]).append(tick)
      break
  return result
 def actions(self,state):
  record=self.record_for(state)
  if self.won(state) or record['death']:return []
  choices=[(0,0,record['trailer'][1]),*self.regions(record)]
  return [(label,self.destinations(state,label[2])) for label in choices]
 def graph(self):return rom_proof.closure(self,[(1,0)])

def input_distances(graph,goals,*,with_records=False):
    """Exact nonnegative input costs; original restart edges remain explicit."""
    reverse=[[] for _ in graph['states']]
    for u,choices in enumerate(graph['actions']):
        for label,targets in choices:
            for v in targets:reverse[v].append((u,int(bool(label[0]))))
    values=[None]*len(reverse);queue=[]
    for u in goals:values[u]=(0,1);heapq.heappush(queue,((0,1),u))
    while queue:
        value,v=heapq.heappop(queue)
        if values[v]!=value:continue
        for u,cost in reverse[v]:
            candidate=(value[0]+cost,value[1]+1)
            if values[u] is None or candidate<values[u]:values[u]=candidate;heapq.heappush(queue,(candidate,u))
    return values if with_records else [v[0] if v else None for v in values]


def cyclic_policies(model,graph):
    # The original gameplay body at 0854 increments player+6 by two while
    # below 999. From an initial zero the exact reachable cap is 1000.
    if model.rom[0x854:0x85f]!=bytes.fromhex('817c06e703730483440602'):raise ValueError('Unknown saturating score update')
    few_pairs=input_distances(graph,graph['goals'],with_records=True);fewest=[p[0] if p else None for p in few_pairs];restart=graph['states'].index((24,50))
    farm_pairs=input_distances(graph,[restart],with_records=True);farming=[p[0] if p else None for p in farm_pairs];policies={}
    for objective,values in [('shortest',few_pairs),('until-score-cap',farm_pairs)]:
        rows=[]
        for state,choices in zip(graph['states'],graph['actions']):
            ranked=[];regions=model.regions(model.record_for(state))
            for label,targets in choices:
                costs=[(int(bool(label[0]))+values[v][0],1+values[v][1]) for v in targets if values[v] is not None]
                if costs:ranked.append(dict(label=label,remaining_inputs=min(costs)[0],remaining_records=min(costs)[1],accepted_ticks=len(regions.get(label,[]))))
            rows.append(sorted(ranked,key=lambda row:(row['remaining_inputs'],row['remaining_records'],-row['accepted_ticks'],row['label'])))
        policies[objective]=rows
    # At the restart marker take its original timeout. Once capped, use the
    # shortest continuation from the actual current scene/step. Repetition
    # increments the bounded score without injecting scenes or losing lives.
    if fewest[0] is None or farming[0] is None:raise ValueError('No initial completion/restart route')
    for u,row in enumerate(policies['shortest']):
        if fewest[u] is not None and u not in graph['goals'] and (not row or row[0]['remaining_inputs']!=fewest[u]):raise ValueError('Input Bellman equality fails')
    return dict(fewest=fewest,farming=farming),policies,dict(fewest=fewest[0],highest_score=1000,score_at_fewest=None,fewest_at_score=None),dict(score_cap=1000,restart_state=restart,stop_farming_at_score=1000,scope='Initial surviving game; original-ROM routine and natural-game validation are recorded separately')


def policy_ranges(graph,policies):
    index={tuple(s):u for u,s in enumerate(graph['states'])};goals=set(graph['goals']);cache={};visiting=set()
    def tail(u):
        if u in cache:return cache[u]
        if u in visiting:raise ValueError('Selected shortest continuation cycles')
        visiting.add(u)
        if u in goals:answer=(0,0,1,1)
        else:
            row=policies['shortest'][u][0];label=tuple(row['label'])
            targets=next(ts for l,ts in graph['actions'][u] if tuple(l)==label);children=[tail(v) for v in targets];cost=int(bool(label[0]))
            answer=(cost+min(x[0] for x in children),cost+max(x[1] for x in children),1+min(x[2] for x in children),1+max(x[3] for x in children))
        visiting.remove(u);cache[u]=answer;return answer
    initial=tail(0);frontier={0:(0,0)}
    for depth in range(500):
        following={}
        for u,(low,high) in frontier.items():
            if u in goals:raise ValueError('Score-cap policy completes before the cap')
            row=policies['until-score-cap'][u][0];label=tuple(row['label']);cost=int(bool(label[0]))
            targets=next(ts for l,ts in graph['actions'][u] if tuple(l)==label)
            for v in targets:
                prior=following.get(v,(10**9,-1));following[v]=(min(prior[0],low+cost),max(prior[1],high+cost))
        frontier=following
    max_inputs=(min(low+tail(u)[0] for u,(low,_) in frontier.items()),max(high+tail(u)[1] for u,(_,high) in frontier.items()))
    return dict(shortest=dict(inputs=list(initial[:2]),score=[min(1000,2*n) for n in initial[2:]]),highest_score=dict(inputs=list(max_inputs),score=[1000,1000]),scope='Exact extrema over all mirrored graph transitions of these selected policies; physical endpoints are certified separately')


def generate(rom,game,level,folder,*,no_diagonals=True):
 model=Rules(rom,game,level,no_diagonals=no_diagonals);graph=model.graph()
 extra={};blocks=None
 try:
  reference=rom_proof.solve(graph)
 except ValueError as error:
  if 'Cycle can reach' not in str(error):raise
  values,policies,initial,extra=cyclic_policies(model,graph)
  extra['policy_ranges']=policy_ranges(graph,policies)
  relaxed=Rules(rom,game,level,no_diagonals=no_diagonals,optimistic_windows=True).graph()
  lower=input_distances(relaxed,relaxed['goals'])[0]
  if lower!=initial['fewest']:raise ValueError('Unclipped timing relaxation changes the primary lower bound')
  extra['fewest_lower_bound']=dict(inputs=lower,states=len(relaxed['states']),method='All unsigned-byte input ticks, without caller-duration clipping; exact reverse shortest-path potentials')
 else:
  values,parts,blocks=solve_scenes(graph,key=lambda s:s[0])
  if values!=reference:raise ValueError('Cost-plus-future differs from full DAG')
  policies={}
  for objective in ('shortest','highest-score'):
   rows,unequal=rom_proof.ranked(graph,values,objective)
   if unequal:raise ValueError('Mirror branches have different values')
   policies[objective]=[[dict(label=label,value=value) for value,label,_ in row] for row in rows]
  initial={k:v[0] for k,v in values.items()}
 report=dict(game=game,level=level,no_diagonals=no_diagonals,rom_sha256=hashlib.sha256(rom).hexdigest(),spec=model.spec,inventory=[dict(r,scene=s,step=t) for (s,t),r in sorted(model.records.items())],graph=graph,values=values,policies=policies,initial=initial,cyclic_rules=extra,blocks=blocks)
 folder.mkdir(parents=True,exist_ok=True);(folder/'policy.json').write_text(json.dumps(report,separators=(',',':'))+'\n')
 return report

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--output',type=Path,required=True);controls=p.add_mutually_exclusive_group();controls.add_argument('--no-diagonals',dest='no_diagonals',action='store_true');controls.add_argument('--allow-diagonals',dest='no_diagonals',action='store_false');p.set_defaults(no_diagonals=True);a=p.parse_args()
 for game in SPECS:
  rom=load(a.roms/(game+'.zip'),game)
  for level in (1,2,3):
   report=generate(rom,game,level,a.output/game/str(level),no_diagonals=a.no_diagonals);print(game,level,report['initial'],len(report['graph']['states']),flush=True)
if __name__=='__main__':main()
