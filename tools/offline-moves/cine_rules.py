#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Revision-pinned compact-ROM models and cost-plus-future policy builders.

Calculate local scene cost plus solved exits, independently compare the whole
DAG, and retain full inventories. Room-boundary values alone are not an initial
whole-game optimality certificate. All output belongs under local-tools until
scheduler and original-CPU attainment checks have passed.
"""
import argparse
import contextlib
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import resource
import time
import zipfile
import zlib

import ace_rules
import cine_global_model
import cine_recovery_model
import cine_room_optimality
import cost_runtime
import rom_controls
import rom_proof
import rom_tables
from ace_scene_strategies import block
from scene_strategies import solve_scenes

ROOT=Path(__file__).resolve().parent
from rom_registry import layouts

SPECS=layouts('cine')


def layout(game):
    return dict(SPECS[game])


def load(path, game):
    return rom_tables.load(path,game)


class RoomModel(cine_room_optimality.Model):
    """The same layout-driven room decoder for every compact DL1 revision."""
    pass


class EarlyAceBase(cine_global_model.AceModel):
    """A/A2 history cells overlap consumed queue bytes at A070/A071.

    Cadet's episodes 16/17 and Captain's episode 17 see preexisting history.
    Their writes touch only consumed queue slots, so future queue entries remain
    fixed. History bits 2/3 are zero and cannot be set while repeated bit 5 is
    active; the alternate completion override therefore never fires here.
    """
    def __init__(self, rom, skill):
        if rom[0x1d7a:0x1d7d]!=bytes.fromhex('0170a0') or rom[0x1d84:0x1d87]!=bytes.fromhex('2170a0'):
            raise ValueError('Unknown early-Ace queue buffer')
        game=next(g for g,spec in SPECS.items() if spec['policy_model']=='early_ace' and spec['crc'][0]==zlib.crc32(rom[:8192])&0xffffffff)
        super().__init__(rom,skill,tables=dict(SPECS[game],game=game))

    def alias_history(self, episode):
        slot=episode-16
        if not 0<=slot<len(self.queue):return None
        initial=self.queue[slot]|128
        if initial&12:raise ValueError('Aliased history completion bits need a larger model')
        if slot>=self.queue.index(episode):
            raise ValueError('History write can corrupt an unconsumed queue entry')
        return initial

    def select(self, episode, cursor, replayed=0):
        history=self.alias_history(episode)
        if history is None:return super().select(episode,cursor,replayed)
        pointer=rom_tables.word(self.rom,0x20a8+4*episode)
        pick=history&1
        physical=self.rom[pointer+pick]
        if not physical&128:raise ValueError('Unknown aliased physical scene')
        return [(episode,physical&127,1,cursor,replayed)]


class EarlyAceModel(cine_recovery_model.Model):
    def __init__(self, rom, skill):
        super().__init__(rom,'ace',skill)
        self.base=EarlyAceBase(rom,skill)

    def graph(self):
        return rom_proof.closure(self,self.coverage_seeds())


class EuropeanAceModel(EarlyAceModel):
    def __init__(self, rom, skill):
        spec=layout('aceeuro');rom_tables.LAYOUTS['aceeuro']=spec
        self.base=cine_global_model.AceModel(rom,skill,tables=dict(spec,game='aceeuro'))
        self.game,self.skill,self.difficulty='ace',skill,0
        self.checkpoints=skill=='cadet';self.recoveries=[]


def write_json(path,value):
    path.write_text(json.dumps(value,separators=(',',':'))+'\n')


def control_options(parser):
    controls=parser.add_mutually_exclusive_group()
    controls.add_argument('--no-diagonals',dest='no_diagonals',action='store_true',help='Cardinal directions and button only (default)')
    controls.add_argument('--allow-diagonals',dest='no_diagonals',action='store_false',help='Also permit the four diagonal direction masks; offline candidates only')
    parser.set_defaults(no_diagonals=True)


def allow_diagonals(model):
    """Expand raw direction masks before solving; never change APK catalogs."""
    base=getattr(model,'base',model);original=base.record
    @lru_cache(None)
    def record(*args):
        result=original(*args)
        for entry in result['inputs']:
            if entry['control'] is None and entry['rom_control'] in (5,6,9,10):entry['control']=entry['rom_control']
        return result
    base.record=record
    for result in base.inventory['records']:
        for entry in result['inputs']:
            if entry['control'] is None and entry['rom_control'] in (5,6,9,10):entry['control']=entry['rom_control']


def room_candidate(rom, game, out, *, no_diagonals=True):
    model=RoomModel(rom,game)
    if not no_diagonals:allow_diagonals(model)
    graph,reference,removed=rom_controls.simplify_controls(model,model.graph())
    values,parts,blocks=solve_scenes(graph,key=lambda s:s[0])
    if values!=reference:raise ValueError('Local-plus-future differs from independent DAG solve')
    alternatives={o:[] for o in cost_runtime.OBJECTIVES}
    for objective in alternatives:
        ranked,unequal=rom_proof.ranked(graph,values,objective)
        if unequal:raise ValueError('Unresolved room-boundary alternatives')
        lines=['HYPCADE_ROM_POLICY_V1']
        for state,choices in zip(graph['states'],ranked):
            for rank,(_,label,_) in enumerate(choices):
                control,window,outcome=label;scene,step=state
                lines.append('%d %d %d %d %d %d'%(scene,step,control,window,outcome,rank))
                alternatives[objective].append(((scene|step<<7,rank),(scene|step<<7,window%3,outcome,control)))
        (out/(objective+'.policy')).write_text('\n'.join(lines)+'\n')
    table=cost_runtime.pack('ArcadeRomRule',alternatives,allowed=cost_runtime.ALLOWED if no_diagonals else cost_runtime.ALLOWED|{5,6,9,10})
    table['certificate']=dict(graph=graph,values=values,inventory=model.inventory,
        end_bypass=list(model.end_bypass),return_labels=[list(k) for k in model.return_labels],
        cost='Scene inputs/rewards plus chosen exit continuation',boundary_scope='Room dispatch; scheduler and physical attainment checked separately')
    write_json(out/'policy.json',table)
    index={tuple(s):u for u,s in enumerate(graph['states'])}
    roots={str(scene):{k:v[index[scene,0]] for k,v in values.items()}
           for scene in range(layout(game)['count']) if (scene,0) in index}
    write_json(out/'room-values.json',roots)
    return table,dict(states=len(graph['states']),blocks=blocks,removed_controls=len(removed),global_dag_differences=0,whole_game_optimality_proven=False)


def ace_candidate(rom,game,out,*,no_diagonals=True):
    # Record/queue addresses are identical in A/A2/A3. Native code differences
    # remain subject to explicit routine audits and natural execution checks.
    rom_tables.LAYOUTS[game]=layout(game)
    inventory=rom_tables.inventory(rom,game);inventory['game']=game;inventory['layout']=layout(game)
    write_json(out/'inventory.json',inventory)
    cases=[]
    for skill in ('cadet','captain','ace'):
        model=(EuropeanAceModel if SPECS[game]['policy_model']=='relocated_ace' else EarlyAceModel if SPECS[game]['policy_model']=='early_ace' else ace_rules.Model)(rom,skill)
        if not no_diagonals:allow_diagonals(model)
        graph,reference,removed=rom_controls.simplify_controls(model,model.graph())
        values,parts,blocks=solve_scenes(graph,key=block)
        if values!=reference:raise ValueError('A/A2 local-plus-future differs from independent DAG solve')
        write_json(out/(skill+'-proof.json'),dict(game=game,skill=skill,graph=graph,values=values))
        for objective in cost_runtime.OBJECTIVES:
            cine_global_model.write_ace_policy(model.base,graph,values,objective,out/(skill+'-'+objective+'.policy'))
        cases.append(dict(skill=skill,states=len(graph['states']),blocks=blocks,
                          initial={k:v[0] for k,v in values.items()},global_dag_differences=0,removed_controls=len(removed)))
    table=cost_runtime.ace_tables(out,allowed=cost_runtime.ALLOWED if no_diagonals else cost_runtime.ALLOWED|{5,6,9,10});write_json(out/'policy.json',table)
    return table,dict(cases=cases,whole_game_optimality_proven=False,
        pending='Original-ROM equivalence of changed code, reward/progression audits and attaining physical replay')


def main():
    p=argparse.ArgumentParser(description='Generate compact-ROM policies through the common ROM pipeline')
    p.add_argument('--roms',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--game',choices=SPECS,action='append');control_options(p);a=p.parse_args()
    cost_runtime.generate(a.roms,a.output,games=a.game or list(SPECS),no_diagonals=a.no_diagonals)


if __name__=='__main__':main()
